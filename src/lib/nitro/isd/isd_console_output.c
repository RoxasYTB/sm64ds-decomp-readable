#include "base_types.h"
#include "nitro/hw/memory_map_shared.h"
#include "nitro/isd/isd_debugger_block.h"
#include "nitro/hw/memory_map_debugger.h"

#define ISD_BYTE_MASK           0xff
#define ISD_HIGH_BYTE_MASK      0xff00
#define ISD_RING_BUF_OFFSET     0x90
#define ISD_MAIN_RING_OFFSET    0x8000
#define ISD_FLAG_CONSOLE_ENABLED 0x20000
#define ISD_FLAG_CARTRIDGE_RING 1
#define ISD_FLAG_MAIN_RING      4
#define ISD_FLAG_ALT_BANK       0x2000
#define ISD_CART_RING_MASK      0x7fff
#define ISD_MAIN_RING_MASK      0x3fff

#pragma optimize_for_size on

struct RingBuffer {
    u16 head;
    u16 pad;
    volatile u16 tail;
};

struct Console {
    int spare;
    int max_length;
    int char_count;
    int stored_count;
};

static inline int read_byte(const void* a)
{
    int p = (int)a;
    if (p & 1)
        return (*(u16*)(p - 1) & ISD_HIGH_BYTE_MASK) >> 8;
    return *(u16*)p & ISD_BYTE_MASK;
}

int Isd_IsDebuggerFlagSet(int mask);
void Isd_LockCartridge(void* c);
void Isd_BeginBusAccess(void* s);
void Isd_EndBusAccess(void* s);
void Isd_UnlockCartridge(u32 flags);
void ISDi_PutCartridgeRingByte(void* obj, int val);
void ISDi_PutMainRingByte(struct RingBuffer* r, int val);
void ISDi_WriteToDebugRing(struct Console* sl, u8* sb, int count);

void ISDi_WriteToDebugRing(struct Console* sl, u8* sb, int count)
{
    struct DebuggerArea* sh = (struct DebuggerArea*)HW_ISD_RESERVED;
    void* base;
    void (*fn)(void*, int);
    int la[2];
    int lb[2];
    int v;

    base = sh->buf + ISD_RING_BUF_OFFSET;
    fn = 0;

    if (count == 0)
        return;
    if (Isd_IsDebuggerFlagSet(ISD_FLAG_CONSOLE_ENABLED) == 0)
        return;
    if (Isd_IsDebuggerFlagSet(ISD_FLAG_CARTRIDGE_RING) != 0) {
        fn = ISDi_PutCartridgeRingByte;
    } else if (Isd_IsDebuggerFlagSet(ISD_FLAG_MAIN_RING) != 0) {
        fn = (void (*)(void*, int))ISDi_PutMainRingByte;
    }
    if (fn == 0)
        return;

    Isd_LockCartridge(lb);
    Isd_BeginBusAccess(la);

    if (sl != 0) {
        while (count-- != 0) {
            if ((u32)sl->stored_count < (u32)(sl->max_length - 1)) {
                v = read_byte(sb);
                v = (u16)v;
                fn(base, v & ISD_BYTE_MASK);
                sl->stored_count += 1;
            }
            {
                int t = sl->char_count;
                sb += 1;
                sl->char_count = t + 1;
            }
        }
    }

    Isd_EndBusAccess(la);
    Isd_UnlockCartridge(lb[0]);
}

void ISDi_PutCartridgeRingByte(void* obj, int val)
{
    volatile u16* self = obj;
    u16 idx = self[0];
    u16 next = (idx + 1) & ISD_CART_RING_MASK;
    unsigned char* bank;
    if (Isd_IsDebuggerFlagSet(ISD_FLAG_ALT_BANK)) {
        bank = (unsigned char*)HW_ISD_CONSOLE_BUFFER_ALT;
    } else {
        bank = (unsigned char*)HW_ISD_CONSOLE_BUFFER;
    }
    if (next != self[2]) {
        u16* p = (u16*)(bank + (idx & ~1));
        u16 cur = *p;
        u16 out;
        if ((idx & 1) != 0) {
            out = (cur & ISD_BYTE_MASK) | ((unsigned int)(val << 16) >> 8);
        } else {
            out = (cur & ISD_HIGH_BYTE_MASK) | ((unsigned int)(val << 16) >> 16);
        }
        *p = out;
        while (self[0] != next) {
            self[0] = next;
        }
    }
}

void ISDi_PutMainRingByte(struct RingBuffer* r, int val)
{
    struct DebuggerArea* sh = (struct DebuggerArea*)HW_ISD_RESERVED;
    u16 head = r->head;
    u16 next = (head + 1) & ISD_MAIN_RING_MASK;
    u16 tail = r->tail;
    char* buf = sh->buf + ISD_MAIN_RING_OFFSET;
    int off;
    u16 cur;
    u16 v;
    if (next == tail)
        return;
    off = head & ~1;
    cur = *(u16*)(buf + off);
    if ((head & 1) != 0)
        v = (cur & ISD_BYTE_MASK) | ((u16)val << 8);
    else
        v = (cur & ISD_HIGH_BYTE_MASK) | (u16)val;
    *(u16*)(buf + off) = v;
    r->head = next;
}
