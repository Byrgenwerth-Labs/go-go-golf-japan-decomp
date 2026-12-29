/* libmc.c (file name is ours), EE memory card client library. */
#include "libmc.h"

typedef unsigned int size_t;

void *memcpy(void *dst, const void *src, size_t n);
char *strncpy(char *dst, const char *src, size_t n);

void mceGetInfoApdx(void *param);
void mceStorePwd(void *param);

enum {
    MC_GET_INFO = 1,
    MC_WRITE = 6,
    MC_FLUSH = 10,
    MC_CHDIR = 12,
    MC_GET_DIR = 13,
    MC_SET_INFO = 14,
    MC_DELETE = 15,
    MC_FORMAT = 16,
    MC_UNFORMAT = 17,
    MC_ENT_SPACE = 18,
    MC_RENAME = 19
};

#define MC_UNBOUND       (-100)
#define MC_INLINE        16
#define MC_POLL_DELAY    100000
#define MC_INFO_MASK     7
#define MC_NEW_NAME      0x10
#define WRITEBACK_DCACHE 0

static int mcRunCmdNo;
static sceSifClientData mcClientID __attribute__((aligned(64)));
static sceMcTblGetDir buffFileInfo;
static McOrd sifParamOrd __attribute__((aligned(64)));
static McFname sifParamFname;
static int sifParamNext[48] __attribute__((aligned(64)));
static char currentDir[MC_NAME_MAX] __attribute__((aligned(64)));
static int retval[16] __attribute__((aligned(64)));
static int *typeAddr;
static int *freeAddr;
static int *formAddr;

/* Queue an asynchronous write to an open memory card file, inlining up to 16 unaligned leading bytes. */
int sceMcWrite(int fd, const void *buf, int size)
{
    int ret;
    unsigned int i;

    if (mcRunCmdNo) {
        return mcRunCmdNo;
    }
    if (!mcClientID.serve) {
        return MC_UNBOUND;
    }
    sifParamOrd.fd = fd;
    if (size <= MC_INLINE) {
        sifParamOrd.origin = size;
        sifParamOrd.size = 0;
        sifParamOrd.buf = NULL;
    } else {
        sifParamOrd.origin = (((u_int)buf - 1) & ~(MC_INLINE - 1)) + MC_INLINE - (u_int)buf;
        sifParamOrd.size = size - sifParamOrd.origin;
        sifParamOrd.buf = (void *)((const u_char *)buf + sifParamOrd.origin);
    }
    for (i = 0; i < sifParamOrd.origin; i++) {
        sifParamOrd.data[i] = ((const u_char *)buf)[i];
    }
    FlushCache(WRITEBACK_DCACHE);
    ret = sceSifCallRpc(&mcClientID, MC_WRITE, SIF_NOWAIT,
                        &sifParamOrd, sizeof(sifParamOrd), retval,
                        sizeof(int), 0, NULL);
    if (!ret) {
        mcRunCmdNo = MC_WRITE;
    }
    return ret;
}

/* Poll or wait for the active memory card RPC to finish and return its command and result. */
int sceMcSync(int mode, int *cmd, int *result)
{
    int status, delay;

    if (!mcRunCmdNo) {
        return -1;
    }
    status = sceSifCheckStatRpc(&mcClientID.rpcd);
    if (!mode && status) {
        while (sceSifCheckStatRpc(&mcClientID.rpcd)) {
            for (delay = MC_POLL_DELAY; delay; delay--) {
                /* Polling delay. */
            }
        }
        status = 0;
    }
    status = !status;
    if (cmd) {
        *cmd = mcRunCmdNo;
    }
    if (status) {
        mcRunCmdNo = 0;
        if (result) {
            *result = retval[0];
        }
    }
    return status;
}

/* Queue an asynchronous query for a card's type, free clusters, and format status. */
int sceMcGetInfo(int port, int slot, int *type, int *free, int *format)
{
    int ret;

    if (mcRunCmdNo) {
        return mcRunCmdNo;
    }
    if (!mcClientID.serve) {
        return MC_UNBOUND;
    }
    sifParamOrd.port = port;
    sifParamOrd.slot = slot;
    sifParamOrd.next = sifParamNext;
    if (type) {
        sifParamOrd.origin = 1;
    } else {
        sifParamOrd.origin = 0;
    }
    if (free) {
        sifParamOrd.offset = 1;
    } else {
        sifParamOrd.offset = 0;
    }
    if (format) {
        sifParamOrd.size = 1;
    } else {
        sifParamOrd.size = 0;
    }
    typeAddr = type;
    freeAddr = free;
    formAddr = format;
    sceSifWriteBackDCache(sifParamNext, sizeof(sifParamNext));
    ret = sceSifCallRpc(&mcClientID, MC_GET_INFO, SIF_NOWAIT,
                        &sifParamOrd, sizeof(sifParamOrd), retval,
                        sizeof(int), mceGetInfoApdx, sifParamNext);
    if (!ret) {
        mcRunCmdNo = MC_GET_INFO;
    }
    return ret;
}

