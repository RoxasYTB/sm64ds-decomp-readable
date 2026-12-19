#ifndef SHA1_CONTEXT_H
#define SHA1_CONTEXT_H

#include "types.h"

/* RFC 3174 SHA1Context, with the block index widened to a signed 32-bit int
 * (SHA1PadMessage compares it signed). The RFC's routines are SHA1Reset,
 * SHA1Input, SHA1Result, SHA1ProcessMessageBlock and SHA1PadMessage;
 * DGT_Hash2CalcHmac (the HMAC) holds one in 0x68 bytes. */
#define SHA1_BLOCK_SIZE      64 /* bytes of one message block */
#define SHA1_HASH_SIZE       20 /* bytes of the digest */
#define SHA1_NUM_WORDS       5  /* words of the digest */
#define SHA1_NUM_ROUNDS      80 /* the message schedule W[0..79] */
#define SHA1_ROUNDS_PER_K    20 /* rounds that share one K constant */
#define SHA1_LENGTH_OFFSET   56 /* the 64-bit bit length ends the last block, from here */
#define SHA1_PAD_BYTE        0x80 /* the 1 bit that follows the message */
#define SHA1_H0              0x67452301
#define SHA1_H1              0xefcdab89
#define SHA1_H2              0x98badcfe
#define SHA1_H3              0x10325476
#define SHA1_H4              0xc3d2e1f0
#define SHA1_STATE_ERROR     3 /* RFC 3174's shaStateError: input after the digest was computed */

typedef struct SHA1Context {
    u32 Intermediate_Hash[SHA1_NUM_WORDS]; /* 0x00 */
    u32 Length_Low;           /* 0x14 */
    u32 Length_High;          /* 0x18 */
    int Message_Block_Index;  /* 0x1c */
    u8 Message_Block[SHA1_BLOCK_SIZE];     /* 0x20 */
    int Computed;             /* 0x60 -- SHA1Input refuses more input once set */
    int Corrupted;            /* 0x64 -- SHA1Input's error code, 0 while good */
} SHA1Context;

#endif
