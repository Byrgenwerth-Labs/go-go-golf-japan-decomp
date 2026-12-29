#include "graphpriv.h"

/* Place the Z buffer after one or two page-rounded frame buffers. */
short sceGszbufaddr(short psm, short w, short h)
{
    int cols = (w + 63) / 64;
    int rows = (psm & 2) ? (h + 63) / 64 : (h + 31) / 32;
    if (sceGsInterMode == 1 && sceGsFFMode == 0) {
        return cols * rows;
    }
    return cols * rows * 2;
}
