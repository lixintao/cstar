// op_data.cpp -- C* interpreter: loading, storing and addressing data on the stack.
//
// Opcodes 0, 1, 3, 8, 13, 14, 20, 21, 22, 23, 24, 26, 34, 38, 73, 81, 82, 83, 86, 87, 91,
// 98, 99, 100, 108, 109, 110, 111, 112, 113.
// See docs/opcodes.md for what each opcode does, and execute.cpp for the
// fetch-execute loop that calls this function through OPCODE_TABLE.
#include "exec_internal.h"

// Three checks appear in nearly every instruction here:
//   T > STACKSIZE        the expression stack of the process is full (STKCHK)
//   TESTVAR(address)     on a multicomputer: the word belongs to another processor (REMCHK)
//   CHKVAR(address)      the TRACE command watches this word
// A word of memory is typed at run time: S[a] == RTAG means that it holds a float, whose value is
// in RS[a]; any other S[a] is the int, char, bool or address itself.
namespace Cstar
{
    // Execute the instruction el.IR (one of the opcodes above) for process CURPR.
    void op_data(InterpLocal *il, ExLocal &el, PROCPNT &CURPR)
    {
        switch (el.IR.F) {
            // op 0 pushstkloc: Push the address DISPLAY[X]+Y of a variable (for assignment or &x).
            case 0:  // push DISPLAY[op1]+op2 (stack frame location of variable op2)
                CURPR->T++;
                if (CURPR->T > CURPR->STACKSIZE) {
                    il->PS = InterpLocal::PS::STKCHK;
                } else {
                    il->S[CURPR->T] = CURPR->DISPLAY[el.IR.X] + el.IR.Y;
                }
                break;
            // op 1 pushvar: Push the word S[DISPLAY[X]+Y]: the value of a simple variable, or the address held by a reference parameter.
            case 1: {
                CURPR->T++;
                if (CURPR->T > CURPR->STACKSIZE) {
                    il->PS = InterpLocal::PS::STKCHK;
                } else {
                    el.H1 = CURPR->DISPLAY[el.IR.X] + el.IR.Y;
                    if (TOPOLOGY != SHAREDSY) {
                        TESTVAR(il, el.H1);
                    }
                    if (il->NUMTRACE > 0) {
                        CHKVAR(il, el.H1);
                    }
                    il->S[CURPR->T] = il->S[el.H1];
                    if (il->S[CURPR->T] == RTAG) {
                        il->RS[CURPR->T] = il->RS[el.H1];
                    }
                }
                break;
            }
            // op 3 movdspbas: Rebuild DISPLAY[X+1..Y] from the static links of the current frame (after a call returns into a nested block).
            case 3: {
                el.H1 = el.IR.Y;
                el.H2 = el.IR.X;
                el.H3 = CURPR->B;
                do {
                    CURPR->DISPLAY[el.H1] = el.H3;
                    el.H1--;
                    el.H3 = il->S[el.H3 + 2];
                } while (el.H1 != el.H2);
                break;
            }
            // op 8 pushsys: Built-in value or conversion selected by Y: 5 (char) cast, 10 (int) cast of [T] (truncates toward zero), 19 self (processor number), 20 clock (process time), 21 seqtime, 22 myid (process id), 23 constant 10.
            case 8: {
                switch (el.IR.Y) {
                    case 5:  // (char)int
                        break;
                    case 10: { // cast (int)float
                        // C truncates toward zero.  The range is checked before
                        // the conversion, which is undefined for huge values.
                        il->R1 = il->RS[CURPR->T];
                        if (fabs(il->R1) > NMAX) {
                            il->PS = InterpLocal::PS::INTCHK;
                        } else {
                            il->S[CURPR->T] = (int)(il->R1);
                        }
                        break;
                    }
                    case 19: {  // self
                        CURPR->T++;
                        if (CURPR->T > CURPR->STACKSIZE) {
                            il->PS = InterpLocal::PS::STKCHK;
                        } else {
                            il->S[CURPR->T] = CURPR->PROCESSOR;
                        }
                        break;
                    }
                    case 20: {  // time
                        CURPR->T++;
                        if (CURPR->T > CURPR->STACKSIZE) {
                            il->PS = InterpLocal::PS::STKCHK;
                        } else {
                            il->S[CURPR->T] = RTAG;
                            il->RS[CURPR->T] = CURPR->TIME;
                        }
                        break;
                    }
                    case 21: {  // sequential time
                        CURPR->T++;
                        if (CURPR->T > CURPR->STACKSIZE) {
                            il->PS = InterpLocal::PS::STKCHK;
                        } else {
                            il->S[CURPR->T] = RTAG;
                            il->RS[CURPR->T] = il->SEQTIME;
                        }
                        break;
                    }
                    case 22: {  // myid
                        CURPR->T++;
                        if (CURPR->T > CURPR->STACKSIZE) {
                            il->PS = InterpLocal::PS::STKCHK;
                        } else {
                            il->S[CURPR->T] = CURPR->PID;
                        }
                        break;
                    }
                    case 23: {  // constant 10
                        CURPR->T++;
                        if (CURPR->T > CURPR->STACKSIZE) {
                            il->PS = InterpLocal::PS::STKCHK;
                        } else {
                            il->S[CURPR->T] = 10;
                        }
                        break;
                    default:
                        fprintf(STDOUT, "Missing instruction %d subcode %d\n", el.IR.F, el.IR.Y);
                        break;
                    }
                }
                break;
            }
            // op 13 str2stk: Copy the string literal STAB[X..X+Y-1] into a new memory block, end it with 0, and push its address.
            case 13: {
                el.H1 = el.IR.X;
                el.H2 = el.IR.Y;
                el.H3 = FINDFRAME(il, el.H2 + 1);
                if (el.H3 < 0) {
                    il->PS = InterpLocal::PS::STKCHK;
                } else {
                    for (el.I = 0; el.I < el.H2; el.I++) {
                        il->S[el.H3 + el.I] = (unsigned char)STAB[el.H1 + el.I];
                        il->SLOCATION[el.H3 + el.I] = CURPR->PROCESSOR;
                    }
                    il->S[el.H3 + el.H2] = 0;
                    // the terminating '\0' also belongs to this processor; without this a
                    // process on processor != 0 halts with a NONLOCAL reference at the end of the string
                    il->SLOCATION[el.H3 + el.H2] = CURPR->PROCESSOR;
                    CURPR->T++;
                    if (CURPR->T > CURPR->STACKSIZE) {
                        il->PS = InterpLocal::PS::STKCHK;
                    } else {
                        il->S[CURPR->T] = el.H3;
                    }
                }
                break;
            }
            // op 14 pushfm[T]: Push S[[T]]: the word at the address on top of the stack.
            case 14: {  // push from stack top stack frame loc
                el.H1 = il->S[CURPR->T];
                CURPR->T++;
                if (CURPR->T > CURPR->STACKSIZE) {
                    il->PS = InterpLocal::PS::STKCHK;
                } else {
                    il->S[CURPR->T] = il->S[el.H1];
                    if (il->S[CURPR->T] == RTAG) {
                        il->RS[CURPR->T] = il->RS[el.H1];
                    }
                }
                break;
            }
            // op 20 swap: Exchange [T] and [T-1].
            case 20: {  // swap
                el.H1 = il->S[CURPR->T];
                el.RH1 = il->RS[CURPR->T];
                il->S[CURPR->T] = il->S[CURPR->T - 1];
                il->RS[CURPR->T] = il->RS[CURPR->T - 1];
                il->S[CURPR->T - 1] = el.H1;
                il->RS[CURPR->T - 1] = el.RH1;
                break;
            }
            // op 21 pushaelstkloc: Array element address: [T-1] = [T-1] + ([T] - LOW) * ELSIZE for array ATAB[Y], with a bounds check; pop.
            case 21: {  // load array Y[T]
                // op2 is array table index
                // stack top is array subscript
                // top - 1 is array base in stack
                // pop stack
                // replace top with stack element at array base plus subscript
                el.H1 = el.IR.Y;
                el.H2 = ATAB[el.H1].LOW;
                el.H3 = il->S[CURPR->T];  // array subscript
                if (el.H3 < el.H2 || ((el.H3 > ATAB[el.H1].HIGH) && (ATAB[el.H1].HIGH > 0))) {
                    il->PS = InterpLocal::PS::INXCHK;
                } else {
                    CURPR->T--;
                    el.H4 = il->S[CURPR->T];  // added for debugging
                    il->S[CURPR->T] = il->S[CURPR->T] + (el.H3 - el.H2) * ATAB[el.H1].ELSIZE;
                }
                break;
            }
            // op 22 pushvalue: Replace the address [T] by the Y words stored there (a struct or array value).
            case 22: {
                el.H1 = il->S[CURPR->T];
                if ((el.H1 <= 0) || (el.H1 >= STMAX)) {
                    il->PS = InterpLocal::PS::REFCHK;
                } else {
                    CURPR->T--;
                    el.H2 = el.IR.Y + CURPR->T;
                    if (TOPOLOGY != SHAREDSY) {
                        TESTVAR(il, el.H1);
                    }
                    if (el.H2 > CURPR->STACKSIZE) {
                        il->PS = InterpLocal::PS::STKCHK;
                    } else {
                        while (CURPR->T < el.H2) {
                            CURPR->T++;
                            if (il->NUMTRACE > 0) {
                                CHKVAR(il, el.H1);
                            }
                            il->S[CURPR->T] = il->S[el.H1];
                            if (il->S[el.H1] == RTAG)
                                il->RS[CURPR->T] = il->RS[el.H1];
                            el.H1++;
                        }
                    }
                }
                break;
            }
            // op 23 cpystk[T]>[T-1]: Copy X words from address [T] to address [T-1] (struct/array assignment); Y = 1 means the destination may be remote (adds communication delay).
            case 23: {
                el.H1 = il->S[CURPR->T - 1];
                el.H2 = il->S[CURPR->T];
                if ((el.H1 <= 0) || (el.H2 <= 0) || (el.H1 >= STMAX) || (el.H2 >= STMAX)) {
                    il->PS = InterpLocal::PS::REFCHK;
                } else {
                    el.H3 = el.H1 + el.IR.X;
                    if (TOPOLOGY != SHAREDSY) {
                        TESTVAR(il, el.H2);
                        if (el.IR.Y == 0) {
                            TESTVAR(il, el.H1);
                        } else if (il->CONGESTION) {
                            el.H4 = COMMDELAY(il, CURPR->PROCESSOR, il->SLOCATION[el.H1], el.IR.X);
                        }
                    }
                    while (el.H1 < el.H3) {
                        if (il->NUMTRACE > 0) {
                            CHKVAR(il, el.H1);
                            CHKVAR(il, el.H2);
                        }
                        if (il->STARTMEM[el.H1] <= 0) {
                            il->PS = InterpLocal::PS::REFCHK;
                        }
                        il->S[el.H1] = il->S[el.H2];
                        if (il->S[el.H2] == RTAG) {
                            il->RS[el.H1] = il->RS[el.H2];
                        }
                        el.H1++;
                        el.H2++;
                    }
                    TIMEINC(il, el.IR.X / 5);
                    il->S[CURPR->T - 1] = il->S[CURPR->T];
                    CURPR->T--;
                }
                break;
            }
            // op 24 pushimm: Push the integer constant Y.
            case 24: { // push imm op2
                CURPR->T++;
                if (CURPR->T > CURPR->STACKSIZE) {
                    il->PS = InterpLocal::PS::STKCHK;
                } else {
                    il->S[CURPR->T] = (int)el.IR.Y;
                }
                break;
            }
            // op 26 cnvi2r: Convert the integer [T] to float.
            case 26: { // convreal
                il->RS[CURPR->T] = il->S[CURPR->T];
                il->S[CURPR->T] = RTAG;
                break;
            }
            // op 34 pushind: Replace the address [T] by the value stored there.
            case 34: {  // get variable stack location and replace top with value
                // load indirect ->[T] to T
                el.H1 = il->S[CURPR->T];
                if ((el.H1 < 0) || (el.H1 >= STMAX)) {
                    il->PS = InterpLocal::PS::REFCHK;
                } else {
                    if (TOPOLOGY != SHAREDSY) {
                        TESTVAR(il, el.H1);
                    }
                    if (il->NUMTRACE > 0) {
                        CHKVAR(il, el.H1);
                    }
                    if (il->S[el.H1] == RTAG) {
                        il->RS[CURPR->T] = il->RS[el.H1];
                    }
                    il->S[CURPR->T] = il->S[el.H1];
                }
                break;
            }
            // op 38 stindstk: Store: S[[T-1]] = [T]; leave the value as the result of the assignment.
            case 38: {  // get saved DISPLAY (a stack location for a variable) copy top to it
                // [[T-1]] <- [T]
                // [T-1] <- [T]
                // T <- T-1
                // stindstk
                el.H1 = il->S[CURPR->T-1];
                if (el.H1 <= 0 || el.H1 >= STMAX) {
                    il->PS = InterpLocal::PS::REFCHK;
                } else {
                    if (il->STARTMEM[el.H1] <= 0) {
                        il->PS = InterpLocal::PS::REFCHK;
                    }
                    il->S[el.H1] = il->S[CURPR->T];
                    if (TOPOLOGY != SHAREDSY) {
                        if (el.IR.Y == 0) {
                            TESTVAR(il, el.H1);
                        } else if (il->CONGESTION) {
                            el.H2 = COMMDELAY(il, CURPR->PROCESSOR, il->SLOCATION[el.H1], 1);
                        }
                    }
                    if (il->NUMTRACE > 0) {
                        CHKVAR(il, el.H1);
                    }
                    if (il->S[CURPR->T] == RTAG) {
                        il->RS[el.H1] = il->RS[CURPR->T];
                    }
                    il->S[CURPR->T-1] = il->S[CURPR->T];
                    if (il->S[CURPR->T] == RTAG) {
                        il->RS[CURPR->T-1] = il->RS[CURPR->T];
                    }
                    CURPR->T = CURPR->T - 1;
                }
                break;
            }
            // op 73 pushclsr: Push the value of a forall index or fork closure variable (address DISPLAY[X]+Y) copied into the process's own frame prefix.
            case 73: {
                CURPR->T = CURPR->T + 1;
                if (CURPR->T > CURPR->STACKSIZE) {
                    il->PS = InterpLocal::PS::STKCHK;
                } else {
                    el.H1 = CURPR->DISPLAY[el.IR.X] + el.IR.Y;
                    for (int i = CURPR->BASE; i < CURPR->BASE + CURPR->FORLEVEL; i++) {
                        if (il->SLOCATION[i] == el.H1) {
                            il->S[CURPR->T] = il->S[i];
                            break;
                        }
                    }
                }
                break;
            }
            // op 81 pushforindex: Push the forall index of this process (S[FORINDEX]).
            case 81: {
                ++CURPR->T;
                TIMEINC(il, -1);
                if (CURPR->T > CURPR->STACKSIZE)
                {
                    il->PS = InterpLocal::PS::STKCHK;
                }
                else
                {
                    il->S[CURPR->T] = il->S[CURPR->FORINDEX];
                }
                break;
            }
            // op 82 initarr: Initialize memory from address [T] with the constants INITABLE[X..Y-1] (an array initializer).
            case 82: {  // initarray initialization
                for (int i = el.IR.X; i < el.IR.Y; i++) {
                    el.H1 = il->S[CURPR->T];
                    il->S[el.H1] = INITABLE[i].IVAL;
                    if (INITABLE[i].IVAL == RTAG) {
                        il->RS[el.H1] = INITABLE[i].RVAL;
                    }
                    il->S[CURPR->T] = il->S[CURPR->T] + 1;
                }
                TIMEINC(il, el.IR.Y - el.IR.X / 5);
                break;
            }
            // op 83 zeroarr: Clear X words from address [T] (Y = 2: as floats); pop.
            case 83: { // zeroarr
                el.H1 = il->S[CURPR->T];
                for (int i = el.H1; i < el.H1 + el.IR.X; i++) {
                    if (el.IR.Y == 2) {
                        il->S[i] = RTAG;
                        il->RS[i] = 0.0;
                    } else {
                        il->S[i] = 0;
                    }
                }
                CURPR->T--;
                TIMEINC(il, el.IR.X / 10);
                break;
            }
            // op 86 testvar: On a multicomputer, check that the variable at address [T] is local (TESTVAR halts on a remote reference).
            case 86: {
                if (TOPOLOGY != SHAREDSY) {
                    TESTVAR(il, il->S[CURPR->T]);
                }
                break;
            }
            // op 87 pushrconst: Push the float constant CONTABLE[Y].
            case 87: {  // push real constant from constant table
                CURPR->T = CURPR->T + 1;
                if (CURPR->T > CURPR->STACKSIZE) {
                    il->PS = InterpLocal::PS::STKCHK;
                } else {
                    il->S[CURPR->T] = RTAG;
                    il->RS[CURPR->T] = CONTABLE[el.IR.Y];
                }
                break;
            }
            // op 91 stint2real: Store the int [T] as a float at address [T-1]; result stays on the stack.
            case 91: {
                el.H1 = il->S[CURPR->T - 1];
                if (TOPOLOGY != SHAREDSY) {
                    if (el.IR.Y == 0) {
                        TESTVAR(il,el.H1);
                    } else if (il->CONGESTION) {
                        el.H1 = COMMDELAY(il, CURPR->PROCESSOR, il->SLOCATION[el.H1], 1);
                    }
                }
                if (il->NUMTRACE > 0) {
                    CHKVAR(il, el.H1);
                }
                il->RS[el.H1] = il->S[CURPR->T];
                il->S[el.H1] = RTAG;
                il->RS[CURPR->T - 1] = il->S[CURPR->T];
                il->S[CURPR->T - 1] = RTAG;
                CURPR->T = CURPR->T - 1;
                break;
            }
            // op 98 copymsg: Copy the Y-word value at address [T] into a new message block and replace [T] by its address (sending a struct/array on a stream); release the source if it was itself a message block.
            case 98:
            // op 113 cpymsg: As 98 without releasing the source.
            case 113: {  // send copy msg
                el.H2 = il->S[CURPR->T];
                el.H1 = FINDFRAME(il,el.IR.Y);
                if (el.H2 <= 0 || el.H2 >= STMAX) {
                    il->PS = InterpLocal::PS::REFCHK;
                } else if (el.H1 < 0) {
                    il->PS = InterpLocal::PS::STORCHK;
                } else {
                    el.H3 = el.H1 + el.IR.Y;
                    if (TOPOLOGY != SHAREDSY) {
                        TESTVAR(il, el.H2);
                    }
                    while (el.H1 < el.H3) {
                        if (il->NUMTRACE > 0) {
                            CHKVAR(il, el.H2);
                        }
                        il->S[el.H1] = il->S[el.H2];
                        il->SLOCATION[el.H1] = -1;
                        if (il->S[el.H2] == RTAG) {
                            il->RS[el.H1] = il->RS[el.H2];
                        }
                        el.H1 = el.H1 + 1;
                        el.H2 = el.H2 + 1;
                    }
                    el.H2 = il->S[CURPR->T];
                    il->S[CURPR->T] = el.H3 - el.IR.Y;
                    if (el.IR.F == 98 && il->SLOCATION[el.H2] == -1) {
                        RELEASE(il, el.H2, el.IR.Y);
                    }
                    TIMEINC(il, el.IR.Y / 5);
                }
                break;
            }
            // op 99 new: new T: allocate Y words (X = 1: a float) and push their address.
            case 99: {  // new T: allocate IR.Y words (IR.X == 1: a float), push their address
                el.H2 = (el.IR.Y > 0) ? el.IR.Y : 1;
                el.H1 = FINDFRAME(il, el.H2);
                if (el.H1 < 0) {
                    il->PS = InterpLocal::PS::STORCHK;
                    break;
                }
                for (el.I = el.H1; el.I < el.H1 + el.H2; el.I++) {
                    il->SLOCATION[el.I] = CURPR->PROCESSOR;
                    il->S[el.I] = (el.IR.X == 1) ? RTAG : 0;
                    il->RS[el.I] = 0.0;
                }
                CURPR->T++;
                if (CURPR->T > CURPR->STACKSIZE) {
                    il->PS = InterpLocal::PS::STKCHK;
                } else {
                    il->S[CURPR->T] = el.H1;
                }
                break;
            }
            // op 100 delete: delete p: release the block that the pointer at address [T] points to and set the pointer to NULL; pop.
            case 100: {  // delete p: [T] is the address of p; release the block p points to
                el.H1 = il->S[CURPR->T];
                CURPR->T--;
                if (el.H1 <= 0 || el.H1 >= STMAX) {
                    il->PS = InterpLocal::PS::REFCHK;
                } else if (!FREEBLOCK(il, il->S[el.H1])) {
                    il->PS = InterpLocal::PS::REFCHK;
                } else {
                    il->S[el.H1] = 0;   // p no longer points to the block
                }
                break;
            }
            // op 108 incr: ++/+= X on the variable at address [T]; Y = 0: prefix (result is the new value), Y = 1: postfix (result is the old value).
            case 108: {  // increment
                el.H1 = il->S[CURPR->T];
                if (el.H1 <= 0 || el.H1 >= STMAX) {
                    il->PS = InterpLocal::PS::REFCHK;
                } else {
                    if (TOPOLOGY != SHAREDSY) {
                        TESTVAR(il, el.H1);
                    }
                    if (il->NUMTRACE > 0) {
                        CHKVAR(il, el.H1);
                    }
                    switch (el.IR.Y) {
                        case 0:
                            if (il->S[el.H1] == RTAG) {
                                il->RS[el.H1] = il->RS[el.H1] + el.IR.X;
                                il->RS[CURPR->T] = il->RS[el.H1];
                                il->S[CURPR->T] = RTAG;
                            } else {
                                il->S[el.H1] = il->S[el.H1] + el.IR.X;
                                il->S[CURPR->T] = il->S[el.H1];
                                if (abs(il->S[CURPR->T]) > NMAX) {
                                    il->PS = InterpLocal::PS::INTCHK;
                                }
                            }
                            break;
                        case 1:
                            if (il->S[el.H1] == RTAG) {
                                il->RS[CURPR->T] = il->RS[el.H1];
                                il->S[CURPR->T] = RTAG;
                                il->RS[el.H1] = il->RS[el.H1] + el.IR.X;
                            } else {
                                il->S[CURPR->T] = il->S[el.H1];
                                il->S[el.H1] = il->S[el.H1] + el.IR.X;
                                if (abs(il->S[el.H1]) > NMAX) {
                                    il->PS = InterpLocal::PS::INTCHK;
                                }
                            }
                            break;
                    }
                    if (il->STARTMEM[el.H1] <= 0) {
                        il->PS = InterpLocal::PS::REFCHK;
                    }
                }
                break;
            }
            // op 109 decr: --/-= X on the variable at address [T]; Y as for 108.
            case 109: {  // decrement
                el.H1 = il->S[CURPR->T];
                if (el.H1 <= 0 || el.H1 >= STMAX) {
                    il->PS = InterpLocal::PS::REFCHK;
                } else {
                    if (TOPOLOGY != SHAREDSY) {
                        TESTVAR(il, el.H1);
                    }
                    if (il->NUMTRACE > 0) {
                        CHKVAR(il, el.H1);
                    }
                    switch (el.IR.Y) {
                        case 0:
                            if (il->S[el.H1] == RTAG) {
                                il->RS[el.H1] = il->RS[el.H1] - el.IR.X;
                                il->RS[CURPR->T] = il->RS[el.H1];
                                il->S[CURPR->T] = RTAG;
                            } else {
                                il->S[el.H1] = il->S[el.H1] - el.IR.X;
                                il->S[CURPR->T] = il->S[el.H1];
                                if (abs(il->S[CURPR->T]) > NMAX) {
                                    il->PS = InterpLocal::PS::INTCHK;
                                }
                            }
                            break;
                        case 1:
                            if (il->S[el.H1] == RTAG) {
                                il->RS[CURPR->T] = il->RS[el.H1];
                                il->S[CURPR->T] = RTAG;
                                il->RS[el.H1] = il->RS[el.H1] - el.IR.X;
                            } else {
                                il->S[CURPR->T] = il->S[el.H1];
                                il->S[el.H1] = il->S[el.H1] - el.IR.X;
                                if (abs(il->S[el.H1]) > NMAX) {
                                    il->PS = InterpLocal::PS::INTCHK;
                                }
                            }
                            break;
                    }
                    if (il->STARTMEM[el.H1] <= 0) {
                        il->PS = InterpLocal::PS::REFCHK;
                    }
                }
                break;
            }
            // op 110 add3: Pointer arithmetic: [T-1] = base + X * index (Y says which of [T-1], [T] is the base); pop.
            case 110: {
                if (el.IR.Y == 0) {
                    el.H1 = il->S[CURPR->T];
                    el.H2 = il->S[CURPR->T - 1];
                } else {
                    el.H1 = il->S[CURPR->T - 1];
                    el.H2 = il->S[CURPR->T];
                }
                CURPR->T = CURPR->T - 1;
                il->S[CURPR->T] = el.H2 + el.IR.X * el.H1;
                break;
            }
            // op 111 pop: Discard [T].
            case 111:  // pop
                CURPR->T = CURPR->T - 1;
                break;
            // op 112 condrel: Release the Y-word block at address [T] if it is a message block (SLOCATION = -1): a received struct/array that was copied out.
            case 112: {  // release if SLOC[T] == -1 no processor
                if (il->SLOCATION[il->S[CURPR->T]] == -1) {
                    RELEASE(il, il->S[CURPR->T], el.IR.Y);
                }
                break;
            }
            default:
                break;
        }
    }
}
