// cs_interpret.h -- The simulator's data: memory, processors, processes, streams, MPI state,
// commands and options (InterpLocal).
//
// Created by Dan Evans on 1/1/24.

#ifndef CSTAR_CS_INTERPRET_H
#define CSTAR_CS_INTERPRET_H
#include <fstream>
#include <iostream>
#include <vector>
#include <string>
#include <set>
#include "cs_defines.h"
#define NAMELEN 20
#define CHANTIME 3  // time units to put a message into or take it from a stream
#define SWITCHLIMIT 50  // time a process may run before another process on its processor may take over
#define TIMESTEP 10  // the global CLOCK advances by this much per scheduler round
#define CHARL 0
#define CHARH 127
#define MPINODETIME 10
#define MAXDIM 10  // most dimensions of an MPI Cartesian communicator
#define CARTSTART 200  // communicator code of the first Cartesian communicator
#define CARTMAX 100
#define BRKMAX 10  // most breakpoints
#define VARMAX 10  // most traced variables
#define COMMAX 30

namespace Cstar
{
    typedef char VARTYP[NAMELEN + 1];
    typedef struct BLOCKR *BLKPNT;
    typedef struct ACTIVEPROCESS *ACTPNT;
    typedef struct PROCESSDESCRIPTOR *PROCPNT;  // from interpret
    typedef struct BUSYTYPE *BUSYPNT;
    // A free block of simulated memory: words START..START+SIZE-1 (memory.cpp).
    typedef struct BLOCKR {
        int START;  // range 0..STMAX
        int SIZE;   // range 0..STMAX
        BLKPNT NEXT;  // next free block (sorted by START)
    } BLOCKR;
    struct ACTIVEPROCESS;
    // An entry of the circular list of processes that the scheduler (SLICE) visits.
    struct ACTIVEPROCESS {
        PROCPNT PDES;  // the process
        ACTPNT NEXT;  // next in the circular active list
        ACTIVEPROCESS() : PDES(nullptr), NEXT(nullptr) {}
        ACTIVEPROCESS(PROCESSDESCRIPTOR *proc);
    };
    // An interval of time slots during which a network link is busy (CONGESTION model).
    typedef struct BUSYTYPE {
        double FIRST;  // first busy time slot
        double LAST;  // last busy time slot of this interval
        BUSYPNT NEXT;
    } BUSYTYPE;
    typedef int STYPE;
    typedef double RSTYPE;
    typedef int BUFINTTYPE;
    typedef double BUFREALTYPE;
    typedef enum COMTYP
    {
        RUNP, CONT, EXIT2, BREAKP, CLEAR, STEP, PSTATUS, WRVAR, TRACE,
        HELP, UTIL, PTIME, DISPLAYP, ALARM, WRCODE, STACK, CONGEST, PROFILE,
        ERRC, LIST, RESETP, SHORT, VIEW, CDELAY, VARY, OPENF, CLOSEF,
        INPUTF, OUTPUTF, MPI, VERSION
    } COMTYP;
    // One simulated processor: its clocks, the process it runs, its speed.
    typedef struct PROCTAB {
        double VIRTIME;  // simulated time this processor has been busy
        double BRKTIME;  // busy time since the last breakpoint
        double PROTIME;  // busy time in the current profile interval
        double STARTTIME;  // VIRTIME when RUNPROC started its turn
        BUSYPNT BUSYLIST;  // time slots when the outgoing link is busy (CONGESTION)
        PROCPNT RUNPROC;  // the process running on it, or nullptr
        float SPEED;  // time units per instruction unit (VARIATION)
        int NUMPROC;  // processes placed on it
        enum STATUS {NEVERUSED, EMPTY, RESERVED, FULL} STATUS;

    } PROCTAB;
    // The whole state of the simulated computer and of the simulator shell: memory (S, RS,
    // SLOCATION, STARTMEM), processors (PROCTAB), processes (ACPHEAD list, CURPR), streams
    // (CHAN and the message cells VALUE/RVALUE/DATE/LINK), MPI state, breakpoints, traces
    // and options.  One instance, InterpretLocal, is passed to the interpreter functions as il.
    // PS is the run status: RUN while running, FIN at the normal end, DEAD on deadlock, and
    // one ...CHK value per run-time error (see PRINTSTATS for the messages).
    struct InterpLocal
    {
        PROCPNT CURPR;  // the process executing now

        enum PS
        {
            RUN, FIN, DIVCHK, INXCHK, STKCHK, LINCHK, LNGCHK, REDCHK, DEAD,
            CHRCHK, STORCHK, GRPCHK, REFCHK, LOCKCHK, MPICNTCHK, MPIGRPCHK,
            MPIINITCHK, MPIFINCHK, MPIPARCHK, FUNCCHK, MPITYPECHK, INTCHK,
            CASCHK, CHANCHK, BUFCHK, PROCCHK, CPUCHK, BREAK, REMCHK, CARTOVR,
            STRCHK, USERSTOP, DATACHK, OVRCHK, CUDACHK
        } PS;  // from interpret