/* Queue an asynchronous directory listing into the caller's entry table. */
int sceMcGetDir(int port, int slot, const char *name, unsigned int mode,
                int maxent, sceMcTblGetDir *table)
{
    int ret;

    if (mcRunCmdNo) {
        return mcRunCmdNo;
    }
    if (!mcClientID.serve) {
        return MC_UNBOUND;
    }
    sifParamFname.port = port;
    sifParamFname.slot = slot;
    sifParamFname.mode = mode;
    sifParamFname.maxent = maxent;
    sifParamFname.table = table;
    strncpy(sifParamFname.name, name, MC_NAME_MAX - 1);
    sifParamFname.name[MC_NAME_MAX - 1] = 0;
    sceSifWriteBackDCache(table, maxent * sizeof(*table));
    ret = sceSifCallRpc(&mcClientID, MC_GET_DIR, SIF_NOWAIT,
                        &sifParamFname, sizeof(sifParamFname), retval,
                        sizeof(int), 0, NULL);
    if (!ret) {
        mcRunCmdNo = MC_GET_DIR;
    }
    return ret;
}

/* Queue an asynchronous change of the current working directory on a memory card. */
int sceMcChdir(int port, int slot, const char *name, char *pwd)
{
    int ret;

    if (mcRunCmdNo) {
        return mcRunCmdNo;
    }
    if (!mcClientID.serve) {
        return MC_UNBOUND;
    }
    sifParamFname.port = port;
    sifParamFname.slot = slot;
    sifParamFname.table = currentDir;
    strncpy(sifParamFname.name, name, MC_NAME_MAX - 1);
    sifParamFname.name[MC_NAME_MAX - 1] = 0;
    sceSifWriteBackDCache(currentDir, sizeof(currentDir));
    ret = sceSifCallRpc(&mcClientID, MC_CHDIR, SIF_NOWAIT,
                        &sifParamFname, sizeof(sifParamFname), retval,
                        sizeof(int), mceStorePwd, pwd);
    if (!ret) {
        mcRunCmdNo = MC_CHDIR;
    }
    return ret;
}

/* Queue an asynchronous format of a memory card. */
int sceMcFormat(int port, int slot)
{
    int ret;

    if (mcRunCmdNo) {
        return mcRunCmdNo;
    }
    if (!mcClientID.serve) {
        return MC_UNBOUND;
    }
    sifParamOrd.port = port;
    sifParamOrd.slot = slot;
    ret = sceSifCallRpc(&mcClientID, MC_FORMAT, SIF_NOWAIT,
                        &sifParamOrd, sizeof(sifParamOrd), retval,
                        sizeof(int), 0, NULL);
    if (!ret) {
        mcRunCmdNo = MC_FORMAT;
    }
    return ret;
}

/* Queue an asynchronous deletion of a file or directory on a memory card. */
int sceMcDelete(int port, int slot, const char *name)
{
    int ret;

    if (mcRunCmdNo) {
        return mcRunCmdNo;
    }
    if (!mcClientID.serve) {
        return MC_UNBOUND;
    }
    strncpy(sifParamFname.name, name, MC_NAME_MAX - 1);
    sifParamFname.name[MC_NAME_MAX - 1] = 0;
    sifParamFname.port = port;
    sifParamFname.slot = slot;
    sifParamFname.mode = 0;
    ret = sceSifCallRpc(&mcClientID, MC_DELETE, SIF_NOWAIT,
                        &sifParamFname, sizeof(sifParamFname), retval,
                        sizeof(int), 0, NULL);
    if (!ret) {
        mcRunCmdNo = MC_DELETE;
    }
    return ret;
}

