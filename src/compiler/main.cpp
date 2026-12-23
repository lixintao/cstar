// main.cpp -- the C* system: command-line options and the main program.
//
// cstar [options] [file]: runs the simulator shell (commands.cpp); with a file name
// it first reads commands from that file.  See usage() for the options.
#include <iostream>
#include <cstdio>
#include <cstring>
#include "cs_global.h"
#include "cs_errors.h"
#include "cs_compile.h"
#include "cs_PreBuffer.h"
#include "compiler_internal.h"
#include "gui.h"
namespace Cstar { void GUIREADLINE(); extern void (*readCommand)(); }
static bool mpi = false;
// Print the command-line options and exit.
static void usage(const char *pgm)
{
    printf("usage: %s [-i] [-h] [-l] [-m] [-Xabcrst] [file]\n", pgm);
    printf("       %s --gui [--port n] [--no-browser] [file]\n", pgm);
    printf("     no operands implies -i\n");
    printf("  i  interactive - if file is specified, it will be OPEN'ed\n");
    printf("  h  display this help and exit\n");
    printf("  l  display listing on the console\n");
    printf("  m  set MPI ON\n");
    printf("  file  compile and execute a C* file (no -i switch)\n");
    printf("  X  execution options, combined in any order after X (no spaces)\n");
    printf("     a  display the array table\n");
    printf("     b  display the block table\n");
    printf("     c  display the generated interpreter code\n");
    printf("     r  display the real constant table\n");
    printf("     s  display the symbol table\n");
    printf("     t  trace interpreter instruction execution\n");
    printf("  --gui  start the graphical interface in the web browser: editor, console,\n");
    printf("         debugger and profile (only this computer can connect to it)\n");
    std::exit(1);
}
// Apply one command-line option (for example -m for MPI mode, -Xc to list the code).
static void doOption(const char *opt, const char *pgm)
{
    int ix;
    switch (*opt)
    {
    case 'X':
        ix = 1;
        while (opt[ix] != '\0')
        {
            switch (opt[ix])
            {
                case 'a':
                    Cstar::showArrayList(true);
                    break;
                case 'b':
                    Cstar::showBlockList(true);
                    break;
                case 'c':
                    Cstar::showCodeList(true);
                    break;
                case 'r':
                    Cstar::showRealList(true);
                    break;
                case 's':
                    Cstar::showSymbolList(true);
                    break;
                case 't':
                    Cstar::showInstTrace(true);
                    break;
                default:
                    break;
            }
            ix += 1;
        }
        break;
    case 'i':
        Cstar::interactive = true;
        break;
    case 'l':
        Cstar::showConsoleList(true);
        break;
    case 'm':
        mpi = true;
        break;
    default:
        usage(pgm);
        break;
    }
}
// Report an error in the command line or a file name and exit.
static void cs_error(const char *p, int ern = 0, const char *p2 = "")
{
    fprintf(stderr, "cs%03d %s %s\n", ern, p, p2);
    std::exit(1);
}
// The C* system: read the options; with a program file "cstar prog.c" compile and run it and exit,
// otherwise start the interactive simulator shell.  The commands to run are queued in prebuf
// (OPEN, RUN, EXIT) so both modes go through the same command loop.
namespace Cstar
{
    std::string EXEDIR;   // folder of the cstar program (for the include folder); "" if unknown
}
int main(int argc, const char *argv[])
{
    {
        std::string self(argv[0]);
        size_t cut = self.find_last_of("/\\");
        if (cut != std::string::npos)
            Cstar::EXEDIR = self.substr(0, cut + 1);
    }
    FILE *from = nullptr, *to = nullptr;
    const char *from_file = nullptr;
    const char *mpi_cmd = "MPI ON\n";
    char *tbuf;
    int ix, jx;
    const int PREOVHD = 25;  // overhead for longest prebuf command sequences
    int return_code = 0;
    Cstar::STDOUT = stdout;
    if (argc >= 2 && std::strcmp(argv[1], "--gui") == 0)
        return Cstar::GUISERVER(argc, argv);         // the web server (gui_server.cpp)
    if (argc >= 2 && std::strcmp(argv[1], "--gui-child") == 0)
    {
        // the simulator under the web server: commands come from the server's pipe
        for (ix = 2; ix < argc; ++ix)
            if (argv[ix][0] == '-')
                doOption(&argv[ix][1], argv[0]);
        Cstar::GUICHILDINIT();
        Cstar::STDIN = stdin;
        Cstar::prebuf = new Cstar::PreBuffer(Cstar::STDIN);
        Cstar::readCommand = Cstar::GUIREADLINE;
        try
        {
            Cstar::PROGRAM();
        }
        catch (std::exception &exc)
        {
            cs_error(exc.what());
        }
        fflush(stdout);
        return 0;
    }
    if (argc == 1)
        Cstar::interactive = true;
    for (ix = 1; ix < argc; ++ix)
    {
        if (argv[ix][0] == '-')
        {
            doOption(&argv[ix][1], argv[0]);
        }
        else if (from_file == nullptr)
        {
            from_file = argv[ix];
        }
        else
            usage(argv[0]);
    }
    if (from_file == nullptr)
        Cstar::interactive = true;
    Cstar::STDIN = stdin;
    Cstar::prebuf = new Cstar::PreBuffer(Cstar::STDIN);
    if (from_file != nullptr)
    {
        // if file present, open it to see if it exists, error out otherwise
        // close it because the interpreter will open it again
        from = fopen(from_file, "r");
        if (!from)
            cs_error("cannot open input file", 1, from_file);
        fclose(from);
    }
    if (Cstar::interactive)
    {
        // interactive - enter an OPEN command if a file is present
        if (from_file != nullptr)
        {
            ix = (int)std::strlen(from_file) + PREOVHD;
            tbuf = (char *)malloc(ix);
            jx = std::snprintf(tbuf, ix, "%sOPEN %s\n",
                               (mpi) ? mpi_cmd : "", from_file);
            if (jx > ix)
                cs_error("command buffer length issue");
            Cstar::prebuf->setBuffer(tbuf, jx);
            free(tbuf);
        }
        else
        {
            if (mpi)
                Cstar::prebuf->setBuffer(mpi_cmd, (int)std::strlen(mpi_cmd));
        }
    }
    else
    {
        // compile and execute
        ix = (int)std::strlen(from_file) + PREOVHD;
        tbuf = (char *)malloc(ix);
        jx = std::snprintf(tbuf, ix, "%sOPEN %s\nRUN\nEXIT\n",
                           (mpi) ? "MPI ON\n" : "", from_file);
        if (jx > ix)
            cs_error("command buffer length issue");
        Cstar::prebuf->setBuffer(tbuf, jx);
        free(tbuf);
    }
    try
    {
        Cstar::PROGRAM();
    }
    catch (std::exception &exc)
    {
        cs_error(exc.what());
        return_code = 2;
    }
    if (to != nullptr)
        fclose(to);
    delete Cstar::prebuf;
    return return_code;
}