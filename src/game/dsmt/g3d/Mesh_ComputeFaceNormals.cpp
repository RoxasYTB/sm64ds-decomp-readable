//cpp
#include "Ov007Mesh.h"
#include "common.h"
#include "Ov007Fixed.h"
#include "nitro/fx/fx.h"

extern "C" {
extern void Math_NormalizeVectors16(Vector3_16 *vectors, int count, int clamp);

/* Fixed-point rounding after the cross-product multiplies. */
static inline s16 Fx12Round(int x) {
    return (s16)((x + FX_ROUND_HALF) >> 12);
}

/* Kept as an inline helper: spelling the same z differences as plain subtraction
 * is size-exact but moves 13 words. */
static inline int ZDiff(int a, int b) {
    return a - b;
}

/* Computes the two triangle normals of each cell of the height grid, the
 * diagonal alternating with the row. The two pragmas are needed to match:
 * without them the compiler reorders the loop. */
#pragma opt_strength_reduction off
#pragma opt_loop_invariants off

void Mesh_ComputeFaceNormals(Vector3_16 *out, int cellColumns, int cellRows, const VecFx32 *points, s16 cellWidth,
                         s16 cellHeight) {
    Vector3_16 *normal;
    int column;
    int row;
    int orientation;
    int pointStride;
    int rowStart;
    int negWidth;
    int negHeight;
    int negWidthHeight;
    int width;
    int height;
    int widthHeight;
    const VecFx32 *curRow;
    const VecFx32 *nextRow;
    const VecFx32 *currRight;
    const VecFx32 *nextRight;

    pointStride = cellColumns + 1;
    orientation = 1;
    normal = out;
    row = 0;
    if (cellRows > 0) {
        width = cellWidth;
        height = cellHeight;
        rowStart = 0;
        negWidth = -width;
        negHeight = -height;
        negWidthHeight = negWidth * negHeight;
        int halfNegWidth = negWidth / 2;
        int halfWidth = width / 2;
        widthHeight = width * height;
        do {
            curRow = points + rowStart;
            nextRow = points + (rowStart + pointStride);
            column = 0;
            if (cellColumns > 0) {
                do {
                    currRight = curRow + 1;
                    nextRight = nextRow + 1;
                    if (orientation == 1) {
                        int zEast = currRight->z;
                        int firstCross = negWidth * ZDiff(nextRow->z, zEast);
                        int firstRise = ZDiff(curRow->z, zEast);
                        normal[0].x = Fx12Round(-firstRise * negHeight);
                        normal[0].y = Fx12Round((firstRise * halfNegWidth) - firstCross);
                        normal[0].z = Fx12Round(negWidthHeight - halfNegWidth);
                        int zSouth = nextRow->z;
                        int secondCross = width * ZDiff(currRight->z, zSouth);
                        int secondRise = ZDiff(nextRight->z, zSouth);
                        normal[1].x = Fx12Round(-secondRise * height);
                        normal[1].y = Fx12Round((secondRise * halfWidth) - secondCross);
                        normal[1].z = Fx12Round(widthHeight - halfWidth);
                    } else {
                        int zSouth = nextRow->z;
                        int firstCross = width * ZDiff(curRow->z, zSouth);
                        int firstRise = ZDiff(nextRight->z, zSouth);
                        normal[0].x = Fx12Round(-firstRise * height);
                        normal[0].y = Fx12Round((firstRise * halfWidth) - firstCross);
                        normal[0].z = Fx12Round(widthHeight - halfWidth);
                        int zEast = currRight->z;
                        int secondCross = negWidth * ZDiff(nextRight->z, zEast);
                        int secondRise = ZDiff(curRow->z, zEast);
                        normal[1].x = Fx12Round(-secondRise * negHeight);
                        normal[1].y = Fx12Round((secondRise * halfNegWidth) - secondCross);
                        normal[1].z = Fx12Round(negWidthHeight - halfNegWidth);
                    }
                    nextRow = nextRight;
                    curRow = currRight;
                    normal += NORMALS_PER_CELL;
                    column = column + 1;
                } while (column < cellColumns);
            }
            orientation = -orientation;
            rowStart = rowStart + pointStride;
            row = row + 1;
        } while (row < cellRows);
    }
    Math_NormalizeVectors16(out, cellColumns * cellRows * 2, 0);
}
}
