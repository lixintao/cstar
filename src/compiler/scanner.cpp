// scanner.cpp -- C* compiler: the scanner (lexical analysis).
//
// INSYMBOL reads the next symbol (token) of the source program into the globals SY
// (its kind), ID (an identifier, upper case, ALNG characters), INUM, RNUM (numbers)
// and the string table.  NEXTCH reads characters, from the program (MAINNEXTCH,
// which also writes the listing file) or from an include file (ALTNEXTCH);
// INCLUDEDIRECTIVE opens an include file.
#include <iostream>
#include <cstdio>
#include <string>
#include <cmath>
#include <cstdlib>
#include <cstring>

#include "cs_global.h"
#include "cs_compile.h"
#include "cs_errors.h"
#include "compiler_internal.h"

namespace Cstar
{
    std::string FILENAME;
    struct IncludeStack
    {
        FILE *inc;
        std::string fname;
        int line;           // number of the line last read, for error messages
    };
    struct InsymbolLocal
    {
        int I, J, K, E;
        bool ISDEC;
    };
    static const int maxiStack = 10;
    static struct IncludeStack iStack[maxiStack];
    static int iStackIndex = -1;
    // True while the scanner reads an #include file.
    bool inCLUDEFLAG()
    {
        return iStackIndex >= 0;
    }
    // the include file being read and its current line,
    // so that ERROR can show where in a header the error is.
    void INCLUDEPOSITION(std::string &NAME, int &LINENUM)
    {
        NAME = (iStackIndex >= 0) ? iStack[iStackIndex].fname : std::string("");
        LINENUM = (iStackIndex >= 0) ? iStack[iStackIndex].line : 0;
    }
    static bool console_list = false;
    // Echo the source lines to the screen while compiling (-l option).
    void showConsoleList(bool flg)
    {
        console_list = flg;
    }
    // True at the end of the command line.
    static bool eoln(FILE *inf)
    {
        int ch;
        bool eln = false;
        ch = fgetc(inf);
        if (ch >= 0)
        {
            if (ch == '\r')
            {
                // (*SRC).ignore();
                ch = fgetc(inf);
                eln = true;
            }
            if (ch == '\n')
            {
                ch = fgetc(inf);
                eln = true;
            }
            if (ch >= 0)
                ungetc(ch, inf);
            else
                eln = true;
        }
        else
            eln = true;
        return eln;
    }

