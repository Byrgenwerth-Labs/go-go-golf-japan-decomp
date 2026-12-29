#include "libdma.h"

#define DMA_TIMEOUT 0x1000000
#define DMA_START 0x100
#define DMA_POLL 1
#define DMA_NORMAL 0
#define DMA_CHAIN 1
#define DMA_INTERLEAVE 2

/* Our union name for reading CHCR as a word alongside its tD_CHCR fields. */
typedef union {
    tD_CHCR field;
    u_int bits;
} DmaChcr;

int sceDmaDebugMode = 0;
int printf(const char *fmt, ...);

/* Return the previous debug setting. */
int sceDmaDebug(int mode)
{
    int prev = sceDmaDebugMode;
    sceDmaDebugMode = mode;
    return prev;
}

/* Wait for channel STR to clear, resetting STR if the transfer times out. */
#define DMA_WAIT_STR(d) do { \
    int left = DMA_TIMEOUT; \
    DmaChcr cur; \
    for (cur.field = (d)->chcr; cur.bits & DMA_START; cur.field = (d)->chcr) { \
        if (--left < 0) { \
            printf("libdma: sync timeout\n"); \
            while ((d)->chcr.STR) { \
                (d)->chcr.STR = 0; \
            } \
        } \
    } \
} while (0)

/* Start chain DMA to the device. */
void sceDmaSend(sceDmaChan *d, void *tag)
{
    tD_CHCR chcr;
    DMA_WAIT_STR(d);
    if (d->tadr != (void *)-1) {
        d->tadr = tag;
    }
    chcr = d->chcr;
    d->qwc = 0;
    chcr.MOD = DMA_CHAIN;
    chcr.DIR = 1;
    chcr.STR = 1;
    d->chcr = chcr;
}

/* Start normal DMA to the device. */
void sceDmaSendN(sceDmaChan *d, void *data, int qwc)
{
    tD_CHCR chcr;
    DMA_WAIT_STR(d);
    if (d->madr != (void *)-1) {
        d->madr = data;
    }
    chcr = d->chcr;
    d->qwc = qwc;
    chcr.MOD = DMA_NORMAL;
    chcr.DIR = 1;
    chcr.STR = 1;
    d->chcr = chcr;
}

/* Start interleave DMA to the device. */
void sceDmaSendI(sceDmaChan *d, void *data, int qwc)
{
    tD_CHCR chcr;
    DMA_WAIT_STR(d);
    if (d->madr != (void *)-1) {
        d->madr = data;
    }
    chcr = d->chcr;
    d->qwc = qwc;
    chcr.MOD = DMA_INTERLEAVE;
    chcr.DIR = 1;
    chcr.STR = 1;
    d->chcr = chcr;
}

/* Start chain DMA from the device. */
void sceDmaRecv(sceDmaChan *d)
{
    tD_CHCR chcr;
    DMA_WAIT_STR(d);
    chcr = d->chcr;
    d->qwc = 0;
    chcr.MOD = DMA_CHAIN;
    chcr.DIR = 0;
    chcr.STR = 1;
    d->chcr = chcr;
}

/* Start normal DMA from the device. */
void sceDmaRecvN(sceDmaChan *d, void *data, int qwc)
{
    tD_CHCR chcr;
    DMA_WAIT_STR(d);
    if (d->madr != (void *)-1) {
        d->madr = data;
    }
    chcr = d->chcr;
    d->qwc = qwc;
    chcr.MOD = DMA_NORMAL;
    chcr.DIR = 0;
    chcr.STR = 1;
    d->chcr = chcr;
}

/* Start interleave DMA from the device. */
void sceDmaRecvI(sceDmaChan *d, void *data, int qwc)
{
    tD_CHCR chcr;
    DMA_WAIT_STR(d);
    if (d->madr != (void *)-1) {
        d->madr = data;
    }
    chcr = d->chcr;
    d->qwc = qwc;
    chcr.MOD = DMA_INTERLEAVE;
    chcr.DIR = 0;
    chcr.STR = 1;
    d->chcr = chcr;
}

/* Read CHCR as a 32-bit word via DmaChcr. */
static __inline__ u_int dmaChcrBits(sceDmaChan *d)
{
    DmaChcr cur;
    cur.field = d->chcr;
    return cur.bits;
}

/* Poll or wait for the channel to stop. */
int sceDmaSync(sceDmaChan *d, int mode, int timeout)
{
    if (mode == DMA_POLL) {
        return d->chcr.STR;
    }
    if (!timeout) {
        timeout = DMA_TIMEOUT;
    }
    if (dmaChcrBits(d) & DMA_START) {
        do {
            if (--timeout < 0) {
                printf("libdma: sync timeout\n");
                while (d->chcr.STR) {
                    d->chcr.STR = 0;
                }
            }
        } while (dmaChcrBits(d) & DMA_START);
    }
    return 0;
}

/* Poll or wait until MADR reaches the specified address. */
int sceDmaWatch(sceDmaChan *d, void *addr, int mode, int timeout)
{
    if (mode == DMA_POLL) {
        return d->madr < addr;
    }
    if (!timeout) {
        timeout = DMA_TIMEOUT;
    }
    while (d->madr < addr) {
        if (--timeout < 0) {
            printf("libdma: sync timeout\n");
            while (d->chcr.STR) {
                d->chcr.STR = 0;
            }
        }
    }
    return 0;
}
