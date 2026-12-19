#include "game/game_common.h"
#include "engine/math/matrix_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "nitro/gx/gx_3d_immediate_commands.h"
#include "menu/doodle/doodle.h"
#include "nitro/fx/fx_matrix33.h"
#include "nitro/gx/gx_3d_immediate.h"

#define RIBBON_MIN_POINTS 2

void stroke_draw_ribbon(int count, VecFx32 *points, int half_width, int last_fraction) {
    int width;
    int neg_width;
    u32 upper_xy;
    u32 lower_xy;
    int i;
    int heading;
    VecFx32 *point;
    int prev_heading;
    VecFx32 *prev;
    int remaining_fraction;
    VecFx32 end_point;
    Matrix3x3 mtx;
    VecFx32 *pos;

    width = (s16)half_width;
    neg_width = -width;
    upper_xy = GX_FX16PAIR(0, width);
    lower_xy = GX_FX16PAIR(0, neg_width);
    heading = 0;

    if (count < RIBBON_MIN_POINTS) {
        if (count == 1) {
            int neg_half;
            G3_Begin(GX_BEGIN_QUAD_STRIP);
            G3_PushMtx();
            neg_half = (s16)neg_width;
            G3_Translate(points->x, points->y, points->z);
            REG_VTX_16 = upper_xy | (u16)neg_half;
            REG_VTX_16 = 0;
            REG_VTX_XY = GX_FX16PAIR(neg_half, neg_half);
            REG_VTX_16 = (u16)width | upper_xy;
            REG_VTX_16 = 0;
            REG_VTX_XY = GX_FX16PAIR(width, neg_half);
            G3_PopMtx(1);
            G3_End();
            return;
        }
    }

    G3_Begin(GX_BEGIN_QUAD_STRIP);
    i = 0;
    if (count > 0) {
        remaining_fraction = FX32_ONE - last_fraction;
        point = points;
        prev = points;
        do {
            prev_heading = heading;
            G3_PushMtx();
            pos = point;
            if (i < count - 1) {
                int nx = points[i + 1].x;
                int ny = points[i + 1].y;
                heading = FX_Atan2(ny - prev->y, nx - prev->x);
                if (i == 0) {
                    prev_heading = heading;
                }
            } else if (last_fraction != FX32_ONE) {
                int vx = point->x;
                int before_index = i - 1;
                VecFx32 *before = &points[before_index];
                int px = before->x;
                if (last_fraction < FX32_ONE) {
                    if (last_fraction <= 0) {
                        vx = px;
                    } else {
                        vx = (int)(((s64)remaining_fraction * px + (s64)last_fraction * vx) >> 12);
                    }
                }
                end_point.x = vx;
                {
                    int vy = point->y;
                    int py = before->y;
                    if (last_fraction < FX32_ONE) {
                        if (last_fraction <= 0) {
                            vy = py;
                        } else {
                            vy = (int)(((s64)remaining_fraction * py + (s64)last_fraction * vy) >> 12);
                        }
                    }
                    end_point.y = vy;
                }
                {
                    int qz = before->z;
                    int vz = point->z;
                    if (last_fraction < FX32_ONE) {
                        if (last_fraction <= 0) {
                            vz = qz;
                        } else {
                            vz = (int)(((s64)remaining_fraction * qz + (s64)last_fraction * vz) >> 12);
                        }
                    }
                    end_point.z = vz;
                }
                pos = &end_point;
            }
            {
                s16 half_turn = (s16)(heading - prev_heading) / 2;
                int angle_index = (unsigned short)((s16)prev_heading + half_turn) >> 4;
                MTX_RotZ33_(&mtx, FX_SinIdx(angle_index), FX_CosIdx(angle_index));
                G3_MultTransMtx33(&mtx.m[0][0], (int *)pos);
            }
            prev++;
            i++;
            REG_VTX_16 = upper_xy;
            point++;
            REG_VTX_16 = 0;
            REG_VTX_XY = lower_xy;
            G3_PopMtx(1);
        } while (i < count);
    }
    G3_End();
}
