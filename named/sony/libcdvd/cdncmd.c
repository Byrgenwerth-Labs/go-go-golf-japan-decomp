/* libcdvd file search and non-blocking disc command RPC wrappers.
   The file name cdncmd.c is ours. */
#include "cdvdpriv.h"

static int _sf_bind = -1;
static int _scmd_dr_bind = -1;
static int _it_bind = -1;
static int ncmdrdata[16] DMA_ALIGN;
static u_int scmdrdata[264] DMA_ALIGN;
static CdSearch _sf_data DMA_ALIGN;
static int sfrdata[16] DMA_ALIGN;
static sceSifClientData cdrdsf;
static sceSifClientData cdit;
static sceSifClientData cddr;
static SifReadEdges _rd_intr_data DMA_ALIGN;
static CdRead _rd_data DMA_ALIGN;
static CdToc _gt_data __attribute__((aligned(16)));
static u_char tocbf[CD_TOC_SIZE] DMA_ALIGN;
static u_int _lbn_prm[4] __attribute__((aligned(16)));
static int _i_mode[4] __attribute__((aligned(16)));
static int _dr_mode[4] __attribute__((aligned(16)));
static u_char ilinkdt[16] __attribute__((aligned(16)));
static int _tray_mode[4] __attribute__((aligned(16)));
static CdStreamRequest _rs_data __attribute__((aligned(16)));

/* Look up a file by path on the disc via the IOP search RPC server. */
int sceCdSearchFile(sceCdlFILE *fp, const char *name)
{
    int i;
    int ret;
    u_char *src, *dst;

    cmd_sem_init();
    if (PollSema(ncmd_semid) != ncmd_semid) {
        return 0;
    }
    ReferThreadStatus(my_thid, &my_th_info);
    if (sceCdSync(CD_POLL)) {
        SignalSema(ncmd_semid);
        return 0;
    }
    sceSifInitRpc(0);
    if (_sf_bind < 0) {
        while (1) {
            if (sceSifBindRpc(&cdrdsf, CD_SEARCH_SERVER, 0) < 0) {
                if (CD_debug > 0) {
                    printf("Libcdvd bind err CdSearchFile\n");
                }
                i = SIF_BIND_DELAY;
                while (i--)
                    ;
            } else {
                if (cdrdsf.serve != 0) {
                    break;
                }
                i = SIF_BIND_DELAY;
                while (i--)
                    ;
            }
        }
        _sf_bind = 0;
    }
    for (i = 0; i < CD_PATH; i++) {
        if ((_sf_data.name[i] = name[i]) == '\0') {
            break;
        }
    }
    if (i == CD_PATH) {
        _sf_data.name[CD_PATH - 1] = '\0';
    }
    _sf_data.dest = &_sf_data.file;
    if (CD_debug > 0) {
        printf("ee call cmd search %s\n", _sf_data.name);
    }
    sceSifWriteBackDCache(&_sf_data, sizeof(_sf_data));
    if (sceSifCallRpc(&cdrdsf, 0, 0, &_sf_data, sizeof(_sf_data),
                      sfrdata, sizeof(int), 0, 0) < 0) {
        SignalSema(ncmd_semid);
        return 0;
    }
    src = (u_char *)&_sf_data.file;
    dst = (u_char *)fp;
    for (i = 0; i < sizeof(sceCdlFILE); i++) {
        *dst++ = *src++;
    }
    if (CD_debug > 0) {
        printf("search name %s\n", fp->name);
    }
    if (CD_debug > 0) {
        printf("search size %d\n", fp->size);
    }
    if (CD_debug > 0) {
        printf("search loc lbn %d\n", fp->lsn);
    }
    ret = *(int *)UNCACHED(sfrdata);
    SignalSema(ncmd_semid);
    return ret;
}

/* Query whether the disc drive is ready to accept an N-command. */
int sceCdNcmdDiskReady(void)
{
    if (!ncmd_prechk()) {
        return 0;
    }
    if (sceSifCallRpc(&cdrd, CD_RPC_READY, 0, 0, 0,
                      ncmdrdata, sizeof(int), 0, 0) < 0) {
        SignalSema(ncmd_semid);
        return 0;
    }
    SignalSema(ncmd_semid);
    return *(int *)UNCACHED(ncmdrdata);
}

