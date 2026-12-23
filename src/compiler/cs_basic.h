// cs_basic.h -- BasicLocal: the state of one expression being compiled (expressions.cpp).
//
// Created by Dan Evans on 1/17/24.

#ifndef CSTAR_CS_BASIC_H
#define CSTAR_CS_BASIC_H
#include "cs_block.h"
#include "cs_compile.h"
namespace Cstar
{
    typedef struct BasicLocal
    {
        ITEM Y;          // the right operand of a binary operator
        SYMBOL OP;       // the operator
        int F;           // set by FACTOR when it compiles a variable, used by the assignments as
                         // operand Y of the store: 0 = the variable was addressed directly
                         // (opcode 0), so the store checks that it is local; 1 = through an
                         // address held in a parameter, which may point to another processor
        BlockLocal *bl;  // the block that contains the expression
    } BasicLocal;
}
#endif //CSTAR_CS_BASIC_H
