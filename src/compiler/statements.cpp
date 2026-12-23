// statements.cpp -- C* compiler: statements.
//
// STATEMENT dispatches on the first symbol: if, while, do, for, switch, the
// parallel statements forall and fork/join, return, break, continue, move, and
// the stream-style input and output statements (cin >> x, cout << y).
#include <cstring>

#include "cs_global.h"
#include "cs_compile.h"
#include "cs_interpret.h"
#include "cs_block.h"
#include "cs_errors.h"
#include "compiler_internal.h"

namespace Cstar
{
    // CONTLOC and CONTPNT do for "continue" what BREAKLOC and BREAKPNT do for "break".
    static int CONTPNT;
    static long CONTLOC[LOOPMAX + 1];

    // Compile one statement: dispatch on its first symbol (if, while, for, forall, fork, switch,
    // return, a block, an expression, ...).
    //   statement = block | if | while | do | for | switch | forall | fork | "join" ";" | "break" ";"
    //             | "continue" ";" | return | move | input | output | call ";" | expression ";" | ";"
    // An expression statement ends with "pop": it discards the value that every expression leaves.
    void STATEMENT(BlockLocal *bl, SYMSET &FSYS)
    {
        long int I;
        ITEM X;
        SYMBOL SYMSAV;
        SYMSET su, sv;
        SYMSAV = SY;
        if (STATBEGSYS[SY] || ASSIGNBEGSYS[SY])
        {
            if (SY == LSETBRACK)
            {
                COMPOUNDSTATEMENT(bl);
            } else if (SY == SWITCHSY)
            {
                SWITCHSTATEMENT(bl);
            } else if (SY == IFSY)
            {
                IFSTATEMENT(bl);
            } else if (SY == DOSY)
            {
                DOSTATEMENT(bl);
            } else if (SY == WHILESY)
            {
                WHILESTATEMENT(bl);
            } else if (SY == FORSY)
            {
                FORSTATEMENT(bl);
            } else if (SY == FORALLSY)
            {
                FORALLSTATEMENT(bl);
            } else if (SY == FORKSY)
            {
                FORKSTATEMENT(bl);
            } else if (SY == JOINSY)
            {
                JOINSTATEMENT(bl);
            } else if (SY == RETURNSY)
            {
                RETURNSTATEMENT(bl);
            } else if (SY == BREAKSY)
            {
                BREAKSTATEMENT(bl);
            } else if (SY == CONTSY)
            {
                CONTINUESTATEMENT();
            } else if (SY == MOVESY)
            {
                MOVESTATEMENT(bl);
            } else if (SY == CINSY)
            {
                INPUTSTATEMENT(bl);
            } else if (SY == COUTSY)
            {
                OUTPUTSTATEMENT(bl);
            } else if (SY == IDENT)
            {
                I = LOC(bl, ID);
                if (I != 0)
                {
                    if (TAB[I].OBJ == PROZEDURE)
                    {
                        INSYMBOL();
                        if (TAB[I].LEV != 0)
                        {
                            CALL(bl, FSYS, I);
                        } else
                        {
                            STANDPROC(bl, TAB[I].ADR);
                        }
                    } else
                    {
                        EXPRESSION(bl, FSYS, X);
                        if (X.SIZE > 1)
                            EMIT1(112, X.SIZE);  // condrel
                        EMIT(111);  // pop
                    }
                }
                else
                    INSYMBOL();
            }
            else if (SY == LPARENT || SY == INCREMENT || SY == DECREMENT || SY == TIMES)
            {
                EXPRESSION(bl, FSYS, X);
                EMIT(111);  // pop
            }
        }
        if (ASSIGNBEGSYS[SYMSAV] ||
            (SYMSAV == DOSY || SYMSAV == JOINSY || SYMSAV == RETURNSY ||
            SYMSAV == BREAKSY || SYMSAV == CONTSY || SYMSAV == SEMICOLON ||
            SYMSAV == MOVESY || SYMSAV == CINSY || SYMSAV == COUTSY ||
            SYMSAV == RSETBRACK))  // RSETBRACK added for while missing statement
        {
            if (SY == SEMICOLON)
                INSYMBOL();
            else
                ERROR(14);  // expected: ;
        }
        su = 0;
        sv = FSYS;
        sv[ELSESY] = true;   // added to fix else
        TEST(sv, su, 14);  // expected: ;
    }

