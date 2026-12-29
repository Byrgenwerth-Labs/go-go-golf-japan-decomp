/* File name is ours (libmpeg core control and initialization). */
#include "libmpeg.h"

/* Stop IPU DMA channels and initialize the IPU hardware. */
void sceMpegInit(void)
{
    D3_QWC = 0;
    D3_CHCR &= ~DMA_START;
    D4_QWC = 0;
    D4_CHCR &= ~DMA_START;
    sceIpuInit();
}

/* Initialize an MPEG decoder handle and its internal state in the given work area. */
int sceMpegCreate(sceMpeg *mp, u_char *work, int size)
{
    MpegSystem *sys;
    u_int rest;

    sys = (MpegSystem *)((((u_int)work + 3) / 4) * 4);
    rest = size - ((u_char *)sys - work);
    if (rest >= sizeof(MpegSystem)) {
        mp->sys = sys;
        _alalcInit(&sys->alloc, (u_char *)(sys + 1), rest - sizeof(MpegSystem));

        mp->width = 0;
        mp->height = 0;
        mp->frameCount = 0;
        mp->pts = -1;
        mp->dts = -1;
        mp->flags = 0;
        mp->pts2nd = -1;
        mp->dts2nd = -1;
        mp->flags2nd = 0;

        sys->centerX[0] = 0;
        sys->centerX[1] = 0;
        sys->centerX[2] = 0;
        sys->centerY[0] = 0;
        sys->centerY[1] = 0;
        sys->centerY[2] = 0;
        sys->displayWidth = 0;
        sys->displayHeight = 0;
        sys->firstStructure = 0;
        sys->output = NULL;
        sys->outWidth = 0;
        sys->outHeight = 0;
        sys->outBlocks = 0;
        sys->discontinuity = 0;
        sys->pendingPts = -1;
        sys->pending = 0;

        sys->callbacks[sceMpegCbError].func = NULL;
        sys->callbacks[sceMpegCbNodata].func = NULL;
        sys->callbacks[sceMpegCbStopDMA].func = _defStopDMA;
        sys->callbacks[sceMpegCbRestartDMA].func = _defRestartDMA;
        sys->callbacks[sceMpegCbBackground].func = NULL;
        sys->callbacks[sceMpegCbTimeStamp].func = NULL;
        sys->callbacks[sceMpegCbStr].func = NULL;

        sys->streams = _alalcAlloc(&sys->alloc, MPEG_MAX_STREAMS * sizeof(MpegStream), 8);
        sys->streamCount = 0;
        sys->frames[0] = NULL;
        sys->frames[1] = NULL;
        sys->frames[2] = NULL;
        sys->interpolate = 0;
        sys->framePeriod = 0;
        sys->prevPts = -1;
        sys->fields = 0;
        sys->halfTicks = 0;
        sys->firstOutput = 0;
        sys->decodeMode[0] = -1;
        sys->decodeMode[1] = -1;
        sys->decodeMode[2] = -1;
        _theSceMpeg = mp;
        sys->convertRGB = 1;

        _clearOnce();
        sceMpegReset(mp);
        sceMpegClearRefBuff(mp);

        _forwFrame = &_refFrame0;
        _backFrame = &_refFrame1;
        _zFrame = &_refFrame2;
        _forwTop = &_refTop0;
        _backTop = &_refTop1;
        _zTop = &_refTop2;
        _forwBot = &_refBot0;
        _backBot = &_refBot1;
        _zBot = &_refBot2;

        return _alalcSetDynamic(&sys->alloc);
    }
    _Error("The size of work area is too small");
    return 0;
}

/* Queue a bitstream chunk to the IPU, rounding the transfer size up to 16 bytes. */
void sceMpegAddBs(sceMpeg *mp, u_char *data, int size)
{
    _bsDatap = data;
    _bsDataSize = (size + 4 + 15) / 16 * 16;
    _sendDataToIPU(_bsDatap, _bsDataSize);
}

/* Reset decoder sequence state and frame counters. */
void sceMpegReset(sceMpeg *mp)
{
    MpegSystem *sys = mp->sys;

    sys->state = 0;
    sys->mode = 0;
    sys->outputState = 0;
    mp->frameCount = 0;
    sys->prevPts = -1;
    sys->firstOutput = 0;
    _clearEach();
    _totalFrames = 0;
    _initSeqAgain();
}

/* Mark all forward and backward reference frame and field buffers invalid. */
int sceMpegClearRefBuff(sceMpeg *mp)
{
    if (_forwFrame) {
        _forwFrame->valid = 0;
    }
    if (_forwTop) {
        _forwTop->valid = 0;
    }
    if (_forwBot) {
        _forwBot->valid = 0;
    }
    if (_backFrame) {
        _backFrame->valid = 0;
    }
    if (_backTop) {
        _backTop->valid = 0;
    }
    if (_backBot) {
        _backBot->valid = 0;
    }
    return 1;
}

/* Set the output image buffer pointer on the active decoder instance. */
void sceMpegSetImageBuff(void *image)
{
    MpegSystem *sys = _theSceMpeg->sys;
    sys->output = image;
}

/* Flush the final buffered frame when decoding has started and frames are pending. */
int _sceMpegFlush(sceMpeg *mp)
{
    MpegSystem *sys = mp->sys;
    int flushed = 0;

    if (sys->mode && sys->outputState) {
        _lastFrame(_totalFrames);
        mp->frameCount = _totalFrames - sys->firstOutput;
        sys->mode = 0;
        flushed = 1;
    }
    return flushed;
}
