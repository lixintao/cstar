// interp_internal.h -- declarations shared by the files of the C* simulator shell and
// run-time services: commands.cpp, variables.cpp, memory.cpp, runtime.cpp.
#ifndef CSTAR_INTERP_INTERNAL_H
#define CSTAR_INTERP_INTERNAL_H
#include <iostream>
#include <iomanip>
#include <cmath>
#include <cstdio>
#include <cstring>
#include "cs_global.h"
#include "cs_compile.h"
#include "cs_errors.h"
#include "cs_interpret.h"
#include "cs_PreBuffer.h"
#include "ProcessDescriptor.h"

#include "Interactive.h"

#ifdef _WIN32
#include <io.h>
#define IS_TERMINAL _isatty(_fileno(stdin))
#undef ERROR
#else
#include <unistd.h>
#define IS_TERMINAL isatty(STDIN_FILENO)
#endif

#define COMMLINKTIME 10  // time for one message hop (default of the command DELAY)
#define COMMAX 30        // commands
namespace Cstar
{
    // ---- displays.cpp ----
    extern const char *opcodes[128];   // instruction names
    void dumpCode();
    void dumpSymbols();
    void dumpArrays();
    void dumpBlocks();
    void dumpReals();
    void dumpStrings();
    void dumpDeadlock(InterpLocal *);

    // ---- the compiler ----
    void BLOCK(SYMSET, bool, int, int);
    extern bool interactive;

    void EXECUTE(InterpLocal *il);               // execute.cpp
    void GPURESET(InterpLocal *il);              // cuda.cpp: an idle GPU at the start of a run
    void GPUREPORT(InterpLocal *il, FILE *out);  // cuda.cpp: GPU summary at the end of a run
    bool FREEBLOCK(InterpLocal *il, int ADDR);   // memory.cpp

    extern int MAINFUNC;                 // TAB index of main, or -1
    extern ALFA PROGNAME;
    extern char FNAME[FILMAX + 1];       // the file name in a command (INFNAME)
    extern double XR;                    // state of the random numbers of VARIATION

    // What PARTWRITE prints: the value of type (PTYP, PREF) at address START + PADR.
    struct PartwriteLocal
    {
        InterpLocal *il;
        int START;
        TYPES PTYP;
        INDEX PREF;
        int PADR;
        bool DONE;
    };

    // ---- functions of commands.cpp, variables.cpp, memory.cpp, runtime.cpp ----
    void showCodeList(bool flg);
    void showBlockList(bool flg);
    void showSymbolList(bool flg);
    void showArrayList(bool flg);
    void showRealList(bool flg);
    void QUALIFY(InterpLocal *il);
    bool INCRLINE(InterpLocal *il);
    void ARRAYWRITE(struct PartwriteLocal *pl);
    void RECORDWRITE(PartwriteLocal *pl);
    void CHANNELWRITE(PartwriteLocal *pl);
    void SCALARWRITE(PartwriteLocal *pl);
    void PNTWRITE(PartwriteLocal *pl);
    void PARTWRITE(InterpLocal *il, int START, TYPES PTYP, INDEX PREF, int PADR, bool &DONE);
    void WRMPIBUF(InterpLocal *il, int PNUM);
    void INITCOMMANDS();
    bool eoln(FILE *inf);
    void INITINTERP(InterpLocal *il);
    void GETVAR(InterpLocal *il);
    void READLN(FILE *input);
    void READLINE();
    double RANDGEN();
    void CONVERT();
    void NEXTCHAR();
    void REMOVEBL();
    bool INWORD();
    bool GETNUM();
    void INFNAME();
    void EQINFNAME();
    void GETRANGE(int &FIRST, int &LAST, bool &ERR);
    int GETLNUM(int PC);
    void PRINTSTATS(InterpLocal *il);
    void REPORTUNREAD(InterpLocal *il, FILE *DEST);
    int FIND(InterpLocal *il);
    int FINDFRAME(InterpLocal *il, int LENGTH);
    void RELEASE(InterpLocal *il, int BASE, int LENGTH);
    int ITOB(int I);
    int BTOI(bool B);
    int NUM(InterpLocal *il);
    void INITPROCTAB(InterpLocal *il);
    void FREEPROCTAB(InterpLocal *il);
    void INITIALIZE(InterpLocal *il);
    bool TESTEND();
    void INTERPRET();
    extern ALFA COMTAB[COMMAX + 1];
    extern ALFA ABBREVTAB[COMMAX + 1];
    extern COMTYP COMJMP[COMMAX + 1];
    extern PreBuffer *prebuf;
    extern Interactive *iact;
    extern void (*readCommand)();
    void GUIREADLINE();
    extern InterpLocal InterpretLocal;
}
#endif
