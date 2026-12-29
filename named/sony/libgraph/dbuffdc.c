/* Dual-context double buffer and display environment routines.
   The file name dbuffdc.c is ours. */
#include "graphpriv.h"

/* Set context 2 XYOFFSET from the scissor window size with optional half-pixel Y shift. */
void sceGsSetHalfOffset2(sceGsDrawEnv2 *draw, short centerx, short centery, short halfoff)
{
    u_long w, h, ofx, ofy;

    w = draw->scissor2.SCAX1 + 1;
    h = draw->scissor2.SCAY1 + 1;
    ofx = centerx - w / 2;
    ofy = centery - h / 2;
    if (halfoff) {
        GS_BITS(draw->xyoffset2) = GS_SET_XYOFFSET(ofx << 4, (ofy << 4) + 8);
    } else {
        GS_BITS(draw->xyoffset2) = GS_SET_XYOFFSET(ofx << 4, ofy << 4);
    }
}

/* Initialize a dual-context double-buffer structure with display, draw, and clear packets. */
void sceGsSetDefDBuffDc(sceGsDBuffDc *dp, short psm, short w, short h,
                        short ztest, short zpsm, short clear)
{
    int fbp;

    sceGsSetDefDispEnv(&dp->disp[0], psm, w, h, 0, 0);
    sceGsSetDefDispEnv(&dp->disp[1], psm, w, h, 0, 0);
    sceGsSetDefDrawEnv(&dp->draw01, psm, w, h, ztest, zpsm);
    sceGsSetDefDrawEnv2(&dp->draw02, psm, w, h, ztest, zpsm);
    sceGsSetDefDrawEnv(&dp->draw11, psm, w, h, ztest, zpsm);
    sceGsSetDefDrawEnv2(&dp->draw12, psm, w, h, ztest, zpsm);
    if (clear) {
        sceGsSetDefClear(&dp->clear0, ztest, GS_CENTER - (w >> 1), GS_CENTER - (h >> 1),
                         w, h, 0, 0, 0, 0, 0);
        sceGsSetDefClear(&dp->clear1, ztest, GS_CENTER - (w >> 1), GS_CENTER - (h >> 1),
                         w, h, 0, 0, 0, 0, 0);
    }

    GIF_CLEAR(dp->giftag0);
    GIF_CLEAR(dp->giftag1);
    dp->giftag0.NLOOP = clear ? 22 : 16;
    dp->giftag1.NLOOP = clear ? 22 : 16;
    dp->giftag0.EOP = 1;
    dp->giftag1.EOP = 1;
    dp->giftag0.NREG = 1;
    dp->giftag1.NREG = 1;
    dp->giftag0.REGS0 = GIF_AD;
    dp->giftag1.REGS0 = GIF_AD;

    fbp = sceGszbufaddr(psm, w, h);
    if ((sceGsInterMode == GS_INTERLACE && sceGsFFMode == GS_FRAME) ||
        sceGsInterMode == 0) {
        fbp >>= 1;
        dp->disp[1].dispfb.FBP = fbp;
        dp->draw01.frame1.FBP = fbp;
        dp->draw02.frame2.FBP = fbp;
    }
}

/* Swap the displayed and drawn buffers of a dual-context double-buffer setup. */
void sceGsSwapDBuffDc(sceGsDBuffDc *dp, int id)
{
    id &= 1;
    sceGsPutDispEnv(&dp->disp[id]);
    if (id) {
        sceGsPutDrawEnv(&dp->giftag1);
    } else {
        sceGsPutDrawEnv(&dp->giftag0);
    }
}

/* Fill a GS display environment for the configured NTSC/PAL and interlace mode. */
void sceGsSetDefDispEnv(sceGsDispEnv *disp, short psm, short w, short h, short dx, short dy)
{
    int magh;

    GS_BITS(disp->pmode) = GS_SET_PMODE(0, 1, 1, 1, 0, 0);
    if (sceGsInterMode) {
        if (sceGsFFMode) {
            GS_BITS(disp->smode2) = GS_SET_SMODE2(1, 1, 0);
        } else {
            GS_BITS(disp->smode2) = GS_SET_SMODE2(1, 0, 0);
        }
    } else {
        GS_BITS(disp->smode2) = GS_SET_SMODE2(0, 1, 0);
    }
    GS_BITS(disp->dispfb) = GS_SET_DISPFB2(0, (w + 63) >> 6, psm, 0, 0);
    if (sceGsOutMode == GS_NTSC) {
        if (sceGsInterMode == GS_INTERLACE) {
            magh = (2559 + w) / w;
            if (sceGsFFMode) {
                GS_BITS(disp->display) = GS_SET_DISPLAY2(
                    636 + dx * magh, 50 + dy, magh - 1, 0, magh * w - 1, h * 2 - 1);
            } else {
                GS_BITS(disp->display) = GS_SET_DISPLAY2(
                    636 + dx * magh, 50 + dy, magh - 1, 0, magh * w - 1, h - 1);
            }
        } else {
            magh = (2559 + w) / w;
            GS_BITS(disp->display) = GS_SET_DISPLAY2(
                636 + dx * magh, 25 + dy, magh - 1, 0, magh * w - 1, h - 1);
        }
    } else if (sceGsOutMode == GS_PAL) {
        if (sceGsInterMode == GS_INTERLACE) {
            magh = (2559 + w) / w;
            if (sceGsFFMode) {
                GS_BITS(disp->display) = GS_SET_DISPLAY2(
                    676 + dx * magh, 72 + dy, magh - 1, 0, magh * w - 1, h * 2 - 1);
            } else {
                GS_BITS(disp->display) = GS_SET_DISPLAY2(
                    676 + dx * magh, 72 + dy, magh - 1, 0, magh * w - 1, h - 1);
            }
        } else {
            magh = (2559 + w) / w;
            GS_BITS(disp->display) = GS_SET_DISPLAY2(
                676 + dx * magh, 36 + dy, magh - 1, 0, magh * w - 1, h - 1);
        }
    } else {
        /* guess: the text isn't certain */
        printf("sceGsSetDefDispEnv: invalid output mode\n");
    }
    GS_BITS(disp->bgcolor) = 0;
}

/* Write a display environment's privileged registers to GS hardware. */
void sceGsPutDispEnv(sceGsDispEnv *env)
{
    if (sceGsVersion == 1) {
        GS_PMODE = GS_BITS(env->pmode);
        GS_V1_DISPFB2 = GS_BITS(env->dispfb);
        GS_V1_DISPLAY2 = GS_BITS(env->display);
        GS_V1_BGCOLOR = GS_BITS(env->bgcolor);
    } else {
        GS_PMODE = GS_BITS(env->pmode);
        GS_SMODE2 = GS_BITS(env->smode2);
        GS_DISPFB2 = GS_BITS(env->dispfb);
        GS_DISPLAY2 = GS_BITS(env->display);
        GS_BGCOLOR = GS_BITS(env->bgcolor);
    }
}
