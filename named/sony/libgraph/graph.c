/* Core libgraph state and sceGsResetGraph. The file name graph.c is ours. */
#include "graphpriv.h"

short sceGsInterMode = 0;
short sceGsOutMode = 0;
short sceGsFFMode = 0;
short sceGsVersion = 0;
int (*sceGsVSCfunc)(int) = 0;
int sceGsVSCid = 0;

/* Reset or flush the GS and configure CRT video output mode. */
void sceGsResetGraph(short mode, short inter, short omode, short ffmode)
{
    switch (mode) {
    case 0:
        GS_CSR = GS_CSR_RESET;
        sceGsInterMode = inter;
        sceGsOutMode = omode;
        sceGsVersion = (GS_CSR >> 16) & 0xff;
        GsPutIMR(GS_IMR_ALL);
        sceGsFFMode = ffmode ? 1 : 0;
        if (sceGsVSCfunc != 0) {
            DisableIntc(INTC_VBLANK_S);
            RemoveIntcHandler(INTC_VBLANK_S, sceGsVSCid);
            sceGsVSCfunc = 0;
            sceGsVSCid = 0;
        }
        SetGsCrt(inter & 1, omode & 0xff, ffmode & 1);
        break;
    case 1:
        GS_CSR = GS_CSR_FLUSH;
        break;
    }
}
