// commands.cpp -- the C* simulator shell: reads and executes the commands typed by the
// user (OPEN, RUN, CONTINUE, STEP, BREAK, TRACE, WRITE, DISPLAY, PROFILE, ...).
//
// INTERPRET is the command loop; COMTAB and ABBREVTAB hold the command names and
// their abbreviations, and COMJMP the action of each.  The command line is read by
// readCommand (Freadline for a file or pipe, Ireadline with editing for a terminal) and
// split into words by INWORD, GETNUM and INFNAME.
#include <iostream>
#include <iomanip>
#include <cmath>
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include "cs_global.h"
#include "cs_compile.h"
#include "cs_errors.h"
#include "cs_interpret.h"
#include "cs_PreBuffer.h"
#include "ProcessDescriptor.h"

#include "interp_internal.h"
#include "gui.h"

namespace Cstar
{
// tempListingPath -- when the listing file cannot be written where it was asked for (for
// example the folder is read-only after unzipping), C* writes it to the temporary folder
// instead: TMPDIR, TEMP or TMP, else /tmp.  The file name gets the prefix "cstar-".
static bool tempListingPath(const char *wanted, char *out, size_t outSize)
{
    const char *dir = getenv("TMPDIR");
    if (!dir || !*dir) dir = getenv("TEMP");
    if (!dir || !*dir) dir = getenv("TMP");
#ifdef _WIN32
    if (!dir || !*dir) return false;
    const char sep = '\\';
#else
    if (!dir || !*dir) dir = "/tmp";
    const char sep = '/';
#endif
    const char *base = wanted;
    for (const char *c = wanted; *c; c++)
        if (*c == '/' || *c == '\\') base = c + 1;
    if (!*base) base = "LISTFILE.TXT";
    size_t n = strlen(dir);
    bool hasSep = n > 0 && (dir[n - 1] == '/' || dir[n - 1] == '\\');
    int len = snprintf(out, outSize, "%s%s%s%s", dir, hasSep ? "" : (sep == '/' ? "/" : "\\"),
                       strncmp(base, "cstar-", 6) == 0 ? "" : "cstar-", base);
    return len > 0 && (size_t)len < outSize && strcmp(out, wanted) != 0;
}

// openListing -- opens the listing file for writing; on failure falls back to the temporary
// folder, tells the user, and records the new name.  Returns nullptr only if both fail.
static FILE *openListing(InterpLocal *il)
{
    FILE *f = fopen(il->LISTFNAME, "w");
    if (f) return f;
    char alt[FILMAX + 1];
    if (tempListingPath(il->LISTFNAME, alt, sizeof alt) && (f = fopen(alt, "w")) != nullptr)
    {
        std::cout << "Note: cannot write the listing file " << il->LISTFNAME
                  << " in this folder; writing it to " << alt << " instead" << std::endl;
        strcpy(il->LISTFNAME, alt);
        if (LISTDEF) strcpy(il->LISTDEFNAME, alt);
    }
    return f;
}
int MAINFUNC;
ALFA PROGNAME;
char FNAME[FILMAX + 1];
double XR;
static bool code_list = false;
static bool block_list = false;
static bool symbol_list = false;
static bool array_list = false;
static bool real_list = false;

// Set by -Xc: list the compiled code after compiling.
void showCodeList(bool flg)
{
    code_list = flg;
}
// Set by -Xb: list the block table after compiling.
void showBlockList(bool flg)
{
    block_list = flg;
}
// Set by -Xs: list the symbol table after compiling.
void showSymbolList(bool flg)
{
    symbol_list = flg;
}
// Set by -Xa: list the array table after compiling.
void showArrayList(bool flg)
{
    array_list = flg;
}
// Set by -Xr: list the float constant table after compiling.
void showRealList(bool flg)
{
    real_list = flg;
}

    ALFA COMTAB[COMMAX + 1] = {
            "RUN           ",
            "CONTINUE      ",
            "STEP          ",
            "EXIT          ",
            "BREAK         ",
            "TRACE         ",
            "LIST          ",
            "CLEAR         ",
            "WRITE         ",
            "DISPLAY       ",
            "HELP          ",
            "PROFILE       ",
            "ALARM         ",
            "CODE          ",
            "STACK         ",
            "STATUS        ",
            "TIME          ",
            "UTILIZATION   ",
            "DELAY         ",
            "CONGESTION    ",
            "VARIATION     ",
            "OPEN          ",
            "CLOSE         ",
            "INPUT         ",
            "OUTPUT        ",
            "VIEW          ",
            "SHORTCUTS     ",
            "RESET         ",
            "MPI           ",
            "VERSION       "
    };

    ALFA ABBREVTAB[COMMAX + 1] = {
            "R             ",
            "C             ",
            "S             ",
            "E             ",
            "B             ",
            "T             ",
            "NONE          ",
            "NONE          ",
            "W             ",
            "D             ",
            "H             ",
            "P             ",
            "A             ",
            "NONE          ",
            "NONE          ",
            "NONE          ",
            "NONE          ",
            "U             ",
            "NONE          ",
            "NONE          ",
            "NONE          ",
            "O             ",
            "NONE          ",
            "NONE          ",
            "NONE          ",
            "V             ",
            "NONE          ",
            "NONE          ",
            "NONE          ",
            "NONE          "
    };

    COMTYP COMJMP[COMMAX + 1] = {
            RUNP,
            CONT,
            STEP,
            EXIT2,
            BREAKP,
            TRACE,
            LIST,
            CLEAR,
            WRVAR,
            DISPLAYP,
            HELP,
            PROFILE,
            ALARM,
            WRCODE,
            STACK,
            PSTATUS,
            PTIME,
            UTIL,
            CDELAY,
            CONGEST,
            VARY,
            OPENF,
            CLOSEF,
            INPUTF,
            OUTPUTF,
            VIEW,
            SHORT,
            RESETP,
            MPI,
            VERSION
    };
    static void Freadline();
    static void Ireadline();
    PreBuffer *prebuf = nullptr;
    Interactive *iact = nullptr;
    void (*readCommand)() = Freadline;;
    void REPORTUNREAD(InterpLocal *il, FILE *DEST);

    InterpLocal InterpretLocal;

    // Fill the command table: each command name, its abbreviation and its action.
    void INITCOMMANDS() {
    }

    bool eoln(FILE *inf)
    {
        int ch;
        bool eln = false;
        ch = fgetc(inf);
        if (ch >= 0)
        {
            if (ch == '\r')
            {
                ch = fgetc(inf);
                eln = true;
            }
            if (ch == '\n')
            {
                eln = true;
            }
            else if (ch >= 0)
                ungetc(ch, inf);
            else
                eln = true;
        }
        else
            eln = true;
        return eln;
    }
    // Skip the rest of the input line.
    void READLN(FILE *input)
    {
        int ch;
        // accepts any of the line ends CRLF, LF and CR
        // handled in eoln()
        while(!eoln(input))
        {
            ch = fgetc(input);
        }
    }
    // Make the command character CH upper case.
    void CONVERT()
    {
        if (CH >= 'a' && CH <= 'z')
        {
            CH = (char)(CH - ' ');
        }
    }

