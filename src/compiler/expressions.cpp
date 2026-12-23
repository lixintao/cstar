// expressions.cpp -- C* compiler: expressions and function calls.
//
// A recursive-descent parser, one function per precedence level:
// ASSIGNEXPRESSION > OREXPRESSION > ANDEXPRESSION > BOOLEXPRESSION >
// SIMPLEEXPRESSION > TERM > FACTOR, with SELECTOR for a[i], s.f and p->f.
// Each function emits the code that leaves the value (or the address, when
// ITEM.ISADDR) of its expression on the stack.  CALL compiles a call.
#include "compiler_internal.h"

namespace Cstar
{
    // Priorities.  Each priority level of C is one function that calls the next higher one:
    //   ASSIGNEXPRESSION   =  += -= *= /= %=   ? :        right associative
    //   OREXPRESSION       ||
    //   ANDEXPRESSION      &&
    //   BOOLEXPRESSION     == != < <= > >=               (one level, unlike C)
    //   SIMPLEEXPRESSION   + -
    //   TERM               * / %
    //   FACTOR             constants, variables, calls, ( ), unary operators
    // So the priority of the operators is in the structure of the calls, and a + b * c needs no
    // table: SIMPLEEXPRESSION compiles a, sees +, and calls TERM, which compiles all of b * c.
    //
    // The ITEM protocol.  The left side of = needs an address, the right side a value.  When
    // FACTOR sees a variable it does not know yet which one is needed, so it pushes the address
    // and returns ISADDR = true.  Whoever needs the value calls LOADVAL, which emits "pushind"
    // (load through the address) and sets ISADDR = false.

