// gui_server.cpp -- the web server of the C* graphical interface (cstar --gui).
//
// cstar --gui [--port n] [--no-browser] [file.c]
//
// starts a small HTTP server that only this computer can reach (it listens on 127.0.0.1),
// opens http://127.0.0.1:<port>/?t=<token> in the web browser and serves the C* page
// (gui_page.inc): an editor, the console, the debugger and the profile.  Every request of
// the page must carry the random token, so other web sites and other users of the computer
// cannot use the server.
//
// The simulator runs in a child process, "cstar --gui-child" (gui_child.cpp), started in
// the folder of the program being edited.  The server writes command lines to its standard
// input and reads its standard output in a thread: program output and the child's records
// (state 'S' and profile 'P', between GUI_REC_BEGIN and GUI_REC_END) become numbered
// events that the page fetches with /api/poll.  If the child ends (EXIT, a fatal
// compilation error or a crash), the page can start a new one.
//
// The API (all but the page need the header X-Token):
//   GET  /?t=token           the page
//   GET  /api/info           working folder, path separator, the file named on the command line
//   GET  /api/poll?since=n   events after number n, and whether the simulator is busy
//   POST /api/cmd?n=k        body: k commands for the simulator (refused while it is busy)
//   POST /api/input          body: input for the running program (cin)
//   POST /api/stop           stop the running program (as at a breakpoint)
//   POST /api/restart?dir=d  start a new simulator in folder d
//   GET  /api/ls?dir=d       the folders and C* files in folder d
//   GET  /api/file?path=p    read a file;  POST /api/file?path=p  write it (body)
//   POST /api/quit           end the server
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include <deque>
#include <mutex>
#include <thread>
#include <atomic>
#include <random>
#include <algorithm>
#include "gui.h"

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <shellapi.h>
#include <direct.h>
#pragma comment(lib, "ws2_32.lib")
#pragma comment(lib, "shell32.lib")
typedef SOCKET sock_t;
#define CLOSESOCK closesocket
#define BADSOCK INVALID_SOCKET
#else
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <dirent.h>
#include <fcntl.h>
#include <signal.h>
#include <climits>
#ifdef __APPLE__
#include <mach-o/dyld.h>
#endif
typedef int sock_t;
#define CLOSESOCK close
#define BADSOCK (-1)
#endif

namespace Cstar
{
    namespace
    {
        // The page: HTML, CSS and JavaScript (generated from gui/page.html by tools/embed_page.py).
#include "gui_page.inc"

        std::string TOKEN;          // the secret in the page's address
        int PORT = 8610;
        std::string EXEPATH;        // this program, started again as the child
        std::string STARTFILE;      // the file named on the command line, as an absolute path

        // ---------------------------------------------------------------- events
        struct Event
        {
            long seq;
            char type;              // 'O' output, 'S' state, 'P' profile row, 'X' simulator ended
            std::string data;
        };
        std::mutex MU;              // guards everything below
        std::deque<Event> EVENTS;
        long NEXTSEQ = 1;
        long POLLED = 0;            // highest event number already sent to the page
        size_t EVENTBYTES = 0;
        int PENDING = 0;            // commands sent whose state record has not come yet
        long SUBMITTED = 0;         // commands sent to the current child (its records count them: seq)
        bool ALIVE = false;
        int GEN = 0;                // generation: which child the reader thread belongs to
        std::string CHILDDIR;       // folder of the current child

        void addEvent(char type, const std::string &data)
        {
            // called with MU held
            if (type == 'O' && !EVENTS.empty() && EVENTS.back().type == 'O' &&
                EVENTS.back().seq > POLLED && EVENTS.back().data.size() < 65536)
            {
                EVENTS.back().data += data;
            } else
            {
                EVENTS.push_back({NEXTSEQ++, type, data});
            }
            EVENTBYTES += data.size();
            while (EVENTBYTES > (8u << 20) && EVENTS.size() > 1)
            {
                EVENTBYTES -= EVENTS.front().data.size();
                EVENTS.pop_front();
            }
        }

