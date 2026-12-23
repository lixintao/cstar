// errors.cpp -- Compile-time error reporting: ERROR records an error at the current source
// position, ERRORMSG lists the errors with their meanings, FATAL stops on a full table.
//
// Created by Dan Evans on 1/11/24.
#include<iostream>
#include<string>
#include<cstdio>
#include "cs_global.h"
#include "cs_compile.h"
#include "cs_errors.h"
namespace Cstar
{
    extern bool interactive;
    extern bool inCLUDEFLAG();
    extern void INCLUDEPOSITION(std::string &NAME, int &LINENUM);
    extern std::FILE *LIS;
    // The messages, indexed by error number (ERROR(n) in the compiler names the same n).
    // A message that is only a symbol, such as ")", means that this symbol was expected.
    std::string MSG[] = {
    "Undefined Identifier     ",
    "Multiple Definitions     ",
    "Identifier Expected      ",
    "{                        ",
    ")                        ",
    ":                        ",
    "Syntax Error             ",
    "}                        ",
    "Expression Error         ",
    "(                        ",
    "Identifier or Struct     ",
    "Stream Error             ",
    "]                        ",
    "Pointer Expected         ",
    ";                        ",
    "Lock Variable required   ",
    "Pointer Required         ",
    "Boolean Required         ",
    "Forall Index Type        ",
    "Wrong Type               ",
    "",
    "Number too big           ",
    "Improper Termination     ",
    "Type error after Switch  ",
    "Illegal character        ",
    "Invalid constant defn    ",
    "Index Type Mismatch      ",
    "Illegal Index Bound      ",
    "Not an Array             ",
    "Type Identifier Expected   ",
    "Undefined Type Identifier",
    "Not a Structure          ",
    "Boolean Type Required    ",
    "Expression Type          ",
    "Integer Type Required    ",
    "Types                    ",
    "Parameter Type           ",
    "Variable Identifier      ",
    "String Empty             ",
    "Number of Parameters     ",
    "Type Error               ",
    "Architecture Invalid Here",
    "Topology Not Found       ",
    "Type Error               ",
    "Variable or Constant     ",
    "Integer Required         ",
    "Types Incompatible (=)   ",
    "Struct Type Error        ",
    "Parameter Type           ",
    "Storage Overflow         ",
    "Constant Expected        ",
    "=                        ",
    "",
    "While Expected           ",
    "Do Expected              ",
    "To Expected              ",
    "", "", "", "",
    "", "", "", "", "", "", "", "", "", "",
    "", "", "", "", "", "", "", "", "", "",
    "", "", "", "", "", "", "", "", "", "",
    "", "", "", "", "", "", "", "", "",
    "No Main Parameters Needed",
    "No Main Function         ",
    "Function Body            ",
    "Program Start Error      ",
    "Stream                   ",
    "}                        ",
    "Parameter Type Error     ",
    "{                        ",
    "Identifier               ",
    "Struct Type Expected     ",
    "Component Declaration    ",
    "Increment Error          ",
    "Decrement Error          ",
    "Pointer Expected         ",
    "Pointer Arithmetic       ",
    "Assignment Error         ",
    "Improper Type            ",
    "Parameter Error          ",
    "Array Parameter          ",
    "Return Type              ",
    "Function Return Type     ",
    "Pointer Required         ",
    "Type Cast                ",
    "Function within Function ",
    "Statement Start          ",
    "Case Expected            ",
    "Case End                 ",
    "Integer Required         ",
    "@                        ",
    "<<                       ",
    ">>                       ",
    "'                       ",
    "Input Expression Invalid ",
    "\\                        ",
    "Invalid Cout Method      ",
    "Integer Required         ",
    ",                        ",
    "Initializer Not Allowed  ",
    "Array Type               ",
    "Initializer Type         ",
    "Too Many Values          ",
    "Stream Type Expected     ",
    "Types Incompatible       ",
    "Recv Parameter Invalid   ",
    "Stream Error             ",
    "Shared Memory Not Allowed",
    "MPI Errror               ",
    "MPI Mode Requried        ",
    "Communicator Type        ",
    "MPI Parameter Type       ",
    "File Error               ",
    "Include File Error       ",
    "Improper Use of Void     ",
    "Funct Prototype Mismatch ",
    "Prototype Duplication    ",
    "No Union Type Allowed    ",
    "No Enumeration Allowed   ",
    "No Bitwise Ops Allowed   ",
    "CUDA Kernel Launch       ",   // 157: <<< >>> on a non-kernel, or a bad launch size
    "CUDA Built-in Variable   "};  // 158: threadIdx etc. misused, or __shared__ misused

