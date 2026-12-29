#include "devgif.h"

#define GIF_CTRL REG32(0x10003000)
#define GIF_MODE REG32(0x10003010)
#define GIF_STAT REG32(0x10003020)
#define GIF_FIFO (*(u_long128 *)0x10006000)
#define GIF_RESET 1
#define GIF_PSE 8
#define GIF_IMT 4U
#define GIF_M3R 1U
#define GIF_ACTIVE 0xfc0
#define GIF_FULL 0x10000000

int sceDevGifGetImtMode(void);
int sceDevGifSync(void);

/* Reset the GIF. */
void sceDevGifReset(void)
{
    u_int *ctrl = (u_int *)0x10003000;
    *ctrl = GIF_RESET;
}

/* Suspend path processing. */
int sceDevGifPause(void)
{
    u_int *ctrl = (u_int *)0x10003000;
    *ctrl = GIF_PSE;
    return 1;
}

/* Resume a paused interface. */
int sceDevGifContinue(void)
{
    if (sceDevGifSync() == 1) {
        u_int *ctrl = (u_int *)0x10003000;
        *ctrl = 0;
        return 1;
    }
    return 0;
}

/* Set intermittent transfer mode. */
void sceDevGifPutImtMode(int mode)
{
    if (mode == 0) {
        u_int val = sceDevGifGetImtMode() & ~GIF_IMT;
        u_int *reg = (u_int *)0x10003010;
        *reg = val;
    } else if (mode == 1) {
        u_int val = sceDevGifGetImtMode() | GIF_IMT;
        u_int *reg = (u_int *)0x10003010;
        *reg = val;
    }
}

/* Extract the IMT flag from GIF_STAT. */
int sceDevGifGetImtMode(void)
{
    return (GIF_STAT & GIF_IMT) >> 2;
}

/* Update the path 3 mask. This revision reads the IMT accessor here. */
int sceDevGifPutP3msk(int mode)
{
    if (mode == 0) {
        GIF_MODE = sceDevGifGetImtMode() & ~GIF_M3R;
    } else if (mode == 1) {
        GIF_MODE = sceDevGifGetImtMode() | GIF_M3R;
    }
    return 1;
}

/* Return bit zero of the mode accessor, as in this SDK revision. */
int sceDevGifGetP3msk(void)
{
    return sceDevGifGetImtMode() & GIF_M3R;
}

/* Distinguish paused, busy and idle states. */
int sceDevGifSync(void)
{
    u_int stat = GIF_STAT;
    if (stat & GIF_PSE) {
        return 1;
    }
    return (stat & GIF_ACTIVE) ? 2 : 0;
}

/* Snapshot the tag and counters when no path is active. */
int sceDevGifGetCnd(sceDevGifCnd *cnd)
{
    u_int *tag = (u_int *)&cnd->tag;
    if (sceDevGifSync() == 2) {
        return 0;
    }
    tag[0] = REG32(0x10003040);
    tag[1] = REG32(0x10003050);
    tag[2] = REG32(0x10003060);
    tag[3] = REG32(0x10003070);
    cnd->stat = GIF_STAT;
    cnd->count = REG32(0x10003080);
    cnd->p3count = REG32(0x10003090);
    cnd->p3tag = REG32(0x100030a0);
    return 1;
}

/* Feed quadwords to the FIFO until it fills. */
int sceDevGifPutFifo(u_long128 *data, int count)
{
    int sent = 0;
    while (count--) {
        if (GIF_STAT & GIF_FULL) {
            return sent;
        }
        GIF_FIFO = *data++;
        sent++;
    }
    return sent;
}
