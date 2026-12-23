// scheduler.cpp -- the C* process scheduler and the simulated clock.
//
// SLICE chooses the next process to run on the simulated parallel computer; TIMEINC
// advances a process's simulated time; COMMDELAY (with MOVE, RMOVE and SCHEDULE)
// computes when a message arrives over the interconnection network, including link
// congestion; findProcessor picks the processor for a new process.
#include "exec_internal.h"

// Simulated time.  There is one global CLOCK, and each process and processor has its own time.
// A process may execute instructions while its TIME is behind CLOCK.  When every running process
// has caught up, SLICE has walked once around the circular list and advances CLOCK by TIMESTEP
// (10 units).  So at any moment all processors are within about 10 units of each other, although
// the host computer runs one instruction at a time.  Each instruction costs 1 unit (TIMEINC in
// EXECUTE) plus what its opcode adds.  Parallel time = main's TIME at the end; sequential time =
// SEQTIME, the sum over all processes while SEQON; speedup = their quotient.
namespace Cstar
{
    // COMMDELAY helper: append to PATH the processors passed when moving from coordinate lSRC to
    // DES along one dimension of a line or mesh; STEP is the distance between two neighbours in
    // processor numbers (1 along a row, TOPDIM along a column).
    void MOVE(CommdelayLocal *cl, int lSRC, int DES, int STEP) {
        int DIREC, I;
        if (lSRC < DES) {
            DIREC = 1;
        }
        else {
            DIREC = -1;
        }
        for (I = 1; I <= abs(lSRC - DES); I++) {
            cl->PATHLEN = cl->PATHLEN + 1;
            cl->PATH[cl->PATHLEN] = cl->PATH[cl->PATHLEN - 1] + DIREC * STEP;
        }
    }
    // COMMDELAY helper: as MOVE on a ring or torus dimension, going the shorter way round.
    void RMOVE(CommdelayLocal *cl, int lSRC, int DES, int STEP) {
        int DIREC, I, DIST;
        DIST = abs(lSRC - DES);
        if (lSRC < DES) {
            DIREC = 1;
        }
        else {
            DIREC = -1;
        }
        if (TOPDIM < 2 * DIST) {
            DIREC = -DIREC;
            DIST = TOPDIM - DIST;
        }
        for (I = 1; I <= DIST; I++) {
            cl->PATHLEN = cl->PATHLEN + 1;
            lSRC = lSRC + DIREC;
            if (lSRC == TOPDIM) {
                lSRC = 0;
                cl->PATH[cl->PATHLEN] = cl->PATH[cl->PATHLEN - 1] - STEP * (TOPDIM - 1);
            }
            else if (lSRC == -1) {
                lSRC = TOPDIM - 1;
                cl->PATH[cl->PATHLEN] = cl->PATH[cl->PATHLEN - 1] + STEP * (TOPDIM - 1);
            }
            else {
                cl->PATH[cl->PATHLEN] = cl->PATH[cl->PATHLEN - 1] + DIREC * STEP;
            }
        }
    }
    // Congestion model: send one packet along PATH, reserving one time slot on each link; a busy
    // link delays the packet to its next free slot.  ARRIVAL is the time slot when the packet
    // arrives.
    void SCHEDULE(CommdelayLocal *cl, double &ARRIVAL) {
        BUSYPNT CURPNT;
        BUSYPNT PREV;
        BUSYPNT ITEM;
        int I, PROCNUM;
        bool DONE;
        for (I = 1; I <= cl->PATHLEN; I++) {
            ARRIVAL = ARRIVAL + 2;
            PROCNUM = cl->PATH[I];
            CURPNT = cl->il->PROCTAB[PROCNUM].BUSYLIST;
            PREV = nullptr;
            DONE = false;
            do {
                if (CURPNT == nullptr) {
                    DONE = true;
                    ITEM = (BUSYPNT)std::calloc(1, sizeof(struct BUSYTYPE));
                    ITEM->FIRST = ARRIVAL;
                    ITEM->LAST = ARRIVAL;
                    ITEM->NEXT = nullptr;
                    if (PREV == nullptr) {
                        cl->il->PROCTAB[PROCNUM].BUSYLIST = ITEM;
                    }
                    else {
                        PREV->NEXT = ITEM;
                    }
                }
                else {
                    if (ARRIVAL < CURPNT->FIRST - 1) {
                        DONE = true;
                        ITEM = (BUSYPNT)std::calloc(1, sizeof(struct BUSYTYPE));
                        ITEM->FIRST = ARRIVAL;
                        ITEM->LAST = ARRIVAL;
                        ITEM->NEXT = CURPNT;
                        if (PREV != nullptr) {
                            PREV->NEXT = ITEM;
                        }
                        else {
                            cl->il->PROCTAB[PROCNUM].BUSYLIST = ITEM;
                        }
                    }
                    else if (ARRIVAL == CURPNT->FIRST - 1) {
                        DONE = true;
                        CURPNT->FIRST = CURPNT->FIRST - 1;
                    }
                    else if (ARRIVAL <= CURPNT->LAST + 1) {
                        DONE = true;
                        CURPNT->LAST = CURPNT->LAST + 1;
                        ARRIVAL = CURPNT->LAST;
                        PREV = CURPNT;
                        CURPNT = CURPNT->NEXT;
                        if (CURPNT != nullptr) {
                            if (CURPNT->FIRST == ARRIVAL + 1) {
                                PREV->LAST = CURPNT->LAST;
                                PREV->NEXT = CURPNT->NEXT;
                                std::free(CURPNT);
                            }
                        }
                    }
                    if (!DONE) {
                        BUSYPNT BEFORE = PREV;   // the interval before the one passed now
                        PREV = CURPNT;
                        CURPNT = CURPNT->NEXT;
                        if (PREV->LAST < cl->PASTINTERVAL) {
                            // an interval in the past: unlink it and free it.
                            if (BEFORE == nullptr)
                                cl->il->PROCTAB[PROCNUM].BUSYLIST = CURPNT;
                            else
                                BEFORE->NEXT = CURPNT;
                            std::free(PREV);
                            PREV = BEFORE;
                        }
                    }
                }
            } while (!DONE);
        }
    }
    // The time for a message of LEN words to travel from processor SOURCE to DEST.  Without
    // congestion: (hops + (packets - 1) / 2) * TOPDELAY, where a packet is 3 words and hops is the
    // distance in the topology.  With CONGESTION on, each packet is routed hop by hop (SCHEDULE)
    // and waits for busy links.  Shared memory: 0.
    int COMMDELAY(InterpLocal *il, int SOURCE, int DEST, int LEN) {

        struct CommdelayLocal cl;
        int rtn = 0;
        memset(&cl, 0, sizeof(cl));
        cl.PATH = (int *)calloc(HIGHESTPROCESSOR + 1, sizeof(int));
        cl.il = il;
        cl.NUMPACK = LEN / 3;
        if (LEN % 3 != 0) {
            cl.NUMPACK = cl.NUMPACK + 1;
        }
        if ((!il->CONGESTION) || (TOPOLOGY == SHAREDSY)) {
            switch (TOPOLOGY) {
                case SHAREDSY:
                    rtn = 0;
                    break;
                case FULLCONNSY:
                    cl.DIST = 1;
                    break;
                case HYPERCUBESY:
                    cl.T1 = SOURCE;
                    cl.T2 = DEST;
                    cl.DIST = 0;
                    while (cl.T1 + cl.T2 > 0) {
                        if (cl.T1 % 2 != cl.T2 % 2) {
                            cl.DIST = cl.DIST + 1;
                        }
                        cl.T1 = cl.T1 / 2;
                        cl.T2 = cl.T2 / 2;
                    }
                    break;
                case LINESY:
                    cl.DIST = abs(SOURCE - DEST);
                    break;
                case MESH2SY:
                    cl.T1 = TOPDIM;
                    cl.T2 = std::abs(SOURCE / cl.T1 - DEST / cl.T1);
                    cl.T3 = std::abs(SOURCE % cl.T1 - DEST % cl.T1);
                    cl.DIST = (cl.T2 + cl.T3);
                    break;
                case MESH3SY:
                    cl.T2 = TOPDIM;
                    cl.T1 = TOPDIM * cl.T2;
                    cl.T3 = SOURCE % cl.T1;
                    cl.T4 = DEST % cl.T1;
                    cl.DIST = abs(cl.T3 / cl.T2 - cl.T4 / cl.T2) +
                           abs(cl.T3 % cl.T2 - cl.T4 % cl.T2) +
                           abs(SOURCE / cl.T1 - DEST / cl.T1);
                    break;
                case RINGSY:
                    cl.T1 = abs(SOURCE - DEST);
                    cl.T2 = TOPDIM - cl.T1;
                    if (cl.T1 < cl.T2) {
                        cl.DIST = cl.T1;
                    }
                    else {
                        cl.DIST = cl.T2;
                    }
                    break;
                case TORUSSY:
                    cl.T1 = TOPDIM;
                    cl.T3 = abs(SOURCE / cl.T1 - DEST / cl.T1);
                    if (cl.T3 > cl.T1 / 2) {
                        cl.T3 = cl.T1 - cl.T3;
                    }
                    cl.T4 = abs(SOURCE % cl.T1 - DEST % cl.T1);
                    if (cl.T4 > cl.T1 / 2) {
                        cl.T4 = cl.T1 - cl.T4;
                    }
                    cl.DIST = (cl.T3 + cl.T4);
                    break;
                default:
                    break;
            }
            if (TOPOLOGY != SHAREDSY) {
                rtn = (int)std::round((cl.DIST + (cl.NUMPACK - 1) / 2.0) * il->TOPDELAY);
            }
        }
        else {
            cl.PATH[0] = SOURCE;
            cl.PATHLEN = 0;
            switch (TOPOLOGY) {
                case FULLCONNSY:
                    cl.PATH[1] = DEST;
                    cl.PATHLEN = 1;
                    break;
                case HYPERCUBESY:
                    cl.T1 = 1;
                    cl.T2 = SOURCE;
                    for (cl.I = 1; cl.I <= TOPDIM; cl.I++) {
                        cl.T3 = DEST / cl.T1 % 2;
                        cl.T4 = SOURCE / cl.T1 % 2;
                        if (cl.T3 != cl.T4) {
                            if (cl.T3 == 1) {
                                cl.T2 = cl.T2 + cl.T1;
                            }
                            else {
                                cl.T2 = cl.T2 - cl.T1;
                            }
                            cl.PATHLEN = cl.PATHLEN + 1;
                            cl.PATH[cl.PATHLEN] = cl.T2;
                        }
                        cl.T1 = cl.T1 * 2;
                    }
                    break;
                case LINESY:
                    MOVE(&cl, SOURCE, DEST, 1);
                    break;
                case MESH2SY:
                    MOVE(&cl, SOURCE % TOPDIM, DEST % TOPDIM, 1);
                    MOVE(&cl, SOURCE / TOPDIM, DEST / TOPDIM, TOPDIM);
                    break;
                case MESH3SY:
                    cl.T1 = TOPDIM * TOPDIM;
                    MOVE(&cl, SOURCE % TOPDIM, DEST % TOPDIM, 1);
                    MOVE(&cl, SOURCE / TOPDIM % TOPDIM,
                         DEST / TOPDIM % TOPDIM, TOPDIM);
                    MOVE(&cl, SOURCE / cl.T1, DEST / cl.T1, TOPDIM * TOPDIM);
                    break;
                case RINGSY:
                    RMOVE(&cl, SOURCE, DEST, 1);
                    break;
                case TORUSSY:
                    RMOVE(&cl, SOURCE % TOPDIM, DEST % TOPDIM, 1);
                    RMOVE(&cl, SOURCE / TOPDIM, DEST / TOPDIM, TOPDIM);
                    break;
                default:
                    break;
            }
            if (il->TOPDELAY != 0) {
                cl.PASTINTERVAL = (float)((il->CLOCK - 2 * TIMESTEP) / (il->TOPDELAY / 2.0));
                cl.NOWINTERVAL = (float)(il->CURPR->TIME / (il->TOPDELAY / 2.0) + 0.5);
                for (cl.I = 1; cl.I <= cl.NUMPACK; cl.I++) {
                    cl.FINALINTERVAL = cl.NOWINTERVAL;
                    SCHEDULE(&cl, cl.FINALINTERVAL);
                }
                rtn = (int)std::round((cl.FINALINTERVAL - cl.NOWINTERVAL) * (il->TOPDELAY / 2.0));
            }
            else {
                rtn = 0;
            }
        }
        if ((SOURCE > HIGHESTPROCESSOR) || (DEST > HIGHESTPROCESSOR)) {
            il->PS = InterpLocal::PS::CPUCHK;
        }
        free(cl.PATH);
        return rtn;
    }
    // Charge UNITS time units to the running process: its clock and its processor's clocks advance
    // by UNITS times the processor speed.  While the program is sequential (SEQON) the time also
    // counts as sequential time.
    void TIMEINC(InterpLocal *il, int UNITS) {
        float STEP;
        PROCTAB *ptab;
        PRD *proc;
        if (il->GPURUN)   // GPU threads are timed by the GPU model (cuda.cpp)
            return;
        proc = il->CURPR;
        ptab = &il->PROCTAB[proc->PROCESSOR];
        STEP = ptab->SPEED * (float)UNITS;
        proc->TIME += STEP;
        ptab->VIRTIME += STEP;
        ptab->BRKTIME += STEP;
        ptab->PROTIME += STEP;
        proc->VIRTUALTIME += STEP;
        if (proc->SEQON) {
            il->SEQTIME += STEP;
        }
    }
    // The number of processes in the active list.
    int ACTIVECOUNT(InterpLocal *il) {
        // number of processes in the circular active-process list
        int n = 0;
        ACTPNT ap = il->ACPHEAD;
        do {
            n = n + 1;
            ap = ap->NEXT;
        } while (ap != il->ACPHEAD);
        return n;
    }
    // The scheduler: walk the circular list of active processes and pick the next one to execute
    // an instruction.  The global CLOCK advances by TIMESTEP each round, and a process runs only
    // while its own time is behind CLOCK, so all processors advance together in simulated time.  A
    // processor runs one process at a time; others on it wait (or preempt after SWITCHLIMIT).
    // Terminated processes are removed; if no process can ever run again the program is
    // deadlocked.
    void SLICE(InterpLocal *il) {
        bool DONE, DEADLOCK;
        ACTPNT PREV;
        int COUNT, REMOVED;
        PROCTAB *ptab;
        PRD *proc;
        PREV = il->ACPCUR;
        il->ACPCUR = il->ACPCUR->NEXT;
        DONE = false;
        COUNT = 0;
        REMOVED = 0;  // terminated processes unlinked during this scan
        DEADLOCK = true;
        do {
            COUNT = COUNT + 1;
            if (il->ACPCUR == il->ACPHEAD) {
                il->CLOCK += TIMESTEP;
            }
            proc = il->ACPCUR->PDES;
            if (proc->STATE == PRD::STATE::DELAYED) {
                if (proc->WAKETIME < il->CLOCK) {
                    proc->STATE = PRD::STATE::READY;
                    if (proc->WAKETIME > proc->TIME) {
                        proc->TIME = proc->WAKETIME;
                    }
                }
                else {
                    proc->TIME = il->CLOCK;
                    DEADLOCK = false;
                }
            }
            if (proc->STATE == PRD::STATE::RUNNING) {
                DEADLOCK = false;
                if (proc->TIME < il->CLOCK) {
                    DONE = true;
                    il->CURPR = proc;
                }
            }
            else if (proc->STATE == PRD::STATE::READY) {
                DEADLOCK = false;  // maybe bug, maybe C++ problem yet to be corrected
                ptab = &il->PROCTAB[proc->PROCESSOR];
                if (ptab->RUNPROC == nullptr) {
                    il->CURPR = proc;
                    DONE = true;
                    ptab->STARTTIME = ptab->VIRTIME;
                    proc->STATE = PRD::STATE::RUNNING;
                    ptab->RUNPROC = il->CURPR;
                }
                else if ((ptab->VIRTIME >= ptab->STARTTIME + SWITCHLIMIT) &&
                         (ptab->RUNPROC->PRIORITY <= proc->PRIORITY)) {
                    il->CURPR = proc;
                    DONE = true;
                    ptab->STARTTIME = ptab->VIRTIME;
                    ptab->RUNPROC->STATE = PRD::STATE::READY;
                    TIMEINC(il, SWITCHTIME);
                    proc->STATE = PRD::STATE::RUNNING;
                    ptab->RUNPROC = il->CURPR;
                }
                else {
                    proc->TIME = il->CLOCK;
                }
            }
            else if (proc->STATE == PRD::STATE::BLOCKED) {
                proc->TIME = il->CLOCK;
            }
            if (proc->STATE == PRD::STATE::SPINNING) {
                if (il->S[il->S[proc->T]] == 0) {
                    DEADLOCK = false;
                    if (proc->TIME < il->CLOCK) {
                        DONE = true;
                        il->CURPR = proc;
                        proc->STATE = PRD::STATE::RUNNING;
                    }
                }
                else {
                    proc->TIME = il->CLOCK;
                }
            }
            if (proc->STATE == PRD::STATE::TERMINATED) {
                PREV->NEXT = il->ACPCUR->NEXT;
                if (il->ACPHEAD == il->ACPCUR) {
                    il->ACPHEAD = il->ACPCUR->NEXT;
                }
                if (il->ACPTAIL == il->ACPCUR) {
                    il->ACPTAIL = PREV;
                }
                delete proc;
                delete il->ACPCUR;
                il->ACPCUR = PREV->NEXT;
                REMOVED = REMOVED + 1;
            }
            else if (!DONE) {
                PREV = il->ACPCUR;
                il->ACPCUR = il->ACPCUR->NEXT;
            }
        // Deadlock may be declared only after every process in the active list has been
        // examined. Counting processors (HIGHESTPROCESSOR) is not enough: with main plus one
        // process on every processor there is one more process than processors, and a
        // runnable process was skipped (false "All Processes are Blocked").
        } while (!DONE && !((COUNT > HIGHESTPROCESSOR) && DEADLOCK &&
                            (COUNT >= ACTIVECOUNT(il) + REMOVED)));
        if (DEADLOCK) {
            std::cout << "    DEADLOCK:  All Processes are Blocked" << std::endl;
            std::cout << "For Further Information Type STATUS Command" << std::endl;
            fprintf(STDOUT, "Simulated time of the deadlock: %.0f\n", il->CLOCK);
            il->PS = InterpLocal::PS::DEAD;
            dumpDeadlock(il);
        }
    }
    // The processor for a new process: an empty one if possible, else one never used, else the
    // least loaded.
    int findProcessor(PROCTAB *proctab, int &used)
    {
        // after case 79: find processor instruction
        int I, J, H1, H2, rtn;
        bool B1;
        PROCTAB *prtb;
        I = -1;
        J = -1;
        B1 = false;
        H1 = MAXINT;
        H2 = -1;
        do
        {
            I += 1;
            prtb = &proctab[I];
            switch (prtb->STATUS)
            {
                case PROCTAB::STATUS::EMPTY:
                    B1 = true;
                    break;
                case PROCTAB::STATUS::NEVERUSED:
                    if (J == -1)
                        J = I;
                    break;
                case PROCTAB::STATUS::FULL:
                    if (prtb->NUMPROC < H1)
                    {
                        H2 = I;
                        H1 = prtb->NUMPROC;
                    }
                    break;
                case PROCTAB::STATUS::RESERVED:
                    if (prtb->NUMPROC + 1 < H1)  // +1 fixed dde
                    {
                        H2 = I;
                        H1 = prtb->NUMPROC + 1;
                    }
                    break;
            }
        } while (!B1 && I != HIGHESTPROCESSOR);
        if (B1)
        {
            rtn = I;
        }
        else if (J > -1)
        {
            rtn = J;
            used += 1;
        }
        else
            rtn = H2;
        proctab[rtn].STATUS = PROCTAB::STATUS::RESERVED;
        return rtn;
    }
// EXECUTE
}
