#ifndef EEKERNEL_H
#define EEKERNEL_H
#include "ee.h"

/* SDK declarations from the game project's include/types.h. */
struct ThreadParam {
    int status;
    void *entry;
    void *stack;
    int stackSize;
    void *gpReg;
    int initPriority;
    int currentPriority;
    u_int attr;
    u_int option;
    int waitType;
    int waitId;
    int wakeupCount;
};

#define WRITEBACK_DCACHE 0

extern char _gp[];

int CreateThread(struct ThreadParam *param);
int StartThread(int thid, void *arg);
void FlushCache(int mode);
#endif