    // Compile "{ statements }" without local declarations.
    // Declarations inside are accepted; the variables then belong to the frame of the function.
    void COMPOUNDSTATEMENT(BlockLocal *bl)
    {
        long int X;
        SYMSET su, sv;
        INSYMBOL();
        su = DECLBEGSYS | STATBEGSYS | ASSIGNBEGSYS;
        sv = bl->FSYS;
        sv[RSETBRACK] = true;
        TEST(su, sv, 123);  // Statement Start
        while (DECLBEGSYS[SY] || STATBEGSYS[SY] || ASSIGNBEGSYS[SY])
        {
            if (SY == DEFINESY)
            {
                CONSTANTDECLARATION(bl);
            }
            if (SY == TYPESY)
            {
                TYPEDECLARATION(bl);
            }
            if (SY == STRUCTSY || SY == CONSTSY ||
                SY == SHORTSY || SY == LONGSY || SY == UNSIGNEDSY)
            {
                VARIABLEDECLARATION(bl);
            }
            if (SY == CUSHAREDSY)
            {
                SHAREDDECLARATION(bl);
            }
            if (SY == INCLUDESY || SY == CUGLBSY || SY == ARCHSY)
            {
                // only allowed at the top level of the program: report it and go on
                ERROR(6);  // Syntax Error
                INSYMBOL();
            }
            if (SY == IDENT)
            {
                X = LOC(bl, ID);
                if (X != 0)
                {
                    if (TAB[X].OBJ == TYPE1)
                    {
                        VARIABLEDECLARATION(bl);
                    } else
                    {
                        su = bl->FSYS;
                        su[RSETBRACK] = true;
                        su[SEMICOLON] = true;
                        STATEMENT(bl, su);
                    }
                } else
                {
                    INSYMBOL();
                }
            } else if (STATBEGSYS[SY] || ASSIGNBEGSYS[SY])
            {
                su = bl->FSYS;
                su[RSETBRACK] = true;
                su[SEMICOLON] = true;
                STATEMENT(bl, su);
            }
            su = DECLBEGSYS | STATBEGSYS | ASSIGNBEGSYS;
            su[RSETBRACK] = true;
            TEST(su, bl->FSYS, 6);  // Syntax Error
        }
        if (SYMCNT == 1)
        {
            LOCATION[LNUM] = LC;
        }
        if (SY == RSETBRACK)
        {
            INSYMBOL();
        } else
        {
            ERROR(104);  // expected: }
        }
    }

    // At the end of a loop or switch: patch every break jump of this level to LC1 (break jumps are
    // chained through their Y operands while the target is unknown).
    // While the target is unknown, the Y operands of the break jumps form a linked list inside the
    // code: BREAKLOC[k] is the last jump, its Y the one before, 0 ends the list.
    void FIXBREAKS(long LC1)
    {
        long LC2;
        while (BREAKLOC[BREAKPNT] > 0)
        {
            LC2 = CODE[BREAKLOC[BREAKPNT]].Y;
            CODE[BREAKLOC[BREAKPNT]].Y = LC1;
            BREAKLOC[BREAKPNT] = LC2;
        }
        BREAKPNT = BREAKPNT - 1;
    }

    // At the end of a loop: patch every continue jump of this level to LC1.
    void FIXCONTS(long int LC1)
    {
        long int LC2;
        while (CONTLOC[CONTPNT] > 0)
        {
            LC2 = CODE[CONTLOC[CONTPNT]].Y;
            CODE[CONTLOC[CONTPNT]].Y = LC1;
            CONTLOC[CONTPNT] = LC2;
        }
        CONTPNT = CONTPNT - 1;
    }

    // Compile if (e) s [else s].
    // Code:   <e>; popjmpfalse ELSE; <s1>; jmp END; ELSE: <s2>; END:
    // Without else:   <e>; popjmpfalse END; <s1>; END:
    void IFSTATEMENT(BlockLocal *bl)
    {
        ITEM X = {NOTYP, 0};
        int LC1, LC2;
        SYMSET su;
        INSYMBOL();
        if (SY == LPARENT)
        {
            INSYMBOL();
            su = bl->FSYS;
            su[RPARENT] = true;
            EXPRESSION(bl, su, X);
            if (!(X.TYP == BOOLS || X.TYP == INTS || X.TYP == NOTYP))
            {
                ERROR(17);  // Boolean Required
            }
            LC1 = LC;
            EMIT(11);  // popjmpfalse
            if (LOCATION[LNUM] == LC - 1)
            {
                LOCATION[LNUM] = LC;
            }
            if (SY == RPARENT)
            {
                INSYMBOL();
            } else
            {
                ERROR(4);  // expected: )
            }
            su = bl->FSYS;
            su[ELSESY] = true;
            STATEMENT(bl, su);
            if (SY == ELSESY)
            {
                LC2 = LC;
                EMIT(10);  // jmp
                if (SYMCNT == 1)
                {
                    LOCATION[LNUM] = LC;
                }
                CODE[LC1].Y = LC;
                INSYMBOL();
                STATEMENT(bl, bl->FSYS);
                CODE[LC2].Y = LC;
            } else
            {
                CODE[LC1].Y = LC;
            }
        } else
        {
            ERROR(9);  // expected: (
        }
    }

    // Compile do s while (e);.
    // Code:   TOP: <s>; CONT: <e>; popjmpfalse END; jmp TOP; END:    (continue goes to CONT)
    void DOSTATEMENT(BlockLocal *bl)
    {
        ITEM X;
        int LC1, LC2;
        LC1 = LC;
        SYMSET su;
        INSYMBOL();
        BREAKPNT = BREAKPNT + 1;
        BREAKLOC[BREAKPNT] = 0;
        CONTPNT = CONTPNT + 1;
        CONTLOC[CONTPNT] = 0;
        su = bl->FSYS;
        su[SEMICOLON] = true;
        su[WHILESY] = true;
        STATEMENT(bl, su);
        LC2 = LC;
        if (SY == WHILESY)
        {
            if (SYMCNT == 1)
            {
                LOCATION[LNUM] = LC;
            }
            INSYMBOL();
            if (SY == LPARENT)
            {
                INSYMBOL();
            } else
            {
                ERROR(9);  // expected: (
            }
            su = bl->FSYS;
            su[RPARENT] = true;
            EXPRESSION(bl, su, X);
            if (!(X.TYP == BOOLS || X.TYP == INTS || X.TYP == NOTYP))
            {
                ERROR(17);  // Boolean Required
            }
            if (SY == RPARENT)
            {
                INSYMBOL();
            } else
            {
                ERROR(4);  // expected: )
            }
            EMIT1(11, LC + 2);  // popjmpfalse
            EMIT1(10, LC1);  // jmp
        } else
        {
            ERROR(53);  // While Expected
        }
        FIXBREAKS(LC);
        FIXCONTS(LC2);
    }

