/* loadfile.h (header name is ours). */
#ifndef LOADFILE_H
#define LOADFILE_H
#include "sif.h"

#define LF_SERVER 0x80000006

enum {
    LF_MODULE = 0,
    LF_ELF = 1,
    LF_SET = 2,
    LF_GET = 3,
    LF_BIND_ERROR = -0x10000,
    LF_RPC_ERROR = -0x10001,
    LF_BAD_TYPE = -0x10002,
    LF_NO_ENTRY = -0x10003,
    LF_LIMIT = 252,
    LF_MODULE_REPLY = 4,
    LF_ELF_REPLY = 16,
    LF_IO_SIZE = 32,
    LF_BYTE = 0,
    LF_HALF = 1,
    LF_WORD = 2
};

typedef struct {
    u_int code0;
    u_int code1;
    char data0[LF_LIMIT];
    char data1[LF_LIMIT];
} _sceLoadFileData;

#endif
