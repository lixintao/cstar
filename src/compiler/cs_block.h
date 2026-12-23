// cs_block.h -- BlockLocal: the state of one block (function body) being compiled: its level,
// frame offset DX, and the follow symbols for error recovery.
//
// Created by Dan Evans on 1/17/24.

#ifndef CSTAR_CS_BLOCK_H
#define CSTAR_CS_BLOCK_H
namespace Cstar
{
    typedef struct BlockLocal
    {
        // the parameters of BLOCK
        SYMSET FSYS;         // symbols that may follow the block (error recovery)
        bool ISFUN;          // the function returns a value (ends with opcode 33, else 32)
        int LEVEL;           // nesting level: 1 the program, 2 a function, 3... inner { } blocks
        int PRT;             // TAB index of the function
        // the state while the block is compiled
        int DX;              // offset of the next variable in the frame (starts at BASESIZE)
        int RDX;             // offset of the next field while a struct is compiled
        INDEX RLAST;         // last field entered of that struct (chained through TAB[].LINK)
        int PRB;             // BTAB index of the block
        int PCNT;            // number of parameters
        int X, V;            // scratch: TAB index of the identifier that starts a statement
        int FLEVEL;          // number of forall statements around the current one
        bool CREATEFLAG;     // the next CALL is the body of a forall/fork: emit opcode 78
        bool UNDEFMSGFLAG;   // false: LOC does not report an undeclared name (a lookahead)
    } BlockLocal;
}
#endif //CSTAR_CS_BLOCK_H