    // Open the file named in an #include.  The folders searched, in order: the current
    // folder (so a header next to the program wins), the
    // folder of the program file, the folder named by the environment variable
    // CSTAR_INCLUDE, and the include folder next to the cstar program (then that folder
    // itself).  So students need not copy stdlib.h, mpi.h, ... next to every program.
    static FILE *OPENINCLUDE(const std::string &NAME)
    {
        std::vector<std::string> dirs;
        FILE *f = fopen(NAME.c_str(), "r");
        if (f != nullptr || NAME.empty() || NAME[0] == '/' || NAME[0] == '\\')
            return f;
        std::string prog(FNAME);
        size_t cut = prog.find_last_of("/\\");
        if (cut != std::string::npos)
            dirs.push_back(prog.substr(0, cut + 1));
        const char *env = getenv("CSTAR_INCLUDE");
        if (env != nullptr && *env != '\0')
            dirs.push_back(std::string(env) + "/");
        if (!EXEDIR.empty())
        {
            dirs.push_back(EXEDIR + "include/");
            dirs.push_back(EXEDIR + "../include/");   // cstar in build/, headers in include/
            dirs.push_back(EXEDIR);
        }
        for (const std::string &d : dirs)
        {
            f = fopen((d + NAME).c_str(), "r");
            if (f != nullptr)
                return f;
        }
        return nullptr;
    }
    // Push FILENAME on the include stack and continue reading from it (both #include forms).
    static void OPENINCLUDEFILE()
    {
        if (++iStackIndex == maxiStack)
        {
            ERROR(149);  // File Error
        }
        else
        {
            INSRC = OPENINCLUDE(FILENAME);
            if (!INSRC)
            {
                --iStackIndex;
                ERROR(150);  // Include File Error
            }
            else
            {
                if (FILENAME == "mpi.h" || FILENAME == "MPI.H")
                    MPIMODE = true;
                iStack[iStackIndex].fname = FILENAME;
                iStack[iStackIndex].inc = INSRC;
                iStack[iStackIndex].line = 0;
                if (iStackIndex == 0)
                {
                    SAVESYMCNT = SYMCNT;
                    SAVEXECNT = EXECNT;
                }
                INSYMBOL();
            }
        }
    }
    // Handle "#include <name>" or "#include "name"": open the header (in the program folder or the
    // C* include folder) and read from it until it ends; include files can be nested.
    void INCLUDEDIRECTIVE()
    {
        int LENG;
        // #include "name" reads a file of C* source, such
        // as a library of functions written earlier, just like #include <name>.  The quoted
        // name is read character by character here, because INSYMBOL would turn it into a
        // string constant.  Both forms search the same folders (OPENINCLUDE).
        while (CH == ' ')
            NEXTCH();
        if (CH == '"')
        {
            FILENAME = "";
            NEXTCH();
            while (CH != '"' && CH != (char) 28 && (int) FILENAME.size() <= FILMAX)
            {
                FILENAME += CH;
                NEXTCH();
            }
            if (CH != '"')
            {
                ERROR(6);  // Syntax Error
                return;
            }
            NEXTCH();           // past the closing quote
            OPENINCLUDEFILE();
            return;
        }
        INSYMBOL();
        if (SY == LSS)
        {
            FILENAME = "";
            LENG = 0;
            //        (CH == '\\' || CH == '.' || CH == '_' || CH == ':')) && (LENG <= FILMAX))
            while ((std::isalnum(CH) || CH == '/' ||
                    CH == '\\' || CH == '.' || CH == '_' || CH == ':') && (LENG <= FILMAX))
            {
                FILENAME += CH;
                LENG = LENG + 1;
                NEXTCH();
            }
            INSYMBOL();
            if (SY == GTR || SY == GRSEMI)
            {
                OPENINCLUDEFILE();
            } else ERROR(6);  // Syntax Error
        } else ERROR(6);  // Syntax Error
    }
    // Get the next character CH of the program file into CH, reading and listing a new line when
    // the current one is used up.  The code address of each line is recorded in LOCATION (for
    // breakpoints, profiles and error lines).
    void MAINNEXTCH()
    {
        if (CC == LL)
        {
            // end of the buffered line
            // read and buffer another line
            if (feof(SRC))
            {
                CH = (char) (28);
                goto label37;
            }
            if (ERRPOS != 0)
            {
                if (console_list)
                    fputc('\n', STDOUT);
                fputc('\n', LIS);
                ERRPOS = 0;
            }
            if (LNUM > 0)
            {
                if (LOCATION[LNUM] == LC && EXECNT > 0)
                {
                    EMIT(6);  // noop
                }
            }
            LNUM++;
            SYMCNT = 0;
            EXECNT = 0;
            if (console_list)
               fprintf(STDOUT, "%5d ", LNUM);
            fprintf(LIS, "%5d ", LNUM);
            LOCATION[LNUM] = LC;
            BREAKALLOW[LNUM] = OKBREAK;
            LL = 0;
            CC = 0;
            while (!eoln(SRC))
            {
                // Characters beyond LINE's capacity are listed but not compiled.
                if (LL < LLNG - 1)
                    LL++;
                CH = (char)fgetc(SRC);
                if (console_list)
                    fputc(CH, STDOUT);
                fputc(CH, LIS);
                if (CH == 9)
                {
                    CH = ' ';
                }
                LINE[LL] = CH;
            }
            if (console_list)
                fputc('\n', STDOUT);
            fputc('\n', LIS);
            LL++;
            LINE[LL] = ' ';
        }
        CC++;
        CH = LINE[CC];
        label37:;
    }

