#ifndef CDVDPRIV_H
#define CDVDPRIV_H
#include "libcdvd.h"
#include "sifrpc.h"

/* Kernel thread info struct from the game project's include/types.h. */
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

int PollSema(int id);
int SignalSema(int id);
int GetThreadId(void);
int ReferThreadStatus(int tid, struct ThreadParam *info);

/* Names are ours. */
#define UNCACHED(p) ((void *)((u_int)(p) | 0x20000000))
#define DMA_ALIGN __attribute__((aligned(64)))
#define SIF_BIND_DELAY 0x100000
#define CD_INIT_SERVER 0x80000592
#define CD_SEARCH_SERVER 0x80000597
#define CD_DISKREADY_SERVER 0x8000059a

enum {
    CD_SECTOR_SIZE = 2048, CD_MODE2_SIZE = 2328, CD_RAW_SIZE = 2340,
    CD_TOC_SIZE = 2064, CD_SHORT_TOC_SIZE = 1024,
    CD_ILINK_ID_SIZE = 8, CD_MODEL_NAME_SIZE = 16
};
enum {
    CD_POLL = 1, CD_NOT_READY = 6, CD_PATH = 256,
    CD_2048 = 0, CD_2328 = 1, CD_2340 = 2,
    CD_INIT = 0, CD_INIT_NODISC = 1, CD_EXIT = 5
};
enum {
    CD_RPC_READ = 1, CD_RPC_TOC = 4, CD_RPC_SEEK = 5,
    CD_RPC_STANDBY = 6, CD_RPC_STOP = 7, CD_RPC_PAUSE = 8,
    CD_RPC_STREAM = 9, CD_RPC_READ_IOP = 13, CD_RPC_READY = 14
};
enum {
    CD_RPC_CLOCK = 1, CD_RPC_DISK = 3, CD_RPC_ERROR = 4, CD_RPC_TRAY = 5,
    CD_RPC_RI = 6, CD_RPC_WI = 7, CD_RPC_STATUS = 0x0c, CD_RPC_BREAK = 0x16,
    CD_RPC_RM = 0x1a, CD_RPC_WM = 0x1b
};
enum {
    CD_STREAM_START = 1, CD_STREAM_READ = 2, CD_STREAM_STOP = 3,
    CD_STREAM_INIT = 5
};
enum {
    CD_CB_READ = 1, CD_CB_TOC = 3, CD_CB_SEEK = 4, CD_CB_STANDBY = 5,
    CD_CB_STOP = 6, CD_CB_PAUSE = 7
};

/* Our type name for the two partial cache lines returned by DMA reads. */
typedef struct {
    int firstSize, lastSize;
    u_char *firstDst, *lastDst;
    u_char first[64], last[64];
} SifReadEdges;

/* Our type names for libcdvd RPC request packets. */
typedef struct {
    sceCdlFILE file;
    char name[CD_PATH];
    sceCdlFILE *dest;
} CdSearch;

typedef struct {
    u_int lbn, sectors;
    void *buffer;
    sceCdRMode mode;
    SifReadEdges *edges;
    u_int *position;
} CdRead;

typedef struct {
    void *buffer;
    u_int reserved[2];
} CdToc;

/* Our type name for streaming RPC requests. */
typedef struct {
    u_int lbn, sectors;
    void *buf;
    u_int command;
    sceCdRMode mode;
} CdStreamRequest;

/* These libcdvd globals live in .data (libcdvd was built with -G0). */
extern int CD_debug;
extern volatile int ncmd_semid;
extern volatile int scmd_semid;
extern volatile int cb_semid;
extern volatile int c_cb_sem;
extern int _rd_bind;
extern int _ncmd_bind;
extern int _scmd_bind;
extern int _scmd_bk_bind;
extern volatile int sceCdCbfunc_num;
extern int my_thid;
extern struct ThreadParam my_th_info;
extern sceSifClientData cdrd;
extern sceSifClientData cdrc;
extern u_int _Read_cur_pos[4];
extern sceCdRMode dum_mode;

void cmd_sem_init(void);
void cdvd_exit(void);
int ncmd_prechk(void);
int scmd_prechk(void);
int sceCdSync(int mode);
int sceCdSyncS(int mode);
void cd_callback(void *arg);
void cd_read_intr(void *arg);

int sceCdSearchFile(sceCdlFILE *fp, const char *name);
int sceCdNcmdDiskReady(void);
int sceCdRead(u_int lbn, u_int sectors, void *buf, sceCdRMode *mode);
int sceCdReadIOPm(u_int lbn, u_int sectors, void *buf, sceCdRMode *mode);
int sceCdGetToc(u_char *toc);
int sceCdSeek(u_int lbn);
int sceCdStandby(void);
int sceCdStop(void);
int sceCdPause(void);
int sceCdInit(int init_mode);
int sceCdDiskReady(int mode);
int sceCdBreak(void);
int sceCdGetDiskType(void);
int sceCdStatus(void);
int sceCdGetError(void);
int _sceCdRI(u_char *id, u_int *status);
int _sceCdRM(u_char *model, u_int *status);
int _sceCdWI(u_char *id, u_int *status);
int _sceCdWM(u_char *model, u_int *status);
int sceCdReadClock(sceCdCLOCK *clock);
int sceCdTrayReq(int mode, u_int *traychk);
int sceCdStInit(u_int bufmax, u_int bankmax, u_int iop_bufaddr);
int sceCdStStart(u_int lbn, sceCdRMode *mode);
int sceCdStStop(void);
int sceCdStRead(u_int sectors, u_int *buf, u_int mode, u_int *err);
int sceCdStream(u_int lbn, u_int sectors, void *buf, u_int command, sceCdRMode *mode);
#endif
