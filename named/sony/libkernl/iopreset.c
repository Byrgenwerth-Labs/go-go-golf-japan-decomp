/* iopreset.c (file name is ours), EE SIF IOP reset and reboot routines. */
#include "sif.h"

static sceSifCmdResetData rdata __attribute__((aligned(CACHE_LINE)));

/* Send a SIF reset command packet with arguments to restart the IOP. */
int sceSifResetIop(const char *arg, int flag)
{
    sceSifDmaData dma;
    u_int dest;
    int i;

    sceSifStopDma();
    dest = sceSifGetReg(SIF_CMD_ADDR);
    rdata.flag = flag;
    for (i = 0; arg[i]; i++) {
        rdata.arg[i] = arg[i];
    }
    rdata.size = i;
    rdata.chdr.daddr = 0;
    rdata.chdr.dsize = 0;
    rdata.chdr.fcode = SIF_RESET;
    rdata.chdr.psize = sizeof(rdata);
    dma.data = (u_int)&rdata;
    dma.addr = dest;
    dma.size = sizeof(rdata);
    dma.mode = SIF_DMA_CMD;
    sceSifWriteBackDCache(&rdata, sizeof(rdata));
    if (sceSifSetDma(&dma, 1)) {
        sceSifSetReg(SIF_REG_SMFLAG, SIF_ALIVE);
        sceSifSetReg(SIF_REG_SMFLAG, SIF_READY);
        sceSifSetReg(SIF_RPC_ADDR, 0);
        sceSifSetReg(SIF_CMD_ADDR, 0);
        return 1;
    }
    return 0;
}

/* Reboot the IOP with an IOPRP image by invoking rom0:UDNL via sceSifResetIop (string texts are guesses). */
int sceSifRebootIop(char *image)
{
    enum { UDNL_LEN = 10 };
    static const char prefix[] = "rom0:UDNL ";
    char arg[SIF_RESET_ARG_SIZE];
    const char *src;
    char *p;

    src = prefix;
    for (p = image; *p; p++) {
    }
    if (p - image + UDNL_LEN + 1 > sizeof(arg)) {
        printf("sceSifRebootIop: too long name (%s)\n", image);
        return 0;
    }
    sceSifInitRpc(0);
    sceSifExitRpc();
    p = arg;
    while (*src) {
        *p++ = *src++;
    }
    while (*image) {
        *p++ = *image++;
    }
    *p = '\0';
    return sceSifResetIop(arg, 0);
}
