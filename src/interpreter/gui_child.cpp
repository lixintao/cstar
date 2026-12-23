// gui_child.cpp -- the simulator side of the C* graphical interface (cstar --gui-child).
//
// The GUI server (gui_server.cpp) starts the simulator as a child process and talks to it
// through its standard input and output.  This file adds three things to the ordinary
// command shell:
//   * GUICHILDINIT: a thread between the real standard input and the one the shell reads.
//     It passes every byte on, except GUI_STOP_BYTE, which sets GUISTOP: EXECUTE then
//     stops the program as at a breakpoint (the Stop button), even while it is running.
//   * GUIIDLE: before the shell reads a command, a state record 'S' with the run status,
//     the breakpoints, the executable lines, the processes and the processor utilization,
//     as JSON.  The page uses it to draw the debugger and the profile.
//   * GUIPROFILEROW: with PROFILE on, each time interval becomes a record 'P' with the
//     utilization of every profiled processor (instead of the text profile of a terminal).
// Records are written to standard output between GUI_REC_BEGIN and GUI_REC_END, so they
// arrive in order with the program's own output.
#include <cstdio>
#include <cmath>
#include <algorithm>
#include <cstring>
#include <string>
#include <thread>
#include "cs_global.h"
#include "cs_compile.h"
#include "cs_interpret.h"
#include "ProcessDescriptor.h"
#include "interp_internal.h"
#include "gui.h"
#ifdef _WIN32
#include <io.h>
#include <fcntl.h>
#define DUP _dup
#define DUP2 _dup2
#define READ _read
#define WRITE _write
#define CLOSE _close
#else
#include <unistd.h>
#define DUP dup
#define DUP2 dup2
#define READ read
#define WRITE write
#define CLOSE close
#endif

namespace Cstar
{
    bool GUIMODE = false;
    std::atomic<bool> GUISTOP{false};
    long GUICMDS = 0;

    // The thread that filters the standard input: from fd `from` to the pipe `to`.
    static void stdinFilter(int from, int to)
    {
        char in[4096], out[4096];
        for (;;)
        {
            int n = (int)READ(from, in, sizeof in);
            if (n <= 0)
                break;
            int m = 0;
            for (int i = 0; i < n; i++)
            {
                if (in[i] == GUI_STOP_BYTE)
                    GUISTOP = true;
                else
                    out[m++] = in[i];
            }
            if (m > 0 && WRITE(to, out, m) != m)
                break;
        }
        CLOSE(to);      // the server has gone: the shell reads end of file and stops
    }

    void GUICHILDINIT()
    {
        int p[2];
        GUIMODE = true;
        int orig = DUP(0);
#ifdef _WIN32
        _setmode(1, _O_BINARY);
        if (_pipe(p, 1 << 16, _O_BINARY) != 0)
            return;
#else
        if (pipe(p) != 0)
            return;
#endif
        DUP2(p[0], 0);      // the shell, cin and the program read the filtered input
        CLOSE(p[0]);
        std::thread(stdinFilter, orig, p[1]).detach();
        static char obuf[1 << 16];
        setvbuf(stdout, obuf, _IOFBF, sizeof obuf);
    }

    // ---- JSON helpers ----
    static void jstr(std::string &j, const char *s, int n = -1)
    {
        j += '"';
        for (int i = 0; (n < 0 || i < n) && s[i]; i++)
        {
            unsigned char c = (unsigned char)s[i];
            if (c == '"' || c == '\\')
                j += '\\', j += (char)c;
            else if (c < 32)
                j += ' ';
            else
                j += (char)c;
        }
        j += '"';
    }
    static std::string trimmed(const char *s, int n)
    {
        std::string r(s, strnlen(s, n));
        while (!r.empty() && r.back() == ' ')
            r.pop_back();
        return r;
    }
    static void jnum(std::string &j, double v)
    {
        char b[40];
        snprintf(b, sizeof b, "%.10g", v);
        j += b;
    }

