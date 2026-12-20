#include "base_types.h"
#include "game/game_common.h"
#include "engine/math/matrix_types.h"
#include "nitro/fx/fx_matrix43.h"
#include "nitro/fx/fx_coprocessor.h"
#include "engine/math/unit_scales.h"
#include "nitro/fx/fx_types.h"
#include "nitro/mi/mi_memory_ops.h"

int MTX_Inverse43(const MtxFx43* source, MtxFx43* dst)
{
    MtxFx43 buf;
    MtxFx43* output;
    int cursor, follow, r;
    int det;
    int recip;

    output = (source == dst) ? &buf : dst;

    cursor = (int)(((s64)source->m[1][1] * source->m[2][2] - (s64)source->m[1][2] * source->m[2][1] + FX32_CONST(0.5)) >> 12);
    follow = (int)(((s64)source->m[1][0] * source->m[2][2] - (s64)source->m[1][2] * source->m[2][0] + FX32_CONST(0.5)) >> 12);
    r = (int)(((s64)source->m[1][0] * source->m[2][1] - (s64)source->m[1][1] * source->m[2][0] + FX32_CONST(0.5)) >> 12);

    det = (int)(((s64)source->m[0][0] * cursor - (s64)source->m[0][1] * follow + (s64)source->m[0][2] * r + FX32_CONST(0.5))
                >> 12);
    if (det == 0) {
        return -1;
    }

    FX_InvAsync(det);

    {
        int x_end = (int)(((s64)source->m[0][1] * source->m[2][2] - (s64)source->m[2][1] * source->m[0][2]) >> 12);
        int x2 = (int)(((s64)source->m[0][1] * source->m[1][2] - (s64)source->m[1][1] * source->m[0][2]) >> 12);
        int x3 = (int)(((s64)source->m[0][0] * source->m[2][2] - (s64)source->m[2][0] * source->m[0][2]) >> 12);
        int x4 = (int)(((s64)source->m[0][0] * source->m[1][2] - (s64)source->m[1][0] * source->m[0][2]) >> 12);

        recip = FX_GetDivResult();

        output->m[0][0] = (int)(((s64)recip * cursor) >> 12);
        output->m[0][1] = -(int)(((s64)recip * x_end) >> 12);
        output->m[0][2] = (int)(((s64)recip * x2) >> 12);
        output->m[1][0] = -(int)(((s64)recip * follow) >> 12);
        output->m[1][1] = (int)(((s64)recip * x3) >> 12);
        output->m[1][2] = -(int)(((s64)recip * x4) >> 12);
        output->m[2][0] = (int)(((s64)recip * r) >> 12);
    }

    {
        int x5 = (int)(((s64)source->m[0][0] * source->m[2][1] - (s64)source->m[2][0] * source->m[0][1]) >> 12);
        output->m[2][1] = -(int)(((s64)recip * x5) >> 12);
    }
    {
        int x6 = (int)(((s64)source->m[0][0] * source->m[1][1] - (s64)source->m[1][0] * source->m[0][1]) >> 12);
        output->m[2][2] = (int)(((s64)recip * x6) >> 12);
    }

    output->m[3][0] = -(int)((((s64)output->m[0][0] * source->m[3][0]) + ((s64)output->m[1][0] * source->m[3][1])
                           + ((s64)output->m[2][0] * source->m[3][2]))
                          >> FX32_SHIFT);
    output->m[3][1] = -(int)((((s64)output->m[0][1] * source->m[3][0]) + ((s64)output->m[1][1] * source->m[3][1])
                           + ((s64)output->m[2][1] * source->m[3][2]))
                          >> FX32_SHIFT);
    output->m[3][2] = -(int)((((s64)output->m[0][2] * source->m[3][0]) + ((s64)output->m[1][2] * source->m[3][1])
                           + ((s64)output->m[2][2] * source->m[3][2]))
                          >> FX32_SHIFT);

    if (output == &buf) {
        MI_Copy48B(&buf, dst);
    }

    return 0;
}

typedef long long s64;

