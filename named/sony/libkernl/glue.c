/* glue.c (file name is ours), EE kernel VSync and heap glue functions. */
#include "kernel.h"

#define ENOMEM 12

extern char _end[];

/* Wait for the next VBlank start interrupt by polling INTC_STAT. */
void VSync(void)
{
    WRITE_HW(INTC_STAT_PORT, INTC_VBLANK_S);
    while (!(readEEReg(INTC_STAT_PORT) & INTC_VBLANK_S)) {
    }
    WRITE_HW(INTC_STAT_PORT, INTC_VBLANK_S);
}

/* Wait for the next VBlank using SetVSyncFlag and return the captured GS CSR value. */
long VSync2(void)
{
    int flag;
    long csr;

    SetVSyncFlag(&flag, &csr);
    flag = 0;
    WRITE_HW(INTC_STAT_PORT, INTC_VBLANK_S);
    do {
        if (readEEReg(INTC_STAT_PORT) & INTC_VBLANK_S) {
            break;
        }
    } while (!flag);
    WRITE_HW(INTC_STAT_PORT, INTC_VBLANK_S);
    return csr;
}

/* Advance the process heap pointer by incr bytes under interrupt exclusion, checking EndOfHeap. */
void *sbrk(int incr)
{
    static char *heap_ptr = _end;
    char *base;
    char *next;
    u_int stat;

    READ_EIE(stat);
    if (stat) {
        DI();
    }
    next = heap_ptr + incr;
    if (EndOfHeap() < next) {
        *__errno() = ENOMEM;
        EI();
        return (void *)-1;
    }
    base = heap_ptr;
    heap_ptr = next;
    if (stat) {
        EI();
    }
    return base;
}
