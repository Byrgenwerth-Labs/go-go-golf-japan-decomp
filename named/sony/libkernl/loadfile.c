/* loadfile.c (file name is ours), EE SIF IOP module/file loader RPC client. */
#include "loadfile.h"

/* Placed in .data to match libkernl (-G0) even when compiled under -G8. */
static int _bind_check = -1;
static _sceLoadFileData _senddata __attribute__((aligned(CACHE_LINE)));
static sceSifClientData cd __attribute__((aligned(CACHE_LINE)));

/* Bind the EE SIF RPC client to the IOP loadfile server if not already bound. */
static int _lf_bind(void)
{
    int delay;

    if (_bind_check < 0) {
        for (;;) {
            if (sceSifBindRpc(&cd, LF_SERVER, 0) < 0) {
                return -1;
            }
            if (cd.serve) {
                _bind_check = 0;
                return 0;
            }
            for (delay = BIND_DELAY; delay--; ) {
            }
        }
    }
    return 0;
}

/* Reset the loadfile RPC binding state so the next load rebinds to the IOP server. */
int sceSifLoadFileReset(void)
{
    _bind_check = -1;
    return 0;
}

/* Send an IOP module load request and optional argument block to the loadfile RPC server. */
static int _sceSifLoadModule(const char *name, int args, const char *argp, u_int command)
{
    if (_lf_bind() < 0) {
        return LF_BIND_ERROR;
    }
    strncpy(_senddata.data0, name, LF_LIMIT);
    _senddata.data0[LF_LIMIT - 1] = 0;
    if (argp) {
        if (args > LF_LIMIT) {
            memcpy(_senddata.data1, argp, LF_LIMIT);
            _senddata.code0 = LF_LIMIT;
        } else {
            memcpy(_senddata.data1, argp, args);
            _senddata.code0 = args;
        }
    } else {
        _senddata.data1[0] = 0;
        _senddata.code0 = 0;
    }
    if (sceSifCallRpc(&cd, command, 0, &_senddata, sizeof(_senddata),
                      &_senddata, LF_MODULE_REPLY, NULL, NULL) < 0) {
        return LF_RPC_ERROR;
    }
    return _senddata.code0;
}

/* Send an ELF load request to the loadfile RPC server and return its entry point and GP. */
static int _sceSifLoadElfPart(const char *name, const char *section, sceExecData *exec, u_int command)
{
    if (_lf_bind() < 0) {
        return LF_BIND_ERROR;
    }
    strncpy(_senddata.data0, name, LF_LIMIT);
    _senddata.data0[LF_LIMIT - 1] = 0;
    strncpy(_senddata.data1, section, LF_LIMIT);
    _senddata.data1[LF_LIMIT - 1] = 0;
    if (sceSifCallRpc(&cd, command, 0, &_senddata, sizeof(_senddata),
                      &_senddata, LF_ELF_REPLY, NULL, NULL) < 0) {
        return LF_RPC_ERROR;
    }
    if (!_senddata.code0) {
        return LF_NO_ENTRY;
    }
    exec->epc = _senddata.code0;
    exec->gp = _senddata.code1;
    return 0;
}

/* Write a byte, halfword, or word to an IOP memory address via the loadfile RPC server. */
int sceSifSetIopAddr(void *addr, const void *data, u_int type)
{
    if (_lf_bind() < 0) {
        return LF_BIND_ERROR;
    }
    _senddata.code0 = (u_int)addr;
    _senddata.code1 = type;
    if (type == LF_BYTE) {
        *(u_char *)_senddata.data0 = *(const u_char *)data;
    } else if (type == LF_HALF) {
        *(u_short *)_senddata.data0 = *(const u_short *)data;
    } else if (type == LF_WORD) {
        *(u_int *)_senddata.data0 = *(const u_int *)data;
    } else {
        return LF_BAD_TYPE;
    }
    if (sceSifCallRpc(&cd, LF_SET, 0, &_senddata, LF_IO_SIZE,
                      &_senddata, LF_ELF_REPLY, NULL, NULL) < 0) {
        return LF_RPC_ERROR;
    }
    return 0;
}
