//cpp
#include "Ov007Fixed.h"
#include "common.h"
#include "nitro/fx/fx.h"
#include "nitro/gx/g3imm_cmd.h"

#define SEND_VTX(point) G3_Vtx((s16)((point)->x >> shift), (s16)((point)->y >> shift), (s16)((point)->z >> shift))
#define SEND_NRM(normal) G3_Normal((normal)->x, (normal)->y, (normal)->z)
#define SEND_TEX(s, t) G3_TexCoord((s), (t))

/* Texture-mapped triangle-strip emitter for the menu's backdrop mesh: one
 * strip per grid row, alternating direction each row. The per-column texcoord
 * offsets texOffsetS/T are refreshed from the next row's normals as the row is walked,
 * so each vertex is emitted with its own row's perturbation. Sibling of
 * Mesh_EmitFlat (the untextured emitter). */
void Mesh_EmitSmooth(VecFx32 *points, Vector3_16 *normals, s32 *texOffsetS, s32 *texOffsetT,
                     s32 cellColumns, s32 cellRows, s32 texS, s32 texT, s32 texStepS, s32 texStepT,
                     s32 texScaleS, s32 texScaleT, s32 shift) {
    s32 row;
    s32 direction;
    s32 pointsPerRow;
    s32 rowTexT;
    s32 topTexS;
    s32 bottomTexS;
    s32 rowStart;
    s32 halfStepS;
    s64 texScaleS64;
    s64 texScaleT64;
    s32 rowBytes;
    s32 pointOffset;
    Vector3_16 *bottomNormal;
    s64 normalX;
    s64 normalY;
    s32 rounding;
    s32 normalRowBytes;
    s32 column;
    Vector3_16 *normal;

    pointsPerRow = cellColumns + 1;
    column = 0;
    rowTexT = texT;
    direction = 1;
    if (pointsPerRow > 0) {
        normal = normals;
        do {
            texOffsetS[column] = FX_MUL(normal->x, texScaleS);
            texOffsetT[column] = FX_MUL(normal->y, texScaleT);
            column++;
            normal++;
        } while (column < pointsPerRow);
    }
    row = 0;
    if (cellRows > 0) {
        normalRowBytes = pointsPerRow * sizeof(Vector3_16);
        rowStart = row;
        halfStepS = texStepS / 2;
        texScaleS64 = texScaleS;
        texScaleT64 = texScaleT;
        rowBytes = pointsPerRow * sizeof(VecFx32);
        do {
            s32 stripIndex;
            s32 topOffsetS;
            s32 bottomOffsetS;
            topOffsetS = (direction == 1) ? 0 : halfStepS;
            topTexS = texS + topOffsetS;
            bottomOffsetS = (direction == 1) ? halfStepS : 0;
            bottomTexS = texS + bottomOffsetS;
            G3_Begin(GX_BEGIN_TRIANGLE_STRIP);
            for (stripIndex = 0; stripIndex < pointsPerRow; stripIndex++) {
                s32 stripColumn;
                s32 pointIndex;
                VecFx32 *top;
                Vector3_16 *topNormal;
                VecFx32 *bottom;
                s32 topTexT;
                s32 bottomTexT;
                stripColumn = (direction == 1) ? stripIndex : (pointsPerRow - 1) - stripIndex;
                pointIndex = stripColumn + rowStart;
                pointOffset = pointIndex * sizeof(VecFx32);
                top = (VecFx32 *)((u8 *)points + pointOffset);
                topNormal = (Vector3_16 *)((u8 *)normals + pointIndex * sizeof(Vector3_16));
                bottomNormal = (Vector3_16 *)((u8 *)topNormal + normalRowBytes);
                topTexT = texOffsetT[stripColumn];
                SEND_TEX(topTexS + (texOffsetS[stripColumn] + texStepS * stripColumn), topTexT + rowTexT);
                SEND_NRM(topNormal);
                SEND_VTX(top);
                rounding = FX_ROUND_HALF;
                normalX = bottomNormal->x;
                texOffsetS[stripColumn] = (s32)((normalX * texScaleS64 + rounding) >> 12);
                normalY = bottomNormal->y;
                texOffsetT[stripColumn] = (s32)((normalY * texScaleT64 + rounding) >> 12);
                bottomTexT = texOffsetT[stripColumn];
                SEND_TEX(bottomTexS + (texOffsetS[stripColumn] + texStepS * stripColumn), texStepT + (bottomTexT + rowTexT));
                SEND_NRM(bottomNormal);
                bottom = (VecFx32 *)(rowBytes + (s32)top);
                SEND_VTX(bottom);
            }
            G3_End();
            rowTexT += texStepT;
            direction = -direction;
            rowStart += pointsPerRow;
            row++;
        } while (row < cellRows);
    }
}
