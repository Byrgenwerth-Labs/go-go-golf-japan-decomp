/* libipu.h. */
#ifndef LIBIPU_H
#define LIBIPU_H
#include "kernel.h"

typedef struct {
    u_int d4madr;
    u_int d4tadr;
    u_int d4qwc;
    u_int d4chcr;
    u_int d3madr;
    u_int d3qwc;
    u_int d3chcr;
    u_int ipubp;
    u_int ipuctrl;
} sceIpuDmaEnv;

#define IPU_CMD_PORT ((u_int *)0x10002000)
#define IPU_CTRL_PORT ((u_int *)0x10002010)
#define IPU_BP_PORT ((u_int *)0x10002020)
#define IPU_IN_PORT ((u_long128 *)0x10007010)

#define IPU_BUSY 0x80000000
#define IPU_RESET 0x40000000
#define IPU_OF_COUNT 0xf0
#define IPU_BCLR 0
#define IPU_SETIQ 0x50000000
#define IPU_SETNIQ 0x58000000
#define IPU_SETVQ 0x60000000
#define IPU_SETH 0x90000000

#define D3_CHCR_PORT ((u_int *)0x1000b000)
#define D3_MADR_PORT ((u_int *)0x1000b010)
#define D3_QWC_PORT ((u_int *)0x1000b020)
#define D4_CHCR_PORT ((u_int *)0x1000b400)
#define D4_MADR_PORT ((u_int *)0x1000b410)
#define D4_QWC_PORT ((u_int *)0x1000b420)
#define D4_TADR_PORT ((u_int *)0x1000b430)

#define DMA_TO_DEVICE 1
#define DMA_START 0x100

/* Poll IPU_CTRL bit 31 (sign bit = BUSY) until the IPU becomes idle. */
#define WAIT_IPU() do { while ((int)readEEReg(IPU_CTRL_PORT) < 0) {} } while (0)

void sceIpuStopDMA(sceIpuDmaEnv *env);
void sceIpuRestartDMA(sceIpuDmaEnv *env);
void sceIpuInit(void);
#endif
