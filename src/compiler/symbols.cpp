// symbols.cpp -- C* compiler: the symbol tables.
//
// TAB holds every identifier (variables, constants, types, functions, struct
// components and tags), linked into one list per block; BTAB describes blocks
// (functions and structs), ATAB array types and CTAB pointer and stream types.
// ENTER adds a name to the current block and LOC finds the declaration a name
// refers to, searching the enclosing blocks through DISPLAY.
#include "compiler_internal.h"

namespace Cstar
{
    // Start a new entry in the block table BTAB for a function or block being compiled.
    void ENTERBLOCK()
    {
        Bx = BTAB.size();
        BTAB.push_back(BTABREC());
    }
    // Enter identifier ID of kind K in the symbol table TAB, in the current block; reports a
    // duplicate declaration (except that a prototype may be completed by its definition).
    // TAB[0] is a sentinel: the name searched for is stored there first, so the search of the
    // block's chain always ends (at index 0 if the name is new).  The new entry is linked in front:
    // TAB[Tx].LINK = old BTAB[b].LAST; BTAB[b].LAST = Tx.
    void ENTER(BlockLocal *bl, ALFA ID, OBJECTS K) {
        int J, L;
        if (Tx == TMAX) {
            FATAL(1);  // table full: identifiers
        } else {
            strcpy(TAB[0].NAME, ID);
            if (K == COMPONENT) {
                J = bl->RLAST;
            } else {
                J = BTAB[DISPLAY[bl->LEVEL]].LAST;
            }
            L = J;
            while (strcmp(TAB[J].NAME, ID) != 0) {
                J = TAB[J].LINK;
            }
            if (J != 0) {
                // A function prototype may be followed by its definition (ADR 0: no code
                // yet).  a library function (ADR < 0) may also be declared again
                // by another header, e.g. abs in both math.h and stdlib.h.
                if (((TAB[J].OBJ == FUNKTION) || (TAB[J].OBJ == PROZEDURE)) &&
                    ((TAB[J].ADR == 0) || (TAB[J].ADR < 0 && inCLUDEFLAG()))) {
                    PROTOINDEX = J;
                } else {
                    ERROR(1);  // Multiple Definitions
                }
            } else {
                Tx = Tx + 1;
                strcpy(TAB[Tx].NAME, ID);
                TAB[Tx].LINK = L;
                TAB[Tx].OBJ = K;
                TAB[Tx].TYP = NOTYP;
                TAB[Tx].FORLEV = 0;
                TAB[Tx].CUDA = 0;
                TAB[Tx].REF = 0;
                TAB[Tx].LEV = bl->LEVEL;
                TAB[Tx].ADR = 0;
                if (K == COMPONENT) {
                    bl->RLAST = Tx;
                } else {
                    BTAB[DISPLAY[bl->LEVEL]].LAST = Tx;
                }
            }
        }
    }
    // Find identifier ID: search the blocks from the innermost outwards (DISPLAY of the compiler)
    // and return its TAB index (0 and error 0 if undeclared).
    // Because inner blocks are searched first, an inner name hides an outer one (static scoping).
    // Cost: linear in the number of names, which is fine for small programs; a production compiler
    // would use a hash table with scopes.
    int LOC(BlockLocal *bl, ALFA ID) {
        int I, J;
        strcpy(TAB[0].NAME, ID);  // the sentinel: every chain ends at index 0
        I = bl->LEVEL;
        do {
            J = BTAB[DISPLAY[I]].LAST;
            while (strcmp(TAB[J].NAME, ID) != 0) {
                J = TAB[J].LINK;
            }
            I = I - 1;
        } while (I >= 0 && J == 0);
        if (J == 0 && bl->UNDEFMSGFLAG) {
            ERROR(0);  // Undefined Identifier
        }
        return J;
    }

    // Enter the identifier just read as a variable of KIND.
    void ENTERVARIABLE(BlockLocal *bl, OBJECTS KIND) {
        if (SY == IDENT) {
            ENTER(bl, ID, KIND);
            INSYMBOL();
        } else {
            ERROR(2);  // Identifier Expected
        }
    }
    // Add an array dimension with index type TP and bounds L..H to ATAB.
    void ENTERARRAY(TYPES TP, int L, int H)
    {
        if (A == AMAX)
        {
            FATAL(4);  // table full: arrays
        } else
        {
            A++;
            ATAB[A].INXTYP = TP;
            ATAB[A].LOW = L;
            ATAB[A].HIGH = H;
        }
    }
    // Add an entry to CTAB, the table of pointer and stream types.
    // Every pointer cast, string literal and & operator in the program uses a new entry.
    // Known limit: the test should be against CHMAX, the size of CTAB (see the book, section 15).
    void ENTERCHANNEL()
    {
        if (C == CMAX)
        {
            FATAL(9);  // table full: streams
        } else
        {
            C++;
        }
    }
    // struct tags live in their own name space, as in C, so
    // "typedef struct qel {...} qel;" is legal.  A tag is entered in TAB as '%' followed
    // by the identifier ('%' cannot start an identifier), e.g. "%QEL".
    void TAGNAME(ALFA TAG, const char *NAME)
    {
        TAG[0] = '%';
        for (int I = 1; I < ALNG; I++)
            TAG[I] = NAME[I - 1];
        TAG[ALNG] = 0;
    }
// true when ID names a type (typedef), found without emitting code or
// reporting an undefined identifier, unlike LOC.
    bool IS_TYPE_NAME(BlockLocal *bl, ALFA NAME) {
    for (int I = bl->LEVEL; I >= 0; I--) {
        int J = BTAB[DISPLAY[I]].LAST;
        while (J != 0 && strcmp(TAB[J].NAME, NAME) != 0) {
            J = TAB[J].LINK;
        }
        if (J != 0) {
            return TAB[J].OBJ == TYPE1;
        }
    }
    return false;
}
// The library function number (EXECLIB case) of FUNCNAME, or 0 if it is not a library function.
int GETFUNCID(ALFA FUNCNAME) {
    for (int K = 1; K <= LIBMAX; K++) {
        if (strcmp(FUNCNAME, LIBFUNC[K].NAME) == 0) {
            return LIBFUNC[K].IDNUM;
        }
    }
    return 0;
}
}
