// compiler_internal.h -- declarations shared by the files of the C* compiler.
//
// The compiler is a one-pass recursive-descent compiler (after N. Wirth's Pascal-S) that
// translates a C* program into code for a stack machine (the CODE array) and fills the
// symbol tables (TAB, BTAB, ATAB, CTAB; see cs_compile.h).  Its files, in the order a
// program flows through them:
//   scanner.cpp       characters -> symbols (INSYMBOL)
//   program.cpp       predefined names, the whole program (PROGRAM)
//   block.cpp         a block: declarations and statements, the ARCHITECTURE (BLOCK)
//   declarations.cpp  types, variables, functions (TYPF, VARIABLEDECLARATION, ...)
//   statements.cpp    statements (STATEMENT)
//   expressions.cpp   expressions and calls (EXPRESSION, FACTOR, CALL)
//   stdprocs.cpp      the built-in procedures (STANDPROC)
//   symbols.cpp       the symbol tables (ENTER, LOC)
//   types.cpp         type compatibility (TYPE_COMPATIBLE)
//   syntax.cpp        error recovery (TEST, SKIP) and constants (CONSTANT)
//   codegen.cpp       emitting instructions (EMIT)
//
// How to read the compiler
//   - One pass, no syntax tree.  Each grammar rule is one function; it reads the symbols of
//     its construct and emits the code at once.  The recursion of the functions is the parse.
//   - Conventions.  On entry to a parsing function, SY already holds the first symbol of the
//     construct; on exit SY holds the first symbol after it.
//   - The comment of a parsing function shows its grammar in EBNF ([x] optional, {x} repeated,
//     a | b choice) and the code it generates.  In the code, "L:" is an address and "<e>" the
//     code of the part e.  An expression's code leaves exactly one word on the stack (its value
//     or its address, see ITEM); a statement's code leaves the stack as it was.
//   - Forward jumps are "backpatched": the jump is emitted with an unknown target, its address
//     is kept (LC1 = LC before EMIT), and CODE[LC1].Y is filled in when the target is known.
//   - bl (BlockLocal) is the function being compiled, bx (BasicLocal) the expression.
//   - FSYS is always the set of symbols that may follow the construct.  Before parsing a part,
//     the caller adds the symbols that may follow that part ("su = FSYS; su[RPARENT] = true;").
//     TEST uses the set to resume after a syntax error.
//   - Comments on EMIT(n) name the instruction (docs/opcodes.md); on ERROR(n), its message.
// The full story, with worked examples: docs/cstar-compiler-book.md.
#ifndef CSTAR_COMPILER_INTERNAL_H
#define CSTAR_COMPILER_INTERNAL_H
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <string>
#include <vector>
#include "cs_global.h"
#include "cs_compile.h"
#include "cs_interpret.h"
#include "cs_block.h"
#include "cs_basic.h"
#include "cs_errors.h"
namespace Cstar
{
    // ---- defined elsewhere (common/, interpreter/) ----
    extern void INTERPRET();
    extern void dumpInst(int);
    extern int MAINFUNC;
    extern void showCodeList(bool);
    extern bool interactive;         // program.cpp: true when the simulator reads commands from a terminal
    extern char FNAME[FILMAX + 1];   // commands.cpp: the file of the OPEN command (the program)
    extern std::string EXEDIR;       // main.cpp: folder of the cstar program, ending in a separator
    extern void showBlockList(bool);
    extern void showSymbolList(bool);
    extern void showArrayList(bool);
    extern void showRealList(bool);
    extern void showInstTrace(bool);
    struct PreBuffer;
    extern PreBuffer *prebuf;