    // Read the next command line: from prebuf when commands are queued, else from the terminal or
    // the command file.
    void READLINE()
    {
        LL = 0;
        while (!eoln(STDIN) && (LL < LLNG - 1))   // LINE[1..LLNG-1]; LL <= LLNG overran LINE
        {
            CH = (char)fgetc(STDIN);
            if (CH == '\x08')
            {
                if (LL > 0)
                {
                    LL = LL - 1;
                }
            } else
            {
                CONVERT();
                LL = LL + 1;
                LINE[LL] = CH;
            }
        }
        if (LL > 0)
        {
            ENDFLAG = false;
            CC = 1;
            CH = LINE[CC];
        } else
        {
            ENDFLAG = true;
            CH = ' ';
            CC = 0;
        }
    }

    // Read a command line from a file or pipe.
    static void FREADLINE()
    {
        LL = 0;
        while (!eoln(STDIN) && (LL < LLNG - 1))   // LINE[1..LLNG-1]; LL <= LLNG overran LINE
        {
            CH = (char)fgetc(STDIN);
            if (CH == '\x08')
            {
                if (LL > 0)
                {
                    LL = LL - 1;
                }
            } else
            {
                LL = LL + 1;
                LINE[LL] = CH;
            }
        }
        if (LL > 0)
        {
            ENDFLAG = false;
            CC = 1;
            CH = LINE[CC];
        } else
        {
            ENDFLAG = true;
            CH = ' ';
            CC = 0;
        }
    }

    // Read a command line in the graphical interface (cstar --gui-child): first report the
    // state to the GUI server (GUIIDLE), then read the line from the pipe.  Empty lines are
    // skipped; at the end of the input (the server has gone) the simulator ends.
    void GUIREADLINE()
    {
        GUIIDLE();          // one state record per command, however many empty lines come
        do
        {
            if (feof(STDIN))
                std::exit(0);
            FREADLINE();
        } while (ENDFLAG);
        GUICMDS++;
    }

    // Read a command line from a terminal, with line editing and history (Interactive).
    static void Ireadline()
    {
        std::string cmd = iact->getCommand();
        LL = 0;
        for (char c : cmd)
        {
            if (LL < LLNG)
            {
                LL++;
                LINE[LL] = c;
            }
        }
        if (LL > 0)
        {
            ENDFLAG = false;
            CC = 1;
            CH = LINE[CC];
        }
        else
        {
            ENDFLAG = true;
            CH = ' ';
            CC = 0;
        }
    }
    // Read a command line from a file or pipe into the line buffer.
    static void Freadline()
    {
        int ch = 0;
        try
        {
            LL = 0;
            ch = prebuf->getc();
            while (ch >= 0 && ch != '\n' && ch != '\r')
            {
                LINE[++LL] = (char)ch;
                ch = prebuf->getc();
            }
            if (ch == '\r')
                ch = prebuf->getc();
            if (LL > 0)
            {
                ENDFLAG = false;
                CC = 1;
                CH = LINE[CC];
            }
            else
            {
                ENDFLAG = true;
                CH = ' ';
                CC = 0;
            }
        }
        catch (const PreBufferState &cmp)
        {
            if (cmp.stchg == PreBufferState::COMPLETE)
            {
                if (IS_TERMINAL)
                {
                    iact = Interactive::getInstance();
                    readCommand = Ireadline;
                    readCommand();
                }
                else
                {
                    readCommand = FREADLINE;
                    readCommand();
                }
            }
        }
    }
    // Get the next character of the command line into CH (ENDFLAG at its end).
    void NEXTCHAR()
    {
        if (CC == LL)
        {
            ENDFLAG = true;
            CH = ' ';
        } else
        {
            CC = CC + 1;
            CH = LINE[CC];
        }
    }

    // Skip blanks in the command line.
    void REMOVEBL()
    {
        while (!ENDFLAG && CH == ' ')
        {
            NEXTCHAR();
        }
    }

    // Read the next word of the command line into ID (upper case); false if there is none.
    bool INWORD()
    {
        REMOVEBL();
        int K = 0;
        if (ENDFLAG)
        {
            return false;
        } else
        {
            CONVERT();
            if (!(CH >= 'A' && CH <= 'Z'))
            {
                return false;
            } else
            {
                std::string full;   // long names as the compiler stores them (LONGNAME)
                while ((CH >= 'A' && CH <= 'Z') || (CH == '_') || (CH >= '0' && CH <= '9'))
                {
                    full += CH;
                    if (K < ALNG)
                    {
                        K = K + 1;
                        ID[K] = CH;
                    }
                    NEXTCHAR();
                    CONVERT();
                }
                while (K < ALNG)
                {
                    K = K + 1;
                    ID[K] = ' ';
                }
                if (full.size() > ALNG)
                    LONGNAME(&ID[1], full);
                ID[ALNG + 1] = 0;
                return true;
            }
        }
    }

    // Read a number from the command line into INUM; false if there is none.
    bool GETNUM()
    {
        REMOVEBL();
        int  VAL = 0;
        int I = 0;
        int SIGN = 1;
        if (CH == '-')
        {
            SIGN = -1;
            NEXTCHAR();
        }
        while (CH >= '0' && CH <= '9')
        {
            if (I < KMAX)
            {
                VAL = VAL * 10 + CH - '0';
            }
            I = I + 1;
            NEXTCHAR();
        }
        if ((I > KMAX) || (VAL > LONGNMAX) || (I == 0))
        {
            return false;
        } else
        {
            INUM = VAL * SIGN;
            return true;
        }
    }

    // Read a file name from the command line into FNAME.
    void INFNAME()
    {
        REMOVEBL();
        int I = -1;
        while ((I < FILMAX - 1) && (!ENDFLAG))   // leave room for the '\0' in FNAME
        {
            I = I + 1;
            FNAME[I] = CH;
            NEXTCHAR();
        }
        I = I + 1;
        FNAME[I] = '\0';
    }

    // Read "= filename" (as in OUTPUT = results.txt) into FNAME.
    void EQINFNAME()
    {
        REMOVEBL();
        if (ENDFLAG)
        {
            FNAME[0] = '\0';
        } else
        {
            if (CH == '=')
            {
                NEXTCHAR();
            }
            INFNAME();
        }
    }

    // Read "first[:last]" (a range of processors or lines) from the command line.
    void GETRANGE(int &FIRST, int &LAST, bool &ERR)
    {
        ERR = false;
        REMOVEBL();
        if (!ENDFLAG)
        {
            if (GETNUM())
            {
                FIRST = INUM;
            } else
            {
                ERR = true;
            }
            REMOVEBL();
            if (CH == ':')
            {
                NEXTCHAR();
                if (GETNUM())
                {
                    LAST = INUM;
                } else
                {
                    ERR = true;
                }
            } else if (ENDFLAG)
            {
                LAST = FIRST;
            } else
            {
                ERR = true;
            }
        }
    }

    // Check that the command line has nothing more; else report INVALID COMMAND.
    bool TESTEND()
    {
        REMOVEBL();
        if (!ENDFLAG)
        {
            std::cout << "INVALID COMMAND" << std::endl;
            return false;
        } else
        {
            return true;
        }
    }

