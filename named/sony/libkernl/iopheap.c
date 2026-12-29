/* iopheap.c (file name is ours), EE SIF IOP heap RPC client. */
#include "sif.h"

#define HEAP_SERVER 0x80000003
#define HEAP_LOAD 3

/* Placed in .data to match libkernl (-G0) even when compiled under -G8. */
static int _bind = -1;
static sceSifClientData cd __attribute__((aligned(CACHE_LINE)));
static int rdata[HEAP_WORDS] __attribute__((aligned(CACHE_LINE)));
static _sceLoadIHData _lih_data __attribute__((aligned(CACHE_LINE)));

/* Bind the EE SIF RPC client to the IOP heap management server. */
int sceSifInitIopHeap(void)
{
    int delay;

    for (;;) {
        if (sceSifBindRpc(&cd, HEAP_SERVER, 0) < 0) {
            return -1;
        }
        if (cd.serve) {
            _bind = 0;
            break;
        }
        for (delay = BIND_DELAY; delay--; ) {
        }
    }
    return 0;
}

/* Load a file into an allocated IOP heap buffer via SIF RPC. */
int sceSifLoadIopHeap(const char *name, void *addr)
{
    int i;

    if (_bind < 0) {
        return 0;
    }
    for (i = 0; i < HEAP_PATH; ++i) {
        if (!(_lih_data.name[i] = name[i])) {
            break;
        }
    }
    if (i == HEAP_PATH) {
        i--;
        _lih_data.name[i] = 0;
    }
    _lih_data.load_addr = addr;
    _lih_data.name[HEAP_PATH - 1] = 0;
    if (sceSifCallRpc(&cd, HEAP_LOAD, 0, &_lih_data, i + sizeof(addr) + 1,
                      rdata, sizeof(rdata[0]), NULL, NULL) < 0) {
        return -1;
    }
    return rdata[0];
}