/* Start an asynchronous disc read into EE memory. */
int sceCdRead(u_int lbn, u_int sectors, void *buf, sceCdRMode *mode)
{
    int size;

    if (sceCdNcmdDiskReady() == CD_NOT_READY) {
        return 0;
    }
    if (!ncmd_prechk()) {
        return 0;
    }
    _rd_data.lbn = lbn;
    _rd_data.sectors = sectors;
    _rd_data.buffer = buf;
    _rd_data.mode.trycount = mode->trycount;
    _rd_data.mode.spindlctrl = mode->spindlctrl;
    _rd_data.mode.datapattern = mode->datapattern;
    _rd_data.edges = &_rd_intr_data;
    _rd_data.position = _Read_cur_pos;
    switch (mode->datapattern) {
    case CD_2048:
        size = sectors * CD_SECTOR_SIZE;
        break;
    case CD_2328:
        size = sectors * CD_MODE2_SIZE;
        break;
    case CD_2340:
        size = sectors * CD_RAW_SIZE;
        break;
    default:
        size = sectors * CD_SECTOR_SIZE;
        break;
    }
    _Read_cur_pos[0] = 0;
    sceSifWriteBackDCache(buf, size);
    sceSifWriteBackDCache(&_rd_intr_data, sizeof(_rd_intr_data));
    sceSifWriteBackDCache(&_rd_data, sizeof(_rd_data));
    sceSifWriteBackDCache(_Read_cur_pos, sizeof(u_int));
    if (CD_debug > 0) {
        printf("call cdread cmd\n");
    }
    sceCdCbfunc_num = CD_CB_READ;
    c_cb_sem = 1;
    if (sceSifCallRpc(&cdrd, CD_RPC_READ, SIF_NOWAIT, &_rd_data, sizeof(_rd_data),
                      0, 0, cd_read_intr, &_rd_intr_data) < 0) {
        sceCdCbfunc_num = 0;
        c_cb_sem = 0;
        SignalSema(ncmd_semid);
        return 0;
    }
    if (CD_debug > 0) {
        printf("cdread end\n");
    }
    SignalSema(ncmd_semid);
    return 1;
}

/* Start an asynchronous disc read directly into IOP memory. */
int sceCdReadIOPm(u_int lbn, u_int sectors, void *buf, sceCdRMode *mode)
{
    if (sceCdNcmdDiskReady() == CD_NOT_READY) {
        return 0;
    }
    if (!ncmd_prechk()) {
        return 0;
    }
    _rd_data.lbn = lbn;
    _rd_data.sectors = sectors;
    _rd_data.buffer = buf;
    _rd_data.mode.trycount = mode->trycount;
    _rd_data.mode.spindlctrl = mode->spindlctrl;
    _rd_data.mode.datapattern = mode->datapattern;
    _rd_data.edges = &_rd_intr_data;
    _rd_data.position = _Read_cur_pos;
    sceSifWriteBackDCache(&_rd_data, sizeof(_rd_data));
    sceCdCbfunc_num = CD_CB_READ;
    c_cb_sem = 1;
    if (sceSifCallRpc(&cdrd, CD_RPC_READ_IOP, SIF_NOWAIT, &_rd_data, sizeof(_rd_data),
                      0, 0, cd_callback, &sceCdCbfunc_num) < 0) {
        sceCdCbfunc_num = 0;
        c_cb_sem = 0;
        SignalSema(ncmd_semid);
        return 0;
    }
    if (CD_debug > 0) {
        printf("cdread end\n");
    }
    SignalSema(ncmd_semid);
    return 1;
}

/* Read the disc Table of Contents synchronously into toc. */
int sceCdGetToc(u_char *toc)
{
    int ret;

    if (!ncmd_prechk()) {
        return 0;
    }
    _gt_data.buffer = tocbf;
    sceSifWriteBackDCache(tocbf, sizeof(tocbf));
    sceSifWriteBackDCache(&_gt_data, sizeof(_gt_data));
    sceCdCbfunc_num = CD_CB_TOC;
    if (sceSifCallRpc(&cdrd, CD_RPC_TOC, 0, &_gt_data, sizeof(_gt_data),
                      ncmdrdata, sizeof(int) * 2, 0, 0) < 0) {
        sceCdCbfunc_num = 0;
        SignalSema(ncmd_semid);
        return 0;
    }
    sceCdCbfunc_num = 0;
    ret = ncmdrdata[0];
    if (ncmdrdata[1] == 0) {
        memcpy(toc, UNCACHED(tocbf), CD_SHORT_TOC_SIZE);
    } else {
        memcpy(toc, UNCACHED(tocbf), CD_TOC_SIZE);
    }
    SignalSema(ncmd_semid);
    return ret;
}

