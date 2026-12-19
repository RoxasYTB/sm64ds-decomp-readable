#include "base_types.h"
#include "msl/msl_stdlib.h"

#define BCA_ANGLE_RANGE 0x1000
#define BCA_ANGLE_MASK  0xfff
#define BCA_SCALE_ONE   0x1000

typedef struct {
    unsigned char b[3];
} B3;

struct B3C {
    unsigned char b[3];
};

typedef struct {
    u8 b0;
    u8 b1;
    u16 h2;
    u8 b4;
    u8 b5;
    u16 h6;
    u8 b8;
    u8 b9;
    u16 h_a;
    u8 b_c;
    u8 b_d;
    u16 h_e;
    u8 b10;
    u8 b11;
    u16 h12;
    u8 b14;
    u8 b15;
    u16 h16;
    u8 b18;
    u8 b19;
    u16 h1_a;
    u8 b1_c;
    u8 b1_d;
    u16 h1_e;
    u8 b20;
    u8 b21;
    u16 h22;
} Src;

typedef struct {
    int pad0, pad4, pad8;
    int f_c, unk_10, unk_14;
    u16 unk_18;
    u16 h1_a, h1_c, h1_e;
    int unk_20, unk_24, unk_28;
} Dst;

typedef struct {
    u8 pad0, pad1;
    u16 h2;
    u32 pad4;
    int* p8;
    short* pC;
    int* p10;
} Ctx;

extern B3 s_bca_track_key_stride;
extern const struct B3C s_bca_angle_key_stride;

int bca_interpolate_track(int v, int index, int shift, int flag, int* tbl)
{
    B3 buf;
    int rem;
    int hi;
    int low_bound;
    s32 frac;
    s32 aligned;
    int base;
    int t;

    if (flag == 0)
        return tbl[0];

    if (shift == 0)
        return tbl[index];

    base = ((v - 1) >> shift) << shift;
    t = index >> shift;

    if (index >= base)
        return tbl[t + (index - base)];

    low_bound = tbl[t];
    hi = tbl[t + 1];
    aligned = t << shift;
    rem = index - aligned;
    buf = s_bca_track_key_stride;

    frac = buf.b[shift] - rem;

    if (rem != 0)
        return (low_bound * frac + hi * rem) >> shift;

    return low_bound;
}

unsigned short bca_interpolate_angle(int a0, int a1, int shift, int a3, short* tbl)
{
    int i, frac;
    short low_bound, hi, srange, sfrac;
    struct B3C buf;

    if (a3 == 0)
        return ((unsigned short*)tbl)[0];
    if (shift == 0)
        return ((unsigned short*)tbl)[a1];

    i = a1 >> shift;
    {
        int rounded = ((a0 - 1) >> shift) << shift;
        if (a1 >= rounded)
            return ((unsigned short*)tbl)[i + (a1 - rounded)];
    }

    frac = a1 - (i << shift);
    low_bound = tbl[i];
    hi = tbl[i + 1];

    buf = s_bca_angle_key_stride;

    sfrac = (short)frac;
    srange = (short)(buf.b[shift] - sfrac);

    if (sfrac == 0)
        return low_bound;

    if (abs(low_bound - hi) >= BCA_ANGLE_RANGE / 2) {
        if (low_bound > hi)
            hi = (short)(hi + BCA_ANGLE_RANGE);
        else
            low_bound = (short)(low_bound + BCA_ANGLE_RANGE);
        return (unsigned short)((unsigned short)((hi * sfrac + low_bound * srange) >> shift) & BCA_ANGLE_MASK);
    }
    return (unsigned short)((low_bound * srange + hi * sfrac) >> shift);
}

void bca_sample_bone(Ctx* ctx, Src* s, int a2, Dst* d)
{
    u16 v = ctx->h2;

    d->unk_18 = 0;
    d->unk_18 |= s->h2;
    d->unk_18 |= s->h6;
    d->unk_18 |= s->h_a;
    d->unk_18 |= s->b1;
    d->unk_18 |= s->b5;
    d->unk_18 |= s->b9;

    if (d->unk_18 == 0) {
        d->f_c = BCA_SCALE_ONE;
        d->unk_10 = BCA_SCALE_ONE;
        d->unk_14 = BCA_SCALE_ONE;
    } else {
        d->f_c = bca_interpolate_track(v, a2, s->b0, s->b1, ctx->p8 + s->h2);
        d->unk_10 = bca_interpolate_track(v, a2, s->b4, s->b5, ctx->p8 + s->h6);
        d->unk_14 = bca_interpolate_track(v, a2, s->b8, s->b9, ctx->p8 + s->h_a);
    }

    d->h1_a = bca_interpolate_angle(v, a2, s->b_c, s->b_d, ctx->pC + s->h_e) << 4;
    d->h1_c = bca_interpolate_angle(v, a2, s->b10, s->b11, ctx->pC + s->h12) << 4;
    d->h1_e = bca_interpolate_angle(v, a2, s->b14, s->b15, ctx->pC + s->h16) << 4;

    d->unk_20 = bca_interpolate_track(v, a2, s->b18, s->b19, ctx->p10 + s->h1_a);
    d->unk_24 = bca_interpolate_track(v, a2, s->b1_c, s->b1_d, ctx->p10 + s->h1_e);
    d->unk_28 = bca_interpolate_track(v, a2, s->b20, s->b21, ctx->p10 + s->h22);
}
