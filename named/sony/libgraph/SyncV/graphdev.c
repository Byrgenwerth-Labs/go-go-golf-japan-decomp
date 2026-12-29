/* sceGsSyncV. The file path SyncV/graphdev.c is ours. */
#include "graphpriv.h"

/* Wait for V-blank and return the current field parity in interlace mode. */
int sceGsSyncV(int mode)
{
    if (!sceGsVSCfunc) {
        VSync();
        if (sceGsInterMode == GS_INTERLACE) {
            return (GS_CSR >> GS_FIELD) & 1;
        }
    } else {
        long field = (VSync2() >> GS_FIELD) & 1;
        if (sceGsInterMode == GS_INTERLACE) {
            return field;
        }
    }
    return 1;
}