        // ---------------------------------------------------------------- the child
#ifdef _WIN32
        HANDLE CHILDPROC = nullptr, CHILDIN = nullptr, CHILDOUT = nullptr;
        std::wstring widen(const std::string &s)
        {
            int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, nullptr, 0);
            std::wstring w(n > 0 ? n - 1 : 0, L'\0');
            if (n > 1)
                MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, &w[0], n);
            return w;
        }
        std::string narrow(const std::wstring &w)
        {
            int n = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, nullptr, 0, nullptr, nullptr);
            std::string s(n > 0 ? n - 1 : 0, '\0');
            if (n > 1)
                WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, &s[0], n, nullptr, nullptr);
            return s;
        }
#else
        pid_t CHILDPID = -1;
        int CHILDIN = -1, CHILDOUT = -1;
#endif

        // The reader thread: split the child's output into text and records.
#ifdef _WIN32
        void readerThread(int gen, HANDLE h)
#else
        void readerThread(int gen, int fd)
#endif
        {
            std::string text, rec;
            bool inrec = false;
            char buf[8192];
            for (;;)
            {
#ifdef _WIN32
                DWORD got = 0;
                if (!ReadFile(h, buf, sizeof buf, &got, nullptr) || got == 0)
                    break;
                int n = (int)got;
#else
                int n = (int)read(fd, buf, sizeof buf);
                if (n <= 0)
                    break;
#endif
                std::lock_guard<std::mutex> lk(MU);
                if (gen != GEN)
                    break;
                for (int i = 0; i < n; i++)
                {
                    char c = buf[i];
                    if (inrec)
                    {
                        if (c == GUI_REC_END)
                        {
                            inrec = false;
                            if (!rec.empty())
                            {
                                char t = rec[0];
                                addEvent(t, rec.substr(1));
                                if (t == 'S' && PENDING > 0)
                                    PENDING--;
                            }
                            rec.clear();
                        } else
                            rec += c;
                    } else if (c == GUI_REC_BEGIN)
                    {
                        if (!text.empty())
                            addEvent('O', text);
                        text.clear();
                        inrec = true;
                    } else if (c != '\r')
                        text += c;
                }
                if (!text.empty())
                    addEvent('O', text);
                text.clear();
            }
#ifdef _WIN32
            CloseHandle(h);
#else
            close(fd);
#endif
            std::lock_guard<std::mutex> lk(MU);
            if (gen == GEN)
            {
                ALIVE = false;
                PENDING = 0;
                addEvent('X', "");
            }
        }

        void killChild()
        {
            // called with MU held
#ifdef _WIN32
            if (CHILDPROC)
            {
                TerminateProcess(CHILDPROC, 1);
                CloseHandle(CHILDPROC);
                CHILDPROC = nullptr;
            }
            if (CHILDIN)
            {
                CloseHandle(CHILDIN);
                CHILDIN = nullptr;
            }
            // CHILDOUT is closed by the reader thread when the child has gone
#else
            if (CHILDPID > 0)
            {
                kill(CHILDPID, SIGKILL);
                waitpid(CHILDPID, nullptr, 0);
                CHILDPID = -1;
            }
            if (CHILDIN >= 0)
            {
                close(CHILDIN);
                CHILDIN = -1;
            }
#endif
            ALIVE = false;
        }

        // Start a new simulator in folder dir ("" = the current folder).
        bool startChild(const std::string &dir)
        {
            std::lock_guard<std::mutex> lk(MU);
            killChild();
            GEN++;
#ifdef _WIN32
            SECURITY_ATTRIBUTES sa = {sizeof sa, nullptr, TRUE};
            HANDLE inR, inW, outR, outW;
            if (!CreatePipe(&inR, &inW, &sa, 0))
                return false;
            if (!CreatePipe(&outR, &outW, &sa, 0))
                return false;
            SetHandleInformation(inW, HANDLE_FLAG_INHERIT, 0);
            SetHandleInformation(outR, HANDLE_FLAG_INHERIT, 0);
            STARTUPINFOW si;
            PROCESS_INFORMATION pi;
            ZeroMemory(&si, sizeof si);
            si.cb = sizeof si;
            si.dwFlags = STARTF_USESTDHANDLES;
            si.hStdInput = inR;
            si.hStdOutput = outW;
            si.hStdError = outW;
            std::wstring cmd = L"\"" + widen(EXEPATH) + L"\" --gui-child";
            std::wstring wdir = widen(dir);
            BOOL ok = CreateProcessW(nullptr, &cmd[0], nullptr, nullptr, TRUE, CREATE_NO_WINDOW,
                                     nullptr, dir.empty() ? nullptr : wdir.c_str(), &si, &pi);
            CloseHandle(inR);
            CloseHandle(outW);
            if (!ok)
            {
                CloseHandle(inW);
                CloseHandle(outR);
                return false;
            }
            CloseHandle(pi.hThread);
            CHILDPROC = pi.hProcess;
            CHILDIN = inW;
            CHILDOUT = outR;
#else
            int in[2], out[2];
            if (pipe(in) != 0 || pipe(out) != 0)
                return false;
            pid_t pid = fork();
            if (pid < 0)
                return false;
            if (pid == 0)
            {
                dup2(in[0], 0);
                dup2(out[1], 1);
                dup2(out[1], 2);
                close(in[0]); close(in[1]); close(out[0]); close(out[1]);
                if (!dir.empty() && chdir(dir.c_str()) != 0)
                    _exit(2);
                execl(EXEPATH.c_str(), EXEPATH.c_str(), "--gui-child", (char *)nullptr);
                _exit(127);
            }
            close(in[0]);
            close(out[1]);
            fcntl(in[1], F_SETFD, FD_CLOEXEC);      // later children must not inherit them
            fcntl(out[0], F_SETFD, FD_CLOEXEC);
            CHILDPID = pid;
            CHILDIN = in[1];
            CHILDOUT = out[0];
#endif
            ALIVE = true;
            PENDING = 1;            // until the first state record
            SUBMITTED = 0;
            CHILDDIR = dir;
            std::thread(readerThread, GEN, CHILDOUT).detach();
            return true;
        }

        bool writeChild(const std::string &s)
        {
            // called with MU held
            if (!ALIVE)
                return false;
#ifdef _WIN32
            DWORD put = 0;
            return WriteFile(CHILDIN, s.data(), (DWORD)s.size(), &put, nullptr) && put == s.size();
#else
            return write(CHILDIN, s.data(), s.size()) == (ssize_t)s.size();
#endif
        }

        // ---------------------------------------------------------------- helpers
        void jsonStr(std::string &j, const std::string &s)
        {
            j += '"';
            for (unsigned char c : s)
            {
                if (c == '"') j += "\\\"";
                else if (c == '\\') j += "\\\\";
                else if (c == '\n') j += "\\n";
                else if (c == '\t') j += "\\t";
                else if (c < 32)
                {
                    char b[8];
                    snprintf(b, sizeof b, "\\u%04x", c);
                    j += b;
                } else
                    j += (char)c;
            }
            j += '"';
        }

        std::string urlDecode(const std::string &s)
        {
            std::string r;
            for (size_t i = 0; i < s.size(); i++)
            {
                if (s[i] == '%' && i + 2 < s.size())
                {
                    r += (char)strtol(s.substr(i + 1, 2).c_str(), nullptr, 16);
                    i += 2;
                } else if (s[i] == '+')
                    r += ' ';
                else
                    r += s[i];
            }
            return r;
        }

        std::string queryParam(const std::string &query, const std::string &name)
        {
            size_t p = 0;
            while (p <= query.size())
            {
                size_t e = query.find('&', p);
                if (e == std::string::npos)
                    e = query.size();
                std::string kv = query.substr(p, e - p);
                size_t eq = kv.find('=');
                if (eq != std::string::npos && kv.substr(0, eq) == name)
                    return urlDecode(kv.substr(eq + 1));
                p = e + 1;
            }
            return "";
        }

        std::string currentDir()
        {
#ifdef _WIN32
            wchar_t b[4096];
            if (_wgetcwd(b, 4096))
                return narrow(b);
#else
            char b[PATH_MAX];
            if (getcwd(b, sizeof b))
                return b;
#endif
            return ".";
        }

        bool isAbsolute(const std::string &p)
        {
#ifdef _WIN32
            return (p.size() > 2 && p[1] == ':') || (p.size() > 1 && (p[0] == '\\' || p[0] == '/'));
#else
            return !p.empty() && p[0] == '/';
#endif
        }

        FILE *openFile(const std::string &path, const char *mode)
        {
#ifdef _WIN32
            return _wfopen(widen(path).c_str(), widen(mode).c_str());
#else
            return fopen(path.c_str(), mode);
#endif
        }

        bool readFile(const std::string &path, std::string &out)
        {
            FILE *f = openFile(path, "rb");
            if (!f)
                return false;
            char b[65536];
            size_t n;
            while ((n = fread(b, 1, sizeof b, f)) > 0 && out.size() < (4u << 20))
                out.append(b, n);
            fclose(f);
            return true;
        }

        // The folders and the C* files (.c .h .inc .txt .dat) of a folder, as JSON.
        std::string listDir(const std::string &dir)
        {
            std::vector<std::pair<std::string, bool>> items;
            bool ok = false;
#ifdef _WIN32
            WIN32_FIND_DATAW fd;
            std::string pat = dir;
            if (!pat.empty() && pat.back() != '\\' && pat.back() != '/')
                pat += '\\';
            HANDLE h = FindFirstFileW(widen(pat + "*").c_str(), &fd);
            if (h != INVALID_HANDLE_VALUE)
            {
                ok = true;
                do
                {
                    std::string n = narrow(fd.cFileName);
                    if (fd.dwFileAttributes & FILE_ATTRIBUTE_HIDDEN)
                        continue;
                    items.push_back({n, (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0});
                } while (FindNextFileW(h, &fd));
                FindClose(h);
            }
#else
            DIR *d = opendir(dir.c_str());
            if (d)
            {
                ok = true;
                struct dirent *e;
                while ((e = readdir(d)) != nullptr)
                {
                    std::string n = e->d_name;
                    struct stat st;
                    bool isdir = stat((dir + "/" + n).c_str(), &st) == 0 && S_ISDIR(st.st_mode);
                    items.push_back({n, isdir});
                }
                closedir(d);
            }
#endif
            std::string j = "{\"ok\":";
            j += ok ? "true" : "false";
            j += ",\"dir\":";
            jsonStr(j, dir);
            j += ",\"items\":[";
            std::sort(items.begin(), items.end(), [](const std::pair<std::string, bool> &a,
                                                     const std::pair<std::string, bool> &b) {
                if (a.second != b.second)
                    return a.second;
                std::string x = a.first, y = b.first;
                std::transform(x.begin(), x.end(), x.begin(), ::tolower);
                std::transform(y.begin(), y.end(), y.begin(), ::tolower);
                return x < y;
            });
            int n = 0;
            for (auto &it : items)
            {
                const std::string &name = it.first;
                if (name == "." || name == ".." || name[0] == '.')
                    continue;
                if (!it.second)
                {
                    size_t dot = name.rfind('.');
                    std::string ext = dot == std::string::npos ? "" : name.substr(dot);
                    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
                    if (ext != ".c" && ext != ".h" && ext != ".inc" && ext != ".txt" && ext != ".dat")
                        continue;
                }
                if (n++)
                    j += ',';
                j += "{\"n\":";
                jsonStr(j, name);
                j += it.second ? ",\"d\":1}" : ",\"d\":0}";
            }
            j += "]}";
            return j;
        }

        // ---------------------------------------------------------------- HTTP
        void sendAll(sock_t s, const std::string &d)
        {
            size_t off = 0;
            while (off < d.size())
            {
                int n = (int)send(s, d.data() + off, (int)(d.size() - off), 0);
                if (n <= 0)
                    return;
                off += n;
            }
        }

        void respond(sock_t s, int code, const char *ctype, const std::string &body)
        {
            const char *msg = code == 200 ? "OK" : code == 403 ? "Forbidden" : code == 404 ? "Not Found"
                              : code == 409 ? "Conflict" : "Bad Request";
            std::string h = "HTTP/1.1 " + std::to_string(code) + " " + msg + "\r\n";
            h += std::string("Content-Type: ") + ctype + "\r\n";
            h += "Content-Length: " + std::to_string(body.size()) + "\r\n";
            h += "Cache-Control: no-store\r\nX-Content-Type-Options: nosniff\r\n";
            h += "X-Frame-Options: DENY\r\nReferrer-Policy: no-referrer\r\nConnection: close\r\n\r\n";
            sendAll(s, h + body);
        }

        std::string header(const std::string &head, const char *name)
        {
            std::string lower = head;
            std::transform(lower.begin(), lower.end(), lower.begin(), ::tolower);
            std::string key = std::string("\r\n") + name + ":";
            size_t p = lower.find(key);
            if (p == std::string::npos)
                return "";
            p += key.size();
            size_t e = head.find("\r\n", p);
            std::string v = head.substr(p, e - p);
            while (!v.empty() && v[0] == ' ')
                v.erase(0, 1);
            while (!v.empty() && v.back() == ' ')
                v.pop_back();
            return v;
        }

        std::atomic<bool> QUIT{false};

        // The requests of the page.  Every request must carry the token of the start URL, so another page
        // in the browser cannot control the simulator.
        void handle(sock_t s)
        {
            std::string req;
            char buf[16384];
            size_t hend;
            while ((hend = req.find("\r\n\r\n")) == std::string::npos)
            {
                int n = (int)recv(s, buf, sizeof buf, 0);
                if (n <= 0 || req.size() > 65536)
                {
                    CLOSESOCK(s);
                    return;
                }
                req.append(buf, n);
            }
            std::string head = req.substr(0, hend + 2);
            std::string body = req.substr(hend + 4);
            size_t clen = (size_t)atol(header(head, "content-length").c_str());
            if (clen > (8u << 20))
            {
                respond(s, 400, "text/plain", "too large");
                CLOSESOCK(s);
                return;
            }
            while (body.size() < clen)
            {
                int n = (int)recv(s, buf, sizeof buf, 0);
                if (n <= 0)
                    break;
                body.append(buf, n);
            }
            size_t sp1 = head.find(' '), sp2 = head.find(' ', sp1 + 1);
            std::string method = head.substr(0, sp1);
            std::string target = head.substr(sp1 + 1, sp2 - sp1 - 1);
            std::string path = target, query;
            size_t q = target.find('?');
            if (q != std::string::npos)
            {
                path = target.substr(0, q);
                query = target.substr(q + 1);
            }
            // Only this computer's own addresses (no other web site through DNS tricks).
            std::string host = header(head, "host");
            std::string p = std::to_string(PORT);
            if (host != "127.0.0.1:" + p && host != "localhost:" + p)
            {
                respond(s, 403, "text/plain", "forbidden host");
                CLOSESOCK(s);
                return;
            }
            if (path == "/" || path == "/index.html")
            {
                if (queryParam(query, "t") != TOKEN)
                    respond(s, 403, "text/html; charset=utf-8",
                            "<p>Open the address that <b>cstar --gui</b> printed (it contains the key).</p>");
                else
                {
                    std::string page;
                    for (const char *part : PAGE)
                        page += part;
                    respond(s, 200, "text/html; charset=utf-8", page);
                }
                CLOSESOCK(s);
                return;
            }
            if (path.compare(0, 5, "/api/") != 0)
            {
                respond(s, 404, "text/plain", "not found");
                CLOSESOCK(s);
                return;
            }
            if (header(head, "x-token") != TOKEN)
            {
                respond(s, 403, "text/plain", "missing key");
                CLOSESOCK(s);
                return;
            }
            bool post = method == "POST";
            std::string j;
            int code = 200;
            if (path == "/api/poll")
            {
                long since = atol(queryParam(query, "since").c_str());
                std::lock_guard<std::mutex> lk(MU);
                j = "{\"events\":[";
                int n = 0;
                bool lost = !EVENTS.empty() && EVENTS.front().seq > since + 1 && since > 0;
                for (auto &e : EVENTS)
                {
                    if (e.seq <= since)
                        continue;
                    if (n++)
                        j += ',';
                    j += "{\"s\":" + std::to_string(e.seq) + ",\"t\":\"" + e.type + "\",\"d\":";
                    if (e.type == 'S' || e.type == 'P')
                        j += e.data.empty() ? "null" : e.data;
                    else
                        jsonStr(j, e.data);
                    j += "}";
                    POLLED = std::max(POLLED, e.seq);
                }
                j += "],\"busy\":";
                j += PENDING > 0 ? "true" : "false";
                j += ",\"alive\":";
                j += ALIVE ? "true" : "false";
                j += ",\"submitted\":" + std::to_string(SUBMITTED);
                j += ",\"lost\":";
                j += lost ? "true" : "false";
                j += ",\"dir\":";
                jsonStr(j, CHILDDIR);
                j += "}";
            } else if (path == "/api/info")
            {
                j = "{\"cwd\":";
                jsonStr(j, currentDir());
#ifdef _WIN32
                j += ",\"sep\":\"\\\\\"";
#else
                j += ",\"sep\":\"/\"";
#endif
                j += ",\"file\":";
                jsonStr(j, STARTFILE);
                j += "}";
            } else if (path == "/api/cmd" && post)
            {
                std::string lines = body;
                if (lines.empty() || lines.back() != '\n')
                    lines += '\n';
                // n: how many commands the lines hold (a command such as WRITE of an array
                // reads one more line, its answer); by default every line is a command
                int count = atoi(queryParam(query, "n").c_str());
                if (count <= 0)
                    count = (int)std::count(lines.begin(), lines.end(), '\n');
                std::lock_guard<std::mutex> lk(MU);
                if (!ALIVE)
                    code = 409, j = "{\"error\":\"the simulator is not running\"}";
                else if (PENDING > 0)
                    code = 409, j = "{\"error\":\"busy\"}";
                else
                {
                    PENDING += count;
                    j = "{\"ok\":true,\"first\":" + std::to_string(SUBMITTED + 1) + "}";
                    SUBMITTED += count;
                    writeChild(lines);
                }
            } else if (path == "/api/input" && post)
            {
                std::string text = body;
                if (text.empty() || text.back() != '\n')
                    text += '\n';
                std::lock_guard<std::mutex> lk(MU);
                j = writeChild(text) ? "{\"ok\":true}" : "{\"ok\":false}";
            } else if (path == "/api/stop" && post)
            {
                std::lock_guard<std::mutex> lk(MU);
                j = writeChild(std::string(1, GUI_STOP_BYTE)) ? "{\"ok\":true}" : "{\"ok\":false}";
            } else if (path == "/api/restart" && post)
            {
                std::string dir = queryParam(query, "dir");
                j = startChild(dir) ? "{\"ok\":true}" : "{\"ok\":false}";
            } else if (path == "/api/ls")
            {
                std::string dir = queryParam(query, "dir");
                if (dir.empty())
                    dir = currentDir();
                j = listDir(dir);
            } else if (path == "/api/file" && !post)
            {
                std::string fp = queryParam(query, "path"), text;
                if (!isAbsolute(fp) || !readFile(fp, text))
                    code = 404, j = "{\"error\":\"cannot read the file\"}";
                else
                {
                    j = "{\"text\":";
                    jsonStr(j, text);
                    j += "}";
                }
            } else if (path == "/api/file" && post)
            {
                std::string fp = queryParam(query, "path");
                FILE *f = isAbsolute(fp) ? openFile(fp, "wb") : nullptr;
                if (!f)
                    code = 409, j = "{\"error\":\"cannot write the file\"}";
                else
                {
                    fwrite(body.data(), 1, body.size(), f);
                    fclose(f);
                    j = "{\"ok\":true}";
                }
            } else if (path == "/api/quit" && post)
            {
                j = "{\"ok\":true}";
                QUIT = true;
            } else
                code = 404, j = "{\"error\":\"unknown request\"}";
            respond(s, code, "application/json; charset=utf-8", j);
            CLOSESOCK(s);
            if (QUIT)
            {
                {
                    std::lock_guard<std::mutex> lk(MU);
                    killChild();
                }
                printf("The C* GUI has ended.\n");
                fflush(stdout);
                std::exit(0);
            }
        }

        std::string findExe(const char *argv0)
        {
#ifdef _WIN32
            wchar_t b[4096];
            DWORD n = GetModuleFileNameW(nullptr, b, 4096);
            if (n > 0 && n < 4096)
                return narrow(b);
#elif defined(__APPLE__)
            char b[PATH_MAX];
            uint32_t size = sizeof b;
            char r[PATH_MAX];
            if (_NSGetExecutablePath(b, &size) == 0 && realpath(b, r))
                return r;
#else
            char b[PATH_MAX];
            ssize_t n = readlink("/proc/self/exe", b, sizeof b - 1);
            if (n > 0)
            {
                b[n] = '\0';
                return b;
            }
#endif
            return argv0;
        }

        void openBrowser(const std::string &url)
        {
#ifdef _WIN32
            ShellExecuteW(nullptr, L"open", widen(url).c_str(), nullptr, nullptr, SW_SHOWNORMAL);
#elif defined(__APPLE__)
            std::string c = "open '" + url + "' >/dev/null 2>&1 &";
            if (system(c.c_str())) {}
#else
            std::string c = "xdg-open '" + url + "' >/dev/null 2>&1 &";
            if (system(c.c_str())) {}
#endif
        }
    }

    int GUISERVER(int argc, const char *argv[])
    {
        bool browser = true;
        int port = 0;
        for (int i = 2; i < argc; i++)
        {
            if (strcmp(argv[i], "--port") == 0 && i + 1 < argc)
                port = atoi(argv[++i]);
            else if (strcmp(argv[i], "--no-browser") == 0)
                browser = false;
            else if (argv[i][0] != '-')
            {
                STARTFILE = argv[i];
                if (!isAbsolute(STARTFILE))
                {
                    std::string cwd = currentDir();
#ifdef _WIN32
                    STARTFILE = cwd + "\\" + STARTFILE;
#else
                    STARTFILE = cwd + "/" + STARTFILE;
#endif
                }
            } else
            {
                printf("usage: %s --gui [--port n] [--no-browser] [file.c]\n", argv[0]);
                return 1;
            }
        }
#ifdef _WIN32
        WSADATA wsa;
        if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0)
        {
            printf("Cannot start the network library.\n");
            return 1;
        }
