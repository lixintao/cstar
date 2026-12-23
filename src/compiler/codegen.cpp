// codegen.cpp -- C* compiler: code emission.
//
// The compiler generates code for a stack machine.  EMIT, EMIT1 and EMIT2 append one
// instruction (an ORDER: opcode F and operands X, Y) to the CODE array at LC.  The
// opcodes are listed in docs/opcodes.md; the interpreter executes them in op_*.cpp.
#include "compiler_internal.h"

namespace Cstar
{
    static bool code_list = false;   // set to true when debugging the compiler: list each instruction as it is emitted
    // Append the instruction FCT 0,0 to CODE at LC and advance LC (FATAL when CODE is full).
    void EMIT(int FCT)
    {
        if (LC == CMAX)
        {
            FATAL(6);
        } else
        {
            CODE[LC].F = FCT;
            CODE[LC].X = 0;
            CODE[LC].Y = 0;
            if (code_list)
                dumpInst(LC);
            LC++;
        }
    }
    // Append the instruction (FCT, 0, lB): one operand, in Y.
    void EMIT1(int FCT, int lB)
    {
        if (LC == CMAX)
        {
            FATAL(6);
        } else
        {
            CODE[LC].F = FCT;
            CODE[LC].Y = lB;
            CODE[LC].X = 0;
            if (code_list)
                dumpInst(LC);
            LC++;
        }
    }
    // Append the instruction (FCT, lA, lB): operands X = lA and Y = lB.
    void EMIT2(int FCT, int lA, int lB)
    {
        if (LC == CMAX)
        {
            FATAL(6);
        } else
        {
            CODE[LC].F = FCT;
            CODE[LC].X = lA;
            CODE[LC].Y = lB;
            if (code_list)
                dumpInst(LC);
            LC++;
        }
    }
}
