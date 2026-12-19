/* NitroSDK dgt hash2.c as linked by this older SDK: the RFC 3174 SHA-1
 * implementation and the overlay-table digest mode. The keyed-hash helper is
 * the SDK's hmac.c, filed here as DGT_Hash2CalcHmac.c. mwccarm emits the bodies
 * in reverse source order. */
#include "types.h"
#include "SHA1Context.h"

/* NitroSDK DGT_SetOverlayTableMode: set the flag that makes the SHA-1 block
 * function skip each overlay-table entry's file_id (SHA1ProcessMessageBlock), and
 * return the previous setting. FS_AttachOverlayTable turns it on around the
 * overlay table's digest check. */
int sDgtOverlayTableMode;

int DGT_SetOverlayTableMode(int flag) {
    int prev = sDgtOverlayTableMode;
    sDgtOverlayTableMode = flag;
    return prev;
}

/* RFC 3174 SHA1Reset: 1 (shaNull) without a context, otherwise zero the
 * length and block index, load the initial hash H0..H4, clear Computed and
 * Corrupted and return 0 (shaSuccess). The context is RFC 3174's
 * SHA1Context (SHA1Context.h). */
int SHA1Reset(SHA1Context *context) {
    if (context == 0)
        return 1;
    context->Length_Low = 0;
    context->Length_High = 0;
    context->Message_Block_Index = 0;
    context->Intermediate_Hash[0] = SHA1_H0;
    context->Intermediate_Hash[1] = SHA1_H1;
    context->Intermediate_Hash[2] = SHA1_H2;
    context->Intermediate_Hash[3] = SHA1_H3;
    context->Intermediate_Hash[SHA1_NUM_WORDS - 1] = SHA1_H4;
    context->Computed = 0;
    context->Corrupted = 0;
    return 0;
}

extern void SHA1PadMessage(SHA1Context *context);

/* RFC 3174 SHA1Result: 1 (shaNull) without a context or digest, or the
 * stored error. The first call pads the message (SHA1PadMessage), clears
 * the block and the length and marks the context Computed; every call then
 * writes the 20-byte digest big-endian. */
int SHA1Result(SHA1Context *context, unsigned char *out) {
    int i;
    unsigned int r;
    if (context == 0 || out == 0)
        return 1;
    r = context->Corrupted;
    if (r != 0)
        return r;
    if (context->Computed == 0) {
        SHA1PadMessage(context);
        for (i = 0; i < SHA1_BLOCK_SIZE; i++)
            context->Message_Block[i] = 0;
        context->Length_Low = 0;
        context->Length_High = 0;
        context->Computed = 1;
    }
    for (i = 0; i < SHA1_HASH_SIZE; i++) {
        unsigned int idx = i >> 2;
        int shift = (3 - (i & 3)) * 8; // big-endian: digest byte i is bits (3 - i % 4) * 8 of its word
        out[i] = (unsigned char)(context->Intermediate_Hash[idx] >> shift);
    }
    return 0;
}

extern void SHA1ProcessMessageBlock(SHA1Context *context);

/* RFC 3174 SHA1Input(context, message_array, length): 0 (shaSuccess),
 * 1 (shaNull) without a context or message, 3 (shaStateError) after the
 * result was computed, or the stored error. */
int SHA1Input(SHA1Context *context, const u8 *p, int count) {
    if (count == 0)
        return 0;
    if (context == 0 || p == 0)
        return 1;
    if (context->Computed != 0) {
        context->Corrupted = SHA1_STATE_ERROR;
        return SHA1_STATE_ERROR;
    }
    if (context->Corrupted != 0)
        return context->Corrupted;
    while (count-- != 0 && context->Corrupted == 0) {
        context->Message_Block[context->Message_Block_Index++] = *p;
        context->Length_Low += 8; // 8 bits per message byte
        if (context->Length_Low == 0) {
            context->Length_High += 1;
            if (context->Length_High == 0)
                context->Corrupted = 1;
        }
        if (context->Message_Block_Index == SHA1_BLOCK_SIZE)
            SHA1ProcessMessageBlock(context);
        p++;
    }
    return 0;
}

