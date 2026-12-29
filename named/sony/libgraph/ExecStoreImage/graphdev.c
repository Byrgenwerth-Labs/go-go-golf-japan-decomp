/* sceGsExecStoreImage. The file path ExecStoreImage/graphdev.c is ours. */
#include "graphpriv.h"

/* Transfer an image rectangle from GS local memory to EE memory via VIF1/DMA1. */
int sceGsExecStoreImage(sceGsStoreImage *sp, u_long128 *dstaddr)
{
    static GsVifPacket init_mp3 = { { VIF_MSKPATH3_OFF, 0, 0, 0 } };
    QWORD tmp;
    u_int count = 0;
    int rem_bytes = 0;
    int rem_qwc = 0;
    int dma_qwc = 0;
    int extra_qwc = 0;
    int new_h = 0;
    int w;
    int h;
    int bytes;
    u_long imr;
    int i;

    w = sp->trxreg.RRW;
    h = sp->trxreg.RRH;
    switch (sp->bitbltbuf.SPSM) {
    case GS_PSMCT32:
    case GS_PSMZ32:
        bytes = (w * h) * 4;
        dma_qwc = (bytes >> 4) & 0xfffffff8;
        rem_qwc = (bytes >> 4) & 7;
        rem_bytes = bytes & 0xf;
        if (!rem_bytes) {
            new_h = h;
            extra_qwc = 0;
        } else {
            new_h = (h + 3) & 0xfffffffc;
            extra_qwc = ((w * new_h) >> 2) - dma_qwc - rem_qwc - 1;
        }
        break;
    case GS_PSMCT24:
    case GS_PSMZ24:
        bytes = (w * h) * 3;
        dma_qwc = (bytes >> 4) & 0xfffffff8;
        rem_qwc = (bytes >> 4) & 7;
        rem_bytes = bytes & 0xf;
        if (!rem_bytes) {
            new_h = h;
            extra_qwc = 0;
        } else {
            new_h = (h + 15) & 0xfffffff0;
            extra_qwc = (((w * new_h) * 3) >> 4) - dma_qwc - rem_qwc - 1;
        }
        break;
    case GS_PSMCT16:
    case GS_PSMCT16S:
    case GS_PSMZ16:
    case GS_PSMZ16S:
        bytes = (w * h) * 2;
        dma_qwc = (bytes >> 4) & 0xfffffff8;
        rem_qwc = (bytes >> 4) & 7;
        rem_bytes = bytes & 0xf;
        if (!rem_bytes) {
            new_h = h;
            extra_qwc = 0;
        } else {
            new_h = (h + 7) & 0xfffffff8;
            extra_qwc = ((w * new_h) >> 3) - dma_qwc - rem_qwc - 1;
        }
        break;
    case GS_PSMT8:
    case GS_PSMT8H:
        bytes = w * h;
        dma_qwc = (bytes >> 4) & 0xfffffff8;
        rem_qwc = (bytes >> 4) & 7;
        rem_bytes = bytes & 0xf;
        if (!rem_bytes) {
            new_h = h;
            extra_qwc = 0;
        } else {
            new_h = (h + 7) & 0xfffffff8;
            extra_qwc = ((w * new_h) >> 4) - dma_qwc - rem_qwc - 1;
        }
        break;
    case GS_PSMT4:
    case GS_PSMT4HL:
    case GS_PSMT4HH:
        bytes = (w * h) >> 1;
        dma_qwc = (bytes >> 4) & 0xfffffff8;
        rem_qwc = (bytes >> 4) & 7;
        rem_bytes = bytes & 0xf;
        if (!rem_bytes) {
            new_h = h;
            extra_qwc = 0;
        } else {
            new_h = (h + 7) & 0xfffffff8;
            extra_qwc = ((w * new_h) >> 5) - dma_qwc - rem_qwc - 1;
        }
        break;
    }

    if (rem_bytes) {
        *(u_long *)((u_int)&sp->trxreg | 0x20000000) =
            sp->trxreg.RRW | ((u_long)new_h << 32);
    }

    while (D1_CHCR & D_CHCR_STR) {
        if (count++ > 0x1000000) {
            printf("sceGsExecStoreImage: DMA Ch.1 does not terminate\r\n");
            return -1;
        }
    }

    imr = GsPutIMR(GsGetIMR() | 0x200);
    GS_CSR = GS_CSR_FINISH;
    D1_QWC = 7;
    if (((u_int)sp & 0x70000000) == 0x70000000) {
        D1_MADR = ((u_int)sp & 0x0fffffff) | 0x80000000;
    } else {
        D1_MADR = (u_int)sp & 0x0fffffff;
    }
    D1_CHCR = D_CHCR_TO_VIF1;

    while (D1_CHCR & D_CHCR_STR) {
        if (count++ > 0x1000000) {
            printf("sceGsExecStoreImage: DMA Ch.1 does not terminate\r\n");
            return -1;
        }
    }

    while (!(GS_CSR & GS_CSR_FINISH)) {
        if (count++ > 0x1000000) {
            printf("sceGsExecStoreImage: GS does not terminate\r\n");
            VIF1_FIFO->data = init_mp3.quad;
            return -1;
        }
    }

    VIF1_REGS->stat = VIF1_STAT_FDR;
    GS_BUSDIR = 1;
    D1_QWC = dma_qwc;
    if (((u_int)dstaddr & 0x70000000) == 0x70000000) {
        D1_MADR = ((u_int)dstaddr & 0x0fffffff) | 0x80000000;
    } else {
        D1_MADR = (u_int)dstaddr & 0x0fffffff;
    }
    D1_CHCR = D_CHCR_FROM_VIF1;

    while (D1_CHCR & D_CHCR_STR) {
        if (count++ > 0x1000000) {
            printf("sceGsExecStoreImage: DMA Ch.1 (GS->MEM) does not terminate\r\n");
            GS_CSR = GS_CSR_FLUSH;
            GS_BUSDIR = 0;
            GIF_REGS->ctrl = 1;
            VIF1_REGS->fbrst = 1;
            return -1;
        }
    }

    for (i = 0; i < rem_qwc; i++) {
        while (!(VIF1_REGS->stat & VIF1_STAT_FQC_MASK)) {
            if (count++ > 0x1000000) {
                printf("sceGsExecStoreImage: Enough data does not reach VIF1\n");
                GS_CSR = GS_CSR_FLUSH;
                GS_BUSDIR = 0;
                GIF_REGS->ctrl = 1;
                VIF1_REGS->fbrst = 1;
                return -1;
            }
        }
        dstaddr[dma_qwc + i] = VIF1_FIFO->data;
    }

    if (rem_bytes) {
        while (!(VIF1_REGS->stat & VIF1_STAT_FQC_MASK)) {
            if (count++ > 0x1000000) {
                printf("sceGsExecStoreImage: Enough data does not reach VIF1\n");
                GS_CSR = GS_CSR_FLUSH;
                GS_BUSDIR = 0;
                GIF_REGS->ctrl = 1;
                VIF1_REGS->fbrst = 1;
                return -1;
            }
        }
        tmp.q = VIF1_FIFO->data;
        for (i = 0; i < rem_bytes; i++) {
            ((u_char *)&dstaddr[dma_qwc + rem_qwc])[i] = tmp.c[i];
        }
        for (i = 0; i < extra_qwc; i++) {
            while (!(VIF1_REGS->stat & VIF1_STAT_FQC_MASK)) {
                if (count++ > 0x1000000) {
                    printf("sceGsExecStoreImage: Enough data does not reach VIF1\n");
                    GS_CSR = GS_CSR_FLUSH;
                    GS_BUSDIR = 0;
                    GIF_REGS->ctrl = 1;
                    VIF1_REGS->fbrst = 1;
                    return -1;
                }
            }
            tmp.q = VIF1_FIFO->data;
        }
    }

    VIF1_REGS->stat = 0;
    GS_BUSDIR = 0;
    GsPutIMR(imr);
    GS_CSR = GS_CSR_FINISH;
    VIF1_FIFO->data = init_mp3.quad;
    return 0;
}
