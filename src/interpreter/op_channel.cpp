// op_channel.cpp -- C* interpreter: streams (channels): send, receive, test and move.
//
// Opcodes 66, 71, 92, 94, 95, 96, 115.
// See docs/opcodes.md for what each opcode does, and execute.cpp for the
// fetch-execute loop that calls this function through OPCODE_TABLE.
#include "exec_internal.h"

// Life of a message.  A stream variable holds a channel number (0 until it is first used; FIND
// allocates one).  send computes the arrival time DATE = now + COMMDELAY(sender, reader) and
// inserts the message in the channel's list, which is sorted by DATE.  recv takes the head:
//   no message                blocks the process; the next send makes it DELAYED until DATE
//   message still under way   DELAYED until DATE
//   message has arrived       takes it; CHANTIME units; READTIME spaces out several readers
// In the first two cases PC is decremented, so the process executes the recv again when it wakes.
namespace Cstar
{
    // Execute the instruction el.IR (one of the opcodes above) for process CURPR.
    void op_channel(InterpLocal *il, ExLocal &el, PROCPNT &CURPR)
    {
        PROCPNT proc;
        struct InterpLocal::Channel *chan;
        switch (el.IR.F) {
            // op 71 recvch[T]: Receive from the stream whose address is [T]; block (or wait for the message to arrive) if the stream is empty; the message replaces [T].
            case 71: {  // [T] is stk loc of channel
                el.H1 = il->S[CURPR->T];
                el.H2 = il->SLOCATION[el.H1];
                il->CNUM = il->S[el.H1];
                if (il->NUMTRACE > 0) {
                    CHKVAR(il, el.H1);
                }
                if (il->CNUM == 0) {
                    il->CNUM = FIND(il);  // get and initialize unused channel
                    il->S[el.H1] = il->CNUM;  // store channel in stack loc
                }
                if (CURPR->READSTATUS == PRD::READSTATUS::NONE) {
                    CURPR->READSTATUS = PRD::READSTATUS::ATCHANNEL;
                }
                chan = &il->CHAN[il->CNUM];
                if (!(*chan).MOVED && (*chan).READER < 0) {
                    il->SLOCATION[el.H1] = CURPR->PROCESSOR;
                    (*chan).READER = CURPR->PID;
                }
                if (TOPOLOGY != SHAREDSY)
                    TESTVAR(il, el.H1);  // channel in stk
                if ((*chan).READTIME < il->CLOCK - TIMESTEP) {
                    (*chan).READTIME = il->CLOCK - TIMESTEP;
                }
                il->PNT = (*chan).HEAD;
                el.B1 = (*chan).SEM == 0;
                if (!el.B1) {
                    el.B1 = il->DATE[il->PNT] > CURPR->TIME;
                }
                if (el.B1) {
                    il->PTEMP = new ACTIVEPROCESS();
                    il->PTEMP->PDES = CURPR;
                    il->PTEMP->NEXT = nullptr;
                    il->PROCTAB[CURPR->PROCESSOR].RUNPROC = nullptr;
                    if ((*chan).WAIT == nullptr) {
                        el.H3 = 1;
                        (*chan).WAIT = il->PTEMP;
                        if ((*chan).SEM != 0) {
                            CURPR->STATE = PRD::STATE::DELAYED;
                            CURPR->WAKETIME = il->DATE[il->PNT];
                        } else {
                            CURPR->STATE = PRD::STATE::BLOCKED;
                        }
                    } else {
                        il->RTEMP = (*chan).WAIT;
                        while (il->RTEMP->NEXT != nullptr) {
                            il->RTEMP = il->RTEMP->NEXT;
                        }
                        il->RTEMP->NEXT = il->PTEMP;
                        CURPR->STATE = PRD::STATE::BLOCKED;
                    }
                    CURPR->PC = CURPR->PC - 1;
                    il->NOSWITCH = false;
                } else {
                    if (CURPR->READSTATUS != PRD::READSTATUS::HASTICKET) {
                        if ((*chan).READTIME > CURPR->TIME) {
                            CURPR->TIME = (*chan).READTIME;
                            CURPR->READSTATUS = PRD::READSTATUS::HASTICKET;
                            CURPR->PC = CURPR->PC - 1;
                            il->NOSWITCH = false;
                            (*chan).READTIME = (*chan).READTIME + CHANTIME;
                            goto L699;
                        } else {
                            (*chan).READTIME = (*chan).READTIME + CHANTIME;
                        }
                    }
                    TIMEINC(il, CHANTIME);
                    (*chan).SEM = (*chan).SEM - 1;
                    (*chan).HEAD = il->LINK[il->PNT];
                    if (CURPR->T > CURPR->STACKSIZE) {
                        il->PS = InterpLocal::PS::STKCHK;
                    } else
                    {
                        il->S[CURPR->T] = il->VALUE[il->PNT];
                        il->RS[CURPR->T] = (il->S[CURPR->T] == RTAG) ? il->RVALUE[il->PNT]
                                                                    : il->S[CURPR->T];
                    }
                    il->LINK[il->PNT] = il->FREE;
                    il->FREE = il->PNT;
                    CURPR->READSTATUS = PRD::READSTATUS::NONE;
                    if ((*chan).WAIT != nullptr) {
                        if ((*chan).WAIT->PDES == CURPR) { // remove CURPR from wait list
                            il->PTEMP = (*chan).WAIT;
                            (*chan).WAIT = (*chan).WAIT->NEXT;
                            delete il->PTEMP;
                        }
                        if ((*chan).WAIT != nullptr) { // set next on wait list
                            if ((*chan).SEM == 0) {
                                (*chan).WAIT->PDES->STATE = PRD::STATE::BLOCKED;
                            } else {
                                (*chan).WAIT->PDES->STATE = PRD::STATE::DELAYED;
                                (*chan).WAIT->PDES->WAKETIME = il->DATE[(*chan).HEAD];
                            }
                        }
                    }
                }
            L699:
                break;
            }
            // op 66 send: Send [T] into the stream whose address is [T-1] (stream = value).
            case 66:
            // op 92 sendri: As 66, sending the int [T] into a float stream (converted).
            case 92: {
                el.J = il->S[CURPR->T - 1];  // stack loc of channel number
                il->CNUM = il->S[el.J];      // channel number
                el.H2 = il->SLOCATION[el.J];
                if (il->NUMTRACE >0)
                    CHKVAR(il, il->S[CURPR->T - 1]);
                if (il->CNUM == 0)
                {
                    il->CNUM = FIND(il);
                    il->S[il->S[CURPR->T - 1]] = il->CNUM;
                }
                el.H1 = COMMDELAY(il, CURPR->PROCESSOR, el.H2, el.IR.Y);
                chan = &il->CHAN[il->CNUM];
                {
                    if (il->FREE == 0)
                        il->PS = InterpLocal::PS::BUFCHK;
                    else
                    {
                        TIMEINC(il, CHANTIME);
                        el.K = il->FREE;
                        il->DATE[el.K] = CURPR->TIME + el.H1;
                        il->FREE = il->LINK[il->FREE];
                        il->LINK[el.K] = 0;
                        il->SENDER[el.K] = CURPR->PID;
                        // Streams are FIFO for each sender. A message must not arrive before an
                        // earlier message of the same process that is still queued. Without this,
                        // a message sent before the reader's first recv (routed to the stream's
                        // initial owner, processor 0) is overtaken by later ones sent straight to
                        // the reader, and the reader receives the values out of order.
                        for (int q = (*chan).HEAD; q > 0; q = il->LINK[q])
                        {
                            if (il->SENDER[q] == CURPR->PID && il->DATE[q] > il->DATE[el.K])
                                il->DATE[el.K] = il->DATE[q];
                        }
                        if ((*chan).HEAD == 0)
                        {
                            (*chan).HEAD = el.K;
                        } else
                        {
                            il->PNT = (*chan).HEAD;
                            el.I = 0;
                            el.B1 = true;
                            while (il->PNT != 0 && el.B1)
                            {
                                if (el.I != 0)
                                {
                                    el.TGAP = (int)(il->DATE[il->PNT] - il->DATE[el.I]);
                                } else
                                {
                                    el.TGAP = CHANTIME + 3;
                                }
                                if (il->DATE[il->PNT] > il->DATE[el.K] && el.TGAP > CHANTIME + 1)
                                {
                                    el.B1 = false;
                                } else
                                {
                                    el.I = il->PNT;
                                    il->PNT = il->LINK[il->PNT];
                                }
                            }
                            il->LINK[el.K] = il->PNT;
                            if (el.I == 0)
                            {
                                (*chan).HEAD = el.K;
                            }
                            else
                            {
                                il->LINK[el.I] = el.K;
                                if (il->DATE[el.K] < il->DATE[el.I] + CHANTIME)
                                    il->DATE[el.K] = il->DATE[el.I] + CHANTIME;
                            }
                        }
                        if (TOPOLOGY == SHAREDSY)
                        {
                            CURPR->TIME = il->DATE[el.K];
                        }
                        if ((*chan).HEAD == el.K && (*chan).WAIT != nullptr)
                        {  // WITH WAIT->PDES
                            proc = il->CHAN[il->CNUM].WAIT->PDES;
                            proc->STATE = PRD::STATE::DELAYED;
                            proc->WAKETIME = il->DATE[el.K];
                        }
                        if (el.IR.F == 66)
                        {
                            il->VALUE[el.K] = il->S[CURPR->T];
                            if (il->S[CURPR->T] == RTAG)
                                il->RVALUE[el.K] = il->RS[CURPR->T];
                        }
                        else
                        {
                            il->VALUE[el.K] = RTAG;
                            il->RVALUE[el.K] = il->S[CURPR->T];
                            il->RS[CURPR->T] = il->S[CURPR->T];
                            il->S[CURPR->T] = RTAG;
                        }
                        il->S[CURPR->T - 1] = il->S[CURPR->T];
                        if (il->S[CURPR->T] == RTAG)
                            il->RS[CURPR->T - 1] = il->RS[CURPR->T];
                        CURPR->T -= 2;
                        (*chan).SEM += 1;
                    }
                }
                break;
            }
            // op 94 tststrm: Push 1 if the stream at address [T] has a message that has arrived, else 0 (the stream test of an if/while).
            case 94:
            // op 95 tststrmind: As 94 for the stream variable at DISPLAY[X]+Y.
            case 95:
            // op 96 tststrmstkind: As 94 for a stream reached through a reference parameter.
            case 96: {
                switch (el.IR.F) {
                    case 94:
                        el.H1 = il->S[CURPR->T];
                        CURPR->T = CURPR->T - 1;
                        break;
                    case 95:
                        el.H1 = CURPR->DISPLAY[el.IR.X] + el.IR.Y;
                        break;
                    case 96:
                        el.H1 = il->S[CURPR->DISPLAY[el.IR.X] + el.IR.Y];
                        break;
                }
                il->CNUM = il->S[el.H1];
                if (il->NUMTRACE > 0) {
                    CHKVAR(il, el.H1);
                }
                if (il->CNUM == 0) {
                    il->CNUM = FIND(il);
                    il->S[el.H1] = il->CNUM;
                }
                if (!il->CHAN[il->CNUM].MOVED && il->CHAN[il->CNUM].READER < 0) {
                    il->SLOCATION[el.H1] = CURPR->PROCESSOR;
                    il->CHAN[il->CNUM].READER = CURPR->PID;
                }
                if (TOPOLOGY != SHAREDSY) {
                    TESTVAR(il, el.H1);
                }
                CURPR->T = CURPR->T + 1;
                if (CURPR->T > CURPR->STACKSIZE) {
                    il->PS = InterpLocal::PS::STKCHK;
                } else {
                    il->S[CURPR->T] = 1;
                    if (il->CNUM == 0 ||
                        il->CHAN[il->CNUM].SEM == 0 ||
                        il->DATE[il->CHAN[il->CNUM].HEAD] > CURPR->TIME) {
                        il->S[CURPR->T] = 0;
                    }
                }
                break;
            }
            // op 115 move: move statement: the stream at address [T-1] is read on processor [T] (its messages are delivered there); pop both.
            case 115: {
                el.H1 = il->S[CURPR->T - 1];
                il->SLOCATION[el.H1] = il->S[CURPR->T];
                il->CNUM = il->S[el.H1];
                if (il->CNUM == 0) {
                    il->CNUM = FIND(il);
                    il->S[el.H1] = il->CNUM;
                }
                il->CHAN[il->CNUM].MOVED = true;
                CURPR->T = CURPR->T - 2;
                break;
            }

            default:
                break;
        }
    }
}
