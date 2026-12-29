#ifndef LIBMC_H
#define LIBMC_H
#include "sif.h"

#define MC_NAME_MAX 1024

/* Directory entry layout from the game's include/types.h. */
typedef struct {
    struct {
        unsigned char Resv2;
        unsigned char Sec;
        unsigned char Min;
        unsigned char Hour;
        unsigned char Day;
        unsigned char Month;
        unsigned short Year;
    } _Create;
    struct {
        unsigned char Resv2;
        unsigned char Sec;
        unsigned char Min;
        unsigned char Hour;
        unsigned char Day;
        unsigned char Month;
        unsigned short Year;
    } _Modify;
    unsigned int FileSizeByte;
    unsigned short AttrFile;
    unsigned short Reserve1;
    unsigned int Reserve2[2];
    unsigned char EntryName[32];
} __attribute__((aligned(64))) sceMcTblGetDir;

/* Our names for the two mcserv request layouts . */
typedef struct {
    int fd;
    int port;
    int slot;
    int size;
    int offset;
    int origin;
    void *buf;
    void *next;
    unsigned char data[16];
} McOrd;

typedef struct {
    int port;
    int slot;
    int mode;
    int maxent;
    void *table;
    char name[MC_NAME_MAX];
} McFname;

int sceMcWrite(int fd, const void *buf, int size);
int sceMcSync(int mode, int *cmd, int *result);
int sceMcGetInfo(int port, int slot, int *type, int *free, int *format);
int sceMcGetDir(int port, int slot, const char *name, unsigned int mode, int maxent, sceMcTblGetDir *table);
int sceMcChdir(int port, int slot, const char *name, char *pwd);
int sceMcFormat(int port, int slot);
int sceMcDelete(int port, int slot, const char *name);
int sceMcFlush(int fd);
int sceMcSetFileInfo(int port, int slot, const char *name, const void *info, int flags);
int sceMcRename(int port, int slot, const char *name, const char *newName);
int sceMcUnformat(int port, int slot);
int sceMcGetEntSpace(int port, int slot, const char *name);
#endif
