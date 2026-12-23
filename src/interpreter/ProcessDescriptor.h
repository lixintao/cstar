// ProcessDescriptor.h -- PROCESSDESCRIPTOR: the state of one process of the simulated program.
//
// Created by Dan Evans on 3/5/26.
#ifndef PROCESSDESCRIPTOR_H
#define PROCESSDESCRIPTOR_H
#include "cs_global.h"
#include "cs_compile.h"
#include <cstring>
#include "cs_interpret.h"
namespace Cstar
{
    // A process of the C* program (main, a forall child, a forked process, an MPI rank).
    // Its stack lives in the simulated memory S: frames start at B, the expression stack
    // top is T.  STATE: READY to run, RUNNING on its processor, BLOCKED (waiting for a
    // message, children or join), DELAYED (until WAKETIME), SPINNING on a lock, TERMINATED.
    struct PROCESSDESCRIPTOR
    {
        int T;  // process's stack top index
        int B = 0;  // base of the current call frame
        int PC = 0;  // process's program counter (index into ORDER type CODE array)
        int STACKSIZE;  // process's stack size
        int DISPLAY[LMAX + 1]; //  stack base array, starting at [2]
        PROCPNT PARENT;  // parent process, that started this process
        int NUMCHILDREN = 0;  // number of started and active child processes
        int BASE;  // base of the process's own work area (its forall index copies)
        int PID;   // process ID
        double MAXCHILDTIME = 0.0;  // latest end time of a forall child (the parent resumes then)
        double TIME;  // the process's simulated clock
        double VIRTUALTIME = 0.0;  // time it has used
        double MAXFORKTIME = 0.0;  // latest end time of a forked child
        double WAKETIME = 0.0;  // DELAYED until this time
        int FORLEVEL = 0;  // number of enclosing forall indices copied into its work area
        int FORINDEX = 0;  // address of its innermost forall index
        int PROCESSOR;  // processor number (index in PROCTAB array)
        int ALTPROC = -1;  // allocated processor (when running on processor 0)
        int FORKCOUNT = 0;  // 1 + forked children still running
        int JOINSEM = 0;  // ended children not yet joined (-1: waiting in join)
        enum STATE {READY, RUNNING, BLOCKED, DELAYED, TERMINATED, SPINNING} STATE = READY;
        enum READSTATUS {NONE, ATCHANNEL, HASTICKET} READSTATUS = NONE;
        enum PRIORITY {LOW, HIGH} PRIORITY = LOW;
        bool SEQON = true;  // its time counts as sequential time
        bool GROUPREP = false;  // a forall child running first on its parent's processor (see opcode 78)
        // A blank descriptor: every field zero (the creator fills in what it needs).
        // This deliberately overrides the member initializers above: the creators set
        // ALTPROC, SEQON etc. themselves.
        PROCESSDESCRIPTOR() { std::memset(static_cast<void *>(this), 0, sizeof(*this)); }
        // A descriptor for a new child process of parent (see ProcessDescriptor.cpp).
        PROCESSDESCRIPTOR(PROCPNT parent, Cstar::InterpLocal *il, int proc, int processor);
        ~PROCESSDESCRIPTOR() = default;
    };
}
#endif // PROCESSDESCRIPTOR_H
