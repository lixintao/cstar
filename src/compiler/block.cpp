// block.cpp -- C* compiler: blocks (the program, a function or a struct body).
//
// BLOCK compiles the declarations and statements of one block.  OPTIONS compiles
// the ARCHITECTURE declaration (the topology of the simulated computer), and
// gpu_kernel/gpu_cudaprms the hidden parameters of a CUDA kernel.
#include "compiler_internal.h"

namespace Cstar
{
    typedef struct
    {
        SYMBOL MYSY;
    } OptionsLocal;
    static const int NWORDS = 9;
    // OPTIONS helper: look up the word in ID among the ARCHITECTURE keywords WORD[1..NWORDS] and
    // set ol->MYSY to its symbol (ERRSY if it is not one).
    void IDENTIFY(OptionsLocal *ol, const ALFA *WORD, const SYMBOL *SYM) {
        long I = 1;
        bool FOUND = false;
        do {
            if (strcmp(WORD[I], ID) == 0) {
                FOUND = true;
            } else {
                I = I + 1;
            }
        } while (!FOUND && I <= NWORDS);
        if (I <= NWORDS) {
            ol->MYSY = SYM[I];
        } else {
            ol->MYSY = ERRSY;
        }
    }
    // Compile the ARCHITECTURE declaration that starts a program, e.g. "ARCHITECTURE MESH2(8);":
    // set TOPOLOGY, TOPDIM and HIGHESTPROCESSOR (the number of processors) that the simulator uses
    // for process placement and message delays.
    //   architecture = "architecture" name [ "(" constant ")" ] ";"
    // Processors: SHARED(n), FULLCONNECT(n), LINE(n), RING(n) n; MESH2(n), TORUS(n) n*n; MESH3(n)
    // n*n*n; HYPERCUBE(d) 2^d.  The default is SHARED(1024).
    void OPTIONS(BlockLocal *bl) {
        ALFA WORD[NWORDS+ 1];
        SYMBOL SYM[NWORDS + 1];
        CONREC C = {NOTYP, 0l};
        long J, K;
        OptionsLocal ol;
        SYMSET su;

        ol.MYSY = INTCON;  // initial value only
        {
            strcpy(WORD[1], "SHARED        ");
            SYM[1] = SHAREDSY;
            strcpy(WORD[2], "FULLCONNECT   ");
            SYM[2] = FULLCONNSY;
            strcpy(WORD[3], "HYPERCUBE     ");
            SYM[3] = HYPERCUBESY;
            strcpy(WORD[4], "LINE          ");
            SYM[4] = LINESY;
            strcpy(WORD[5], "MESH2         ");
            SYM[5] = MESH2SY;
            strcpy(WORD[6], "MESH3         ");
            SYM[6] = MESH3SY;
            strcpy(WORD[7], "RING          ");
            SYM[7] = RINGSY;
            strcpy(WORD[8], "TORUS         ");
            SYM[8] = TORUSSY;
            strcpy(WORD[9], "GPU           ");
            SYM[9] = GPUSY;
            INSYMBOL();
            if (SY == IDENT)
            {
                IDENTIFY(&ol, WORD, SYM);
                if (ol.MYSY != ERRSY)
                {
                    INSYMBOL();
                    TOPOLOGY = ol.MYSY;
                    if (SY == LPARENT)
                    {
                        INSYMBOL();
                        su = bl->FSYS;
                        su[SEMICOLON] = true;
                        su[COMMA] = true;
                        su[RPARENT] = true;
                        su[IDENT] = true;
                        CONSTANT(bl, su, C);
                        if (C.TP == INTS && C.I >= 0)
                        {
                            TOPDIM = C.I;
                        } else
                        {
                            ERROR(43);  // Type Error
                        }
                        if (TOPOLOGY == GPUSY)
                        {
                            arch.gpu_size[0] = C.I;
                            for (J = 1; J < 4; J += 1)
                            {
                                if (SY == COMMA)
                                {
                                    INSYMBOL();
                                } else
                                {
                                    ERROR(4);  // expected: )
                                    break;
                                }
                                CONSTANT(bl, su, C);
                                if (C.TP == INTS && C.I >= 0)
                                {
                                    arch.gpu_size[J] = C.I;
                                    if (J == 2)
                                        TOPDIM *= C.I;
                                } else
                                {
                                    ERROR(43);  // Type Error
                                    break;
                                }
                            }
                        }
                        if (SY == RPARENT)
                        {
                            INSYMBOL();
                        } else
                        {
                            ERROR(4);  // expected: )
                        }
                    } else
                    {
                        su = bl->FSYS;
                        su[RPARENT] = true;
                        su[SEMICOLON] = true;
                        su[IDENT] = true;
                        SKIP(su, 9);  // expected: (
                    }
                } else
                {
                    INSYMBOL();
                    su = 0;
                    su[SEMICOLON] = true;
                    SKIP(su | DECLBEGSYS, 42);  // Topology Not Found
                }
                TESTSEMICOLON(bl);
            } else
            {
                SKIP(DECLBEGSYS, 42);  // Topology Not Found
            }
        }
        switch (TOPOLOGY) {
            case SHAREDSY:
            case FULLCONNSY:
                HIGHESTPROCESSOR = TOPDIM - 1;
                break;
            case HYPERCUBESY:
                K = 1;
                for (J = 1; J <= TOPDIM; J++) {
                    K = K * 2;
                }
                HIGHESTPROCESSOR = K - 1;
                break;
            case LINESY:
            case RINGSY:
                HIGHESTPROCESSOR = TOPDIM - 1;
                break;
            case MESH2SY:
            case TORUSSY:
                HIGHESTPROCESSOR = TOPDIM * TOPDIM - 1;
                break;
            case MESH3SY:
                HIGHESTPROCESSOR = TOPDIM * TOPDIM * TOPDIM - 1;
                break;
            case GPUSY:
                HIGHESTPROCESSOR = TOPDIM - 1;
                TOPOLOGY = SHAREDSY;  // avoid memory restrictions
                break;
            default:
                break;
        }
        if (MPIMODE && TOPOLOGY == SHAREDSY) {
            ERROR(144);  // Shared Memory Not Allowed
        }
    }
    // CUDA: compile "__shared__ type name, ...;".  The variables are not put in the frame:
    // each gets level SHLEV and an offset in the shared memory of a thread block (see SHLEV in
    // cs_defines.h); every thread of a block sees the same words.  They cannot be initialized.
    void SHAREDDECLARATION(BlockLocal *bl)
    {
        INSYMBOL();
        arch.shared_decl = true;
        VARIABLEDECLARATION(bl);
        arch.shared_decl = false;
    }
    // Compile a block: the whole program (LEVEL 1) or a function body.  It compiles the
    // declarations (constants, types, variables, functions) and then the statements, building the
    // block table entry BTAB[...] with the sizes of the parameters (PSIZE) and of the frame
    // (VSIZE).  FSYS is the set of symbols that may follow the block (for error recovery); ISFUN
    // says whether it returns a value; PRT is the symbol table index of the function.
    //   program  = { constant-def | typedef | declaration | #include | architecture } EOF
    //   function = type name "(" parameters ")" ( ";" | "{" { declaration | statement } "}" )
    // The same routine compiles both: LEVEL 1 is the program, called by the OPEN command; LEVEL 2 a
    // function, called by FUNCDECLARATION or PROCDECLARATION.  Deeper levels are the inner blocks of
    // forall and fork (BLOCKSTATEMENT).  Frame layout that it builds, relative to the frame base:
    //   0..7  prefix (BASESIZE words; see allocCallFrame in execute.cpp)
    //   8..   parameters, then local variables (DX grows)            PSIZE = end of parameters
    //   ...   WORKSIZE words for evaluating expressions               VSIZE = end of variables
    void BLOCK(SYMSET FSYS, bool ISFUN, int LEVEL, int PRT)
    {
        BlockLocal bl;
        bl.FSYS = FSYS;
        bl.ISFUN = ISFUN;
        bl.LEVEL = LEVEL;
        bl.PRT = PRT;
        /* parameters above */
        SYMSET su, sv;
        bl.DX = BASESIZE;
        bl.FLEVEL = 0;
        if (bl.LEVEL >= SHLEV)   // DISPLAY[SHLEV] is reserved for CUDA shared memory
            FATAL(5);  // table full: levels
        if (bl.LEVEL > 2)
            ERROR(122);  // Function within Function
        bl.UNDEFMSGFLAG = true;
        bl.RDX = 0;
        bl.RLAST = 0;
        bl.PCNT = 0;
        bl.X = 0;
        bl.V = 0;
        bl.CREATEFLAG = false;
        ENTERBLOCK();
        DISPLAY[bl.LEVEL] = Bx;
        bl.PRB = Bx;
        if (bl.LEVEL == 1)
        {
            TAB[PRT].TYP = NOTYP;
        }
        else
        {
            su = 0;
            su[LPARENT] = true;
            TEST(su, FSYS, 9);  // expected: (
        }
        TAB[PRT].REF = bl.PRB;
        if (arch.max_blk_lev < bl.LEVEL)
            arch.max_blk_lev = bl.LEVEL;
        if (arch.gpu_kernel && bl.LEVEL > 1)
        {
            TAB[PRT].CUDA = 1;   // a __global__ function: a CUDA kernel
            arch.gpu_kernel = false;
        }
        if (SY == LPARENT && bl.LEVEL > 1)
        {
            PARAMETERLIST(&bl);
        }
        BTABREC *btp;
        btp = &BTAB[bl.PRB];
        btp->LASTPAR = Tx;
        btp->PSIZE = bl.DX;
        btp->PARCNT = bl.PCNT;
        if (bl.LEVEL == 1)
        {
            su = DECLBEGSYS;
            TEST(su, FSYS, 102);  // Program Start Error
            TOPOLOGY = SHAREDSY;
            TOPDIM = PMAX;
            HIGHESTPROCESSOR = TOPDIM - 1;
            do
            {
                if (SY == DEFINESY)
                    CONSTANTDECLARATION(&bl);
                else if (SY == TYPESY)
                    TYPEDECLARATION(&bl);
                else if (TYPEBEGSYS[SY])
                    VARIABLEDECLARATION(&bl);
                else if (SY == INCLUDESY)
                    INCLUDEDIRECTIVE();
                else if (SY == ARCHSY)
                {
                    if (arch.arch_set || arch.max_blk_lev > 1)
                        SKIP(su, 41);  // Architecture Invalid Here
                    else
                    {
                        OPTIONS(&bl);
                        arch.arch_set = true;
                    }
                }
                else if (SY == CUGLBSY)
                {
                    INSYMBOL();
                    arch.gpu_kernel = true;
                }
                else if (SY == CUSHAREDSY)
                    SHAREDDECLARATION(&bl);
                su = DECLBEGSYS;
                su[EOFSY] = true;
                TEST(su, FSYS, 6);  // Syntax Error
            }
            while (SY != EOFSY);
            TAB[PRT].ADR = LC;
        }
        else
        {
            if (SY != SEMICOLON)
            {
                TAB[PRT].ADR = LC;
                su = DECLBEGSYS | STATBEGSYS | ASSIGNBEGSYS;
                sv = FSYS;
                sv[RSETBRACK] = true;
                TEST(su, sv, 101);  // Function Body
                bl.CREATEFLAG = false;
                while (DECLBEGSYS[SY] || STATBEGSYS[SY] || ASSIGNBEGSYS[SY])
                {
                    if (SY == DEFINESY)
                        CONSTANTDECLARATION(&bl);
                    else if (SY == TYPESY)
                        TYPEDECLARATION(&bl);
                    else if (SY == STRUCTSY || SY == CONSTSY ||
                             SY == SHORTSY || SY == LONGSY || SY == UNSIGNEDSY)
                        VARIABLEDECLARATION(&bl);
                    else if (SY == CUSHAREDSY)
                        SHAREDDECLARATION(&bl);
                    else if (SY == INCLUDESY || SY == CUGLBSY || SY == ARCHSY)
                    {
                        // only allowed at the top level of the program: report it and go on
                        ERROR(6);  // Syntax Error
                        INSYMBOL();
                    }
                    if (SY == IDENT)
                    {
                        bl.X = LOC(&bl, ID);
                        if (bl.X != 0)
                        {
                            if (TAB[bl.X].OBJ == TYPE1)
                            {
                                VARIABLEDECLARATION(&bl);
                            }
                            else
                            {
                                su = FSYS;
                                su[SEMICOLON] = true;
                                su[RSETBRACK] = true;
                                STATEMENT(&bl, su);
                            }
                        }
                        else
                        {
                            INSYMBOL();
                        }
                    }
                    else
                    {
                        if (STATBEGSYS[SY] || ASSIGNBEGSYS[SY])
                        {
                            su = FSYS;
                            su[SEMICOLON] = true;
                            su[RSETBRACK] = true;
                            STATEMENT(&bl, su);
                        }
                    }
                    su = DECLBEGSYS | STATBEGSYS | ASSIGNBEGSYS;
                    su[RSETBRACK] = true;
                    TEST(su, FSYS, 6);  // Syntax Error
                }
            }
        }
        BTAB[bl.PRB].VSIZE = bl.DX;
        if ((SYMCNT == 1) && (!inCLUDEFLAG()))
            LOCATION[LNUM] = LC;
    }
}
