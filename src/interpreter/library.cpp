// library.cpp -- C* interpreter: the standard library functions (math.h, stdlib.h,
// string.h, ctype.h, the C* timing functions clock/seqtime/duration, ...).
//
// A library function is declared in an include file (for example "float sqrt(float x);"
// in math.h).  The compiler gives it the negative address -ID (GETFUNCID, using the
// table built by LIBFINIT in program.cpp), and opcode 19 (callblk) then calls
// EXECLIB(il, el, CURPR, ID) instead of jumping to code.  The arguments are on the
// process stack; the function replaces them with its result.  IDs 50-71 are the MPI
// functions, executed by EXECMPI in mpi.cpp.
#include <cstdlib>
#include <cmath>
#include "exec_internal.h"
namespace Cstar
{
    // rand() of a C* program.  The host C library's rand() differs between Windows, macOS
    // and Linux, so a program that uses rand() would print different data (and timings) on
    // each.  C* therefore has its own generator: the linear congruential generator of the
    // Microsoft C library (seed 1, results 0..32767), so every platform reproduces the
    // results of the original Windows simulator.  Like the C library, the sequence
    // continues from one RUN to the next within a session.
    static unsigned int rand_state = 1;
    static long CSTAR_RAND()
    {
        rand_state = rand_state * 214013u + 2531011u;
        return (long)((rand_state >> 16) & 0x7fff);
    }
    // Make stream CHID empty and unused.
    void INITCHAN(InterpLocal *il, int CHID)
    {
        if (il->CHAN[CHID].HEAD == -1)
        {
            il->CHAN[CHID].HEAD = 0;
            il->CHAN[CHID].WAIT = nullptr;
            il->CHAN[CHID].SEM = 0;
            il->CHAN[CHID].READTIME = 0;
            il->CHAN[CHID].MOVED = false;
            il->CHAN[CHID].READER = -1;
        }
    }
    // Like CHKLENx; the string must lie in one memory block.
    int CHKLEN(ExlibLocal *el, int STRPNT)
    {
        int I;
        int LEN;
        int pid;
        STYPE *stk, *stm;
        InterpLocal *il = el->il;
        if (STRPNT < 0 || STRPNT > STMAX || il->STARTMEM[STRPNT] <= 0)
        {
            il->PS = InterpLocal::PS::REFCHK;
            return -1;
        }
        stk = il->S;
        stm = il->STARTMEM;
        pid = stm[STRPNT];
        I = STRPNT;
        LEN = 0;
        while (stk[I] != 0)
        {
            if (stk[I] < CHARL || stk[I] > CHARH)
            {
                il->PS = InterpLocal::PS::STRCHK;
                return -1;
            }
            LEN += 1;
            I += 1;
            if (stm[I] != pid)
            {
                il->PS = InterpLocal::PS::STRCHK;
                return -1;
            }
        }
        return LEN;
    }
    // Execute library function lID (the negative address of its prototype): math, string,
    // character, memory (malloc/free) and timing functions.  The arguments are on the process
    // stack; the function replaces them with its result.
    void EXECLIB(InterpLocal *il, ExLocal *el, PROCPNT CURPR, int lID)
    {
        long rnd;
        ExlibLocal xl = {0};
        xl.il = il;
        switch (lID)
        {
            case 1:  // abs
                il->S[CURPR->T] = abs(il->S[CURPR->T]);
                break;
            case 2:  // fabs
                il->RS[CURPR->T] = fabs(il->RS[CURPR->T]);
                break;
            case 9:  // ceil
                xl.R1 = il->RS[CURPR->T];
                if (xl.R1 <= 0 || xl.R1 == trunc(xl.R1)) {
                    il->S[CURPR->T] = (int)trunc(xl.R1);
                } else {
                    il->S[CURPR->T] = (int)trunc(xl.R1) + 1;
                }
                il->RS[CURPR->T] = il->S[CURPR->T];
                il->S[CURPR->T] = RTAG;
                break;
            case 10:  // floor
                xl.R1 = il->RS[CURPR->T];
                if (xl.R1 >= 0 || xl.R1 == trunc(xl.R1)) {
                    il->S[CURPR->T] = (int)trunc(xl.R1);
                } else {
                    il->S[CURPR->T] = (int)trunc(xl.R1) - 1;
                }
                il->RS[CURPR->T] = il->S[CURPR->T];
                il->S[CURPR->T] = RTAG;
                break;
            case 11:  // sin
                il->RS[CURPR->T] = sin(il->RS[CURPR->T]);
                break;
            case 12:  // cos
                il->RS[CURPR->T] = cos(il->RS[CURPR->T]);
                break;
            case 13:  // exp
                il->RS[CURPR->T] = exp(il->RS[CURPR->T]);
                break;
            case 14:  // log
                il->RS[CURPR->T] = log(il->RS[CURPR->T]);
                break;
            case 15:  // sqrt
                il->RS[CURPR->T] = sqrt(il->RS[CURPR->T]);
                break;
            case 16:  // atan
                il->RS[CURPR->T] = atan(il->RS[CURPR->T]);
                break;
            case 17:  // malloc
            case 45:  // fmalloc
                xl.H1 = il->S[CURPR->T];
                if (xl.H1 <= 0 || xl.H1 >= STMAX) {
                    il->S[CURPR->T] = 0;
                } else {
                    xl.H2 = FINDFRAME(il, xl.H1);
                    if (xl.H2 > 0) {
                        il->S[CURPR->T] = xl.H2;
                        if (lID == 17)
                            for (xl.I = 0; xl.I < xl.H1; xl.I++) {
                                il->SLOCATION[xl.H2 + xl.I] = CURPR->PROCESSOR;
                            }
                        else
                            for (xl.I = 0; xl.I < xl.H1; xl.I++) {
                                xl.J = xl.H2 + xl.I;;
                                il->SLOCATION[xl.J] = CURPR->PROCESSOR;
                                il->S[xl.J] = RTAG;
                            }
                    } else {
                        il->S[CURPR->T] = 0;
                    }
                }
                break;
            case 18:  // calloc
            case 46:  // fcalloc
                xl.H1 = il->S[CURPR->T];
                if (lID == 18)
                {
                    xl.H1 *= il->S[CURPR->T - 1];
                    CURPR->T = CURPR->T - 1;
                }
                if (xl.H1 <= 0 || xl.H1 >= STMAX) {
                    il->S[CURPR->T] = 0;
                } else {
                    xl.H2 = FINDFRAME(il, xl.H1);
                    if (xl.H2 > 0) {
                        if (lID == 18)
                            for (xl.I = 0; xl.I < xl.H1; xl.I++) {
                                xl.J = xl.H2 + xl.I;;
                                il->SLOCATION[xl.J] = CURPR->PROCESSOR;
                                il->S[xl.J] = 0;
                            }
                        else
                            for (xl.I = 0; xl.I < xl.H1; xl.I++) {
                                xl.J = xl.H2 + xl.I;;
                                il->SLOCATION[xl.J] = CURPR->PROCESSOR;
                                il->S[xl.J] = RTAG;
                                il->RS[xl.J] = 0.0;
                            }
                        il->S[CURPR->T] = xl.H2;
                    } else {
                        il->S[CURPR->T] = 0;
                    }
                }
                break;
            case 19:  // realloc
                xl.H1 = il->S[CURPR->T - 1];
                xl.H2 = il->S[CURPR->T];
                CURPR->T = CURPR->T - 1;
                if (xl.H2 < 0) {
                    il->S[CURPR->T] = 0;
                    break;
                }
                if (xl.H1 == 0) {
                    xl.H3 = FINDFRAME(il, xl.H2);
                    if (xl.H3 > 0) {
                        for (xl.I = 0; xl.I < xl.H2; xl.I++) {
                            il->SLOCATION[xl.H3 + xl.I] = CURPR->PROCESSOR;
                        }
                        il->S[CURPR->T] = xl.H3;
                    } else {
                        il->S[CURPR->T] = 0;
                    }
                    break;
                }
                if (xl.H1 < 0 || xl.H1 >= STMAX ||
                    (il->STARTMEM[xl.H1] != xl.H1) ||
                    (il->STARTMEM[xl.H1] == il->STARTMEM[xl.H1 - 1]) ||
                    (il->STARTMEM[xl.H1 - 1] < 0)) {
                    il->PS = InterpLocal::PS::REFCHK;
                    break;
                }
                xl.H3 = 1;
                while (il->STARTMEM[xl.H1 + xl.H3] == xl.H1) {
                    xl.H3 = xl.H3 + 1;
                }
                if (xl.H2 == xl.H3) {
                    break;
                }
                if (xl.H2 < xl.H3) {
                    RELEASE(il, xl.H1 + xl.H2, xl.H3 - xl.H2);
                } else {
                    xl.H4 = FINDFRAME(il, xl.H2);
                    if (xl.H4 < 0) {
                        il->S[CURPR->T] = 0;
                        break;
                    }
                    for (xl.I = 0; xl.I < xl.H3; xl.I++) {
                        il->S[xl.H4 + xl.I] = il->S[xl.H1 + xl.I];
                        il->SLOCATION[xl.H4 + xl.I] = CURPR->PROCESSOR;
                    }
                    il->S[CURPR->T] = xl.H4;
                    RELEASE(il, xl.H1, xl.H3);
                }
                break;

            case 20:  // free
                xl.H1 = il->S[CURPR->T];
                CURPR->T = CURPR->T - 1;
                if (!FREEBLOCK(il, xl.H1)) {
                    il->PS = InterpLocal::PS::REFCHK;
                }
                break;
            case 21:  // strcat
                xl.H1 = il->S[CURPR->T - 1];
                xl.H2 = il->S[CURPR->T];
                CURPR->T = CURPR->T - 1;
                xl.H3 = CHKLEN(&xl, xl.H1);
                xl.H4 = CHKLEN(&xl, xl.H2);
                if (xl.H3 < 0 || xl.H4 < 0) {
                    break;
                }
                if (xl.H1 + xl.H3 + xl.H4 > STMAX) {
                    il->PS = InterpLocal::PS::STKCHK;
                    break;
                }
                for (xl.I = 0; xl.I <= xl.H4; xl.I++) {
                    if (il->STARTMEM[xl.H1 + xl.H3 + xl.I] != il->STARTMEM[xl.H1]) {
                        il->PS = InterpLocal::PS::REFCHK;
                        break;
                    }
                }
                for (xl.I = 0; xl.I <= xl.H4; xl.I++) {
                    il->S[xl.H1 + xl.H3 + xl.I] = il->S[xl.H2 + xl.I];
                }
                break;
            case 22:  // strchr
                xl.H1 = il->S[CURPR->T - 1];
                xl.H2 = il->S[CURPR->T];
                CURPR->T = CURPR->T - 1;
                xl.H3 = CHKLEN(&xl, xl.H1);
                if (xl.H3 < 0) {
                    break;
                }
                if (xl.H2 < CHARL || xl.H2 > CHARH) {
                    il->PS = InterpLocal::PS::CHRCHK;
                    break;
                }
                il->S[CURPR->T] = 0;
                for (xl.I = xl.H3 - 1; xl.I >= 0; xl.I--) {
                    if (il->S[xl.H1 + xl.I] == xl.H2) {
                        il->S[CURPR->T] = xl.H1 + xl.I;
                        break;
                    }
                }
                break;
            case 23:  // strcmp
                xl.H1 = il->S[CURPR->T - 1];
                xl.H2 = il->S[CURPR->T];
                CURPR->T = CURPR->T - 1;
                xl.H3 = CHKLEN(&xl, xl.H1);
                xl.H4 = CHKLEN(&xl, xl.H2);
                if (xl.H3 < 0 || xl.H4 < 0) {
                    break;
                }
                xl.H6 = 0;
                if (xl.H3 < xl.H4) {
                    xl.H5 = xl.H3;
                } else {
                    xl.H5 = xl.H4;
                }
                xl.I = 0;
                xl.B1 = true;
                while (xl.I <= xl.H5 && xl.B1) {
                    if (il->S[xl.H1 + xl.I] < il->S[xl.H2 + xl.I]) {
                        xl.B1 = false;
                        xl.H6 = -1;
                    }
                    if (il->S[xl.H1 + xl.I] > il->S[xl.H2 + xl.I]) {
                        xl.B1 = false;
                        xl.H6 = 1;
                    }
                    xl.I = xl.I + 1;
                }
                if (xl.H6 == 0) {
                    if (xl.H3 < xl.H4) {
                        xl.H6 = -1;
                    }
                    if (xl.H3 > xl.H4) {
                        xl.H6 = 1;
                    }
                }
                il->S[CURPR->T] = xl.H6;
                break;

            case 24:  // strcpy
                xl.H1 = il->S[CURPR->T - 1];
                xl.H2 = il->S[CURPR->T];
                CURPR->T = CURPR->T - 1;
                xl.H3 = CHKLEN(&xl, xl.H2);
                if (xl.H3 < 0) {
                    break;
                }
                if (xl.H1 + xl.H3 > STMAX) {
                    il->PS = InterpLocal::PS::STKCHK;
                    break;
                }
                if (il->STARTMEM[xl.H1 + xl.H3] != il->STARTMEM[xl.H1]) {
                    il->PS = InterpLocal::PS::REFCHK;
                    break;
                }
                for (xl.I = 0; xl.I <= xl.H3; xl.I++) {
                    il->S[xl.H1 + xl.I] = il->S[xl.H2 + xl.I];
                }
                break;
            case 25:  // strlen
                xl.H1 = il->S[CURPR->T];
                xl.H2 = CHKLEN(&xl, xl.H1);
                if (xl.H2 < 0) {
                    break;
                }
                il->S[CURPR->T] = xl.H2;
                break;
            case 26:  // strstr
                xl.H1 = il->S[CURPR->T - 1];
                xl.H2 = il->S[CURPR->T];
                CURPR->T = CURPR->T - 1;
                xl.H3 = CHKLEN(&xl, xl.H1);
                xl.H4 = CHKLEN(&xl, xl.H2);
                if (xl.H3 < 0 || xl.H4 < 0) {
                    break;
                }
                il->S[CURPR->T] = 0;
                if (xl.H4 > xl.H3) {
                    break;
                }
                xl.H5 = xl.H3 - xl.H4;
                xl.B1 = true;
                xl.I = 0;
                while (xl.B1 && xl.I <= xl.H5) {
                    xl.B1 = false;
                    for (xl.J = 0; xl.J < xl.H4; xl.J++) {
                        if (il->S[xl.H1 + xl.I + xl.J] != il->S[xl.H2 + xl.J]) {
                            xl.B1 = true;
                            break;
                        }
                    }
                    xl.I = xl.I + 1;
                }
                if (!xl.B1) {
                    il->S[CURPR->T] = xl.H1 + xl.I - 1;
                }
                break;
            case 27:  // isalnum
                xl.H1 = il->S[CURPR->T];
                il->S[CURPR->T] = 0;
                if ((xl.H1 > 47 && xl.H1 < 58) || (xl.H1 > 64 && xl.H1 < 91) || (xl.H1 > 96 && xl.H1 < 123)) {
                    il->S[CURPR->T] = 1;
                }
                break;
            case 28:  // isalpha
                xl.H1 = il->S[CURPR->T];
                il->S[CURPR->T] = 0;
                if ((xl.H1 > 64 && xl.H1 < 91) || (xl.H1 > 96 && xl.H1 < 123)) {
                    il->S[CURPR->T] = 1;
                }
                break;
            case 29:  // iscntrl
                xl.H1 = il->S[CURPR->T];
                il->S[CURPR->T] = 0;
                if ((xl.H1 >= 0 && xl.H1 < 32) || xl.H1 == 127) {
                    il->S[CURPR->T] = 1;
                }
                break;
            case 30:  // isdigit
                xl.H1 = il->S[CURPR->T];
                il->S[CURPR->T] = 0;
                if (xl.H1 > 47 && xl.H1 < 58) {
                    il->S[CURPR->T] = 1;
                }
                break;
            case 31:  // isgraph
                xl.H1 = il->S[CURPR->T];
                il->S[CURPR->T] = 0;
                if (xl.H1 > 32 && xl.H1 < 127) {
                    il->S[CURPR->T] = 1;
                }
                break;
            case 32:  // islower
                xl.H1 = il->S[CURPR->T];
                il->S[CURPR->T] = 0;
                if (xl.H1 > 96 && xl.H1 < 123) {
                    il->S[CURPR->T] = 1;
                }
                break;
            case 33:  // isprint
                xl.H1 = il->S[CURPR->T];
                il->S[CURPR->T] = 0;
                if (xl.H1 > 31 && xl.H1 < 127) {
                    il->S[CURPR->T] = 1;
                }
                break;
            case 34:  // ispunct
                xl.H1 = il->S[CURPR->T];
                il->S[CURPR->T] = 0;
                if ((xl.H1 > 33 && xl.H1 < 48) || (xl.H1 > 57 && xl.H1 < 65) || (xl.H1 > 90 && xl.H1 < 97) || (xl.H1 > 122 && xl.H1 < 127)) {
                    il->S[CURPR->T] = 1;
                }
                break;
            case 35:  // isspace
                xl.H1 = il->S[CURPR->T];
                il->S[CURPR->T] = 0;
                if ((xl.H1 > 8 && xl.H1 < 14) || xl.H1 == 32) {
                    il->S[CURPR->T] = 1;
                }
                break;
            case 36:  // isupper
                xl.H1 = il->S[CURPR->T];
                il->S[CURPR->T] = 0;
                if (xl.H1 > 64 && xl.H1 < 91) {
                    il->S[CURPR->T] = 1;
                }
                break;
            case 37:  // isxdigit
                xl.H1 = il->S[CURPR->T];
                il->S[CURPR->T] = 0;
                if ((xl.H1 > 47 && xl.H1 < 58) || (xl.H1 > 64 && xl.H1 < 71) || (xl.H1 > 96 && xl.H1 < 103)) {
                    il->S[CURPR->T] = 1;
                }
                break;
            case 38:  // tolower
                xl.H1 = il->S[CURPR->T];
                if (xl.H1 > 64 && xl.H1 < 91) {
                    il->S[CURPR->T] = xl.H1 + 32;
                }
                break;
            case 39:  // toupper
                xl.H1 = il->S[CURPR->T];
                if (xl.H1 > 96 && xl.H1 < 123) {
                    il->S[CURPR->T] = xl.H1 - 32;
                }
                break;
            case 40:  // abort
                il->PS = InterpLocal::PS::USERSTOP;
                break;
            case 41:  // exit
                CURPR->T = CURPR->T - 1;
                if (CURPR->FORKCOUNT > 1)
                {
                    CURPR->STATE = PROCESSDESCRIPTOR::STATE::BLOCKED;
                    CURPR->PC -= 1;
                    il->PROCTAB[CURPR->PROCESSOR].RUNPROC = nullptr;
                    CURPR->FORKCOUNT -= 1;
                }
                else
                {
                    il->PS = InterpLocal::PS::FIN;
                    CURPR->STATE = PROCESSDESCRIPTOR::STATE::TERMINATED;
                }
                break;
            case 42:  // div
                xl.H1 = il->S[CURPR->T - 1];
                xl.H2 = il->S[CURPR->T];
                CURPR->T = CURPR->T - 1;
                if (xl.H2 == 0)
                    il->PS = InterpLocal::PS::DIVCHK;
                else
                {
                    xl.H3 = FINDFRAME(il, 2);
                    if (xl.H3 < 0)
                    {
                        il->PS = InterpLocal::PS::STKCHK;
                        break;
                    }
                    il->S[xl.H3] = xl.H1 / xl.H2;
                    il->S[xl.H3 + 1] = xl.H1 % xl.H2;
                    il->S[CURPR->T] = xl.H3;
                }
                break;
            case 43:  // rand
                CURPR->T = CURPR->T + 1;
                rnd = CSTAR_RAND();
                il->S[CURPR->T] = (int)(rnd % (NMAX + 1));
                break;
            case 44:  // memcpy
                xl.H1 = il->S[CURPR->T - 2];  // to(1st parameter) for dir==1
                xl.H2 = il->S[CURPR->T - 1];  // from (2nd parameter)
                xl.H3 = il->S[CURPR->T];      // length (3rd)
                CURPR->T = CURPR->T - 2;      // return destination buffer
                if (xl.H3 <= 0)
                    break;
                if (xl.H1 + xl.H3 > STMAX) {
                    il->PS = InterpLocal::PS::STKCHK;
                    break;
                }
                if (il->STARTMEM[xl.H1 + xl.H3 - 1] != il->STARTMEM[xl.H1]) {
                    il->PS = InterpLocal::PS::REFCHK;
                    break;
                }
                for (xl.I = 0; xl.I < xl.H3; xl.I += 1, xl.H1 += 1, xl.H2 += 1)
                {
                    il->S[xl.H1] = il->S[xl.H2];
                    if (il->S[xl.H1] == RTAG)
                        il->RS[xl.H1] = il->RS[xl.H2];
                }
                break;
            default:
                if (lID >= 50 && lID <= 71) {   // MPI functions: mpi.cpp
                    EXECMPI(il, el, CURPR, lID);
                } else if (lID >= 80 && lID <= 101) {   // CUDA functions: cuda.cpp
                    EXECCUDA(il, el, CURPR, lID);
                } else {
                    fprintf(STDOUT, "execlib (%d) currently unimplemented\n", lID);
                }
                break;
        }
    }

}