/* Start an asynchronous seek to logical block lbn. */
int sceCdSeek(u_int lbn)
{
    if (sceCdNcmdDiskReady() == CD_NOT_READY) {
        return 0;
    }
    if (!ncmd_prechk()) {
        return 0;
    }
    _lbn_prm[0] = lbn;
    sceSifWriteBackDCache(_lbn_prm, sizeof(u_int));
    sceCdCbfunc_num = CD_CB_SEEK;
    c_cb_sem = 1;
    if (sceSifCallRpc(&cdrd, CD_RPC_SEEK, SIF_NOWAIT, _lbn_prm, sizeof(u_int),
                      0, 0, cd_callback, &sceCdCbfunc_num) < 0) {
        sceCdCbfunc_num = 0;
        c_cb_sem = 0;
        SignalSema(ncmd_semid);
        return 0;
    }
    SignalSema(ncmd_semid);
    return 1;
}

/* Start an asynchronous disc standby command. */
int sceCdStandby(void)
{
    if (sceCdNcmdDiskReady() == CD_NOT_READY) {
        return 0;
    }
    if (!ncmd_prechk()) {
        return 0;
    }
    sceCdCbfunc_num = CD_CB_STANDBY;
    c_cb_sem = 1;
    if (sceSifCallRpc(&cdrd, CD_RPC_STANDBY, SIF_NOWAIT, 0, 0,
                      0, 0, cd_callback, &sceCdCbfunc_num) < 0) {
        sceCdCbfunc_num = 0;
        c_cb_sem = 0;
        SignalSema(ncmd_semid);
        return 0;
    }
    SignalSema(ncmd_semid);
    return 1;
}

/* Start an asynchronous disc stop command. */
int sceCdStop(void)
{
    if (sceCdNcmdDiskReady() == CD_NOT_READY) {
        return 0;
    }
    if (!ncmd_prechk()) {
        return 0;
    }
    sceCdCbfunc_num = CD_CB_STOP;
    c_cb_sem = 1;
    if (sceSifCallRpc(&cdrd, CD_RPC_STOP, SIF_NOWAIT, 0, 0,
                      0, 0, cd_callback, &sceCdCbfunc_num) < 0) {
        sceCdCbfunc_num = 0;
        c_cb_sem = 0;
        SignalSema(ncmd_semid);
        return 0;
    }
    SignalSema(ncmd_semid);
    return 1;
}

/* Start an asynchronous disc pause command. */
int sceCdPause(void)
{
    if (sceCdNcmdDiskReady() == CD_NOT_READY) {
        return 0;
    }
    if (!ncmd_prechk()) {
        return 0;
    }
    sceCdCbfunc_num = CD_CB_PAUSE;
    c_cb_sem = 1;
    if (sceSifCallRpc(&cdrd, CD_RPC_PAUSE, SIF_NOWAIT, 0, 0,
                      0, 0, cd_callback, &sceCdCbfunc_num) < 0) {
        sceCdCbfunc_num = 0;
        c_cb_sem = 0;
        SignalSema(ncmd_semid);
        return 0;
    }
    SignalSema(ncmd_semid);
    return 1;
}

/* Initialize or shut down the EE libcdvd RPC client. */
int sceCdInit(int init_mode)
{
    int i;

    if (sceCdSyncS(CD_POLL)) {
        return 0;
    }
    sceSifInitRpc(0);
    my_thid = GetThreadId();
    _sf_bind = -1;
    _rd_bind = -1;
    _ncmd_bind = -1;
    _scmd_bind = -1;
    _scmd_dr_bind = -1;
    _scmd_bk_bind = -1;
    _it_bind = -1;
    while (1) {
        if (sceSifBindRpc(&cdit, CD_INIT_SERVER, 0) < 0) {
            if (CD_debug > 0) {
                printf("Libcdvd bind err CD_Init\n");
            }
            i = SIF_BIND_DELAY;
            while (i--)
                ;
        } else {
            if (cdit.serve != 0) {
                break;
            }
            i = SIF_BIND_DELAY;
            while (i--)
                ;
        }
    }
    _it_bind = 0;
    _i_mode[0] = init_mode;
    sceSifWriteBackDCache(_i_mode, sizeof(int));
    if (sceSifCallRpc(&cdit, 0, 0, _i_mode, sizeof(int), 0, 0, 0, 0) < 0) {
        return 0;
    }
    switch (init_mode) {
    case CD_INIT:
    case CD_INIT_NODISC:
        break;
    case CD_EXIT:
        if (CD_debug > 0) {
            printf("Libcdvd Exit\n");
        }
        cdvd_exit();
        ncmd_semid = -1;
        scmd_semid = -1;
        cb_semid = -1;
        return 1;
    }
    cmd_sem_init();
    return 1;
}