/* Queue an asynchronous flush for an open memory card file descriptor. */
int sceMcFlush(int fd)
{
    int ret;

    if (mcRunCmdNo) {
        return mcRunCmdNo;
    }
    if (!mcClientID.serve) {
        return MC_UNBOUND;
    }
    sifParamOrd.fd = fd;
    ret = sceSifCallRpc(&mcClientID, MC_FLUSH, SIF_NOWAIT,
                        &sifParamOrd, sizeof(sifParamOrd), retval,
                        sizeof(int), 0, NULL);
    if (!ret) {
        mcRunCmdNo = MC_FLUSH;
    }
    return ret;
}

/* Queue an asynchronous update of a file's timestamps or attributes on a memory card. */
int sceMcSetFileInfo(int port, int slot, const char *name, const void *info, int flags)
{
    int ret;

    if (mcRunCmdNo) {
        return mcRunCmdNo;
    }
    if (!mcClientID.serve) {
        return MC_UNBOUND;
    }
    sifParamFname.port = port;
    sifParamFname.slot = slot;
    flags &= MC_INFO_MASK;
    sifParamFname.mode = flags;
    memcpy(&buffFileInfo, info, sizeof(buffFileInfo));
    sifParamFname.table = &buffFileInfo;
    strncpy(sifParamFname.name, name, MC_NAME_MAX - 1);
    sifParamFname.name[MC_NAME_MAX - 1] = 0;
    FlushCache(WRITEBACK_DCACHE);
    ret = sceSifCallRpc(&mcClientID, MC_SET_INFO, SIF_NOWAIT,
                        &sifParamFname, sizeof(sifParamFname), retval,
                        sizeof(int), 0, NULL);
    if (!ret) {
        mcRunCmdNo = MC_SET_INFO;
    }
    return ret;
}

/* Queue an asynchronous rename of a file or directory on a memory card. */
int sceMcRename(int port, int slot, const char *name, const char *newName)
{
    int ret;

    if (mcRunCmdNo) {
        return mcRunCmdNo;
    }
    if (!mcClientID.serve) {
        return MC_UNBOUND;
    }
    sifParamFname.port = port;
    sifParamFname.slot = slot;
    sifParamFname.mode = MC_NEW_NAME;
    strncpy(sifParamFname.name, name, MC_NAME_MAX - 1);
    sifParamFname.name[MC_NAME_MAX - 1] = 0;
    strncpy((char *)buffFileInfo.EntryName, newName, sizeof(buffFileInfo.EntryName));
    buffFileInfo.EntryName[sizeof(buffFileInfo.EntryName) - 1] = 0;
    sifParamFname.table = &buffFileInfo;
    FlushCache(WRITEBACK_DCACHE);
    ret = sceSifCallRpc(&mcClientID, MC_SET_INFO, SIF_NOWAIT,
                        &sifParamFname, sizeof(sifParamFname), retval,
                        sizeof(int), 0, NULL);
    if (!ret) {
        mcRunCmdNo = MC_RENAME;
    }
    return ret;
}

/* Queue an asynchronous unformat of a memory card. */
int sceMcUnformat(int port, int slot)
{
    int ret;

    if (mcRunCmdNo) {
        return mcRunCmdNo;
    }
    if (!mcClientID.serve) {
        return MC_UNBOUND;
    }
    sifParamOrd.port = port;
    sifParamOrd.slot = slot;
    ret = sceSifCallRpc(&mcClientID, MC_UNFORMAT, SIF_NOWAIT,
                        &sifParamOrd, sizeof(sifParamOrd), retval,
                        sizeof(int), 0, NULL);
    if (!ret) {
        mcRunCmdNo = MC_UNFORMAT;
    }
    return ret;
}

/* Queue an asynchronous query for free directory entry space in a directory. */
int sceMcGetEntSpace(int port, int slot, const char *name)
{
    int ret;

    if (mcRunCmdNo) {
        return mcRunCmdNo;
    }
    if (!mcClientID.serve) {
        return MC_UNBOUND;
    }
    sifParamFname.port = port;
    sifParamFname.slot = slot;
    strncpy(sifParamFname.name, name, MC_NAME_MAX - 1);
    sifParamFname.name[MC_NAME_MAX - 1] = 0;
    ret = sceSifCallRpc(&mcClientID, MC_ENT_SPACE, SIF_NOWAIT,
                        &sifParamFname, sizeof(sifParamFname), retval,
                        sizeof(int), 0, NULL);
    if (!ret) {
        mcRunCmdNo = MC_ENT_SPACE;
    }
    return ret;
}
