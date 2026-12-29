#ifndef LIBMPEG_H
#define LIBMPEG_H
#include "ee.h"

#ifndef NULL
#define NULL ((void *)0)
#endif

/* SDK declarations from the game project's include/types.h. */
typedef struct {
    u_char y[256];
    u_char cb[64];
    u_char cr[64];
} sceIpuRAW8;

typedef struct {
    u_int pix[256];
} sceIpuRGB32;

typedef struct {
    u_int d4madr;
    u_int d4tadr;
    u_int d4qwc;
    u_int d4chcr;
    u_int d3madr;
    u_int d3qwc;
    u_int d3chcr;
    u_int ipubp;
    u_int ipuctrl;
} sceIpuDmaEnv;

typedef enum { sceMpegStrM2V = 0, sceMpegStrIPU = 1, sceMpegStrPCM = 2, sceMpegStrADPCM = 3, sceMpegStrDATA = 4 } sceMpegStrType;
typedef enum { sceMpegCbError = 0, sceMpegCbNodata = 1, sceMpegCbStopDMA = 2, sceMpegCbRestartDMA = 3, sceMpegCbBackground = 4, sceMpegCbTimeStamp = 5, sceMpegCbStr = 6 } sceMpegCbType;

typedef struct {
    sceMpegCbType type;
    char *errMessage;
} sceMpegCbDataError;

typedef struct {
    sceMpegCbType type;
    long pts;
    long dts;
} sceMpegCbDataTimeStamp;

typedef struct {
    sceMpegCbType type;
    u_char *header;
    u_char *data;
    u_int len;
    long pts;
    long dts;
} sceMpegCbDataStr;

typedef union {
    sceMpegCbType type;
    sceMpegCbDataError error;
    sceMpegCbDataTimeStamp ts;
    sceMpegCbDataStr str;
} sceMpegCbData;

typedef struct {
    int width;
    int height;
    int frameCount;
    long pts;
    long dts;
    u_long flags;
    long pts2nd;
    long dts2nd;
    u_long flags2nd;
    void *sys;
} sceMpeg;

typedef int (*sceMpegCallback)();

/* DMA channel registers for IPU transfers (from libipu). */
#define D3_CHCR REG32(0x1000b000)
#define D3_QWC  REG32(0x1000b020)
#define D4_CHCR REG32(0x1000b400)
#define D4_QWC  REG32(0x1000b420)
#define DMA_START 0x100

/* Internal libmpeg layouts. RefImage, MpegCB, MpegAlloc, MpegSystem follow
 * libmpeg.h; demux helper struct names (MpegStream, MpegStrMap,
 * SysBit, PesPacket, PackHeader) are ours. */
#define MPEG_MAX_STREAMS 64
#define MPEG_DEFAULT_STREAM_ID 0xbdff000000UL
#define MPEG_START_PREFIX 0x000001
#define MPEG_PROGRAM_END  0x000001b9
#define MPEG_PACK_START   0x000001ba

typedef struct {
    u_long id;
    u_long mask;
    sceMpegCallback func;
    void *arg;
} MpegStream;

typedef struct {
    u_long id;
    u_long mask;
} MpegStrMap;

typedef struct {
    sceIpuRAW8 *data;
    int width, height, widthMB, heightMB;
    long pts, dts;
    int valid, type, structure, progressiveSeq, progressiveFrame, topFirst, repeat;
    int centerX[3], centerY[3], displayWidth, displayHeight;
} RefImage;

typedef struct {
    sceMpegCallback func;
    void *arg;
} MpegCB;

typedef struct {
    u_char *base, *current, *limit, *dynamic;
} MpegAlloc;

typedef struct {
    int state, mode, outputState;
    MpegCB callbacks[7];
    MpegStream *streams;
    int streamCount;
    sceIpuDmaEnv dma;
    int interpolate;
    long framePeriod;
    int prevPts;
    long fields;
    int halfTicks, decodeMode[3], decodedI, decodedP, decodedB;
    int firstOutput, convertRGB;
    int centerX[3], centerY[3], displayWidth, displayHeight;
    int firstStructure;
    void *output;
    int outWidth, outHeight, outBlocks, discontinuity;
    long pendingPts;
    int pending;
    sceIpuRAW8 *frames[3];
    MpegAlloc alloc;
} MpegSystem;

typedef struct {
    u_char unknown0[0x18];
    u_long pos;
    u_char unknown20[0x10];
} SysBit;

typedef struct {
    u_long id;
    u_long unknown08;
    long pts;
    long dts;
    int dataOffset;
    u_int len;
    int headerOffset;
    u_char unknown2c[0xc];
} PesPacket;

typedef struct {
    u_char unknown0[0x18];
    PesPacket pes;
} PackHeader;

/* Shared library globals and internal helpers. */
extern MpegStrMap _strmap[];
extern sceMpeg *_theSceMpeg;
extern u_char *_bsDatap;
extern int _bsDataSize;
extern int _totalFrames;
extern RefImage *_forwFrame, *_backFrame, *_zFrame;
extern RefImage *_forwTop, *_backTop, *_zTop;
extern RefImage *_forwBot, *_backBot, *_zBot;
extern RefImage _refFrame0, _refFrame1, _refFrame2;
extern RefImage _refTop0, _refTop1, _refTop2;
extern RefImage _refBot0, _refBot1, _refBot2;

void sceIpuInit(void);
void _sysbitInit(SysBit *sb, u_char *pss, u_char *top, int ringSize);
u_int _sysbitNext(SysBit *sb, int bits);
u_char *_sysbitPtr(SysBit *sb, int offset);
void _pack_header(SysBit *sb, PackHeader *pack);
void _PES_packet(SysBit *sb, PesPacket *pes);
u_long _type2id(sceMpegStrType type, int ch);
void _alalcInit(MpegAlloc *alloc, u_char *base, int size);
int _alalcSetDynamic(MpegAlloc *alloc);
void *_alalcAlloc(MpegAlloc *alloc, int size, int align);
int _defStopDMA(sceMpeg *mp, sceMpegCbData *cb, void *arg);
int _defRestartDMA(sceMpeg *mp, sceMpegCbData *cb, void *arg);
void _clearOnce(void);
void _clearEach(void);
void _initSeqAgain(void);
void _lastFrame(int totalFrames);
void _Error(char *message);
void _sendDataToIPU(u_char *data, int size);

void sceMpegInit(void);
int sceMpegCreate(sceMpeg *mp, u_char *work, int size);
void sceMpegAddBs(sceMpeg *mp, u_char *data, int size);
void sceMpegReset(sceMpeg *mp);
int sceMpegClearRefBuff(sceMpeg *mp);
void sceMpegSetImageBuff(void *image);
int _sceMpegFlush(sceMpeg *mp);
int sceMpegDemuxPssRing(sceMpeg *mp, u_char *pss, int size, u_char *top, int ring_size);
sceMpegCallback sceMpegAddStrCallback(sceMpeg *mp, sceMpegStrType type, int ch,
                                      sceMpegCallback callback, void *anyData);
#endif
