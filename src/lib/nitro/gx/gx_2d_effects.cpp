#include "nitro/gx/gx_2d.h"
#include "base_types.h"

#include "engine/math/matrix_2d.h"

#define BLDCNT_MODE_ALPHA      0x40
#define BLDCNT_MODE_WHITE      0x80
#define BLDCNT_MODE_BLACK      0xc0
#define BLDCNT_MODE_MASK       0xc0

typedef struct GXBGAffineRegs {
    volatile u32 word_pa_pb;
    volatile u32 word_pc_pd;
    volatile int x;
    volatile int y;
} GXBGAffineRegs;

void G2x_SetBGyAffine_(volatile unsigned short* p, Mat2x2* m, int a, int b, int c, int d)
{
    GXBGAffineRegs* affine_regs = (GXBGAffineRegs*)p;

    u16 coef_pa = (u16)(s16)(m->m00 >> 4);
    u16 coef_pb = (u16)(s16)(m->m01 >> 4);
    affine_regs->word_pa_pb = coef_pa | (coef_pb << 16);

    u16 coef_pc = (u16)(s16)(m->m10 >> 4);
    u16 coef_pd = (u16)(s16)(m->m11 >> 4);
    affine_regs->word_pc_pd = coef_pc | (coef_pd << 16);

    int delta_x = c - a;
    int delta_y = d - b;
    int x = m->m00 * delta_x + m->m01 * delta_y + (a << 12);
    int y = m->m10 * delta_x + m->m11 * delta_y + (b << 12);

    affine_regs->x = x >> 4;
    affine_regs->y = y >> 4;
}

void G2x_SetBlendAlpha_(
        volatile u16* reg, int first_target, int second_target, int first_alpha, int second_alpha
)
{
    *(volatile u32*)reg = ((first_target | BLDCNT_MODE_ALPHA) | (second_target << 8))
            | ((first_alpha | (second_alpha << 8)) << 16);
}

void G2x_SetBlendBrightness_(volatile unsigned short* p, int val, int amt)
{
    if (amt < 0) {
        p[0] = val | BLDCNT_MODE_BLACK;
        p[2] = -amt;
    } else {
        p[0] = val | BLDCNT_MODE_WHITE;
        p[2] = amt;
    }
}

void G2x_ChangeBlendBrightness_(volatile unsigned short* p, int amt)
{
    unsigned short h = p[0];
    if (amt < 0) {
        if ((h & BLDCNT_MODE_MASK) == BLDCNT_MODE_WHITE) {
            p[0] = (h & ~BLDCNT_MODE_MASK) | BLDCNT_MODE_BLACK;
        }
        p[2] = (short)(-amt);
    } else {
        if ((h & BLDCNT_MODE_MASK) == BLDCNT_MODE_BLACK) {
            p[0] = (h & ~BLDCNT_MODE_MASK) | BLDCNT_MODE_WHITE;
        }
        p[2] = (short)amt;
    }
}
