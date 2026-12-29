/* The procedures are attributed to libdma.h in .mdebug.
 * This translation unit name is ours. */
#include "libdma.h"

enum {
    DMA_REFE = 0, DMA_CONT = 0x10, DMA_NEXT = 0x20, DMA_REF = 0x30,
    DMA_REFS = 0x40, DMA_CALL = 0x50, DMA_RET = 0x60, DMA_END = 0x70,
    DMA_DEST = 0x10, DMA_DESTS = 0, DMA_IRQ = 0x80
};

/* Follow an inline, referenced or linked chain tag. */
sceDmaTag *sceDmaGetNextTag(sceDmaTag *tag)
{
    switch (tag->id & 0x70) {
    case DMA_REF:
    case DMA_REFS:
        return tag + 1;
    case DMA_CONT:
        return tag + (tag->qwc + 1);
    case DMA_NEXT:
    case DMA_CALL:
        return tag->next;
    default:
        return 0;
    }
}

/* Set the priority fields of this tag and its successor. */
void sceDmaAddExpress(sceDmaTag *tag)
{
    sceDmaTag *next = sceDmaGetNextTag(tag);
    if (next) {
        tag->id = (tag->id & 0xf0) | 12;
        next->id = (tag->id & 0xf0) | 8;
    }
}

/* Append a REF tag and return the referenced data address. */
void *sceDmaAddRef(sceDmaTag **tag, int qwc, void *addr)
{
    sceDmaTag *cur;
    (*tag)->id = DMA_REF;
    cur = *tag;
    cur->qwc = qwc;
    cur->next = addr;
    *tag = cur + 1;
    return addr;
}

/* Append a REFE tag and return the referenced data address. */
void *sceDmaAddRefe(sceDmaTag **tag, int qwc, void *addr)
{
    sceDmaTag *cur;
    (*tag)->id = DMA_REFE;
    cur = *tag;
    cur->qwc = qwc;
    cur->next = addr;
    *tag = cur + 1;
    return addr;
}

/* Append a REFS tag and return the referenced data address. */
void *sceDmaAddRefs(sceDmaTag **tag, int qwc, void *addr)
{
    sceDmaTag *cur;
    (*tag)->id = DMA_REFS;
    cur = *tag;
    cur->qwc = qwc;
    cur->next = addr;
    *tag = cur + 1;
    return addr;
}

/* Append a CONT tag and return the inline data address. */
void *sceDmaAddCont(sceDmaTag **tag, int qwc)
{
    sceDmaTag *cur;
    (*tag)->id = DMA_CONT;
    cur = *tag;
    cur->next = 0;
    cur->qwc = qwc;
    *tag = cur + (qwc + 1);
    return cur + 1;
}

/* Append a NEXT tag and return the inline data address. */
void *sceDmaAddNext(sceDmaTag **tag, int qwc, void *addr)
{
    sceDmaTag *cur;
    (*tag)->id = DMA_NEXT;
    cur = *tag;
    cur->qwc = qwc;
    cur->next = addr;
    *tag = addr;
    return cur + 1;
}

/* Append a CALL tag and return the inline data address. */
void *sceDmaAddCall(sceDmaTag **tag, int qwc, void *addr)
{
    sceDmaTag *cur;
    (*tag)->id = DMA_CALL;
    cur = *tag;
    cur->qwc = qwc;
    cur->next = addr;
    *tag = cur + (qwc + 1);
    return cur + 1;
}

/* Append a RET tag and return the inline data address. */
void *sceDmaAddRet(sceDmaTag **tag, int qwc)
{
    sceDmaTag *cur;
    (*tag)->id = DMA_RET;
    cur = *tag;
    cur->next = 0;
    cur->qwc = qwc;
    *tag = cur + (qwc + 1);
    return cur + 1;
}

/* Append a END tag and return the inline data address. */
void *sceDmaAddEnd(sceDmaTag **tag, int qwc, void *addr)
{
    sceDmaTag *cur;
    (*tag)->id = DMA_END;
    cur = *tag;
    cur->qwc = qwc;
    cur->next = addr;
    *tag = cur + (qwc + 1);
    return cur + 1;
}

/* Append a DEST tag and return the inline data address. */
void *sceDmaAddDest(sceDmaTag **tag, int qwc, void *addr)
{
    sceDmaTag *cur;
    (*tag)->id = DMA_DEST;
    cur = *tag;
    cur->qwc = qwc;
    cur->next = addr;
    *tag = cur + (qwc + 1);
    return cur + 1;
}