    // After a compilation with errors: list the error codes that occurred, with their meanings, on
    // the screen and in the listing file.
    void ERRORMSG()
    {
        int K;

        fprintf(LIS, "\n COMPILATION ERRORS\n");
        fprintf(LIS, "\n ERROR CODES\n");
        fprintf(stdout, "\n COMPILATION ERRORS\n");
        fprintf(stdout, "\n ERROR CODES\n");
        for (K = 0; K < ERRS.size(); ++K)
        {
            if (!ERRS[K])
                continue;
            fprintf(LIS, "%d", K);
            if (K < 10)
                fputc(' ', LIS);
            if (K < 100)
                fputc(' ', LIS);
            fprintf(LIS, "  %s", MSG[K].c_str());
            fprintf(stdout, "%d", K);
            if (K < 10)
                fputc(' ', stdout);
            if (K < 100)
                fputc(' ', stdout);
            fprintf(stdout, "  %s\n", MSG[K].c_str());
        }
    }

    // End the C* system after a fatal compilation error.  In a terminal session the user is asked
    // to press ENTER first, so the error messages stay visible.
    void ERROREXIT()
    {
        if (interactive)
        {
            std::cout << "PROGRAM SOURCE FILE IS NOW CLOSED TO ALLOW EDITING" << std::endl;
            std::cout << std::endl;
            std::cout << "To continue, press ENTER key, then Restart the C* Software System" << std::endl;
            std::cin.ignore(1);
        }
        std::exit(1);
    }

    // Record compile error N at the current source position: it is marked under the line in the
    // listing (^N) and listed by ERRORMSG at the end.  Compilation continues, so one run reports
    // many errors; after too many errors the compiler gives up.
    void ERROR(int N)
    {
        int I;
        if (inCLUDEFLAG())
        {
            // name the header and the line in it, and report
            // the real error code as well as 150, instead of only 150 at the #include line.
            if (ERRORCOUNT == 0)
            {
                std::string INCNAME;
                int INCLINE;
                INCLUDEPOSITION(INCNAME, INCLINE);
                std::fprintf(stdout, "\n");
                std::fprintf(stdout, "%5d ", LNUM);
                for (I = 1; I <= LL; ++I)
                {
                    std::fputc(LINE[I], stdout);
                }
                std::fprintf(stdout, "\n");
                std::fprintf(stdout, " ****                   ^150\n");
                std::fprintf(LIS, " ****                   ^150\n");
                std::fprintf(stdout, " **** in %s, line %d (error %d):\n      ",
                             INCNAME.c_str(), INCLINE, N);
                std::fprintf(LIS, " **** in %s, line %d (error %d)\n", INCNAME.c_str(), INCLINE, N);
                for (I = 1; I < LL2 && I < LLNG; ++I)
                {
                    std::fputc(LINE2[I], stdout);
                }
                std::fprintf(stdout, "\n");
                ERRS[150] = true;
                ERRS[N] = true;
            }
        }
        else
        {
            if (ERRPOS == 0)
            {
                std::fprintf(stdout, "\n");
                std::fprintf(stdout, "%5d ", LNUM);
                for (I = 1; I <= LL; ++I)
                {
                    std::fputc(LINE[I], stdout);
                }
                std::fprintf(stdout, "\n");
            }
            if (ERRPOS == 0)
            {
                std::fprintf(stdout, " ****");
                std::fprintf(LIS, " ****");
            }
            if (CC > ERRPOS && ERRPOS == 0)
            {
                for (I = 0; I < CC - ERRPOS; ++I)
                {
                    std::fputc(' ', stdout);
                    std::fputc(' ', LIS);
                }
                std::fprintf(stdout, "^%2d\n", N);
                std::fprintf(LIS, "^%2d\n", N);
                ERRPOS = CC + 3;
                ERRS[N] = true;
            }
        }
        ERRORCOUNT += 1;
        if (ERRORCOUNT > 10)
        {
            std::fprintf(stdout, "\n");
            ERRORMSG();
            FATALERROR = true;
            ERROREXIT();
        }

    }

    static char MSGF[][11] = {"unused    ",
                              "IDENTIFIER", "FUNCTIONS ",
                              "STRINGS   ", "ARRAYS    ",
                              "LEVELS    ", "CODE      ",
                              "STRUCTS   ", "INIT VALS ",
                              "STREAMS   ", "FLOATS    ",
    };

    // A compiler table is full (N says which, e.g. 6 = code): report it and stop compiling.
    void FATAL(int N)
    {
        std::cout << std::endl;
        FATALERROR = true;
        fprintf(stdout, " COMPILER TABLE FOR %s IS TOO SMALL", MSGF[N]);
        ERROREXIT();
    }
}
