#include "libmc.h"
#include "sifrpc.h"

#define MCSERV_ID 0x80000400
#define MCSERV_MIN 0x205
#define MCMAN_MIN 0x206
#define MC_BIND_DELAY 0x100000
#define MC_MKDIR_MODE 0x40
#define MC_UNBOUND (-100)
#define MC_OLD_SERV (-120)
#define MC_OLD_MAN (-121)
enum { MC_OPEN = 2, MC_CLOSE, MC_SEEK, MC_READ, MC_MKDIR = 11, MC_INIT = 0xfe };

static int mcRunCmdNo = 0;
static sceSifClientData mcClientID __attribute__((aligned(64)));
static McOrd sifParamOrd __attribute__((aligned(64)));
static McFname sifParamFname;
static u_char sifParamNext[192] __attribute__((aligned(64)));
static int retval[3] __attribute__((aligned(64)));

char *strncpy(char *dst, const char *src, unsigned int size);
void mceIntrReadFixAlign(void *param);

/* Bind to mcserv and check both IOP module revisions. */
int sceMcInit(void)
{
    int result, delay;
    sceSifInitRpc(0);
    for (;;) {
        if (sceSifBindRpc(&mcClientID, MCSERV_ID, 0) < 0) {
            printf("bind error libmc \n");
            for (;;) {
                /* Fatal bind error. */
            }
        }
        if (mcClientID.serve) {
            break;
        }
        for (delay = MC_BIND_DELAY; delay; delay--) {
            /* Retry after a short delay. */
        }
    }
    result = sceSifCallRpc(&mcClientID, MC_INIT, 0, &sifParamOrd, sizeof(sifParamOrd),
                           retval, sizeof(retval), 0, 0);
    if (result < 0) {
        mcClientID.serve = 0;
        return result + MC_UNBOUND;
    }
    if (retval[1] < MCSERV_MIN) {
        printf("libmc: too old release of mcserv.irx\n");
        mcClientID.serve = 0;
        return MC_OLD_SERV;
    }
    if (retval[2] < MCMAN_MIN) {
        printf("libmc: too old release of mcman.irx\n");
        mcClientID.serve = 0;
        return MC_OLD_MAN;
    }
    return retval[0];
}

/* Queue an open request with a bounded path. */
int sceMcOpen(int port, int slot, const char *name, int mode)
{
    int result;
    if (mcRunCmdNo) {
        return mcRunCmdNo;
    }
    if (!mcClientID.serve) {
        return MC_UNBOUND;
    }
    strncpy(sifParamFname.name, name, MC_NAME_MAX - 1);
    sifParamFname.port = port;
    sifParamFname.mode = mode;
    sifParamFname.slot = slot;
    sifParamFname.name[MC_NAME_MAX - 1] = 0;
    result = sceSifCallRpc(&mcClientID, MC_OPEN, SIF_NOWAIT, &sifParamFname, sizeof(sifParamFname),
                           retval, sizeof(int), 0, 0);
    if (!result) {
        mcRunCmdNo = MC_OPEN;
    }
    return result;
}

/* Make a directory through open and track it as a distinct command. */
int sceMcMkdir(int port, int slot, const char *name)
{
    int result = sceMcOpen(port, slot, name, MC_MKDIR_MODE);
    if (!result) {
        mcRunCmdNo = MC_MKDIR;
    }
    return result;
}

/* Queue a descriptor close. */
int sceMcClose(int fd)
{
    int result;
    if (mcRunCmdNo) {
        return mcRunCmdNo;
    }
    if (!mcClientID.serve) {
        return MC_UNBOUND;
    }
    sifParamOrd.fd = fd;
    result = sceSifCallRpc(&mcClientID, MC_CLOSE, SIF_NOWAIT, &sifParamOrd, sizeof(sifParamOrd),
                           retval, sizeof(int), 0, 0);
    if (!result) {
        mcRunCmdNo = MC_CLOSE;
    }
    return result;
}

/* Queue a seek relative to the selected origin. */
int sceMcSeek(int fd, int offset, int origin)
{
    int result;
    if (mcRunCmdNo) {
        return mcRunCmdNo;
    }
    if (!mcClientID.serve) {
        return MC_UNBOUND;
    }
    sifParamOrd.fd = fd;
    sifParamOrd.offset = offset;
    sifParamOrd.origin = origin;
    result = sceSifCallRpc(&mcClientID, MC_SEEK, SIF_NOWAIT, &sifParamOrd, sizeof(sifParamOrd),
                           retval, sizeof(int), 0, 0);
    if (!result) {
        mcRunCmdNo = MC_SEEK;
    }
    return result;
}

/* Prepare the DMA buffer and arrange to repair unaligned ends on completion. */
int sceMcRead(int fd, void *buf, int size)
{
    int result;
    if (mcRunCmdNo) {
        return mcRunCmdNo;
    }
    if (!mcClientID.serve) {
        return MC_UNBOUND;
    }
    sifParamOrd.fd = fd;
    sifParamOrd.buf = buf;
    sifParamOrd.size = size;
    sifParamOrd.next = sifParamNext;
    sceSifWriteBackDCache(buf, size);
    sceSifWriteBackDCache(sifParamNext, sizeof(sifParamNext));
    result = sceSifCallRpc(&mcClientID, MC_READ, SIF_NOWAIT, &sifParamOrd, sizeof(sifParamOrd),
                           retval, sizeof(int), mceIntrReadFixAlign, sifParamNext);
    if (!result) {
        mcRunCmdNo = MC_READ;
    }
    return result;
}
