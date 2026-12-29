/* File name is ours (libsdr remote RPC interface). */
#include "stdarg.h"
#include "eekernel.h"
#include "libsdr.h"

#define SD_SERVER 0x80000701
#define SD_BIND_DELAY 10000
#define SD_ARGS 6
#define SD_RESULT_SIZE 16

#define SD_SET_TRANS_CB 0x8110
#define SD_SET_IRQ_CB 0x8120
#define SD_SET_EFFECT 0x8130
#define SD_GET_EFFECT 0x8140
#define SD_SET_TRANS_INTR 0x8160
#define SD_SET_SPU2_INTR 0x8170
#define SD_CB_INIT 0xe620

static sceSifClientData gCd __attribute__((aligned(16)));
static SdRemoteBuf sbuff __attribute__((aligned(16)));
static sceSifEndFunc gEnd_func;

sceSdTransIntrHandler _sce_sdr_gDMA0CB;
sceSdTransIntrHandler _sce_sdr_gDMA1CB;
sceSdSpu2IntrHandler _sce_sdr_gIRQCB;
sceSdTransIntrHandler _sce_sdr_transIntr0Hdr;
sceSdTransIntrHandler _sce_sdr_transIntr1Hdr;
sceSdSpu2IntrHandler _sce_sdr_spu2IntrHdr;
void *_sce_sdr_transIntr0Arg;
void *_sce_sdr_transIntr1Arg;
void *_sce_sdr_spu2IntrArg;

void _sdrCBThread(void *arg);

/* Bind the sound RPC client on the IOP and flush the data cache. */
int sceSdRemoteInit(void)
{
    int delay;

    sceSifInitRpc(0);
    do {
        if (sceSifBindRpc(&gCd, SD_SERVER, 0) < 0) {
            printf("error \n");
            for (;;) {
                /* Fatal bind failure. */
            }
        }
        for (delay = SD_BIND_DELAY; delay--;) {
            /* Give the IOP time to respond. */
        }
    } while (!gCd.serve);
    FlushCache(WRITEBACK_DCACHE);
    return 1;
}

/* Set the completion callback used by asynchronous sound RPC calls. */
void sceSdCallBack(sceSifEndFunc end)
{
    gEnd_func = end;
}

/* Marshal arguments and issue a remote sound driver RPC call. */
int sceSdRemote(int mode, ...)
{
    va_list ap;
    int i, command, result;
    sceSifEndFunc end = 0;

    sbuff.result = (int)&sbuff;
    va_start(ap, mode);
    command = va_arg(ap, int);
    for (i = 0; i < SD_ARGS; i++) {
        sbuff.args[i] = va_arg(ap, int);
    }
    va_end(ap);

    if (!mode) {
        mode = SIF_NOWAIT;
        end = gEnd_func;
    } else {
        mode = 0;
    }

    if (command == SD_SET_TRANS_CB) {
        if (!sbuff.args[0]) {
            _sce_sdr_gDMA0CB = (sceSdTransIntrHandler)sbuff.args[1];
        } else {
            _sce_sdr_gDMA1CB = (sceSdTransIntrHandler)sbuff.args[1];
        }
    } else if (command == SD_SET_IRQ_CB) {
        _sce_sdr_gIRQCB = (sceSdSpu2IntrHandler)sbuff.args[0];
    } else if (command == SD_SET_TRANS_INTR) {
        if (!sbuff.args[0]) {
            _sce_sdr_transIntr0Hdr = (sceSdTransIntrHandler)sbuff.args[1];
            _sce_sdr_transIntr0Arg = (void *)sbuff.args[2];
        } else {
            _sce_sdr_transIntr1Hdr = (sceSdTransIntrHandler)sbuff.args[1];
            _sce_sdr_transIntr1Arg = (void *)sbuff.args[2];
        }
    } else if (command == SD_SET_SPU2_INTR) {
        _sce_sdr_spu2IntrHdr = (sceSdSpu2IntrHandler)sbuff.args[0];
        _sce_sdr_spu2IntrArg = (void *)sbuff.args[1];
    }

    if (command == SD_SET_EFFECT) {
        sceSifCallRpc(&gCd, command | sbuff.args[0], mode,
                      (void *)sbuff.args[1], sizeof(sbuff), 0, 0,
                      end, (void *)sbuff.result);
        result = sbuff.result;
    } else if (command == SD_GET_EFFECT) {
        sceSifCallRpc(&gCd, command | sbuff.args[0], mode,
                      &sbuff, sizeof(sbuff),
                      (void *)sbuff.args[1], sizeof(sbuff),
                      end, (void *)sbuff.args[1]);
    } else {
        sceSifCallRpc(&gCd, command, mode,
                      &sbuff, sizeof(sbuff),
                      &sbuff, SD_RESULT_SIZE,
                      end, &sbuff);
        result = sbuff.result;
    }
    return result;
}

/* Clear sound callback handlers, initialize IOP callbacks, and start the callback thread. */
int sceSdRemoteCallbackInit(int priority)
{
    static u_long128 stack[0x100];
    struct ThreadParam thread;

    _sce_sdr_gDMA0CB = 0;
    _sce_sdr_gDMA1CB = 0;
    _sce_sdr_gIRQCB = 0;
    _sce_sdr_transIntr0Hdr = 0;
    _sce_sdr_transIntr1Hdr = 0;
    _sce_sdr_spu2IntrHdr = 0;
    _sce_sdr_transIntr0Arg = 0;
    _sce_sdr_transIntr1Arg = 0;
    _sce_sdr_spu2IntrArg = 0;
    sceSdRemote(1, SD_CB_INIT);

    thread.entry = _sdrCBThread;
    thread.stack = stack;
    thread.stackSize = sizeof(stack);
    thread.initPriority = priority;
    thread.gpReg = _gp;

    /* Guess: the thread ID kept across StartThread occupies thread.option at sp+0x20. */
    thread.option = CreateThread(&thread);
    if (StartThread(thread.option, 0) < 0) {
        printf("Can't start thread for streaming.\n");
        return -1;
    }
    return thread.option;
}
