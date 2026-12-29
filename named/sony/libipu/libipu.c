/* libipu.c (file name is ours), EE Image Processing Unit (IPU) library. */
#include "libipu.h"

/* Default intra/non-intra quantization and VQ tables loaded during sceIpuInit (contents omitted, guess). */
static u_long128 iqval[5];
static u_long128 vqval[2];

/* Stop IPU DMA channels 4 and 3 and save their register and IPU state into env. */
void sceIpuStopDMA(sceIpuDmaEnv *env)
{
    WRITE_HW(D4_CHCR_PORT, DMA_TO_DEVICE);
    env->d4madr = readEEReg(D4_MADR_PORT);
    env->d4tadr = readEEReg(D4_TADR_PORT);
    env->d4qwc = readEEReg(D4_QWC_PORT);
    env->d4chcr = readEEReg(D4_CHCR_PORT);

    while (readEEReg(IPU_CTRL_PORT) & IPU_OF_COUNT) {
    }

    WRITE_HW(D3_CHCR_PORT, 0);
    env->d3madr = readEEReg(D3_MADR_PORT);
    env->d3qwc = readEEReg(D3_QWC_PORT);
    env->d3chcr = readEEReg(D3_CHCR_PORT);
    env->ipubp = readEEReg(IPU_BP_PORT);
    env->ipuctrl = readEEReg(IPU_CTRL_PORT);
}

/* Restore and restart IPU DMA channels 3 and 4 from a saved sceIpuDmaEnv, rewinding to the saved bit pointer. */
void sceIpuRestartDMA(sceIpuDmaEnv *env)
{
    u_int bp, ifc, fp, fpcnt;
    u_int madr, qwc;

    bp = env->ipubp & 0x7f;
    ifc = (env->ipubp >> 8) & 0xf;
    fp = (env->ipubp >> 16) & 0x3;
    fpcnt = ifc + fp;
    madr = env->d4madr - (fpcnt << 4);
    qwc = env->d4qwc + fpcnt;

    if (env->d3madr && env->d3qwc) {
        WRITE_HW(D3_MADR_PORT, env->d3madr);
        WRITE_HW(D3_QWC_PORT, env->d3qwc);
        WRITE_HW(D3_CHCR_PORT, env->d3chcr | DMA_START);
    }

    WAIT_IPU();
    /* Issue BCLR (command code 0) with the saved bit pointer bp. */
    WRITE_HW(IPU_CMD_PORT, bp);
    WAIT_IPU();

    if (madr && qwc) {
        WRITE_HW(D4_MADR_PORT, madr);
        WRITE_HW(D4_TADR_PORT, env->d4tadr);
        WRITE_HW(D4_QWC_PORT, qwc);
        WRITE_HW(D4_CHCR_PORT, env->d4chcr | DMA_START);
    }
}

/* Reset the IPU and initialize its default quantization, VQ, and threshold tables. */
void sceIpuInit(void)
{
    WRITE_HW(D4_CHCR_PORT, DMA_TO_DEVICE);
    WRITE_HW(IPU_CTRL_PORT, IPU_RESET);
    WAIT_IPU();

    WRITE_HW(IPU_CMD_PORT, IPU_BCLR);
    WAIT_IPU();

    PUSH_Q(IPU_IN_PORT, iqval[0]);
    PUSH_Q(IPU_IN_PORT, iqval[1]);
    PUSH_Q(IPU_IN_PORT, iqval[2]);
    PUSH_Q(IPU_IN_PORT, iqval[3]);
    PUSH_Q(IPU_IN_PORT, iqval[4]);
    PUSH_Q(IPU_IN_PORT, iqval[4]);
    PUSH_Q(IPU_IN_PORT, iqval[4]);
    PUSH_Q(IPU_IN_PORT, iqval[4]);
    WRITE_HW(IPU_CMD_PORT, IPU_SETIQ);
    WAIT_IPU();

    WRITE_HW(IPU_CMD_PORT, IPU_SETNIQ);
    WAIT_IPU();

    PUSH_Q(IPU_IN_PORT, vqval[0]);
    PUSH_Q(IPU_IN_PORT, vqval[1]);
    WRITE_HW(IPU_CMD_PORT, IPU_SETVQ);
    WAIT_IPU();

    WRITE_HW(IPU_CMD_PORT, IPU_SETH);
    WAIT_IPU();

    WRITE_HW(IPU_CTRL_PORT, IPU_RESET);
    WAIT_IPU();

    WRITE_HW(IPU_CMD_PORT, IPU_BCLR);
    WAIT_IPU();
}