    // Get the next character CH from the current #include file; at its end return to the file that
    // included it.
    void ALTNEXTCH()
    {
        if (CC2 == LL2)
        {
            if (feof(INSRC))
            {
                fclose(INSRC);
                if (--iStackIndex < 0)
                {
                    INSRC = nullptr;
                    EXECNT = SAVEXECNT;
                    SYMCNT = SAVESYMCNT;
                    MAINNEXTCH();
                    return;
                }
                INSRC = iStack[iStackIndex].inc;
                FILENAME = iStack[iStackIndex].fname;
            }
            LL2 = 0;
            CC2 = 0;
            iStack[iStackIndex].line++;
            while (!eoln(INSRC))
            {
                if (LL2 < LLNG - 1)   // see MAINNEXTCH: never write past LINE2
                    LL2++;
                CH = (int) fgetc(INSRC);
                if (CH == '\x09')
                {
                    CH = ' ';
                }
                LINE2[LL2] = CH;
            }
            LL2++;
            LINE2[LL2] = ' ';
        }
        CC2++;
        CH = LINE2[CC2];
    }

    // Get the next source character into CH, from the include file or the program file.
    // inCLUDEFLAG() says which: ALTNEXTCH reads the include file, MAINNEXTCH the program.
    void NEXTCH()
    {
        if (inCLUDEFLAG())
        {
            ALTNEXTCH();
        } else
        {
            MAINNEXTCH();
        }
    }

    // scan the rest of a floating-point literal and convert it with strtod, so
    // that every digit counts and the integer part may exceed the int range.
    //   INTPART  the digits before the decimal point (already read)
    //   HASDOT   true when CH is the first character after the decimal point
    // Accepts an exponent written with E or e, and sets SY = REALCON and RNUM.
    void FRACTION(const char *INTPART, bool HASDOT)
    {
        char TEXT[80];
        int N = 0;
        for (const char *P = INTPART; *P != 0 && N < 60; P++)
            TEXT[N++] = *P;
        if (N == 0)
            TEXT[N++] = '0';
        if (HASDOT)
        {
            TEXT[N++] = '.';
            while (isdigit(CH))
            {
                if (N < 70) TEXT[N++] = CH;
                NEXTCH();
            }
        }
        if (CH == 'E' || CH == 'e')
        {
            TEXT[N++] = 'e';
            NEXTCH();
            if (CH == '+' || CH == '-')
            {
                TEXT[N++] = CH;
                NEXTCH();
            }
            while (isdigit(CH))
            {
                if (N < 78) TEXT[N++] = CH;
                NEXTCH();
            }
        }
        TEXT[N] = 0;
        SY = REALCON;
        RNUM = strtod(TEXT, NULL);
        if (std::isinf(RNUM))
        {
            ERROR(21);  // Number too big
            RNUM = 0.0;
        }
    }

    // True for an octal digit.
    static bool isoctal(char ch)

    {

        return ch >= '0' && ch <= '7';

    }

    // Read the character after a backslash in a char or string literal (\n, \t, \0, \ooo, ...).
    char ESCAPECHAR()
    {
        char result;
        if (isoctal(CH))
        {
            int val = 0;
            while (isoctal(CH))
            {
                val = val * 8 + (CH - '0');
                NEXTCH();
            }
            if (val >= 128) ERROR(24);  // Illegal character
            result = (char)val;
        }
        else
        {
            switch (CH)
            {
                case 'a': result = 7; break;
                case 'b': result = 8; break;
                case 'f': result = 12; break;
                case 'n': result = 10; break;
                case 'r': result = 13; break;
                case 't': result = 9; break;
                case 'v': result = 11; break;
                case '\\': case '?': case '\'': case '"': result = CH; break;
                default: ERROR(132); result = CH; break;  // bad escape
            }
            NEXTCH(); // Always advance past the escape character
        }
        return result;
    }

