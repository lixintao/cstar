// op_arith.cpp -- C* interpreter: arithmetic, comparison and logical operators.
//
// Opcodes 15, 35, 36, 45, 46, 47, 48, 49, 50, 52, 53, 57, 58, 59, 88, 114, 116, 117.
// See docs/opcodes.md for what each opcode does, and execute.cpp for the
// fetch-execute loop that calls this function through OPCODE_TABLE.
#include "exec_internal.h"

// Pattern of a binary operation: T is decremented, then the operands are [T] and [T+1] and the
// result replaces [T].  ISREAL makes both operands floats if one of them is.  Overflow: |int| >
// NMAX halts with INTCHK, a float beyond about 10^292 with OVRCHK.
namespace Cstar
{
    // Execute the instruction el.IR (one of the opcodes above) for process CURPR.
    void op_arith(InterpLocal *il, ExLocal &el, PROCPNT &CURPR)
    {
        switch (el.IR.F) {
            // op 15 addint: Integer add: [T-1] = [T-1] + [T], pop.
            case 15: {  // add
                CURPR->T--;
                il->S[CURPR->T] = il->S[CURPR->T] + il->S[CURPR->T + 1];
                break;
            }
            // op 35 not: Logical not of [T].
            case 35:  // not
                il->S[CURPR->T] = BTOI(!(ITOB(il->S[CURPR->T])));
                break;
            // op 36 negate: Negate [T] (int or float).
            case 36: {  // negate
                if (il->S[CURPR->T] == RTAG) {
                    il->RS[CURPR->T] = -il->RS[CURPR->T];
                } else {
                    il->S[CURPR->T] = -il->S[CURPR->T];
                }
                break;
            }
            // op 45 cmpeq: [T-1] = ([T-1] == [T]), pop.
            case 45: {  // pop and compare EQ
                CURPR->T = CURPR->T-1;
                if (ISREAL(il)) {
                    il->S[CURPR->T] = BTOI(il->RS[CURPR->T] == il->RS[CURPR->T+1]);
                } else {
                    il->S[CURPR->T] = BTOI(il->S[CURPR->T] == il->S[CURPR->T+1]);
                }
                break;
            }
            // op 46 cmpne: [T-1] = ([T-1] != [T]), pop.
            case 46: {  // pop and compare NE
                CURPR->T = CURPR->T-1;
                if (ISREAL(il)) {
                    il->S[CURPR->T] = BTOI(il->RS[CURPR->T] != il->RS[CURPR->T+1]);
                } else {
                    il->S[CURPR->T] = BTOI(il->S[CURPR->T] != il->S[CURPR->T+1]);
                }
                break;
            }
            // op 47 cmplt: [T-1] = ([T-1] < [T]), pop.
            case 47: { // pop, then compare top op top+1, replace top with comparison result
                //  pop and compare LT
                CURPR->T = CURPR->T-1;
                if (ISREAL(il)) {
                    il->S[CURPR->T] = BTOI(il->RS[CURPR->T] < il->RS[CURPR->T+1]);
                } else {
                    il->S[CURPR->T] = BTOI(il->S[CURPR->T] < il->S[CURPR->T+1]);
                }
                break;
            }
            // op 48 cmple: [T-1] = ([T-1] <= [T]), pop.
            case 48: {  // pop and compare LE
                CURPR->T = CURPR->T-1;
                if (ISREAL(il)) {
                    il->S[CURPR->T] = BTOI(il->RS[CURPR->T] <= il->RS[CURPR->T+1]);
                } else {
                    il->S[CURPR->T] = BTOI(il->S[CURPR->T] <= il->S[CURPR->T+1]);
                }
                break;
            }
            // op 49 cmpgt: [T-1] = ([T-1] > [T]), pop.
            case 49: {  // pop and compare GT
                CURPR->T = CURPR->T-1;
                if (ISREAL(il)) {
                    il->S[CURPR->T] = BTOI(il->RS[CURPR->T] > il->RS[CURPR->T+1]);
                } else {
                    il->S[CURPR->T] = BTOI(il->S[CURPR->T] > il->S[CURPR->T+1]);
                }
                break;
            }
            // op 50 cmpge: [T-1] = ([T-1] >= [T]), pop.
            case 50: {  // pop and compare GE
                CURPR->T = CURPR->T-1;
                if (ISREAL(il)) {
                    il->S[CURPR->T] = BTOI(il->RS[CURPR->T] >= il->RS[CURPR->T+1]);
                } else {
                    il->S[CURPR->T] = BTOI(il->S[CURPR->T] >= il->S[CURPR->T+1]);
                }
                break;
            }
            // op 52 add: [T-1] = [T-1] + [T], pop; checks integer and float overflow.
            case 52: {  // plus
                CURPR->T = CURPR->T-1;
                if (ISREAL(il)) {
                    il->RS[CURPR->T] = il->RS[CURPR->T] + il->RS[CURPR->T+1];
                    if (il->RS[CURPR->T] != 0) {
                        el.RH1 = log(fabs(il->RS[CURPR->T])) / el.log10;
                        if ((el.RH1 >= 292.5) || (el.RH1 <= -292.5)) {
                            il->PS = InterpLocal::PS::OVRCHK;
                        }
                    }
                } else {
                    il->S[CURPR->T] = il->S[CURPR->T] + il->S[CURPR->T+1];
                    if (abs(il->S[CURPR->T]) > NMAX) {
                        il->PS = InterpLocal::PS::INTCHK;
                    }
                }
                break;
            }
            // op 53 sub: [T-1] = [T-1] - [T], pop.
            case 53: {  // minus
                CURPR->T = CURPR->T-1;
                if (ISREAL(il)) {
                    il->RS[CURPR->T] = il->RS[CURPR->T] - il->RS[CURPR->T+1];
                    if (il->RS[CURPR->T] != 0) {
                        el.RH1 = log(fabs(il->RS[CURPR->T]))/el.log10;
                        if ((el.RH1 >= 292.5) || (el.RH1 <= -292.5)) {
                            il->PS = InterpLocal::PS::OVRCHK;
                        }
                    }
                } else {
                    il->S[CURPR->T] = il->S[CURPR->T] - il->S[CURPR->T+1];
                    if (abs(il->S[CURPR->T]) > NMAX) {
                        il->PS = InterpLocal::PS::INTCHK;
                    }
                }
                break;
            }
            // op 57 times: [T-1] = [T-1] * [T], pop.
            case 57: {  // times
                CURPR->T = CURPR->T-1;
                if (ISREAL(il)) {
                    il->RS[CURPR->T] = il->RS[CURPR->T] * il->RS[CURPR->T+1];
                    if (il->RS[CURPR->T] != 0) {
                        el.RH1 = log(fabs(il->RS[CURPR->T]))/el.log10;
                        if ((el.RH1 >= 292.5) || (el.RH1 <= -292.5)) {
                            il->PS = InterpLocal::PS::OVRCHK;
                        }
                    }
                } else {
                    il->S[CURPR->T] = il->S[CURPR->T] * il->S[CURPR->T+1];
                    if (abs(il->S[CURPR->T]) > NMAX) {
                        il->PS = InterpLocal::PS::INTCHK;
                    }
                }
                break;
            }
            // op 58 intdiv: Integer division [T-1] / [T], pop; halts on division by zero.
            case 58: {  // int div
                CURPR->T = CURPR->T-1;
                if (il->S[CURPR->T+1] == 0) {
                    il->PS = InterpLocal::PS::DIVCHK;
                } else {
                    il->S[CURPR->T] = il->S[CURPR->T] / il->S[CURPR->T+1];
                }
                break;
            }
            // op 59 intmod: Integer remainder [T-1] % [T], pop.
            case 59: {  // int mod
                CURPR->T = CURPR->T-1;
                if (il->S[CURPR->T+1] == 0) {
                    il->PS = InterpLocal::PS::DIVCHK;
                } else {
                    il->S[CURPR->T] = il->S[CURPR->T] % il->S[CURPR->T+1];
                }
                break;
            }
            // op 88 realdiv: Float division [T-1] / [T] (converts ints), pop.
            case 88: {
                CURPR->T = CURPR->T - 1;
                if (il->S[CURPR->T] != RTAG) {
                    il->RS[CURPR->T] = il->S[CURPR->T];
                    il->S[CURPR->T] = RTAG;
                }
                if (il->S[CURPR->T + 1] != RTAG) {
                    il->RS[CURPR->T + 1] = il->S[CURPR->T + 1];
                    il->S[CURPR->T + 1] = RTAG;
                }
                if (il->RS[CURPR->T + 1] == 0) {
                    il->PS = InterpLocal::PS::DIVCHK;
                } else {
                    il->RS[CURPR->T] = il->RS[CURPR->T] / il->RS[CURPR->T + 1];
                    if (il->RS[CURPR->T] != 0) {
                        el.RH1 = log(fabs(il->RS[CURPR->T])) / el.log10;
                        if (el.RH1 >= 292.5 || el.RH1 <= -292.5) {
                            il->PS = InterpLocal::PS::OVRCHK;
                        }
                    }
                }
                break;
            }
            // op 114 boolcast: (bool) cast: any nonzero [T] becomes 1.
            case 114: {  // (boolean) cast: any nonzero value becomes 1
                if (il->S[CURPR->T] != 0) {
                    il->S[CURPR->T] = 1;
                }
                break;
            }
            // C short-circuit evaluation.  The left operand is on the stack top.  If it decides the result
            // (false for &&, true for ||) it stays there as the result and control jumps past the right
            // operand to Y; otherwise it is popped and the right operand, evaluated next, is the result.
            // op 116 andjump: Short-circuit &&: if [T] is false, leave 0 and jump to Y (skip the right operand); else pop and evaluate the right operand.
            case 116:  // andjump
            // op 117 orjump: Short-circuit ||: if [T] is true, leave 1 and jump to Y; else pop.
            case 117: {  // orjump
                bool LEFT = (il->S[CURPR->T] != 0);
                if (LEFT == (el.IR.F == 117)) {
                    il->S[CURPR->T] = LEFT ? 1 : 0;
                    CURPR->PC = el.IR.Y;
                } else {
                    CURPR->T--;
                }
                break;
            }

            default:
                break;
        }
    }
}