void MTX_Concat43(const Mat4x3* mat_a, const Mat4x3* mat_b, Mat4x3* dst)
{
    Mat4x3 product;
    int row_x, row_y, row_z;
    int col_x, col_y, col_z;
    Mat4x3* dst_mat = dst;

    if (dst == mat_b)
        dst_mat = &product;

    row_x = mat_a->r.m[0][0];
    row_y = mat_a->r.m[0][1];
    row_z = mat_a->r.m[0][2];
    dst_mat->r.m[0][0]
            = (((s64)row_x * mat_b->r.m[0][0] + (s64)row_y * mat_b->r.m[1][0] + (s64)row_z * mat_b->r.m[2][0])
               >> 12);
    dst_mat->r.m[0][1]
            = (((s64)row_x * mat_b->r.m[0][1] + (s64)row_y * mat_b->r.m[1][1] + (s64)row_z * mat_b->r.m[2][1])
               >> 12);
    col_x = mat_b->r.m[0][2];
    col_y = mat_b->r.m[1][2];
    col_z = mat_b->r.m[2][2];
    dst_mat->r.m[0][2] = (((s64)row_x * col_x + (s64)row_y * col_y + (s64)row_z * col_z) >> 12);

    row_x = mat_a->r.m[1][0];
    row_y = mat_a->r.m[1][1];
    row_z = mat_a->r.m[1][2];
    dst_mat->r.m[1][2] = (((s64)row_x * col_x + (s64)row_y * col_y + (s64)row_z * col_z) >> 12);
    dst_mat->r.m[1][1]
            = (((s64)row_x * mat_b->r.m[0][1] + (s64)row_y * mat_b->r.m[1][1] + (s64)row_z * mat_b->r.m[2][1])
               >> 12);
    col_x = mat_b->r.m[0][0];
    col_y = mat_b->r.m[1][0];
    col_z = mat_b->r.m[2][0];
    dst_mat->r.m[1][0] = (((s64)row_x * col_x + (s64)row_y * col_y + (s64)row_z * col_z) >> 12);

    row_x = mat_a->r.m[2][0];
    row_y = mat_a->r.m[2][1];
    row_z = mat_a->r.m[2][2];
    dst_mat->r.m[2][0] = (((s64)row_x * col_x + (s64)row_y * col_y + (s64)row_z * col_z) >> 12);
    dst_mat->r.m[2][1]
            = (((s64)row_x * mat_b->r.m[0][1] + (s64)row_y * mat_b->r.m[1][1] + (s64)row_z * mat_b->r.m[2][1])
               >> 12);
    col_x = mat_b->r.m[0][2];
    col_y = mat_b->r.m[1][2];
    col_z = mat_b->r.m[2][2];
    dst_mat->r.m[2][2] = (((s64)row_x * col_x + (s64)row_y * col_y + (s64)row_z * col_z) >> 12);

    row_x = mat_a->t.x;
    row_y = mat_a->t.y;
    row_z = mat_a->t.z;
    dst_mat->t.z = ((s64)mat_b->t.z + (((s64)row_x * col_x + (s64)row_y * col_y + (s64)row_z * col_z) >> 12));
    dst_mat->t.y
            = ((s64)mat_b->t.y
               + (((s64)row_x * mat_b->r.m[0][1] + (s64)row_y * mat_b->r.m[1][1]
                   + (s64)row_z * mat_b->r.m[2][1])
                  >> 12));
    dst_mat->t.x
            = ((s64)mat_b->t.x
               + (((s64)row_x * mat_b->r.m[0][0] + (s64)row_y * mat_b->r.m[1][0]
                   + (s64)row_z * mat_b->r.m[2][0])
                  >> 12));

    if (dst_mat == &product) {
        *dst = product;
    }
}

void MTX_MultVec43(const VecFx32* vec, const MtxFx43* m, VecFx32* dst)
{
    fx32 x = vec->x;
    fx32 y = vec->y;
    fx32 z = vec->z;

    dst->x = (fx32)(((fx64)x * m->m[0][0] + (fx64)y * m->m[1][0] + (fx64)z * m->m[2][0]) >> FX32_SHIFT);
    dst->x += m->m[3][0];
    dst->y = (fx32)(((fx64)x * m->m[0][1] + (fx64)y * m->m[1][1] + (fx64)z * m->m[2][1]) >> FX32_SHIFT);
    dst->y += m->m[3][1];
    dst->z = (fx32)(((fx64)x * m->m[0][2] + (fx64)y * m->m[1][2] + (fx64)z * m->m[2][2]) >> FX32_SHIFT);
    dst->z += m->m[3][2];
}

asm void MTX_Identity43_(Mat4x3 *m)
{
    mov r2, #0x1000
    mov r3, #0
    stmia r0!, {r2, r3}
    mov r1, #0
    stmia r0!, {r1, r3}
    stmia r0!, {r2, r3}
    stmia r0!, {r1, r3}
    stmia r0!, {r2, r3}
    stmia r0!, {r1, r3}
    bx lr
}

#pragma thumb on
asm void MTX_Scale43_(Mat4x3 *m, int sx, int sy, int sz) {
    stmia r0!, {r1}
    mov r1, #0
    str r3, [r0, #0x1c]
    mov r3, #0
    stmia r0!, {r1, r3}
    stmia r0!, {r1, r2, r3}
    mov r2, #0
    stmia r0!, {r1, r3}
    add r0, #4
    stmia r0!, {r1, r2, r3}
    bx lr
}

union Mat4x3;

asm void MTX_RotX43_(union Mat4x3 *m, int s, int c) {
    str r1, [r0, #0x14]
    neg r1, r1
    str r1, [r0, #0x1c]
    mov r1, #1
    lsl r1, r1, #12
    stmia r0!, {r1}
    mov r3, #0
    mov r1, #0
    stmia r0!, {r1, r3}
    stmia r0!, {r1, r2}
    str r1, [r0, #4]
    add r0, #0xc
    stmia r0!, {r2, r3}
    stmia r0!, {r1, r3}
    bx lr
}

union Mat4x3;

asm void MTX_RotY43_(union Mat4x3 *m, int s, int c) {
    str r1, [r0, #0x18]
    mov r3, #0
    stmia r0!, {r2, r3}
    neg r1, r1
    stmia r0!, {r1, r3}
    mov r1, #1
    lsl r1, r1, #12
    stmia r0!, {r1, r3}
    add r0, #4
    mov r1, #0
    stmia r0!, {r1, r2, r3}
    stmia r0!, {r1, r3}
    bx lr
}

union Mat4x3;

asm void MTX_RotZ43_(union Mat4x3 *m, int s, int c) {
    stmia r0!, {r2}
    mov r3, #0
    stmia r0!, {r1, r3}
    neg r1, r1
    stmia r0!, {r1, r2, r3}
    mov r1, #0
    mov r2, #0
    mov r3, #1
    lsl r3, r3, #12
    stmia r0!, {r1, r2, r3}
    mov r3, #0
    stmia r0!, {r1, r2, r3}
    bx lr
}