/* Wait for or poll whether the disc drive is ready via the IOP DiskReady RPC. */
int sceCdDiskReady(int mode)
{
    int i;
    int sid;

    if (CD_debug > 0) {
        printf("DiskReady 0\n");
    }
    cmd_sem_init();
    sid = PollSema(scmd_semid);
    if (scmd_semid != sid) {
        return CD_NOT_READY;
    }
    if (sceCdSyncS(CD_POLL)) {
        SignalSema(scmd_semid);
        return CD_NOT_READY;
    }
    sceSifInitRpc(0);
    if (_scmd_dr_bind < 0) {
        while (1) {
            if (sceSifBindRpc(&cddr, CD_DISKREADY_SERVER, 0) < 0) {
                if (CD_debug > 0) {
                    printf("Libcdvd bind err CdDiskReady\n");
                }
                i = SIF_BIND_DELAY;
                while (i--)
                    ;
            } else {
                if (cddr.serve != 0) {
                    break;
                }
                i = SIF_BIND_DELAY;
                while (i--)
                    ;
            }
        }
        _scmd_dr_bind = 0;
    }
    _dr_mode[0] = mode;
    sceSifWriteBackDCache(_dr_mode, sizeof(int));
    if (sceSifCallRpc(&cddr, 0, 0, _dr_mode, sizeof(int),
                      scmdrdata, sizeof(int), 0, 0) < 0) {
        SignalSema(scmd_semid);
        return CD_NOT_READY;
    }
    if (CD_debug > 0) {
        printf("DiskReady ended\n");
    }
    SignalSema(scmd_semid);
    return *(int *)UNCACHED(scmdrdata);
}

/* Abort an in-progress non-blocking disc command. */
int sceCdBreak(void)
{
    if (!scmd_prechk()) {
        return 0;
    }
    if (sceSifCallRpc(&cdrc, CD_RPC_BREAK, 0, 0, 0,
                      scmdrdata, sizeof(int), 0, 0) < 0) {
        SignalSema(scmd_semid);
        return 0;
    }
    SignalSema(scmd_semid);
    return *(int *)UNCACHED(scmdrdata);
}

/* Query the type of disc currently in the drive. */
int sceCdGetDiskType(void)
{
    if (!scmd_prechk()) {
        return 0;
    }
    if (sceSifCallRpc(&cdrc, CD_RPC_DISK, 0, 0, 0,
                      scmdrdata, sizeof(int), 0, 0) < 0) {
        SignalSema(scmd_semid);
        return 0;
    }
    SignalSema(scmd_semid);
    return *(int *)UNCACHED(scmdrdata);
}

/* Query the current drive status bits. */
int sceCdStatus(void)
{
    int ret;

    if (!scmd_prechk()) {
        return -1;
    }
    if (sceSifCallRpc(&cdrc, CD_RPC_STATUS, 0, 0, 0,
                      scmdrdata, sizeof(int), 0, 0) < 0) {
        SignalSema(scmd_semid);
        return -1;
    }
    ret = *(int *)UNCACHED(scmdrdata);
    SignalSema(scmd_semid);
    if (CD_debug > 1) {
        printf("status called\n");
    }
    return ret;
}

/* Query the error code from the last disc command. */
int sceCdGetError(void)
{
    if (!scmd_prechk()) {
        return -1;
    }
    if (sceSifCallRpc(&cdrc, CD_RPC_ERROR, 0, 0, 0,
                      scmdrdata, sizeof(int), 0, 0) < 0) {
        SignalSema(scmd_semid);
        return -1;
    }
    SignalSema(scmd_semid);
    return *(int *)UNCACHED(scmdrdata);
}