    // Compile while (e) s.
    // Code:   TOP: <e>; popjmpfalse END; <s>; jmp TOP; END:    (continue goes to TOP)
    void WHILESTATEMENT(BlockLocal *bl)
    {
        ITEM X;
        int LC1, LC2;
        SYMSET su;
        INSYMBOL();
        if (SY == LPARENT)
        {
            INSYMBOL();
        } else
        {
            ERROR(9);  // expected: (
        }
        LC1 = LC;
        BREAKPNT = BREAKPNT + 1;
        BREAKLOC[BREAKPNT] = 0;
        CONTPNT = CONTPNT + 1;
        CONTLOC[CONTPNT] = 0;
        su = bl->FSYS;
        su[RPARENT] = true;
        EXPRESSION(bl, su, X);
        if (!(X.TYP == BOOLS || X.TYP == INTS || X.TYP == NOTYP))
        {
            ERROR(17);  // Boolean Required
        }
        LC2 = LC;
        EMIT(11);  // popjmpfalse
        if (SY == RPARENT)
        {
            INSYMBOL();
        } else
        {
            ERROR(4);  // expected: )
        }
        STATEMENT(bl, bl->FSYS);
        EMIT1(10, LC1);  // jmp
        CODE[LC2].Y = LC;
        if (SYMCNT == 1)
        {
            LOCATION[LNUM] = LC;
        }
        FIXBREAKS(LC);
        FIXCONTS(LC - 1);
    }

    // Compile a list of expressions separated by commas whose values are discarded (the first and
    // third parts of a for statement).
    void COMMAEXPR(BlockLocal *bl, SYMBOL TESTSY)
    {
        ITEM X;
        SYMSET su;
        su = bl->FSYS;
        su[COMMA] = true;
        su[TESTSY] = true;
        EXPRESSION(bl, su, X);
        if (X.SIZE > 1)
        {
            EMIT1(112, X.SIZE);  // condrel
        }
        EMIT(111);  // pop
        while (SY == COMMA)
        {
            INSYMBOL();
            EXPRESSION(bl, su, X);
            if (X.SIZE > 1)
            {
                EMIT1(112, X.SIZE);  // condrel
            }
            EMIT(111);  // pop
        }
    }

    // Compile for (init; test; step) s.
    // Code:   <init>; TEST: <e>; popjmpfalse END; jmp BODY; STEP: <step>; jmp TEST; BODY: <s>; jmp STEP; END:
    // The step comes before the body in the text, and a one-pass compiler must emit code in the order
    // of the text; hence the extra jumps.  (continue goes to STEP.)
    void FORSTATEMENT(BlockLocal *bl)
    {
        ITEM X;
        int LC1, LC2, LC3;
        SYMSET su;
        INSYMBOL();
        if (SY == LPARENT)
        {
            INSYMBOL();
        } else
        {
            ERROR(9);  // expected: (
        }
        BREAKPNT = BREAKPNT + 1;
        BREAKLOC[BREAKPNT] = 0;
        CONTPNT = CONTPNT + 1;
        CONTLOC[CONTPNT] = 0;
        if (SY != SEMICOLON)
        {
            COMMAEXPR(bl, SEMICOLON);
        }
        if (SY == SEMICOLON)
        {
            INSYMBOL();
        } else
        {
            ERROR(14);  // expected: ;
        }
        LC1 = LC;
        if (SY != SEMICOLON)
        {
            su = bl->FSYS;
            su[SEMICOLON] = true;
            EXPRESSION(bl, su, X);
            if (!(X.TYP == BOOLS || X.TYP == INTS || X.TYP == NOTYP))
            {
                ERROR(17);  // Boolean Required
            }
        } else
        {
            EMIT1(24, 1);  // pushimm
        }
        if (SY == SEMICOLON)
        {
            INSYMBOL();
        } else
        {
            ERROR(14);  // expected: ;
        }
        LC2 = LC;
        EMIT(11);  // popjmpfalse
        EMIT(10);  // jmp
        LC3 = LC;
        if (SY != RPARENT)
        {
            COMMAEXPR(bl, RPARENT);
        }
        EMIT1(10, LC1);  // jmp
        if (SY == RPARENT)
        {
            INSYMBOL();
        } else
        {
            ERROR(4);  // expected: )
        }
        CODE[LC2 + 1].Y = LC;
        STATEMENT(bl,bl->FSYS);
        EMIT1(10, LC3);  // jmp
        CODE[LC2].Y = LC;
        if (SYMCNT == 1)
        {
            LOCATION[LNUM] = LC;
        }
        FIXBREAKS(LC);
        FIXCONTS(LC - 1);
    }

