/* sceGsSetDefDBuff. The file path SetDefDBuff/graphdev.c is ours. */
#include "graphpriv.h"

/* Initialize a single-context double-buffer environment and optional clear packets. */
void sceGsSetDefDBuff(sceGsDBuff *dp, short psm, short w, short h,
                      short ztest, short zpsm, short clear)
{
    int depth;

    sceGsSetDefDispEnv(&dp->disp[0], psm, w, h, 0, 0);
    sceGsSetDefDispEnv(&dp->disp[1], psm, w, h, 0, 0);
    sceGsSetDefDrawEnv(&dp->draw0, psm, w, h, ztest, zpsm);
    sceGsSetDefDrawEnv(&dp->draw1, psm, w, h, ztest, zpsm);
    if (clear) {
        int x = GS_CENTER - (w >> 1);
        int y = GS_CENTER - (h >> 1);

        sceGsSetDefClear(&dp->clear0, ztest, x, y, w, h, 0, 0, 0, 0, 0);
        sceGsSetDefClear(&dp->clear1, ztest, x, y, w, h, 0, 0, 0, 0, 0);
    }
    GIF_CLEAR(dp->giftag0);
    GIF_CLEAR(dp->giftag1);
    dp->giftag0.NLOOP = clear ? 14 : 8;
    dp->giftag0.EOP = 1;
    dp->giftag0.NREG = 1;
    dp->giftag0.REGS0 = GIF_AD;
    dp->giftag1.NLOOP = clear ? 14 : 8;
    dp->giftag1.EOP = 1;
    dp->giftag1.NREG = 1;
    dp->giftag1.REGS0 = GIF_AD;
    depth = sceGszbufaddr(psm, w, h);
    if ((sceGsInterMode == GS_INTERLACE && sceGsFFMode == GS_FRAME) || !sceGsInterMode) {
        dp->disp[1].dispfb.FBP = (short)(depth >> 1);
        dp->draw0.frame1.FBP = depth >> 1;
    }
}
