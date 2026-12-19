//cpp
#include "Ov007Mesh.h"
#include "types.h"
#include "common.h"
#include "nitro/gx/g3imm_cmd.h"

#define SEND_VTX(p) G3_Vtx(((p)->x >> shift), ((p)->y >> shift), ((p)->z >> shift))
#define SEND_NRM(q) G3_Normal((q)->x, (q)->y, (q)->z)

/* Flat-shaded mesh emitter: two triangles per cell, each with its own face
 * normal, the diagonal alternating with the row. Sibling of Mesh_EmitSmooth. */
void Mesh_EmitFlat(VecFx32 *points, Vector3_16 *faceNormals, s32 cellColumns, s32 cellRows, s32 shift) {
    s32 column, row;
    s32 direction;
    s32 pointsPerRow;
    s32 rowStart;
    Vector3_16 *normal;
    Vector3_16 *secondNormal;
    VecFx32 *topLeft, *bottomLeft, *topRight, *bottomRight;

    G3_Begin(GX_BEGIN_TRIANGLES);
    pointsPerRow = cellColumns + 1;
    direction = 1;
    for (row = 0; row < cellRows; row++) {
        rowStart = row * pointsPerRow;
        normal = faceNormals + row * cellColumns * 2;
        for (column = 0; column < cellColumns; column++) {
            topLeft = points + (rowStart + column);
            bottomLeft = topLeft + pointsPerRow;
            topRight = topLeft + 1;
            bottomRight = bottomLeft + 1;
            secondNormal = normal + 1;
            if (direction == 1) {
                SEND_NRM(normal);
                SEND_VTX(topRight);
                SEND_VTX(topLeft);
                SEND_VTX(bottomLeft);
                SEND_NRM(secondNormal);
                SEND_VTX(bottomLeft);
                SEND_VTX(bottomRight);
                SEND_VTX(topRight);
            } else if (direction == -1) {
                SEND_NRM(normal);
                SEND_VTX(bottomLeft);
                SEND_VTX(bottomRight);
                SEND_VTX(topLeft);
                SEND_NRM(secondNormal);
                SEND_VTX(topRight);
                SEND_VTX(topLeft);
                SEND_VTX(bottomRight);
            }
            normal += NORMALS_PER_CELL;
        }
        direction = -direction;
    }
    G3_End();
}