        int LNCNT, CHRCNT;
        int FLD[4 + 1];
        STYPE *S, *SLOCATION;  // memory words; SLOCATION[a] = processor owning word a (-1: any)
        STYPE *STARTMEM;  // STARTMEM[a] = first word of the block holding a (<= 0: free)
        RSTYPE *RS;  // float value of word a when S[a] == RTAG
        PROCPNT MAINPROC;  // the process running main
        ::Cstar::PROCTAB *PROCTAB;  // (qualified: the member reuses the type's name) one entry per processor 0..HIGHESTPROCESSOR
        int CNUM, H1;
        int J, K, PNT, FREE;  // FREE: first free message buffer cell
        // A stream (channel).  Its messages are cells of VALUE/RVALUE/DATE linked through LINK,
        // in order of arrival time DATE; a receive takes the head once DATE <= the reader's time.
        struct Channel {
            int HEAD;  // first buffered message (cell index); -1: stream unused
            int SEM;  // number of messages in the stream
            ACTPNT WAIT;  // processes waiting to receive
            double READTIME;  // when the stream can next deliver a message
            bool MOVED;  // its reader processor was set by a move statement
            int READER;  // PID of the process that reads it (-1: none yet)
        } CHAN[OPCHMAX+1];
        BUFINTTYPE *VALUE, *LINK, *SENDER;  // SENDER: PID of the process that sent the buffered message
        BUFREALTYPE *DATE, *RVALUE;  // message cells: arrival time, float value
        double SEQTIME;  // time spent in sequential parts (for speedup)
        BLKPNT STHEAD;  // free list of memory blocks (FINDFRAME/RELEASE)
        ACTPNT ACPHEAD, ACPTAIL, ACPCUR, PTEMP, RTEMP;  // circular list of active processes; ACPCUR = scheduler position
        bool NOSWITCH;  // true: keep running CURPR (atomic sequence)
        double CLOCK;  // global simulated time (see SLICE)
        int TOPDELAY;  // time for one message hop (CDELAY command)
        int COUTWIDTH;
        int COUTPREC;
        char LISTDEFNAME[FILMAX + 1];
        char INPUTFNAME[FILMAX + 1];
        char OUTPUTFNAME[FILMAX + 1];
        char LISTFNAME[FILMAX + 1];
        bool *MPIINIT, *MPIFIN;  // per processor: MPI_Init / MPI_Finalize called
        int MPICODE;
        int MPISEM;
        double MPITIME;
        int MPITYPE;
        int MPICNT;
        int MPIROOT;
        int MPIOP;
        int MPICOMM;
        int *MPIPNT;
        int *MPIRES;
        int MPICART[CARTMAX+1][MAXDIM+1];  // Cartesian communicators: [c][0] = dims (-1 unused), [c][i] = size
        bool MPIPER[CARTMAX+1][MAXDIM+1];  // periodic dimensions
        char PROMPT[10 + 1];
        int MAXSTEPS;
        int INX;
        int BRKTAB[BRKMAX + 1];
        int BRKLINE[BRKMAX + 1];
        int REF, ADR;
        TYPES TYP;
        OBJECTS OBJ;
        int NUMBRK;  // range 0..BRKMAX
        bool RESTART;
        bool INITFLAG;
        bool TEMP, ERR;
        int VAL, LAST, FIRST;
        int STARTLOC, BLINE, ENDLOC;
        PROCPNT STEPROC;
        double STEPTIME, VIRSTEPTIME;
        double OLDTIME, OLDSEQTIME;
        int USEDPROCS;  // processors used so far in this run
        VARTYP VARNAME;
        int NUMTRACE;
        struct {
            VARTYP NAME;
            int MEMLOC;  // range -1..STMAX
        } TRCTAB[VARMAX + 1];
        bool PROFILEON;
        float USAGE;
        double SPEED;
        int PROLINECNT, FIRSTPROC, LASTPROC;
        double PROSTEP, PROTIME;
        bool ALARMON, ALARMENABLED;
        double ALARMTIME;
        double R1, R2;
        bool CONGESTION;  // model link contention (CONGESTION command)
        bool VARIATION;  // processors have random speeds (VARIATION command)
        bool GPURUN;  // a CUDA kernel is running (cuda.cpp); host time does not advance
        PROCPNT CURPNT;
        int NEXTID;
        int STKMAIN;
        int LEVEL;  // range 1..LMAX
        ALFA COMTAB[COMMAX+1];
        ALFA ABBREVTAB[COMMAX+1];
        COMTYP COMJMP[COMMAX+1];
        COMTYP COMMLABEL;
        int LINECNT;
        void enqActiveProc(ACTIVEPROCESS *active);
    };

}
#endif //CSTAR_CS_INTERPRET_H
