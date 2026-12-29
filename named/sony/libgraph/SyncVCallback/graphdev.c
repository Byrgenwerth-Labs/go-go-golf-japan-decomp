/* sceGsSyncVCallback. The file path SyncVCallback/graphdev.c is ours. */
#include "graphpriv.h"

/* Register a V-blank start interrupt callback and return the previous one. */
int (*sceGsSyncVCallback(int (*func)(int)))(int)
{
    int (*old)(int) = sceGsVSCfunc;

    sceGsVSCfunc = func;
    sceGsVSCid = AddIntcHandler(INTC_VBLANK_S, func, -1);
    EnableIntc(INTC_VBLANK_S);
    return old;
}
