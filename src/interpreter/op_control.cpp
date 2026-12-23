// op_control.cpp -- C* interpreter: jumps, switch, function calls and returns, timing control.
//
// Opcodes 6, 7, 10, 11, 12, 18, 19, 32, 33, 89, 90, 93, 105, 106, 107.
// See docs/opcodes.md for what each opcode does, and execute.cpp for the
// fetch-execute loop that calls this function through OPCODE_TABLE.
#include "exec_internal.h"

namespace Cstar
{
    // Execute the instruction el.IR (one of the opcodes above) for process CURPR.
    void op_control(InterpLocal *il, ExLocal &el, PROCPNT &CURPR)
    {
        switch (el.IR.F) {
            // op 6 noop: Do nothing.
            case 6: {  // noop
                break;
            }
            // op 7 jmpseqon: Jump to Y and switch the process back to sequential time accounting.
            case 7: {
                CURPR->PC = el.IR.Y;
                CURPR->SEQON = true;
                break;
            }
            // op 10 jmp: Jump to Y.
            case 10: {  // jmp op2
                CURPR->PC = (int)el.IR.Y;
                break;
            }
            // op 11 popjmpfalse: Pop [T]; jump to Y if it is 0 (false).
            case 11: {
                // if0 pop,->op2
                if (il->S[CURPR->T] == 0) {
                    CURPR->PC = el.IR.Y;
                }
                CURPR->T--;
                break;
            }
            // op 12 switch: Pop the switch value and search the case table at Y (pairs of opcode 13 entries: value, then target); jump to the matching case or the default (X = -1); halt with "case check" if none.
            case 12: {
                el.H1 = il->S[CURPR->T];
                CURPR->T--;
                el.H2 = el.IR.Y;
                el.H3 = 0;
                do {
                    if (CODE[el.H2].F != 13) {
                        el.H3 = 1;
                        il->PS = InterpLocal::PS::CASCHK;
                    } else if (CODE[el.H2].X == -1 || CODE[el.H2].Y == el.H1) {
                        el.H3 = 1;
                        CURPR->PC = CODE[el.H2 + 1].Y;
                    } else {
                        el.H2 = el.H2 + 2;
                    }
                } while (el.H3 == 0);
                break;
            }
            // op 18 getstkfrm: Allocate a call frame for function TAB[Y] and push its 8-word prefix (allocCallFrame); the arguments are then pushed into it.
            case 18: {  // IR.Y is index of a function in TAB[] symbol table
                        // get stack frame for block execution callblk op
                if (allocCallFrame(il, CURPR, el.IR.Y) < 0)
                {
                    il->PS = InterpLocal::PS::STORCHK;
                }
                break;
            }
            // op 19 callblk: Call function TAB[X] whose frame (made by 18) starts at T-Y: save the return address, display entry and old frame base, jump to the code.
            case 19: {  // callblk
                if (TAB[el.IR.X].ADR < 0) {
                    EXECLIB(il, &el, CURPR, -TAB[el.IR.X].ADR);
                } else {
                    el.H1 = CURPR->T - el.IR.Y;  // base of frame acquired by 18
                    el.H2 = il->S[el.H1 + 4];    // function TAB index
                    el.H3 = TAB[el.H2].LEV;      // TAB[stk + 4].LEV
                    CURPR->DISPLAY[el.H3 + 1] = el.H1;  // DISPLAY[H3 + 1]
                    // clear the DISPLAY above the callee with -1; DISPLAY[SHLEV] stays: in a CUDA
                    // kernel it holds the block's shared memory, used by __device__ functions too
                    for (el.I = el.H3 + 2; el.I < SHLEV; el.I++) {
                        CURPR->DISPLAY[el.I] = -1;
                    }
                    il->S[el.H1 + 6] = il->S[el.H1 + 3] + 1;  //
                    el.H4 = il->S[el.H1 + 3] + el.H1;
                    il->S[el.H1 + 1] = CURPR->PC;  // return addr
                    il->S[el.H1 + 2] = CURPR->DISPLAY[el.H3];
                    il->S[el.H1 + 3] = CURPR->B;
                    il->S[el.H1 + 5] = 1;
                    //  Clears stack from beginning of locals to end of stack allocation
                    for (el.H3 = CURPR->T + 1; el.H3 <= el.H4; el.H3++) {
                        il->S[el.H3] = 0;
                        il->RS[el.H3] = 0.0;
                    }
                    for (el.H3 = el.H1; el.H3 <= el.H4; el.H3++) {
                        il->SLOCATION[el.H3] = CURPR->PROCESSOR;
                    }
                    CURPR->B = el.H1;
                    CURPR->T = el.H4 - WORKSIZE;
                    CURPR->PC = TAB[el.H2].ADR;  // jump to block address
                    TIMEINC(il, 3);
                }
                break;
            }
            // op 32 return: Return from a void function (returnFromCall).
            case 32:    // return from a void function
            // op 33 returnv: Return from a function; its value [T] goes to the caller.
            case 33: {  // return from a function with a value (on the stack top)
                // the frame prefix is read before the frame is released,
                // and the caller's stack limit is the one saved by allocCallFrame: see returnFromCall.
                returnFromCall(il, CURPR, el.IR.F == 33);
                break;
            }
            // op 89 noswitchon: Do not switch processes until 90 (makes a short sequence atomic).
            case 89:
                il->NOSWITCH = true;
                break;
            // op 90 noswitchoff: Allow process switching again.
            case 90:
                il->NOSWITCH = false;
                break;
            // op 93 duration: duration(n): advance the process clock by [T] time units (the process sleeps until then); pop.
            case 93: {  // duration
                el.H1 = il->S[CURPR->T];
                CURPR->T -= 1;
                if (CURPR->TIME + el.H1 > il->CLOCK)
                {
                    CURPR->STATE = PRD::STATE::DELAYED;
                    CURPR->WAKETIME = CURPR->TIME + el.H1;
                    il->PROCTAB[CURPR->PROCESSOR].RUNPROC = nullptr;
                }
                else
                {
                    CURPR->TIME += el.H1;
                }
                break;
            }
            // op 105 blockexit: Leave a nested block { ...
            case 105: {
                if (il->S[CURPR->B + 5] == 1) {
                    RELEASE(il, CURPR->B, il->S[CURPR->B + 6]);
                } else {
                    il->S[CURPR->B + 5] = il->S[CURPR->B + 5] - 1;
                }
                el.H1 = TAB[il->S[CURPR->B + 4]].LEV;
                CURPR->DISPLAY[el.H1 + 1] = -1;
                CURPR->T = il->S[CURPR->B + 7];
                CURPR->B = il->S[CURPR->B + 3];
                if (CURPR->T >= CURPR->BASE - 1 && CURPR->T <CURPR-> BASE + WORKSIZE) {
                    CURPR->STACKSIZE = CURPR->BASE + WORKSIZE - 1;
                } else {
                    CURPR->STACKSIZE = CURPR->B + il->S[CURPR->B + 6] - 1;
                }
                break;
            }
            // op 106 seqoff: Stop counting this process's time as sequential time.
            case 106: {
                TIMEINC(il, -1);
                CURPR->SEQON = false;
                break;
            }
            // op 107 seqon: Count this process's time as sequential time again.
            case 107: {
                TIMEINC(il, -1);
                CURPR->SEQON = true;
                break;
            }
            default:
                break;
        }
    }
}