/* Read the 8-byte console i.Link ID and return its status via S-command RPC. */
int _sceCdRI(u_char *id, u_int *status)
{
    int ret;

    if (!scmd_prechk()) {
        return 0;
    }
    if (sceSifCallRpc(&cdrc, CD_RPC_RI, 0, 0, 0,
                      scmdrdata, sizeof(int) * 4, 0, 0) < 0) {
        SignalSema(scmd_semid);
        return 0;
    }
    memcpy(id, UNCACHED(&scmdrdata[2]), CD_ILINK_ID_SIZE);
    *status = *(u_int *)UNCACHED(&scmdrdata[1]);
    ret = *(int *)UNCACHED(&scmdrdata[0]);
    SignalSema(scmd_semid);
    return ret;
}

/* Read the 16-byte console model name and return its status via S-command RPC. */
int _sceCdRM(u_char *model, u_int *status)
{
    int ret;

    if (!scmd_prechk()) {
        return 0;
    }
    if (sceSifCallRpc(&cdrc, CD_RPC_RM, 0, 0, 0,
                      scmdrdata, sizeof(int) * 6, 0, 0) < 0) {
        SignalSema(scmd_semid);
        return 0;
    }
    memcpy(model, UNCACHED(&scmdrdata[2]), CD_MODEL_NAME_SIZE);
    *status = *(u_int *)UNCACHED(&scmdrdata[1]);
    ret = *(int *)UNCACHED(&scmdrdata[0]);
    SignalSema(scmd_semid);
    return ret;
}

/* Write the 8-byte console i.Link ID and return its status via S-command RPC (guess). */
int _sceCdWI(u_char *id, u_int *status)
{
    int ret;

    if (!scmd_prechk()) {
        return 0;
    }
    memcpy(ilinkdt, id, CD_ILINK_ID_SIZE);
    sceSifWriteBackDCache(ilinkdt, CD_ILINK_ID_SIZE);
    if (sceSifCallRpc(&cdrc, CD_RPC_WI, 0, ilinkdt, CD_ILINK_ID_SIZE,
                      scmdrdata, sizeof(int) * 2, 0, 0) < 0) {
        SignalSema(scmd_semid);
        return 0;
    }
    *status = *(u_int *)UNCACHED(&scmdrdata[1]);
    ret = *(int *)UNCACHED(&scmdrdata[0]);
    SignalSema(scmd_semid);
    return ret;
}

/* Write the 16-byte console model name and return its status via S-command RPC (guess). */
int _sceCdWM(u_char *model, u_int *status)
{
    int ret;

    if (!scmd_prechk()) {
        return 0;
    }
    memcpy(ilinkdt, model, CD_MODEL_NAME_SIZE);
    sceSifWriteBackDCache(ilinkdt, CD_MODEL_NAME_SIZE);
    if (sceSifCallRpc(&cdrc, CD_RPC_WM, 0, ilinkdt, CD_MODEL_NAME_SIZE,
                      scmdrdata, sizeof(int) * 2, 0, 0) < 0) {
        SignalSema(scmd_semid);
        return 0;
    }
    *status = *(u_int *)UNCACHED(&scmdrdata[1]);
    ret = *(int *)UNCACHED(&scmdrdata[0]);
    SignalSema(scmd_semid);
    return ret;
}

/* Read the console real-time clock via S-command RPC. */
int sceCdReadClock(sceCdCLOCK *clock)
{
    int ret;

    if (!scmd_prechk()) {
        return 0;
    }
    if (CD_debug > 0) {
        printf("Libcdvd call Clock read 1\n");
    }
    if (sceSifCallRpc(&cdrc, CD_RPC_CLOCK, 0, 0, 0,
                      scmdrdata, sizeof(int) * 4, 0, 0) < 0) {
        SignalSema(scmd_semid);
        return 0;
    }
    memcpy(clock, UNCACHED(&scmdrdata[1]), sizeof(*clock));
    if (CD_debug > 0) {
        printf("Libcdvd call Clock read 2\n");
    }
    ret = *(int *)UNCACHED(&scmdrdata[0]);
    SignalSema(scmd_semid);
    return ret;
}