    static const char *psName(int ps)
    {
        static const char *names[] = {
            "RUN", "FIN", "DIVCHK", "INXCHK", "STKCHK", "LINCHK", "LNGCHK", "REDCHK", "DEAD",
            "CHRCHK", "STORCHK", "GRPCHK", "REFCHK", "LOCKCHK", "MPICNTCHK", "MPIGRPCHK",
            "MPIINITCHK", "MPIFINCHK", "MPIPARCHK", "FUNCCHK", "MPITYPECHK", "INTCHK",
            "CASCHK", "CHANCHK", "BUFCHK", "PROCCHK", "CPUCHK", "BREAK", "REMCHK", "CARTOVR",
            "STRCHK", "USERSTOP", "DATACHK", "OVRCHK", "CUDACHK"};
        if (ps >= 0 && ps < (int)(sizeof names / sizeof names[0]))
            return names[ps];
        return "?";
    }
    static const char *stateName(int st)
    {
        switch (st)
        {
        case PROCESSDESCRIPTOR::READY: return "READY";
        case PROCESSDESCRIPTOR::RUNNING: return "RUNNING";
        case PROCESSDESCRIPTOR::BLOCKED: return "BLOCKED";
        case PROCESSDESCRIPTOR::DELAYED: return "DELAYED";
        case PROCESSDESCRIPTOR::SPINNING: return "SPINNING";
        default: return "TERMINATED";
        }
    }

    // The function a process is in (as the STATUS command finds it).
    static std::string functionOf(InterpLocal *il, PROCPNT p)
    {
        int level = LMAX;
        while (level > 1 && p->DISPLAY[level] == -1)
            level--;
        if (level <= 1)
            return "main";
        int h1 = p->DISPLAY[level];
        if (h1 < 0 || h1 + 4 > STMAX)
            return "?";
        int inx = il->S[h1 + 4];
        int guard = 0;
        while (inx >= 0 && TAB[inx].NAME[1] == '*' && guard++ < 1000)
        {
            h1 = il->S[h1 + 3];
            if (h1 < 0 || h1 + 4 > STMAX)
                return "?";
            inx = il->S[h1 + 4];
        }
        if (inx < 0)
            return "?";
        return trimmed(TAB[inx].NAME, (int)sizeof TAB[inx].NAME);
    }

