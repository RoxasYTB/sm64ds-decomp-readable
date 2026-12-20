#include "base_types.h"
#include "nitro/dgt/digest_state.h"

int sDgtOverlayTableMode;

int DGT_SetOverlayTableMode(int flag)
{
    int prev = sDgtOverlayTableMode;
    sDgtOverlayTableMode = flag;
    return prev;
}

int sha1_reset(Sha1Context* context)
{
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

extern void sha1_pad_message(Sha1Context* context);

int sha1_result(Sha1Context* context, unsigned char* output)
{
    int i;
    unsigned int r;
    if (context == 0 || output == 0)
        return 1;
    r = context->Corrupted;
    if (r != 0)
        return r;
    if (context->Computed == 0) {
        sha1_pad_message(context);
        for (i = 0; i < SHA1_BLOCK_SIZE; i++)
            context->Message_Block[i] = 0;
        context->Length_Low = 0;
        context->Length_High = 0;
        context->Computed = 1;
    }
    for (i = 0; i < SHA1_HASH_SIZE; i++) {
        unsigned int idx = i >> 2;
        int shift = (3 - (i & 3)) * 8;
        output[i] = (unsigned char)(context->Intermediate_Hash[idx] >> shift);
    }
    return 0;
}

extern void sha1_process_block(Sha1Context* context);

int sha1_input(Sha1Context* context, const u8* cursor, int total)
{
    if (total == 0)
        return 0;
    if (context == 0 || cursor == 0)
        return 1;
    if (context->Computed != 0) {
        context->Corrupted = SHA1_STATE_ERROR;
        return SHA1_STATE_ERROR;
    }
    if (context->Corrupted != 0)
        return context->Corrupted;
    while (total-- != 0 && context->Corrupted == 0) {
        context->Message_Block[context->Message_Block_Index++] = *cursor;
        context->Length_Low += 8;
        if (context->Length_Low == 0) {
            context->Length_High += 1;
            if (context->Length_High == 0)
                context->Corrupted = 1;
        }
        if (context->Message_Block_Index == SHA1_BLOCK_SIZE)
            sha1_process_block(context);
        cursor++;
    }
    return 0;
}

typedef struct {
    unsigned int w[4];
} T4;

T4 sSha1KTable = { { 0x5a827999, 0x6ed9eba1, 0x8f1bbcdc, 0xca62c1d6 } };

#define sha1_circular_shift(bits, word) (((word) << (bits)) | ((word) >> (32 - (bits))))

void sha1_process_block(Sha1Context* context)
{
    T4 K;
    int t;
    unsigned int next_a;
    unsigned int W[SHA1_NUM_ROUNDS];
    unsigned int A, B, C, D, E;
    unsigned int save[2];
    unsigned char* blk;

    K = sSha1KTable;
    blk = context->Message_Block;
    if (sDgtOverlayTableMode != 0) {
        save[0] = ((unsigned int*)blk)[6];
        save[1] = ((unsigned int*)blk)[14];
        ((unsigned int*)blk)[6] = 0;
        ((unsigned int*)blk)[14] = 0;
    }

    for (t = 0; t < SHA1_BLOCK_SIZE / 4; t++) {
        W[t] = (unsigned int)context->Message_Block[t * 4] << 24;
        W[t] |= (unsigned int)context->Message_Block[t * 4 + 1] << 16;
        W[t] |= (unsigned int)context->Message_Block[t * 4 + 2] << 8;
        W[t] |= (unsigned int)context->Message_Block[t * 4 + 3];
    }

    for (t = SHA1_BLOCK_SIZE / 4; t < SHA1_NUM_ROUNDS; t++) {
        W[t] = sha1_circular_shift(1, W[t - 3] ^ W[t - 8] ^ W[t - 14] ^ W[t - 16]);
    }

    A = context->Intermediate_Hash[0];
    B = context->Intermediate_Hash[1];
    C = context->Intermediate_Hash[2];
    D = context->Intermediate_Hash[3];
    E = context->Intermediate_Hash[4];

    for (t = 0; t < SHA1_ROUNDS_PER_K; t++) {
        next_a = sha1_circular_shift(5, A) + ((B & C) | ((~B) & D)) + E + W[t] + K.w[0];
        E = D;
        D = C;
        C = sha1_circular_shift(30, B);
        B = A;
        A = next_a;
    }

    for (t = SHA1_ROUNDS_PER_K; t < 2 * SHA1_ROUNDS_PER_K; t++) {
        next_a = sha1_circular_shift(5, A) + (B ^ C ^ D) + E + W[t] + K.w[1];
        E = D;
        D = C;
        C = sha1_circular_shift(30, B);
        B = A;
        A = next_a;
    }

    for (t = 2 * SHA1_ROUNDS_PER_K; t < 3 * SHA1_ROUNDS_PER_K; t++) {
        next_a = sha1_circular_shift(5, A) + ((B & C) | (B & D) | (C & D)) + E + W[t] + K.w[2];
        E = D;
        D = C;
        C = sha1_circular_shift(30, B);
        B = A;
        A = next_a;
    }

    for (t = 3 * SHA1_ROUNDS_PER_K; t < SHA1_NUM_ROUNDS; t++) {
        next_a = sha1_circular_shift(5, A) + (B ^ C ^ D) + E + W[t] + K.w[3];
        E = D;
        D = C;
        C = sha1_circular_shift(30, B);
        B = A;
        A = next_a;
    }

    context->Intermediate_Hash[0] += A;
    context->Intermediate_Hash[1] += B;
    context->Intermediate_Hash[2] += C;
    context->Intermediate_Hash[3] += D;
    context->Intermediate_Hash[SHA1_NUM_WORDS - 1] += E;
    context->Message_Block_Index = 0;

    if (sDgtOverlayTableMode != 0) {
        ((unsigned int*)blk)[6] = save[0];
        ((unsigned int*)blk)[14] = save[1];
    }
}

void sha1_pad_message(Sha1Context* context)
{
    if (context->Message_Block_Index > SHA1_LENGTH_OFFSET - 1) {
        context->Message_Block[context->Message_Block_Index++] = SHA1_PAD_BYTE;
        while (context->Message_Block_Index < SHA1_BLOCK_SIZE) {
            context->Message_Block[context->Message_Block_Index++] = 0;
        }
        sha1_process_block(context);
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
    context->Message_Block[SHA1_LENGTH_OFFSET + 2] = context->Length_High >> 8;
    context->Message_Block[SHA1_LENGTH_OFFSET + 3] = context->Length_High;
    context->Message_Block[SHA1_LENGTH_OFFSET + 4] = context->Length_Low >> 24;
    context->Message_Block[SHA1_LENGTH_OFFSET + 5] = context->Length_Low >> 16;
    context->Message_Block[SHA1_LENGTH_OFFSET + 6] = context->Length_Low >> 8;
    context->Message_Block[SHA1_LENGTH_OFFSET + 7] = context->Length_Low;

    sha1_process_block(context);
}
