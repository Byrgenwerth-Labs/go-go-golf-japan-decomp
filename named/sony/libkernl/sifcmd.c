/* sifcmd.c (file name is ours), EE SIF command subsystem. */
#include "sif.h"

#define SYS_CMD_COUNT 32
#define SREG_COUNT 32
#define MAX_PACKET 112
#define SEND_INTR 1
#define SEND_WBACK 4

static u_long128 _packet_buffer[8] __attribute__((aligned(64)));
static u_long128 _send_buffer[4] __attribute__((aligned(64)));
static sceSifCmdCSData _csdata;
static int sif0_handleid;
static SifCmdTable _data_table;
static sceSifCmdData _sys_buffer[SYS_CMD_COUNT];
static u_int soft_reg[SREG_COUNT];

extern void _change_addr();
extern void _set_sreg();
static int _sceSifCmdIntrHdlr(int channel);

/* Initialize the SIF command tables, SIF0 DMAC handler, and IOP packet buffer handshake. */
void sceSifInitCmd(void)
{
    int i;

    DI();
    _data_table.pktbuf = UNCACHED(_packet_buffer);
    _data_table.unused = UNCACHED(_send_buffer);
    _data_table.iopbuf = NULL;
    _data_table.sys_cmd = _sys_buffer;
    _data_table.nr_sys_cmd = SYS_CMD_COUNT;
    _data_table.usr_cmd = NULL;
    _data_table.nr_usr_cmd = 0;
    _data_table.sregs = soft_reg;
    for (i = 0; i < SYS_CMD_COUNT; i++) {
        _sys_buffer[i].func = NULL;
        _sys_buffer[i].data = NULL;
    }
    for (i = SREG_COUNT - 1; i >= 0; i--) {
        soft_reg[i] = 0;
    }
    _sys_buffer[0].func = _change_addr;
    _sys_buffer[0].data = &_data_table;
    _sys_buffer[1].func = _set_sreg;
    _sys_buffer[1].data = &_data_table;
    EI();

    FlushCache(0);
    if (readEEReg(D_STAT) & D_STAT_CIS5) {
        *D_STAT = D_STAT_CIS5;
    }
    if (!(readEEReg(D5_CHCR) & DMA_STR)) {
        sceSifSetDChain();
    }
    sif0_handleid = AddDmacHandler(DMAC_SIF0, _sceSifCmdIntrHdlr, 0);
    EnableDmac(DMAC_SIF0);

    _data_table.iopbuf = (void *)sceSifGetReg(SIF_CMD_CHANGE_ADDR);
    if (_data_table.iopbuf != NULL) {
        _csdata.newaddr = _packet_buffer;
        sceSifSendCmd(SIF_CMD_CHANGE_ADDR, &_csdata, sizeof(_csdata), NULL, NULL, 0);
    } else {
        while (!(sceSifGetReg(SIF_REG_SMFLAG) & SIF_STAT_CMDINIT)) {
        }
        _data_table.iopbuf = (void *)sceSifGetReg(SIF_REG_SUBADDR);
        sceSifSetReg(SIF_CMD_CHANGE_ADDR, (u_int)_data_table.iopbuf);
        sceSifSetReg(SIF_CMD_SET_SREG, (u_int)&_data_table);
        _csdata.newaddr = _packet_buffer;
        _csdata.chdr.opt = 0;
        sceSifSendCmd(SIF_INIT_CMD, &_csdata, sizeof(_csdata), NULL, NULL, 0);
    }
}

/* Disable SIF0 DMA and unregister the SIF command interrupt handler. */
void sceSifExitCmd(void)
{
    DisableDmac(DMAC_SIF0);
    RemoveDmacHandler(DMAC_SIF0, sif0_handleid);
}

/* Build DMA transfers for an optional payload and SIF command packet, then submit them. */
static u_int _sceSifSendCmd(u_int command, u_int mode, void *packet, int size,
                            void *from, void *to, int length)
{
    sceSifDmaData dma[2];
    sceSifCmdHdr *hdr;
    int n;

    if (size < (int)sizeof(*hdr) || size > MAX_PACKET) {
        return 0;
    }
    hdr = packet;
    n = 0;
    if (length > 0) {
        dma[n].data = (u_int)from;
        dma[n].addr = (u_int)to;
        dma[n].size = length;
        dma[n].mode = 0;
        hdr->dsize = length;
        hdr->daddr = (u_int)to;
        n++;
        if (mode & SEND_WBACK) {
            sceSifWriteBackDCache(from, length);
        }
    } else {
        hdr->dsize = 0;
        hdr->daddr = 0;
    }
    dma[n].data = (u_int)packet;
    dma[n].addr = (u_int)_data_table.iopbuf;
    hdr->fcode = command;
    dma[n].size = size;
    hdr->psize = size;
    dma[n].mode = SIF_DMA_CMD;
    n++;
    sceSifWriteBackDCache(packet, size);
    if (mode & SEND_INTR) {
        return isceSifSetDma(dma, n);
    }
    return sceSifSetDma(dma, n);
}

/* SIF0 DMAC interrupt handler: copy the incoming command packet and dispatch its handler. */
static int _sceSifCmdIntrHdlr(int channel)
{
    u_long128 pkt[7];
    SifCmdTable *table = &_data_table;
    sceSifCmdHdr *hdr;
    u_long128 *src;
    u_long128 *dst;
    int size;
    int qwc;
    int id;

    EI();
    hdr = (sceSifCmdHdr *)table->pktbuf;
    size = hdr->psize;
    if (size == 0) {
        return 0;
    }
    qwc = (size + 15) / 16;
    hdr->psize = 0;
    src = (u_long128 *)hdr;
    dst = pkt;
    if (qwc > 0) {
        do {
            *dst++ = *src++;
        } while (--qwc != 0);
    }
    isceSifSetDChain();

    hdr = (sceSifCmdHdr *)pkt;
    if (hdr->fcode & SIF_SYSTEM) {
        id = hdr->fcode & ~SIF_SYSTEM;
        if (id < table->nr_sys_cmd) {
            sceSifCmdData *cmd = &table->sys_cmd[id];
            if (cmd->func != NULL) {
                cmd->func(pkt, cmd->data);
            }
        }
    } else {
        id = hdr->fcode;
        if (id < table->nr_usr_cmd) {
            sceSifCmdData *cmd = &table->usr_cmd[id];
            if (cmd->func != NULL) {
                cmd->func(pkt, cmd->data);
            }
        }
    }
    return 0;
}
