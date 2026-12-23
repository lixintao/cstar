// stdprocs.cpp -- C* compiler: the built-in statements and functions of C*.
//
// STANDPROC compiles calls of the predefined procedures of the language, such
// as send and recv on streams, the spinlock operations Lock and Unlock, and the
// process and timing functions.
#include "compiler_internal.h"

namespace Cstar
{
    // Compile a call of the built-in procedure N: send/recv on streams, lock/unlock, delete,
    // duration, seqon/seqoff, ... (each becomes one or a few instructions).
    // Code:
    //   send(s, e)     <address of s>; <e>; send n       (sendri: an int into a stream of floats)
    //                  struct or array: copymsg n first, so the receiver gets its own copy
    //   recv(s, x)     <address of s>; recvch; <address of x>; swap; stindstk; pop
    //                  struct or array: cpystk n; condrel n (free the message block); pop
    //   lock(l)        <address of l>; lock         unlock(l)    <address of l>; unlock
    //   delete p       <address of p>; delete       duration(n)  <n>; duration
    // Known limit: recv of an int stream into a float (stint2real) lacks the final pop, so each such
    // recv leaves one word on the stack (see the book, section 15).
    void STANDPROC(BlockLocal *bl, int N)
    {
        ITEM X, Y, Z;
        int SZ;
        SYMSET su;
        switch (N)
        {
            case 3:  // send
                if (SY == LPARENT)
                {
                    INSYMBOL();
                    su = bl->FSYS;
                    su[COMMA] = true;
                    su[RPARENT] = true;
                    BASICEXPRESSION(bl, su, X);
                    if ((!X.ISADDR) || (!(X.TYP == CHANS)))
                    {
                        ERROR(140);  // Stream Type Expected
                        X.TYP = NOTYP;
                    } else
                    {
                        CHANELEMENT(X);
                        if (SY == COMMA)
                        {
                            INSYMBOL();
                        } else
                        {
                            ERROR(135);  // expected: ,
                        }
                        su = bl->FSYS;
                        su[RPARENT] = true;
                        EXPRESSION(bl, su, Y);
                        if (!TYPE_COMPATIBLE(X, Y))
                        {
                            ERROR(141);  // Types Incompatible
                        } else
                        {
                            if ((X.TYP == REALS) && (Y.TYP == INTS))
                            {
                                EMIT1(92, 1);  // sendri
                            } else if (STANTYPS[X.TYP] || X.TYP == PNTS) {
                                EMIT1(66, 1);  // send
                            } else {
                                if (X.TYP == ARRAYS)
                                {
                                    SZ = ATAB[X.REF].SIZE;
                                } else
                                {
                                    SZ = X.SIZE;
                                }
                                EMIT1(98, SZ);  // copymsg
                                EMIT1(66, SZ);  // send
                            }
                        }
                    }
                    if (SY == RPARENT)
                    {
                        INSYMBOL();
                    } else
                    {
                        ERROR(4);  // expected: )
                    }
                } else
                {
                    ERROR(9);  // expected: (
                }
                break;
            case 4:  // recv
                if (SY == LPARENT)
                {
                    INSYMBOL();
                    su = bl->FSYS;
                    su[COMMA] = true;
                    su[RPARENT] = true;
                    BASICEXPRESSION(bl, su, X);
                    if ((!X.ISADDR) || X.TYP != CHANS)
                    {
                        ERROR(140);  // Stream Type Expected
                        X.TYP = NOTYP;
                    } else
                    {
                        EMIT(71);  // recvch[T]
                        CHANELEMENT(X);
                        if (SY == COMMA)
                        {
                            INSYMBOL();
                        } else
                        {
                            ERROR(135);  // expected: ,
                        }
                        su = bl->FSYS;
                        su[RPARENT] = true;
                        BASICEXPRESSION(bl, su, Y);
                        if (!Y.ISADDR)
                        {
                            ERROR(142);  // Recv Parameter Invalid
                            Y.TYP = NOTYP;
                        }
                        if (!TYPE_COMPATIBLE(X, Y))
                        {
                            ERROR(141);  // Types Incompatible
                        } else
                        {
                            EMIT(20);  // swap
                            Z = X;
                            X = Y;
                            Y = Z;
                            if ((X.TYP == REALS) && (Y.TYP == INTS))
                            {
                                EMIT1(91, 0);  // stint2real
                            } else if (STANTYPS[X.TYP] || X.TYP ==  PNTS) {
                                EMIT1(38, 0);  // stindstk
                                EMIT(111);  // pop
                            } else {
                                if (X.TYP == ARRAYS)
                                {
                                    SZ = ATAB[X.REF].SIZE;
                                } else
                                {
                                    SZ = X.SIZE;
                                }
                                EMIT2(23, SZ, 0);  // cpystk[T]>[T-1]
                                EMIT1(112, X.SIZE);  // condrel
                                EMIT(111);  // pop
                            }
                        }
                    }
                    if (SY == RPARENT)
                    {
                        INSYMBOL();
                    } else
                    {
                        ERROR(4);  // expected: )
                    }
                } else
                {
                    ERROR(9);  // expected: (
                }
                break;
            case 6: // delete
                su = bl->FSYS;
                su[SEMICOLON] = true;
                BASICEXPRESSION(bl, su, X);
                if (!X.ISADDR)
                {
                    ERROR(120);  // Pointer Required
                } else if (X.TYP == PNTS)
                {
                    EMIT(100);  // delete
                } else
                {
                    ERROR(16);  // Pointer Required
                }
                break;
            case 7:  // lock
                if (SY == LPARENT)
                {
                    INSYMBOL();
                    su = bl->FSYS;
                    su[RPARENT] = true;
                    BASICEXPRESSION(bl, su, X);
                    if (!X.ISADDR)
                    {
                        ERROR(15);  // Lock Variable required
                    } else
                    {
                        if (X.TYP == LOCKS)
                        {
                            EMIT(101);  // lock[T]
                        } else
                        {
                            ERROR(15);  // Lock Variable required
                        }
                        if (SY == RPARENT)
                        {
                            INSYMBOL();
                        } else
                        {
                            ERROR(4);  // expected: )
                        }
                    }
                } else
                {
                    ERROR(9);  // expected: (
                }
                break;
            case 8:  // unlock
                if (SY == LPARENT)
                {
                    INSYMBOL();
                    su = bl->FSYS;
                    su[RPARENT] = true;
                    BASICEXPRESSION(bl, su, X);
                    if (!X.ISADDR)
                    {
                        ERROR(15);  // Lock Variable required
                    } else
                    {
                        if (X.TYP == LOCKS)
                        {
                            EMIT(102);  // unlock[T]
                        } else
                        {
                            ERROR(15);  // Lock Variable required
                        }
                        if (SY == RPARENT)
                        {
                            INSYMBOL();
                        } else
                        {
                            ERROR(4);  // expected: )
                        }
                    }
                } else
                {
                    ERROR(9);  // expected: (
                }
                break;
            case 9:  // duration
                if (SY == LPARENT)
                {
                    INSYMBOL();
                    su = bl->FSYS;
                    su[RPARENT] = true;
                    EXPRESSION(bl, su, X);
                    if (X.TYP != INTS)
                    {
                        ERROR(34);  // Integer Type Required
                    }
                    EMIT(93);  // duration
                    if (SY == RPARENT)
                    {
                        INSYMBOL();
                    } else
                    {
                        ERROR(4);  // expected: )
                    }
                } else
                {
                    ERROR(9);  // expected: (
                }
                break;
            case 10:  // seqoff: stop counting sequential time
                EMIT(106);  // seqoff
                break;
            case 11:  // seqon: count sequential time again
                EMIT(107);  // seqon
                break;
        }
    }
}
