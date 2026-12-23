// op_io.cpp -- C* interpreter: console input and output (cin, cout).
//
// Opcodes 27, 28, 29, 30, 37, 63.
// See docs/opcodes.md for what each opcode does, and execute.cpp for the
// fetch-execute loop that calls this function through OPCODE_TABLE.
#include <cstdarg>
#include <string>
#include "exec_internal.h"

namespace Cstar
{
    // the output of a CUDA thread.  While a kernel runs, cuda.cpp points GPUOUT at the
    // text buffer of the thread being executed, and the cout instructions below append to it
    // instead of writing; cuda.cpp writes a thread's text one whole line at a time.  So the
    // lines of different threads do not mix, although the threads of a warp execute each
    // "<<" together (as CUDA's printf keeps the text of one call together).
    std::string *GPUOUT = nullptr;

    // fprintf to f (the screen STDOUT or the output file OUTP), or to the CUDA thread's buffer.
    static void OUTF(FILE *f, const char *fmt, ...)
    {
        va_list ap;
        va_start(ap, fmt);
        if (GPUOUT == nullptr)
            vfprintf(f, fmt, ap);
        else
        {
            char text[512];
            vsnprintf(text, sizeof text, fmt, ap);
            *GPUOUT += text;
        }
        va_end(ap);
    }
    // fputc to f, or to the CUDA thread's buffer.
    static void OUTC(int ch, FILE *f)
    {
        if (GPUOUT == nullptr)
            std::fputc(ch, f);
        else
            *GPUOUT += (char)ch;
    }

