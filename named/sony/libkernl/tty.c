/* tty.c (file name is ours), EE DECI2 TTY driver. */
#include "tty.h"

static TTYINFO tinfo;
static TtyPacket wbuf __attribute__((aligned(64)));

/* Return the current write pointer inside a TTY receive character queue. */
static __inline__ char *QueuePeekWrite(CHQUEUE *q)
{
    return (char *)q->wp;
}

/* Return the current read pointer inside a TTY receive character queue. */
static __inline__ char *QueuePeekRead(CHQUEUE *q)
{
    return (char *)q->rp;
}

/* Handle DECI2 TTY read and write events for the TTY channel described by ti. */
void sceTtyHandler(int event, int param, TTYINFO *ti)
{
    switch (event) {
    case DECI2_READ:
    case DECI2_READDONE:
        if (param != 0) {
            int n;

            if (ti->rlen + param > TTY_RBUF_SIZE) {
                kprintf("TTY: packet size larger than expect\n");
            }
            n = sceDeci2ExRecv(ti->s, ti->rptr + ti->rlen, param);
            if (n < 0) {
                kprintf("TTY: receive error");
            }
            ti->rlen += n;
        } else {
            sceDeci2Hdr *hdr = (sceDeci2Hdr *)ti->rptr;
            int i;

            for (i = sizeof(TtyHeader); i < hdr->len; i++) {
                *QueuePeekWrite(ti->rq) = ti->rptr[i];
                QueuePeekWriteDone(ti->rq);
            }
            ti->rlen = 0;
        }
        break;
    case DECI2_WRITE:
        {
            int sent = sceDeci2ExSend(ti->s, ti->wptr, ti->wlen);

            if (sent < 0) {
                kprintf("TTY: send err %d\n", sent);
                ti->isSending = 0;
            } else {
                ti->wptr += sent;
                ti->wlen -= sent;
            }
        }
        break;
    case DECI2_WRITEDONE:
        if (ti->wlen != 0) {
            kprintf("TTY: err ti->wlen=%08x\n", ti->wlen);
        }
        ti->isSending = 0;
        break;
    }
}

/* Transmit up to one packet of bytes over the DECI2 TTY channel, expanding LF to CRLF. */
int sceTtyWrite(char *buf, int nbytes)
{
    TtyPacket *pkt;
    char *dst;
    int written = 0;
    int outlen = 0;

    if (tinfo.isSending) {
        return -1;
    }
    DI();
    pkt = (TtyPacket *)UNCACHED(&wbuf);
    tinfo.isSending = 1;
    tinfo.wptr = (char *)pkt;
    dst = pkt->data;
    while (nbytes--) {
        if (*buf == '\n') {
            *dst = '\r';
            outlen++;
            if (outlen >= TTY_CAPACITY) {
                break;
            }
            dst++;
        }
        *dst = *buf++;
        outlen++;
        written++;
        if (outlen >= TTY_CAPACITY) {
            break;
        }
        dst++;
    }
    tinfo.wlen = outlen + sizeof(TtyHeader);
    pkt->deci.len = tinfo.wlen;
    if (sceDeci2ReqSend(tinfo.s, pkt->deci.dest) < 0) {
        tinfo.isSending = 0;
        EI();
        return -1;
    }
    while (tinfo.isSending) {
        sceDeci2Poll(tinfo.s);
    }
    EI();
    return written;
}

/* Read up to nbytes characters from the TTY receive queue, stopping after LF or CR. */
int sceTtyRead(char *buf, int nbytes)
{
    int i;

    for (i = 0; i < nbytes; i++) {
        CHQUEUE *rq = tinfo.rq;

        /* The DECI2 interrupt handler updates rq->count between polls. */
        do {
        } while (!rq->count);
        buf[i] = *QueuePeekRead(tinfo.rq);
        QueuePeekReadDone(tinfo.rq);
        if (buf[i] == '\n' || buf[i] == '\r') {
            return i + 1;
        }
    }
    return i;
}
