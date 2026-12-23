// cs_defines.h -- Size limits and constants shared by the compiler and the interpreter.
#ifndef CSTAR_CS_DEFINES_H
#define CSTAR_CS_DEFINES_H

// ---- limits of the compiler; they may be changed (rebuild everything) ----
#define TMAX 600         // identifiers (TAB)
#define AMAX 150         // array dimensions (ATAB)
#define CHMAX 150        // pointer and stream types (CTAB)
#define CSMAX 60         // cases of one switch
#define CMAX 6000        // instructions (CODE)
#define RCMAX 200        // float constants (CONTABLE)
#define SMAX 1500        // characters of all string literals (STAB)
#define INITMAX 1024     // array initializer values (INITABLE)
#define LLNG 1024        // characters of a source or command line (LINE, LINE2)
#define LMAX 15          // nesting of blocks (DISPLAY)
#define LOOPMAX 15       // nesting of loops and switches (BREAKLOC)
#define LINELIMIT 30000  // source lines (LOCATION); also the output lines of a run

// ---- limits of the interpreter; they may be changed ----
#define STMAX 8000000    // words of simulated memory
#define PMAX 1024        // processors
#define OPCHMAX 30000    // open streams
#define BUFMAX 1000000   // messages in all streams
#define PIDMAX 1000000   // processes created in one run
#define WORKSIZE 30      // words for expression evaluation above the variables of a frame
#define LINELENG 1000000000  // characters of an output line
#define FILMAX 260       // characters of a file path in a command

// ---- fixed by the design; changing one needs changes in the code ----
#define ALNG 14          // significant characters of an identifier (ALFA)
#define NKW 43           // keywords (KEY)
#define SYMBOLCNT 101    // scanner symbols (enum SYMBOL)
#define ERMAX 159        // compile error codes 0..ERMAX-1 (MSG)
#define LIBMAX 90        // library functions (LIBFUNC)
#define KMAX 10          // digits of an integer constant
#define LONGNMAX 2000000000  // largest number in a simulator command
#define BASESIZE 8       // words of the prefix of a frame (allocCallFrame)
#define NMAX 2147483645  // largest int of a C* program
#define RTAG 2147483646  // S[a] == RTAG: word a holds a float, whose value is RS[a]
// A __shared__ variable has level SHLEV, so it is addressed as DISPLAY[SHLEV]+ADR; the GPU
// executor (cuda.cpp) points DISPLAY[SHLEV] of each thread at its block's shared memory.
#define SHLEV LMAX

// ---- values of the constants in include/mpi.h ----
#define MPISUCCESS 1
#define MPICOMMWORLD 1
#define MPIINT 1
#define MPIFLOAT 2
#define MPICHAR 3
#define MPIANYTAG -1
#define MPIANYSOURCE -2
#define MPIMAX 101
#define MPIMIN 102
#define MPISUM 103
#define MPIPROD 104
#define MPILAND 105
#define MPILOR 106
#define MPILXOR 107
#define MPIPROCNULL -10
#define MPICOMMNULL -20

#endif
