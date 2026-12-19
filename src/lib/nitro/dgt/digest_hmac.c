#include "base_types.h"
#include "nitro/dgt/digest_state.h"

#define HMAC_IPAD_BYTE 0x36
#define HMAC_OPAD_BYTE 0x5c

extern int sha1_reset(Sha1Context* context);
extern int sha1_input(Sha1Context* context, const u8* p, int count);
extern int sha1_result(Sha1Context* context, unsigned char* out);

void DGT_Hash2CalcHmac(unsigned char* out, unsigned char* msg, int msglen, unsigned char* key, int keylen)
{
    unsigned char ipad[SHA1_BLOCK_SIZE];
    unsigned char opad[SHA1_BLOCK_SIZE];
    unsigned char digest[SHA1_HASH_SIZE];
    Sha1Context ctx;
    unsigned char* dg = digest;
    int i;

    if (out == 0)
        return;
    if (msg == 0)
        return;
    if (msglen == 0)
        return;
    if (key == 0)
        return;
    if (keylen == 0)
        return;

    if (keylen > SHA1_BLOCK_SIZE) {
        sha1_reset(&ctx);
        sha1_input(&ctx, key, keylen);
        sha1_result(&ctx, dg);
        key = dg;
        keylen = SHA1_HASH_SIZE;
    }

    for (i = 0; i < keylen; i++) {
        ipad[i] = *key ^ HMAC_IPAD_BYTE;
        opad[i] = *key ^ HMAC_OPAD_BYTE;
        key++;
    }
    for (; i < SHA1_BLOCK_SIZE; i++) {
        ipad[i] = HMAC_IPAD_BYTE;
        opad[i] = HMAC_OPAD_BYTE;
    }

    sha1_reset(&ctx);
    sha1_input(&ctx, ipad, SHA1_BLOCK_SIZE);
    sha1_input(&ctx, msg, msglen);
    sha1_result(&ctx, dg);

    sha1_reset(&ctx);
    sha1_input(&ctx, opad, SHA1_BLOCK_SIZE);
    sha1_input(&ctx, dg, SHA1_HASH_SIZE);
    sha1_result(&ctx, out);
}
