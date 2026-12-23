// syntax.cpp -- C* compiler: syntax checking helpers and constants.
//
// TEST checks that the current symbol may come next and, if not, reports an error
// and SKIPs to a symbol from which parsing can continue (error recovery).
// CONSTANT reads a constant (number, character or #define name).
#include "compiler_internal.h"

namespace Cstar
{
    // Error recovery: report error N, then skip symbols until one in FSYS.
    void SKIP(SYMSET FSYS, int N) {
        ERROR(N);
        while (!(SY == EOFSY || FSYS[SY])) {
            INSYMBOL();
        }
    }
    // Error recovery: if the symbol is not in S1, report error N and skip to S1 or S2 (Wirth's
    // method, so one mistake does not cause a cascade of errors).
    // S1: the symbols allowed here; S2: symbols where the parser can continue if SY is wrong.
    // Example: after "(" e, TEST({")"}, FSYS, 4) reports "expected )" and skips to ")" or to a
    // symbol that can follow the whole construct, instead of reporting errors for every symbol.
    void TEST(SYMSET &S1, SYMSET &S2, int N) {
        if (!S1[SY]) {
            SYMSET su;
            su = S1 | S2;
            SKIP(su, N);
        }
    }
    // Expect a semicolon after a statement or declaration.
    void TESTSEMICOLON(BlockLocal *bl) {
        SYMSET su;
        if (SY == SEMICOLON) {
            INSYMBOL();
        } else {
            ERROR(14);  // expected: ;
            if (SY == COMMA || SY == COLON) {
                INSYMBOL();
            }
        }
        su = DECLBEGSYS | STATBEGSYS | ASSIGNBEGSYS;
        su[INCLUDESY] = true;
        TEST(su, bl->FSYS, 6);  // Syntax Error
    }
    // Compile a constant (a literal, a const name, a negative number) and return its type and
    // value in C.
    //   constant = charcon | [ "+" | "-" ] ( intcon | realcon | name ) [ ( "+" | "-" | "*" ) constant ]
    // No code is generated: the value is computed here ("constant folding").  Known limit: the rule
    // is right recursive and has no priorities, so 10-2+3 is taken as 10-(2+3) (see the book, 15).
    void CONSTANT(BlockLocal *bl, SYMSET &FSYS, CONREC &C) {
        int X;
        int SIGN;
        CONREC NEXTC = {NOTYP, 0l};
        SYMBOL OPSYM;
        SYMSET su;
        C.TP = NOTYP;
        C.I = 0;
        TEST(CONSTBEGSYS, FSYS, 50);  // Constant Expected
        if (CONSTBEGSYS[SY]) {
            if (SY == CHARCON) {
                C.TP = CHARS;
                C.I = INUM;
                INSYMBOL();
            } else {
                SIGN = 1;
                if (SY == PLUS || SY == MINUS) {
                    if (SY == MINUS) {
                        SIGN = -1;
                    }
                    INSYMBOL();
                }
                if (SY == IDENT) {
                    X = LOC(bl, ID);
                    if (X != 0) {
                        if (TAB[X].OBJ != KONSTANT) {
                            ERROR(25);  // Invalid constant defn
                        } else {
                            C.TP = TAB[X].TYP;
                            if (C.TP == REALS) {
                                C.I = CPNT;
                                CONTABLE[CPNT] = SIGN * CONTABLE[TAB[X].ADR];
                                if (CPNT >= RCMAX) {
                                    FATAL(10);  // table full: floats
                                } else {
                                    CPNT = CPNT + 1;
                                }
                            } else {
                                C.I = SIGN * TAB[X].ADR;
                            }
                        }
                    }
                    INSYMBOL();
                } else if (SY == INTCON) {
                    C.TP = INTS;
                    C.I = SIGN * INUM;
                    INSYMBOL();
                } else if (SY == REALCON) {
                    C.TP = REALS;
                    CONTABLE[CPNT] = SIGN * RNUM;
                    C.I = CPNT;
                    if (CPNT >= RCMAX) {
                        FATAL(10);  // table full: floats
                    } else {
                        CPNT = CPNT + 1;
                    }
                    INSYMBOL();
                } else {
                    SKIP(FSYS, 50);  // Constant Expected
                }
                if (C.TP == INTS && (SY == PLUS || SY == MINUS || SY == TIMES)) {
                    OPSYM = SY;
                    INSYMBOL();
                    CONSTANT(bl, FSYS, NEXTC);
                    if (NEXTC.TP != INTS) {
                        ERROR(25);  // Invalid constant defn
                    } else {
                        switch (OPSYM) {
                            case PLUS:
                                C.I = C.I + NEXTC.I;
                                break;
                            case MINUS:
                                C.I = C.I - NEXTC.I;
                                break;
                            case TIMES:
                                C.I = C.I * NEXTC.I;
                                break;
                            default:
                                break;
                        }
                    }
                }
            }
            su = 0;
            TEST(FSYS, su, 6);  // Syntax Error
        }
    }
}
