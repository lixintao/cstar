// op_process.cpp -- C* interpreter: processes: fork, forall, join, spinlocks, mpi and cuda start-up, program end.
//
// Opcodes 4, 5, 9, 31, 67, 69, 70, 74, 75, 76, 78, 79, 85, 101, 102, 104.
// See docs/opcodes.md for what each opcode does, and execute.cpp for the
// fetch-execute loop that calls this function through OPCODE_TABLE.
#include "exec_internal.h"

// Life of a process.
//   created   opcode 74 (forall) or 67 (fork): a new PROCESSDESCRIPTOR, WORKSIZE words of stack of
//             its own, the parent's DISPLAY (so it sees the parent's variables), and copies of the
//             forall indices or closure variables.  The value goes to S[BASE+k], the address of
//             the original variable to SLOCATION[BASE+k]; opcode 73 finds the copy by that address.
//             Every frame in the DISPLAY gets one more user (reference count, word 5 of its prefix).
//   starts    after COMMDELAY (DELAYED), on the processor on top of the stack
//   runs      in turn with the others: SLICE (scheduler.cpp)
//   ends      opcode 70 or 69: releases the frames that nobody uses any more, sends its end time to
//             the parent; TERMINATED processes are deleted by SLICE
namespace Cstar
{
    // Execute the instruction el.IR (one of the opcodes above) for process CURPR.
    void op_process(InterpLocal *il, ExLocal &el, PROCPNT &CURPR)
    {
        PROCPNT proc;
        PROCTAB *prtb;
        switch (el.IR.F) {
            // op 4 clrchnoseq: Start of a forall: no children yet (NUMCHILDREN = 0); the parent leaves sequential mode (SEQON = false).
            case 4: {
                CURPR->NUMCHILDREN = 0;
                CURPR->SEQON = false;
                break;
            }
            // op 5 waitall: End of a forall: block the parent until all its children have ended (opcode 70 wakes it); back to sequential mode.
            case 5: {  // waitall
                if (CURPR->NUMCHILDREN > 0) {
                    CURPR->STATE = PRD::STATE::BLOCKED;
                    il->PROCTAB[CURPR->PROCESSOR].RUNPROC = nullptr;
                }
                CURPR->SEQON = true;
                break;
            }
            // op 9 mpiinit: Create one process per processor for an MPI program.
            case 9: {
                if (CURPR->PID == 0) {
                    for (el.I = 1; el.I <= HIGHESTPROCESSOR; el.I++) {
                        proc = new PROCESSDESCRIPTOR();
                        proc->PC = 0;
                        proc->PID = il->NEXTID++;
                        if (il->NEXTID > PIDMAX) {
                            il->PS = InterpLocal::PS::PROCCHK;
                        }
                        proc->VIRTUALTIME = 0;
                        memcpy(proc->DISPLAY, CURPR->DISPLAY, sizeof(CURPR->DISPLAY));
                        il->enqActiveProc(new ACTIVEPROCESS(proc));
                        el.H1 = FINDFRAME(il, il->STKMAIN);
                        if (el.H1 > 0) {
                            proc->T = el.H1 + BTAB[2].VSIZE - 1;
                            proc->STACKSIZE = el.H1 + il->STKMAIN - 1;
                            proc->B = el.H1;
                            proc->BASE = el.H1;
                            for (el.J = el.H1; el.J <= el.H1 + il->STKMAIN - 1; el.J++) {
                                il->S[el.J] = 0;
                                il->SLOCATION[el.J] = el.I;
                                il->RS[el.J] = 0.0;
                            }
                            for (el.J = el.H1; el.J <= el.H1 + BASESIZE - 1; el.J++) {
                                il->STARTMEM[el.J] = -il->STARTMEM[el.J];
                            }
                            il->S[el.H1 + 1] = 0;
                            il->S[el.H1 + 2] = 0;
                            il->S[el.H1 + 3] = -1;
                            il->S[el.H1 + 4] = BTAB[1].LAST;
                            il->S[el.H1 + 5] = 1;
                            il->S[el.H1 + 6] = il->STKMAIN;
                            proc->DISPLAY[1] = el.H1;
                        }
                        proc->TIME = CURPR->TIME;
                        proc->STATE = PRD::STATE::READY;
                        proc->FORLEVEL = CURPR->FORLEVEL;
                        proc->READSTATUS = PRD::NONE;
                        proc->FORKCOUNT = 1;
                        proc->MAXFORKTIME = 0;
                        proc->JOINSEM = 0;
                        proc->PARENT = CURPR;
                        proc->PRIORITY = PRD::PRIORITY::LOW;
                        proc->ALTPROC = -1;
                        proc->SEQON = true;
                        proc->GROUPREP = false;
                        proc->PROCESSOR = el.I;
                        if (il->PROCTAB[el.I].STATUS == PROCTAB::STATUS::NEVERUSED) {
                            il->USEDPROCS++;
                        }
                        il->PROCTAB[el.I].STATUS = PROCTAB::STATUS::FULL;
                        il->PROCTAB[el.I].NUMPROC++;
                        el.J = 1;
                        while (proc->DISPLAY[el.J] != -1) {
                            il->S[proc->DISPLAY[el.J] + 5]++;
                            el.J++;
                        }
                        CURPR->FORKCOUNT += 1;
                    }
                    CURPR->PC = CURPR->PC + 3;
                }
                break;
            }
            // op 31 end: End of main: wait for forked children, then finish the run.
            case 31: { // main  end

                if (CURPR->FORKCOUNT > 1) {
                    CURPR->STATE = PRD::STATE::BLOCKED;
                    CURPR->PC = CURPR->PC - 1;
                    il->PROCTAB[CURPR->PROCESSOR].RUNPROC = nullptr;
                    CURPR->FORKCOUNT = CURPR->FORKCOUNT - 1;
                } else {
                    il->PS = InterpLocal::PS::FIN;
                    CURPR->STATE = PRD::STATE::TERMINATED;
                }
                break;
            }
            // op 67 fork: fork (p) statement: create a child process on processor [T] that starts at the next instruction; Y = 1 runs it at once on the parent's processor (the parent waits).
            case 67:
            // op 74 forall: Create the child process for the next group of forall indices on processor [T] (from 79); under it are the address of the index variable, the first index of the group, the last index and the group size.
            case 74: {
                il->NOSWITCH = false;
                TIMEINC(il, CREATETIME);
                proc = new PROCESSDESCRIPTOR();
                proc->PC = CURPR->PC + 1;
                proc->PID = il->NEXTID++;
                if (il->NEXTID > PIDMAX) {
                    il->PS = InterpLocal::PS::PROCCHK;
                }
                proc->VIRTUALTIME = 0;
                for (int i = 0; i <= LMAX; i++) {
                    proc->DISPLAY[i] = CURPR->DISPLAY[i];
                }
                proc->B = CURPR->B;
                il->enqActiveProc(new ACTIVEPROCESS(proc));
                proc->T = FINDFRAME(il, WORKSIZE) - 1;
                proc->STACKSIZE = proc->T + WORKSIZE;
                proc->BASE = proc->T + 1;
                proc->TIME = CURPR->TIME;
                if (el.IR.Y != 1) {
                    proc->WAKETIME = CURPR->TIME + COMMDELAY(il, CURPR->PROCESSOR, il->S[CURPR->T], 1);
                    if (proc->WAKETIME > proc->TIME) {
                        proc->STATE = PRD::STATE::DELAYED;
                    } else {
                        proc->STATE = PRD::STATE::READY;
                    }
                }
                proc->FORLEVEL = CURPR->FORLEVEL;
                proc->READSTATUS = PRD::READSTATUS::NONE;
                proc->FORKCOUNT = 1;
                proc->MAXFORKTIME = 0;
                proc->JOINSEM = 0;
                proc->PARENT = CURPR;
                proc->PRIORITY = PRD::PRIORITY::LOW;
                proc->ALTPROC = -1;
                proc->SEQON = true;
                proc->GROUPREP = false;
                proc->PROCESSOR = il->S[CURPR->T];
                if (proc->PROCESSOR > HIGHESTPROCESSOR || proc->PROCESSOR < 0) {
                    il->PS = InterpLocal::PS::CPUCHK;
                } else {
                    if (il->PROCTAB[proc->PROCESSOR].STATUS == PROCTAB::STATUS::NEVERUSED) {
                        il->USEDPROCS += 1;
                    }
                    il->PROCTAB[proc->PROCESSOR].STATUS = PROCTAB::STATUS::FULL;
                    il->PROCTAB[proc->PROCESSOR].NUMPROC += 1;
                }
                CURPR->T = CURPR->T - 1;
                if (proc->T > 0) {
                    el.J = 0;
                    while (proc->FORLEVEL > el.J) {
                        proc->T = proc->T + 1;
                        el.H1 = CURPR->BASE + el.J;
                        il->S[proc->T] = il->S[el.H1];
                        il->SLOCATION[proc->T] = il->SLOCATION[el.H1];
                        il->RS[proc->T] = il->RS[el.H1];
                        el.J = el.J + 1;
                    }
                    if (el.IR.F == 74) {
                        proc->FORLEVEL = proc->FORLEVEL + 1;
                        el.H1 = il->S[CURPR->T - 2];  // forall index value
                        el.H2 = il->S[CURPR->T - 1];  // upper forall limit
                        el.H3 = il->S[CURPR->T];  // group size, loop increment
                        el.H4 = il->S[CURPR->T - 3];  // forall index stack location
                        proc->T = proc->T + 1;
                        il->S[proc->T] = el.H1;
                        il->SLOCATION[proc->T] = el.H4;
                        il->RS[proc->T] = proc->PC;
                        proc->T = proc->T + 1;
                        if (el.H1 + el.H3 <= el.H2) {
                            il->S[proc->T] = el.H1 + el.H3 - 1;
                        } else {
                            il->S[proc->T] = el.H2;
                        }
                    }
                    else
                    {
                        if (el.IR.X > 0)
                        {   // implement the FORK closures
                            for (el.I = 0; el.I < el.IR.X; el.I += 1)
                            {
                                el.J = il->S[CURPR->T];      // closure parameter stack location
                                el.K = proc->BASE + el.I;    // stack frame prefix location
                                il->SLOCATION[el.K] = el.J;  // closure stack location to SLOCATION
                                il->S[el.K] = il->S[el.J];   // closure value to stack frame prefix
                                CURPR->T -= 1;               // stack location of next parameter
                            }
                            proc->FORLEVEL = el.IR.X;
                            proc->T += el.IR.X;
                        }
                    }
                }
                el.J = 1;
                while (proc->DISPLAY[el.J] != -1) {
                    il->S[proc->DISPLAY[el.J] + 5] += 1;
                    el.J = el.J + 1;
                }
                if (el.IR.Y == 1) {
                    proc->STATE = PRD::STATE::RUNNING;
                    CURPR->STATE = PRD::STATE::BLOCKED;
                    proc->TIME = CURPR->TIME;
                    proc->PRIORITY = PRD::PRIORITY::HIGH;
                    proc->ALTPROC = proc->PROCESSOR;
                    proc->PROCESSOR = CURPR->PROCESSOR;
                    il->PROCTAB[proc->PROCESSOR].RUNPROC = proc;
                    il->PROCTAB[proc->PROCESSOR].NUMPROC += 1;
                }
                if (el.IR.F == 74)
                {
                    if (CURPR->NUMCHILDREN == 0)
                        CURPR->MAXCHILDTIME = CURPR->TIME;
                    CURPR->NUMCHILDREN += 1;
                }
                else
                {
                    CURPR->FORKCOUNT += 1;
                }
                break;
            }
            // op 69 procend-fork: End of a forked process: release its frames, report its time to the parent (wakes a parent waiting in join) and terminate.
            case 69:
            // op 70 procend-forall: End of a forall child: as 69, and wake the parent (opcode 5) when it is the last child.
            case 70: {
                if (CURPR->FORKCOUNT > 1) {
                    CURPR->FORKCOUNT -= 1;
                    CURPR->STATE = PRD::STATE::BLOCKED;
                    il->PROCTAB[CURPR->PROCESSOR].RUNPROC = nullptr;
                    CURPR->PC = CURPR->PC - 1;
                }
                else {
                    for (int i = LMAX; i > 0; i--) {
                        el.J = CURPR->DISPLAY[i];
                        if (el.J != -1) {
                            il->S[el.J + 5] = il->S[el.J + 5] - 1;
                            if (il->S[el.J + 5] == 0) {
                                RELEASE(il, el.J, il->S[el.J + 6]);
                            }
                            else
                            {
                            }
                        }
                    }
                    if (!MPIMODE) {
                        RELEASE(il, CURPR->BASE, WORKSIZE);
                    }
                    if (MPIMODE && il->MPIINIT[CURPR->PROCESSOR] && !il->MPIFIN[CURPR->PROCESSOR]) {
                        il->PS = InterpLocal::PS::MPIFINCHK;
                    }
                    for (int i = 1; i <= OPCHMAX; i++) {
                        if (il->CHAN[i].READER == CURPR->PID) {
                            il->CHAN[i].READER = -1;
                        }
                    }
                    CURPR->SEQON = false;
                    TIMEINC(il, CREATETIME - 1);
                    el.H1 = COMMDELAY(il, CURPR->PROCESSOR, CURPR->PARENT->PROCESSOR, 1);
                    il->R1 = el.H1 + CURPR->TIME;
                    proc = CURPR->PARENT;
                    switch (el.IR.F) {
                        case 70: {
                            proc->NUMCHILDREN = proc->NUMCHILDREN - 1;
                            if (proc->MAXCHILDTIME < il->R1) {
                                proc->MAXCHILDTIME = il->R1;
                            }
                            if (proc->NUMCHILDREN == 0) {
                                proc->STATE = PRD::STATE::DELAYED;
                                proc->WAKETIME = proc->MAXCHILDTIME;
                            }
                            break;
                        }
                        case 69: {
                            proc->FORKCOUNT = proc->FORKCOUNT - 1;
                            if (proc->MAXFORKTIME < il->R1) {
                                proc->MAXFORKTIME = il->R1;
                            }
                            if (proc->JOINSEM == -1) {
                                if (il->R1 > proc->TIME) {
                                    proc->WAKETIME = il->R1;
                                    proc->STATE = PRD::STATE::DELAYED;
                                } else {
                                    proc->STATE = PRD::STATE::READY;
                                }
                            }
                            proc->JOINSEM = proc->JOINSEM + 1;
                            if (proc->FORKCOUNT == 0) {
                                if (proc->MAXFORKTIME > proc->TIME) {
                                    proc->WAKETIME = proc->MAXFORKTIME;
                                    proc->STATE = PRD::STATE::DELAYED;
                                } else {
                                    proc->STATE = PRD::STATE::READY;
                                }
                            }
                            break;
                        }
                    }
                    CURPR->STATE = PRD::STATE::TERMINATED;
                    prtb = &il->PROCTAB[CURPR->PROCESSOR];
                    prtb->NUMPROC -= 1;
                    prtb->RUNPROC = nullptr;
                    if (prtb->NUMPROC == 0) {
                        prtb->STATUS = PROCTAB::STATUS::EMPTY;
                    }
                }
                break;
            }
            // op 75 forgrp-test: forall loop test: if index [T-2] > limit [T-1], pop the loop values and jump to Y; checks that the group size [T] > 0.
            case 75: {
                // [T] = group size (GROUPING), also loop increment
                // [T-1] = upper forall limit
                // [T-2] = value of forall index
                // [T-3] = index stack location
                CURPR->FORINDEX = CURPR->T - 2;
                if (il->S[CURPR->T] <= 0) {
                    il->PS = InterpLocal::PS::GRPCHK;
                } else if (il->S[CURPR->T - 2] > il->S[CURPR->T - 1]) {
                    CURPR->T = CURPR->T - 4;
                    CURPR->PC = el.IR.Y;
                } else {
                    CURPR->PRIORITY = PRD::PRIORITY::HIGH;
                }
                break;
            }
            // op 76 forgrp-incr: forall loop step: index [T-2] += group size [T]; jump back to Y while index <= limit.
            case 76: {
                // [T] = group size (GROUPING), also loop increment
                // [T-1] = upper forall limit
                // [T-2] = value of forall index
                // [T-3] = index stack location
                // [T-2] += [T]
                // if [T-2] <= [T-1] jmp IR.Y
                // else pop 4 off stack, priority = LOW
                il->S[CURPR->T - 2] += il->S[CURPR->T];
                if (il->S[CURPR->T - 2] <= il->S[CURPR->T - 1]) {
                    CURPR->PC = el.IR.Y;
                } else {
                    CURPR->T = CURPR->T - 4;
                    CURPR->PRIORITY = PRD::PRIORITY::LOW;
                }
                break;
            }
            // op 78 wakepar: A forall child created to run on its parent's processor first (Y = number of parameter words) moves to its own processor and lets the parent continue creating children.
            case 78: {  // wakepar
                if (CURPR->GROUPREP) {
                    CURPR->ALTPROC = -1;
                } else {
                    CURPR->PARENT->STATE = PRD::STATE::RUNNING;
                    CURPR->PARENT->TIME = CURPR->TIME;
                    il->PROCTAB[CURPR->PROCESSOR].NUMPROC -= 1;
                    il->PROCTAB[CURPR->PROCESSOR].RUNPROC = CURPR->PARENT;
                    CURPR->WAKETIME = CURPR->TIME + COMMDELAY(il, CURPR->PROCESSOR, CURPR->ALTPROC, 1 + el.IR.Y);
                    if (CURPR->WAKETIME > CURPR->TIME) {
                        CURPR->STATE = PRD::STATE::DELAYED;
                    } else {
                        CURPR->STATE = PRD::STATE::READY;
                    }
                    CURPR->PROCESSOR = CURPR->ALTPROC;
                    CURPR->ALTPROC = -1;
                    CURPR->PRIORITY = PRD::PRIORITY::LOW;
                }
                break;
            }
            // op 79 findprctb: Push the processor for the next child process (findProcessor: the least loaded processor) for forall/fork without an "@" processor.
            case 79: {
                CURPR->T = CURPR->T + 1;
                if (CURPR->T > CURPR->STACKSIZE) {
                    il->PS = InterpLocal::PS::STKCHK;
                } else {
                    il->S[CURPR->T] = findProcessor(il->PROCTAB, il->USEDPROCS);
                }
                break;
            }
            // op 85 join: join statement: wait for one forked child to end (JOINSEM).
            case 85: {  // join?
                if (CURPR->JOINSEM > 0) {
                    CURPR->JOINSEM -= 1;
                } else {
                    CURPR->JOINSEM = -1;
                    CURPR->STATE = PRD::STATE::BLOCKED;
                    il->PROCTAB[CURPR->PROCESSOR].RUNPROC = nullptr;
                }
                break;
            }
            // op 101 lock[T]: Spinlock acquire on the lock at address [T] (shared memory only): if free, take it and pop; else spin (retry this instruction).
            case 101: {  // lock
                if (TOPOLOGY != SHAREDSY) {
                    il->PS = InterpLocal::PS::LOCKCHK;
                }
                if (il->NUMTRACE > 0) {
                    CHKVAR(il, il->S[CURPR->T]);
                }
                if (il->S[il->S[CURPR->T]] == 0) {
                    il->S[il->S[CURPR->T]] = 1;
                    CURPR->T = CURPR->T - 1;
                } else {
                    CURPR->STATE = PRD::STATE::SPINNING;
                    CURPR->PC = CURPR->PC - 1;
                }
                break;
            }
            // op 102 unlock[T]: Spinlock release of the lock at address [T]; pop.
            case 102: {  // unlock
                if (TOPOLOGY != SHAREDSY) {
                    il->PS = InterpLocal::PS::LOCKCHK;
                }
                if (il->NUMTRACE > 0) {
                    CHKVAR(il, il->S[CURPR->T]);
                }
                il->S[il->S[CURPR->T]] = 0;
                CURPR->T = CURPR->T - 1;
                break;
            }
            // op 104 ltincr-jmp: Sequential loop inside a forall group: if [T-1] < [T], increment [T-1] and jump to X.
            case 104: {
                // [T] = group size (GROUPING), also loop increment
                // [T-1] = upper forall limit
                // [T-2] = value of forall index
                // [T-3] = index stack location
                if (il->S[CURPR->T - 1] < il->S[CURPR->T]) {
                    il->S[CURPR->T - 1] += 1;
                    CURPR->PC = el.IR.X;
                    if (el.IR.Y == 1) {
                        CURPR->ALTPROC = CURPR->PARENT->PROCESSOR;
                        CURPR->GROUPREP = true;
                    }
                }
                break;
            }
            default:
                break;
        }
    }
}
