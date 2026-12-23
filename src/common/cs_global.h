// cs_global.h -- Types and variables shared by the compiler and the interpreter: an instruction
// (ORDER) and the code array CODE, identifiers (ALFA), object kinds (OBJECTS),
// the listing and input/output files.
//
// Created by Dan Evans on 1/1/24.
#ifndef CSTAR_CS_GLOBAL_H
#define CSTAR_CS_GLOBAL_H
#include <fstream>
#include <iostream>
#include <vector>
#include <string>
#include <map>
#include <set>
#include "cs_defines.h"
namespace Cstar
{

    // ---- files ----
    inline FILE *SRC;     // the program
    inline FILE *INSRC;   // the current #include file
    inline FILE *LIS;     // the listing
    inline FILE *INP;     // input of the program, when it is a file (command INPUT)
    inline FILE *OUTP;    // output of the program, when it is a file (command OUTPUT)
    inline FILE *STDIN;   // the terminal, or what stands for it
    inline FILE *STDOUT;
    inline bool INPUTFILE, OUTPUTFILE;  // the program reads a file; writes a file
    inline bool INPUTOPEN, OUTPUTOPEN;  // that file is open
    inline bool SRCOPEN;  // a program is open and compiled
    inline bool MUSTRUN;  // CONTINUE and STEP must wait for a RUN
    inline bool LISTDEF;  // the listing has its default name
    inline bool ENDFLAG;  // the end of the command line was reached
    inline int LNUM;      // number of the current source line

    // One instruction of the stack machine: opcode F with operands X and Y.  What each opcode
    // does: docs/opcodes.md.  Usually X is a nesting level or a size, and Y an offset, a constant,
    // a table index or a jump target.
    struct ORDER
    {
        int F;
        int X;
        int Y;
    };
    // What an identifier stands for: a constant (#define), variable (or parameter), type name,
    // void function, function with a result, struct field, struct tag.
    enum OBJECTS
    {
        KONSTANT, VARIABLE, TYPE1, PROZEDURE, FUNKTION, COMPONENT, STRUCTAG
    };

    // The compiler's display: DISPLAY[l] is the BTAB index of the open block at level l; LOC
    // searches these blocks from the inside out.  (At run time every process has a display of
    // its own, PROCESSDESCRIPTOR::DISPLAY, which holds frame addresses instead.)
    inline int DISPLAY[LMAX + 1];

    // ALFA holds an identifier of up to ALNG characters, blank padded. Some code fills it
    // 1-based (ID[1..ALNG]), so it has room for ALNG characters at either base plus a
    // terminating NUL; without the extra byte strcmp(&ID[1], ...) read past the end.
    typedef char ALFA[ALNG + 2];
    // The names as written in the source, for the long names that LONGNAME shortened (key: the
    // stored ALNG characters); used where a name is shown to the user (e.g. the GPU trace).
    inline std::map<std::string, std::string> &SOURCENAMES()
    {
        static std::map<std::string, std::string> names;
        return names;
    }

    // an identifier longer than ALNG characters is stored as its first ALNG - 5
    // characters, '~' and four characters of a hash of the whole name.  So names that only
    // differ after the 14th character (cudaMemcpyHostToDevice, cudaMemcpyHostToHost) stay
    // different.  FULL is the upper-case name; the ALNG
    // characters are written to DEST (no terminating NUL).
    inline void LONGNAME(char *DEST, const std::string &FULL)
    {
        const char *digits = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ";
        unsigned int h = 2166136261u;          // FNV-1a
        for (char c : FULL)
            h = (h ^ (unsigned char)c) * 16777619u;
        for (int k = 0; k < ALNG - 5; k++)
            DEST[k] = FULL[k];
        DEST[ALNG - 5] = '~';
        for (int k = ALNG - 1; k >= ALNG - 4; k--)
        {
            DEST[k] = digits[h % 36];
            h /= 36;
        }
    }
    typedef int INDEX;

    // ---- the compiled program ----
    inline ORDER CODE[CMAX + 1];             // the instructions
    inline double CONTABLE[RCMAX + 1];       // the float constants (opcode 87)
    // LOCATION[n]: address of the first instruction of source line n.
    inline std::vector<int> LOCATION(LINELIMIT + 1);
    // BREAKALLOW[n]: a breakpoint may be set on line n.
    inline std::vector<bool> BREAKALLOW(LINELIMIT + 1);

    // ---- state of the compiler ----
    // BREAKLOC[k]: the last break jump of the k-th enclosing loop or switch, the head of a
    // list (FIXBREAKS); BREAKPNT: how many loops and switches are open.
    inline std::vector<int> BREAKLOC(LOOPMAX + 1);
    inline int BREAKPNT;
    inline bool OKBREAK;      // breakpoints are allowed here (inside a function)

    // ---- the symbol just read (INSYMBOL) ----
    inline ALFA ID;      // a name
    inline int INUM;     // value of an int or char constant; for a string, its start in STAB
    inline double RNUM;  // value of a float constant
    inline int SLENG;    // length of a string
    inline char CH;      // the next character

    void EMIT(int FCT);
    void EMIT1(int FCT, int B);
    void EMIT2(int FCT, int A, int B);
}

#endif //CSTAR_CS_GLOBAL_H
