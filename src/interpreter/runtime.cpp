// runtime.cpp -- C* interpreter: starting and ending a run of the program.
//
// INITINTERP sets the simulator options once; INITIALIZE prepares memory, the
// processor table (INITPROCTAB) and the main process before each RUN;
// PRINTSTATS reports how the run ended (normal end, halt, deadlock) with the
// sequential and parallel execution times and the speedup, and REPORTUNREAD
// lists streams that still hold messages.  Small helpers: ITOB, BTOI, NUM,
// RANDGEN, GETLNUM.
#include "interp_internal.h"

namespace Cstar
{
    // Set the simulator options to their defaults once, when the system starts.
    void INITINTERP(InterpLocal *il) {
        il->INITFLAG = false;
        il->PROFILEON = false;
        il->ALARMON = false;
        il->ALARMENABLED = false;
        il->CONGESTION = false;
        il->VARIATION = false;
        il->TOPDELAY = COMMLINKTIME;
        for (int I = 1; I <= BRKMAX; I++) {
            il->BRKTAB[I] = -1;
            il->BRKLINE[I] = -1;
        }
        il->NUMBRK = 0;
        il->NUMTRACE = 0;
        for (int I = 1; I <= VARMAX; I++) {
            il->TRCTAB[I].MEMLOC = -1;
        }
        strcpy(il->LISTDEFNAME, "LISTFILE.TXT");
        strcpy(il->LISTFNAME, il->LISTDEFNAME);
        LISTDEF = true;
        INPUTFILE = false;
        OUTPUTFILE = false;
        il->INPUTFNAME[0] = '\0';
        il->OUTPUTFNAME[0] = '\0';
        INPUTOPEN = false;
        OUTPUTOPEN = false;
        MUSTRUN = false;
    }
    // Create the processor table: one entry per processor of the ARCHITECTURE.
    void INITPROCTAB(InterpLocal *il)
    {
        PROCTAB *ptb;
        il->PROCTAB = (PROCTAB *)calloc(HIGHESTPROCESSOR + 1, sizeof(PROCTAB));
        ptb = il->PROCTAB;
        if (il->VARIATION)
        {
            for (int I = 0; I <= HIGHESTPROCESSOR; ++I, ++ptb)  // init all PROCTAB elements
            {
                ptb->SPEED = (float)(RANDGEN() + 0.001);
            }
        }
        else
        {
            for (int I = 0; I <= HIGHESTPROCESSOR; ++I, ++ptb)  // init all PROCTAB elements
            {
                ptb->SPEED = 1.0f;;
            }
        }
    }
    // Release the processor table and the run-time tables of the previous run.
    void FREEPROCTAB(InterpLocal *il)
    {
        if (il->PROCTAB != nullptr)
        {
            if (TOPOLOGY != SHAREDSY)
            {
                for (int I = 0; I <= HIGHESTPROCESSOR; I += 1)
                {
                    BUSYPNT TCP = il->PROCTAB[I].BUSYLIST;
                    while (TCP != nullptr)
                    {
                        BUSYPNT SCP = TCP;
                        TCP = TCP->NEXT;
                        free(SCP);
                    }
                }
            }
            free(il->PROCTAB);
            il->PROCTAB = nullptr;
        }
        if (MPIMODE && il->MPIINIT != nullptr)
        {
            free(il->MPIINIT);
            free(il->MPIFIN);
            free(il->MPIPNT);
            free(il->MPIRES);
            il->MPIINIT = nullptr;
            il->MPIFIN = nullptr;
            il->MPIPNT = nullptr;
            il->MPIRES = nullptr;
        }
    }
    // Prepare a RUN: clear the memory and streams, create the processor table and the main process
    // (and one process per processor in MPI mode), reset the clocks.
    void INITIALIZE(InterpLocal *il)
    {   int *ip;
        if (il->INITFLAG)
        {
            il->PTEMP = il->ACPHEAD;
            do
            {
                delete il->PTEMP->PDES;
                il->RTEMP = il->PTEMP;
                il->PTEMP = il->PTEMP->NEXT;
                delete il->RTEMP;
            } while (il->PTEMP != il->ACPHEAD);
            BLKPNT TBP = il->STHEAD;
            while (TBP != nullptr)
            {
                BLKPNT SBP = TBP;
                TBP = TBP->NEXT;
                free(SBP);
            }
        }
        // Read the seed first: INITPROCTAB draws the processor speeds from it.
        if (il->VARIATION)
        {
            std::cout << "Random Number Seed for Variation: ";
            std::cin >> XR;
            XR = XR + 52379.0;
        }
        INITPROCTAB(il);
        ip = il->LINK;
        for (int I = 1; I <= BUFMAX - 1; I++)
        {
            ip[I] = I + 1;
        }
        il->FREE = 1;
        il->LINK[BUFMAX] = 0;
        for (int I = 0; I <= OPCHMAX; I++)
        {
            il->CHAN[I].HEAD = -1;
        }
        il->STHEAD = (BLKPNT) calloc(1, sizeof(BLOCKR));
        il->STKMAIN = BTAB[2].VSIZE + WORKSIZE;  // WORKSIZE=30
        // first STKMAIN elements of S, RS, SLOCATION, STARTMEN, initialized
        for (int I = 0; I <= il->STKMAIN - 1; I++)
        {
            il->S[I] = 0;
            il->SLOCATION[I] = 0;
            il->STARTMEM[I] = 1;
            il->RS[I] = 0.0;
        }
        // first BLOCKR (il->STKHEAD) saves first free stack index, free size of stack, next BLOCKR (null)
        il->STHEAD->START = il->STKMAIN;
        il->STHEAD->SIZE = STMAX - il->STKMAIN;
        il->STHEAD->NEXT = nullptr;
        il->NOSWITCH = false;
        il->S[1] = 0;
        il->S[2] = 0;
        il->S[3] = -1;
        il->S[4] = BTAB[1].LAST;  // first invalid stack bottom index
        il->S[5] = 1;
        il->S[6] = il->STKMAIN;   // first stack beyond reserved WORKSIZE
        for (int I = 0; I <= BASESIZE - 1; I++)  // BASESIZE is 8, STARTMEM 8 elements negated
        {
            il->STARTMEM[I] = -1;
        }
        il->FLD[1] = 20;
        il->FLD[2] = 4;
        il->FLD[3] = 5;
        il->FLD[4] = 1;
        il->SEQTIME = 0;
        GPURESET(il);
        il->PROLINECNT = 0;
        il->CLOCK = 0;
        il->ACPHEAD = new ACTIVEPROCESS();
        il->MAINPROC = new PROCESSDESCRIPTOR();
        il->ACPHEAD->PDES = il->MAINPROC;
        il->ACPHEAD->NEXT = il->ACPHEAD;
        il->ACPTAIL = il->ACPHEAD;
        il->ACPCUR = il->ACPHEAD;
        il->MAINPROC->BASE = 0;
        il->MAINPROC->B = 0;
        il->MAINPROC->DISPLAY[0] = -2; // unused, 1-origin
        il->MAINPROC->DISPLAY[1] = 0;
        for (int I = 2; I <= LMAX; I++)
        {
            il->MAINPROC->DISPLAY[I] = -1;
        }
        il->MAINPROC->T = BTAB[2].VSIZE - 1;  // last in prefix for initial increment
        il->MAINPROC->PC = 0;
        il->MAINPROC->TIME = 0;
        il->MAINPROC->VIRTUALTIME = 0;
        il->MAINPROC->STATE = PROCESSDESCRIPTOR::RUNNING;
        il->MAINPROC->STACKSIZE = il->STKMAIN - 2;
        il->MAINPROC->FORLEVEL = 0;
        il->MAINPROC->PROCESSOR = 0;
        il->MAINPROC->ALTPROC = -1;
        il->MAINPROC->PID = 0;
        il->MAINPROC->READSTATUS = PROCESSDESCRIPTOR::READSTATUS::NONE;
        il->MAINPROC->FORKCOUNT = 1;
        il->MAINPROC->MAXFORKTIME = 0;
        il->MAINPROC->JOINSEM = 0;
        il->MAINPROC->PRIORITY = PROCESSDESCRIPTOR::PRIORITY::LOW;
        il->MAINPROC->SEQON = true;
        il->PROCTAB[0].STATUS = PROCTAB::STATUS::FULL;
        il->PROCTAB[0].RUNPROC = il->MAINPROC;
        il->PROCTAB[0].NUMPROC = 1;
        il->CURPR = il->MAINPROC;
        il->USEDPROCS = 1;
        il->NEXTID = 1;
        il->PS = InterpLocal::PS::RUN;
        il->LNCNT = 0;
        il->CHRCNT = 0;
        il->COUTWIDTH = -1;
        il->COUTPREC = -1;
        il->INITFLAG = true;
        il->OLDSEQTIME = 0;
        il->OLDTIME = 0;
        MUSTRUN = false;
        if (il->ALARMON)
        {
            il->ALARMENABLED = true;
        }
        if (MPIMODE)
        {
            il->MPIINIT = (bool *)malloc( (HIGHESTPROCESSOR + 1) * sizeof(bool));
            il->MPIFIN  = (bool *)malloc((HIGHESTPROCESSOR + 1) * sizeof(bool));
            il->MPIPNT  = (int *) malloc((HIGHESTPROCESSOR + 1) * sizeof(int));
            il->MPIRES  = (int *) malloc((HIGHESTPROCESSOR + 1) * sizeof(int));
            for (int I = 0; I <= HIGHESTPROCESSOR; I += 1)
            {
                il->MPIINIT[I] = false;
                il->MPIFIN[I] = false;
                il->MPIPNT[I] = -1;
            }
            il->MPICODE = -1;
            il->MPITIME = 0;
            il->MPISEM = 0;
            il->MPIROOT = -1;
            il->MPITYPE = 0;
            il->MPICNT = 0;
            il->MPIOP = 0;
            for (int I = 1; I <= CARTMAX; I++)
            {
                il->MPICART[I][0] = -1;
            }
        }
    }
    // At the end of a run: report how it ended and the sequential time, parallel time, speedup,
    // processors used and processes created.
    void PRINTSTATS(InterpLocal *il)
    {
        std::cout << std::endl;
        if (il->PS != InterpLocal::PS::FIN && il->PS != InterpLocal::PS::DEAD)
        {
            std::cout << "*** HALT AT " << GETLNUM(il->CURPR->PC - 1) << " IN PROCESS " << il->CURPR->PID << " BECAUSE OF ";
            switch (il->PS)
            {
                case InterpLocal::PS::DIVCHK:
                    std::cout << "DIVISION BY 0" << std::endl;
                    break;
                case InterpLocal::PS::INXCHK:
                    std::cout << "INVALID INDEX" << std::endl;
                    break;
                case InterpLocal::PS::STKCHK:
                    std::cout << "STACK OVERFLOW DURING EXPRESSION EVALUATION" << std::endl;
                    break;
                case InterpLocal::PS::INTCHK:
                    std::cout << "INTEGER VALUE TOO LARGE" << std::endl;
                    break;
                case InterpLocal::PS::LINCHK:
                    std::cout << "TOO MUCH OUTPUT" << std::endl;
                    break;
                case InterpLocal::PS::LNGCHK:
                    std::cout << "LINE TOO LONG" << std::endl;
                    break;
                case InterpLocal::PS::REDCHK:
                    std::cout << "READING PAST END OF FILE" << std::endl;
                    break;
                case InterpLocal::PS::DATACHK:
                    std::cout << "IMPROPER DATA DURING READ" << std::endl;
                    break;
                case InterpLocal::PS::CHANCHK:
                    std::cout << "TOO MANY STREAMS OPEN" << std::endl;
                    break;
                case InterpLocal::PS::BUFCHK:
                    std::cout << "STREAM BUFFER OVERFLOW" << std::endl;
                    break;
                case InterpLocal::PS::PROCCHK:
                    std::cout << "TOO MANY PROCESSES" << std::endl;
                    break;
                case InterpLocal::PS::CPUCHK:
                    std::cout << "INVALID PROCESSOR NUMBER" << std::endl;
                    break;
                case InterpLocal::PS::REFCHK:
                    std::cout << "POINTER ERROR" << std::endl;
                    break;
                case InterpLocal::PS::CASCHK:
                    std::cout << "UNDEFINED CASE" << std::endl;
                    break;
                case InterpLocal::PS::CHRCHK:
                    std::cout << "INVALID CHARACTER" << std::endl;
                    break;
                case InterpLocal::PS::STORCHK:
                    std::cout << "STORAGE OVERFLOW" << std::endl;
                    break;
                case InterpLocal::PS::GRPCHK:
                    std::cout << "ILLEGAL GROUP SIZE" << std::endl;
                    break;
                case InterpLocal::PS::REMCHK:
                    std::cout << "REFERENCE TO A NONLOCAL VARIABLE" << std::endl;
                    break;
                case InterpLocal::PS::LOCKCHK:
                    std::cout << "USE OF SPINLOCK IN MULTICOMPUTER" << std::endl;
                    break;
                case InterpLocal::PS::MPIINITCHK:
                    std::cout << "FAILURE TO CALL MPI_Init()" << std::endl;
                    break;
                case InterpLocal::PS::MPIFINCHK:
                    std::cout << "FAILURE TO CALL MPI_Finalize()" << std::endl;
                    break;
                case InterpLocal::PS::MPIPARCHK:
                    std::cout << "INVALID VALUE OF MPI FUNCTION PARAMETER" << std::endl;
                    break;
                case InterpLocal::PS::MPITYPECHK:
                    std::cout << "TYPE MISMATCH IN MPI FUNCTION CALL" << std::endl;
                    break;
                case InterpLocal::PS::MPICNTCHK:
                    std::cout << "TOO MANY VALUES IN THE MESSAGE" << std::endl;
                    break;
                case InterpLocal::PS::MPIGRPCHK:
                    std::cout << "MISMATCH IN MPI GROUP COMMUNICATION CALLS" << std::endl;
                    break;
                case InterpLocal::PS::FUNCCHK:
                    std::cout << "FUNCTION NOT FULLY DEFINED" << std::endl;
                    break;
                case InterpLocal::PS::CARTOVR:
                    std::cout << "TOO MANY CARTESIAN TOPOLOGY" << std::endl;
                    break;
                case InterpLocal::PS::STRCHK:
                    std::cout << "INVALID STRING" << std::endl;
                    break;
                case InterpLocal::PS::USERSTOP:
                    std::cout << "PROGRAM REQUESTED ABNORMAL TERMINATION" << std::endl;
                    break;
                case InterpLocal::PS::OVRCHK:
                    std::cout << "FLOATING POINT OVERFLOW" << std::endl;
                    break;
                case InterpLocal::PS::CUDACHK:
                    std::cout << "CUDA ERROR" << std::endl;
                    break;
                default:
                    break;
            }
            std::cout << std::endl;
        }
        if (!OUTPUTFILE)
        {
            fprintf(STDOUT, "SEQUENTIAL EXECUTION TIME: %lld\n", (long long)il->SEQTIME);
            fprintf(STDOUT, "PARALLEL EXECUTION TIME: %lld\n", (long long)il->MAINPROC->TIME);
            if (il->MAINPROC->TIME != 0)
            {
                il->SPEED = il->SEQTIME / il->MAINPROC->TIME;
                fprintf(STDOUT, "SPEEDUP:  %6.2f\n", il->SPEED);
            }
            fprintf(STDOUT, "NUMBER OF PROCESSORS USED: %d\n", il->USEDPROCS);
            fprintf(STDOUT, "NUMBER OF PROCESSES CREATED: %d\n", il->NEXTID);
            il->H1= 0;
            il->PTEMP = il->ACPHEAD;
            if (il->PTEMP != nullptr)
                do
                {
                    il->H1 += il->PTEMP->PDES->JOINSEM;
                    il->PTEMP = il->PTEMP->NEXT;
                }
                while (il->PTEMP != il->ACPHEAD);
            if (!MPIMODE && il->H1 > 0)
            {
                fprintf(STDOUT, "%d PROCESS%s NOT JOINED\n", il->H1,
                        (il->H1 > 1) ? "ES" : "");
            }
            REPORTUNREAD(il, STDOUT);
            GPUREPORT(il, STDOUT);
        } else
        {
            fprintf(OUTP, "SEQUENTIAL EXECUTION TIME: %lld\n", (long long)il->SEQTIME);
            fprintf(OUTP, "PARALLEL EXECUTION TIME: %lld\n", (long long)il->MAINPROC->TIME);
            if (il->MAINPROC->TIME != 0)
            {
                il->SPEED = il->SEQTIME / il->MAINPROC->TIME;
                fprintf(OUTP, "SPEEDUP:  %6.2f\n", il->SPEED);
            }
            fprintf(OUTP, "NUMBER OF PROCESSORS USED: %d\n", il->USEDPROCS);
            fprintf(OUTP, "NUMBER OF PROCESSES CREATED: %d\n", il->NEXTID);
            il->H1 -= il->USEDPROCS - 1;
            if (il->H1 < 0)
            {
                fprintf(OUTP, "%d PROCESS%s NOT JOINED\n", -il->H1,
                        (il->H1 < -1) ? "ES" : "");
            }
            REPORTUNREAD(il, OUTP);
            GPUREPORT(il, OUTP);
            // (*OUTP).close();
            fclose(OUTP);
            OUTPUTOPEN = false;
            if (INPUTOPEN)
            {
                // (*INP).close();
                fclose(INP);
                INPUTOPEN = false;
            }
        }
    }
    // at the end of a run, report every stream (channel) that
    // still holds messages nobody received.  They usually point to a bug: a missing
    // recv, a loop bound that differs between sender and receiver, or a lost terminator.
    // A channel is in use when HEAD != -1 (see FIND); SEM counts its queued messages.
    void REPORTUNREAD(InterpLocal *il, FILE *DEST)
    {
        for (int I = 1; I <= OPCHMAX; I++)
        {
            if (il->CHAN[I].HEAD != -1 && il->CHAN[I].SEM > 0)
            {
                fprintf(DEST, "%d UNREAD MESSAGE%s IN STREAM (CHANNEL %d", il->CHAN[I].SEM,
                        il->CHAN[I].SEM > 1 ? "S" : "", I);
                if (il->CHAN[I].READER >= 0)
                    fprintf(DEST, ", READ ON PROCESSOR %d", il->CHAN[I].READER);
                fprintf(DEST, ")\n");
            }
        }
    }
    // C truth value of an int (nonzero is true).
    int ITOB(int I)
    {
        if (I == 1)
        {
            return true;
        } else
        {
            return false;
        }
    }
    // 1 for true, 0 for false.
    int BTOI(bool B)
    {
        if (B)
        {
            return 1;
        } else
        {
            return 0;
        }
    }
    // Read a number for a command, asking again (up to 3 times) when it is missing.
    int NUM(InterpLocal *il)
    {
        bool FOUND = GETNUM();
        bool ERR = false;
        int CNT = 0;
        while (!FOUND && !ERR && CNT < 3)
        {
            REMOVEBL();
            if (!ENDFLAG)
            {
                ERR = true;
            } else
            {
                std::cout << il->PROMPT;
                READLINE();
                FOUND = GETNUM();
                if (!FOUND)
                {
                    CNT++;
                }
            }
        }
        if (ERR || CNT >= 3)
        {
            return -1;
        } else
        {
            return INUM;
        }
    }
    // Pseudo-random number in [0, 1) for VARIATION (processor speed differences); a fixed
    // sequence, so runs are reproducible.
    double RANDGEN()
    {
        const double lB = 100001.0;
        const double lC = 1615;
        XR = XR * lC;
        XR = XR - std::floor(XR / lB) * lB;
        return XR / lB;
    }
    // The source line number of the instruction at PC (from LOCATION).
    int GETLNUM(int PC)
    {
        int I = 1;
        while (LOCATION[I] <= PC && I <= LNUM)
        {
            I++;
        }
        return I - 1;
    }

}
