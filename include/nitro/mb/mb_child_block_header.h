#ifndef PRIVATE_MB_COMM_CHILD_BLOCK_HEADER_H
#define PRIVATE_MB_COMM_CHILD_BLOCK_HEADER_H

#include "base_types.h"

typedef struct MBCommChildBlockHeader {
    u8 type;
    u8 pad1[1];
    union {
        struct {
            u16 req;
            u8 reserved[0x10];
        } data;
        struct {
            u8 piece;
            u8 data[0x10];
            u8 pad2[1];
        } req_data;
    } u;
} MBCommChildBlockHeader;

typedef char
    MBCommChildBlockHeader_size_must_be_0x14[sizeof(MBCommChildBlockHeader) == 0x14 ? 1 : -1];

#endif