/* Append a DESTS tag and return the inline data address. */
void *sceDmaAddDests(sceDmaTag **tag, int qwc, void *addr)
{
    sceDmaTag *cur;
    (*tag)->id = DMA_DESTS;
    cur = *tag;
    cur->qwc = qwc;
    cur->next = addr;
    *tag = cur + (qwc + 1);
    return cur + 1;
}

/* Append an interrupting REF tag and return the referenced data address. */
void *sceDmaAddIRef(sceDmaTag **tag, int qwc, void *addr)
{
    sceDmaTag *cur;
    (*tag)->id = DMA_REF | DMA_IRQ;
    cur = *tag;
    cur->qwc = qwc;
    cur->next = addr;
    *tag = cur + 1;
    return addr;
}

/* Append an interrupting REFE tag and return the referenced data address. */
void *sceDmaAddIRefe(sceDmaTag **tag, int qwc, void *addr)
{
    sceDmaTag *cur;
    (*tag)->id = DMA_REFE | DMA_IRQ;
    cur = *tag;
    cur->qwc = qwc;
    cur->next = addr;
    *tag = cur + 1;
    return addr;
}

/* Append an interrupting REFS tag and return the referenced data address. */
void *sceDmaAddIRefs(sceDmaTag **tag, int qwc, void *addr)
{
    sceDmaTag *cur;
    (*tag)->id = DMA_REFS | DMA_IRQ;
    cur = *tag;
    cur->qwc = qwc;
    cur->next = addr;
    *tag = cur + 1;
    return addr;
}

/* Append an interrupting CONT tag and return the inline data address. */
void *sceDmaAddICont(sceDmaTag **tag, int qwc)
{
    sceDmaTag *cur;
    (*tag)->id = DMA_CONT | DMA_IRQ;
    cur = *tag;
    cur->next = 0;
    cur->qwc = qwc;
    *tag = cur + (qwc + 1);
    return cur + 1;
}

/* Append an interrupting NEXT tag and return the inline data address. */
void *sceDmaAddINext(sceDmaTag **tag, int qwc, void *addr)
{
    sceDmaTag *cur;
    (*tag)->id = DMA_NEXT | DMA_IRQ;
    cur = *tag;
    cur->qwc = qwc;
    cur->next = addr;
    *tag = addr;
    return cur + 1;
}

/* Append an interrupting CALL tag and return the inline data address. */
void *sceDmaAddICall(sceDmaTag **tag, int qwc, void *addr)
{
    sceDmaTag *cur;
    (*tag)->id = DMA_CALL | DMA_IRQ;
    cur = *tag;
    cur->qwc = qwc;
    cur->next = addr;
    *tag = cur + (qwc + 1);
    return cur + 1;
}

/* Append an interrupting RET tag and return the inline data address. */
void *sceDmaAddIRet(sceDmaTag **tag, int qwc)
{
    sceDmaTag *cur;
    (*tag)->id = DMA_RET | DMA_IRQ;
    cur = *tag;
    cur->next = 0;
    cur->qwc = qwc;
    *tag = cur + (qwc + 1);
    return cur + 1;
}

/* Append an interrupting END tag and return the inline data address. */
void *sceDmaAddIEnd(sceDmaTag **tag, int qwc, void *addr)
{
    sceDmaTag *cur;
    (*tag)->id = DMA_END | DMA_IRQ;
    cur = *tag;
    cur->qwc = qwc;
    cur->next = addr;
    *tag = cur + (qwc + 1);
    return cur + 1;
}

/* Append an interrupting DEST tag and return the inline data address. */
void *sceDmaAddIDest(sceDmaTag **tag, int qwc, void *addr)
{
    sceDmaTag *cur;
    (*tag)->id = DMA_DEST | DMA_IRQ;
    cur = *tag;
    cur->qwc = qwc;
    cur->next = addr;
    *tag = cur + (qwc + 1);
    return cur + 1;
}

/* Append an interrupting DESTS tag and return the inline data address. */
void *sceDmaAddIDests(sceDmaTag **tag, int qwc, void *addr)
{
    sceDmaTag *cur;
    (*tag)->id = DMA_DESTS | DMA_IRQ;
    cur = *tag;
    cur->qwc = qwc;
    cur->next = addr;
    *tag = cur + (qwc + 1);
    return cur + 1;
}
