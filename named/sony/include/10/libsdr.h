#ifndef LIBSDR_H
#define LIBSDR_H
#include "ee.h"
#include "sifrpc.h"

/* SDK declarations from the game project's include/types.h. */
typedef int (*sceSdTransIntrHandler)();
typedef int (*sceSdSpu2IntrHandler)();

/* Our name for the 64-byte RPC argument and result buffer. */
typedef struct {
    int result;
    int args[15];
} SdRemoteBuf;

int sceSdRemoteInit(void);
void sceSdCallBack(sceSifEndFunc end);
int sceSdRemote(int mode, ...);
int sceSdRemoteCallbackInit(int priority);
#endif