/* Request disc tray open/close/check via S-command RPC and optionally return tray status. */
int sceCdTrayReq(int mode, u_int *traychk)
{
    int ret;

    if (!scmd_prechk()) {
        return -1;
    }
    _tray_mode[0] = mode;
    sceSifWriteBackDCache(_tray_mode, sizeof(int));
    if (sceSifCallRpc(&cdrc, CD_RPC_TRAY, 0, _tray_mode, sizeof(int),
                      scmdrdata, sizeof(int) * 2, 0, 0) < 0) {
        SignalSema(scmd_semid);
        return -1;
    }
    if (traychk != 0) {
        *traychk = *(u_int *)UNCACHED(&scmdrdata[1]);
    }
    ret = *(int *)UNCACHED(&scmdrdata[0]);
    SignalSema(scmd_semid);
    return ret;
}

/* Initialize the IOP streaming read ring buffer. */
int sceCdStInit(u_int bufmax, u_int bankmax, u_int iop_bufaddr)
{
    return sceCdStream(bufmax, bankmax, (void *)iop_bufaddr, CD_STREAM_INIT, &dum_mode);
}

/* Start streaming disc sectors beginning at logical block lbn. */
int sceCdStStart(u_int lbn, sceCdRMode *mode)
{
    return sceCdStream(lbn, 0, 0, CD_STREAM_START, mode);
}

/* Stop an active disc stream. */
int sceCdStStop(void)
{
    return sceCdStream(0, 0, 0, CD_STREAM_STOP, &dum_mode);
}

/* Read sectors from the active disc stream in blocking or non-blocking mode. */
int sceCdStRead(u_int sectors, u_int *buf, u_int mode, u_int *err)
{
    u_int cur_size, read_size, status, last_err;
    u_int req_size;
    u_int reply;

    req_size = sectors;
    if (CD_debug > 0) {
        printf("sceCdStRead call read size= %d mode= %d\n", sectors, mode);
    }
    last_err = 0;
    cur_size = 0;
    sceSifWriteBackDCache(buf, sectors * CD_SECTOR_SIZE);
    if (mode) {
        status = 0;
        do {
            if (status && read_size == 0) {
                break;
            }
            reply = sceCdStream(0, req_size - cur_size, (u_char *)buf + cur_size * CD_SECTOR_SIZE,
                                CD_STREAM_READ, &dum_mode);
            read_size = reply & 0xffff;
            status = reply >> 16;
            cur_size += read_size;
            if (status) {
                last_err = status;
                if (CD_debug > 0) {
                    printf("sceCdStRead BLK Read cur_size= %d read_size= %d req_size= %d err 0x%x\n",
                           cur_size, read_size, req_size, status);
                }
            }
        } while (cur_size != req_size);
        if (CD_debug > 0) {
            printf("sceCdStRead BLK Read Ended\n");
        }
        *err = last_err;
    } else {
        reply = sceCdStream(0, sectors, buf, CD_STREAM_READ, &dum_mode);
        cur_size = reply & 0xffff;
        status = reply >> 16;
        *err = status;
    }
    return cur_size;
}

/* Issue a disc streaming command to the IOP N-command RPC server. */
int sceCdStream(u_int lbn, u_int sectors, void *buf, u_int command, sceCdRMode *mode)
{
    int ret;

    if (!ncmd_prechk()) {
        return 0;
    }
    if (CD_debug > 0) {
        printf("call cdreadstm call\n");
    }
    _rs_data.lbn = lbn;
    _rs_data.sectors = sectors;
    _rs_data.buf = buf;
    _rs_data.command = command;
    if (mode) {
        _rs_data.mode.trycount = mode->trycount;
        _rs_data.mode.spindlctrl = mode->spindlctrl;
        _rs_data.mode.datapattern = mode->datapattern;
    }
    if (CD_debug > 0) {
        printf("call cdreadstm cmd\n");
    }
    sceSifWriteBackDCache(&_rs_data, sizeof(_rs_data));
    if (sceSifCallRpc(&cdrd, CD_RPC_STREAM, 0, &_rs_data, sizeof(_rs_data),
                      ncmdrdata, sizeof(int), 0, 0) < 0) {
        SignalSema(ncmd_semid);
        return 0;
    }
    if (CD_debug > 0) {
        printf("cdread end\n");
    }
    ret = *(int *)UNCACHED(ncmdrdata);
    SignalSema(ncmd_semid);
    return ret;
}
