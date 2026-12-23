// cs_compile.h -- The compiler's data: scanner state (SY, ID, LINE), the symbol tables TAB,
// ATAB, BTAB, CTAB, the keyword table, symbol sets, and the ARCHITECTURE.
//
// Created by Dan Evans on 1/7/24.
#ifndef CSTAR_CS_COMPILE_H
#define CSTAR_CS_COMPILE_H
#include <string>
#include <bitset>

#include "cs_defines.h"
namespace Cstar
{
    // The scanner's position.  LINE holds the current program line (LINE2 the line of an
    // #include file); CC (CC2) is the next character in it, LL (LL2) its length.
    inline int SYMCNT;    // symbols read on the current line
    inline int EXECNT;    // of these, symbols that can start or be part of a statement
    inline int EOFCOUNT;  // times the end of the file was read
    inline int SAVESYMCNT, SAVEXECNT;  // saved while an #include is read
    inline bool MPIMODE;  // the program includes mpi.h (or option -m)
    inline char LINE[LLNG + 1], LINE2[LLNG + 1];
    inline int CC, CC2;  // position in LINE, LINE2
    inline int SX;  // next free entry of STAB
    inline int LC;  // next free location in CODE (location counter)
    inline int LL, LL2;
    inline int A;  // last used entry of ATAB
    inline int Bx;  // last used entry of BTAB
    inline int C;  // last used entry of CTAB
    inline int Tx;  // last used entry of TAB
    inline int ERRPOS;  // 0 until an error is shown on the current line (only the first one is)
    inline int ERRORCOUNT;  // errors so far; no program is run if > 0
    inline int CPNT;  // next free entry of CONTABLE (float constants)
    inline char STAB[SMAX];  // the characters of all string literals

