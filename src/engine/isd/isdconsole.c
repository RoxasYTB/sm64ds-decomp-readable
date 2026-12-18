/* IS-NITRO debug console byte sinks and the formatter output callback.
 * Isd_AssertPrintf in cstd3.cpp installs ISDi_WriteToDebugRing as the stream callback;
 * it selects the cartridge or main-memory ring from the debugger flags. */
#include "types.h"
#include "nitro/hw/mmap_shared.h"
#include "private/debugger_block.h"
#include "nitro/hw/mmap_isd.h"

/* Load-bearing: deleting this changes all three debug-ring bodies. */
#pragma optimize_for_size on

struct Ring {
    u16 head;
    u16 pad;
    volatile u16 tail;
};
/* The head of the print stream Isd_AssertPrintf passes (cstd3.cpp): +0 is set to 0
 * and not read here, maxLength is -1 (no limit), storedCount the bytes put in
 * the ring, charCount every byte offered. */
struct Csl {
    int f0;
    int maxLength;
    int charCount;
    int storedCount;
};

static inline int ReadByte(const void *a) {
    int p = (int)a;
    if (p & 1)
        return (*(u16 *)(p - 1) & 0xff00) >> 8;
    return *(u16 *)p & 0xff;
}

int Isd_IsDebuggerFlagSet(int mask);
void Isd_LockCartridge(void *c);
void Isd_BeginBusAccess(void *s);
void Isd_EndBusAccess(void *s);
void Isd_UnlockCartridge(u32 flags);
/* Byte sink for the cartridge-slot debug ring. */
void ISDi_PutCartridgeRingByte(void *obj, int val);
/* Byte sink for the main-memory debug ring. */
void ISDi_PutMainRingByte(struct Ring *r, int val);
/* Output callback: send a formatted chunk to the selected debug ring. */
void ISDi_WriteToDebugRing(struct Csl *sl, u8 *sb, int count);

void ISDi_WriteToDebugRing(struct Csl *sl, u8 *sb, int count) {
    struct DebuggerBlock *sh = (struct DebuggerBlock *)HW_ISD_RESERVED;
    void *base;
    void (*fn)(void *, int);
    int la[2];
    int lb[2];
    int v;

    base = sh->buf + 0x90;
    fn = 0;

    if (count == 0)
        return;
    if (Isd_IsDebuggerFlagSet(0x20000) == 0)
        return;
    if (Isd_IsDebuggerFlagSet(1) != 0) {
        fn = ISDi_PutCartridgeRingByte;
    } else if (Isd_IsDebuggerFlagSet(4) != 0) {
        fn = (void (*)(void *, int))ISDi_PutMainRingByte;
    }
    if (fn == 0)
        return;

    Isd_LockCartridge(lb);
    Isd_BeginBusAccess(la);

    if (sl != 0) {
        while (count-- != 0) {
            if ((u32)sl->storedCount < (u32)(sl->maxLength - 1)) {
                v = ReadByte(sb);
                v = (u16)v;
                fn(base, v & 0xff);
                sl->storedCount += 1;
            }
            {
                int t = sl->charCount;
                sb += 1;
                sl->charCount = t + 1;
            }
        }
    }

    Isd_EndBusAccess(la);
    Isd_UnlockCartridge(lb[0]);
}

void ISDi_PutCartridgeRingByte(void *obj, int val) {
    /* Kept (#821 r79): not probed as a launder: the head is rewritten until it reads back,
       which needs a volatile access to mean anything. */
    volatile u16 *self = obj;
    u16 idx = self[0];
    u16 next = (idx + 1) & 0x7fff;
    unsigned char *bank;
    if (Isd_IsDebuggerFlagSet(0x2000)) {
        bank = (unsigned char *)HW_ISD_CONSOLE_BUFFER_ALT;
    } else {
        bank = (unsigned char *)HW_ISD_CONSOLE_BUFFER;
    }
    if (next != self[2]) {
        u16 *p = (u16 *)(bank + (idx & ~1));
        u16 cur = *p;
        u16 out;
        if ((idx & 1) != 0) {
            out = (cur & 0x00ff) | ((unsigned int)(val << 16) >> 8);
        } else {
            out = (cur & 0xff00) | ((unsigned int)(val << 16) >> 16);
        }
        *p = out;
        while (self[0] != next) {
            self[0] = next;
        }
    }
}

void ISDi_PutMainRingByte(struct Ring *r, int val) {
    struct DebuggerBlock *sh = (struct DebuggerBlock *)HW_ISD_RESERVED;
    u16 head = r->head;
    u16 next = (head + 1) & 0x3fff;
    u16 tail = r->tail;
    char *buf = sh->buf + 0x8000;
    int off;
    u16 cur;
    u16 v;
    if (next == tail)
        return;
    off = head & ~1;
    cur = *(u16 *)(buf + off);
    if ((head & 1) != 0)
        v = (cur & 0xff) | ((u16)val << 8);
    else
        v = (cur & 0xff00) | (u16)val;
    *(u16 *)(buf + off) = v;
    r->head = next;
}