/* SHA-1 block transform (RFC 3174 SHA1ProcessMessageBlock), plus the
   SDK's overlay-table mode: while DGT_SetOverlayTableMode's flag
   (sDgtOverlayTableMode) is set, words 6 and 14 of the block (bytes 0x18 and 0x38)
   are zeroed for the transform and put back after it. Those are the file_id
   fields of the two 0x20-byte overlay-table entries a 64-byte block holds
   (FSOverlayInfoHeader, nitro/fs/overlay.h), so an overlay table's digest
   does not depend on where its files sit in the ROM.

   Matching notes:
   - RFC 3174 declaration order is load-bearing: K, t, temp, W, A..E.
     `temp` lives at function scope, not inside the round loops, and the
     circular shift is the inline macro (no named rotate local). Block-scoped
     locals form their own late rank class and rotate the whole callee-saved
     assignment; hoisting them to the top is what lands the ROM coloring.
   - `save[2]` must NOT be volatile. Volatile stores are high-priority for the
     list scheduler and sink to the block front, which hoists the shared
     `mov r0, #0` above the two save loads. */

typedef struct {
    unsigned int w[4];
} T4;

T4 sSha1KTable = {{0x5a827999, 0x6ed9eba1, 0x8f1bbcdc, 0xca62c1d6}};

#define SHA1CircularShift(bits, word) (((word) << (bits)) | ((word) >> (32 - (bits))))

void SHA1ProcessMessageBlock(SHA1Context *context) {
    T4 K;
    int t;
    unsigned int temp;
    unsigned int W[SHA1_NUM_ROUNDS];
    unsigned int A, B, C, D, E;
    unsigned int save[2];
    unsigned char *blk;

    K = sSha1KTable;
    blk = context->Message_Block;
    if (sDgtOverlayTableMode != 0) {
        save[0] = ((unsigned int *)blk)[6]; // words 6 and 14 of the block are zeroed while hashing in overlay-table mode, and restored after
        save[1] = ((unsigned int *)blk)[14]; // words 6 and 14 of the block are zeroed while hashing in overlay-table mode, and restored after
        ((unsigned int *)blk)[6] = 0; // words 6 and 14 of the block are zeroed while hashing in overlay-table mode, and restored after
        ((unsigned int *)blk)[14] = 0; // words 6 and 14 of the block are zeroed while hashing in overlay-table mode, and restored after
    }

    for (t = 0; t < SHA1_BLOCK_SIZE / 4; t++) {
        W[t] = (unsigned int)context->Message_Block[t * 4] << 24;
        W[t] |= (unsigned int)context->Message_Block[t * 4 + 1] << 16;
        W[t] |= (unsigned int)context->Message_Block[t * 4 + 2] << 8; // byte 2 of the big-endian word
        W[t] |= (unsigned int)context->Message_Block[t * 4 + 3]; // byte 3 of the big-endian word
    }

    for (t = SHA1_BLOCK_SIZE / 4; t < SHA1_NUM_ROUNDS; t++) {
        W[t] = SHA1CircularShift(1, W[t - 3] ^ W[t - 8] ^ W[t - 14] ^ W[t - 16]); // W[t] = ROTL1(W[t-3] ^ W[t-8] ^ W[t-14] ^ W[t-16]), the SHA-1 message schedule
    }

    A = context->Intermediate_Hash[0];
    B = context->Intermediate_Hash[1];
    C = context->Intermediate_Hash[2];
    D = context->Intermediate_Hash[3];
    E = context->Intermediate_Hash[4]; // the fifth hash word

    for (t = 0; t < SHA1_ROUNDS_PER_K; t++) {
        temp = SHA1CircularShift(5, A) + ((B & C) | ((~B) & D)) + E + W[t] + K.w[0]; // ROTL5(A) + f(B, C, D) + E + W[t] + K[stage]
        E = D;
        D = C;
        C = SHA1CircularShift(30, B); // ROTL30(B)
        B = A;
        A = temp;
    }

    for (t = SHA1_ROUNDS_PER_K; t < 2 * SHA1_ROUNDS_PER_K; t++) { // the second stage: rounds 20 to 39
        temp = SHA1CircularShift(5, A) + (B ^ C ^ D) + E + W[t] + K.w[1]; // ROTL5(A) + f(B, C, D) + E + W[t] + K[stage]
        E = D;
        D = C;
        C = SHA1CircularShift(30, B); // ROTL30(B)
        B = A;
        A = temp;
    }

    for (t = 2 * SHA1_ROUNDS_PER_K; t < 3 * SHA1_ROUNDS_PER_K; t++) { // the third stage: rounds 40 to 59
        temp = SHA1CircularShift(5, A) + ((B & C) | (B & D) | (C & D)) + E + W[t] + K.w[2]; // ROTL5(A) + f(B, C, D) + E + W[t] + K[stage]
        E = D;
        D = C;
        C = SHA1CircularShift(30, B); // ROTL30(B)
        B = A;
        A = temp;
    }

    for (t = 3 * SHA1_ROUNDS_PER_K; t < SHA1_NUM_ROUNDS; t++) { // the fourth stage: rounds 60 to the end
        temp = SHA1CircularShift(5, A) + (B ^ C ^ D) + E + W[t] + K.w[3]; // ROTL5(A) + f(B, C, D) + E + W[t] + K[stage]
        E = D;
        D = C;
        C = SHA1CircularShift(30, B); // ROTL30(B)
        B = A;
        A = temp;
    }

    context->Intermediate_Hash[0] += A;
    context->Intermediate_Hash[1] += B;
    context->Intermediate_Hash[2] += C;
    context->Intermediate_Hash[3] += D;
    context->Intermediate_Hash[SHA1_NUM_WORDS - 1] += E;
    context->Message_Block_Index = 0;

    if (sDgtOverlayTableMode != 0) {
        ((unsigned int *)blk)[6] = save[0]; // words 6 and 14 of the block are zeroed while hashing in overlay-table mode, and restored after
        ((unsigned int *)blk)[14] = save[1]; // words 6 and 14 of the block are zeroed while hashing in overlay-table mode, and restored after
    }
}