    // Compile ".field" after a struct value V: find the field and add its offset to the address on
    // the stack; V becomes the field.
    // Code: pushimm offset; addint.  The address of the struct is on the stack.
    void RSELECT(ITEM &V)
    {
        int A;
        if (SY == PERIOD)
            INSYMBOL();
        if (SY != IDENT)
        {
            ERROR(2);  // Identifier Expected
        }
        else if (V.TYP != RECS)
        {
            ERROR(31);  // Not a Structure
        }
        else
        {
            A = V.REF;
            strcpy(TAB[0].NAME, ID);
            while (strcmp(TAB[A].NAME, ID) != 0)
                A = TAB[A].LINK;
            if (A == 0)
                ERROR(0);  // Undefined Identifier
            else
            {
                EMIT1(24, TAB[A].ADR);  // pushimm
                EMIT(15);  // addint
                V.TYP = TAB[A].TYP;
                V.REF = TAB[A].REF;
                V.SIZE = TAB[A].SIZE;
            }
            INSYMBOL();
        }
    }
    // Compile "->field" (or *p) after a pointer V: load the pointer value, then select.
    // Code: pushind (the pointer value is the address of the struct); then as RSELECT.
    void PNTSELECT(ITEM &V)
    {
        int A;
        INSYMBOL();
        if (V.TYP != PNTS)
        {
            ERROR(13);  // Pointer Expected
        }
        else
        {
            A = V.REF;
            V.TYP = CTAB[A].ELTYP;
            V.REF = CTAB[A].ELREF;
            V.SIZE = CTAB[A].ELSIZE;
            EMIT(34);  // pushind
            RSELECT(V);
        }
    }
    // Compile the selectors that follow a variable: [index], .field, ->field; each turns the
    // address on the stack into the address of the part.
    //   selectors = { "[" expression { "," expression } "]" | "." field | "->" field }
    // Code of a[i]: <address of a>; <i>; pushaelstkloc ATAB-index, which checks the bounds.
    // Code of p[i] for a pointer p: <address of p>; pushind; <i>; add3 size.
    void SELECTOR(BlockLocal *bl, SYMSET FSYS, ITEM &V)
    {
        ITEM X;
        int A;
        SYMSET su;
        if (V.TYP == CHANS)
            ERROR(11);  // Stream Error
        su[COMMA] = true;
        su[RBRACK] = true;
        while (SELECTSYS[SY])
        {
            if (SY == LBRACK)
            {
                do
                {
                    INSYMBOL();
                    if (V.TYP == PNTS)
                    {
                        // p[i] is *(p + i): load the pointer, add i elements
                        // (opcode 110, as for p + i), and select the element.
                        A = V.REF;
                        EMIT(34);  // pushind
                        EXPRESSION(bl, FSYS | su, X);
                        if (X.TYP != INTS && X.TYP != CHARS)
                            ERROR(26);  // Index Type Mismatch
                        else
                            EMIT2(110, CTAB[A].ELSIZE, 0);  // add3
                        V.TYP = CTAB[A].ELTYP;
                        V.REF = CTAB[A].ELREF;
                        V.SIZE = CTAB[A].ELSIZE;
                        if (V.TYP == VOIDS)
                            ERROR(28);  // Not an Array
                        continue;
                    }
                    EXPRESSION(bl, FSYS | su, X);
                    if (V.TYP != ARRAYS)
                        ERROR(28);  // Not an Array
                    else
                    {
                        A = V.REF;
                        if (ATAB[A].INXTYP != X.TYP)
                            ERROR(26);  // Index Type Mismatch
                        else EMIT1(21, A);  // pushaelstkloc
                        V.TYP = ATAB[A].ELTYP;
                        V.REF = ATAB[A].ELREF;
                        V.SIZE = ATAB[A].ELSIZE;
                    }
                } while (SY == COMMA);
                if (SY == RBRACK)
                    INSYMBOL();
                else
                    ERROR(12);  // expected: ]
            }
            else if (SY == PERIOD)
                RSELECT(V);
            else
                PNTSELECT(V);
        }
        su = 0;
        TEST(FSYS, su, 6);  // Syntax Error
    }
    // V is a stream: make V describe the type of the values it carries.
    // Used by send and recv to compare the type of the message with that of the variable.
    void CHANELEMENT(ITEM &V)
    {
        int vref = V.REF;
        V.TYP = CTAB[vref].ELTYP;
        V.SIZE = CTAB[vref].ELSIZE;
        V.REF = CTAB[vref].ELREF;
    }
    // Compile a factor: a constant, variable, function call, (expression), cast, unary operator
    // (-, !, *, &, ++, --), sizeof, new, or a C* built-in (self, clock, ...).  The result is
    // described by X: its type, and whether the stack holds its address (X.ISADDR) or its value.
    //   factor = constant | string | name { selector } [ "??" ] | name "(" arguments ")"
    //          | "(" expression ")" | "(" type ")" factor
    //          | ( "!" | "*" | "&" | "+" | "-" | "++" | "--" ) factor | factor ( "++" | "--" )
    //          | "sizeof" "(" type ")" | "new" type | "self" | "clock" | ... | "threadIdx" "." "x" ...
    // How a variable is addressed depends on what its TAB entry says:
    //   NORMAL                  pushstkloc LEV,ADR   (0) its address
    //   a reference parameter   pushvar LEV,ADR      (1) the address that it holds
    //   forall index, closure   pushclsr LEV,ADR     (73) the value of the process's own copy
    //   forall index after "@"  pushforindex         (81) the value of the parent's loop counter
    void FACTOR(BasicLocal *bx, SYMSET &FSYS, ITEM &X)
    {
        int A, I, J;
        TYPES TYPCAST;
        long CASTREF = 0;   // CTAB index of a pointer cast's type
        SYMSET su, sv;
        su = 0;
        su[DBLQUEST] = true;
        X.TYP = NOTYP;
        X.REF = 0;
        X.ISADDR = true;
        TEST(FACBEGSYS, FSYS, 8);  // Expression Error
        if (SY == IDENT && CUDABUILTIN(ID) >= 0)
        {
            // CUDA: threadIdx.x, blockIdx.y, blockDim.z, gridDim.x, ...: opcode 120 pushes
            // the value of the thread that executes it (Y = 3 * variable + component).
            A = CUDABUILTIN(ID);
            INSYMBOL();
            J = -1;
            if (SY == PERIOD)
            {
                INSYMBOL();
                if (SY == IDENT && ID[1] == ' ' && ID[0] >= 'X' && ID[0] <= 'Z')
                    J = ID[0] - 'X';
                if (SY == IDENT)
                    INSYMBOL();
            }
            if (J < 0)
                ERROR(158);  // CUDA Built-in Variable
            EMIT1(120, 3 * A + (J < 0 ? 0 : J));  // cudaidx
            X.TYP = INTS;
            X.SIZE = 1;
            X.ISADDR = false;
        }
        else if (SY == IDENT)
        {
            I = LOC(bx->bl, ID);
            INSYMBOL();
            switch (TAB[I].OBJ)
            {
                case KONSTANT:
                    X.TYP = TAB[I].TYP;
                    X.REF = 0;
                    X.ISADDR = false;
                    if (TAB[I].TYP == REALS)
                    {
                        EMIT1(87, TAB[I].ADR);  // pushrconst
                    } else
                    {
                        EMIT1(24, TAB[I].ADR);  // pushimm
                    }
                    break;
                case VARIABLE:
                    X.TYP = TAB[I].TYP;
                    X.REF = TAB[I].REF;
                    X.SIZE = TAB[I].SIZE;
                    if (SELECTSYS[SY])
                    {
                        bx->F = (TAB[I].NORMAL) ? 0 : 1;
                        EMIT2(bx->F, TAB[I].LEV, TAB[I].ADR);
                        SELECTOR(bx->bl, FSYS | su, X);
                        if (X.TYP == CHANS && SY == DBLQUEST)
                        {
                            INSYMBOL();
                            EMIT(94);  // tststrm
                            X.TYP = BOOLS;
                            X.ISADDR = false;
                        }
                    } else
                    {
                        if (TAB[I].FORLEV == 0)
                        {
                            if (X.TYP == CHANS && SY == DBLQUEST)
                            {
                                INSYMBOL();
                                X.TYP = BOOLS;
                                X.ISADDR = false;
                                if (TAB[I].NORMAL)
                                    bx->F = 95;
                                else
                                    bx->F = 96;
                            } else
                            {
                                if (TAB[I].NORMAL)
                                    bx->F = 0;
                                else
                                    bx->F = 1;
                            }
                            EMIT2(bx->F, TAB[I].LEV, TAB[I].ADR);
                            if (bx->F == 0 && TAB[I].PNTPARAM)
                                bx->F = 1;
                        } else
                        {
                            X.ISADDR = false;
                            if (TAB[I].FORLEV > 0)
                            {
                                EMIT2(73, TAB[I].LEV, TAB[I].ADR);  // pushclsr
                            } else
                            {
                                EMIT(81);  // pushforindex
                            }
                        }
                    }
                    break;
                case TYPE1:
                case PROZEDURE:
                case COMPONENT:
                    ERROR(44);  // Variable or Constant
                    break;
                case FUNKTION:
                    X.TYP = TAB[I].TYP;
                    X.REF = TAB[I].FREF;
                    X.SIZE = TAB[I].SIZE;
                    X.ISADDR = false;
                    if (TAB[I].LEV != 0)
                    {
                        CALL(bx->bl, FSYS, I);
                    } else if (TAB[I].ADR == 24)
                    {
                        if (SY == LPARENT)
                            INSYMBOL();
                        else
                            ERROR(9);  // expected: (
                        su = 0;
                        su[IDENT] = true;
                        su[STRUCTSY] = true;
                        sv = FSYS;
                        sv[RPARENT] = true;
                        TEST(su, sv, 6);  // Syntax Error
                        if (SY == IDENT)
                        {
                            J = LOC(bx->bl, ID);
                            if (TAB[J].OBJ == VARIABLE)
                            {
                                EMIT1(24, TAB[J].SIZE);  // pushimm
                            } else if (TAB[J].OBJ == TYPE1)
                            {
                                EMIT1(24, TAB[J].ADR);  // pushimm
                            } else
                            {
                                ERROR(6);  // Syntax Error
                            }
                        } else if (SY == STRUCTSY)
                        {
                            INSYMBOL();
                            if (SY == IDENT)
                            {
                                ALFA TAG;
                                TAGNAME(TAG, ID);
                                J = LOC(bx->bl, TAG);
                                if (J != 0)
                                {
                                    if (TAB[J].OBJ != STRUCTAG)
                                        ERROR(108);  // Struct Type Expected
                                    else
                                        EMIT1(24, TAB[J].ADR);  // pushimm
                                }
                            } else
                            {
                                ERROR(6);  // Syntax Error
                            }
                        } else
                        {
                            ERROR(6);  // Syntax Error
                        }
                        INSYMBOL();
                        if (SY == RPARENT)
                            INSYMBOL();
                        else
                            ERROR(4);  // expected: )
                    }
                    else
                    {
                        if (SY == LPARENT)
                        {
                            INSYMBOL();
                            if (SY == RPARENT)
                                INSYMBOL();
                            else
                                ERROR(4);  // expected: )
                        }
                        EMIT1(8, TAB[I].ADR);  // pushsys
                    }
                    break;
                default:
                    break;
            }
        }
        else if (SY == CHARCON || SY == INTCON)
        {
            if (SY == CHARCON)
            {
                X.TYP = CHARS;
            } else
            {
                X.TYP = INTS;
            }
            EMIT1(24, INUM);  // pushimm
            X.REF = 0;
            X.ISADDR = false;
            INSYMBOL();
        } else if (SY == STRNG)
        {
            X.TYP = PNTS;
            ENTERCHANNEL();
            CTAB[C].ELTYP = CHARS;
            CTAB[C].ELREF = 0;
            CTAB[C].ELSIZE = 1;
            X.REF = C;
            X.ISADDR = false;
            EMIT2(13, INUM, SLENG);  // str2stk
            INSYMBOL();
        } else if (SY == REALCON)
        {
            X.TYP = REALS;
            CONTABLE[CPNT] = RNUM;
            EMIT1(87, CPNT);  // pushrconst
            if (CPNT >= RCMAX)
            {
                FATAL(9);  // table full: streams
            } else
            {
                CPNT = CPNT + 1;
            }
            X.REF = 0;
            X.ISADDR = false;
            INSYMBOL();
        } else if (SY == LPARENT)
        {
            INSYMBOL();
            TYPCAST = NOTYP;
            // a cast names any type: (int), (float *), (struct element *),
            // (elt *).  IS_TYPE_NAME tells a cast from an expression in parentheses.
            if (SY == STRUCTSY || SY == SHORTSY || SY == LONGSY || SY == UNSIGNEDSY ||
                (SY == IDENT && IS_TYPE_NAME(bx->bl, ID)))
            {
                {
                    TYPES CASTTP;
                    long CASTRF, CASTSZ;
                    SYMSET su = FSYS;
                    su[TIMES] = true;
                    su[RPARENT] = true;
                    TYPF(bx->bl, su, CASTTP, CASTRF, CASTSZ);
                    while (SY == TIMES)  // build the pointer type (C_PNTCHANTYP also
                    {                    // accepts [ and stream, which a cast does not)
                        INSYMBOL();
                        ENTERCHANNEL();
                        CTAB[C].ELTYP = CASTTP;
                        CTAB[C].ELREF = (int)CASTRF;
                        CTAB[C].ELSIZE = (int)CASTSZ;
                        CASTTP = PNTS;
                        CASTRF = C;
                        CASTSZ = 1;
                    }
                    TYPCAST = CASTTP;
                    CASTREF = CASTRF;
                    if (SY != RPARENT)
                    {
                        ERROR(121);  // Type Cast
                    } else
                    {
                        INSYMBOL();
                    }
                    if (!(STANTYPS[TYPCAST] || TYPCAST == PNTS))
                    {
                        ERROR(121);  // Type Cast
                    }
                    FACTOR(bx, FSYS, X);
                    if (X.ISADDR)
                    {
                        LOADVAL(X);
                    }
                    if (TYPCAST == INTS)
                    {
                        if (X.TYP == REALS)
                        {
                            EMIT1(8, 10);  // pushsys (int) truncate
                        }
                    } else if (TYPCAST == BOOLS)
                    {
                        if (X.TYP == REALS)
                        {
                            EMIT1(8, 10);  // pushsys (int) truncate
                        }
                        EMIT(114);  // boolcast
                    } else if (TYPCAST == CHARS)
                    {
                        if (X.TYP == REALS)
                        {
                            EMIT1(8, 10);  // pushsys (int) truncate
                        }
                        EMIT1(8, 5);  // pushsys (char)
                    } else if (TYPCAST == REALS)
                    {
                        EMIT(26);  // cnvi2r
                    } else if (TYPCAST == PNTS)
                    {
                        if (X.TYP != PNTS)  // any pointer, not only void *
                        {
                            ERROR(121);  // Type Cast
                        }
                        X.REF = (int)CASTREF;
                    }
                    else
                    {
                        ERROR(121);  // Type Cast
                    }
                    X.TYP = TYPCAST;
                }
            }
            if (TYPCAST == NOTYP)
            {
                sv = FSYS;
                sv[RPARENT] = true;
                BASICEXPRESSION(bx->bl, sv, X);
                if (SY == RPARENT)
                {
                    INSYMBOL();
                } else
                {
                    ERROR(4);  // expected: )
                }
            }
        } else if (SY == NOTSY)
        {
            INSYMBOL();
            FACTOR(bx, FSYS, X);
            if (X.ISADDR)
            {
                LOADVAL(X);
            }
            if (X.TYP == BOOLS)
            {
                EMIT(35);  // not
            } else if (X.TYP != NOTYP)
            {
                ERROR(32);  // Boolean Type Required
            }
        } else if (SY == TIMES)
        {
            INSYMBOL();
            FACTOR(bx, FSYS, X);
            if (X.ISADDR)
            {
                LOADVAL(X);
            }
            if (X.TYP == PNTS)
            {
                int A = X.REF;
                X.TYP = CTAB[A].ELTYP;
                X.REF = CTAB[A].ELREF;
                X.SIZE = CTAB[A].ELSIZE;
                X.ISADDR = true;
            } else if (X.TYP != NOTYP)
            {
                ERROR(13);  // Pointer Expected
            }
        } else if (SY == PLUS || SY == MINUS)
        {
            int OP = SY;
            INSYMBOL();
            FACTOR(bx,FSYS, X);
            if (X.ISADDR)
            {
                LOADVAL(X);
            }
            if (X.TYP == INTS || X.TYP == REALS || X.TYP == CHARS || X.TYP == PNTS)
            {
                if (OP == MINUS)
                {
                    EMIT(36);  // negate
                }
            } else
            {
                ERROR(33);  // Expression Type
            }
        } else if (SY == INCREMENT)
        {
            INSYMBOL();
            FACTOR(bx, FSYS, X);
            if (!(X.TYP == NOTYP || X.TYP == INTS || X.TYP == REALS || X.TYP == CHARS || X.TYP == PNTS))
            {
                ERROR(110);  // Increment Error
            } else
            {
                if ((X.TYP == NOTYP || X.TYP == INTS || X.TYP == REALS || X.TYP == CHARS) && !X.ISADDR)
                {
                    ERROR(110);  // Increment Error
                }
                int A = 1;
                if (X.TYP == PNTS)
                {
                    A = CTAB[X.REF].ELSIZE;
                }
                if (X.TYP != NOTYP)
                {
                    EMIT2(108, A, 0);  // incr
                }
                X.ISADDR = false;
            }
        } else if (SY == DECREMENT)
        {
            INSYMBOL();
            FACTOR(bx, FSYS, X);
            if (!(X.TYP == NOTYP || X.TYP == INTS || X.TYP == REALS || X.TYP == CHARS || X.TYP == PNTS))
            {
                ERROR(111);  // Decrement Error
            } else
            {
                if ((X.TYP == NOTYP || X.TYP == INTS || X.TYP == REALS || X.TYP == CHARS) && !X.ISADDR)
                {
                    ERROR(111);  // Decrement Error
                }
                A = 1;
                if (X.TYP == PNTS)
                {
                    A = CTAB[X.REF].ELSIZE;
                }
                if (X.TYP != NOTYP)
                {
                    EMIT2(109, A, 0);  // decr
                }
                X.ISADDR = false;
            }
        }
        if (SELECTSYS[SY] && X.ISADDR)
        {
            su = FSYS;
            su[DBLQUEST] = true;
            SELECTOR(bx->bl, su, X);
        }
        switch(SY)
        {
            case DBLQUEST:
                if (X.TYP == CHANS)
                {
                    INSYMBOL();
                    EMIT(94);  // tststrm
                    X.TYP = BOOLS;
                    X.ISADDR = false;
                } else
                    ERROR(103);  // Stream
                break;
            case INCREMENT:
                if (!(X.TYP == NOTYP || X.TYP == INTS || X.TYP == REALS || X.TYP == CHARS || X.TYP == PNTS))
                {
                    ERROR(110);  // Increment Error
                } else
                {
                    if (!(X.TYP == NOTYP || X.TYP == INTS || X.TYP == REALS || X.TYP == CHARS) && !X.ISADDR)
                        ERROR(110);  // Increment Error
                    A = 1;
                    if (X.TYP == PNTS)
                        A = CTAB[X.REF].ELSIZE;
                    if (X.TYP != NOTYP)
                        EMIT2(108, A, 1);  // incr
                    X.ISADDR = false;
                }
                INSYMBOL();
                break;
            case DECREMENT:
                if (!(X.TYP == NOTYP || X.TYP == INTS || X.TYP == REALS || X.TYP == CHARS || X.TYP == PNTS))
                {
                    ERROR(111);  // Decrement Error
                } else
                {
                    if (!(X.TYP == NOTYP || X.TYP == INTS || X.TYP == REALS || X.TYP == CHARS) && !X.ISADDR)
                        ERROR(111);  // Decrement Error
                    A = 1;
                    if (X.TYP == PNTS)
                        A = CTAB[X.REF].ELSIZE;
                    if (X.TYP != NOTYP)
                        EMIT2(109, A, 1);  // decr
                    X.ISADDR = false;
                }
                INSYMBOL();
                break;
            default:
                break;
        }
        TEST(FSYS, FACBEGSYS, 6);  // Syntax Error
    }
    // Compile a full expression (assignments and the comma operator included) and describe its
    // result in X.
    // An expression whose value is wanted: the result is never an address of a simple value.
    void EXPRESSION(BlockLocal *bl, SYMSET FSYS, ITEM &X)
    {
    bool ADDR_REQUIRED;
    long RF, SZ;
    TYPES TP;
    SYMSET su, sv;
    if (SY == ADDRSY) {
        ADDR_REQUIRED = true;
        INSYMBOL();
    } else {
        ADDR_REQUIRED = false;
    }
    su = FSYS;
    su[TIMES] = true;
    su[CHANSY] = true;
    su[LBRACK] = true;
    if (SY == NEWSY) {
        INSYMBOL();
        TYPF(bl, su, TP, RF, SZ);
        C_PNTCHANTYP(bl, TP, RF, SZ);
        ENTERCHANNEL();
        CTAB[C].ELTYP = TP;
        CTAB[C].ELREF = RF;
        CTAB[C].ELSIZE = SZ;
        X.TYP = PNTS;
        X.SIZE = 1;
        X.REF = C;
        EMIT2(99, (TP == REALS) ? 1 : 0, SZ);   // new T
    } else {
        BASICEXPRESSION(bl, FSYS, X);
        if (ADDR_REQUIRED) {
            if (!X.ISADDR) {
                ERROR(115);  // Improper Type
            } else {
                ENTERCHANNEL();
                CTAB[C].ELTYP = X.TYP;
                CTAB[C].ELREF = X.REF;
                CTAB[C].ELSIZE = X.SIZE;
                X.TYP = PNTS;
                X.SIZE = 1;
                X.REF = C;
            }
        } else {
            if (X.ISADDR) {
                LOADVAL(X);
            }
        }
    }
    X.ISADDR = false;
}
    // If X is an address of a simple value on the stack, emit the load (opcode 34) so the stack
    // holds the value.
    void LOADVAL(ITEM& X) {
        if (STANTYPS[X.TYP] || X.TYP == PNTS || X.TYP == LOCKS)
        {
            EMIT(34);  // pushind
        }
        if (X.TYP == CHANS) {
            ERROR(143);  // Stream Error
        }
        X.ISADDR = false;
    }
    // Compile an expression without the comma operator.
    // The result may still be an address (X.ISADDR), as send, recv, cin and & need.
    void BASICEXPRESSION(BlockLocal *bl, SYMSET FSYS, ITEM &X) {
        BasicLocal bx;
        bx.F = 0;
        bx.Y = {NOTYP, 0, 0, false};
        bx.OP = INTCON;  // initial value only, no meaning
        bx.bl = bl;
        SYMSET su = FSYS;
        ASSIGNEXPRESSION(&bx, su, X);
    }
    // Compile a term: factors joined by *, / and %.
    //   term = factor { ( "*" | "/" | "%" ) factor }
    // Code: <left>; <right>; times | intdiv (int / int) | realdiv | intmod.  The operators group to
    // the left because the loop emits each operation as soon as its right operand is compiled.
    void TERM(BasicLocal *bx, SYMSET &FSYS, ITEM &X)
    {
        ITEM Y = {NOTYP, 0, 0, false};
        SYMBOL OP;
        SYMSET su, sv;
        su = 0;
        su[TIMES] = true;
        su[IMOD] = true;
        su[RDIV] = true;
        sv = su | FSYS;
        FACTOR(bx, sv, X);
        if (su[SY] && X.ISADDR)
            LOADVAL(X);
        while (su[SY])
        {
            OP = SY;
            INSYMBOL();
            FACTOR(bx, sv, Y);
            if (Y.ISADDR)
                LOADVAL(Y);
            if (OP == TIMES)
            {
                X.TYP = RESULTTYPE(X.TYP, Y.TYP);
                if (X.TYP == INTS || X.TYP == REALS) EMIT(57);  // times
            } else if (OP == RDIV)
            {
                if (X.TYP == INTS && Y.TYP == INTS) EMIT(58);  // intdiv
                else
                {
                    X.TYP = RESULTTYPE(X.TYP, Y.TYP);
                    if (X.TYP != NOTYP) X.TYP = REALS;
                    EMIT(88);  // realdiv
                }
            } else
            {
                if (X.TYP == INTS && Y.TYP == INTS) EMIT(59);  // intmod
                else
                {
                    if (X.TYP != NOTYP && Y.TYP != NOTYP) ERROR(34);  // Integer Type Required
                    X.TYP = NOTYP;
                }
            }
        }
    }
    // Compile a simple expression: terms joined by + and - (with pointer arithmetic: p + i moves
    // by whole elements).
    //   simple = term { ( "+" | "-" ) term }
    // Code: <left>; <right>; add | sub.  Pointers: p + i is "add3 size" (address + i * size), and
    // p - q is a sub.
    void SIMPLEEXPRESSION(BasicLocal *bx, SYMSET &FSYS, ITEM &X)
    {
        ITEM Y = {NOTYP, 0, 0, false};
        SYMBOL OP;
        SYMSET su, sv;
        su = 0;
        su[PLUS] = true;
        su[MINUS] = true;
        sv = FSYS | su;
        TERM(bx, sv, X);
        if ((SY == PLUS || SY == MINUS) && X.ISADDR)
            LOADVAL(X);
        while (SY == PLUS || SY == MINUS)
        {
            OP = SY;
            INSYMBOL();
            TERM(bx, sv, Y);
            if (Y.ISADDR)
                LOADVAL(Y);
            if (X.TYP == PNTS && Y.TYP == INTS)
            {
                if (OP == MINUS)
                    EMIT(36);  // negate
                EMIT2(110, CTAB[X.REF].ELSIZE, 0);  // add3
            }
            if (X.TYP == INTS && Y.TYP == PNTS)
            {
                if (OP == MINUS)
                {
                    ERROR(113);  // Pointer Arithmetic
                    X.TYP = NOTYP;
                }
                else
                    EMIT2(110, CTAB[Y.REF].ELSIZE, 1);  // add3
            }
            if (X.TYP == PNTS && Y.TYP == PNTS && OP == MINUS)
            {
                X.TYP = INTS;
                EMIT(53);  // sub
            }
            else
            {
                X.TYP = SUMRESULTTYPE(X.TYP, Y.TYP);
                if (X.TYP == INTS || X.TYP == REALS || X.TYP == CHARS)
                {
                    if (OP == PLUS) EMIT(52);  // add
                    else EMIT(53);  // sub
                }
            }
        }
    }
    // Compile a comparison: simple expressions joined by ==, !=, <, <=, >, >=.
    //   comparison = simple [ ( "==" | "!=" | "<" | "<=" | ">" | ">=" ) simple ]
    // Code: <left>; <right>; cmpeq..cmpge.  The result is a BOOLS value, 0 or 1.
    void BOOLEXPRESSION(BasicLocal *bx, SYMSET &FSYS, ITEM &X)
    {
        ITEM Y = {NOTYP, 0, 0, false};
        SYMBOL OP;
        SYMSET su, sv, sz;
        su = 0;
        su[EQL] = true;
        su[NEQ] = true;
        su[LSS] = true;
        su[LEQ] = true;
        su[GTR] = true;
        su[GEQ] = true;
        sv = 0;
        sv[NOTYP] = true;
        sv[BOOLS] = true;
        sv[INTS] = true;
        sv[REALS] = true;
        sv[CHARS] = true;
        sv[PNTS] = true;
        sz = su | FSYS;
        SIMPLEEXPRESSION(bx, sz, X);
        if (su[SY])
        {
            if (X.ISADDR)
                LOADVAL(X);
            OP = SY;
            INSYMBOL();
            SIMPLEEXPRESSION(bx, FSYS, Y);
            if (Y.ISADDR)
                LOADVAL(Y);
            if (sv[X.TYP]) {
                if (X.TYP == Y.TYP || (X.TYP == INTS && Y.TYP == REALS) || (X.TYP == REALS && Y.TYP == INTS))
                {
                    switch (OP)
                    {
                        case EQL:
                            EMIT(45);  // cmpeq
                            break;
                        case NEQ:
                            EMIT(46);  // cmpne
                            break;
                        case LSS:
                            EMIT(47);  // cmplt
                            break;
                        case LEQ:
                            EMIT(48);  // cmple
                            break;
                        case GTR:
                            EMIT(49);  // cmpgt
                            break;
                        case GEQ:
                            EMIT(50);  // cmpge
                            break;
                        default:
                            break;
                    }
                }
                else
                    ERROR(35);  // Types
            }
            X.TYP = BOOLS;
        }
    }
    // Compile "a && b && ...": opcode 116 (andjump) skips the rest once a part is false (C short-
    // circuit evaluation).
    // Code of a && b:   <a>; andjump END; <b>; END:
    // andjump leaves the 0 on the stack when it jumps, and pops the 1 when it does not, so exactly
    // one word, the result, is on the stack at END.
    void ANDEXPRESSION(BasicLocal *bx, SYMSET &FSYS, ITEM &X)
    {
        ITEM Y = {NOTYP, 0, 0, false};
        SYMBOL OP;
        SYMSET su;
        su = FSYS;
        su[ANDSY] = true;
        BOOLEXPRESSION(bx, su, X);
        if (SY == ANDSY && X.ISADDR)
            LOADVAL(X);
        while (SY == ANDSY)
        {
            // short circuit: andjump (116) skips the right operand when the
            // left one is false.
            int JUMPLC = LC;
            OP = SY;
            EMIT1(116, 0);  // andjump
            INSYMBOL();
            BOOLEXPRESSION(bx, su, Y);
            if (Y.ISADDR)
                LOADVAL(Y);
            CODE[JUMPLC].Y = LC;
            if (X.TYP == BOOLS && Y.TYP == BOOLS)
                ;
            else
            {
                if (X.TYP != NOTYP && Y.TYP != NOTYP)
                    ERROR(32);  // Boolean Type Required
                X.TYP = NOTYP;
            }
        }
    }
    // Compile "a || b || ...": opcode 117 (orjump) skips the rest once a part is true.
    // Code of a || b:   <a>; orjump END; <b>; END:
    void OREXPRESSION(BasicLocal *bx, SYMSET FSYS, ITEM &X)
    {
        ITEM Y = {NOTYP, 0, 0, false};
        SYMBOL OP;
        SYMSET su;
        su = FSYS;
        su[ORSY] = true;
        ANDEXPRESSION(bx, su, X);
        while (SY == ORSY)
        {
            if (X.ISADDR)
                LOADVAL(X);
            // short circuit: orjump (117) skips the right operand when the
            // left one is true.
            int JUMPLC = LC;
            OP = SY;
            EMIT1(117, 0);  // orjump
            INSYMBOL();
            ANDEXPRESSION(bx, su, Y);
            if (Y.ISADDR)
                LOADVAL(Y);
            CODE[JUMPLC].Y = LC;
            if (X.TYP == BOOLS && Y.TYP == BOOLS)
                ;
            else
            {
                if (X.TYP != NOTYP && Y.TYP != NOTYP)
                    ERROR(32);  // Boolean Type Required
                X.TYP = NOTYP;
            }
        }
    }
    // Compile a compound assignment "x op= y" (+=, -=, *=, /=, %=, ...).
    // Code of x += e:   <address of x>; pushfm[T] (x's value, keeping the address); <e>; add; store
    // so the address of x is computed only once: a[f()] += 1 calls f once.
    void COMPASSIGNEXP(BasicLocal *bx, SYMSET &FSYS, ITEM &X)
    {
        ITEM Y = {NOTYP, 0, 0, false};
        ITEM Z = {NOTYP, 0, 0, false};
        SYMBOL OP;
        int SF;
        OP = SY;
        SF = bx->F;
        if (!X.ISADDR)
        {
            ERROR(114);  // Assignment Error
            X.TYP = NOTYP;
        }
        if (X.TYP == CHANS)
        {
            ERROR(114);  // Assignment Error
            X.TYP = NOTYP;
        }
        EMIT(14);  // pushfm[T]
        Z = X;
        Z.ISADDR = false;
        INSYMBOL();
        EXPRESSION(bx->bl, FSYS, Y);
        switch (OP)
        {
            case PLUSEQ:
            case MINUSEQ:
                if (Y.ISADDR)
                    LOADVAL(Y);
                if (Z.TYP == PNTS && Y.TYP == INTS)
                {
                    if (OP == MINUSEQ) EMIT(36);  // negate
                    EMIT2(110, CTAB[Z.REF].ELSIZE, 0);  // add3
                }
                if (Z.TYP == INTS && Y.TYP == PNTS)
                {
                    if (OP == MINUSEQ)
                    {
                        ERROR(113);  // Pointer Arithmetic
                        Z.TYP = NOTYP;
                    }
                    else
                        EMIT2(110, CTAB[Y.REF].ELSIZE, 1);  // add3
                }
                if (Z.TYP == PNTS && Y.TYP == PNTS && OP == MINUSEQ)
                {
                    Z.TYP = INTS;
                    EMIT(53);  // sub
                }
                else
                {
                    Z.TYP = SUMRESULTTYPE(Z.TYP, Y.TYP);
                    if (Z.TYP == INTS || Z.TYP == REALS || Z.TYP == CHARS)
                    {
                        if (OP == PLUSEQ) EMIT(52);  // add
                        else EMIT(53);  // sub
                    }
                }
                break;
            case TIMESEQ:
            case RDIVEQ:
            case IMODEQ:
                if (Y.ISADDR) LOADVAL(Y);
                if (OP == TIMESEQ)
                {
                    Z.TYP = RESULTTYPE(Z.TYP, Y.TYP);
                    if (Z.TYP == INTS || Z.TYP == REALS) EMIT(57);  // times
                } else if (OP == RDIVEQ)
                {
                    if (Z.TYP == INTS && Y.TYP == INTS) EMIT(58);  // intdiv
                    else
                    {
                        Z.TYP = RESULTTYPE(Z.TYP, Y.TYP);
                        if (Z.TYP != NOTYP) Z.TYP = REALS;
                        EMIT(88);  // realdiv
                    }
                } else
                {
                    if (Z.TYP == INTS && Y.TYP == INTS) EMIT(59);  // intmod
                    else
                    {
                        if (Z.TYP != NOTYP && Y.TYP != NOTYP) ERROR(34);  // Integer Type Required
                        Z.TYP = NOTYP;
                    }
                }
                break;
            default:
                break;
        }
        if (!TYPE_COMPATIBLE(X, Z)) ERROR(46);  // Types Incompatible (=)
        else
        {
            if (INT_FROM_REAL(X, Z)) EMIT1(8, 10);  // pushsys (int) truncate
            if (X.TYP == REALS && Z.TYP == INTS) EMIT1(91, SF);  // stint2real
            EMIT1(38, SF);  // stindstk
        }
        X.ISADDR = false;
    }
    // Compile the rest of "c ? a : b" ; X describes the condition c, already
    // compiled.  Code: c; popjmpfalse ELSE; a; [cnvi2r]; jmp END; ELSE: b; [cnvi2r]; END:
    // If one of a, b is an int and the other a float, the int one is converted, so the result
    // is a float either way; the then-branch gets a noop placeholder that becomes cnvi2r when
    // b turns out to be a float.  Nested conditionals group to the right (a ? b : c ? d : e).
    void CONDEXPRESSION(BasicLocal *bx, SYMSET &FSYS, ITEM &X)
    {
        ITEM Y, Z;
        SYMSET su;
        int JFALSE, JEND, CONV;
        if (X.ISADDR)
            LOADVAL(X);
        if (!STANTYPS[X.TYP] && X.TYP != PNTS)
            ERROR(17);  // Boolean Required
        INSYMBOL();
        JFALSE = LC;
        EMIT1(11, 0);  // popjmpfalse
        su = FSYS;
        su[COLON] = true;
        EXPRESSION(bx->bl, su, Y);
        CONV = LC;
        EMIT(6);  // noop
        JEND = LC;
        EMIT1(10, 0);  // jmp
        CODE[JFALSE].Y = LC;
        if (SY == COLON)
            INSYMBOL();
        else
            ERROR(5);  // expected: :
        BASICEXPRESSION(bx->bl, FSYS, Z);
        if (Z.ISADDR)
            LOADVAL(Z);
        if (Y.TYP == REALS && Z.TYP == INTS)
        {
            EMIT(26);  // cnvi2r
            Z.TYP = REALS;
        }
        else if (Y.TYP == INTS && Z.TYP == REALS)
        {
            CODE[CONV].F = 26;
            Y.TYP = REALS;
        }
        else if (Y.TYP != Z.TYP && !(STANTYPS[Y.TYP] && STANTYPS[Z.TYP]) && !TYPE_COMPATIBLE(Y, Z))
            ERROR(46);  // Types Incompatible (=)
        if ((!STANTYPS[Y.TYP] && Y.TYP != PNTS) || (!STANTYPS[Z.TYP] && Z.TYP != PNTS))
            ERROR(46);   // only simple values (not structs or arrays)
        CODE[JEND].Y = LC;
        X = Y;
        X.ISADDR = false;
    }
    // Compile "x = y" (and chains such as a = b = 0); a float assigned to an int is truncated
    // (INT_FROM_REAL).
    //   assignment = or-expression [ "=" expression | op"=" expression | "?" expression ":" expression ]
    // Code of x = e:    <address of x>; <e>; stindstk      (stint2real: int into float; cpystk: struct)
    // The store leaves the value as the result of the assignment; the statement pops it.
    void ASSIGNEXPRESSION(BasicLocal *bx, SYMSET &FSYS, ITEM &X)
    {
        ITEM Y;
        int SF, SZ;
        SYMSET su, sv;
        su = FSYS | COMPASGNSYS;
        su[BECOMES] = true;
        su[QUEST] = true;
        OREXPRESSION(bx, su, X);
        if (SY == QUEST)
            CONDEXPRESSION(bx, FSYS, X);
        else if (COMPASGNSYS[SY])
            COMPASSIGNEXP(bx, FSYS, X);
        else if (SY == BECOMES)
        {
            SF = bx->F;
            if (!X.ISADDR)
            {
                ERROR(114);  // Assignment Error
                X.TYP = NOTYP;
            }
            if (X.TYP == CHANS)
            {
                ERROR(114);  // Assignment Error
                X.TYP = NOTYP;
            }
            INSYMBOL();
            su = FSYS;
            su[BECOMES] = true;
            EXPRESSION(bx->bl, su, Y);
            if (!TYPE_COMPATIBLE(X, Y))
                ERROR(46);  // Types Incompatible (=)
            else
            {
                if (INT_FROM_REAL(X, Y))
                    EMIT1(8, 10);  // pushsys (int) truncate
                if (X.TYP == REALS && Y.TYP == INTS)
                    EMIT1(91, SF);  // stint2real
                else if (STANTYPS[X.TYP] || X.TYP == PNTS || X.TYP == LOCKS)
                    EMIT1(38, SF);  // stindstk
                else {
                    if (X.TYP == ARRAYS)
                        SZ = ATAB[X.REF].SIZE;
                    else
                        SZ = X.SIZE;
                    EMIT2(23, SZ, SF);  // cpystk[T]>[T-1]
                }
            }
            X.ISADDR = false;
        }
    }
    // CUDA: which built-in variable NAME is: 0 threadIdx, 1 blockIdx, 2 blockDim,
    // 3 gridDim, or -1 for any other name.
    int CUDABUILTIN(const char *NAME)
    {
        static const char *names[] = {"THREADIDX     ", "BLOCKIDX      ", "BLOCKDIM      ", "GRIDDIM       "};
        for (int k = 0; k < 4; k++)
            if (strcmp(NAME, names[k]) == 0)
                return k;
        return -1;
    }
    // CUDA: compile one size of a kernel launch <<<grid, block>>> and push it as three
    // words x, y, z.  The size may be an int (y = z = 1), a dim3 variable or dim3(x[, y[, z]]).
    void CUDALAUNCHSIZE(BlockLocal *bl, SYMSET &FSYS)
    {
        ITEM X;
        int n;
        SYMSET su = FSYS;
        su[COMMA] = true;
        su[CURGTSY] = true;
        su[RPARENT] = true;
        if (SY == IDENT && strcmp(ID, "DIM3          ") == 0)
        {
            INSYMBOL();
            if (SY == LPARENT)
                INSYMBOL();
            else
                ERROR(9);  // expected: (
            n = 0;
            while (true)
            {
                EXPRESSION(bl, su, X);
                if (X.TYP == REALS)
                    EMIT1(8, 10);  // pushsys (int) truncate
                else if (X.TYP != INTS)
                    ERROR(157);  // CUDA Kernel Launch
                n++;
                if (SY != COMMA || n == 3)
                    break;
                INSYMBOL();
            }
            if (SY == RPARENT)
                INSYMBOL();
            else
                ERROR(4);  // expected: )
            for (; n < 3; n++)
                EMIT1(24, 1);  // pushimm
            return;
        }
        EXPRESSION(bl, su, X);
        if (X.TYP == RECS && X.SIZE == 3)
            EMIT1(22, 3);   // a dim3 struct: its three words x, y, z
        else if (X.TYP == INTS || X.TYP == REALS)
        {
            if (X.TYP == REALS)
                EMIT1(8, 10);  // pushsys (int) truncate
            EMIT1(24, 1);  // pushimm
            EMIT1(24, 1);  // pushimm
        }
        else
            ERROR(157);  // CUDA Kernel Launch
    }
    // Compile a call of function TAB[I]: allocate the frame (opcode 18), push each argument (by
    // value or by reference), then call (opcode 19).  For a library function the arguments are
    // pushed the same way and opcode 19 runs EXECLIB.
    // Generated code of f(a, b):
    //   getstkfrm f        allocate the callee's frame; T now points into the new frame
    //   <a>; <b>           so each argument lands directly in its parameter's place
    //   callblk f,n        fill in the prefix, clear the locals, jump to TAB[f].ADR
    //   movdspbas l,m      after the return: rebuild the caller's display (only if f is outer)
    // Conversions of an argument: pushvalue n (array or struct by value), cnvi2r (int to float),
    // pushsys 10 (float to int).  A reference parameter gets the address; on a multicomputer testvar
    // checks that the variable is local.
    // When the call is the body of a forall or fork (CREATEFLAG), "wakepar" comes before callblk: the
    // child evaluates the arguments on the parent's processor, where the variables are, and then
    // moves to its own processor.
    void CALL(BlockLocal *bl, SYMSET &FSYS, int I)
    {
        ITEM X, Y;
        int LASTP, CP;
        bool DONE, cuda = false;
        ITEM Z;
        int ATOMTYPE = -1;   // CUDA atomics: 1 = the target is a float, 0 = an int
        SYMSET su, sv;
        if (strcmp(TAB[I].NAME, "MPI_INIT      ") == 0 && !MPIMODE)
            ERROR(146);  // MPI Mode Requried
        su = FSYS;
        su[COMMA] = true;
        su[COLON] = true;
        su[RPARENT] = true;
        if (SY == CULFTSY)
        {
            // CUDA: kernel<<<grid, block[, shared bytes[, stream]]>>>(...): push the six
            // launch sizes (grid x, y, z, block x, y, z) below the kernel's frame; opcode 119
            // finds them there.  The shared-memory size and the stream are evaluated and ignored.
            cuda = true;
            if (TAB[I].CUDA != 1)
                ERROR(157);  // CUDA Kernel Launch
            INSYMBOL();
            CUDALAUNCHSIZE(bl, FSYS);
            if (SY == COMMA)
                INSYMBOL();
            else
                ERROR(157);  // CUDA Kernel Launch
            CUDALAUNCHSIZE(bl, FSYS);
            while (SY == COMMA)
            {
                INSYMBOL();
                sv = FSYS;
                sv[COMMA] = true;
                sv[CURGTSY] = true;
                EXPRESSION(bl, sv, Z);
                EMIT(111);   // pop
            }
            if (SY == CURGTSY)
                INSYMBOL();
            else
                ERROR(157);  // CUDA Kernel Launch
        }
        else if (TAB[I].CUDA == 1)
            ERROR(157);      // a kernel is launched, not called
        if (TAB[I].ADR > 0)
            EMIT1(18, I);  // get stack frame
        LASTP = BTAB[TAB[I].REF].LASTPAR;
        CP = LASTP - BTAB[TAB[I].REF].PARCNT;
        if (SY == LPARENT)
            INSYMBOL();
        else
            ERROR(9);  // expected: (
        if (SY != RPARENT)
        {
            DONE = false;
            do
            {
                if (CP >= LASTP) ERROR(39);  // Number of Parameters
                else
                {
                    CP++;
                    if (TAB[CP].NORMAL)
                    {
                        EXPRESSION(bl, su, X);
                        if (CP == LASTP - BTAB[TAB[I].REF].PARCNT + 1)
                        {
                            TYPES PT = (X.TYP == PNTS) ? CTAB[X.REF].ELTYP :
                                       (X.TYP == ARRAYS) ? ATAB[X.REF].ELTYP : NOTYP;
                            ATOMTYPE = (PT == REALS) ? 1 : (PT == INTS || PT == CHARS || PT == BOOLS) ? 0 : -1;
                        }
                        Y.TYP = TAB[CP].TYP;
                        Y.REF = TAB[CP].REF;
                        Y.ISADDR = true;
                        if (TYPE_COMPATIBLE(Y, X))
                        {
                            if (X.TYP == ARRAYS && Y.TYP != PNTS)
                                EMIT1(22, ATAB[X.REF].SIZE);  // pushvalue
                            if (X.TYP == RECS)
                                EMIT1(22, (int)X.SIZE);  // pushvalue
                            if (Y.TYP == REALS && X.TYP == INTS)
                                EMIT(26);  // cnvi2r
                            if (INT_FROM_REAL(Y, X))
                                EMIT1(8, 10);  // pushsys (int) truncate
                        }
                        else ERROR(36);  // Parameter Type
                    }
                    else if (SY != IDENT)
                        ERROR(2);  // Identifier Expected
                    else
                    {
                        sv = FSYS | su;
                        BASICEXPRESSION(bl, sv, X);
                        Y.TYP = TAB[CP].TYP;
                        Y.REF = TAB[CP].REF;
                        Y.ISADDR = true;
                        if (!X.ISADDR)
                            ERROR(116);  // Parameter Error
                        else
                        {
                            switch (Y.TYP)
                            {
                                case CHANS:
                                    if (X.TYP != CHANS)
                                        ERROR(116);  // Parameter Error
                                    else if (!COMPATIBLE(Y, X))
                                        ERROR(36);  // Parameter Type
                                    break;
                                case ARRAYS:
                                    EMIT(86);  // testvar
                                    if (ATAB[Y.REF].HIGH > 0)
                                    {
                                        if (!ARRAY_COMPATIBLE(Y, X))
                                            ERROR(36);  // Parameter Type
                                    }
                                    else if (!PNT_COMPATIBLE(Y, X))
                                        ERROR(36);  // Parameter Type
                                    break;
                                default:
                                    break;
                            }
                        }
                    }
                }
                su = 0;
                su[COMMA] = true;
                su[RPARENT] = true;
                TEST(su, FSYS, 6);  // Syntax Error
                if (SY == COMMA)
                    INSYMBOL();
                else
                    DONE = true;
            } while (!DONE);
        }
        if (SY == RPARENT)
            INSYMBOL();
        else
            ERROR(4);  // expected: )
        if (CP < LASTP)
            ERROR(39);  // Number of Parameters
        if (bl->CREATEFLAG)
        {
            EMIT1(78, BTAB[TAB[I].REF].PSIZE - BASESIZE);  // wakepar
            bl->CREATEFLAG = false;
        }
        if (TAB[I].ADR <= -80 && TAB[I].ADR >= -85)
            EMIT1(24, ATOMTYPE);   // atomicAdd etc. get the type of their target
        if (cuda)
            EMIT2(119, I, BTAB[TAB[I].REF].PSIZE - 1);   // run the kernel on the simulated GPU
        else
            EMIT2(19, I, BTAB[TAB[I].REF].PSIZE - 1);  // callblk
        if (TAB[I].LEV < bl->LEVEL && TAB[I].ADR >= 0)
            EMIT2(3, TAB[I].LEV, bl->LEVEL);  // movdspbas
    }
}
