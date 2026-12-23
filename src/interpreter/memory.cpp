// memory.cpp -- C* interpreter: allocation of simulated memory.
//
// The memory of the simulated computer is the array il->S (with RS for float
// values, SLOCATION for the processor that owns each word, and STARTMEM marking
// the first word of each allocated block).  FINDFRAME allocates a block of
// words (a stack frame, a message buffer, a malloc block) from the free list
// il->STHEAD and RELEASE returns it; FIND allocates a channel (stream).
#include "interp_internal.h"

namespace Cstar
{
    // Release the block of simulated memory that starts at ADDR (from malloc, calloc or
    // new).  ADDR 0 (a null pointer) is ignored.  Returns false, releasing nothing, when
    // ADDR is not the first word of an allocated block: STARTMEM[a] holds the first word
    // of the block that contains word a, so the block is the run of words whose STARTMEM
    // is ADDR.
    bool FREEBLOCK(InterpLocal *il, int ADDR)
    {
        int LEN;
        if (ADDR == 0)
            return true;
        if (ADDR < 0 || ADDR >= STMAX || il->STARTMEM[ADDR] != ADDR ||
            il->STARTMEM[ADDR] == il->STARTMEM[ADDR - 1] || il->STARTMEM[ADDR - 1] < 0)
            return false;
        LEN = 1;
        while (il->STARTMEM[ADDR + LEN] == ADDR)
            LEN = LEN + 1;
        RELEASE(il, ADDR, LEN);
        return true;
    }

    // Allocate a free stream (channel) number.
    int FIND(InterpLocal *il)
    {
        int I = 1;
        while (il->CHAN[I].HEAD != -1 && I < OPCHMAX)
        {
            I++;
        }
        if (I == OPCHMAX)
        {
            il->PS = InterpLocal::PS::CHANCHK;
        }
        il->CHAN[I].HEAD = 0;
        il->CHAN[I].WAIT = nullptr;
        il->CHAN[I].SEM = 0;
        il->CHAN[I].READTIME = 0;
        il->CHAN[I].MOVED = false;
        il->CHAN[I].READER = -1;
        return I;
    }
    // Allocate LENGTH consecutive words of simulated memory (first fit from the free list STHEAD);
    // marks STARTMEM so the block can be released.  Returns the first address, or -1 when memory
    // is full.
    int FINDFRAME(InterpLocal *il, int LENGTH)
    {
        // a frame is an unused chunk of stack parallels, S, RS, SLOCATION, STARTMEM
        // of the passed LENGTH
        // the BLOCKR chain is managed by this code
        BLKPNT PREV = nullptr, REF = il->STHEAD;
        int I, STARTLOC = -1;
        int rtn = -1;
        bool FOUND = false;
        while (!FOUND && REF != nullptr)
        {
            if (REF->SIZE >= LENGTH)
            {
                FOUND = true;
                rtn = REF->START;
                STARTLOC = REF->START;
                REF->START = REF->START + LENGTH;
                REF->SIZE = REF->SIZE - LENGTH;
                if (REF->SIZE == 0)
                {
                    // the block is used up: unlink its node and free it
                    if (REF == il->STHEAD)
                        il->STHEAD = REF->NEXT;
                    else
                        PREV->NEXT = REF->NEXT;   // PREV has been set if REF moved beyond STHEAD
                    free(REF);
                    REF = nullptr;
                }
            } else
            {
                PREV = REF;
                REF = REF->NEXT;
            }
        }
        if (!FOUND)
        {
            il->PS = InterpLocal::PS::STORCHK;
            rtn = -1;
        }
        else
        {
            for (I = STARTLOC; I <= STARTLOC + LENGTH - 1; I += 1)
            {
                il->STARTMEM[I] = STARTLOC;
            }
        }
        return rtn;
    }
    // Return LENGTH words at BASE to the free list, merging neighbouring free blocks.
    void RELEASE(InterpLocal *il, int BASE, int LENGTH)
    {
        STYPE *smp;
        smp = il->STARTMEM;
        for (int I = BASE; I < BASE + LENGTH; I++)
        {
            if (abs(smp[I]) != BASE)
                fprintf(STDOUT, "STARTMEM inconsistency at %d length %d val %d\n", BASE, LENGTH, smp[I]);
        }
        for (int I = BASE; I < BASE + LENGTH; I++)
        {
            smp[I] = 0;
        }
        BLKPNT NEWREF;
        BLKPNT PREV = nullptr;
        BLKPNT REF = il->STHEAD;
        bool LOCATED = false;
        while (!LOCATED && REF != nullptr)
        {
            if (BASE <= REF->START)
            {
                LOCATED = true;
            } else
            {
                PREV = REF;
                REF = REF->NEXT;
            }
        }
        NEWREF = (BLKPNT) malloc(sizeof(BLOCKR));
        NEWREF->START = BASE;
        NEWREF->SIZE = LENGTH;
        NEWREF->NEXT = REF;
        if (REF == il->STHEAD)
        {
            il->STHEAD = NEWREF;
        } else
        {
            if (PREV->START + PREV->SIZE != BASE)
            {
                PREV->NEXT = NEWREF;
            } else
            {
                PREV->SIZE = PREV->SIZE + LENGTH;
                free(NEWREF);
                NEWREF = PREV;
            }
        }
        if (REF != nullptr)
        {
            if (NEWREF->START + NEWREF->SIZE == REF->START)
            {
                NEWREF->SIZE = NEWREF->SIZE + REF->SIZE;
                NEWREF->NEXT = REF->NEXT;
                free(REF);
            }
        }
    }

}
