#ifndef NITRO_HW_MMAP_ISD_H
#define NITRO_HW_MMAP_ISD_H

/* The IS-NITRO debugger's registers and console buffers in the cartridge
 * space, as the debug-console code (src/cstd3.cpp, src/engine/isd/) reaches
 * them. On a retail console nothing answers there; Isd_IsDebuggerFlagSet
 * guards every access. */

/* The bus register: Isd_BeginBusAccess writes 0x20, Isd_EndBusAccess puts the
 * saved value back (DebuggerBlock::busMirror mirrors it). */
#define HW_ISD_BUS_CONTROL 0x09fe2ffe
/* Read three times by Isd_EndBusAccess so the debugger bus settles. */
#define HW_ISD_BUS_SETTLE 0x09fe20f0
/* The debug-console ring buffer: the second one when the debugger sets flag
 * 0x2000, the first otherwise. */
#define HW_ISD_CONSOLE_BUFFER 0x08fd0000
#define HW_ISD_CONSOLE_BUFFER_ALT 0x09fd0000

#endif /* NITRO_HW_MMAP_ISD_H */
