#ifndef PRIVATE_DEBUGGER_BLOCK_H
#define PRIVATE_DEBUGGER_BLOCK_H

struct DebuggerBlock {
    char pad_00[0x12];
    volatile unsigned short busMirror;
    int flags;
    char pad_18[0x1c - 0x18];
    char *buf;
};

#endif
