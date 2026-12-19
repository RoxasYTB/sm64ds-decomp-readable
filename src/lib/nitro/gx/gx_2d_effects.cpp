#include "nitro/gx/gx_2d.h"
#include "base_types.h"

#include "engine/math/matrix_2d.h"

#define BLDCNT_MODE_ALPHA      0x40
#define BLDCNT_MODE_WHITE      0x80
#define BLDCNT_MODE_BLACK      0xc0
#define BLDCNT_MODE_MASK       0xc0

typedef struct GXBGAffineRegs {
    volatile u32 pa_pb;
    volatile u32 pc_pd;
    volatile int x;
    volatile int y;
} GXBGAffineRegs;

void G2x_SetBGyAffine_(volatile unsigned short *p, Matrix2x2 *m, int a, int b, int c, int d) {
    GXBGAffineRegs *regs = (GXBGAffineRegs *)p;

    u16 pa = (u16)(s16)(m->m00 >> 4);
    u16 pb = (u16)(s16)(m->m01 >> 4);
    regs->pa_pb = pa | (pb << 16);

    u16 pc = (u16)(s16)(m->m10 >> 4);
    u16 pd = (u16)(s16)(m->m11 >> 4);
    regs->pc_pd = pc | (pd << 16);

    int dx = c - a;
    int dy = d - b;
    int x = m->m00 * dx + m->m01 * dy + (a << 12);
    int y = m->m10 * dx + m->m11 * dy + (b << 12);

    regs->x = x >> 4;
    regs->y = y >> 4;
}

void G2x_SetBlendAlpha_(volatile u16 *reg, int firstTarget, int secondTarget, int firstAlpha,
                        int secondAlpha) {
    *(volatile u32 *)reg =
        ((firstTarget | BLDCNT_MODE_ALPHA) | (secondTarget << 8)) |
        ((firstAlpha | (secondAlpha << 8)) << 16);
}

void G2x_SetBlendBrightness_(volatile unsigned short *p, int val, int amt) {
    if (amt < 0) {
        p[0] = val | BLDCNT_MODE_BLACK;
        p[2] = -amt;
    } else {
        p[0] = val | BLDCNT_MODE_WHITE;
        p[2] = amt;
    }
}

void G2x_ChangeBlendBrightness_(volatile unsigned short *p, int amt) {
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
