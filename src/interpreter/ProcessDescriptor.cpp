// ProcessDescriptor.cpp -- Creating a child process descriptor with its own stack frame.
//
// Created by Dan Evans on 3/5/26.
#include <cstring>
#include "ProcessDescriptor.h"
namespace Cstar
{
    extern int FINDFRAME(InterpLocal *il, int LENGTH);
    PROCESSDESCRIPTOR::PROCESSDESCRIPTOR(PROCPNT parent, Cstar::InterpLocal *il, int proc, int processor)
    {
        PID = proc;
        memcpy(DISPLAY, parent->DISPLAY, sizeof(DISPLAY));
        T = FINDFRAME(il, WORKSIZE) - 1;
        if (T > 0) {
            STACKSIZE = T + WORKSIZE;
            BASE = ++T;
            B = parent->B;
        }
        TIME = parent->TIME;
        FORLEVEL = parent->FORLEVEL;
        FORKCOUNT = 1;
        PARENT = parent;
        PROCESSOR = processor;
    }
}

