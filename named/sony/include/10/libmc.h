#ifndef LIBMC_H
#define LIBMC_H
#define MC_NAME_MAX 1024
/* Our names for the two mcserv request layouts. */
typedef struct {
    int fd, reserved[2], size, offset, origin;
    void *buf, *next;
    unsigned char data[16];
} McOrd;

typedef struct {
    int port, slot, mode;
    int reserved[2];
    char name[MC_NAME_MAX];
} McFname;
#endif
