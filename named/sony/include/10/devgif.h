#ifndef DEVGIF_H
#define DEVGIF_H
#include "ee.h"

/* SDK declarations from the game project's include/types.h. */
typedef struct {
    u_long128 tag;
    u_int stat;
    u_int count;
    u_int p3count;
    u_int p3tag;
    u_int pad;
} sceDevGifCnd;
#endif