    // Execute the instruction el.IR (one of the opcodes above) for process CURPR.
    void op_io(InterpLocal *il, ExLocal &el, PROCPNT &CURPR)
    {
        switch (el.IR.F) {
            // op 27 cin: cin >> x: read a value of type Y into the variable at address [T]; pop.
            case 27: {
                int IORESULT = 0;
                errno = 0;
                if (!INPUTFILE)
                    fflush(stdout);     // show the prompt before waiting (GUI and pipes)
                el.H1 = il->S[CURPR->T];
                if (TOPOLOGY != SHAREDSY) {
                    TESTVAR(il, el.H1);
                }
                if (il->NUMTRACE > 0) {
                    CHKVAR(il, el.H1);
                }
                if (INPUTFILE) {
                    if (feof(INP)) {
                        il->PS = InterpLocal::PS::REDCHK;
                    }
                } else if (feof(STDIN)) {
                    il->PS = InterpLocal::PS::REDCHK;
                }
                if (il->PS != InterpLocal::PS::REDCHK) {
                    if (!INPUTFILE) {
                        switch (el.IR.Y) {
                            case 1: {
                                il->S[el.H1] = RTAG;
                                fscanf(STDIN, "%s", el.buf);
                                il->RS[el.H1] = strtod(el.buf, nullptr);
                                if (errno != 0)
                                    IORESULT = -1;
                                break;
                            }
                            case 2: {
                                fscanf(STDIN, "%s", el.buf);
                                il->S[el.H1] = (int)strtol(el.buf, nullptr, 10);
                                if (errno != 0)
                                    IORESULT = -1;
                                break;
                            }
                            case 4: {
                                il->S[el.H1] = fgetc(STDIN);
                                if (0 > il->S[el.H1])
                                    IORESULT = -1;
                                break;
                            default:
                                fprintf(STDOUT, "Missing instruction %d subcode %d\n", el.IR.F, el.IR.Y);
                                break;
                            }
                        }
                    } else {
                        switch (el.IR.Y) {
                            case 1: {
                                il->S[el.H1] = RTAG;
                                fscanf(INP, "%s", el.buf);
                                il->RS[el.H1] = strtod(el.buf, nullptr);
                                if (errno != 0)
                                    IORESULT = -1;
                                break;
                            }
                            case 2: {
                                fscanf(INP, "%s", el.buf);
                                il->S[el.H1] = (int)strtol(el.buf, nullptr, 10);
                                if (errno != 0)
                                        IORESULT = -1;
                                break;
                            }
                            case 4: {
                                il->S[el.H1] = fgetc(INP);
                                if (0 > il->S[el.H1])
                                    IORESULT = -1;
                                break;
                            }
                        }
                    }
                    if (IORESULT != 0) {
                        il->PS = InterpLocal::PS::DATACHK;
                    }
                }
                CURPR->T--;
                break;
            }
            // op 28 outstr: cout << string: write the 0-terminated string at address [T] (X = 1) or the literal STAB[[T]..] ; pop.
            case 28: {
                if (el.IR.X == 1) {
                    el.H1 = il->S[CURPR->T]; // Pop the starting memory address
                    CURPR->T--;

                    while (il->S[el.H1] != 0) {
                        if (!OUTPUTFILE) {
                            OUTC(il->S[el.H1], STDOUT);
                        } else {
                            OUTC(il->S[el.H1], OUTP);
                        }
                        el.H1++; // Move to the next character in memory
                        il->CHRCNT++;
                        if (il->CHRCNT > LINELENG) {
                            il->PS = InterpLocal::PS::LNGCHK;
                        }
                    }
                }
                else {
                    // Old Logic ...
                    // write from string table
                    el.H1 = il->S[CURPR->T];
                    el.H2 = el.IR.Y;
                    CURPR->T--;
                    il->CHRCNT = il->CHRCNT + el.H1;
                    if (il->CHRCNT > LINELENG) {
                        il->PS = InterpLocal::PS::LNGCHK;
                    }
                    do
                    {
                        if (!OUTPUTFILE) {
                            OUTC(STAB[el.H2], STDOUT);
                        } else {
                            OUTC(STAB[el.H2], OUTP);
                        }
                        el.H1--;
                        el.H2++;
                        if (STAB[el.H2] == (char)10 || STAB[el.H2] == (char)13) {
                            il->CHRCNT = 0;
                        }
                    } while (el.H1 != 0);
                }
                break;
            }
            // op 29 outint: cout << value of type Y (int, bool, char) using the current width; pop.
            case 29: {  //  outwidth output formatted with WIDTH
                if (il->COUTWIDTH <= 0) {
                    il->CHRCNT = il->CHRCNT + il->FLD[el.IR.Y];
                    if (il->CHRCNT > LINELENG) {
                        il->PS = InterpLocal::PS::LNGCHK;
                    } else {
                        if (!OUTPUTFILE) {
                            switch (el.IR.Y) {
                                case 2: {
                                    OUTF(STDOUT, "%*d", il->FLD[2], il->S[CURPR->T]);
                                    break;
                                }
                                case 3: {
                                    OUTF(STDOUT, "%*s", il->FLD[3], (ITOB(il->S[CURPR->T]))? "TRUE" : "FALSE");
                                    break;
                                }
                                case 4: {
                                    if ((il->S[CURPR->T] < CHARL) || (il->S[CURPR->T] > CHARH)) {
                                        il->PS = InterpLocal::PS::CHRCHK;
                                    } else {
                                        OUTF(STDOUT, "%*c",  il->FLD[4], (char)(il->S[CURPR->T]));
                                        if ((il->S[CURPR->T] == 10) || (il->S[CURPR->T] == 13)) {
                                            il->CHRCNT = 0;
                                        }
                                    }
                                    break;
                                }
                            }
                        } else {
                            switch (el.IR.Y) {
                                case 2: {
                                    OUTF(OUTP, "%*d", il->FLD[2], il->S[CURPR->T]);
                                    break;
                                }
                                case 3: {
                                    OUTF(OUTP, "%*s", il->FLD[3], (ITOB(il->S[CURPR->T]))? "true" : "false");
                                    break;
                                }
                                case 4: {
                                    if ((il->S[CURPR->T] < CHARL) || (il->S[CURPR->T] > CHARH)) {
                                        il->PS = InterpLocal::PS::CHRCHK;
                                    } else {
                                        OUTF(OUTP, "%*c",  il->FLD[4], char(il->S[CURPR->T]));
                                        if ((il->S[CURPR->T] == 10) || (il->S[CURPR->T] == 13)) {
                                            il->CHRCNT = 0;
                                        }
                                    }
                                    break;
                                }
                            }
                        }
                    }
                } else {
                    il->CHRCNT = il->CHRCNT + il->COUTWIDTH;
                    el.H1 = il->S[CURPR->T];
                    if (il->CHRCNT > LINELENG) {
                        il->PS = InterpLocal::PS::LNGCHK;
                    } else {
                        if (!OUTPUTFILE) {
                            switch (el.IR.Y) {
                                case 2: {
                                    OUTF(STDOUT, "%*d", il->COUTWIDTH, el.H1);
                                    break;
                                }
                                case 3: {
                                    OUTF(STDOUT, "%*s", il->COUTWIDTH, (ITOB(el.H1)) ? "true" : "false");
                                    break;
                                }
                                case 4: {
                                    if ((el.H1 < CHARL) || (el.H1 > CHARH)) {
                                        il->PS = InterpLocal::PS::CHRCHK;
                                    } else {
                                        OUTF(STDOUT, "%*c", il->COUTWIDTH, (char)el.H1);
                                        if ((el.H1 == 10) || (el.H1 == 13)) {
                                            il->CHRCNT = 0;
                                        }
                                    }
                                    break;
                                }
                            }
                        } else {
                            switch (el.IR.Y) {
                                case 2: {
                                    OUTF(OUTP, "%*d", il->COUTWIDTH, el.H1);
                                    break;
                                }
                                case 3: {
                                    OUTF(OUTP, "%*s", il->COUTWIDTH, (ITOB(el.H1)) ? "true" : "false");
                                    break;
                                }
                                case 4: {
                                    if ((el.H1 < CHARL) || (el.H1 > CHARH)) {
                                        il->PS = InterpLocal::PS::CHRCHK;
                                    } else {
                                        OUTF(OUTP, "%*c", il->COUTWIDTH, (char)el.H1);
                                        if ((el.H1 == 10) || (el.H1 == 13)) {
                                            il->CHRCNT = 0;
                                        }
                                    }
                                    break;
                                }
                            }
                        }
                    }
                }
                CURPR->T--;
                il->COUTWIDTH = -1;
                break;
            }
            // op 30 setwidth/prec: Pop [T] into the output width (Y = 1) or precision (setw, setprecision).
            case 30: {  // pop and set out width or out prec
                if (el.IR.Y == 1) {
                    il->COUTWIDTH = il->S[CURPR->T];
                } else {
                    il->COUTPREC = il->S[CURPR->T];
                }
                CURPR->T = CURPR->T - 1;
                break;
            }
            // op 37 outreal: cout << float [T] with the current width and precision; pop.
            case 37: {  // out real with prec/width or none
                el.RH1 = il->RS[CURPR->T];
                if (el.RH1 < 1) {
                    el.H2 = 0;
                } else {
                    el.H2 = 1 + (int)std::floor(std::log(std::fabs(el.RH1))/el.log10);
                }
                if (il->COUTWIDTH <= 0) {
                    el.H1 = il->FLD[1];
                } else {
                    el.H1 = il->COUTWIDTH;
                }
                if ((il->COUTPREC > 0) && (il->COUTPREC+3 < el.H1)) {
                    el.H1 = il->COUTPREC+3;
                }
                il->CHRCNT = il->CHRCNT +el. H1;
                if (il->CHRCNT > LINELENG) {
                    il->PS = InterpLocal::PS::LNGCHK;
                } else {
                    if (!OUTPUTFILE) {
                        if (il->COUTPREC <= 0) {
                            OUTF(STDOUT, "%*f", el.H1, el.RH1);
                        } else {
                            if (il->COUTWIDTH <= 0) {
                                OUTF(STDOUT, "%*.*f", il->COUTPREC + 3, il->COUTPREC - el.H2, el.RH1);
                            } else {
                                OUTF(STDOUT, "%*.*f", il->COUTWIDTH, il->COUTPREC - el.H2, el.RH1);
                            }
                        }
                    } else {
                        if (il->COUTPREC <= 0) {
                            OUTF(OUTP, "%*f", el.H1, el.RH1);
                        } else {
                            if (il->COUTWIDTH <= 0) {
                                OUTF(OUTP, "%*.*f", il->COUTPREC + 3, il->COUTPREC - el.H2, el.RH1);
                            } else {
                                OUTF(OUTP, "%*.*f", il->COUTWIDTH, il->COUTPREC - el.H2, el.RH1);
                            }
                        }
                    }
                }
                CURPR->T = CURPR->T - 1;
                il->COUTWIDTH = -1;
                break;
            }
            // op 63 outendl: cout << endl.
            case 63: { // write endl
                if (!OUTPUTFILE) {
                    OUTC('\n', STDOUT);
                } else {
                    OUTC('\n', OUTP);
                }
                il->LNCNT = il->LNCNT + 1;
                il->CHRCNT = 0;
                if (il->LNCNT > LINELIMIT) {
                    il->PS = InterpLocal::PS::LINCHK;
                }
                break;
            }
            default:
                break;
        }
    }
}
