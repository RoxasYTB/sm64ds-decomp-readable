//cpp
#include "common.h"
#include "math/Matrix.h"
#include "nitro/fx/fx_trig.h"
#include "nitro/gx/g3imm_cmd.h"

/* The VTX_XY geometry port: registers.h names the other vertex ports but not
 * this one, and g3imm_cmd.h has no G3_VtxXY. */
#define REG_VTX_XY (*(volatile u32 *)0x04000494)

extern "C" {
extern void MTX_RotZ33_(Matrix3x3 *matrix, int sine, int cosine);
extern void G3_MultTransMtx33(int *mtx, int *trans);

/* Draws a ribbon `halfWidth` units either side of the point path `points` as one
 * quad strip: at each point it pushes a matrix, turns to the mean of the
 * incoming and outgoing headings and translates there, then emits the pair
 * (0, halfWidth) and (0, -halfWidth). The last point is placed lastFraction
 * of the way from the point before it, 1.0 being the point itself. A one-point path
 * draws a single square at that point. */
void Stroke_DrawRibbon(int count, VecFx32 *points, int halfWidth, int lastFraction) {
    int width;
    int negWidth;
    u32 upperXY;
    u32 lowerXY;
    int i;
    int heading;
    VecFx32 *point;
    int prevHeading;
    VecFx32 *prev;
    int remainingFraction;
    VecFx32 endPoint;
    Matrix3x3 mtx;
    VecFx32 *pos;

    width = (s16)halfWidth;
    negWidth = -width;
    upperXY = GX_FX16PAIR(0, width);
    lowerXY = GX_FX16PAIR(0, negWidth);
    heading = 0;

    if (count < 2) {
        if (count == 1) {
            int negHalf;
            G3_Begin(GX_BEGIN_QUAD_STRIP);
            G3_PushMtx();
            negHalf = (s16)negWidth;
            G3_Translate(points->x, points->y, points->z);
            REG_VTX_16 = upperXY | (u16)negHalf;
            REG_VTX_16 = 0;
            REG_VTX_XY = GX_FX16PAIR(negHalf, negHalf);
            REG_VTX_16 = (u16)width | upperXY;
            REG_VTX_16 = 0;
            REG_VTX_XY = GX_FX16PAIR(width, negHalf);
            G3_PopMtx(1);
            G3_End();
            return;
        }
    }

    G3_Begin(GX_BEGIN_QUAD_STRIP);
    i = 0;
    if (count > 0) {
        remainingFraction = FX32_ONE - lastFraction;
        point = points;
        prev = points;
        do {
            prevHeading = heading;
            G3_PushMtx();
            pos = point;
            if (i < count - 1) {
                int nx = points[i + 1].x;
                int ny = points[i + 1].y;
                heading = FX_Atan2(ny - prev->y, nx - prev->x);
                if (i == 0) {
                    prevHeading = heading;
                }
            } else if (lastFraction != FX32_ONE) {
                int vx = point->x;
                int beforeIndex = i - 1;
                VecFx32 *before = &points[beforeIndex];
                int px = before->x;
                if (lastFraction < FX32_ONE) {
                    if (lastFraction <= 0) {
                        vx = px;
                    } else {
                        vx = (int)(((s64)remainingFraction * px + (s64)lastFraction * vx) >> 12);
                    }
                }
                endPoint.x = vx;
                {
                    int vy = point->y;
                    int py = before->y;
                    if (lastFraction < FX32_ONE) {
                        if (lastFraction <= 0) {
                            vy = py;
                        } else {
                            vy = (int)(((s64)remainingFraction * py + (s64)lastFraction * vy) >> 12);
                        }
                    }
                    endPoint.y = vy;
                }
                {
                    int qz = before->z;
                    int vz = point->z;
                    if (lastFraction < FX32_ONE) {
                        if (lastFraction <= 0) {
                            vz = qz;
                        } else {
                            vz = (int)(((s64)remainingFraction * qz + (s64)lastFraction * vz) >> 12);
                        }
                    }
                    endPoint.z = vz;
                }
                pos = &endPoint;
            }
            {
                s16 halfTurn = (s16)(heading - prevHeading) / 2;
                int angleIndex = (unsigned short)((s16)prevHeading + halfTurn) >> 4;
                MTX_RotZ33_(&mtx, FX_SinIdx(angleIndex), FX_CosIdx(angleIndex));
                G3_MultTransMtx33(&mtx.m[0][0], (int *)pos);
            }
            prev++;
            i++;
            REG_VTX_16 = upperXY;
            point++;
            REG_VTX_16 = 0;
            REG_VTX_XY = lowerXY;
            G3_PopMtx(1);
        } while (i < count);
    }
    G3_End();
}
}