    // Compile a block statement { declarations statements }: its variables get a frame of their
    // own (released by opcode 105 at the end), so child processes created inside can keep using
    // them.
    // It is compiled like a call of a function without parameters:
    //   getstkfrm b; callblk; <declarations and statements>; blockexit
    // The callblk jumps to the next instruction.  The frame has a reference count: it is released
    // when neither the block nor any child process uses it (words B+5, see op_process.cpp).
    void BLOCKSTATEMENT(BlockLocal *bl, bool block /*=true*/)
    {
        SYMSET su, sv;
        long int SAVEDX, PRB, PRT, I;
        strcpy(ID, DUMMYNAME);
        ENTER(bl, ID, PROZEDURE);
        DUMMYNAME[13] = (char)(DUMMYNAME[13] + 1);
        if (DUMMYNAME[13] == '0')
        {
            DUMMYNAME[12] = (char)(DUMMYNAME[12] + 1);
        }
        TAB[Tx].NORMAL = true;
        SAVEDX = bl->DX;
        bl->LEVEL = bl->LEVEL + 1;
        bl->DX = BASESIZE;
        PRT = Tx;
        if (bl->LEVEL >= SHLEV)   // DISPLAY[SHLEV] is reserved for CUDA shared memory
        {
            FATAL(5);  // table full: levels
        }
        ENTERBLOCK();
        DISPLAY[bl->LEVEL] = Bx;
        PRB = Bx;
        TAB[PRT].TYP = NOTYP;
        TAB[PRT].REF = PRB;
        BTAB[PRB].LASTPAR = Tx;
        BTAB[PRB].PSIZE = bl->DX;
        su = 0;
        if (block)
            su[LSETBRACK] = true;
        sv = DECLBEGSYS | STATBEGSYS | ASSIGNBEGSYS;
        TEST(su, sv, 3);  // expected: {
        INSYMBOL();
        EMIT1(18, PRT);  // getstkfrm
        EMIT1(19, BTAB[PRB].PSIZE - 1);  // callblk
        TAB[PRT].ADR = LC;
        su = bl->FSYS;
        if (block)
            su[RSETBRACK] = true;
        TEST(sv, su, 101);  // Function Body
        while (sv[SY])
        {
            if (SY == DEFINESY)
            {
                CONSTANTDECLARATION(bl);
            } else if (SY == TYPESY)
            {
                TYPEDECLARATION(bl);
            } else if (SY == STRUCTSY)
            {
                VARIABLEDECLARATION(bl);
            } else if (SY == IDENT)
            {
                I = LOC(bl, ID);
                if (I != 0)
                {
                    if (TAB[I].OBJ == TYPE1)
                    {
                        VARIABLEDECLARATION(bl);
                    } else
                    {
                        su = bl->FSYS;
                        su[SEMICOLON] = true;
                        if (block)
                            su[RSETBRACK] = true;
                        STATEMENT(bl, su);
                    }
                } else
                {
                    INSYMBOL();
                }
            } else if (STATBEGSYS[SY] || ASSIGNBEGSYS[SY])
            {
                su = bl->FSYS;
                su[SEMICOLON] = true;
                if (block)
                    su[RSETBRACK] = true;
                STATEMENT(bl, su);
            }
            su = DECLBEGSYS | STATBEGSYS | ASSIGNBEGSYS;
            if (block)
                su[RSETBRACK] = true;
            TEST(su, bl->FSYS, 6);  // Syntax Error
        }
        BTAB[PRB].VSIZE = bl->DX;
        if (SYMCNT == 1)
        {
            LOCATION[LNUM] = LC;
        }
        if (block)
        {
            if (SY == RSETBRACK)
            {
                INSYMBOL();
            } else
            {
                ERROR(7);  // expected: }
            }
        }
        su = bl->FSYS;
        su[PERIOD] = true;
        sv = 0;
        TEST(su, sv, 6);  // Syntax Error
        EMIT(105);  // blockexit
        bl->DX = SAVEDX;
        bl->LEVEL = bl->LEVEL - 1;
    }

