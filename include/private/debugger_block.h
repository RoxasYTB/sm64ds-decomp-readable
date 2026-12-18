#ifndef PRIVATE_DEBUGGER_BLOCK_H
#define PRIVATE_DEBUGGER_BLOCK_H

/* The IS-NITRO debugger's 0x20 bytes of the shared work area,
 * HW_ISD_RESERVED; OSSystemWork::isd_reserved2).
 * The debugger fills it in; the game's debug-console code only reads it.
 * The halfword at +0x12 mirrors what was last written to the debugger's
 * bus register HW_ISD_BUS_CONTROL (Isd_BeginBusAccess saves both and sets 0x20,
 * Isd_EndBusAccess puts them back). The word at +0x14 holds the debugger's
 * flags (Isd_IsDebuggerFlagSet tests them) and the word at +0x1c points to the debug-console buffer: ISDi_WriteToDebugRing
 * hands buf + 0x90 to the cartridge sink and ISDi_PutMainRingByte keeps its byte
 * ring at buf + 0x8000. */
struct DebuggerBlock {
    char pad_00[0x12];
    volatile unsigned short busMirror; /* 0x12 */
    int flags;                         /* 0x14 */
    char pad_18[0x1c - 0x18];
    char *buf; /* 0x1c */
};

#endif
