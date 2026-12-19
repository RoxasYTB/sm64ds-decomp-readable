#ifndef SHA1_CONTEXT_H
#define SHA1_CONTEXT_H

#include "base_types.h"

#define SHA1_BLOCK_SIZE      64
#define SHA1_HASH_SIZE       20
#define SHA1_NUM_WORDS       5
#define SHA1_NUM_ROUNDS      80
#define SHA1_ROUNDS_PER_K    20
#define SHA1_LENGTH_OFFSET   56
#define SHA1_PAD_BYTE        0x80
#define SHA1_H0              0x67452301
#define SHA1_H1              0xefcdab89
#define SHA1_H2              0x98badcfe
#define SHA1_H3              0x10325476
#define SHA1_H4              0xc3d2e1f0
#define SHA1_STATE_ERROR     3

typedef struct SHA1Context {
    u32 Intermediate_Hash[SHA1_NUM_WORDS];
    u32 Length_Low;
    u32 Length_High;
    int Message_Block_Index;
    u8 Message_Block[SHA1_BLOCK_SIZE];
    int Computed;
    int Corrupted;
} SHA1Context;

#endif