    void INTERPRET()
    {
        int I, J, K;
        struct InterpLocal *il  = &InterpretLocal;
        INITINTERP(il);
        il->S = (STYPE *)calloc(STMAX + 1, sizeof(STYPE));
        il->SLOCATION = (STYPE *)calloc(STMAX + 1, sizeof(STYPE));
        il->STARTMEM = (STYPE *)calloc(STMAX + 1, sizeof(STYPE));
        il->RS = (RSTYPE *)calloc(STMAX + 1, sizeof(RSTYPE));
        il->LINK = (BUFINTTYPE *)calloc(BUFMAX + 1, sizeof(BUFINTTYPE));
        il->SENDER = (BUFINTTYPE *)calloc(BUFMAX + 1, sizeof(BUFINTTYPE));
        il->VALUE = (BUFINTTYPE *)calloc(BUFMAX + 1, sizeof(BUFINTTYPE));
        il->RVALUE = (BUFREALTYPE *)calloc(BUFMAX + 1, sizeof(BUFREALTYPE));
        il->DATE = (BUFREALTYPE *)calloc(BUFMAX + 1, sizeof(BUFREALTYPE));
        INITCOMMANDS();
        do
        {
            int cct = 0;
            do
            {
                if (interactive)
                {
                    std::cout << "*" << std::flush;
                }
                readCommand();
                if (++cct > 3)
                {
                    printf("prompt loop may be infinite\n");
                    exit(1);
                }
            } while (ENDFLAG);
            il->TEMP = INWORD();
            il->COMMLABEL = ERRC;
            for (I = 0; I < COMMAX; I++)
            {
                if (strcmp(COMTAB[I], &ID[1]) == 0 ||
                    (strcmp(ABBREVTAB[I], &ID[1]) == 0 && strcmp(ABBREVTAB[I], "NONE") != 0))
                {
                    il->COMMLABEL = COMJMP[I];
                }
            }
            switch (il->COMMLABEL)
            {
            case RUNP:
                if (!SRCOPEN) {
                    fprintf(stdout, "Must Open a Program Source File First\n");
                    break;
                }
                if (TESTEND()) {
                    if (INPUTFILE)
                    {
                        if (!INPUTOPEN)
                        {
                            std::size_t ll = std::strlen(il->INPUTFNAME) - 1;
                            while (ll > 0 && il->INPUTFNAME[ll] == ' ')
                                ll -= 1;
                            if (ll++ > 0)
                                il->INPUTFNAME[ll] = '\0';
                            INP = fopen(il->INPUTFNAME, "r");
                            il->INPUTFNAME[ll] = ' ';
                        }
                        if (INP == nullptr)
                        {
                            fprintf(stdout, "\n");
                            fprintf(stdout, "Error In Data Input File %s\n", il->INPUTFNAME);
                        }
                        else
                            INPUTOPEN = true;
                    }
                    if (OUTPUTFILE)
                    {
                        if (!OUTPUTOPEN)
                        {
                            std::size_t ll = std::strlen(il->INPUTFNAME) - 1;
                            while (ll > 0 && il->INPUTFNAME[ll] == ' ')
                                ll -= 1;
                            if (ll++ > 0)
                                il->INPUTFNAME[ll] = '\0';
                            OUTP = fopen(il->OUTPUTFNAME, "w");
                            il->INPUTFNAME[ll] = ' ';
                        }
                        if (OUTP == nullptr)
                        {
                            fprintf(stdout, "\n");
                            fprintf(stdout, "Error In Data Output File %s\n", il->OUTPUTFNAME);
                        }
                        else
                            OUTPUTOPEN = true;
                    }
                    INITIALIZE(il);
                    il->MAXSTEPS = -1;
                    il->RESTART = false;
                    if (il->PROFILEON) {
                        il->PROTIME = il->PROSTEP;
                    }
                    EXECUTE(il);
                    if (il->PS != InterpLocal::PS::BREAK) {
                        PRINTSTATS(il);
                    }
                }
                break;
            case CONT:
                if (TESTEND()) {
                    if (il->INITFLAG && !MUSTRUN) {
                        if (il->PS == InterpLocal::PS::BREAK) {
                            il->PS = InterpLocal::PS::RUN;
                            il->RESTART = true;
                            il->MAXSTEPS = -1;
                            il->OLDSEQTIME = il->SEQTIME;
                            il->OLDTIME = il->CLOCK;
                            for (I = 0; I <= HIGHESTPROCESSOR; I += 1) {
                                il->PROCTAB[I].BRKTIME = 0;
                                il->PROCTAB[I].PROTIME = 0;
                            }
                            if (il->PROFILEON) {
                                il->PROLINECNT = 0;
                                il->PROTIME = il->OLDTIME + il->PROSTEP;
                            }
                            EXECUTE(il);
                            if (il->PS != InterpLocal::PS::BREAK) {
                                PRINTSTATS(il);
                            }
                        } else {
                            fprintf(stdout, "Can Only Continue After a Breakpoint");
                        }
                    } else {
                        fprintf(stdout, "Must Run Program Before Continuing");
                    }
                }
                break;
            case STEP:
                if (il->INITFLAG && !MUSTRUN) {
                    if (il->PS == InterpLocal::PS::BREAK) {
                        if (INWORD()) {
                            if (strcmp(&ID[1], "PROCESS       ") == 0) {
                                strcpy(il->PROMPT, "Number:   ");
                                K = NUM(il);
                                il->PTEMP = il->ACPHEAD;
                                il->TEMP = false;
                                do
                                {
                                    if (il->PTEMP->PDES->PID == K) {
                                        il->TEMP = true;
                                        il->STEPROC = il->PTEMP->PDES;
                                    } else {
                                        il->PTEMP = il->PTEMP->NEXT;
                                    }
                                }
                                while (!il->TEMP && il->PTEMP != il->ACPHEAD);
                                if (!il->TEMP) {
                                    fprintf(stdout, "Invalid Process Number");
                                    goto L200;
                                }
                                fprintf(stdout, "\n");
                            } else {
                                fprintf(stdout, "Error in Command");
                                goto L200;
                            }
                        } else {
                            strcpy(il->PROMPT, "Number:   ");
                            K = NUM(il);
                            if (K < 0) {
                                fprintf(stdout, "Error in Number");
                            } else {
                                il->MAXSTEPS = K;
                                il->OLDSEQTIME = il->SEQTIME;
                                il->OLDTIME = il->CLOCK;
                                il->STEPTIME = il->STEPROC->TIME;
                                il->VIRSTEPTIME = il->STEPROC->VIRTUALTIME;
                                for (I = 0; I <= HIGHESTPROCESSOR; I += 1) {
                                    il->PROCTAB[I].BRKTIME = 0;
                                    il->PROCTAB[I].PROTIME = 0;
                                }
                                if (il->PROFILEON) {
                                    il->PROTIME = il->OLDTIME + il->PROSTEP;
                                }
                                il->STARTLOC = LOCATION[il->BLINE];
                                il->ENDLOC = LOCATION[il->BLINE + 1] - 1;
                                il->PS = InterpLocal::PS::RUN;
                                EXECUTE(il);
                                if (il->PS != InterpLocal::PS::BREAK) {
                                    PRINTSTATS(il);
                                }
                            }
                        }
                    } else {
                        fprintf(stdout, "Cannot Step Because Program is Terminated");
                    }
                } else {
                    fprintf(stdout, "Must Begin with Run Command");
                }
                break;
            case BREAKP:
                if (!SRCOPEN) {
                    fprintf(stdout, "Must Open a Program Source File First");
                    goto L200;
                }
                J = 0;
                for (I = 1; I <= BRKMAX; I++) {
                    if (il->BRKTAB[I] == -1) {
                        J = I;
                    }
                }
                if (J == 0) {
                    fprintf(stdout, "Too Many Breakpoints");
                } else {
                    strcpy(il->PROMPT, "At Line:  ");
                    K = NUM(il);
                    if (K < 0 || K > LNUM) {
                        fprintf(stdout, "Out of Bounds");
                    } else if (LOCATION[K + 1] == LOCATION[K] || !BREAKALLOW[K]) {
                        fprintf(stdout, "Breakpoints Must Be Set at Executable Lines");
                    } else {
                        il->BRKLINE[J] = K;
                        il->BRKTAB[J] = LOCATION[K];
                        il->NUMBRK++;
                        fprintf(stdout, "\n");
                    }
                }
                break;
            case EXIT2:
                if (iact != nullptr)
                    delete iact;
                fprintf(stdout, "TERMINATE C* SYSTEM\n");
                break;
            case VIEW:
                if (!SRCOPEN) {
                    fprintf(stdout, "Must Open a Program Source File First");
                    goto L200;
                }
                il->FIRST = 1;
                il->LAST = LNUM;
                GETRANGE(il->FIRST, il->LAST, il->ERR);
                if (il->ERR) {
                    fprintf(stdout, "Error in Range");
                    goto L200;
                }
                if (il->LAST > LNUM) {
                    il->LAST = LNUM;
                }
                if (il->FIRST > LNUM) {
                    il->FIRST = LNUM;
                }
                if (SRCOPEN) {
                    std::fseek(SRC, 0l, SEEK_SET);
                    for (K = 1; K < il->FIRST; K++) {
                        READLN(SRC);
                    }
                    for (K = il->FIRST; K <= il->LAST; K++) {
                        fprintf(stdout, "%4d", K);
                        fprintf(stdout, " ");
                        while (!eoln(SRC)) {
                            CH = (char)fgetc(SRC);
                            fputc(CH, stdout);
                        }
                        fprintf(stdout, "\n");
                    }
                } else {
                    fprintf(stdout, "There is no Program Source File open");
                    fprintf(stdout, "\n");
                }
                break;
            case CLEAR:
                if (!SRCOPEN) {
                    fprintf(stdout, "Must Open a Program Source File First");
                    goto L200;
                }
                REMOVEBL();
                if (ENDFLAG) {
                    fprintf(stdout, "Break or Trace? ");
                    READLINE();
                    if (ENDFLAG) {
                        goto L200;
                    }
                }
                if (!INWORD()) {
                    fprintf(stdout, "Error in Command");
                    goto L200;
                }
                if (strcmp(&ID[1], "BREAK         ") == 0 || strcmp(&ID[1], "B             ") == 0) {
                    strcpy(il->PROMPT, "From Line: ");
                    K = NUM(il);
                    if (K < 0 || K > LNUM) {
                        fprintf(stdout, "Not Valid Line Number");
                    } else {
                        for (I = 1; I <= BRKMAX; I++) {
                            if (il->BRKLINE[I] == K) {
                                il->BRKTAB[I] = -1;
                                il->BRKLINE[I] = -1;
                                il->NUMBRK--;
                            }
                        }
                        fprintf(stdout, "\n");
                    }
                } else if (strcmp(&ID[1], "TRACE         ") == 0 || strcmp(&ID[1], "T             ") == 0) {
                    strcpy(il->PROMPT, "Memory Lc: ");
                    K = NUM(il);
                    if (K < 0 || K > STMAX - 1) {
                        fprintf(stdout, "Not Valid Memory Location");
                    } else {
                        for (I = 1; I <= VARMAX; I++) {
                            if (il->TRCTAB[I].MEMLOC == K) {
                                il->TRCTAB[I].MEMLOC = -1;
                                il->NUMTRACE--;
                            }
                        }
                        fprintf(stdout, "\n");
                    }
                } else {
                    fprintf(stdout, "Error in Command");
                    goto L200;
                }
                break;
            case DISPLAYP:
            {
                if (!SRCOPEN)
                {
                    fprintf(stdout, "Must Open a Program Source File First");
                    goto L200;
                }
                if (TESTEND())
                {
                    if (il->NUMBRK > 0)
                    {
                        for (K = 1; K <= BRKMAX - 1; K++)
                        {
                            for (I = 1; I <= BRKMAX - K; I++)
                            {
                                if (il->BRKLINE[I] > il->BRKLINE[I + 1])
                                {
                                    J = il->BRKTAB[I];
                                    il->BRKTAB[I] = il->BRKTAB[I + 1];
                                    il->BRKTAB[I + 1] = J;
                                    J = il->BRKLINE[I];
                                    il->BRKLINE[I] = il->BRKLINE[I + 1];
                                    il->BRKLINE[I + 1] = J;
                                }
                            }
                        }
                        fprintf(stdout, "Breakpoints at Following Lines:\n");
                        for (I = 1; I <= BRKMAX; I++)
                        {
                            if (il->BRKLINE[I] >= 0)
                            {
                                fprintf(stdout, "%d\n", il->BRKLINE[I]);
                            }
                        }
                    }
                    if (il->NUMTRACE > 0)
                    {
                        fprintf(stdout, "\n");
                        fprintf(stdout, "List of Trace Variables:\n");
                        fprintf(stdout, "Variable Name             Memory Location\n");
                        for (I = 1; I <= VARMAX; I++)
                        {
                            if (il->TRCTAB[I].MEMLOC != -1)
                            {
                                fprintf(stdout, "   %s%11d\n", il->TRCTAB[I].NAME, il->TRCTAB[I].MEMLOC);
                            }
                        }
                    }
                    if (il->ALARMON)
                    {
                        fprintf(stdout, "\n");
                        fprintf(stdout, "Alarm is Set at Time %f\n", il->ALARMTIME);
                    }
                    if (TOPOLOGY != SHAREDSY)
                    {
                        fprintf(stdout, "\n");
                        fprintf(stdout, "Communication Link Delay: %d\n", il->TOPDELAY);
                        if (il->CONGESTION)
                        {
                            fprintf(stdout, "Congestion is On\n");
                        } else
                        {
                            fprintf(stdout, "Congestion is Off\n");
                        }
                    }
                    if (MPIMODE)
                    {
                        fprintf(stdout, "MPI Mode is On\n");
                    }
                    if (strlen(il->INPUTFNAME) != 0)
                    {
                        fprintf(stdout, "File for Program Data Input: %s\n", il->INPUTFNAME);
                    }
                    if (strlen(il->OUTPUTFNAME) != 0)
                    {
                        fprintf(stdout, "File for Program Data Output: %s\n", il->OUTPUTFNAME);
                    }
                    fprintf(stdout, "Listing File for your Source Program: ");
                    if (LISTDEF)
                    {
                        fprintf(stdout, "%s\n", il->LISTDEFNAME);
                    } else
                    {
                        fprintf(stdout, "%s\n", il->LISTFNAME);
                    }
                }
                break;
            }
            case PROFILE:
            {
                if (!SRCOPEN)
                {
                    fprintf(stdout, "Must Open a Program Source File First");
                    goto L200;
                }
                if (INWORD())
                {
                    if (strcmp(&ID[1], "OFF           ") == 0)
                    {
                        il->PROFILEON = false;
                    } else
                    {
                        fprintf(stdout, "Error in Command");
                        goto L200;
                    }
                } else
                {
                    il->FIRSTPROC = -1;
                    il->PROFILEON = false;
                    do
                    {
                        REMOVEBL();
                        if (ENDFLAG)
                        {
                            fprintf(stdout, "Process Range: ");
                            READLINE();
                        }
                        GETRANGE(il->FIRSTPROC, il->LASTPROC, il->ERR);
                    } while (il->ERR || il->FIRSTPROC == -1);
                    if (il->ERR)
                    {
                        fprintf(stdout, "Error in Range");
                        goto L200;
                    }
                    if (il->LASTPROC - il->FIRSTPROC >= (GUIMODE ? 1024 : 40))
                    {
                        fprintf(stdout, GUIMODE ? "Maximum of 1024 Processes Allowed in Profile"
                                                : "Maximum of 40 Processes Allowed in Profile");
                        goto L200;
                    }
                    strcpy(il->PROMPT, "Time Step:");
                    il->PROSTEP = NUM(il);
                    if (il->PROSTEP < 0)
                    {
                        fprintf(stdout, "Not Valid Time Step");
                        goto L200;
                    }
                    if (il->PROSTEP < 10)
                    {
                        fprintf(stdout, "Minimum Time Step is 10");
                        goto L200;
                    }
                    if (TESTEND())
                    {
                        il->PROFILEON = true;
                    }
                }
                fprintf(stdout, "\n");
                break;
            }
            case ALARM:
            {
                if (!SRCOPEN)
                {
                    fprintf(stdout, "Must Open a Program Source File First");
                    goto L200;
                }
                if (INWORD())
                {
                    if (strcmp(&ID[1], "OFF           ") == 0)
                    {
                        il->ALARMON = false;
                    } else
                    {
                        fprintf(stdout, "Error in Command");
                        goto L200;
                    }
                } else
                {
                    strcpy(il->PROMPT, "  Time:   ");
                    il->ALARMTIME = NUM(il);
                    if (il->ALARMTIME < 0)
                    {
                        fprintf(stdout, "Not a Valid Alarm Time");
                        goto L200;
                    }
                    il->ALARMON = true;
                    if (il->ALARMTIME > il->CLOCK)
                    {
                        il->ALARMENABLED = true;
                    } else
                    {
                        il->ALARMENABLED = false;
                    }
                }
                fprintf(stdout, "\n");
                break;
            }
            case TRACE:
            {
                if (!SRCOPEN)
                {
                    fprintf(stdout, "Must Open a Program Source File First");
                    goto L200;
                }
                GETVAR(il);
                if (il->ERR)
                {
                    goto L200;
                }
                if (il->OBJ != VARIABLE)
                {
                    fprintf(stdout, "Can Only Trace on Variables");
                    goto L200;
                }
                if (il->TYP == ARRAYS || il->TYP == RECS)
                {
                    fprintf(stdout, "Cannot Trace a Whole Array or Structure");
                    goto L200;
                }
                J = 0;
                for (I = 1; I <= VARMAX; I++)
                {
                    if (il->TRCTAB[I].MEMLOC == -1)
                    {
                        J = I;
                    }
                }
                if (J == 0)
                {
                    fprintf(stdout, "Too Many Trace Variables");
                    goto L200;
                }
                strcpy(il->TRCTAB[J].NAME, &il->VARNAME[1]);
                il->TRCTAB[J].MEMLOC = il->ADR;
                il->NUMTRACE++;
                fprintf(stdout, "\n");
                break;
            }
            case WRVAR:
            {
                if (!SRCOPEN)
                {
                    fprintf(stdout, "Must Open a Program Source File First");
                    goto L200;
                }
                GETVAR(il);
                if (il->ERR)
                {
                    goto L200;
                }
                if (strcmp(&ID[1], "MPI_BUFFER    ") == 0)
                {
                    WRMPIBUF(il, K);
                    goto L200;
                }
                if (il->OBJ == KONSTANT)
                {
                    switch (il->TYP)
                    {
                        case REALS:
                            fprintf(stdout, "%f\n", CONTABLE[il->ADR]);
                            break;
                        case INTS:
                            fprintf(stdout, "%d\n", il->ADR);
                            break;
                        case BOOLS:
                            if (il->ADR == 0)
                            {
                                fprintf(stdout, "false");
                            } else
                            {
                                fprintf(stdout, "true");
                            }
                            break;
                        case CHARS:
                            fprintf(stdout, "%c\n", il->ADR);
                            break;
                        default:
                            break;
                    }
                    goto L200;
                }
                il->TEMP = false;
                il->LINECNT = 0;
                if (il->TYP == ARRAYS)
                {
                    fprintf(stdout, "Index Range: ");
                    READLINE();
                    il->FIRST = ATAB[il->REF].LOW;
                    il->LAST = ATAB[il->REF].HIGH;
                    GETRANGE(il->FIRST, il->LAST, il->ERR);
                    if (il->ERR)
                    {
                        fprintf(stdout, "Error in Range");
                        goto L200;
                    }
                    if (il->FIRST < ATAB[il->REF].LOW || il->LAST > ATAB[il->REF].HIGH)
                    {
                        fprintf(stdout, "Array Bounds Exceeded");
                        goto L200;
                    }
                    il->ADR = il->ADR + (il->FIRST - ATAB[il->REF].LOW) * ATAB[il->REF].ELSIZE;
                    for (I = il->FIRST; I <= il->LAST; I++)
                    {
                        if (!il->TEMP)
                        {
                            fprintf(stdout, "%d", I);
                            fprintf(stdout, "--> ");
                            PARTWRITE(il, 10, ATAB[il->REF].ELTYP, ATAB[il->REF].ELREF, il->ADR, il->TEMP);
                            il->ADR = il->ADR + ATAB[il->REF].ELSIZE;
                        }
                    }
                } else
                {
                    PARTWRITE(il, 1, il->TYP, il->REF, il->ADR, il->TEMP);
                }
                break;
            }
            case PSTATUS:
            {
                if (!il->INITFLAG)
                {
                    std::cout << "Must Run Program First" << std::endl;
                    goto L200;
                }
                I = 0;
                J = il->NEXTID - 1;
                GETRANGE(I, J, il->TEMP);
                il->TEMP = false;
                if (il->TEMP)
                {
                    std::cout << "Error in Range" << std::endl;
                    goto L200;
                }
                if (TESTEND())
                {
                    std::cout << "   PROCESS #   " << "FUNCTION   " << "    LINE NUMBER " << " STATUS"
                              << "   PROCESSOR" << std::endl;
                    il->PTEMP = il->ACPHEAD;
                    do
                    {
                        if (il->PTEMP->PDES->PID >= I &&
                                il->PTEMP->PDES->PID <= J &&
                                il->PTEMP->PDES->STATE != PROCESSDESCRIPTOR ::STATE::TERMINATED)
                        {
                            if (il->PTEMP->PDES->PID < 10)
                            {
                                std::cout << "       " << il->PTEMP->PDES->PID;
                            } else if (il->PTEMP->PDES->PID < 100)
                            {
                                std::cout << "      " << il->PTEMP->PDES->PID;
                            } else if (il->PTEMP->PDES->PID < 1000)
                            {
                                std::cout << "     " << il->PTEMP->PDES->PID;
                            } else if (il->PTEMP->PDES->PID < 10000)
                            {
                                std::cout << "    " << il->PTEMP->PDES->PID;
                            } else if (il->PTEMP->PDES->PID < 100000)
                            {
                                std::cout << "   " << il->PTEMP->PDES->PID;
                            } else
                            {
                                std::cout << "  " << il->PTEMP->PDES->PID;
                            }
                            il->LEVEL = LMAX;
                            while (il->PTEMP->PDES->DISPLAY[il->LEVEL] == -1)
                            {
                                il->LEVEL = il->LEVEL - 1;
                            }
                            il->H1 = il->PTEMP->PDES->DISPLAY[il->LEVEL];
                            il->INX = il->S[il->H1 + 4];
                            while (TAB[il->INX].NAME[1] == '*')
                            {
                                il->H1 = il->S[il->H1 + 3];
                                il->INX = il->S[il->H1 + 4];
                            }
                            if (il->LEVEL == 1)
                            {
                                std::cout << "        " << "MAIN          ";
                            } else
                            {
                                std::cout << "        " << TAB[il->INX].NAME;
                            }
                            if (il->PTEMP->PDES->PID == il->CURPR->PID)
                            {
                                std::cout << std::setw(7) << GETLNUM(il->PTEMP->PDES->PC);
                            } else
                            {
                                std::cout << std::setw(7) << GETLNUM(il->PTEMP->PDES->PC - 1);
                            }
                            std::cout << "      ";
                            switch (il->PTEMP->PDES->STATE)
                            {
                                case PROCESSDESCRIPTOR::STATE::READY:
                                    std::cout << "READY   ";
                                    break;
                                case PROCESSDESCRIPTOR::STATE::RUNNING:
                                    std::cout << "RUNNING ";
                                    break;
                                case PROCESSDESCRIPTOR::STATE::BLOCKED:
                                    std::cout << "BLOCKED ";
                                    break;
                                case PROCESSDESCRIPTOR::STATE::DELAYED:
                                    std::cout << "DELAYED ";
                                    break;
                                case PROCESSDESCRIPTOR::STATE::SPINNING:
                                    std::cout << "SPINNING";
                                    break;
                                default:
                                    break;
                            }
                            std::cout << std::setw(6) << il->PTEMP->PDES->PROCESSOR << std::endl;
                        }
                        il->PTEMP = il->PTEMP->NEXT;
                    } while (il->PTEMP != il->ACPHEAD);
                }
                break;
            }
            case PTIME:
            {
                if (!SRCOPEN)
                {
                    std::cout << "Must Open a Program Source File First" << std::endl;
                    goto L200;
                }
                REMOVEBL();
                if (TESTEND())
                {
                    std::cout << "Since Start of Program:" << std::endl;
                    std::cout << "     Elapsed Time:  " << il->CLOCK << std::endl;
                    std::cout << "     Number of Processors Used:  " << il->USEDPROCS << std::endl;
                    if (il->CLOCK > 0)
                    {
                        il->SPEED = il->SEQTIME / il->CLOCK;
                        fprintf(STDOUT, "     Speedup:  %6.2f\n\n", il->SPEED);
                    }
                    if (il->OLDTIME != 0)
                    {
                        il->R1 = il->CLOCK - il->OLDTIME;
                        il->R2 = il->SEQTIME - il->OLDSEQTIME;
                        std::cout << "Since Last Breakpoint:" << std::endl;
                        std::cout << "     Elapsed Time:  " << il->R1 << std::endl;
                        if (il->R1 > 0)
                        {
                            il->SPEED = il->R2 / il->R1;
                            fprintf(STDOUT, "     Speedup:  %6.2f\n", il->SPEED);
                        }
                    }
                }
                break;
            }
            case UTIL:
            {
                if (!SRCOPEN)
                {
                    std::cout << "Must Open a Program Source File First" << std::endl;
                    goto L200;
                }
                il->FIRST = 0;
                il->LAST = HIGHESTPROCESSOR + 1;
                GETRANGE(il->FIRST, il->LAST, il->ERR);
                if (il->ERR)
                {
                    std::cout << "Error in Processor Range" << std::endl;
                    goto L200;
                }
                if (TESTEND())
                {
                    il->R1 = il->CLOCK - il->OLDTIME;
                    std::cout << "                  PERCENT UTILIZATION" << std::endl;
                    std::cout << "PROCESSOR    SINCE START    SINCE LAST BREAK" << std::endl;
                    for (I = il->FIRST; I <= il->LAST; I++)
                    {
                        if (il->PROCTAB[I].STATUS != PROCTAB::STATUS::NEVERUSED || il->LAST <= HIGHESTPROCESSOR)
                        {
                            std::cout << std::setw(6) << I << "    " <<
                            std::setw(9) << std::floor(il->PROCTAB[I].VIRTIME / il->CLOCK * 100) << "     ";
                            if (il->R1 > 0)
                            {
                                il->H1 = std::floor(il->PROCTAB[I].BRKTIME / il->R1 * 100);
                            } else
                            {
                                il->H1 = 100;
                            }
                            if (il->H1 > 100)
                            {
                                il->H1 = 100;
                            }
                            std::cout << std::setw(12) << il->H1 << std::endl;
                        }
                    }
                }
                break;
            }
            case CDELAY:
            {
                if (!SRCOPEN)
                {
                    std::cout << "Must Open a Program Source File First" << std::endl;
                    goto L200;
                }
                if (TOPOLOGY == SHAREDSY)
                {
                    std::cout << "Not allowed in shared memory multiprocessor" << std::endl;
                } else
                {
                    strcpy(il->PROMPT, "   Size:  ");
                    K = NUM(il);
                    if (K < 0)
                    {
                        std::cout << "Invalid Communication Delay" << std::endl;
                    } else
                    {
                        il->TOPDELAY = K;
                    }
                }
                break;
            }
            case CONGEST:
            {
                if (!SRCOPEN)
                {
                    std::cout << "Must Open a Program Source File First" << std::endl;
                    goto L200;
                }
                if (TOPOLOGY == SHAREDSY)
                {
                    std::cout << "Not allowed in shared memory multiprocessor" << std::endl;
                } else
                {
                    if (INWORD())
                    {
                        if (strcmp(&ID[1], "ON            ") == 0)
                        {
                            il->CONGESTION = true;
                        } else if (strcmp(&ID[1], "OFF           ") == 0)
                        {
                            il->CONGESTION = false;
                        } else
                        {
                            std::cout << R"("ON" or "OFF" Missing)" << std::endl;
                        }
                    } else
                    {
                        std::cout << R"("ON" or "OFF" Missing)" << std::endl;
                    }
                }
                break;
            }
            case VARY:
            {
                if (INWORD())
                {
                    if (strcmp(&ID[1], "ON            ") == 0)
                    {
                        il->VARIATION = true;
                    } else if (strcmp(&ID[1], "OFF           ") == 0)
                    {
                        il->VARIATION = false;
                    } else
                    {
                        std::cout << R"("ON" or "OFF" Missing)" << std::endl;
                    }
                } else
                {
                    std::cout << R"("ON" or "OFF" Missing)" << std::endl;
                }
                break;
            }
            case HELP:
            {
                std::cout << "The following commands are available:" << std::endl;
                std::cout << std::endl;
                std::cout << "*OPEN filename - Open and Compile your program source file" << std::endl;
                std::cout << "*RUN - Initialize and run the program from the beginning" << std::endl;
                std::cout << "*CLOSE - Close your program source file to allow editing" << std::endl;
                std::cout << "*EXIT - Terminate the C* system" << std::endl;
                std::cout << std::endl;
                std::cout << "*LIST = filename - Change the source program listing file to \"filename\""
                          << std::endl;
                std::cout << "*INPUT = filename - Use \"filename\" for source program input" << std::endl;
                std::cout << "*OUTPUT = filename - Use \"filename\" for source program output" << std::endl;
                std::cout << "*VIEW n:m - List program source lines n through m" << std::endl;
                std::cout << std::endl;
                std::cout << "*BREAK n - Set a breakpoint at program line n" << std::endl;
                std::cout << "*CLEAR BREAK n - Clear the breakpoint from line n" << std::endl;
                std::cout << "*CONTINUE - Continue program execution after a breakpoint" << std::endl;
                std::cout << "*STATUS p:q - Display status of processes p through q" << std::endl;
                std::cout << "*STEP n - Continue execution for n lines in current STEP process" << std::endl;
                std::cout << "*STEP PROCESS p - Set current STEP process number to p" << std::endl;
                std::cout << "*WRITE p name - Write out value of variable \"name\" in process p" << std::endl;
                std::cout << "*TRACE p name - Make variable \"name\" a trace variable" << std::endl;
                std::cout << "*CLEAR TRACE m - Clear the trace from memory location m" << std::endl;
                std::cout << "*DISPLAY - Display list of breakpoints, trace variables, and alarm" << std::endl;
                std::cout << std::endl;
                std::cout << "*TIME - Show elapsed time since start of program and since last break" << std::endl;
                std::cout << "*UTILIZATION p:q - Give utilization percentage for processors p to q" << std::endl;
                std::cout << "*PROFILE p:q t - Set utilization profile to be generated for" << std::endl;
                std::cout << "                    processes p to q every t time units" << std::endl;
                std::cout << "*PROFILE OFF - Turn off profile" << std::endl;
                std::cout << "*ALARM t - Set alarm to go off at time t" << std::endl;
                std::cout << "*ALARM OFF - Disable alarm from going off in future" << std::endl;
                std::cout << std::endl;
                std::cout << "*VARIATION ON (OFF) - Turn variation option on (off)" << std::endl;
                std::cout << "*CONGESTION ON (OFF) - Turn congestion option on (off)" << std::endl;
                std::cout << "*DELAY d - Set the basic communication delay to d time units" << std::endl;
                std::cout << "*RESET - Reset all debugger settings to original default values" << std::endl;
                std::cout << "*MPI ON (OFF) - Turn Message-Passing Interface mode on (off)" << std::endl;
                std::cout << "*VERSION - Display information about this version of C*" << std::endl;
                std::cout << "*SHORTCUTS - Show a list of shortcuts for frequently used commands" << std::endl;
                std::cout << "*HELP - Show a complete list of commands" << std::endl;
                break;
            }
            case WRCODE:
            {
                if (!SRCOPEN)
                {
                    std::cout << "Must Open a Program Source File First" << std::endl;
                    goto L200;
                }
                il->FIRST = 1;
                il->LAST = LNUM;
                GETRANGE(il->FIRST, il->LAST, il->ERR);
                if (il->ERR)
                {
                    std::cout << "Error in Range" << std::endl;
                    goto L200;
                }
                if (il->LAST > LNUM)
                {
                    il->LAST = LNUM;
                }
                // each instruction with its address and name (docs/opcodes.md explains them)
                fprintf(STDOUT, "LINE NUMBER  ADDRESS  OPCODE  NAME                  X     Y\n");
                for (I = il->FIRST; I <= il->LAST; I++)
                {
                    fprintf(STDOUT, "%7d    ", I);
                    if (LOCATION[I] == LOCATION[I + 1])
                        fputc('\n', STDOUT);
                    for (J = LOCATION[I]; J <= LOCATION[I + 1] - 1; J++)
                    {
                        const char *name = (CODE[J].F >= 0 && CODE[J].F < 128 && opcodes[CODE[J].F])
                                               ? opcodes[CODE[J].F] : "?";
                        if (J > LOCATION[I])
                            fprintf(STDOUT, "           ");
                        fprintf(STDOUT, "%7d  %6d  %-18s%6d%6d\n", J, CODE[J].F, name, CODE[J].X, CODE[J].Y);
                    }
                }
                fputc('\n', STDOUT);
                break;
            }
            case STACK:
            {
                if (!SRCOPEN)
                {
                    std::cout << "Must Open a Program Source File First" << std::endl;
                    goto L200;
                }
                il->FIRST = -1;
                il->LAST = -1;
                GETRANGE(il->FIRST, il->LAST, il->ERR);
                if (il->ERR || il->FIRST < 0)
                {
                    std::cout << "Error in Range" << std::endl;
                    goto L200;
                }
                std::cout << "STACK ADDRESS" << "   VALUE" << std::endl;
                for (I = il->FIRST; I <= il->LAST; I++)
                {
                    std::cout << I << "   " << il->S[I] << std::endl;
                }
                std::cout << std::endl;
                break;
            }
            case OPENF:
            {
                if (SRCOPEN)
                {
                    std::cout << "You Must Close Current Source Program First" << std::endl;
                    std::cout << std::endl;
                    goto L200;
                }
                INFNAME();
                SRC = fopen(FNAME, "r");
                if (SRC == nullptr)
                {
                    std::cout << "Cannot Open Your Program Source File" << std::endl;
                    std::cout << std::endl;
                    goto L200;
                }
                LIS = openListing(il);
                if (LIS == nullptr)
                {
                    std::cout << "Cannot Open the Program Listing File " << il->LISTFNAME << std::endl;
                    fclose(SRC);
                    std::cout << std::endl;
                    goto L200;
                }
                if (INPUTFILE)
                {
                    FILE *inp = fopen(il->INPUTFNAME, "r");
                    if (!inp)
                    {
                        fprintf(stdout, "Cannot Open the Input File %s\n", il->INPUTFNAME);
                        fclose(SRC);
                        std::cout << std::endl;
                        goto L200;
                    }
                    fclose(inp);
                }
                if (OUTPUTFILE)
                {
                    FILE *outp = fopen(il->OUTPUTFNAME, "w");
                    if (outp == nullptr)
                    {
                        std::cout << "Cannot Open the Output File " << il->OUTPUTFNAME << std::endl;
                        fclose(SRC);
                        std::cout << std::endl;
                        goto L200;
                    }
                    fclose(outp);
                }
                INITCOMPILER();
                strcpy(PROGNAME, "PROGRAM       ");
                MAINFUNC = -1;
                BLOCK(DECLBEGSYS, false, 1, Tx);
                if (SY != EOFSY)
                    ERROR(22);
                if (BTAB[2].VSIZE + WORKSIZE > STMAX)
                    ERROR(49);
                if (MAINFUNC < 0)
                    ERROR(100);
                else
                {
                    if (MPIMODE)
                    {
                        EMIT(9);
                        EMIT1(18, MAINFUNC);
                        EMIT1(19, BTAB[TAB[MAINFUNC].REF].PSIZE - 1);
                        EMIT(69);
                    }
                    EMIT1(18, MAINFUNC);
                    EMIT1(19, BTAB[TAB[MAINFUNC].REF].PSIZE - 1);
                }
                EMIT(31);
                il->ENDLOC = LC;
                LOCATION[LNUM + 1] = LC;
                std::cout << std::endl;
                if (ERRS.none())
                {
                    fprintf(STDOUT, "\n%s Successfully Compiled\n", FNAME);
                    SRCOPEN = true;
                    if (code_list)
                        dumpCode();
                    if (block_list)
                        dumpBlocks();
                    if (symbol_list)
                        dumpSymbols();
                    if (array_list)
                        dumpArrays();
                    if (real_list)
                    {
                        dumpReals();
                        dumpStrings();
                    }
                } else
                {
                    ERRORMSG();
                    std::cout << std::endl;
                    fclose(SRC);
                    std::cout << "PROGRAM SOURCE FILE IS NOW CLOSED TO ALLOW EDITING" << std::endl;
                }
                std::cout << std::endl;
                std::cout << "To View a Complete Program Listing, See File " << il->LISTFNAME << std::endl;
                fclose(LIS);
                break;
            }
            case CLOSEF:
            {
                if (SRCOPEN)
                {
                    SRCOPEN = false;
                    fprintf(STDOUT, "\nYou can now modify your Program Source File\n");
                    for (I = 1; I <= BRKMAX; ++I)
                    {
                        il->BRKTAB[I] = -1;
                        il->BRKLINE[I] = -1;
                    }
                    il->NUMBRK = 0;
                    il->NUMTRACE = 0;
                    for (I = 1; I <= VARMAX; ++I)
                    {
                        il->TRCTAB[I].MEMLOC = -1;
                    }
                    FREEPROCTAB(il);
                    if (OUTPUTOPEN)
                    {
                        fclose(OUTP);
                        OUTPUTOPEN = false;
                    }
                    if (INPUTOPEN)
                    {
                        fclose(INP);
                        INPUTOPEN = false;
                    }
                } else
                {
                    std::cout << "No Program Source File is open" << std::endl;
                }
                std::cout << std::endl;
                break;
            }
            case INPUTF:
            {
                EQINFNAME();
                if (INPUTOPEN)
                {
                    fclose(INP);
                }
                if (0 == strlen(FNAME))
                {
                    INPUTFILE = false;
                    INPUTOPEN = false;
                } else
                {
                    FILE *inp = fopen(FNAME, "r");
                    if (inp == nullptr)
                    {
                        std::cout << "Cannot Open This Input File" << std::endl;
                        std::cout << std::endl;
                    } else
                    {
                        fclose(inp);
                        INPUTFILE = true;
                        strcpy(il->INPUTFNAME, FNAME);
                        INPUTOPEN = false;
                        MUSTRUN = true;
                    }
                }
                break;
            }
            case OUTPUTF:
            {
                EQINFNAME();
                if (OUTPUTOPEN)
                {
                    fclose(OUTP);
                }
                if (0 == strlen(FNAME))
                {
                    OUTPUTFILE = false;
                    OUTPUTOPEN = false;
                } else
                {
                    FILE *outp = fopen(FNAME, "w");
                    if (outp == nullptr)
                    {
                        std::cout << "Cannot Open This Output File" << std::endl;
                        std::cout << std::endl;
                    } else
                    {
                        fclose(outp);
                        OUTPUTFILE = true;
                        strcpy(il->OUTPUTFNAME, FNAME);
                        OUTPUTOPEN = false;
                        MUSTRUN = true;
                    }
                }
                break;
            }
            case LIST:
            {
                EQINFNAME();
                if (0 == strlen(FNAME))
                {
                    LISTDEF = true;
                    strcpy(il->LISTFNAME, il->LISTDEFNAME);
                    FILE *lis = fopen(il->LISTDEFNAME, "w");
                    if (lis == nullptr)
                    {
                        std::cout << "Cannot write " << il->LISTDEFNAME
                                  << " in this folder; OPEN will write the listing to the temporary folder" << std::endl;
                        std::cout << std::endl;
                    } else
                    {
                        fclose(lis);
                    }
                } else
                {
                    FILE *lis = fopen(FNAME, "w");
                    if (lis == nullptr)
                    {
                        std::cout << "Cannot Open This Listing File" << std::endl;
                        std::cout << std::endl;
                    } else
                    {
                        fclose(lis);
                        LISTDEF = false;
                        strcpy(il->LISTFNAME, FNAME);
                    }
                }
                break;
            }
            case RESETP:
            {
                INITINTERP(il);
                if (!SRCOPEN)
                {
                    MPIMODE = false;
                }
                std::cout << "All Debugger Settings are now reset to Default values" << std::endl;
                break;
            }
            case ERRC:
            {
                std::cout << "INVALID COMMAND" << ":" << &ID[1] << ":" << std::endl;
                break;
            }
            case SHORT:
            {
                std::cout << std::endl;
                std::cout << "The following Command Keywords may be abbreviated using only the first letter:"
                          << std::endl;
                std::cout << std::endl;
                std::cout << "   ALARM" << std::endl;
                std::cout << "   BREAK" << std::endl;
                std::cout << "   CONTINUE" << std::endl;
                std::cout << "   DISPLAY" << std::endl;
                std::cout << "   EXIT" << std::endl;
                std::cout << "   HELP" << std::endl;
                std::cout << "   OPEN" << std::endl;
                std::cout << "   PROFILE" << std::endl;
                std::cout << "   RUN" << std::endl;
                std::cout << "   STEP" << std::endl;
                std::cout << "   TRACE" << std::endl;
                std::cout << "   UTILIZATION" << std::endl;
                std::cout << "   VIEW" << std::endl;
                std::cout << "   WRITE" << std::endl;
                std::cout << std::endl;
                break;
            }
            case MPI:
            {
                if (SRCOPEN)
                {
                    std::cout << "You Must Close Your Source Program before changing MPI Mode" << std::endl;
                } else
                {
                    if (INWORD())
                    {
                        if (strcmp(&ID[1], "ON            ") == 0)
                        {
                            MPIMODE = true;
                        } else if (strcmp(&ID[1], "OFF           ") == 0)
                        {
                            MPIMODE = false;
                        } else
                        {
                            std::cout << R"("ON" or "OFF" Missing)" << std::endl;
                        }
                    } else
                    {
                        std::cout << R"("ON" or "OFF" Missing)" << std::endl;
                    }
                }
                break;
            }
            case VERSION:
            {
                std::cout << std::endl;
                std::cout << "  C* COMPILER AND PARALLEL COMPUTER SIMULATION SYSTEM" << std::endl;
                std::cout << "            C* 2027: VERSION 2.3c++, CS610 EDITION" << std::endl;
                std::cout << std::endl;
                std::cout << "The C* programming language was created from the C programming" << std::endl;
                std::cout << "language by adding a few basic parallel programming primitives." << std::endl;
                std::cout << "This version also runs CUDA kernels on a simulated Tesla T4 GPU" << std::endl;
                std::cout << "and has a graphical workbench (start it with  cstar --gui)." << std::endl;
                std::cout << "The following features of standard C are not implemented:" << std::endl;
                std::cout << std::endl;
                std::cout << "1. Union Data Types" << std::endl;
                std::cout << "2. Enumeration Types" << std::endl;
                std::cout << "3. Bitwise Operators:" << std::endl;
                std::cout << "      left shift, right shift, " << std::endl;
                std::cout << "      bitwise complement, bitwise and, bitwise or, exclusive or" << std::endl;
                std::cout << "4. C++ style comments (//); use /* ... */" << std::endl;
                std::cout << std::endl;
                std::cout << "Supported since version 2.3: the conditional operator (i >= 0 ? i : 0)," << std::endl;
                std::cout << "indexing a pointer (for \"int *ip;\", ip[n] means *(ip + n))," << std::endl;
                std::cout << "#include \"file\" of C* source, memcpy, and #define before ARCHITECTURE." << std::endl;
                std::cout << std::endl;
                std::cout << std::endl;
                break;
            }
            default:
                break;
            }
            L200:;
        } while (il->COMMLABEL != EXIT2);
        free(il->S);
        free(il->SLOCATION);
        free(il->STARTMEM);
        free(il->RS);
        free(il->LINK);
        free(il->VALUE);
        free(il->RVALUE);
        free(il->DATE);
        free(il->SENDER);
        FREEPROCTAB(il);
    }
}
