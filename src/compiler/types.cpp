// types.cpp -- C* compiler: type compatibility and the types of results.
//
// TYPE_COMPATIBLE decides whether a value may be assigned to (or passed as) a
// destination; RESULTTYPE and SUMRESULTTYPE give the type of an arithmetic result.
#include "compiler_internal.h"

namespace Cstar
{
    // True if a value of item W can be assigned to item V (same type, int to float, compatible
    // arrays or pointers).
    // The types are compared by structure: the loop follows REF through ATAB and CTAB down to the
    // element types (structs are equal only if they are the same declaration).
    bool COMPATIBLE(ITEM V, ITEM W)
    {
        bool rtn = true;
        if (V.TYP == W.TYP)
        {
            switch (V.TYP)
            {
                case INTS:
                case REALS:
                case CHARS:
                case BOOLS:
                case LOCKS:
                    rtn = true;
                    break;
                case RECS:
                    if (CTAB[V.REF].ELREF == CTAB[W.REF].ELREF) rtn = true;
                    else rtn = false;
                    break;
                case CHANS:
                    V.TYP = CTAB[V.REF].ELTYP;
                    W.TYP = CTAB[W.REF].ELTYP;
                    V.REF = CTAB[V.REF].ELREF;
                    W.REF = CTAB[W.REF].ELREF;
                    rtn = COMPATIBLE(V, W);
                    break;
                case PNTS:
                    if (W.REF != 0)
                    {
                        V.TYP = CTAB[V.REF].ELTYP;
                        W.TYP = CTAB[W.REF].ELTYP;
                        if (V.TYP != VOIDS && W.TYP != VOIDS)
                        {
                            V.REF = CTAB[V.REF].ELREF;
                            W.REF = CTAB[W.REF].ELREF;
                            rtn = PNT_COMPATIBLE(V, W);
                        }
                    }
                    break;
                case ARRAYS:
                    ARRAY_COMPATIBLE(V, W);
                    break;
                default:
                    break;
            }
        }
        else
            rtn = false;
        return rtn;
    }
    // True if arrays V and W have the same element type and size.
    bool ARRAY_COMPATIBLE(ITEM V, ITEM W)
    {
        bool DIM_OK = true;
        while (V.TYP == ARRAYS && W.TYP == ARRAYS)
        {
            if (ATAB[V.REF].HIGH != ATAB[W.REF].HIGH || ATAB[V.REF].ELTYP != ATAB[W.REF].ELTYP)
                DIM_OK = false;
            V.TYP = ATAB[V.REF].ELTYP;
            V.REF = ATAB[V.REF].ELREF;
            W.TYP = ATAB[W.REF].ELTYP;
            W.REF = ATAB[W.REF].ELREF;
        }
        if (DIM_OK)
            return COMPATIBLE(V, W);
        else
            return false;
    }
    // True if pointers V and W point to compatible types (or one is void*).
    bool PNT_COMPATIBLE(ITEM V, ITEM W)
    {
        while (V.TYP == ARRAYS)
        {
            V.TYP = ATAB[V.REF].ELTYP;
            V.REF = ATAB[V.REF].ELREF;
        }
        while (W.TYP == ARRAYS)
        {
            W.TYP = ATAB[W.REF].ELTYP;
            W.REF = ATAB[W.REF].ELREF;
        }
        return COMPATIBLE(V, W);
    }
    // true when a value of type Y stored into a destination of type X must first
    // be truncated from float to int (C converts implicitly on assignment, initialization,
    // argument passing and return).  The caller emits EMIT1(8, 10) on the value.
    bool INT_FROM_REAL(ITEM X, ITEM Y)
    {
        return (X.TYP == INTS || X.TYP == CHARS) && Y.TYP == REALS;
    }
    // Can a value of type Y be stored into a destination of type X?
    // The table of simple types (X = Y):  equal types; float = int (opcode 91 converts);
    // int = float (INT_FROM_REAL, opcode 8,10 truncates); int = char and char = int (same word).
    bool TYPE_COMPATIBLE(ITEM X, ITEM Y)
    {
        if ((STANTYPS[X.TYP] || X.TYP == LOCKS)  && (STANTYPS[Y.TYP] || Y.TYP == LOCKS))
        {
            if (X.TYP == Y.TYP || (X.TYP == REALS && Y.TYP == INTS) || (X.TYP == INTS && Y.TYP == CHARS) ||
                (X.TYP == CHARS && Y.TYP == INTS) || INT_FROM_REAL(X, Y))
                return true;
            else
                return false;
        }
        else if (X.TYP == RECS && Y.TYP == RECS)
        {
            if (X.REF == Y.REF)
                return true;
            else
                return false;
        }
        else if (X.TYP == ARRAYS && Y.TYP == ARRAYS)
            return ARRAY_COMPATIBLE(X, Y);
        else if (X.TYP == PNTS && Y.TYP == PNTS)
            return PNT_COMPATIBLE(X, Y);
        else if (X.TYP == PNTS && Y.TYP == ARRAYS)
        {
            if (CTAB[X.REF].ELTYP == VOIDS)   // an array converts to void *, as in C
                return true;
            X.TYP = CTAB[X.REF].ELTYP;
            X.REF = CTAB[X.REF].ELREF;
            return PNT_COMPATIBLE(X, Y);
        }
        else
            return false;
        if (X.TYP == NOTYP || Y.TYP == NOTYP)  // dead code
            return true;
    }
    // The type of the result of *, / or % on types A and B (int, or float if either is float).
    // Known limit: int * char gives CHARS here, and TERM emits no multiplication for CHARS (see the
    // book, section 15).
    TYPES RESULTTYPE(TYPES A, TYPES B)
    {
        if ((A == INTS && B == CHARS) || (A == CHARS && B == INTS)) return CHARS;
        else if (A > INTS || B > INTS)
        {
            ERROR(33);  // Expression Type
            return NOTYP;
        } else if (A == NOTYP || B == NOTYP) return NOTYP;
        else if (A == REALS || B == REALS) return REALS;
        else return INTS;
    }
    // The type of the result of + or - on types A and B (also pointer + int).
    TYPES SUMRESULTTYPE(TYPES A, TYPES B)
    {
        if ((A == INTS && B == CHARS) || (A == CHARS && B == INTS)) return CHARS;
        else if ((A == INTS && B == PNTS) || (A == PNTS && B == INTS)) return PNTS;
        else if (A > INTS || B > INTS)
        {
            ERROR(33);  // Expression Type
            return NOTYP;
        } else if (A == NOTYP || B == NOTYP) return NOTYP;
        else if (A == REALS || B == REALS) return REALS;
        else return INTS;
    }
}