    // ---- functions of the compiler files ----
    bool inCLUDEFLAG();
    void INCLUDEPOSITION(std::string &NAME, int &LINENUM);
    void showConsoleList(bool flg);
    void INCLUDEDIRECTIVE();
    void MAINNEXTCH();
    void ALTNEXTCH();
    void NEXTCH();
    void FRACTION(const char *INTPART, bool HASDOT);
    char ESCAPECHAR();
    void INSYMBOL();
    void EMIT(int FCT);
    void EMIT1(int FCT, int lB);
    void EMIT2(int FCT, int lA, int lB);
    void ENTERBLOCK();
    void ENTER(BlockLocal *bl, ALFA ID, OBJECTS K);
    int LOC(BlockLocal *bl, ALFA ID);
    void ENTERVARIABLE(BlockLocal *bl, OBJECTS KIND);
    void ENTERARRAY(TYPES TP, int L, int H);
    void ENTERCHANNEL();
    void TAGNAME(ALFA TAG, const char *NAME);
    bool IS_TYPE_NAME(BlockLocal *bl, ALFA NAME);
    int GETFUNCID(ALFA FUNCNAME);
    bool COMPATIBLE(ITEM V, ITEM W);
    bool ARRAY_COMPATIBLE(ITEM V, ITEM W);
    bool PNT_COMPATIBLE(ITEM V, ITEM W);
    bool INT_FROM_REAL(ITEM X, ITEM Y);
    bool TYPE_COMPATIBLE(ITEM X, ITEM Y);
    TYPES RESULTTYPE(TYPES A, TYPES B);
    TYPES SUMRESULTTYPE(TYPES A, TYPES B);
    void SKIP(SYMSET FSYS, int N);
    void TEST(SYMSET &S1, SYMSET &S2, int N);
    void TESTSEMICOLON(BlockLocal *bl);
    void CONSTANT(BlockLocal *bl, SYMSET &FSYS, CONREC &C);
    void C_ARRAYTYP(BlockLocal *bl, long& AREF, long& ARSZ, bool FIRSTINDEX, TYPES ELTP, long ELRF, long ELSZ);
    void C_PNTCHANTYP(BlockLocal *bl, TYPES& TP, long& RF, long& SZ);
    void TYPF(BlockLocal *bl, SYMSET FSYS, TYPES& TP, long& RF, long& SZ);
    void PARAMETERLIST(BlockLocal *bl);
    void FUNCDECLARATION(BlockLocal *bl, TYPES TP, long RF, long SZ);
    void PROCDECLARATION(BlockLocal *bl);
    void CONSTANTDECLARATION(BlockLocal *bl);
    void TYPEDECLARATION(BlockLocal *bl);
    void GETLIST(BlockLocal *bl, TYPES TP);
    void VARIABLEDECLARATION(BlockLocal *bl);
    void RSELECT(ITEM &V);
    void PNTSELECT(ITEM &V);
    void SELECTOR(BlockLocal *bl, SYMSET FSYS, ITEM &V);
    void CHANELEMENT(ITEM &V);
    void FACTOR(BasicLocal *bx, SYMSET &FSYS, ITEM &X);
    void EXPRESSION(BlockLocal *bl, SYMSET FSYS, ITEM &X);
    void LOADVAL(ITEM& X);
    void BASICEXPRESSION(BlockLocal *bl, SYMSET FSYS, ITEM &X);
    void TERM(BasicLocal *bx, SYMSET &FSYS, ITEM &X);
    void SIMPLEEXPRESSION(BasicLocal *bx, SYMSET &FSYS, ITEM &X);
    void BOOLEXPRESSION(BasicLocal *bx, SYMSET &FSYS, ITEM &X);
    void ANDEXPRESSION(BasicLocal *bx, SYMSET &FSYS, ITEM &X);
    void OREXPRESSION(BasicLocal *bx, SYMSET FSYS, ITEM &X);
    void COMPASSIGNEXP(BasicLocal *bx, SYMSET &FSYS, ITEM &X);
    void CONDEXPRESSION(BasicLocal *bx, SYMSET &FSYS, ITEM &X);
    void SHAREDDECLARATION(BlockLocal *bl);
    void CUDALAUNCHSIZE(BlockLocal *bl, SYMSET &FSYS);
    int CUDABUILTIN(const char *NAME);
    void ASSIGNEXPRESSION(BasicLocal *bx, SYMSET &FSYS, ITEM &X);
    void CALL(BlockLocal *bl, SYMSET &FSYS, int I);
    void STANDPROC(BlockLocal *bl, int N);
    void OPTIONS(BlockLocal *bl);
    void BLOCK(SYMSET FSYS, bool ISFUN, int LEVEL, int PRT);
    void STATEMENT(BlockLocal *bl, SYMSET &FSYS);
    void COMPOUNDSTATEMENT(BlockLocal *bl);
    void FIXBREAKS(long LC1);
    void FIXCONTS(long int LC1);
    void IFSTATEMENT(BlockLocal *bl);
    void DOSTATEMENT(BlockLocal *bl);
    void WHILESTATEMENT(BlockLocal *bl);
    void COMMAEXPR(BlockLocal *bl, SYMBOL TESTSY);
    void FORSTATEMENT(BlockLocal *bl);
    void BLOCKSTATEMENT(BlockLocal *bl, bool block = true);
    void FORALLSTATEMENT(BlockLocal *bl);
    void FORKSTATEMENT(BlockLocal *bl);
    void JOINSTATEMENT(BlockLocal *bl);
    void RETURNSTATEMENT(BlockLocal *bl);
    void BREAKSTATEMENT(BlockLocal *bl);
    void CONTINUESTATEMENT();
    void MOVESTATEMENT(BlockLocal *bl);
    void INPUTSTATEMENT(BlockLocal *bl);
    void COUTMETHODS(BlockLocal *bl);
    void OUTPUTSTATEMENT(BlockLocal *bl);
    void SWITCHSTATEMENT(BlockLocal *bl);
    void LIBFINIT(int index, const char *name, int idnum);
    void INITCOMPILER();
    void PROGRAM();
}
#endif