    // Compile "forall i = a to b [grouping g] [@ p] s": the parent creates one child process per
    // group of g indices (opcodes 4, 79, 74, 75, 76) and waits for all of them (opcode 5); each
    // child runs s for its indices and ends with opcode 70.
    //   forall = "forall" i "=" e1 "to" e2 [ "grouping" g ] [ "@" p ] "do" statement
    // Generated code (the stack holds: address of i, next index, last index, group size):
    //           pushstkloc i; <e1>; <e2>; <g>       the four loop words
    //           clrchnoseq
    //           forgrp-test END                     no indices left: pop the four words
    //   GROUP:  findprctb  or  <p>                  processor of the next child
    //           forall                              create the child; it starts at BODY
    //           jmp NEXT                            the parent goes on
    //   BODY:   <statement>                         i is read with pushclsr (the child's own copy)
    //           ltincr-jmp BODY                     the next index of the group, if any
    //           procend-forall                      the child ends
    //   NEXT:   forgrp-incr GROUP                   next index += g; repeat
    //   END:    waitall                             wait for all children
    // FORLEV of i is > 0 in the body and < 0 in the "@" part, so FACTOR knows how to read i.
    void FORALLSTATEMENT(BlockLocal *bl)
    {
        TYPES CVT;
        ITEM X;
        long int I, J, LC1, LC2, LC3;
        bool TCRFLAG;
        SYMSET su;
        bl->FLEVEL = bl->FLEVEL + 1;
        INSYMBOL();
        if (SY == IDENT)
        {
            I = LOC(bl, ID);
            TAB[I].FORLEV = bl->FLEVEL;
            INSYMBOL();
            if (I == 0)
            {
                CVT = INTS;
            } else
            {
                if (TAB[I].OBJ == VARIABLE)
                {
                    CVT = TAB[I].TYP;
                    if (!TAB[I].NORMAL)
                    {
                        ERROR(26);  // Index Type Mismatch
                    } else
                    {
                        EMIT2(0, TAB[I].LEV, TAB[I].ADR);  // pushstkloc
                    }
                    if (!(CVT == NOTYP || CVT == INTS || CVT == BOOLS || CVT == CHARS))
                    {
                        ERROR(18);  // Forall Index Type
                    }
                } else
                {
                    ERROR(37);  // Variable Identifier
                    CVT = INTS;
                }
            }
        }
        else
        {
            su = bl->FSYS;
            su[BECOMES] = true;
            su[TOSY] = true;
            su[DOSY] = true;
            su[GROUPINGSY] = true;
            SKIP(su, 2);  // Identifier Expected
            CVT = INTS;
        }
        if (SY == BECOMES)
        {
            INSYMBOL();
            su = bl->FSYS;
            su[TOSY] = true;
            su[DOSY] = true;
            su[GROUPINGSY] = true;
            EXPRESSION(bl, su, X);
            if (X.TYP != CVT)
            {
                ERROR(19);  // Wrong Type
            }
        }
        else
        {
            su = bl->FSYS;
            su[TOSY] = true;
            su[DOSY] = true;
            su[GROUPINGSY] = true;
            SKIP(su, 51);  // expected: =
        }
        if (SY == TOSY)
        {
            INSYMBOL();
            su = bl->FSYS;
            su[ATSY] = true;
            su[DOSY] = true;
            su[GROUPINGSY] = true;
            EXPRESSION(bl, su, X);
            if (X.TYP != CVT)
            {
                ERROR(19);  // Wrong Type
            }
        }
        else
        {
            su = bl->FSYS;
            su[ATSY] = true;
            su[DOSY] = true;
            su[GROUPINGSY] = true;
            SKIP(su, 55);  // To Expected
        }
        if (SY == GROUPINGSY)
        {
            INSYMBOL();
            su = bl->FSYS;
            su[ATSY] = true;
            su[DOSY] = true;
            EXPRESSION(bl, su, X);
            if (X.TYP != INTS)
            {
                ERROR(45);  // Integer Required
            }
        }
        else
        {
            EMIT1(24, 1);  // pushimm
        }
        EMIT(4);  // clrchnoseq
        LC1 = LC;
        EMIT(75);  // forgrp-test
        LC2 = LC;
        TAB[I].FORLEV = -TAB[I].FORLEV;
        if (SY == ATSY)
        {
            INSYMBOL();
            su = bl->FSYS;
            su[DOSY] = true;
            EXPRESSION(bl, su, X);
            if (!(X.TYP == INTS || X.TYP == NOTYP))
            {
                ERROR(126);  // Integer Required
            }
        } else
        {
            EMIT(79);  // findprctb
        }
        if (SY == DOSY)
        {
            INSYMBOL();
        } else
        {
            ERROR(54);  // Do Expected
        }
        TAB[I].FORLEV = -TAB[I].FORLEV;
        bl->CREATEFLAG = false;
        if (SY == IDENT)
        {
            J = LOC(bl, ID);
            if (J != 0)
            {
                if (TAB[J].OBJ == PROZEDURE && TAB[J].LEV != 0)
                {
                    bl->CREATEFLAG = true;
                }
            }
        }
        if (bl->CREATEFLAG)
        {
            EMIT1(74, 1);  // forall
        } else
        {
            EMIT1(74, 0);  // forall
        }
        TCRFLAG = bl->CREATEFLAG;
        LC3 = LC;
        EMIT1(10, 0);  // jmp
        if (SY == LSETBRACK)
        {
            BLOCKSTATEMENT(bl);
        } else
        {
            su = bl->FSYS;
            STATEMENT(bl, su);
        }
        TAB[I].FORLEV = 0;
        if (TCRFLAG)
        {
            EMIT2(104, LC3 + 1, 1);  // ltincr-jmp
        } else
        {
            EMIT2(104, LC3 + 1, 0);  // ltincr-jmp
        }
        EMIT(70);  // procend-forall
        CODE[LC3].Y = LC;
        EMIT1(76, LC2);  // forgrp-incr
        CODE[LC1].Y = LC;
        EMIT(5);  // waitall
        bl->FLEVEL = bl->FLEVEL - 1;
        if (SYMCNT == 1)
        {
            LOCATION[LNUM] = LC;
        }
    }