    inline int ITPNT;  // next free entry of INITABLE (array initializers)
    void INSYMBOL();
    // The symbols (tokens) that INSYMBOL recognises.  Those spelled as words are in KEY/KSY, the
    // one-character ones in SPS, the rest are recognised by INSYMBOL itself:
    //   constants    INTCON 12, CHARCON 'a', REALCON 1.5, STRNG "text"; IDENT a name
    //   operators    NOTSY !  PLUS +  MINUS -  TIMES * (also a pointer)  RDIV /  IMOD %
    //                ANDSY &&  ORSY ||  ADDRSY & (address of)  INCREMENT ++  DECREMENT --
    //                EQL ==  NEQ !=  GTR >  GEQ >=  LSS <  LEQ <=  RARROW ->  QUEST ?  COLON :
    //                DBLQUEST ?? (is there a message in the stream?)  GRSEMI >; (stream arrow and ;)
    //                BECOMES =  PLUSEQ += ... IMODEQ %=  OUTSTR <<  INSTR >>
    //   brackets     LPARENT (  RPARENT )  LBRACK [  RBRACK ]  LSETBRACK {  RSETBRACK }
    //   C* words     FORALLSY TOSY DOSY GROUPINGSY FORKSY JOINSY CHANSY (stream) MOVESY
    //                ATSY @  VALUESY (value)  ARCHSY (architecture)
    //   topologies   SHAREDSY ... TORUSSY, GPUSY: not scanned; values of TOPOLOGY (block.cpp OPTIONS)
    //   not in C*    UNIONSY ENUMSY BITANDSY BITXORSY BITINCLSY BITCOMPSY: recognised only to
    //                report that they are not allowed
    //   CUDA         CULFTSY <<<  CURGTSY >>>  CUGLBSY __global__  CUSHAREDSY __shared__  CUSKIPSY
    enum SYMBOL
    {
        INTCON, CHARCON, REALCON, STRNG, CINSY, COUTSY, UNIONSY, DEFINESY,
        NOTSY,  PLUS, MINUS, TIMES, RDIV, IMOD, ANDSY, ORSY,
        OUTSTR, INSTR, ENDLSY, EQL, NEQ, GTR, GEQ, LSS,
        LEQ,    GRSEMI, RARROW, ADDRSY, INCREMENT, DECREMENT, LPARENT, RPARENT,
        LBRACK, RBRACK, COMMA, SEMICOLON, RETURNSY, PERIOD, ATSY, CHANSY,
        QUEST,  DBLQUEST, RSETBRACK, LSETBRACK, NEWSY, COLON, BECOMES, CONSTSY,
        TYPESY, VALUESY, FUNCTIONSY, IDENT, IFSY, WHILESY, FORSY, FORALLSY,
        CASESY, SWITCHSY, ELSESY, DOSY, TOSY, THENSY, CONTSY, DEFAULTSY,
        MOVESY, GROUPINGSY, FORKSY, JOINSY, STRUCTSY, BREAKSY, SHAREDSY, FULLCONNSY,
        HYPERCUBESY, LINESY, MESH2SY, MESH3SY, RINGSY, TORUSSY,
        GPUSY, ERRSY,
        EOFSY,  INCLUDESY, ENUMSY, BITCOMPSY, BITANDSY, BITXORSY, BITINCLSY, PLUSEQ,
        MINUSEQ, TIMESEQ, RDIVEQ, IMODEQ, SHORTSY, LONGSY, UNSIGNEDSY,
        CULFTSY, CURGTSY, CUGLBSY, ARCHSY,
        CUSHAREDSY, CUSKIPSY   // CUDA: __shared__; __device__ etc. (skipped by the scanner)
    };
    // The types.  The order matters: RESULTTYPE tests "A > INTS" for "not a number".
    // STANTYPS is the set of simple ("standard") types: REALS, INTS, BOOLS and CHARS.
    // ARRAYS, CHANS (streams) and PNTS need more information, found through REF in ATAB or CTAB;
    // RECS (structs) have their chain of fields in TAB.
    enum TYPES
    {
        NOTYP, REALS, INTS, BOOLS, CHARS, ARRAYS, CHANS, RECS, PNTS, FORWARDS, LOCKS, VOIDS
    };
    typedef std::bitset<VOIDS + 1> TYPSET;
    // The symbol table TAB: one entry per identifier (Wirth's Pascal-S design).  The
    // identifiers of a block are chained through LINK, starting at BTAB[b].LAST.
    // Example: "int m[4][5];" at the top of a program gives
    //   TAB[26] = {"M", LINK 0, VARIABLE, ARRAYS, REF 1, NORMAL, LEV 1, ADR 8, SIZE 20}
    //   ATAB[1] = {INTS, ELTYP ARRAYS, ELREF 2, LOW 0, HIGH 3, ELSIZE 5, SIZE 20}   the rows
    //   ATAB[2] = {INTS, ELTYP INTS,   ELREF 0, LOW 0, HIGH 4, ELSIZE 1, SIZE 5}    their elements
    // See the tables of a program with "cstar -Xsab prog.c" (s symbols, a arrays, b blocks).
    struct TABREC
    {
        ALFA NAME;  // identifier (upper case, blank padded)
        INDEX LINK;  // previous identifier of the same block (a chain)
        OBJECTS OBJ;  // constant, variable, type, function, ...
        TYPES TYP;  // its type (for a function: the result type)
        INDEX REF;  // ATAB (array), CTAB (pointer/stream), BTAB (function), TAB (struct)
        bool NORMAL;  // false: a reference parameter (holds an address)
        int LEV;  // range 0..LMAX;
        int ADR;  // variable: offset in its frame; function: code address (< 0: library ID); constant: value
        long SIZE;  // words
        INDEX FREF;  // function: the REF of its result type
        int FORLEV;  // > 0: a forall index or fork closure variable: read the process's own copy
                     // (opcode 73); < 0: a forall index inside its "@" part (opcode 81); 0: other
        bool PNTPARAM;  // a parameter that is a pointer (its target may be on another processor)
        int CUDA;  // 1 = a __global__ kernel function (launched with <<< >>>), else 0
    };
    // One constant of an array initializer (INITABLE); IVAL == RTAG: a float, in RVAL.
    struct INITPAIR
    {
        int IVAL;
        double RVAL;
    };
    // The array table ATAB: one entry per array dimension.
    struct ATABREC
    {
        TYPES INXTYP;  // index type
        TYPES ELTYP;  // element type
        int ELREF, LOW, HIGH, ELSIZE, SIZE;  // element reference, index bounds, sizes in words
    };

    // The block table BTAB: one entry per function or block.  BTAB[1] holds the predefined
    // names, BTAB[2] the program's globals.
    struct BTABREC
    {
        int LAST, LASTPAR, PSIZE, VSIZE, PARCNT;  // last identifier, last parameter, frame prefix+params size, whole frame size, parameter count
        BTABREC() : LAST(0), LASTPAR(0), PSIZE(0), VSIZE(0), PARCNT(0) {};
        BTABREC(int lt, int lp, int ps, int vs) : LAST(lt), LASTPAR(lp), PSIZE(ps), VSIZE(vs), PARCNT(0) {};
    };

