/* thread.c (file name is ours), EE kernel thread wakeup wrapper. */
#include "kernel.h"

/* Read the current thread ID via inline assembly for the iGetThreadId syscall (-47). */
static __inline__ int currentThread(const struct ThreadParam *state)
{
    int id;
    __asm__("li $3, -47\n\tsyscall\n\tmove %0, $2"
            : "=r"(id) : "m"(*state) : "$3", "$4", "memory");
    return id;
}

/* Wake a thread from interrupt context, working around self-wakeup by suspending and rotating the ready queue. */
int iWakeupThread(int tid)
{
    struct ThreadParam param;
    int prio;

    if (currentThread(&param) != tid) {
        return _iWakeupThread(tid);
    }
    iReferThreadStatus(tid, &param);
    prio = param.currentPriority;
    iSuspendThread(tid);
    _iWakeupThread(tid);
    iResumeThread(tid);
    if (currentThread(&param) != tid) {
        do {
            RotateThreadReadyQueue(prio);
        } while (currentThread(&param) != tid);
    }
    return tid;
}
