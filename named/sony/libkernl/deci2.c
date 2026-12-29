/* deci2.c (file name is ours), EE DECI2 kernel call wrappers. */
#include "kernel.h"

#define DECI_OPEN 1

/* Open a DECI2 communication channel for a protocol and register its event handler. */
int sceDeci2Open(unsigned short protocol, void *opt, void (*handler)())
{
    u_int args[3];

    args[0] = protocol;
    args[1] = (u_int)opt;
    args[2] = (u_int)handler;
    return Deci2Call(DECI_OPEN, args);
}
