// variables.cpp -- C* simulator commands that show program variables.
//
// GETVAR reads a variable reference typed in a command (WRITE x, TRACE a[3],
// ...) and finds its memory location; PARTWRITE and its helpers (ARRAYWRITE,
// RECORDWRITE, CHANNELWRITE, SCALARWRITE, PNTWRITE) print the value of a variable
// of any type; WRMPIBUF prints the MPI message buffers of a processor.
#include "interp_internal.h"

namespace Cstar
{
    // Read the [index], .field and ->field parts of a variable named in a command.
    void QUALIFY(InterpLocal *il)
    {
        int J;
        L50:;
        while (CH == '[' || CH == '-' || CH == '.')
        {
            REMOVEBL();
            if (CH == '[')
            {
                if (il->TYP != ARRAYS)
                {
                    std::cout << "INDEX OF NONARRAY TYPE" << std::endl;
                    il->ERR = true;
                    goto L50;
                } else
                {
                    do
                    {
                        NEXTCHAR();
                        il->INX = NUM(il);
                        if (il->INX == -1 || il->TYP != ARRAYS)
                        {
                            std::cout << "Error in Array Index" << std::endl;
                            il->ERR = true;
                            goto L50;
                        }
                        if (ATAB[il->REF].INXTYP != INTS)
                        {
                            std::cout << "Only Integer Indices Allowed" << std::endl;
                            il->ERR = true;
                            goto L50;
                        }
                        J = ATAB[il->REF].LOW;
                        if (il->INX < J)
                        {
                            std::cout << "Index Too Low" << std::endl;
                            il->ERR = true;
                            goto L50;
                        }
                        il->ADR = il->ADR + (il->INX - J) * ATAB[il->REF].ELSIZE;
                        il->TYP = ATAB[il->REF].ELTYP;
                        il->REF = ATAB[il->REF].ELREF;
                        REMOVEBL();
                    } while (CH == ',');
                    if (CH == ']')
                    {
                        NEXTCHAR();
                    }
                }
            } else if (CH == '.')
            {
                NEXTCHAR();
                if (il->TYP != RECS || !INWORD())
                {
                    std::cout << "Error in Record Component" << std::endl;
                    il->ERR = true;
                    goto L50;
                } else
                {
                    A = il->REF;
                    strcpy(TAB[0].NAME, ID);
                    while (strcmp(TAB[A].NAME, ID) != 0)
                    {
                        A = TAB[A].LINK;
                    }
                    if (A == 0)
                    {
                        std::cout << "Struct Component Not Found" << std::endl;
                        il->ERR = true;
                        goto L50;
                    } else
                    {
                        il->ADR = il->ADR + TAB[A].ADR;
                        il->TYP = TAB[A].TYP;
                        il->REF = TAB[A].REF;
                    }
                }
            } else if (CH == '-')
            {
                NEXTCHAR();
                if (CH != '>')
                {
                    std::cout << "Invalid Character in Command" << std::endl;
                    il->ERR = true;
                } else if (il->TYP != PNTS)
                {
                    std::cout << "Nonpointer Variable Cannot Have ->" << std::endl;
                    il->ERR = true;
                } else if (il->S[il->ADR] == 0)
                {
                    std::cout << "Pointer is NULL" << std::endl;
                    il->ERR = true;
                    goto L50;
                } else
                {
                    il->TYP = CTAB[il->REF].ELTYP;
                    il->REF = CTAB[il->REF].ELREF;
                    il->ADR = il->S[il->ADR];
                    CH = '.';
                }
            }
        }
        std::cout << std::endl;
    }
    // Count an output line of a long display; every 200 lines ask whether to continue.
    bool INCRLINE(InterpLocal *il)
    {
        bool rtn;
        rtn = false;
        il->LINECNT = il->LINECNT + 1;
        if (il->LINECNT > 200)
        {
            std::cout << std::endl;
            std::cout << "  Do you want to see more MPI Buffer Data? (Y or N): ";
            char input;
            input = (char)std::getc(stdin);
            if (!INWORD())
            {
                rtn = true;
            } else if (input == 'Y')
            {
                il->LINECNT = 0;
            } else
            {
                rtn = true;
            }
        }
        return rtn;
    }
    // Print the elements of an array variable.
    void ARRAYWRITE(struct PartwriteLocal *pl)
    {
        int I, J, STADR;
        InterpLocal *il;
        il = pl->il;
        STADR = pl->PADR;
        std::cout << "ARRAY" << std::endl;
        il->LINECNT = il->LINECNT + 1;
        for (I = ATAB[pl->PREF].LOW; I <= ATAB[pl->PREF].HIGH; I++)
        {
            if (!pl->DONE)
            {
                for (J = 1; J <= pl->START - 1; J++)
                {
                    std::cout << " ";
                }
                std::cout << I << "-->";
                PARTWRITE(il, pl->START + 9, ATAB[pl->PREF].ELTYP, ATAB[pl->PREF].ELREF, STADR, pl->DONE);
                STADR = STADR + ATAB[pl->PREF].ELSIZE;
            }
        }
    }
    // Print the fields of a struct variable.
    void RECORDWRITE(PartwriteLocal *pl)
    {
        int SAVEREF[20 + 1];
        int NUMREF, I, J, K, L, STADR;
        ALFA TNAME;
        InterpLocal *il;
        il = pl->il;
        NUMREF = 2;
        J = pl->PREF;
        SAVEREF[1] = pl->PREF;
        while (TAB[J].LINK != 0)
        {
            J = TAB[J].LINK;
            SAVEREF[NUMREF] = J;
            NUMREF = NUMREF + 1;
            if (NUMREF > 20)
            {
                std::cout << "Struct Has Too Many Components" << std::endl;
                goto L90;
            }
        }
        STADR = pl->PADR;
        std::cout << "  STRUCT" << std::endl;
        il->LINECNT = il->LINECNT + 1;
        for (I = NUMREF - 1; I >= 1; I--)
        {
            for (J = 1; J <= pl->START - 5; J++)
            {
                std::cout << " ";
            }
            strcpy(TNAME, TAB[SAVEREF[I]].NAME);
            for (K = 0; K <= ALNG - 1; K++)
            {
                if (TNAME[ALNG] == ' ')
                {
                    for (L = ALNG; L >= 2; L--)
                    {
                        TNAME[L] = TNAME[L - 1];
                    }
                    TNAME[1] = ' ';
                }
            }
            std::cout << TNAME << ": ";
            PARTWRITE(il, pl->START + 12, il->TYP, il->REF, STADR, pl->DONE);
            if (pl->DONE)
            {
                goto L90;
            }
            STADR = STADR + TAB[SAVEREF[I]].SIZE;
        }
        L90:
        std::cout << std::endl;
    }
    // Print the messages waiting in a stream variable.
    void CHANNELWRITE(PartwriteLocal *pl)
    {
        int CNUM, PNT, I, TSADR;
        bool EMPTY;
        InterpLocal *il = pl->il;
        CNUM = il->S[pl->PADR];
        EMPTY = CNUM == 0;
        if (EMPTY)
        {
            std::cout << "STREAM IS EMPTY" << std::endl;
            pl->DONE = INCRLINE(il);
        } else
        {
            if (!EMPTY)
            {
                EMPTY = il->CHAN[CNUM].SEM == 0;
            }
            if (EMPTY)
            {
                std::cout << "STREAM IS EMPTY" << std::endl;
                pl->DONE = INCRLINE(il);
            } else
            {
                PNT = il->CHAN[CNUM].HEAD;
                std::cout << "STREAM" << std::endl;
                il->LINECNT = il->LINECNT + 1;
                while (PNT != 0 && !pl->DONE)
                {
                    for (I = 1; I <= pl->START - 1; I++)
                    {
                        std::cout << " ";
                    }
                    if (il->DATE[PNT] <= il->CLOCK + TIMESTEP || TOPOLOGY == SHAREDSY)
                    {
                        std::cout << "     >";
                    } else
                    {
                        std::cout << "   **>";
                    }
                    switch (ATAB[pl->PREF].ELTYP)
                    {
                        case RECS:
                        case ARRAYS:
                            PARTWRITE(il, pl->START + 7, ATAB[pl->PREF].ELTYP, ATAB[pl->PREF].ELREF, il->VALUE[PNT], pl->DONE);
                            break;
                        case REALS:
                            std::cout << il->RVALUE[PNT] << std::endl;
                            break;
                        case INTS:
                            std::cout << il->VALUE[PNT] << std::endl;
                            break;
                        case BOOLS:
                            if (il->VALUE[PNT] == 0)
                            {
                                std::cout << "FALSE" << std::endl;
                            } else
                            {
                                std::cout << "TRUE" << std::endl;
                            }
                            break;
                        case CHARS:
                            std::cout << il->VALUE[PNT] << std::endl;
                            break;
                        case PNTS:
                            TSADR = FINDFRAME(il, 1);
                            il->S[TSADR] = il->VALUE[PNT];
                            PARTWRITE(il, pl->START + 7, ATAB[pl->PREF].ELTYP, ATAB[pl->PREF].ELREF, TSADR, pl->DONE);
                            break;
                        default:
                            break;
                    }
                    PNT = il->LINK[PNT];
                    TYPES typs = ATAB[pl->PREF].ELTYP;
                    if (typs == REALS || typs == INTS || typs == BOOLS || typs == CHARS)
                    {
                        pl->DONE = INCRLINE(il);
                    }
                }
            }
        }
    }
    // Print a simple value (int, float, char, bool).
    void SCALARWRITE(PartwriteLocal *pl)
    {
        InterpLocal *il = pl->il;
        switch (pl->PTYP)
        {
            case INTS:
                std::cout << il->S[pl->PADR] << std::endl;
                break;
            case REALS:
                if (il->S[pl->PADR] == 0)
                {
                    std::cout << 0 << std::endl;
                } else
                {
                    std::cout << il->RS[pl->PADR] << std::endl;
                }
                break;
            case BOOLS:
                if (il->S[pl->PADR] == 0)
                {
                    std::cout << "FALSE" << std::endl;
                } else
                {
                    std::cout << "TRUE" << std::endl;
                }
                break;
            case CHARS:
                std::cout << (char)il->S[pl->PADR] << std::endl;
                break;
            case LOCKS:
                if (il->S[pl->PADR] == 0)
                {
                    std::cout << "UNLOCKED" << std::endl;
                } else
                {
                    std::cout << "LOCKED" << std::endl;
                }
                break;
            default:
                break;
        }
        pl->DONE = INCRLINE(il);
    }
    // Print a pointer value.
    void PNTWRITE(PartwriteLocal *pl)
    {
        int I;
        InterpLocal *il = pl->il;
        if (il->S[pl->PADR] == 0)
        {
            std::cout << "NULL POINTER" << std::endl;
        } else
        {
            std::cout << "POINTER" << std::endl;
            il->LINECNT = il->LINECNT + 1;
            for (I = 1; I <= pl->START; I++)
            {
                std::cout << " ";
            }
            std::cout << "  TO   ";
            PARTWRITE(il, pl->START + 8, CTAB[pl->PREF].ELTYP, CTAB[pl->PREF].ELREF, il->S[pl->PADR], pl->DONE);
        }
    }
    // Print the value of a variable (or part of one) of any type at address START.
    void PARTWRITE(InterpLocal *il, int START, TYPES PTYP, INDEX PREF, int PADR, bool &DONE)
    {
        struct PartwriteLocal pl;
        pl.il = il;
        pl.START = START;
        pl.PTYP = PTYP;
        pl.PADR = PADR;
        pl.PREF = PREF;
        pl.DONE = DONE;
        if (!DONE)
        {
            if (START > 70)
            {
                fprintf(STDOUT, "\nData Has Too Many Levels of Structure\n");
                return;
            }
            switch (PTYP)
            {
                case ARRAYS:
                    ARRAYWRITE(&pl);
                    break;
                case RECS:
                    RECORDWRITE(&pl);
                    break;
                case CHANS:
                    CHANNELWRITE(&pl);
                    break;
                case PNTS:
                    PNTWRITE(&pl);
                    break;
                case INTS:
                case REALS:
                case BOOLS:
                case CHARS:
                case LOCKS:
                    SCALARWRITE(&pl);
                    break;
                default:
                    break;
            }
        }
    }
    // Print the MPI message buffers of processor PNUM.
    void WRMPIBUF(InterpLocal *il, int PNUM)
    {
        int PNT, I, BADR, COUNT, DATATYPE;
        bool EMPTY;
        EMPTY = il->CHAN[PNUM].SEM == 0;
        if (EMPTY)
        {
            std::cout << "MPI BUFFER IS EMPTY" << std::endl;
        } else
        {
            PNT = il->CHAN[PNUM].HEAD;
            il->LINECNT = 0;
            while (PNT != 0)
            {
                std::cout << std::endl;
                if (INCRLINE(il))
                {
                    goto L49;
                }
                if (il->DATE[PNT] <= il->CLOCK + TIMESTEP)
                {
                    std::cout << "   >";
                } else
                {
                    std::cout << " **>";
                }
                BADR = il->VALUE[PNT];
                COUNT = il->S[BADR];
                DATATYPE = il->S[BADR + 1];
                std::cout << "  Source: " << il->S[BADR + 2] << "  Tag: " << il->S[BADR + 3] << "  Datatype: ";
                switch (DATATYPE)
                {
                    case 1:
                        std::cout << "int";
                        break;
                    case 2:
                        std::cout << "float";
                        break;
                    case 3:
                        std::cout << "char";
                        break;
                }
                if (INCRLINE(il))
                {
                    goto L49;
                }
                if (INCRLINE(il))
                {
                    goto L49;
                }
                std::cout << "         DATA: ";
                if (COUNT == 1)
                {
                    switch (DATATYPE)
                    {
                        case 1:
                            std::cout << il->S[BADR + 4] << std::endl;
                            break;
                        case 2:
                            std::cout << il->RS[BADR + 4] << std::endl;
                            break;
                        case 3:
                            std::cout << (char)il->S[BADR + 4] << std::endl;
                            break;
                    }
                } else
                {
                    std::cout << std::endl;
                    if (INCRLINE(il))
                    {
                        goto L49;
                    }
                    for (I = BADR + 4; I <= BADR + 3 + COUNT; I++)
                    {
                        std::cout << "             " << I - BADR - 3 << "--> ";
                        switch (DATATYPE)
                        {
                            case 1:
                                std::cout << il->S[I] << std::endl;
                                break;
                            case 2:
                                std::cout << il->RS[I] << std::endl;
                                break;
                            case 3:
                                std::cout << (char)il->S[I] << std::endl;
                                break;
                        }
                        if (INCRLINE(il))
                        {
                            goto L49;
                        }
                    }
                }
                PNT = il->LINK[PNT];
            }
        }
        L49:;
    }
    // Read a variable reference from the command line (WRITE, TRACE) and find its address and type
    // in the current function or the globals.
    void GETVAR(InterpLocal *il) {
    PROCPNT KDES;
    int I, J;
    il->ERR = false;
    strcpy(il->PROMPT, "Process:  ");
    il->K = NUM(il);
    if (il->K < 0) {
        std::cout << "Invalid Process Number" << std::endl;
        il->ERR = true;
        goto L70;
    }
    if (!il->INITFLAG) {
        std::cout << "Must Run Program First" << std::endl;
        il->ERR = true;
        goto L70;
    }
    if (il->K == 0) {
        KDES = il->ACPHEAD->PDES;
        il->TEMP = true;
    } else {
        il->PTEMP = il->ACPHEAD;
        il->TEMP = false;
        do {
            if (il->PTEMP->PDES->PID == il->K && il->PTEMP->PDES->STATE != PROCESSDESCRIPTOR::STATE::TERMINATED) {
                il->TEMP = true;
                KDES = il->PTEMP->PDES;
            } else {
                il->PTEMP = il->PTEMP->NEXT;
            }
        } while (!il->TEMP && il->PTEMP != il->ACPHEAD);
    }
    if (!il->TEMP) {
        std::cout << "Invalid Process Number" << std::endl;
        std::cout << "Type Status Command to Get List of Processes" << std::endl;
        il->ERR = true;
        goto L70;
    }
    REMOVEBL();
    while (ENDFLAG) {
        std::cout << "Variable: ";
        READLINE();
        REMOVEBL();
    }
    for (J = 1; J <= NAMELEN; J++) {
        I = CC + J - 1;
        if (I <= LL) {
            il->VARNAME[J] = LINE[I];
        } else {
            il->VARNAME[J] = ' ';
        }
    }
    if (!INWORD()) {
        std::cout << "Error in Variable Name" << std::endl;
        il->ERR = true;
        goto L70;
    }
    il->LEVEL = LMAX;
    while (KDES->DISPLAY[il->LEVEL] == -1) {
        il->LEVEL = il->LEVEL - 1;
    }
    I = il->LEVEL;
    strcpy(TAB[0].NAME, &ID[1]);
    do {
        if (I > 1) {
            il->VAL = KDES->DISPLAY[I];
            il->INX = il->S[il->VAL + 4];
            J = BTAB[TAB[il->INX].REF].LAST;
        } else {
            J = BTAB[2].LAST;
        }
        while (strcmp(TAB[J].NAME, &ID[1]) != 0) {
            J = TAB[J].LINK;
        }
        I = I - 1;
    } while (I >= 1 && J == 0);
    if (J == 0) {
        if (strcmp(&ID[1], "MPI_BUFFER    ") == 0 && MPIMODE) {
            goto L70;
        } else {
            std::cout << "Name Not Found" << std::endl;
            il->ERR = true;
            goto L70;
        }
    }
    il->LEVEL = I + 1;
    il->TYP = TAB[J].TYP;
    il->REF = TAB[J].REF;
    il->OBJ = TAB[J].OBJ;
    if (il->OBJ != KONSTANT && il->OBJ != VARIABLE) {
        std::cout << "Name Not Found" << std::endl;
        il->ERR = true;
        goto L70;
    }
    if (il->OBJ != KONSTANT) {
        il->ADR = TAB[J].ADR + KDES->DISPLAY[il->LEVEL];
        if (!TAB[J].NORMAL) {
            il->ADR = il->S[il->ADR];
        }
        if (il->TYP == INTS || il->TYP == REALS || il->TYP == BOOLS || il->TYP == CHARS) {
            for (I = KDES->BASE; I <= KDES->BASE + KDES->FORLEVEL - 1; I++) {
                if (il->SLOCATION[I] == il->ADR && KDES->PC >= std::lround(il->RS[I])) {
                    il->ADR = I;
                }
            }
        }
    } else {
        il->ADR = TAB[J].ADR;
    }
    QUALIFY(il);
    if (il->ERR) {
        goto L70;
    }
    REMOVEBL();
    if (!ENDFLAG) {
        std::cout << "Error in Variable Name" << std::endl;
        il->ERR = true;
        goto L70;
    }
    L70: ;
    std::cout << std::endl;
}

}
