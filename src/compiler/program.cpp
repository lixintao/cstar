// program.cpp -- C* compiler: the predefined names and the whole program.
//
// INITCOMPILER fills the keyword tables and enters the standard types and
// functions; LIBFINIT lists the library functions that include files may declare
// (see library.cpp).  PROGRAM compiles a source file.
#include <iostream>
#include <cstdio>
#include "cs_global.h"
#include "cs_errors.h"
#include "cs_compile.h"
#include "cs_PreBuffer.h"
#include "compiler_internal.h"
namespace Cstar
{
    extern void INTERPRET();
    bool interactive = false;
    // Enter a predefined name: identifier X0 of kind X1, type X2, with value, size or number X3.
    // These names are at level 0; LEV == 0 is how the compiler recognises a built-in.
    static void ENTER(const char *X0, OBJECTS X1, TYPES X2, int X3)
    {
        Tx++;
        if (Tx == TMAX)
        {
            FATAL(1);  // table full: identifiers
        }
        else
        {
            strcpy(TAB[Tx].NAME, X0);
            TAB[Tx].LINK = Tx - 1;
            TAB[Tx].OBJ = X1;
            TAB[Tx].TYP = X2;
            TAB[Tx].REF = 0;
            TAB[Tx].NORMAL = true;
            TAB[Tx].LEV = 0;
            TAB[Tx].ADR = X3;
            TAB[Tx].FORLEV = 0;
            TAB[Tx].PNTPARAM = false;
            TAB[Tx].CUDA = 0;
        }
    }
    // Record library function number idnum (its EXECLIB case) under the name it has in the include
    // files; GETFUNCID looks it up when a prototype is compiled.
    void LIBFINIT(int index, const char *name, int idnum)
    {
        // NAME may be longer than ALNG; it is stored as the scanner stores it (LONGNAME)
        std::string full(name);
        while (!full.empty() && full.back() == ' ')
            full.pop_back();
        strcpy(LIBFUNC[index].NAME, "              ");
        if (full.size() > ALNG)
            LONGNAME(LIBFUNC[index].NAME, full);
        else
            memcpy(LIBFUNC[index].NAME, full.c_str(), full.size());
        LIBFUNC[index].IDNUM = idnum;
    }
    // Reset the compiler before a program is compiled: empty the tables, enter the predefined
    // names (int, float, stream, self, clock, ...) and the library functions.
    // Predefined names go to block BTAB[1], the outermost scope, so a program may redefine them.
    // For a built-in procedure ADR is its case in STANDPROC (send 3, recv 4, ...); for a built-in
    // value ADR is operand Y of opcode 8 (self 19, clock 20, ...).  To add a library function: give
    // it a number here (LIBFINIT), a prototype in include/, and a case in EXECLIB (library.cpp).
    void INITCOMPILER()
    {
        struct arch_global arch_init = {};
        KSY[0] = DEFINESY;
        KSY[1] = DEFINESY;
        KSY[2] = INCLUDESY;
        KSY[3] = ARCHSY;
        KSY[4] = BREAKSY;
        KSY[5] = CASESY;
        KSY[6] = CINSY;
        KSY[7] = CONSTSY;
        KSY[8] = CONTSY;
        KSY[9] = COUTSY;
        KSY[10] = DEFAULTSY;
        KSY[11] = DOSY;
        KSY[12] = ELSESY;
        KSY[13] = ENDLSY;
        KSY[14] = ENUMSY;
        KSY[15] = FORSY;
        KSY[16] = FORALLSY;
        KSY[17] = FORKSY;
        KSY[18] = FUNCTIONSY;
        KSY[19] = GROUPINGSY;
        KSY[20] = IFSY;
        KSY[21] = JOINSY;
        KSY[22] = LONGSY;
        KSY[23] = MOVESY;
        KSY[24] = NEWSY;
        KSY[25] = RETURNSY;
        KSY[26] = SHORTSY;
        KSY[27] = CHANSY;
        KSY[28] = STRUCTSY;
        KSY[29] = SWITCHSY;
        KSY[30] = THENSY;
        KSY[31] = TOSY;
        KSY[32] = TYPESY;
        KSY[33] = UNIONSY;
        KSY[34] = UNSIGNEDSY;
        KSY[35] = VALUESY;
        KSY[36] = WHILESY;
        KSY[37] = CUSKIPSY;    // __constant__   (CUDA: the qualifiers that C* ignores)
        KSY[38] = CUSKIPSY;    // __device__
        KSY[39] = CUSKIPSY;    // __forceinline__
        KSY[40] = CUGLBSY;     // __global__
        KSY[41] = CUSKIPSY;    // __host__
        KSY[42] = CUSKIPSY;    // __restrict__
        KSY[43] = CUSHAREDSY;  // __shared__
        SPS['('] = LPARENT;
        SPS[')'] = RPARENT;
        SPS[','] = COMMA;
        SPS['['] = LBRACK;
        SPS[']'] = RBRACK;
        SPS[';'] = SEMICOLON;
        SPS['~'] = BITCOMPSY;
        SPS['{'] = LSETBRACK;
        SPS['^'] = BITXORSY;
        SPS['@'] = ATSY;
        SPS['}'] = RSETBRACK;
        SPS[28] = EOFSY;
        SPS[':'] = COLON;

        CONSTBEGSYS[PLUS] = true;
        CONSTBEGSYS[MINUS] = true;
        CONSTBEGSYS[INTCON] = true;
        CONSTBEGSYS[CHARCON] = true;
        CONSTBEGSYS[REALCON] = true;
        CONSTBEGSYS[IDENT] = true;

        TYPEBEGSYS[IDENT] = true;
        TYPEBEGSYS[STRUCTSY] = true;
        TYPEBEGSYS[CONSTSY] = true;
        TYPEBEGSYS[SHORTSY] = true;
        TYPEBEGSYS[LONGSY] = true;
        TYPEBEGSYS[UNSIGNEDSY] = true;

        DECLBEGSYS = TYPEBEGSYS;
        DECLBEGSYS[TYPESY] = true;
        DECLBEGSYS[DEFINESY] = true;
        DECLBEGSYS[INCLUDESY] = true;
        DECLBEGSYS[CUGLBSY] = true;
        DECLBEGSYS[CUSHAREDSY] = true;
        DECLBEGSYS[ARCHSY] = true;

        BLOCKBEGSYS = DECLBEGSYS;
        BLOCKBEGSYS[INCLUDESY] = false;
        BLOCKBEGSYS[CUGLBSY] = false;
        BLOCKBEGSYS[ARCHSY] = false;
        FACBEGSYS[INTCON] = true;
        FACBEGSYS[CHARCON] = true;
        FACBEGSYS[REALCON] = true;
        FACBEGSYS[IDENT] = true;
        FACBEGSYS[LPARENT] = true;
        FACBEGSYS[NOTSY] = true;
        FACBEGSYS[DECREMENT] = true;
        FACBEGSYS[INCREMENT] = true;
        FACBEGSYS[PLUS] = true;
        FACBEGSYS[MINUS] = true;
        FACBEGSYS[TIMES] = true;
        FACBEGSYS[STRNG] = true;

        STATBEGSYS[IFSY] = true;
        STATBEGSYS[WHILESY] = true;
        STATBEGSYS[DOSY] = true;
        STATBEGSYS[FORSY] = true;
        STATBEGSYS[FORALLSY] = true;
        STATBEGSYS[SEMICOLON] = true;
        STATBEGSYS[FORKSY] = true;
        STATBEGSYS[JOINSY] = true;
        STATBEGSYS[SWITCHSY] = true;
        STATBEGSYS[LSETBRACK] = true;
        STATBEGSYS[RETURNSY] = true;
        STATBEGSYS[BREAKSY] = true;
        STATBEGSYS[CONTSY] = true;
        STATBEGSYS[MOVESY] = true;
        STATBEGSYS[CINSY] = true;
        STATBEGSYS[COUTSY] = true;

        ASSIGNBEGSYS[IDENT] = true;
        ASSIGNBEGSYS[LPARENT] = true;
        ASSIGNBEGSYS[DECREMENT] = true;
        ASSIGNBEGSYS[INCREMENT] = true;
        ASSIGNBEGSYS[TIMES] = true;

        COMPASGNSYS[PLUSEQ] = true;
        COMPASGNSYS[MINUSEQ] = true;
        COMPASGNSYS[TIMESEQ] = true;
        COMPASGNSYS[RDIVEQ] = true;
        COMPASGNSYS[IMODEQ] = true;

        SELECTSYS[LBRACK] = true;
        SELECTSYS[PERIOD] = true;
        SELECTSYS[RARROW] = true;

        EXECSYS[IFSY] = true;
        EXECSYS[WHILESY] = true;
        EXECSYS[DOSY] = true;
        EXECSYS[FORSY] = true;
        EXECSYS[FORALLSY] = true;
        EXECSYS[SEMICOLON] = true;
        EXECSYS[FORKSY] = true;
        EXECSYS[JOINSY] = true;
        EXECSYS[SWITCHSY] = true;
        EXECSYS[LSETBRACK] = true;
        EXECSYS[RETURNSY] = true;
        EXECSYS[BREAKSY] = true;
        EXECSYS[CONTSY] = true;
        EXECSYS[MOVESY] = true;
        EXECSYS[CINSY] = true;
        EXECSYS[COUTSY] = true;
        EXECSYS[ELSESY] = true;
        EXECSYS[TOSY] = true;
        EXECSYS[CASESY] = true;
        EXECSYS[DEFAULTSY] = true;

        NONMPISYS[CHANSY] = true;
        NONMPISYS[FORKSY] = true;
        NONMPISYS[JOINSY] = true;
        NONMPISYS[FORALLSY] = true;

        STANTYPS[NOTYP] = true;
        STANTYPS[REALS] = true;
        STANTYPS[INTS] = true;
        STANTYPS[BOOLS] = true;
        STANTYPS[CHARS] = true;
        LC = 0;
        LL = 0;
        LL2 = 0;
        CC = 0;
        CC2 = 0;
        CH = ' ';
        CPNT = 1;
        LNUM = 0;
        ERRPOS = 0;
        ERRS = 0;
        INSYMBOL();
        EXECNT = 0;
        EOFCOUNT = 0;
        Tx = -1;
        A = 0;
        SX = 0;
        C = 0;
        ERRORCOUNT = 0;
        OKBREAK = false;
        BREAKPNT = 0;
        ITPNT = 1;
        DISPLAY[0] = 1;
        strcpy(DUMMYNAME, "************00");
        FATALERROR = false;
        PROTOINDEX = -1;
        MPIMODE = false;
        ENTER("              ", VARIABLE, NOTYP, 0);
        ENTER("FALSE         ", KONSTANT, BOOLS, 0);
        ENTER("TRUE          ", KONSTANT, BOOLS, 1);
        ENTER("NULL          ", KONSTANT, PNTS, 0);
        ENTER("CHAR          ", TYPE1, CHARS, 1);
        ENTER("BOOLEAN       ", TYPE1, BOOLS, 1);
        ENTER("INT           ", TYPE1, INTS, 1);
        ENTER("FLOAT         ", TYPE1, REALS, 1);
        ENTER("DOUBLE        ", TYPE1, REALS, 1);
        ENTER("VOID          ", TYPE1, VOIDS, 1);
        ENTER("SPINLOCK      ", TYPE1, LOCKS, 1);
        ENTER("SELF          ", FUNKTION, INTS, 19);
        ENTER("CLOCK         ", FUNKTION, REALS, 20);
        ENTER("SEQTIME       ", FUNKTION, REALS, 21);
        ENTER("MYID          ", FUNKTION, INTS, 22);
        ENTER("SIZEOF        ", FUNKTION, INTS, 24);
        ENTER("SEND          ", PROZEDURE, NOTYP, 3);
        ENTER("RECV          ", PROZEDURE, NOTYP, 4);
        ENTER("NEW           ", PROZEDURE, NOTYP, 5);
        ENTER("DELETE        ", PROZEDURE, NOTYP, 6);
        ENTER("LOCK          ", PROZEDURE, NOTYP, 7);
        ENTER("UNLOCK        ", PROZEDURE, NOTYP, 8);
        ENTER("DURATION      ", PROZEDURE, NOTYP, 9);
        ENTER("SEQOFF        ", PROZEDURE, NOTYP, 10);
        ENTER("SEQON         ", PROZEDURE, NOTYP, 11);
        ENTER("              ", PROZEDURE, NOTYP, 0);
        BTAB.clear();
        BTAB.push_back(BTABREC());
        BTAB.push_back(BTABREC(Tx, 1, 0, 0));
        Bx = BTAB.size() - 1;    // index to BTAB
        LIBFINIT(1, "ABS           ", 1);
        LIBFINIT(2, "FABS          ", 2);
        LIBFINIT(3, "CEIL          ", 9);
        LIBFINIT(4, "FLOOR         ", 10);
        LIBFINIT(5, "SIN           ", 11);
        LIBFINIT(6, "COS           ", 12);
        LIBFINIT(7, "EXP           ", 13);
        LIBFINIT(8, "LOG           ", 14);
        LIBFINIT(9, "SQRT          ", 15);
        LIBFINIT(10, "ATAN          ", 16);
        LIBFINIT(11, "MPI_INIT      ", 50);
        LIBFINIT(12, "MPI_FINALIZE  ", 51);
        LIBFINIT(13, "MPI_COMM_RANK ", 52);
        LIBFINIT(14, "MPI_COMM_SIZE ", 53);
        LIBFINIT(15, "MPI_SEND      ", 54);
        LIBFINIT(16, "MPI_RECV      ", 55);
        LIBFINIT(17, "MPI_GET_COUNT ", 56);
        LIBFINIT(18, "MPI_BARRIER   ", 57);
        LIBFINIT(19, "MPI_BCAST     ", 58);
        LIBFINIT(20, "MPI_GATHER    ", 59);
        LIBFINIT(21, "MPI_SCATTER   ", 60);
        LIBFINIT(22, "MPI_REDUCE    ", 61);
        LIBFINIT(23, "MPI_ALLREDUCE ", 62);
        LIBFINIT(24, "MPI_IPROBE    ", 63);
        LIBFINIT(25, "MPI_CART_CREATE", 64);
        LIBFINIT(26, "MPI_CARTDIM_GET", 65);
        LIBFINIT(27, "MPI_CART_GET  ", 66);
        LIBFINIT(28, "MPI_CART_RANK ", 67);
        LIBFINIT(29, "MPI_CART_COORDS", 68);
        LIBFINIT(30, "MPI_CART_SHIFT", 69);
        LIBFINIT(31, "MPI_COMM_FREE ", 70);
        LIBFINIT(32, "MPI_WTIME     ", 71);
        LIBFINIT(33, "MALLOC        ", 17);
        LIBFINIT(34, "CALLOC        ", 18);
        LIBFINIT(35, "REALLOC       ", 19);
        LIBFINIT(36, "FREE          ", 20);
        LIBFINIT(37, "STRCAT        ", 21);
        LIBFINIT(38, "STRCHR        ", 22);
        LIBFINIT(39, "STRCMP        ", 23);
        LIBFINIT(40, "STRCPY        ", 24);
        LIBFINIT(41, "STRLEN        ", 25);
        LIBFINIT(42, "STRSTR        ", 26);
        LIBFINIT(43, "ISALNUM       ", 27);
        LIBFINIT(44, "ISALPHA       ", 28);
        LIBFINIT(45, "ISCNTRL       ", 29);
        LIBFINIT(46, "ISDIGIT       ", 30);
        LIBFINIT(47, "ISGRAPH       ", 31);
        LIBFINIT(48, "ISLOWER       ", 32);
        LIBFINIT(49, "ISPRINT       ", 33);
        LIBFINIT(50, "ISPUNCT       ", 34);
        LIBFINIT(51, "ISSPACE       ", 35);
        LIBFINIT(52, "ISUPPER       ", 36);
        LIBFINIT(53, "ISXDIGIT      ", 37);
        LIBFINIT(54, "TOLOWER       ", 38);
        LIBFINIT(55, "TOUPPER       ", 39);
        LIBFINIT(56, "ABORT         ", 40);
        LIBFINIT(57, "EXIT          ", 41);
        LIBFINIT(58, "DIV           ", 42);
        LIBFINIT(59, "RAND          ", 43);
        LIBFINIT(60, "MEMCPY        ", 44);
        LIBFINIT(61, "FMALLOC       ", 45);
        LIBFINIT(62, "FCALLOC       ", 46);
        // CUDA (cuda.h; cuda.cpp implements 80-101, the others are float aliases)
        LIBFINIT(63, "ATOMICADD     ", 80);
        LIBFINIT(64, "ATOMICSUB     ", 81);
        LIBFINIT(65, "ATOMICMAX     ", 82);
        LIBFINIT(66, "ATOMICMIN     ", 83);
        LIBFINIT(67, "ATOMICEXCH    ", 84);
        LIBFINIT(68, "ATOMICCAS     ", 85);
        LIBFINIT(69, "__SYNCTHREADS ", 86);
        LIBFINIT(70, "__SHFL_DOWN_SYNC", 87);
        LIBFINIT(71, "__SHFL_UP_SYNC", 88);
        LIBFINIT(72, "__SHFL_XOR_SYNC", 89);
        LIBFINIT(73, "__SHFL_SYNC   ", 90);
        LIBFINIT(74, "CUDAMALLOC    ", 91);
        LIBFINIT(75, "CUDAMEMCPY    ", 92);
        LIBFINIT(76, "CUDAMEMSET    ", 93);
        LIBFINIT(77, "CUDAFREE      ", 94);
        LIBFINIT(78, "CUDADEVICESYNCHRONIZE", 95);
        LIBFINIT(79, "GPU_CLOCK     ", 96);
        LIBFINIT(80, "GPU_SM_COUNT  ", 97);
        LIBFINIT(81, "GPU_TRACE     ", 98);
        LIBFINIT(82, "GPU_SAMPLE    ", 99);
        LIBFINIT(83, "FMAXF         ", 100);
        LIBFINIT(84, "FMINF         ", 101);
        LIBFINIT(85, "SQRTF         ", 15);
        LIBFINIT(86, "FABSF         ", 2);
        LIBFINIT(87, "EXPF          ", 13);
        LIBFINIT(88, "LOGF          ", 14);
        LIBFINIT(89, "SINF          ", 11);
        LIBFINIT(90, "COSF          ", 12);
        arch = arch_init;
    }
    // Compile the program file: the ARCHITECTURE declaration, then the global block; on success
    // hand over to the simulator shell (INTERPRET).
    void PROGRAM()
    {
        if (interactive)
        {
            std::cout << std::endl;
            std::cout << "                          C* COMPILER AND" << std::endl;
            std::cout << "                 PARALLEL COMPUTER SIMULATION SYSTEM " << std::endl;
            std::cout << "                  C* 2027 (VER. 2.3c++, CS610 edition)" << std::endl;
            std::cout << std::endl;
            std::cout << "     (C) Copyright 2007 by Bruce P. Lester, All Rights Reserved" << std::endl;
            std::cout << std::endl;
            std::cout << std::endl;
            std::cout << "  Basic Commands:" << std::endl;
            std::cout << "    *OPEN filename - Open and Compile your program source file" << std::endl;
            std::cout << "    *RUN - Initialize and run your program from the beginning" << std::endl;
            std::cout << "    *CLOSE - Close your program source file to allow editing" << std::endl;
            std::cout << "    *EXIT - Terminate this C* System" << std::endl;
            std::cout << "    *HELP - Show a complete list of commands" << std::endl;
            std::cout << std::endl;
        }
        INTERPRET();
        std::cout << std::endl;
        if (FATALERROR && interactive)
        {
            fclose(SRC);
            fclose(LIS);
            std::cout << std::endl;
            std::cout << "To continue, press ENTER key, then Restart the C* Software System" << std::endl;
            fgetc(stdin);
            std::exit(1);
        }
        else
        {
            if (OUTPUTFILE)
                fclose(OUTP);
            if (INPUTFILE)
                fclose(INP);
            if (SRCOPEN)
                fclose(SRC);
        }
    }
}