    // Compile "fork": create one child process that runs a statement while the parent goes on.
    //   fork = "fork" [ "[" name { "," name } "]" ] [ "(" "@" p ")" ] statement
    // The names in [ ] are closure variables: the child gets copies of their values at the fork, so
    // "fork [i] f(i);" in a loop is safe although the parent changes i.
    // Generated code:
    //           seqoff
    //           pushstkloc ... (each closure variable)
    //           findprctb  or  <p>
    //           fork n,flag                         create the child; flag 1: it runs a call (wakepar)
    //           jmpseqon NEXT                       the parent goes on; the child skips this jump
    //           <statement>
    //           procend-fork
    //   NEXT:
    void FORKSTATEMENT(BlockLocal *bl)
    {
        ITEM X;
        int I;  // added local (unlikely intended to use global)
        int JUMPLC;
        SYMSET su;
        std::vector<int> closure;
        bl->CREATEFLAG = false;
        EMIT(106);  // seqoff
        INSYMBOL();
        if (SY == LBRACK)
        {
            INSYMBOL();

            while (SY == IDENT)
            {
                I = LOC(bl, ID);
                if (I != 0)
                {
                    if (!(TAB[I].TYP == INTS || TAB[I].TYP == CHARS || TAB[I].TYP == BOOLS))
                    {
                        su = 0;
                        su[LPARENT] = true;
                        su[LSETBRACK] = true;
                        su[RBRACK] = true;
                        su[COMMA] = true;
                        SKIP(su, 40);  // Type Error
                        continue;
                    }
                    else
                    {
                        closure.push_back(I);
                        TAB[I].FORLEV += 1;
                    }
                }
                else
                {
                    su = 0;
                    su[LPARENT] = true;
                    su[LSETBRACK] = true;
                    su[RBRACK] = true;
                    su[COMMA] = true;
                    SKIP(su, 0);  // Undefined Identifier
                }
                INSYMBOL();
                if (SY == COMMA)
                    INSYMBOL();
                else if (SY != RBRACK)
                {
                    su = 0;
                    su[LPARENT] = true;
                    su[LSETBRACK] = true;
                    su[RBRACK] = true;
                    su[IDENT] = true;
                    SKIP(su, 12);  // expected: ]
                    break;
                }
            }
            for (I = closure.size() - 1; I >= 0; I -= 1)
            {
                EMIT2(0, TAB[closure[I]].LEV, TAB[closure[I]].ADR);  // pushstkloc
            }
            if (SY != RBRACK)
            {
                su = 0;
                su[LPARENT] = true;
                su[LSETBRACK] = true;
                su[IDENT] = true;
                SKIP(su, 12);  // expected: ]
            }
            else
                INSYMBOL();
        }
        if (SY == LPARENT)
        {
            INSYMBOL();
            if (SY == ATSY)
            {
                INSYMBOL();
                su = bl->FSYS;
                su[RPARENT] = true;
                EXPRESSION(bl, su, X);
                if (!(X.TYP == INTS || X.TYP == NOTYP))
                {
                    ERROR(126);  // Integer Required
                }
            } else
            {
                ERROR(127);  // expected: @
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
            EMIT(79);  // findprctb
        }
        if (SY == IDENT)
        {
            I = LOC(bl, ID);
            if (I != 0)
            {
                if (TAB[I].OBJ == PROZEDURE && TAB[I].LEV != 0)
                {
                    bl->CREATEFLAG = true;
                }
            }
        }
        EMIT2(67, closure.size(), (bl->CREATEFLAG) ? 1 : 0);  // fork
        JUMPLC = LC;
        EMIT1(7, 0);  // jmpseqon
        STATEMENT(bl, bl->FSYS);
        EMIT(69);  // procend-fork
        CODE[JUMPLC].Y = LC;
        if (SYMCNT == 1)
        {
            LOCATION[LNUM] = LC;
        }
        for (I = 0; I < closure.size(); I += 1)
        {
            TAB[closure[I]].FORLEV -= 1;
        }
    }

    // Compile join: wait for one forked child (opcode 85).
    void JOINSTATEMENT(BlockLocal *bl)
    {
        EMIT(85);  // join
        INSYMBOL();
    }

    // Compile return [e]; (a float returned from an int function is truncated).
    void RETURNSTATEMENT(BlockLocal *bl)
    {
        ITEM X;
        INSYMBOL();
        if (RETURNTYPE.TYP != VOIDS)
        {
            EXPRESSION(bl, bl->FSYS, X);
            if (X.TYP == RECS || X.TYP == ARRAYS)
            {
                EMIT1(113, X.SIZE);  // cpymsg
            }
            if (!TYPE_COMPATIBLE(RETURNTYPE, X))
            {
                ERROR(118);  // Return Type
            } else
            {
                if (RETURNTYPE.TYP == REALS && X.TYP == INTS)
                {
                    EMIT(26);  // cnvi2r
                }
                if (INT_FROM_REAL(RETURNTYPE, X))
                {
                    EMIT1(8, 10);  // pushsys (int) truncate
                }
                EMIT(33);  // returnv
            }
        } else
        {
            EMIT(32);  // return
        }
    }

    // Compile break: a jump whose target FIXBREAKS fills in.
    void BREAKSTATEMENT(BlockLocal *bl)
    {
        EMIT1(10, BREAKLOC[BREAKPNT]);  // jmp
        BREAKLOC[BREAKPNT] = LC - 1;
        INSYMBOL();
    }

    // Compile continue: a jump whose target FIXCONTS fills in.
    void CONTINUESTATEMENT()
    {
        EMIT1(10, CONTLOC[CONTPNT]);  // jmp
        CONTLOC[CONTPNT] = LC - 1;
        INSYMBOL();
    }

    // Compile "move s [to p];": processor p (default: this one, self) will read stream s, so its
    // messages are delivered there (opcode 115).  Without it the first reader becomes the owner.
    void MOVESTATEMENT(BlockLocal *bl)
    {
        ITEM X;
        SYMSET su;
        INSYMBOL();
        su = bl->FSYS;
        su[TOSY] = true;
        BASICEXPRESSION(bl, su, X);
        if (!(X.ISADDR && X.TYP == CHANS))
        {
            ERROR(103);  // Stream
        }
        if (SY == TOSY)
        {
            INSYMBOL();
            su = bl->FSYS;
            su[SEMICOLON] = true;
            EXPRESSION(bl, su, X);
            if (!(X.TYP == INTS || X.TYP == NOTYP))
            {
                ERROR(126);  // Integer Required
            }
        } else
        {
            EMIT1(8, 19);  // pushsys self
        }
        EMIT(115);  // move
    }

    void INPUTSTATEMENT(BlockLocal *bl)
    {
        ITEM X;
        SYMSET su;
        INSYMBOL();
        if (SY == INSTR)
        {
            do
            {
                INSYMBOL();
                su = bl->FSYS;
                su[INSTR] = true;
                su[SEMICOLON] = true;
                BASICEXPRESSION(bl, su, X);
                if (!X.ISADDR)
                {
                    ERROR(131);  // Input Expression Invalid
                }
                else
                {
                    if (X.TYP == INTS || X.TYP == REALS || X.TYP == CHARS || X.TYP == NOTYP)
                    {
                        EMIT1(27, (int)X.TYP);  // cin
                    } else
                    {
                        ERROR(40);  // Type Error
                    }
                }
            } while (SY == INSTR);
        } else
        {
            ERROR(129);  // expected: >>
        }
    }

    // Compile cout.width(n) and cout.precision(n).
    void COUTMETHODS(BlockLocal *bl)
    {
        ALFA METHOD;
        ITEM X;
        SYMSET su;
        INSYMBOL();
        strcpy(METHOD, ID);
        if (SY != IDENT || (strcmp(ID, "WIDTH         ") != 0 && strcmp(ID, "PRECISION     ") != 0))
        {
            ERROR(133);  // Invalid Cout Method
        } else
        {
            INSYMBOL();
            if (SY == LPARENT)
            {
                INSYMBOL();
            } else
            {
                ERROR(9);  // expected: (
            }
            su = bl->FSYS;
            su[RPARENT] = true;
            EXPRESSION(bl, su, X);
            if (X.TYP != INTS)
            {
                ERROR(134);  // Integer Required
            }
            if (SY != RPARENT)
            {
                ERROR(4);  // expected: )
            }
            if (strcmp(METHOD, "WIDTH         ") == 0)
            {
                EMIT1(30, 1);  // setwidth/prec
            } else
            {
                EMIT1(30, 2);  // setwidth/prec
            }
        }
        INSYMBOL();
    }

    // Compile cout << e << ... (with setw, setprecision and endl).
    // The noswitchon ... noswitchoff around it keep the items of one statement together when several
    // processes print.
    void OUTPUTSTATEMENT(BlockLocal *bl)
    {
        ITEM X;
        SYMSET su;
        INSYMBOL();
        if (SY == PERIOD)
        {
            COUTMETHODS(bl);
        } else
        {
            EMIT(89);  // noswitchon
            if (SY == OUTSTR)
            {
                do
                {
                    INSYMBOL();
                    if (SY == ENDLSY)
                    {
                        EMIT(63);  // outendl
                        INSYMBOL();
                    } else if (SY == STRNG)
                    {
                        EMIT1(24, SLENG);  // pushimm
                        EMIT1(28, INUM);  // outstr
                        INSYMBOL();
                    // ... Updated Code ...
                    } else if (SY == COUTSY)
                    {
                        INSYMBOL();
                        if (SY == PERIOD) {
                            COUTMETHODS(bl);
                        } else {
                            ERROR(128);  // expected: <<
                        }
                    // ...     
                    } else
                    {
                        su = bl->FSYS;
                        su[OUTSTR] = true;
                        su[SEMICOLON] = true;
                        EXPRESSION(bl, su, X);

                        // ... Updated Code ...
                        if (X.TYP == PNTS && CTAB[X.REF].ELTYP == CHARS)
                        {
                            EMIT2(28, 1, 0);  // outstr
                        }

                        else if (!(STANTYPS[X.TYP])) {
                            ERROR(40);  // Type Error
                        }
                        else if (X.TYP == REALS)
                        {
                            EMIT(37);  // outreal

                        } else
                        {
                            EMIT1(29, (int)X.TYP);  // outint
                        }
                    }
                } while (SY == OUTSTR);
            } else
            {
                ERROR(128);  // expected: <<
            }
            EMIT(90);  // noswitchoff
        }
    }
    // The state of the switch statement being compiled, shared by SWITCHSTATEMENT, ONECASE and CASELABEL.
    struct SwitchLocal
    {
        ITEM X;
        int I, J, K, LC1, LC2, LC3;
        bool DEFOUND;
        struct {
            INDEX VAL, LC;
        } CASETAB[CSMAX + 1];
        BlockLocal *bl;
    };
    static void CASELABEL(SwitchLocal *);
    static void ONECASE(SwitchLocal *);
    // Compile one "case constant:" label and record it in the case table.
    // CASETAB[I] keeps the value of the label and the address of the statements after it.
    void CASELABEL(SwitchLocal *sl)
    {
        CONREC LAB = {NOTYP, 0l};
        long K;
        SYMSET su;
        su = sl->bl->FSYS;
        su[COLON] = true;
        CONSTANT(sl->bl, su, LAB);
        if (LAB.TP != sl->X.TYP)
        {
            ERROR(47);  // Struct Type Error
        } else if (sl->I == CSMAX)
        {
            FATAL(6);  // table full: code
        } else
        {
            sl->I = sl->I + 1;
            K = 0;
            sl->CASETAB[sl->I].VAL = (int)LAB.I;
            sl->CASETAB[sl->I].LC = LC;
            do
            {
                K = K + 1;
            } while (sl->CASETAB[K].VAL != LAB.I);
            if (K < sl->I)
            {
                ERROR(1);  // Multiple Definitions
            }
        }
    }

    // Compile the statements of one case of a switch.
    void ONECASE(SwitchLocal *sl)
    {
        SYMSET su;
        if (CONSTBEGSYS[SY])
        {
            CASELABEL(sl);
            if (SY == COLON)
            {
                INSYMBOL();
            } else
            {
                ERROR(5);  // expected: :
            }
            su = sl->bl->FSYS;
            su[CASESY] = true;
            su[SEMICOLON] = true;
            su[DEFAULTSY] = true;
            su[RSETBRACK] = true;
            while (STATBEGSYS[SY] || ASSIGNBEGSYS[SY])
            {
                STATEMENT(sl->bl, su);
            }
            su = 0;
            su[CASESY] = true;
            su[DEFAULTSY] = true;
            su[RSETBRACK] = true;
            TEST(su, sl->bl->FSYS, 125);  // Case End
        }
    }

    // Compile switch (e) { cases }: the cases are compiled first, then a case table of opcode 13
    // entries that opcode 12 searches at run time.
    // Code:   <e>; switch TABLE; <case 1>; <case 2>; ... <default>; jmp END; TABLE: pairs; END:
    // A pair is two entries of opcode 13: (0, value), (0, address); the default is (-1, 0), (0,
    // address).  A break is a jmp END; without one, control falls through into the next case, as in C.
    void SWITCHSTATEMENT(BlockLocal *bl)
    {
        struct SwitchLocal sl;
        memset(&sl, 0, sizeof(struct SwitchLocal));
        sl.bl = bl;
        SYMSET su;
        BREAKPNT = BREAKPNT + 1;
        BREAKLOC[BREAKPNT] = 0;
        INSYMBOL();
        if (SY == LPARENT)
        {
            INSYMBOL();
        } else
        {
            ERROR(9);  // expected: (
        }
        sl.I = 0;
        su = bl->FSYS;
        su[RPARENT] = true;
        su[COLON] = true;
        su[LSETBRACK] = true;
        su[CASESY] = true;
        EXPRESSION(bl, su, sl.X);
        if (!(sl.X.TYP == INTS || sl.X.TYP == BOOLS || sl.X.TYP == CHARS || sl.X.TYP == NOTYP))
        {
            ERROR(23);  // Type error after Switch
        }
        if (SY == RPARENT)
        {
            INSYMBOL();
        } else
        {
            ERROR(4);  // expected: )
        }
        sl.LC1 = LC;
        EMIT(12);  // switch
        if (SY == LSETBRACK)
        {
            INSYMBOL();
        } else
        {
            ERROR(106);  // expected: {
        }
        if (SY == CASESY)
        {
            INSYMBOL();
        } else
        {
            ERROR(124);  // Case Expected
        }
        ONECASE(&sl);
        while (SY == CASESY)
        {
            INSYMBOL();
            ONECASE(&sl);
        }
        sl.DEFOUND = false;
        if (SY == DEFAULTSY)
        {
            INSYMBOL();
            if (SY == COLON)
            {
                INSYMBOL();
            } else
            {
                ERROR(5);  // expected: :
            }
            sl.LC3 = LC;
            while (STATBEGSYS[SY] || ASSIGNBEGSYS[SY])
            {
                su = bl->FSYS;
                su[SEMICOLON] = true;
                su[RSETBRACK] = true;
                STATEMENT(bl, su);
            }
            sl.DEFOUND = true;
        }
        sl.LC2 = LC;
        EMIT(10);  // jmp
        CODE[sl.LC1].Y = LC;
        for (sl.K = 1; sl.K <= sl.I; sl.K++)
        {
            EMIT1(13, sl.CASETAB[sl.K].VAL);  // case table entry (value or address)
            EMIT1(13, sl.CASETAB[sl.K].LC);  // case table entry (value or address)
        }
        if (sl.DEFOUND)
        {
            EMIT2(13, -1, 0);  // case table entry (value or address)
            EMIT1(13, sl.LC3);  // case table entry (value or address)
        }
        EMIT1(10, 0);  // jmp
        CODE[sl.LC2].Y = LC;
        if (SYMCNT == 1)
        {
            LOCATION[LNUM] = LC;
        }
        if (SY == RSETBRACK)
        {
            INSYMBOL();
        } else
        {
            ERROR(104);  // expected: }
        }
        FIXBREAKS(LC);
    }

}