    void GUIIDLE()
    {
        InterpLocal *il = &InterpretLocal;
        std::string j;
        int i, n;
        bool ran = SRCOPEN && il->INITFLAG && il->CURPR != nullptr;
        j.reserve(4096);
        j += "{\"seq\":" + std::to_string(GUICMDS) + ",\"open\":";
        j += SRCOPEN ? "true" : "false";
        j += ",\"ran\":";
        j += ran ? "true" : "false";
        j += ",\"mustrun\":";
        j += MUSTRUN ? "true" : "false";
        j += ",\"ps\":";
        jstr(j, ran ? psName((int)il->PS) : "NONE");
        int line = 0, pid = -1;
        if (ran)
        {
            pid = il->CURPR->PID;
            if (il->PS == InterpLocal::PS::BREAK)
                line = il->BLINE;
            else if (il->PS != InterpLocal::PS::FIN && il->PS != InterpLocal::PS::DEAD &&
                     il->PS != InterpLocal::PS::RUN)
                line = GETLNUM(il->CURPR->PC - 1);
        }
        j += ",\"line\":" + std::to_string(line);
        j += ",\"pid\":" + std::to_string(pid);
        j += ",\"clock\":";
        jnum(j, ran ? il->CLOCK : 0);
        j += ",\"ptime\":";
        jnum(j, ran ? (il->MAINPROC != nullptr ? il->MAINPROC->TIME : il->CLOCK) : 0);
        j += ",\"seqtime\":";
        jnum(j, ran ? il->SEQTIME : 0);
        j += ",\"procsUsed\":" + std::to_string(ran ? il->USEDPROCS : 0);
        j += ",\"nproc\":" + std::to_string(SRCOPEN ? HIGHESTPROCESSOR + 1 : 0);
        j += ",\"shared\":";
        j += (TOPOLOGY == SHAREDSY) ? "true" : "false";
        j += ",\"mpi\":";
        j += MPIMODE ? "true" : "false";
        j += ",\"profile\":";
        j += il->PROFILEON ? "true" : "false";
        j += ",\"prostep\":";
        jnum(j, il->PROSTEP);
        // breakpoints
        j += ",\"breaks\":[";
        n = 0;
        for (i = 1; i <= BRKMAX; i++)
            if (il->BRKLINE[i] >= 0 && il->BRKTAB[i] >= 0)
            {
                if (n++) j += ',';
                j += std::to_string(il->BRKLINE[i]);
            }
        j += "]";
        // lines where a breakpoint may be set
        j += ",\"lines\":" + std::to_string(SRCOPEN ? LNUM : 0);
        j += ",\"exec\":[";
        n = 0;
        if (SRCOPEN)
            for (i = 1; i <= LNUM && i < (int)BREAKALLOW.size(); i++)
                if (LOCATION[i + 1] != LOCATION[i] && BREAKALLOW[i])
                {
                    if (n++) j += ',';
                    j += std::to_string(i);
                }
        j += "]";
        // processes (as the STATUS command lists them)
        j += ",\"processes\":[";
        n = 0;
        if (ran && il->ACPHEAD != nullptr)
        {
            ACTPNT a = il->ACPHEAD;
            int guard = 0;
            do
            {
                PROCPNT p = a->PDES;
                if (p != nullptr && p->STATE != PROCESSDESCRIPTOR::TERMINATED)
                {
                    if (n++) j += ',';
                    int pl = GETLNUM(p == il->CURPR ? p->PC : p->PC - 1);
                    j += "{\"pid\":" + std::to_string(p->PID) + ",\"fn\":";
                    std::string fn = functionOf(il, p);
                    jstr(j, fn.c_str());
                    j += ",\"line\":" + std::to_string(pl) + ",\"state\":\"";
                    j += stateName(p->STATE);
                    j += "\",\"proc\":" + std::to_string(p->PROCESSOR) + ",\"time\":";
                    jnum(j, p->TIME);
                    j += "}";
                }
                a = a->NEXT;
            } while (a != nullptr && a != il->ACPHEAD && ++guard < 5000);
        }
        j += "]";
        // utilization of each processor since the start (as UTILIZATION)
        j += ",\"util\":[";
        n = 0;
        if (ran && il->PROCTAB != nullptr && il->CLOCK > 0)
            for (i = 0; i <= HIGHESTPROCESSOR && i < 8192; i++)
                if (il->PROCTAB[i].STATUS != PROCTAB::STATUS::NEVERUSED)
                {
                    if (n++) j += ',';
                    j += "[" + std::to_string(i) + ",";
                    jnum(j, std::floor(il->PROCTAB[i].VIRTIME / il->CLOCK * 1000) / 10);
                    j += "]";
                }
        j += "]}";
        fflush(stdout);
        fputc(GUI_REC_BEGIN, stdout);
        fputc('S', stdout);
        fwrite(j.data(), 1, j.size(), stdout);
        fputc(GUI_REC_END, stdout);
        fflush(stdout);
    }

    void GUIPROFILEROW(InterpLocal *il)
    {
        std::string j = "{\"t\":";
        jnum(j, il->PROTIME - il->PROSTEP);
        j += ",\"step\":";
        jnum(j, il->PROSTEP);
        j += ",\"first\":" + std::to_string(il->FIRSTPROC) + ",\"u\":[";
        // up to the last processor used so far: the page treats missing ones as never used
        int last = il->LASTPROC < HIGHESTPROCESSOR ? il->LASTPROC : HIGHESTPROCESSOR;
        while (last > il->FIRSTPROC && il->PROCTAB[last].STATUS == PROCTAB::STATUS::NEVERUSED)
            last--;
        for (int i = il->FIRSTPROC; i <= il->LASTPROC && i <= HIGHESTPROCESSOR; i++)
        {
            if (i > last)
            {
                il->PROCTAB[i].PROTIME = 0;
                continue;
            }
            if (i > il->FIRSTPROC) j += ',';
            if (il->PROCTAB[i].STATUS == PROCTAB::STATUS::NEVERUSED)
                j += "-1";
            else
            {
                double u = il->PROCTAB[i].PROTIME / il->PROSTEP;
                jnum(j, std::round((u > 1 ? 1 : u) * 100) / 100);
            }
            il->PROCTAB[i].PROTIME = 0;
        }
        j += "]}";
        fputc(GUI_REC_BEGIN, stdout);
        fputc('P', stdout);
        fwrite(j.data(), 1, j.size(), stdout);
        fputc(GUI_REC_END, stdout);
    }

    void GUIPOLL()
    {
        fflush(stdout);
    }
}
