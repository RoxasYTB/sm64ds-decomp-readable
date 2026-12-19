//cpp
/* arm9/cstd3 -- cstd::__assert plus the two card-wait register helpers.
 * The run is bounded by ISDi_WriteToDebugRing ending just below it and
 * an undelinked ROM gap starting just above it; written in descending address order so reverse-source emission
 * lands the ROM-ascending run.
 *
 * The debugger bus registers are named in nitro/hw/mmap_isd.h. The value
 * written to HW_ISD_BUS_CONTROL is mirrored in the debugger block
 * (DebuggerBlock::busMirror, private/debugger_block.h).
 */

#include "types.h"
#include "nitro/hw/registers.h"
#include "nitro/hw/mmap_shared.h"
#include "private/debugger_block.h"
#include "nitro/hw/mmap_isd.h"

#define ISD_EXMEMCNT_KEEP 0xffe3 /* REG_EXMEMCNT bits kept while the debugger bus is accessed */
#define ISD_EXMEMCNT_SLOW 15   /* the bits ORed in: bits 0-3 set */

#define ISD_BUS_CONTROL_ON  0x20 /* written to HW_ISD_BUS_CONTROL and mirrored in the debugger block */
#define ISD_FLAG_CONSOLE_ENABLED 0x20000 /* Isd_IsDebuggerFlagSet: the console is enabled */
#define VA_WORD_ALIGN_MASK  3

/* optimize_for_size is this library's own build setting, not a matching lever:
   the ISD debug console and its soft-float helpers were shipped size-optimized. */
#pragma optimize_for_size on

extern "C" {
extern const char sAssertFailedFormat[52];
extern const char sAssertWarningFormat[40];
int Isd_IsDebuggerFlagSet(int mask);
/* local extern: no header declares it; Isd_AssertPrintf formats through it */
void ISDi_VFormat(void *ctx, const char *fmt, void *ap);
/* local extern: no header declares it; Isd_AssertPrintf stores it as the print callback */
void ISDi_WriteToDebugRing(struct Csl *sl, u8 *sb, int count);
}
void Isd_AssertPrintf(const char *fmt, ...);

struct CardBusState {
    unsigned short exmemcnt;
    unsigned short busMirror;
    unsigned short ready;
};

extern "C" {
void Isd_BeginBusAccess(struct CardBusState* s){
  unsigned short v = REG_EXMEMCNT;
  s->exmemcnt = v;
  REG_EXMEMCNT = (v & ISD_EXMEMCNT_KEEP) | ISD_EXMEMCNT_SLOW;
  if(Isd_IsDebuggerFlagSet(1) != 0){
    s->ready = 1;
    s->busMirror = ((struct DebuggerBlock *)HW_ISD_RESERVED)->busMirror;
    *(volatile unsigned short *)HW_ISD_BUS_CONTROL = ISD_BUS_CONTROL_ON;
    ((struct DebuggerBlock *)HW_ISD_RESERVED)->busMirror = ISD_BUS_CONTROL_ON;
  }
}
}

extern "C" {
void Isd_EndBusAccess(struct CardBusState *s)
{
    /* The three reads of HW_ISD_BUS_SETTLE are dummy reads that let the debugger bus
       settle; the cartridge stores each one to this stack slot. */
    volatile unsigned short scratch;

    if (Isd_IsDebuggerFlagSet(1) != 0 && s->ready != 0) {
        ((struct DebuggerBlock *)HW_ISD_RESERVED)->busMirror = s->busMirror;
        *(volatile unsigned short *)HW_ISD_BUS_CONTROL = s->busMirror;
        scratch = *(volatile unsigned short *)HW_ISD_BUS_SETTLE;
        scratch = *(volatile unsigned short *)HW_ISD_BUS_SETTLE;
        scratch = *(volatile unsigned short *)HW_ISD_BUS_SETTLE;
    }
    REG_EXMEMCNT = s->exmemcnt;
}
}

namespace cstd {

void __builtin_trap();

// The IS-NITRO debugger library's assert, the twin of the IS-AGB library's
// AGBAssert (pret's pokeemerald/src/libisagbprn.c) down to its two format
// strings: with stop set, print "ASSERTION FAILED  FILE=[%s] LINE=[%d]
// EXP=[%s]" (sAssertFailedFormat) and trap forever; otherwise print the "WARING"
// line (sAssertWarningFormat) and return. isdoverlay.c is its only caller.
void __assert(const char *file, int line, const char *exp, int stop) {
    if (stop) {
        Isd_AssertPrintf(sAssertFailedFormat, file, line, exp);
        __builtin_trap();
        for (;;) {
        }
    } else {
        Isd_AssertPrintf(sAssertWarningFormat, file, line, exp);
    }
}
}

/* The print helper __assert calls: card-wait gate, then formats the varargs
 * through ISDi_VFormat with a print-argument struct and the ISDi_WriteToDebugRing
 * console callback. The print struct stays function-local. Lowest address
 * in the TU, so it goes last for reverse-source emission. */
void Isd_AssertPrintf(const char *fmt, ...) {
    struct S { int f0, f1, f2, f3; void *cb; };
    S s;
    int *p;

    if (Isd_IsDebuggerFlagSet(ISD_FLAG_CONSOLE_ENABLED) != 0) {
        s.f0 = 0;
        s.f3 = 0;
        s.f1 = -1;
        s.cb = (void *)ISDi_WriteToDebugRing;

        p = (int *)(((int)&fmt) & ~VA_WORD_ALIGN_MASK) + 1;
        ISDi_VFormat(&s, fmt, &p);
    }
}
/* The fatal assert line. */
const char sAssertFailedFormat[52] = "ASSERTION FAILED  FILE=[%s] LINE=[%d]  EXP=[%s] \n";

/* The non-fatal assert line: prints the file, line and expression and
   returns, where the stop branch above traps. */
const char sAssertWarningFormat[40] = "WARING FILE=[%s] LINE=[%d]  EXP=[%s] \n";
