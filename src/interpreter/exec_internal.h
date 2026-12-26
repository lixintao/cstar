// exec_internal.h -- declarations shared by the files of the C* instruction interpreter:
//   execute.cpp    the fetch-execute loop EXECUTE, call frames, variable checks
//   scheduler.cpp  the process scheduler SLICE, simulated time and message delays
//   op_*.cpp       the instructions (opcodes), grouped by kind; OPCODE_TABLE maps each
//                  opcode to the function that executes it.
// Only these files include it; the rest of the system uses cs_interpret.h.
#ifndef CSTAR_EXEC_INTERNAL_H
#define CSTAR_EXEC_INTERNAL_H
#include <iomanip>
#include <cmath>
#include <cerrno>
#include <cstring>
#include <string>
#include "cs_global.h"
#include "cs_compile.h"
#include "cs_interpret.h"
#include "cs_exec.h"
#include "ProcessDescriptor.h"
namespace Cstar
{
#define MAXINT 32767
    struct ACTIVEPROCESS;
    typedef struct PROCESSDESCRIPTOR PRD;
    typedef struct PROCESSDESCRIPTOR *PROCPNT;
    typedef struct ACTIVEPROCESS *ACTPNT;

    struct CommdelayLocal
    {
        int T1, T2, T3, T4, I, DIST, NUMPACK, PATHLEN;
        int *PATH;
        double PASTINTERVAL, NOWINTERVAL, FINALINTERVAL;
        InterpLocal *il;
    };
    extern ALFA PROGNAME;
    extern std::string *GPUOUT;   // op_io.cpp: the CUDA thread's cout buffer, or none
    extern const char *opcodes[128];
    extern void dumpInst(int);
    extern void dumpLInst(int, int *);
    extern void dumpDeadlock(InterpLocal *il);
    extern const char *nameState(enum PROCESSDESCRIPTOR::STATE);
    extern const char *nameRdstatus(enum PROCESSDESCRIPTOR::READSTATUS);
    extern const char *prcsrStatus(enum PROCTAB::STATUS st);
    extern const char *lookupSym(int, int);
    extern void showInstTrace(bool);
    extern int GETLNUM(int);
    extern int BTOI(bool);
    extern int ITOB(int);
    extern int FIND(InterpLocal *il);
    extern void RELEASE(InterpLocal *il, int BASE, int LENGTH);
    extern int FINDFRAME(InterpLocal *il, int LENGTH);
    bool FREEBLOCK(InterpLocal *il, int ADDR);   // memory.cpp
    extern void EXECLIB(InterpLocal *il, ExLocal *, PROCPNT CURPR, int ID);
    const int SWITCHTIME = 5;
    const int CREATETIME = 5;

    // Scratch variables and the coordinates of a processor, for the library functions.
    struct ExlibLocal
    {
        int I, J, PREV, H1, H2, H3, H4, H5, H6, H7, PNT;
        bool B1, B2;
        double R1, R2, R3;
        int COORD[MAXDIM + 1];
        InterpLocal *il;
    };
    void EXECMPI(InterpLocal *il, ExLocal *el, PROCPNT CURPR, int lID);    // mpi.cpp
    void INITCHAN(InterpLocal *il, int CHID);                             // library.cpp

    // ---- functions of execute.cpp and scheduler.cpp ----
    void showInstTrace(bool flg);
    void CHKVAR(InterpLocal *il, int STKLOC);
    void MOVE(CommdelayLocal *cl, int lSRC, int DES, int STEP);
    void RMOVE(CommdelayLocal *cl, int lSRC, int DES, int STEP);
    void SCHEDULE(CommdelayLocal *cl, double &ARRIVAL);
    int COMMDELAY(InterpLocal *il, int SOURCE, int DEST, int LEN);
    void TESTVAR(InterpLocal *il, int STKPNT);
    bool ISREAL(InterpLocal *il);
    void TIMEINC(InterpLocal *il, int UNITS);
    int ACTIVECOUNT(InterpLocal *il);
    void SLICE(InterpLocal *il);
    int findProcessor(PROCTAB *proctab, int &used);
    // Copy the word at address SRC to the stack word DST (every instruction that loads a value).
    // A word without the tag RTAG gets the float value of its integer: a float that was never
    // written, or was cleared by cudaMemset, then reads as 0.0 and not as the float that DST
    // held before.
    inline void LOADWORD(InterpLocal *il, int DST, int SRC)
    {
        int WORD = il->S[SRC];
        il->RS[DST] = (WORD == RTAG) ? il->RS[SRC] : WORD;
        il->S[DST] = WORD;
    }
    int allocCallFrame(InterpLocal *il, PRD *proc, int funcLoc);
    void returnFromCall(InterpLocal *il, PRD *proc, bool WITHVALUE);
    void EXECUTE(InterpLocal *il);

    // ---- the instruction groups (op_*.cpp) and the dispatch table (execute.cpp) ----
    // Every instruction group has the same signature:
    //   il     the whole state of the simulated computer
    //   el     the current instruction el.IR and scratch variables (cs_exec.h)
    //   CURPR  the process that executes it (a reference to the interpreter's variable)
    // An instruction changes CURPR's stack (il->S[CURPR->T]), its PC to jump, its STATE to block, or
    // il->PS to stop the program.
    typedef void (*OpcodeFunction)(InterpLocal *il, ExLocal &el, PROCPNT &CURPR);
    void op_data(InterpLocal *il, ExLocal &el, PROCPNT &CURPR);
    void op_arith(InterpLocal *il, ExLocal &el, PROCPNT &CURPR);
    void op_control(InterpLocal *il, ExLocal &el, PROCPNT &CURPR);
    void op_process(InterpLocal *il, ExLocal &el, PROCPNT &CURPR);
    void op_channel(InterpLocal *il, ExLocal &el, PROCPNT &CURPR);
    void op_io(InterpLocal *il, ExLocal &el, PROCPNT &CURPR);
    void op_missing(InterpLocal *il, ExLocal &el, PROCPNT &CURPR);
    void op_cuda(InterpLocal *il, ExLocal &el, PROCPNT &CURPR);       // cuda.cpp: 119, 120
    void EXECCUDA(InterpLocal *il, ExLocal *el, PROCPNT CURPR, int ID);   // cuda.cpp: CUDA library
    const int OPCODE_COUNT = 128;
    extern const OpcodeFunction OPCODE_TABLE[OPCODE_COUNT];
}
#endif
