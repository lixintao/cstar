// declarations.cpp -- C* compiler: declarations.
//
// Types (TYPF, arrays, pointers, streams, structs), #define constants,
// typedefs, variables, and function definitions and prototypes with their
// parameter lists.  Each declaration adds entries to the symbol tables.
#include "compiler_internal.h"

namespace Cstar
{
    // The state of one type specifier being compiled (TYPF, STRUCTTYP, C_COMPONENTDECLARATION).
    struct TypLocal
    {
        SYMSET FSYS;
        TYPES TP;
        long RF;
        long SZ;
        /* parms above */
        long X, I;
        long TS;
        ALFA TID;
        BlockLocal *bl;
    };
// Compile the dimensions "[n][m]..." of an array declaration (recursively, the first index first)
// and enter each dimension in the array table ATAB; returns the ATAB index AREF and the total size
// ARSZ in words.
//   dimensions = [ constant ] "]" { "[" constant "]" }      ("[" was read by the caller)
// The recursion returns the element type of each dimension: "int m[4][5]" makes ATAB[1] (4 rows
// of size 5) whose ELREF is ATAB[2] (5 ints).  "[]" (a parameter) has HIGH = -1: no bound.
void C_ARRAYTYP(BlockLocal *bl, long& AREF, long& ARSZ, bool FIRSTINDEX, TYPES ELTP, long ELRF, long ELSZ) {
    CONREC HIGH = {NOTYP, 0l};
    long RF, SZ;
    TYPES TP;
    SYMSET su;
    if ((SY == RBRACK) && FIRSTINDEX) {
        HIGH.TP = INTS;
        HIGH.I = 0;
    } else {
        su = bl->FSYS;
        su[RBRACK] = true;
        CONSTANT(bl, su, HIGH);
        if ((HIGH.TP != INTS) || (HIGH.I < 1)) {
            ERROR(27);  // Illegal Index Bound
            HIGH.TP = INTS;
            HIGH.I = 0;
        }
    }

    ENTERARRAY(INTS, 0, HIGH.I - 1);
    AREF = A;
    if (SY == RBRACK) {
        INSYMBOL();
    } else {
        ERROR(12);  // expected: ]
    }

    if (SY == LBRACK) {
        INSYMBOL();
        TP = ARRAYS;
        C_ARRAYTYP(bl, RF, SZ, false, ELTP, ELRF, ELSZ);
    } else {
        RF = ELRF;
        SZ = ELSZ;
        TP = ELTP;
    }

    ARSZ = (ATAB[AREF].HIGH + 1) * SZ;
    ATAB[AREF].SIZE = ARSZ;
    ATAB[AREF].ELTYP = TP;
    ATAB[AREF].ELREF = RF;
    ATAB[AREF].ELSIZE = SZ;
}
// Compile the "*" (pointer) and "stream" parts of a declarator: each makes a CTAB entry whose
// element type is the type so far, so "int *p" gives a pointer to int.
//   { "*" | "stream" | "[" dimensions }
// C* reads these from left to right, so "int stream *p" is a pointer to a stream of ints.
void C_PNTCHANTYP(BlockLocal *bl, TYPES& TP, long& RF, long& SZ) {
    bool CHANFOUND;
    long ARF, ASZ;
    CHANFOUND = false;
    while (SY == TIMES || SY == CHANSY || SY == LBRACK) {
        switch (SY) {
            case LBRACK:
                INSYMBOL();
                C_ARRAYTYP(bl, ARF, ASZ, true, TP, RF, SZ);
                TP = ARRAYS;
                RF = ARF;
                SZ = ASZ;
                break;
            case TIMES:
            case CHANSY:
                ENTERCHANNEL();
                CTAB[C].ELTYP = TP;
                CTAB[C].ELREF = RF;
                CTAB[C].ELSIZE = SZ;
                SZ = 1;
                RF = C;
                if (SY == TIMES) {
                    TP = PNTS;
                }
                if (SY == CHANSY) {
                    TP = CHANS;
                    if (CHANFOUND) {
                        ERROR(11);  // Stream Error
                    }
                    CHANFOUND = true;
                }
                INSYMBOL();
                break;
            default:
                break;
        }
    }
}
    // Compile one field declaration of a struct and enter it in the symbol table with its offset
    // in the struct.
    void C_COMPONENTDECLARATION(TypLocal *tl) {
        long T0;
        long RF, SZ;
        long ARF, ASZ, ORF, OSZ;
        TYPES TP, OTP;
        bool DONE;
        BlockLocal *bl = tl->bl;
        SYMSET su;
        SYMSET TSYS; // {SEMICOLON, COMMA, IDENT, TIMES, CHANSY, LBRACK};
        TSYS = 0;
        TSYS[SEMICOLON] = true;
        TSYS[COMMA] = true;
        TSYS[IDENT] = true;
        TSYS[TIMES] = true;
        TSYS[CHANSY] = true;
        TSYS[LBRACK] = true;

        TEST(TYPEBEGSYS, tl->FSYS, 109);  // Component Declaration

        while (TYPEBEGSYS[SY]) {
            TYPF(bl, TSYS, TP, RF, SZ);
            OTP = TP;
            ORF = RF;
            OSZ = SZ;
            DONE = false;

            do {
                C_PNTCHANTYP(bl, TP, RF, SZ);
                if (SY != IDENT) {
                    ERROR(2);  // Identifier Expected
                    strcpy(ID, "              ");
                }
                T0 = Tx;
                ENTERVARIABLE(bl, COMPONENT);

                if (SY == LBRACK) {
                    INSYMBOL();
                    C_ARRAYTYP(bl, ARF, ASZ, true, TP, RF, SZ);
                    TP = ARRAYS;
                    RF = ARF;
                    SZ = ASZ;
                }

                T0 = T0 + 1;
                TAB[T0].TYP = TP;
                TAB[T0].REF = RF;
                TAB[T0].LEV = bl->LEVEL;
                TAB[T0].ADR = bl->RDX;
                TAB[T0].NORMAL = true;
                bl->RDX = bl->RDX + SZ;
                TAB[T0].SIZE = SZ;
                TAB[T0].PNTPARAM = false;

                if (SY == COMMA) {
                    INSYMBOL();
                } else {
                    DONE = true;
                }

                TP = OTP;
                RF = ORF;
                SZ = OSZ;
            } while (!DONE);

            if (SY == SEMICOLON) {
                INSYMBOL();
            } else {
                ERROR(14);  // expected: ;
            }
            su = TYPEBEGSYS;
            su[RSETBRACK] = true;
            TEST(su, tl->FSYS, 108);  // Struct Type Expected
        }
    }
    // Compile a struct type "struct [tag] { fields }": returns its symbol table reference RREF
    // (the chain of fields) and size RSZ in words.
    // A field's offset in the struct (TAB[].ADR) is counted by RDX, its chain by RLAST; both are
    // saved because structs can be nested.
    void STRUCTTYP(TypLocal *tl, long &RREF, long &RSZ) {
        SYMSET su;
        BlockLocal *bl = tl->bl;
        if (SY == LSETBRACK) {
            INSYMBOL();
        } else {
            ERROR(106);  // expected: {
        }

        long SAVEDX = bl->RDX;
        bl->RDX = 0;
        long SAVELAST = bl->RLAST;
        bl->RLAST = 0;
        C_COMPONENTDECLARATION(tl);

        if (SY == RSETBRACK) {
            INSYMBOL();
        } else {
            ERROR(104);  // expected: }
        }
        su = 0;
        su[IDENT] = true;
        su[SEMICOLON] = true;
        su[CHANSY] = true;
        su[TIMES] = true;
        TEST(su, tl->FSYS, 6);  // Syntax Error

        RREF = bl->RLAST;
        bl->RLAST = SAVELAST;
        RSZ = bl->RDX;
        bl->RDX = SAVEDX;
    }
// Compile a type specifier (int, float, char, a typedef name, struct ..., enum ...) and return the
// type TP, its reference RF (into ATAB, BTAB or CTAB) and size SZ.
//   type = [ "const" ] [ "short" | "long" | "unsigned" ... ] ( typename | struct )
//   struct = "struct" [ tag ] "{" { field-declaration } "}" | "struct" tag
// Recursive structs ("struct node { ...; struct node *next; }"): while the fields are compiled,
// the tag has REF = -(its own TAB index); afterwards every CTAB entry that refers to this
// negative number is corrected to the finished struct.
void TYPF(BlockLocal *bl, SYMSET FSYS, TYPES& TP, long& RF, long& SZ) {
    struct TypLocal tl = {0};
    SYMSET su;
    tl.bl = bl;
    tl.TP = NOTYP;
    tl.RF = 0;
    tl.SZ = 0;
    TEST(TYPEBEGSYS, FSYS, 10);  // Identifier or Struct

    if (SY == CONSTSY) {
        INSYMBOL();
    }

    if (TYPEBEGSYS[SY]) {
        bool impliedInt = false;
        if (SY == SHORTSY || SY == LONGSY || SY == UNSIGNEDSY) {
            INSYMBOL();
            if (SY == SHORTSY || SY == LONGSY || SY == UNSIGNEDSY) {
                INSYMBOL();
            }
            // "unsigned x", "long x", "long long x": no type name follows the modifiers, so
            // the type is int (C* has one integer type).  Only a following typedef name
            // (int, char, ...) or struct is part of the type.
            if (SY == IDENT) {
                bool saveflag = bl->UNDEFMSGFLAG;
                bl->UNDEFMSGFLAG = false;
                long T0 = LOC(bl, ID);
                bl->UNDEFMSGFLAG = saveflag;
                if (T0 == 0 || TAB[T0].OBJ != TYPE1)
                    impliedInt = true;
            } else if (SY != STRUCTSY) {
                impliedInt = true;
            }
            if (!impliedInt)
                TEST(TYPEBEGSYS, FSYS, 10);  // Identifier or Struct
        }

        if (impliedInt) {
            tl.TP = INTS;
            tl.RF = 0;
            tl.SZ = 1;
        } else if (SY == IDENT) {
            tl.X = LOC(bl, ID);
            if (tl.X != 0) {
                if (TAB[tl.X].OBJ != TYPE1) {
                    ERROR(29);  // Type Identifier Expected
                } else {
                    tl.TP = TAB[tl.X].TYP;
                    tl.RF = TAB[tl.X].REF;
                    tl.SZ = TAB[tl.X].ADR;
                    if (tl.TP == NOTYP) {
                        ERROR(30);  // Undefined Type Identifier
                    }
                }
            }
            INSYMBOL();
            if (SY == CONSTSY) {
                INSYMBOL();
            }
        } else if (SY == STRUCTSY) {
            INSYMBOL();
            if (SY == IDENT) {
                TAGNAME(tl.TID, ID);
                INSYMBOL();
                if (SY == LSETBRACK) {
                    ENTER(bl, tl.TID, STRUCTAG);
                    tl.TS = Tx;
                    TAB[tl.TS].TYP = RECS;
                    tl.TP = RECS;
                    TAB[tl.TS].REF = -(int)tl.TS;
                    STRUCTTYP(&tl, tl.RF, tl.SZ);
                    TAB[tl.TS].REF = (int)tl.RF;
                    TAB[tl.TS].ADR = (int)tl.SZ;
                    for (tl.I = 1; tl.I <= C; tl.I++) {
                        if (CTAB[tl.I].ELREF == -tl.TS) {
                            CTAB[tl.I].ELREF = (int)tl.RF;
                            CTAB[tl.I].ELSIZE = (int)tl.SZ;
                        }
                    }
                } else {
                    tl.X = LOC(bl, tl.TID);
                    if (tl.X != 0) {
                        if (TAB[tl.X].OBJ != STRUCTAG) {
                            ERROR(108);  // Struct Type Expected
                        } else {
                            tl.TP = RECS;
                            tl.RF = TAB[tl.X].REF;
                            tl.SZ = TAB[tl.X].ADR;
                        }
                    }
                }
            } else {
                tl.TP = RECS;
                STRUCTTYP(&tl, tl.RF, tl.SZ);
            }
        }
        su = 0;
        TEST(FSYS, su, 6);  // Syntax Error
    }
    TP = tl.TP;
    RF = tl.RF;
    SZ = tl.SZ;
}
// Compile the parameter list of a function definition or prototype and enter each parameter as a
// local variable (NORMAL = by value, else by reference/array).  Accepts "int i, j" (one type for
// several names) as the textbook does.
//   parameters = [ parameter { "," parameter } ]        parameter = [ "value" ] type declarator
// How each kind is passed (NORMAL says whether the frame holds a value or an address):
//   int, float, char, bool, pointer, struct   by value: SIZE words are copied       NORMAL true
//   array marked "value"                      by value: the whole array is copied   NORMAL true
//   array, stream                             by reference: one word, the address   NORMAL false
void PARAMETERLIST(BlockLocal *bl) {
    SYMSET su, sv;
    su = TYPEBEGSYS;
    su[RPARENT] = true;
    su[VALUESY] = true;
    INSYMBOL();
    TEST(su, bl->FSYS, 105);  // Parameter Type Error

    bool NOPARAMS = true;
    TYPES BASETP = NOTYP;   // base type of the last parameter declared with a type,
    long BASERF = 0, BASESZ = 0;  // reused for "int i,j" (see below)
    bl->PCNT = 0;

    while (TYPEBEGSYS[SY] || SY == VALUESY) {
        bool VALUEFOUND;
        if (SY == VALUESY) {
            VALUEFOUND = true;
            INSYMBOL();
        } else {
            VALUEFOUND = false;
        }

        TYPES TP;
        long RF, SZ;
        su = bl->FSYS;
        su[SEMICOLON] = true;
        su[COMMA] = true;
        su[IDENT] = true;
        su[TIMES] = true;
        su[CHANSY] = true;
        su[LBRACK] = true;
        su[RPARENT] = true;
        // the textbook writes "void VectorProduct(int i,j)": a name that is not a
        // type name, right after a comma, is another parameter of the previous base type.
        if (!NOPARAMS && !VALUEFOUND && SY == IDENT && !IS_TYPE_NAME(bl, ID)) {
            TP = BASETP;
            RF = BASERF;
            SZ = BASESZ;
        } else {
            TYPF(bl, su, TP, RF, SZ);
            BASETP = TP;
            BASERF = RF;
            BASESZ = SZ;
        }

        if ((TP == VOIDS) && (SY == RPARENT) && NOPARAMS) {
            goto L56;
        }

        if ((TP == VOIDS) && (SY != TIMES)) {
            ERROR(151);  // Improper Use of Void
        }

        C_PNTCHANTYP(bl, TP, RF, SZ);

        if (SY == IDENT) {
            ENTERVARIABLE(bl, VARIABLE);
        } else if ((SY == COMMA) || (SY == RPARENT)) {
            strcpy(ID, DUMMYNAME);
            DUMMYNAME[13] = (char)(DUMMYNAME[13] + 1);
            if (DUMMYNAME[13] == '0') {
                DUMMYNAME[12] = (char)(DUMMYNAME[12] + 1);
            }
            ENTER(bl, ID, VARIABLE);
        } else {
            ERROR(2);  // Identifier Expected
            strcpy(ID, "              ");
        }
        if (bl->PRT == MAINFUNC)
            ERROR(99);  // No Main Parameters Needed
        NOPARAMS = false;

        if (SY == LBRACK) {
            INSYMBOL();
            long ARF, ASZ;
            C_ARRAYTYP(bl, ARF, ASZ, true, TP, RF, SZ);
            TP = ARRAYS;
            RF = ARF;
            SZ = ASZ;
        }

        bl->PCNT = bl->PCNT + 1;
        if (TP == ARRAYS && VALUEFOUND)
//            if (ATAB[RF].HIGH == 0)
            if (ATAB[RF].SIZE == 0)
                ERROR(117);  // Array Parameter
        if ((TP == ARRAYS && !VALUEFOUND) || TP == CHANS)
            TAB[Tx].NORMAL = false;
        else
            TAB[Tx].NORMAL = true;
        if (TP == PNTS)
            TAB[Tx].PNTPARAM = true;
        else
            TAB[Tx].PNTPARAM = false;
        TAB[Tx].TYP = TP;
        TAB[Tx].REF = (int)RF;
        TAB[Tx].LEV = bl->LEVEL;
        TAB[Tx].ADR = bl->DX;
        TAB[Tx].SIZE = SZ;

        if (TAB[Tx].NORMAL) {
            bl->DX = bl->DX + (int)SZ;
        } else {
            bl->DX = bl->DX + 1;
        }

        if (SY == COMMA) {
            INSYMBOL();
        } else {
            su = 0;
            su[RPARENT] = true;
            TEST(su, bl->FSYS, 105);  // Parameter Type Error
        }
    }

    L56:
    if (SY == RPARENT) {
        INSYMBOL();
    } else {
        su = 0;
        su[RPARENT] = true;
        sv = bl->FSYS;
        sv[LSETBRACK] = true;
        TEST(su, sv, 4);  // expected: )
    }

    if (SY != SEMICOLON) {
        if (SY == LSETBRACK) {
            OKBREAK = true;
            INSYMBOL();
            if (PROTOINDEX >= 0) {
                if ((bl->PCNT != BTAB[PROTOREF].PARCNT) || (bl->DX != BTAB[PROTOREF].PSIZE)) {
                    ERROR(152);  // Funct Prototype Mismatch
                }
            }
        } else {
            sv = 0;
            sv[LSETBRACK] = true;
            TEST(sv, bl->FSYS, 106);  // expected: {
        }
        OKBREAK = true;
    } else if (PROTOINDEX >= 0) {
        if (TAB[PROTOINDEX].ADR < 0 && inCLUDEFLAG()) {
            // a library function declared again by a second header must match
            if ((bl->PCNT != BTAB[PROTOREF].PARCNT) || (bl->DX != BTAB[PROTOREF].PSIZE)) {
                ERROR(152);  // Funct Prototype Mismatch
            }
        } else {
            ERROR(153);  // Prototype Duplication
        }
    }

    PROTOINDEX = -1;
}
// Compile a function definition or prototype whose result type was already read; a later
// definition completes an earlier prototype.
// Generated code:       jmp L; <body>; returnv; L:
// The jump lets the initialization of the globals, which is part of the main code sequence, run
// past the function.  A prototype generates only "jmp; returnv", which is removed again.  In an
// include file, a prototype of a library function gets ADR = -(its number): callblk then runs
// EXECLIB instead of jumping (GETFUNCID).
void FUNCDECLARATION(BlockLocal *bl, TYPES TP, long RF, long SZ) {
    bool ISFUN = true;
    SYMSET su, sv;
    if (TP == CHANS) {
        ERROR(119);  // Function Return Type
        RETURNTYPE.TYP = NOTYP;
    } else {
        RETURNTYPE.TYP = TP;
    }
    RETURNTYPE.REF = RF;
    RETURNTYPE.SIZE = SZ;
    RETURNTYPE.ISADDR = false;

    int T0 = Tx;
    if (PROTOINDEX >= 0) {
        T0 = PROTOINDEX;
        ITEM PRORET = {NOTYP, 0, 0l, false};
        PRORET.TYP = TAB[T0].TYP;
        PRORET.REF = TAB[T0].FREF;
        PRORET.SIZE = TAB[T0].SIZE;
        PRORET.ISADDR = false;
        if ((!TYPE_COMPATIBLE(RETURNTYPE, PRORET)) || (RETURNTYPE.TYP != PRORET.TYP)) {
            ERROR(152);  // Funct Prototype Mismatch
        }
        PROTOREF = TAB[T0].REF;
    }

    TAB[T0].OBJ = FUNKTION;
    TAB[T0].TYP = TP;
    TAB[T0].FREF = RF;
    TAB[T0].LEV = bl->LEVEL;
    TAB[T0].NORMAL = true;
    TAB[T0].SIZE = SZ;
    TAB[T0].PNTPARAM = false;
    if (strcmp(TAB[T0].NAME, "MAIN          ") == 0)
        MAINFUNC = T0;
    int LCSAV = LC;
    EMIT(10);  // jmp
    su = bl->FSYS | STATBEGSYS | ASSIGNBEGSYS | DECLBEGSYS;
    su[RSETBRACK] = true;
    BLOCK( su, ISFUN, bl->LEVEL + 1, T0);
    EMIT(32 + ISFUN);
    if (LC - LCSAV == 2)
    {
        LC = LCSAV;  // a prototype generates no code
        EXECNT = 0;  // no executable content , avoids 6 (noop) for breaks
    }
    else
        CODE[LCSAV].Y = LC;
    OKBREAK = false;

    if (inCLUDEFLAG() && (TAB[T0].ADR == 0)) {
        TAB[T0].ADR = -GETFUNCID(TAB[T0].NAME);
    }

    if (SY == SEMICOLON  || SY == RSETBRACK) {
        INSYMBOL();
    } else {
        ERROR(104);  // expected: }
    }
    su = DECLBEGSYS;
    su[INCLUDESY] = true;
    su[EOFSY] = true;
    TEST(su, bl->FSYS, 6);  // Syntax Error
}
// Compile a void function (a procedure) declaration.
// As FUNCDECLARATION, with "return" (32) instead of "returnv" (33).
void PROCDECLARATION(BlockLocal *bl) {
    SYMSET su;
    bool ISFUN = false;
    RETURNTYPE.TYP = VOIDS;

    if (SY != IDENT) {
        ERROR(2);  // Identifier Expected
        strcpy(ID, "              ");
    }
    ENTER(bl, ID, PROZEDURE);
    int T0 = Tx;

    if (PROTOINDEX >= 0) {
        T0 = PROTOINDEX;
        if (TAB[T0].OBJ != PROZEDURE) {
            ERROR(152);  // Funct Prototype Mismatch
        }
        PROTOREF = TAB[T0].REF;
    }

    TAB[T0].NORMAL = true;
    INSYMBOL();
    int LCSAV = LC;
    EMIT(10);  // jmp
    su = bl->FSYS | STATBEGSYS | ASSIGNBEGSYS | DECLBEGSYS;
    su[RSETBRACK] = true;
    BLOCK(su, ISFUN, bl->LEVEL + 1, T0);
    EMIT(32 + ISFUN);
    if (LC - LCSAV == 2)
    {
        LC = LCSAV;  // a prototype generates no code
        EXECNT = 0;  // no executable content , avoids 6 (noop) for breaks
    }
    else
        CODE[LCSAV].Y = LC;
    OKBREAK = false;

    if (inCLUDEFLAG() && (TAB[T0].ADR == 0)) {
        TAB[T0].ADR = -GETFUNCID(TAB[T0].NAME);
    }

    if (SY == SEMICOLON || SY == RSETBRACK) {
        INSYMBOL();
    } else {
        ERROR(104);  // expected: }
    }
    su = DECLBEGSYS;
    su[INCLUDESY] = true;
    su[EOFSY] = true;
    TEST(su, bl->FSYS, 6);  // Syntax Error
}
// Compile "#define name constant": enter name as a KONSTANT.  Its value is in TAB[].ADR (for a
// float: its CONTABLE index).  Only constants can be defined, not text or macros with arguments.
void CONSTANTDECLARATION(BlockLocal *bl) {
    SYMSET su;
    INSYMBOL();
    su = 0;
    su[IDENT] = true;
    TEST(su, bl->FSYS, 2);  // Identifier Expected

    if (SY == IDENT) {
        ENTER(bl, ID, KONSTANT);
        INSYMBOL();
        CONREC C;
        su = bl->FSYS;
        su[SEMICOLON] = true;
        su[COMMA] = true;
        su[IDENT] = true;
        CONSTANT(bl, su, C);
        TAB[Tx].TYP = C.TP;
        TAB[Tx].REF = 0;
        TAB[Tx].ADR = C.I;

        if (SY == SEMICOLON) {
            INSYMBOL();
        }
    }
}
// Compile "typedef type name;".
// For a type name, TAB[].ADR holds the size in words of the type.
void TYPEDECLARATION(BlockLocal *bl) {
    SYMSET su;
    INSYMBOL();
    TYPES TP;
    long RF, SZ, T1, ARF, ASZ;
    su = bl->FSYS;
    su[SEMICOLON] = true;
    su[COMMA] = true;
    su[IDENT] = true;
    su[TIMES] = true;
    su[CHANSY] = true;
    su[LBRACK] = true;
    TYPF(bl, su, TP, RF, SZ);
    C_PNTCHANTYP(bl, TP, RF, SZ);

    if (SY != IDENT) {
        ERROR(2);  // Identifier Expected
        strcpy(ID, "              ");
    }

    ENTER(bl, ID, TYPE1);
    T1 = Tx;
    INSYMBOL();

    if (SY == LBRACK) {
        INSYMBOL();
        C_ARRAYTYP(bl, ARF, ASZ, true, TP, RF, SZ);
        TP = ARRAYS;
        RF = ARF;
        SZ = ASZ;
    }

    TAB[T1].TYP = TP;
    TAB[T1].REF = RF;
    TAB[T1].ADR = SZ;

    TESTSEMICOLON(bl);
}
// Read the initializer of an array of simple type TP, "{ c, c, ... }" (braces may be nested for
// several dimensions) or a string literal, and store the constants in INITABLE.
// Known limit: the characters of a string are stored without a check that INITABLE is full.
void GETLIST(BlockLocal *bl, TYPES TP) {
    SYMSET su;
    if (SY == LSETBRACK) {
        int LBCNT = 1;
        INSYMBOL();

        while ((LBCNT > 0) && (SY != SEMICOLON)) {
            while (SY == LSETBRACK) {
                LBCNT = LBCNT + 1;
                INSYMBOL();
            }
            if (ITPNT > INITMAX)
                FATAL(8);  // table full: initial values
            CONREC LISTVAL = {NOTYP, 0l};
            su = 0;
            su[COMMA] = true;
            su[RSETBRACK] = true;
            su[LSETBRACK] = true;
            su[SEMICOLON] = true;
            CONSTANT(bl, su, LISTVAL);

            switch (TP) {
                case REALS:
                    if (LISTVAL.TP == INTS) {
                        INITABLE[ITPNT].IVAL = RTAG;
                        INITABLE[ITPNT].RVAL = LISTVAL.I;
                    } else if (LISTVAL.TP == REALS) {
                        INITABLE[ITPNT].IVAL = RTAG;
                        INITABLE[ITPNT].RVAL = CONTABLE[LISTVAL.I];
                    } else {
                        ERROR(138);  // Initializer Type
                    }
                    break;
                case INTS:
                    if ((LISTVAL.TP == INTS) || (LISTVAL.TP == CHARS)) {
                        INITABLE[ITPNT].IVAL = LISTVAL.I;
                    } else {
                        ERROR(138);  // Initializer Type
                    }
                    break;
                case CHARS:
                    if (LISTVAL.TP == CHARS) {
                        INITABLE[ITPNT].IVAL = LISTVAL.I;
                    } else {
                        ERROR(138);  // Initializer Type
                    }
                    break;
                case BOOLS:
                    if (LISTVAL.TP == BOOLS) {
                        INITABLE[ITPNT].IVAL = LISTVAL.I;
                    } else {
                        ERROR(138);  // Initializer Type
                    }
                    break;
                default:
                    break;
            }

            ITPNT = ITPNT + 1;

            while (SY == RSETBRACK) {
                LBCNT = LBCNT - 1;
                INSYMBOL();
            }

            if (LBCNT > 0) {
                if (SY == COMMA) {
                    INSYMBOL();
                } else {
                    ERROR(135);  // expected: ,
                }
            }
        }
    } else if (SY == STRNG) {
        if (TP != CHARS) {
            ERROR(138);  // Initializer Type
        } else {
            for (int CI = 1; CI <= SLENG; CI++) {
                INITABLE[ITPNT].IVAL = STAB[INUM + CI - 1];
                ITPNT = ITPNT + 1;
            }
            INITABLE[ITPNT].IVAL = 0;
            ITPNT = ITPNT + 1;
        }
        INSYMBOL();
    } else {
        su = 0;
        su[SEMICOLON] = true;
        su[IDENT] = true;
        SKIP(su, 106);  // expected: {
    }
}
// Compile a variable declaration statement (a type and its declarators), allocating each variable
// in the current frame (DX).
//   declaration = type declarator { "," declarator } ";"
//   declarator  = { "*" | "stream" } name { "[" constant "]" } [ "=" initializer ]
// Each variable gets the next SIZE words of the frame (ADR = DX).  Initializers generate code:
//   simple x = e       pushstkloc x; <e>; stindstk (or stint2real); pop
//   array a = {...}    pushstkloc a; initarr first,last (copies INITABLE); zeroarr rest
// A "(" after the name means that this is a function: FUNCDECLARATION takes over.
void VARIABLEDECLARATION(BlockLocal *bl) {
    bool TYPCALL = true;
    bool PROCDEFN = false;
    bool DONE;
    bool FUNCDEC;
    SYMSET su;
    int T0;
    long RI, RF, SZ = 0, ARF, ASZ, ORF, OSZ, LSTART, LEND;
    TYPES TP, OTP;
    ITEM X, Y;
    TP = NOTYP;
    if (SY == IDENT) {
        bl->UNDEFMSGFLAG = false;
        T0 = LOC(bl, ID);
        bl->UNDEFMSGFLAG = true;
        if (T0 == 0) {
            TYPCALL = false;
            TP = INTS;
            SZ = 1;
            RF = 0;
        }
    }

    if (TYPCALL) {
        su = bl->FSYS;
        su[SEMICOLON] = true;
        su[COMMA] = true;
        su[IDENT] = true;
        su[TIMES] = true;
        su[CHANSY] = true;
        su[LBRACK] = true;
        TYPF(bl, su, TP, RF, SZ);
    }

    if ((TP == VOIDS) && (SY != TIMES)) {
        PROCDECLARATION(bl);
        PROCDEFN = true;
    }

    OTP = TP;
    ORF = RF;
    OSZ = SZ;

    DONE = false;
    FUNCDEC = false;
    if (!(TP == RECS && SY == SEMICOLON) && !PROCDEFN)
    {
        // Stream declarations (issues 31 and 42). Once the first declarator of a
        // declaration is a stream, every later declarator is a stream of the same element
        // type, whether or not it repeats the keyword:
        //     int stream a, b;                       a and b are streams of int
        //     int stream higher[n+1], stream lower[n+1];   (textbook Figure 6.11)
        //     char [10] stream abc, xyz;             both streams of char[10]
        // STREAMTP/STREAMRF/STREAMSZ remember the stream type built for the first one.
        bool IS_STREAM_LIST = false;
        bool FIRSTDECL = true;
        TYPES STREAMTP = NOTYP;
        long STREAMRF = 0, STREAMSZ = 0;
        if (SY == CHANSY) {
            IS_STREAM_LIST = true;
            INSYMBOL();
        }
        do
        {
            if (!FIRSTDECL && STREAMTP == CHANS) {
                TP = STREAMTP;
                RF = STREAMRF;
                SZ = STREAMSZ;
                if (SY == CHANSY)
                    INSYMBOL();            // repeated "stream" keyword
            } else if (IS_STREAM_LIST) {
                ENTERCHANNEL();
                if (OTP == CHANS) {
                    CTAB[C].ELTYP = CTAB[ORF].ELTYP;
                    CTAB[C].ELREF = CTAB[ORF].ELREF;
                    CTAB[C].ELSIZE = CTAB[ORF].ELSIZE;
                } else {
                    CTAB[C].ELTYP = OTP;
                    CTAB[C].ELREF = ORF;
                    CTAB[C].ELSIZE = OSZ;
                }
                SZ = 1;
                RF = C;
                TP = CHANS;
            }
            C_PNTCHANTYP(bl, TP, RF, SZ);
            if (FIRSTDECL && TP == CHANS) {
                STREAMTP = TP;
                STREAMRF = RF;
                STREAMSZ = SZ;
            }
            FIRSTDECL = false;
            if (SY != IDENT)
            {
                ERROR(2);  // Identifier Expected
                strcpy(ID, "              ");
            }
            T0 = Tx;
            ENTERVARIABLE(bl, VARIABLE);

            if (!TYPCALL && (SY != LPARENT))
            {
                TP = NOTYP;
                SZ = 0;
                TYPCALL = true;
                ERROR(0);  // Undefined Identifier
            }

            if (SY == LBRACK)
            {
                INSYMBOL();
                C_ARRAYTYP(bl, ARF, ASZ, true, TP, RF, SZ);
                TP = ARRAYS;
                RF = ARF;
                SZ = ASZ;
            }

            if (SY == LPARENT)
            {
                FUNCDEC = true;
                FUNCDECLARATION(bl, TP, RF, SZ);
            } else
            {
                if (PROTOINDEX >= 0)
                {
                    ERROR(1);  // Multiple Definitions
                    PROTOINDEX = -1;
                }

                T0 = T0 + 1;
                TAB[T0].TYP = TP;
                TAB[T0].REF = RF;
                TAB[T0].LEV = bl->LEVEL;
                TAB[T0].ADR = bl->DX;
                TAB[T0].NORMAL = true;
                if (arch.shared_decl)
                {
                    // CUDA: a __shared__ variable lives in the block's shared memory
                    TAB[T0].LEV = SHLEV;
                    TAB[T0].ADR = arch.shared_size;
                    arch.shared_size += SZ;
                    if (SY == BECOMES)
                        ERROR(158);  // CUDA Built-in Variable
                }
                else
                    bl->DX += SZ;
                TAB[T0].SIZE = SZ;
                TAB[T0].PNTPARAM = false;

                if (SY == BECOMES && !arch.shared_decl)
                {
                    if ((TP == CHANS) || (TP == LOCKS) || (TP == RECS))
                    {
                        ERROR(136);  // Initializer Not Allowed
                    } else if (TP == ARRAYS)
                    {
                        while (TP == ARRAYS)
                        {
                            TP = ATAB[RF].ELTYP;
                            RF = ATAB[RF].ELREF;
                        }
                        if (!STANTYPS[TP])
                        {
                            ERROR(137);  // Array Type
                        }
                        INSYMBOL();
                        LSTART = ITPNT;
                        GETLIST(bl, TP);
                        LEND = ITPNT;
                        if (TAB[T0].SIZE == 0)
                        {
                            ATAB[TAB[T0].REF].HIGH = LEND - LSTART - 1;
                            TAB[T0].SIZE = LEND - LSTART;
                            bl->DX = bl->DX + TAB[T0].SIZE;
                        }
                        if (TAB[T0].SIZE < LEND - LSTART)
                        {
                            ERROR(139);  // Too Many Values
                        } else
                        {
                            EMIT2(0, TAB[T0].LEV, TAB[T0].ADR);  // pushstkloc
                            EMIT2(82, LSTART, LEND);  // initarr
                            RI = (TP == REALS) ? 2 : 1;
                            EMIT2(83, TAB[T0].SIZE - (LEND - LSTART), RI);  // zeroarr
                        }
                    } else
                    {
                        X.TYP = TP;
                        X.REF = RF;
                        X.SIZE = SZ;
                        X.ISADDR = true;
                        EMIT2(0, bl->LEVEL, TAB[T0].ADR);  // pushstkloc
                        INSYMBOL();
                        su = bl->FSYS;
                        su[COMMA] = true;
                        su[SEMICOLON] = true;
                        EXPRESSION(bl, su, Y);
                        if (!TYPE_COMPATIBLE(X, Y))
                        {
                            ERROR(46);  // Types Incompatible (=)
                        } else
                        {
                            if ((X.TYP == REALS) && (Y.TYP == INTS))
                            {
                                EMIT(91);  // stint2real
                            } else
                            {
                                if (INT_FROM_REAL(X, Y)) EMIT1(8, 10);  // pushsys (int) truncate
                                EMIT(38);  // stindstk
                            }
                            EMIT(111);  // added in V2.2
                        }
                    }
                }

                if (SY == COMMA)
                {
                    INSYMBOL();
                } else
                {
                    DONE = true;
                }

                TP = OTP;
                RF = ORF;
                SZ = OSZ;
            }
        } while (!DONE && !FUNCDEC);
    }
    if (!FUNCDEC && !PROCDEFN) {
        TESTSEMICOLON(bl);
    }
}
}
