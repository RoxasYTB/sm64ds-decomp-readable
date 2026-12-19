/* NitroSDK dgt hmac.c as linked by this older SDK: the SHA-1 keyed-hash
 * helper. It is one emitted function, so source/emission order is trivial. */
#include "types.h"
#include "SHA1Context.h"

#define HMAC_IPAD_BYTE 0x36 /* RFC 2104 inner pad */
#define HMAC_OPAD_BYTE 0x5c /* RFC 2104 outer pad */

extern int SHA1Reset(SHA1Context *context);
extern int SHA1Input(SHA1Context *context, const u8 *p, int count);
extern int SHA1Result(SHA1Context *context, unsigned char *out);

void DGT_Hash2CalcHmac(unsigned char *out, unsigned char *msg, int msglen, unsigned char *key,
                       int keylen) {
    unsigned char ipad[SHA1_BLOCK_SIZE];
    unsigned char opad[SHA1_BLOCK_SIZE];
    unsigned char digest[SHA1_HASH_SIZE];
    SHA1Context ctx;
    unsigned char *dg = digest;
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
        SHA1Reset(&ctx);
        SHA1Input(&ctx, key, keylen);
        SHA1Result(&ctx, dg);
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

    SHA1Reset(&ctx);
    SHA1Input(&ctx, ipad, SHA1_BLOCK_SIZE);
    SHA1Input(&ctx, msg, msglen);
    SHA1Result(&ctx, dg);

    SHA1Reset(&ctx);
    SHA1Input(&ctx, opad, SHA1_BLOCK_SIZE);
    SHA1Input(&ctx, dg, SHA1_HASH_SIZE);
    SHA1Result(&ctx, out);
}