    // The scanner: read the next symbol of the program into SY (with its value in ID, INUM, RNUM
    // or the string table), skipping blanks, comments and preprocessor lines.
    // How it works.  CH is always the next character not yet used (one character of lookahead).
    // Skip blanks, then decide by CH:
    //   letter, _ or #  collect the word, upper case, in ID; binary search in KEY: a keyword
    //                   (SY = KSY[k]) or a name (SY = IDENT)
    //   digit           INTCON with INUM (decimal, octal 0..., hexadecimal 0x...), or REALCON with
    //                   RNUM when a point or an exponent follows (FRACTION)
    //   '  "            CHARCON (INUM = its code); STRNG (characters in STAB[INUM..INUM+SLENG-1])
    //   < > = ! + ...   the longest operator that matches: "<<<" before "<<" before "<"
    //   other           the one-character symbol SPS[CH]
    // Comments and CUDA words without meaning in the simulator (__device__ ...) jump back to label1
    // and scan the next symbol.  At the end SYMCNT and EXECNT count the symbols of the line.
    void INSYMBOL()
    {
        struct InsymbolLocal nl = {0, 0, 0, 0, false};
        label1:
        while (CH == ' ')
            NEXTCH();
        if (isalpha(CH) || CH == '#' || CH == '_')
        {
            nl.K = -1;
            strcpy(ID, "              ");
            std::string FULLNAME, SOURCENAME;   // the whole identifier (see LONGNAME)
            do
            {
                SOURCENAME += CH;
                if (islower(CH))
                {
                    CH = toupper(CH);
                }
                FULLNAME += CH;
                if (nl.K < ALNG - 1)
                {
                    nl.K++;
                    ID[nl.K] = CH;
                }
                else
                {
                }
                NEXTCH();
            }
            while (isalnum(CH) || CH == '_');
            nl.I = 1;
            nl.J = NKW;
            do
            {
                nl.K = (nl.I + nl.J) / 2;
                nl.E = strcmp(ID, KEY[nl.K]);
                if (nl.E < 0)
                {
                    nl.J = nl.K - 1;
                }
                else if (nl.E > 0)
                {
                    nl.I = nl.K + 1;
                }
                else
                    break;
            } while (nl.I <= nl.J);
            SY = (nl.E == 0) ? KSY[nl.K] : IDENT;
            if (SY == IDENT && FULLNAME.size() > ALNG)
            {
                LONGNAME(ID, FULLNAME);
                SOURCENAMES()[std::string(ID, ALNG)] = SOURCENAME;
            }
            if (SY == CUSKIPSY)   // __device__, __host__, ...: nothing to do in C*
                goto label1;
            if (MPIMODE && (NONMPISYS[SY] == 1))
            {
                ERROR(145);  // MPI Errror
            }
        }
        else if (isdigit(CH))
        {
            char DIGITS[64];    // decimal digits of the literal, for FRACTION
            int NDIGITS = 0;
            DIGITS[0] = 0;
            nl.K = 0;
            INUM = 0;
            nl.ISDEC = true;
            SY = INTCON;
            if (CH == '0')
            {
                nl.ISDEC = false;
                NEXTCH();
                if (CH == 'X' || CH == 'x')
                {
                    NEXTCH();
                    while (isxdigit(CH))
                    {
                        if (nl.K <= KMAX)
                        {
                            INUM = INUM * 16;
                            if (isdigit(CH))
                            {
                                INUM += CH - '0';
                            } else if (isupper(CH))
                            {
                                INUM += CH - 'A' + 10;
                            } else if (islower(CH))
                            {
                                INUM += CH - 'a' + 10;
                            }
                        }
                        nl.K++;
                        NEXTCH();
                    }
                } else
                {
                    while (isdigit(CH))
                    {
                        if (nl.K <= KMAX)
                        {
                            INUM = INUM * 8 + CH - '0';
                        }
                        nl.K++;
                        NEXTCH();
                    }
                }
            } else
            {
                // keep the digits as text; a literal followed by '.' or an
                // exponent is a float, and only an integer literal is range-checked.
                long long VALUE = 0;
                do
                {
                    if (NDIGITS < 60)
                    {
                        DIGITS[NDIGITS++] = CH;
                    }
                    if (VALUE <= NMAX)
                    {
                        VALUE = VALUE * 10 + CH - '0';
                    }
                    nl.K++;
                    NEXTCH();
                } while (isdigit(CH));
                DIGITS[NDIGITS] = 0;
                INUM = (VALUE > NMAX) ? NMAX + 1 : (int)VALUE;   // checked below
            }
            if (nl.ISDEC || INUM == 0)
            {
                if (CH == '.')
                {
                    NEXTCH();
                    if (CH == '.')
                    {
                        CH = ':';
                    } else
                    {
                        FRACTION(DIGITS, true);
                    }
                } else if (CH == 'E' || CH == 'e')
                {
                    FRACTION(DIGITS, false);
                }
            }
            if (SY == INTCON && (nl.K > KMAX || abs(INUM) > NMAX))
            {
                ERROR(21);  // Number too big
                INUM = 0;
                nl.K = 0;
            }
        }
        else if (CH == '<')
        {
            NEXTCH();
            if (CH == '=')
            {
                SY = LEQ;
                NEXTCH();
            } else if (CH == '>')
            {
                SY = NEQ;
                NEXTCH();
            } else if (CH == '<')
            {
                SY = OUTSTR;
                NEXTCH();
                if (CH == '<')
                {
                    SY = CULFTSY;
                    NEXTCH();
                }
            } else
            {
                SY = LSS;
            }
        }
        else if (CH == '=')
        {
            NEXTCH();
            if (CH == '=')
            {
                SY = EQL;
                NEXTCH();
            } else
            {
                SY = BECOMES;
            }
        }
        else if (CH == '!')
        {
            NEXTCH();
            if (CH == '=')
            {
                SY = NEQ;
                NEXTCH();
            } else
            {
                SY = NOTSY;
            }
        }
        else if (CH == '&')
        {
            NEXTCH();
            if (CH == '&')
            {
                SY = ANDSY;
                NEXTCH();
            } else if (CH == ' ')
            {
                SY = BITANDSY;
            } else
            {
                SY = ADDRSY;
            }
        }
        else if (CH == '|')
        {
            NEXTCH();
            if (CH == '|')
            {
                SY = ORSY;
                NEXTCH();
            } else
            {
                SY = BITINCLSY;
            }
        }
        else if (CH == '>')
        {
            NEXTCH();
            if (CH == '=')
            {
                SY = GEQ;
                NEXTCH();
            } else if (CH == '>')
            {
                SY = INSTR;
                NEXTCH();
                if (CH == '>')
                {
                    SY = CURGTSY;
                    NEXTCH();
                }
            } else if (CH == ';')
            {
                SY = GRSEMI;
                NEXTCH();
            } else
            {
                SY = GTR;
            }
        }
        else if (CH == '+')
        {
            NEXTCH();
            if (CH == '+')
            {
                SY = INCREMENT;
                NEXTCH();
            } else if (CH == '=')
            {
                SY = PLUSEQ;
                NEXTCH();
            } else
            {
                SY = PLUS;
            }
        }
        else if (CH == '-')
        {
            NEXTCH();
            if (CH == '-')
            {
                SY = DECREMENT;
                NEXTCH();
            } else if (CH == '>')
            {
                SY = RARROW;
                NEXTCH();
            } else if (CH == '=')
            {
                SY = MINUSEQ;
                NEXTCH();
            } else
            {
                SY = MINUS;
            }
        } else if (CH == '.')
        {
            NEXTCH();
            if (CH == '.')
            {
                SY = COLON;
                NEXTCH();
            } else if (isdigit(CH))
            {
                INUM = 0;
                nl.K = 0;
                FRACTION("", true);
            } else
            {
                SY = PERIOD;
            }
        } else if (CH == '\'') {
            NEXTCH();
            if (CH == '\'')
            {
                ERROR(38);  // String Empty
                SY = CHARCON;
                INUM = 0;
            } else
            {
                if (SX + 1 == SMAX)
                {
                    FATAL(3);  // table full: strings
                }
                if (CH == '\\')
                {
                    NEXTCH();
                    STAB[SX] = ESCAPECHAR();
                } else
                {
                    STAB[SX] = CH;
                    NEXTCH();
                }

                SY = CHARCON;
                INUM = (unsigned char)STAB[SX];
                SX++;

                if (CH == '\'')
                {
                    NEXTCH();
                } else
                {
                    ERROR(130);  // expected: '
                }
            }
        }

        else if (CH == '"') {
            nl.K = 0;
            NEXTCH(); // Read first character inside the string
            label4:
            if (CH == '"')
            {
                NEXTCH();
                if (CH != '"')
                {
                    goto label5;
                }
            }
            if (SX + nl.K == SMAX)
            {
                FATAL(3);  // table full: strings
            }
            if (CH == '\\')
            {
                NEXTCH();
                STAB[SX + nl.K] = ESCAPECHAR();
            } else
            {
                STAB[SX + nl.K] = CH;
                NEXTCH();
            }
            nl.K++;
            if (CC == 1)
            {
                nl.K = 0;
            } else
            {
                goto label4;
            }

            label5:
            if (nl.K == 0)
            {
                ERROR(38);  // String Empty
                SY = CHARCON;
                INUM = 0;
            } else
            {
                SY = STRNG;
                INUM = SX;
                SLENG = nl.K;
                SX += nl.K;
            }
        }

        else if (CH == '/')
        {
            NEXTCH();
            if (CH == '*')
            {
                NEXTCH();
                do
                {
                    while (CH != '*' && CH != char(28))
                    {
                        NEXTCH();
                    }
                    NEXTCH();
                } while (CH != '/' && CH != char(28));
                if (CH == char(28))
                {
                    if (console_list)
                        fprintf(STDOUT, "\n\n FAILURE TO END A COMMENT\n");
                    fprintf(LIS, "\n\n FAILURE TO END A COMMENT\n");
                    ERRORMSG();
                    FATALERROR = true;
                    ERROREXIT();
                }
                NEXTCH();
                goto label1;
            } else if (CH == '=')
            {
                SY = RDIVEQ;
                NEXTCH();
            } else
            {
                SY = RDIV;
            }
        } else if (CH == '?')
        {
            NEXTCH();
            if (CH == '?')
            {
                SY = DBLQUEST;
                NEXTCH();
            } else
            {
                SY = QUEST;
            }
        } else if (CH == '*')
        {
            NEXTCH();
            if (CH == '=')
            {
                SY = TIMESEQ;
                NEXTCH();
            } else
            {
                SY = TIMES;
            }
        } else if (CH == '%')
        {
            NEXTCH();
            if (CH == '=')
            {
                SY = IMODEQ;
                NEXTCH();
            } else
            {
                SY = IMOD;
            }
        } else if (CH == '(' || CH == ')' || CH == ':' || CH == ',' || CH == '[' || CH == ']' || CH == ';' ||
                   CH == '@' ||
                   CH == '{' || CH == '}' || CH == '~' || CH == '^')
        {
            SY = SPS[CH];
            NEXTCH();
        } else if (CH == char(28))
        {
            SY = EOFSY;
            EOFCOUNT++;
            if (EOFCOUNT > 5)
            {
                if (console_list)
                    fprintf(STDOUT, "\n\n PROGRAM INCOMPLETE\n");
                fprintf(LIS, "\n\n PROGRAM INCOMPLETE\n");
                ERRORMSG();
                FATALERROR = true;
                ERROREXIT();
            }
        } else
        {
            ERROR(24);  // Illegal character
            NEXTCH();
            goto label1;
        }
        SYMCNT++;
        if (EXECSYS[SY] == 1)
        {
            EXECNT++;
        }
        if (SY == UNIONSY)
        {
            ERROR(154);  // No Union Type Allowed
        }
        if (SY == ENUMSY)
        {
            ERROR(155);  // No Enumeration Allowed
        }
        if (SY == BITCOMPSY || SY == BITANDSY || SY == BITXORSY || SY == BITINCLSY)
        {
            ERROR(156);  // No Bitwise Ops Allowed
        }
    }

}
