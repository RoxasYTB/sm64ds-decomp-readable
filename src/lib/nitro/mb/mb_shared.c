#include "base_types.h"
#include "nitro/os/os_cache_ops.h"
#include "nitro/mb/mb_shared.h"
#include "nitro/mb/mb_wireless_base.h"

#define MB_CACHE_LINE 32
#define MB_CKSUM_HALF_MASK 0xffff

#define MY_ROUND(n, a) (((u32)(n) + (a) - 1) & ~((a) - 1))

int MBi_BlockHeaderEnd(int body_len, u16 pollbmp, u32* sendbuf)
{
    DC_FlushRange(sendbuf, MY_ROUND(body_len, MB_CACHE_LINE));
    DC_WaitWriteBufferEmpty();

    return MBi_SendMP(sendbuf, body_len, pollbmp);
}

u16 MBi_calc_cksum(const u16* buf, int length)
{
    u32 sum;
    int nwords = length >> 1;

    for (sum = 0; nwords > 0; nwords--)
        sum += *buf++;

    sum = (sum >> 16) + (sum & MB_CKSUM_HALF_MASK);
    sum += (sum >> 16);

    return (u16)(sum ^ MB_CKSUM_HALF_MASK);
}