#else
        signal(SIGPIPE, SIG_IGN);
#endif
        EXEPATH = findExe(argv[0]);
        std::random_device rd;
        char hex[40];
        snprintf(hex, sizeof hex, "%08x%08x%08x%08x", rd(), rd(), rd(), rd());
        TOKEN = hex;

        sock_t ls = socket(AF_INET, SOCK_STREAM, 0);
        if (ls == BADSOCK)
        {
            printf("Cannot create a network socket.\n");
            return 1;
        }
#ifdef _WIN32
        SetHandleInformation((HANDLE)ls, HANDLE_FLAG_INHERIT, 0);   // not in the child
        BOOL excl = TRUE;   // no other program may bind the same port
        setsockopt(ls, SOL_SOCKET, SO_EXCLUSIVEADDRUSE, (const char *)&excl, sizeof excl);
#else
        fcntl(ls, F_SETFD, FD_CLOEXEC);
        int reuse = 1;      // the port can be used again at once after the GUI ends
        setsockopt(ls, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof reuse);
#endif
        sockaddr_in addr;
        memset(&addr, 0, sizeof addr);
        addr.sin_family = AF_INET;
        addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);    // 127.0.0.1 only
        bool bound = false;
        int first = port > 0 ? port : 8610, last = port > 0 ? port : 8640;
        for (PORT = first; PORT <= last; PORT++)
        {
            addr.sin_port = htons((unsigned short)PORT);
            if (bind(ls, (sockaddr *)&addr, sizeof addr) == 0)
            {
                bound = true;
                break;
            }
        }
        if (!bound || listen(ls, 16) != 0)
        {
            printf("Cannot listen on port %d%s.\n", first, port > 0 ? "" : "-8640");
            return 1;
        }
        std::string dir;
        if (!STARTFILE.empty())
        {
            size_t cut = STARTFILE.find_last_of("/\\");
            if (cut != std::string::npos)
                dir = STARTFILE.substr(0, cut);
        }
        if (!startChild(dir))
        {
            printf("Cannot start the simulator (%s).\n", EXEPATH.c_str());
            return 1;
        }
        std::string url = "http://127.0.0.1:" + std::to_string(PORT) + "/?t=" + TOKEN;
        printf("C* GUI: open this address in your web browser (only this computer can use it):\n\n");
        printf("    %s\n\n", url.c_str());
        printf("Keep this window open while you work; close it (or press Ctrl+C) to end the GUI.\n");
        fflush(stdout);
        if (browser)
            openBrowser(url);
        while (!QUIT)
        {
            sock_t s = accept(ls, nullptr, nullptr);
            if (s == BADSOCK)
                continue;
#ifdef _WIN32
            SetHandleInformation((HANDLE)s, HANDLE_FLAG_INHERIT, 0);
#endif
            std::thread(handle, s).detach();
        }
        return 0;
    }
}