/* RFC 3174 SHA1PadMessage: append the 0x80 terminator and zero-fill the
 * block, processing it (SHA1ProcessMessageBlock) first if the
 * 64-bit length no longer fits, then store the length big-endian in the last
 * eight bytes and process the final block. */
void SHA1PadMessage(SHA1Context *context) {
    if (context->Message_Block_Index > SHA1_LENGTH_OFFSET - 1) {
        context->Message_Block[context->Message_Block_Index++] = SHA1_PAD_BYTE;
        while (context->Message_Block_Index < SHA1_BLOCK_SIZE) {
            context->Message_Block[context->Message_Block_Index++] = 0;
        }
        SHA1ProcessMessageBlock(context);
        while (context->Message_Block_Index < SHA1_LENGTH_OFFSET) {
            context->Message_Block[context->Message_Block_Index++] = 0;
        }
    } else {
        context->Message_Block[context->Message_Block_Index++] = SHA1_PAD_BYTE;
        while (context->Message_Block_Index < SHA1_LENGTH_OFFSET) {
            context->Message_Block[context->Message_Block_Index++] = 0;
        }
    }

    context->Message_Block[SHA1_LENGTH_OFFSET + 0] = context->Length_High >> 24;
    context->Message_Block[SHA1_LENGTH_OFFSET + 1] = context->Length_High >> 16;
    context->Message_Block[SHA1_LENGTH_OFFSET + 2] = context->Length_High >> 8; // byte 2 of the 64-bit big-endian bit length
    context->Message_Block[SHA1_LENGTH_OFFSET + 3] = context->Length_High; // byte 3 of the 64-bit big-endian bit length
    context->Message_Block[SHA1_LENGTH_OFFSET + 4] = context->Length_Low >> 24; // byte 4 of the 64-bit big-endian bit length
    context->Message_Block[SHA1_LENGTH_OFFSET + 5] = context->Length_Low >> 16; // byte 5 of the 64-bit big-endian bit length
    context->Message_Block[SHA1_LENGTH_OFFSET + 6] = context->Length_Low >> 8; // byte 6 of the 64-bit big-endian bit length
    context->Message_Block[SHA1_LENGTH_OFFSET + 7] = context->Length_Low; // byte 7 of the 64-bit big-endian bit length

    SHA1ProcessMessageBlock(context);
}
