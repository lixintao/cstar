// execute.cpp -- the C* instruction interpreter: the fetch-execute loop.
//
// EXECUTE runs the compiled program (the CODE array) until it ends, halts or reaches a
// breakpoint.  Each pass of its loop lets the scheduler (SLICE, scheduler.cpp) pick the
// process to run, fetches that process's next instruction, handles breakpoints, single
// stepping, profiling and alarms, and then executes the instruction by calling the
// function that OPCODE_TABLE names for its opcode (op_*.cpp).
#include "exec_internal.h"
#include "gui.h"

namespace Cstar
{
    static bool traceInstructions = false;   // option -Xt

    // OPCODE_TABLE[f] executes an instruction whose opcode (ORDER.F) is f.
    const OpcodeFunction OPCODE_TABLE[OPCODE_COUNT] = {
#include "opcode_table.inc"
    };

    // An opcode that no instruction group implements: the compiler never emits one.
    void op_missing(InterpLocal *il, ExLocal &el, PROCPNT &CURPR)
    {
        fprintf(STDOUT, "Missing Code %d\n", el.IR.F);
    }
    // Turn the instruction trace (each executed instruction) on or off.
    void showInstTrace(bool flg)
    {
        traceInstructions = flg;
    }
    // TRACE command support: if address STKLOC is a traced variable, print the reference with its
    // line, function and process.
    void CHKVAR(InterpLocal *il, int STKLOC) {
        // check if the variable at the passed stack location is being traced
        int I, J;
        for (I = 1; I <= VARMAX; I++) {
            if (STKLOC == il->TRCTAB[I].MEMLOC) {
                std::cout << "Reference to Trace Variable " << il->TRCTAB[I].NAME << std::endl;
                il->BLINE = GETLNUM(il->CURPR->PC - 1);
                fprintf(STDOUT, "Line Number%5d  In Function ", il->BLINE);
                J = il->CURPR->B;
                il->INX = il->S[il->CURPR->B + 4];
                while (TAB[il->INX].NAME[0] == '*') {
                    J = il->S[J + 3];
                    il->INX = il->S[J + 4];
                }
                if (J == 0) {
                    std::cout << PROGNAME << std::endl;
                }
                else {
                    std::cout << TAB[il->INX].NAME << std::endl;
                }
                fprintf(STDOUT, "Process Number%4d\n\n", il->CURPR->PID);
                il->STEPROC = il->CURPR;
                il->PS = InterpLocal::PS::BREAK;
            }
        }
    }
    // On a multicomputer every variable lives on one processor (SLOCATION).  A process may only
    // use the memory of its own processor: halt with a remote reference error otherwise.  -1 marks
    // memory any processor may use (message buffers).
    void TESTVAR(InterpLocal *il, int STKPNT) {
        // verify that the processor number corresponding to the passed stack location
        // is the current PDES's processor, altproc, or -1, otherwise REMCHK
        int PNUM;
        PNUM = il->SLOCATION[STKPNT];
        if ((PNUM != il->CURPR->PROCESSOR) && (PNUM != il->CURPR->ALTPROC) && (PNUM != -1)) {
            il->PS = InterpLocal::PS::REMCHK;
        }
    }
    /*
     * if either stack top or top+1 is RTAG'ed and the other is not, move the untagged value
     * to the corresponding rstack and RTAG the moved stack element.
     */
    bool ISREAL(InterpLocal *il) {
        STYPE *sp;
        RSTYPE *rp;
        int Tl;
        sp = il->S;
        rp = il->RS;
        Tl = il->CURPR->T;
        if ((sp[Tl] == RTAG) && (sp[Tl + 1] != RTAG)) {
            rp[Tl + 1] = sp[Tl + 1];
            sp[Tl + 1] = RTAG;
        }
        if ((sp[Tl] != RTAG) && (sp[Tl + 1] == RTAG)) {
            rp[Tl] = sp[Tl];
            sp[Tl] = RTAG;
        }
        return sp[Tl] == RTAG;
    }
    // Frame prefix (BASESIZE = 8 words) of a function call, relative to the frame base B:
    //   B+0  caller's STACKSIZE (stack limit), restored on return
    //   B+1  return address (PC)          B+2  DISPLAY entry of the caller
    //   B+3  caller's B (before callblk: frame size - 1)
    //   B+4  TAB index of the function    B+5  reference count of the frame
    //   B+6  frame length                 B+7  caller's stack top T
    // Opcode 18 (allocCallFrame) builds part of the prefix and the arguments are evaluated
    // into the frame; opcode 19 (callblk) completes it and jumps to the function.  Between
    // the two, a nested call f(g(x)) runs g entirely, so g's return must restore the stack
    // limit of the pending frame of f, which only the saved B+0 knows.
    int allocCallFrame(InterpLocal *il, PRD *proc, int funcLoc)
    {
        // allocates a function call stack frame
        // leaves current processor stack top set to last word of 8 word prefix
        // returns stack location of acquired call frame
        // 0 return is no allocation for internal function, negative return is FINDFRAME failure
        int H1, H2 = 0, I;
        TABREC *tbp = &TAB[funcLoc];
        if (tbp->ADR == 0)
        {
            il->PS = InterpLocal::PS::FUNCCHK;
        }
        else if (tbp->ADR > 0)
        {
            H1 = BTAB[tbp->REF].VSIZE + WORKSIZE;
            H2 = FINDFRAME(il, H1);
            if (H2 >= 0)
            {
                il->S[H2] = proc->STACKSIZE;    // requestor stack limit restored on return
                il->S[H2 + 7] = proc->T;        // requestor stack top restored on return from call
                proc->T = H2 - 1;               // one stack word below new frame
                proc->STACKSIZE = H1 + H2 - 1;  // last word location in new frame
                proc->T += BASESIZE;            // last word location in standard prefix
                il->S[proc->T - 4] = H1 - 1;    // frame size minus one
                il->S[proc->T - 3] = funcLoc;   // TAB location of function to be called
                for (I = H2; I < H2 + BASESIZE; I += 1) {
                    il->STARTMEM[I] = -il->STARTMEM[I];
                }
            }
        }
        return H2;
    }
    // Steps of a call, for "y = f(3)":
    //   18  FINDFRAME gets VSIZE + WORKSIZE words; T moves to the last word of the prefix
    //   24  the argument 3 is pushed: it lands in word 8, the place of the parameter
    //   19  the prefix is completed, the locals are cleared, DISPLAY[level of f] = frame, PC = f
    //   33  the frame is released and the result pushed on the caller's old stack top
    // Opcodes 32 and 33: return from the function whose frame starts at proc->B.
    // WITHVALUE: the function result on the stack top is copied to the caller's stack top.
    void returnFromCall(InterpLocal *il, PRD *proc, bool WITHVALUE)
    {
        int FB = proc->B;                       // frame base
        int RESULT = proc->T;                   // location of the result, if any
        int LEV = TAB[il->S[FB + 4]].LEV;
        int RETPC = il->S[FB + 1];
        int OLDB = il->S[FB + 3];
        int OLDT = il->S[FB + 7];
        int LIMIT = il->S[FB];                  // 0 in a frame not made by allocCallFrame
        int LEN = il->S[FB + 6];
        proc->DISPLAY[LEV + 1] = -1;
        if (il->S[FB + 5] == 1) {
            RELEASE(il, FB, LEN);
        } else {
            il->S[FB + 5] -= 1;                 // the frame is still used by another process
        }
        if (WITHVALUE) {
            proc->T = OLDT + 1;
            il->S[proc->T] = il->S[RESULT];
            if (il->S[proc->T] == RTAG) {
                il->RS[proc->T] = il->RS[RESULT];
            }
        } else {
            proc->T = OLDT;
        }
        proc->PC = RETPC;
        proc->B = OLDB;
        if (LIMIT > 0) {
            proc->STACKSIZE = LIMIT;
        } else if ((proc->T >= proc->B - 1) && (proc->T < proc->B + il->S[proc->B + 6])) {
            proc->STACKSIZE = proc->B + il->S[proc->B + 6] - 1;
        } else {
            proc->STACKSIZE = proc->BASE + WORKSIZE - 1;
        }
    }
    // Run the program from the current state until it ends, halts with an error, deadlocks or
    // reaches a breakpoint.  Each step: SLICE picks the process to run (the one that is furthest
    // behind in simulated time on a free processor), the instruction at its PC is fetched and
    // executed by OPCODE_TABLE, and the processor's clock advances by the instruction's cost.
    void EXECUTE(InterpLocal *il)
    {
        PROCPNT CURPR = il->CURPR;
        ExLocal el;
        unsigned guicount = 0;   // instructions, for flushing the output to the GUI
        do {
            if (il->PS != InterpLocal::PS::BREAK) {
                if ((!il->NOSWITCH && CURPR->TIME >= il->CLOCK) ||
                    CURPR->STATE != PRD::STATE::RUNNING) {
                    SLICE(il);
                    CURPR = il->CURPR;
                }
            }

            if (il->PS == InterpLocal::PS::FIN || il->PS == InterpLocal::PS::DEAD) {
                continue;
            }
            if (CURPR->PC > CMAX)
                fprintf(STDOUT, "PC out of range %d\n", CURPR->PC);
            el.IR = CODE[CURPR->PC];
            CURPR->PC++;
            TIMEINC(il, 1);

            if (il->NUMBRK > 0 && il->MAXSTEPS < 0 && !il->RESTART) {
                for (int i = 1; i <= BRKMAX; i++) {
                    if (il->BRKTAB[i] == CURPR->PC - 1) {
                        il->PS = InterpLocal::PS::BREAK;
                    }
                }
            }

            il->RESTART = false;

            if (il->MAXSTEPS > 0 && CURPR == il->STEPROC) {
                LC = CURPR->PC - 1;
                if (LC < il->STARTLOC || LC > il->ENDLOC) {
                    il->MAXSTEPS--;
                    il->STARTLOC = LC;
                    il->ENDLOC = LOCATION[GETLNUM(LC) + 1] - 1;
                    if (il->MAXSTEPS == 0) {
                        il->PS = InterpLocal::PS::BREAK;
                    }
                }
            }

            if (GUIMODE) {   // the graphical interface (gui_child.cpp)
                if (GUISTOP) {
                    GUISTOP = false;
                    std::cout << std::endl << "Stopped by the Stop button" << std::endl;
                    il->PS = InterpLocal::PS::BREAK;
                }
                if ((++guicount & 0xFFFF) == 0)
                    GUIPOLL();
            }

            if (il->PROFILEON && GUIMODE) {
                if (il->CLOCK >= il->PROTIME) {
                    GUIPROFILEROW(il);
                    il->PROTIME += il->PROSTEP;
                }
            } else if (il->PROFILEON) {
                if (il->CLOCK >= il->PROTIME) {
                    if (il->PROLINECNT == 0) {
                        std::cout << "TIME: " << std::round(il->PROTIME - il->PROSTEP) << std::endl;
                        if (il->FIRSTPROC < 10) {
                            std::cout << il->FIRSTPROC;
                        } else {
                            std::cout << " ";
                        }
                        for (int i = 1; i <= (4 - (il->FIRSTPROC % 5)); i++) {
                            if (il->FIRSTPROC + i < 10 && il->FIRSTPROC + i <= il->LASTPROC) {
                                std::cout << std::setw(2) << il->FIRSTPROC + i;
                            } else {
                                std::cout << "  ";
                            }
                        }
                        for (int i = il->FIRSTPROC + 1; i <= il->LASTPROC; i++) {
                            if (i % 5 == 0) {
                                if (i < 10) {
                                    std::cout << std::setw(2) << i << "         ";
                                } else {
                                    std::cout << i << "       ";
                                }
                            }
                        }
                        std::cout << std::endl;
                    }
                    for (int i = il->FIRSTPROC; i <= il->LASTPROC; i++) {
                        il->USAGE = (float)(il->PROCTAB[i].PROTIME / il->PROSTEP);
                        if (il->PROCTAB[i].STATUS == PROCTAB::STATUS::NEVERUSED) {
                            CH = ' ';
                        } else if (il->USAGE < 0.25) {
                            CH = '.';
                        } else if (il->USAGE < 0.5) {
                            CH = '-';
                        } else if (il->USAGE < 0.75) {
                            CH = '+';
                        } else {
                            CH = '*';
                        }
                        std::cout << CH << " ";
                        il->PROCTAB[i].PROTIME = 0;
                    }
                    std::cout << std::endl;
                    il->PROLINECNT = (il->PROLINECNT + 1) % 20;
                    il->PROTIME += il->PROSTEP;
                }
            }

            if (il->ALARMON && il->ALARMENABLED) {
                if (il->CLOCK >= il->ALARMTIME) {
                    std::cout << std::endl;
                    std::cout << "Alarm Went Off at Time " << std::round(il->ALARMTIME) << std::endl;
                    if (il->CLOCK > il->ALARMTIME + 2 * TIMESTEP) {
                        std::cout << "Current Time is " << std::round(il->CLOCK) << std::endl;
                    }
                    il->PS = InterpLocal::PS::BREAK;
                    il->ALARMENABLED = false;
                }
            }

            if (il->PS == InterpLocal::PS::BREAK) {
                CURPR->PC--;
                TIMEINC(il, -1);
                il->BLINE = GETLNUM(CURPR->PC);
                fprintf(STDOUT, "\nBreak At %d", il->BLINE);
                el.H1 = CURPR->B;
                il->INX = il->S[CURPR->B + 4];
                while (TAB[il->INX].NAME[0] == '*') {
                    el.H1 = il->S[el.H1 + 3];
                    il->INX = il->S[el.H1 + 4];
                }
                if (el.H1 == 0) {
                    std::cout << "  In Function " << PROGNAME << std::endl;
                } else {
                    std::cout << "  In Function " << TAB[il->INX].NAME << std::endl;
                }
                std::cout << "Process Number  " << CURPR->PID << std::endl;
                il->STEPROC = CURPR;
                if (il->MAXSTEPS == 0) {
                    double R1 = CURPR->TIME - il->STEPTIME;
                    if (R1 > 0) {
                        el.H2 = (int)std::round((CURPR->VIRTUALTIME - il->VIRSTEPTIME) / R1 * 100.0);
                    } else {
                        el.H2 = 0;
                    }
                    if (el.H2 > 100) {
                        el.H2 = 100;
                    }
                    std::cout << "Step Time is " << std::round(R1) << ".  Process running " << el.H2 << " percent." << std::endl;
                }
                std::cout << std::endl;
            }
            else
            {
                if (traceInstructions)
                {
                         fprintf(STDOUT, "proc %3d stk %5d [%5d] ", CURPR->PROCESSOR, CURPR->T, il->S[CURPR->T]);
                         dumpInst(CURPR->PC - 1);
//                    }
                }
                // Execute the instruction: each opcode is implemented in one of the op_*.cpp
                // files; OPCODE_TABLE (opcode_table.inc) says which.
                if (el.IR.F >= 0 && el.IR.F < OPCODE_COUNT) {
                    OPCODE_TABLE[el.IR.F](il, el, CURPR);
                } else {
                    op_missing(il, el, CURPR);
                }
            }
        } while (il->PS == InterpLocal::PS::RUN);
        fprintf(STDOUT, "\n");
    } // EXECUTE
}
