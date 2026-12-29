/* File name is ours (libmpeg PSS demultiplexer). */
#include "libmpeg.h"

/* Demultiplex packets from an initialized SysBit stream (guess). */
static inline int _demuxPss(sceMpeg *mp, MpegSystem *sys, MpegStream *streams,
                            SysBit *sb, PackHeader *pack, int size)
{
    sceMpegCbData cb;
    sceMpegCallback defaultFunc = NULL;
    void *defaultArg = NULL;
    int i;
    int ret = 1;
    int proceed = 0;
    int sizeBits;

    for (i = 0; !defaultFunc && i < sys->streamCount; i++) {
        if (streams[i].id == MPEG_DEFAULT_STREAM_ID) {
            defaultFunc = streams[i].func;
            defaultArg = streams[i].arg;
        }
    }

    sizeBits = size * 8;
    do {
        if (_sysbitNext(sb, 32) == MPEG_PACK_START) {
            _pack_header(sb, pack);
        }
        while (_sysbitNext(sb, 24) == MPEG_START_PREFIX
               && _sysbitNext(sb, 32) != MPEG_PACK_START
               && _sysbitNext(sb, 32) != MPEG_PROGRAM_END
               && sb->pos < sizeBits
               && ret) {
            _PES_packet(sb, &pack->pes);
            if (sb->pos <= sizeBits) {
                for (i = 0; i < sys->streamCount; i++) {
                    if (streams[i].id == (pack->pes.id & streams[i].mask)) {
                        cb.str.type = sceMpegCbStr;
                        cb.str.header = _sysbitPtr(sb, pack->pes.headerOffset);
                        cb.str.data = _sysbitPtr(sb, pack->pes.dataOffset);
                        cb.str.len = pack->pes.len;
                        cb.str.pts = pack->pes.pts;
                        cb.str.dts = pack->pes.dts;
                        ret = streams[i].func(mp, &cb, streams[i].arg);
                        break;
                    }
                }
                if (i == sys->streamCount && defaultFunc) {
                    cb.str.type = sceMpegCbStr;
                    cb.str.header = _sysbitPtr(sb, pack->pes.headerOffset);
                    cb.str.data = _sysbitPtr(sb, pack->pes.dataOffset);
                    cb.str.len = pack->pes.len;
                    cb.str.pts = pack->pes.pts;
                    cb.str.dts = pack->pes.dts;
                    ret = defaultFunc(mp, &cb, defaultArg);
                }
                if (ret) {
                    proceed = sb->pos >> 3;
                }
            }
        }
        if (sb->pos > sizeBits) {
            break;
        }
    } while (_sysbitNext(sb, 32) == MPEG_PACK_START);

    return proceed;
}

/* Demultiplex packets from a PSS ring buffer and dispatch matching stream callbacks. */
int sceMpegDemuxPssRing(sceMpeg *mp, u_char *pss, int size, u_char *top, int ring_size)
{
    SysBit sb;
    PackHeader pack;
    MpegSystem *sys = mp->sys;
    MpegStream *streams = sys->streams;

    _sysbitInit(&sb, pss, top, ring_size);
    return _demuxPss(mp, sys, streams, &sb, &pack, size);
}

/* Register or replace a demultiplexer callback for a stream type and channel. */
sceMpegCallback sceMpegAddStrCallback(sceMpeg *mp, sceMpegStrType type, int ch,
                                      sceMpegCallback callback, void *anyData)
{
    MpegSystem *sys = mp->sys;
    MpegStream *streams = sys->streams;
    sceMpegCallback old = NULL;
    u_long id = _type2id(type, ch);
    int i;

    for (i = 0; i < sys->streamCount; i++) {
        if (id == streams[i].id) {
            old = streams[i].func;
            break;
        }
    }
    if (i < MPEG_MAX_STREAMS) {
        streams[i].id = id;
        streams[i].mask = _strmap[type].mask;
        streams[i].func = callback;
        streams[i].arg = anyData;
        sys->streamCount++;
    }
    return old;
}