    // CTAB: one entry per pointer or stream type (what it points to or carries).
    struct CTABREC
    {
        TYPES ELTYP;  // type pointed to / carried by the stream
        int ELREF, ELSIZE;
    };
    // What the compiler knows about an expression it has just compiled.
    struct ITEM
    {
        enum TYPES TYP;  // type of the compiled expression
        int REF;  // its table reference (as TABREC.REF)
        long SIZE;  // words
        bool ISADDR;  // true: the stack holds its address, not its value
    };
    // A library function: its name in the include files and its number in EXECLIB (library.cpp).
    struct LIBREC
    {
        ALFA NAME;
        int IDNUM;
    };
    // A constant read by CONSTANT: its type, and its value or (REALS) its CONTABLE index.
    struct CONREC
    {
        TYPES TP;
        long I;
    };
    typedef std::bitset<SYMBOLCNT> SYMSET;
    typedef int INDEX;

    inline SYMBOL SY;  // the current symbol (from INSYMBOL)
    inline char KEY[][ALNG + 2] = {
              "              ",
              "#DEFINE       ",
              "#INCLUDE      ",
              "ARCHITECTURE  ",
              "BREAK         ",
              "CASE          ",
              "CIN           ",
              "CONST         ",
              "CONTINUE      ",
              "COUT          ",
              "DEFAULT       ",
              "DO            ",
              "ELSE          ",
              "ENDL          ",
              "ENUM          ",
              "FOR           ",
              "FORALL        ",
              "FORK          ",
              "FUNCTION      ",
              "GROUPING      ",
              "IF            ",
              "JOIN          ",
              "LONG          ",
              "MOVE          ",
              "NEW           ",
              "RETURN        ",
              "SHORT         ",
              "STREAM        ",
              "STRUCT        ",
              "SWITCH        ",
              "THEN          ",
              "TO            ",
              "TYPEDEF       ",
              "UNION         ",
              "UNSIGNED      ",
              "VALUE         ",
              "WHILE         ",
              "__CONSTANT__  ",
              "__DEVICE__    ",
              "__FORCEINLINE_",
              "__GLOBAL__    ",
              "__HOST__      ",
              "__RESTRICT__  ",
              "__SHARED__    ",
    };
    // KSY[i] is the symbol of keyword KEY[i]; KEY is sorted, because INSYMBOL uses binary search.
    inline enum SYMBOL KSY[NKW + 1];
    // DUMMYNAME: a generated name ("*...") for the next inner block or unnamed parameter.
    // PROTOINDEX: TAB index of the prototype that the current definition completes, or -1.
    inline ALFA DUMMYNAME;
    inline INDEX PROTOINDEX;
    inline enum SYMBOL SPS[128];
    // Sets of symbols.  xxxBEGSYS: the symbols that can start an xxx (its "first set").
    // EXECSYS: symbols that make a line executable (a breakpoint may be set there); SELECTSYS:
    // [ . -> (a selector follows); NONMPISYS: not allowed in an MPI program; COMPASGNSYS: += -= ...
    inline SYMSET CONSTBEGSYS, TYPEBEGSYS, BLOCKBEGSYS, FACBEGSYS, DECLBEGSYS,
            STATBEGSYS, ASSIGNBEGSYS, EXECSYS, SELECTSYS,
            NONMPISYS, COMPASGNSYS;
    inline TYPSET STANTYPS;
    inline struct LIBREC LIBFUNC[LIBMAX + 1];
    inline std::vector<TABREC> TAB(TMAX + 1);
    inline std::vector<ATABREC> ATAB(AMAX + 1);

    inline std::vector<BTABREC> BTAB;
    inline std::vector<CTABREC> CTAB(CHMAX + 1);
    inline std::vector<INITPAIR> INITABLE(INITMAX + 1);
    void INITCOMPILER();
    inline int HIGHESTPROCESSOR;  // processors are 0..HIGHESTPROCESSOR
    inline SYMBOL TOPOLOGY;  // SHAREDSY, MESH2SY, HYPERCUBESY, ... (ARCHITECTURE)
    inline INDEX TOPDIM;  // size of one dimension of the topology
    inline INDEX PROTOREF;
    inline ITEM RETURNTYPE;
    struct arch_global
    {
        int gpu_size[4];  // ARCHITECTURE GPU(...) sizes (programs for Dan Evans' simulator); only for a note in cuda.cpp
        int max_blk_lev;  // if level > 1, a function has been compiled
        bool arch_set;    // architecture has been set if true
        bool gpu_kernel;  // the function being declared was marked __global__ (a CUDA kernel)
        bool shared_decl;  // the variable being declared is __shared__
        int shared_size;   // words of __shared__ memory of the program (per thread block)
    };
    inline struct arch_global arch;
}
#endif //CSTAR_CS_COMPILE_H
