#include "base_types.h"
#include "nitro/hw/io_registers.h"
#include "nitro/hw/memory_map_shared.h"
#include "nitro/isd/isd_debugger_block.h"
#include "nitro/hw/memory_map_debugger.h"

#define ISD_EXMEMCNT_KEEP 0xffe3
#define ISD_EXMEMCNT_SLOW 15

#define ISD_BUS_CONTROL_ON  0x20
#define ISD_FLAG_CONSOLE_ENABLED 0x20000
#define VA_WORD_ALIGN_MASK  3

#pragma optimize_for_size on

extern "C" {
extern const char sAssertFailedFormat[52];
extern const char sAssertWarningFormat[40];
int Isd_IsDebuggerFlagSet(int mask);
void ISDi_VFormat(void* ctx, const char* fmt, void* ap);
void ISDi_WriteToDebugRing(struct Csl* sl, u8* sb, int count);
}
void Isd_AssertPrintf(const char* fmt, ...);

struct CardBusState {
    unsigned short exmemcnt;
    unsigned short busMirror;
    unsigned short ready;
};

extern "C" {
void Isd_BeginBusAccess(struct CardBusState* s)
{
    unsigned short v = REG_EXMEMCNT;
    s->exmemcnt = v;
    REG_EXMEMCNT = (v & ISD_EXMEMCNT_KEEP) | ISD_EXMEMCNT_SLOW;
    if (Isd_IsDebuggerFlagSet(1) != 0) {
        s->ready = 1;
        s->busMirror = ((struct DebuggerArea*)HW_ISD_RESERVED)->busMirror;
        *(volatile unsigned short*)HW_ISD_BUS_CONTROL = ISD_BUS_CONTROL_ON;
        ((struct DebuggerArea*)HW_ISD_RESERVED)->busMirror = ISD_BUS_CONTROL_ON;
    }
}
}

extern "C" {
void Isd_EndBusAccess(struct CardBusState* s)
{
    volatile unsigned short scratch;

    if (Isd_IsDebuggerFlagSet(1) != 0 && s->ready != 0) {
        ((struct DebuggerArea*)HW_ISD_RESERVED)->busMirror = s->busMirror;
        *(volatile unsigned short*)HW_ISD_BUS_CONTROL = s->busMirror;
        scratch = *(volatile unsigned short*)HW_ISD_BUS_SETTLE;
        scratch = *(volatile unsigned short*)HW_ISD_BUS_SETTLE;
        scratch = *(volatile unsigned short*)HW_ISD_BUS_SETTLE;
    }
    REG_EXMEMCNT = s->exmemcnt;
}
}

namespace CoreLib {
void __builtin_trap();

void __assert(const char* file, int line, const char* exponent10, int stop_value)
{
    if (stop_value) {
        Isd_AssertPrintf(sAssertFailedFormat, file, line, exponent10);
        __builtin_trap();
        for (;;) {
        }
    } else {
        Isd_AssertPrintf(sAssertWarningFormat, file, line, exponent10);
    }
}
}

void Isd_AssertPrintf(const char* fmt, ...)
{
    struct ConsoleSink {
        int spare, max_length, char_count, stored_count;
        void* write;
    };
    ConsoleSink s;
    int* p;

    if (Isd_IsDebuggerFlagSet(ISD_FLAG_CONSOLE_ENABLED) != 0) {
        s.spare = 0;
        s.stored_count = 0;
        s.max_length = -1;
        s.write = (void*)ISDi_WriteToDebugRing;

        p = (int*)(((int)&fmt) & ~VA_WORD_ALIGN_MASK) + 1;
        ISDi_VFormat(&s, fmt, &p);
    }
}
const char sAssertFailedFormat[52] = "ASSERTION FAILED  FILE=[%s] LINE=[%d]  EXP=[%s] \n";

const char sAssertWarningFormat[40] = "WARING FILE=[%s] LINE=[%d]  EXP=[%s] \n";
