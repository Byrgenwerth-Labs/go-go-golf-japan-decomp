/* tty.h (types sceDeci2Hdr, CHQUEUE, TTYINFO, TtyHeader ; TtyPacket name is ours). */
#ifndef TTY_H
#define TTY_H
#include "kernel.h"

#define TTY_CAPACITY 256
#define TTY_RBUF_SIZE 320

enum {
    DECI2_READ = 1,
    DECI2_READDONE = 2,
    DECI2_WRITE = 3,
    DECI2_WRITEDONE = 4
};

typedef struct {
    unsigned short len, rsvd, proto;
    char src, dest;
} sceDeci2Hdr;

typedef struct {
    int num, count;
    void *rp, *wp;
    char buf[TTY_CAPACITY];
} CHQUEUE;

typedef struct {
    int s;
    unsigned int wlen, rlen, isSending;
    char *wptr, *rptr;
    CHQUEUE *rq;
} TTYINFO;

typedef struct {
    sceDeci2Hdr deci;
    unsigned int channel;
} TtyHeader;

/* Our name for a DECI2 TTY write packet buffer (header + payload). */
typedef struct {
    sceDeci2Hdr deci;
    unsigned int channel;
    char data[TTY_CAPACITY];
} TtyPacket;

int sceDeci2ExRecv(int s, void *buf, unsigned short size);
int sceDeci2ExSend(int s, void *buf, unsigned short size);
int sceDeci2ReqSend(int s, char dest);
int sceDeci2Poll(int s);
void QueuePeekWriteDone(CHQUEUE *q);
void QueuePeekReadDone(CHQUEUE *q);

void sceTtyHandler(int event, int param, TTYINFO *ti);
int sceTtyWrite(char *buf, int nbytes);
int sceTtyRead(char *buf, int nbytes);
#endif
