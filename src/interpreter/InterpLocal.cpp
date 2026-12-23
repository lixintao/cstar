// InterpLocal.cpp -- Helpers of InterpLocal (cs_interpret.h): the active-process list and the
// stack set-up for CUDA kernel parameters.
//
// Created by Dan Evans on 3/23/26.
#include "cs_global.h"
#include "cs_compile.h"
#include "cs_interpret.h"

namespace Cstar
{
    ACTIVEPROCESS::ACTIVEPROCESS(PROCESSDESCRIPTOR *proc)
    {
        PDES = proc;
        NEXT = nullptr;
    }
    void InterpLocal::enqActiveProc(ACTIVEPROCESS *active)
    {
        active->NEXT = ACPTAIL->NEXT;
        ACPTAIL->NEXT = active;
        ACPTAIL = active;
    }
}
