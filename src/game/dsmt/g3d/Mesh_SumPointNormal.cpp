//cpp

#include "Ov007Mesh.h"
extern "C" {
typedef short s16;

#define FACE_B_Y 4         /* in a cell's six s16, the second triangle's y and z */
#define FACE_B_Z 5

/* Sums into `sum` the face normals (two per cell) of the cells around grid
 * point (x, y); which triangles touch it depends on the row's parity. */
void Mesh_SumPointNormal(s16 *sum, s16 *faceNormals, int cellColumns, int cellRows, int x, int y) {
    int evenRow = (y & 1) == 0;
    int pointIndex = y * cellColumns + x;
    s16(*faceTable)[3] = (s16(*)[3])faceNormals;
    s16 *ownFaces = faceTable[NORMALS_PER_CELL * pointIndex];
    s16(*facesHere)[3] = (s16(*)[3])ownFaces;

    sum[2] = 0;
    sum[1] = sum[2];
    sum[0] = sum[1];

    if (x > 0) {
        if (y > 0) {
            s16 *upLeftFaces = facesHere[(-1 - cellColumns) * 2];
            if (evenRow) {
                sum[0] += upLeftFaces[0] + upLeftFaces[3];
                sum[1] += upLeftFaces[1] + upLeftFaces[FACE_B_Y];
                sum[2] += upLeftFaces[2] + upLeftFaces[FACE_B_Z];
            } else {
                sum[0] += upLeftFaces[3];
                sum[1] += upLeftFaces[FACE_B_Y];
                sum[2] += upLeftFaces[FACE_B_Z];
            }
        }
        if (y < cellRows) {
            s16 *leftFaces = facesHere[-NORMALS_PER_CELL];
            if (evenRow) {
                sum[0] += leftFaces[0] + leftFaces[3];
                sum[1] += leftFaces[1] + leftFaces[FACE_B_Y];
                sum[2] += leftFaces[2] + leftFaces[FACE_B_Z];
            } else {
                sum[0] += leftFaces[3];
                sum[1] += leftFaces[FACE_B_Y];
                sum[2] += leftFaces[FACE_B_Z];
            }
        }
    }

    if (x < cellColumns) {
        if (y > 0) {
            s16 *upFaces = facesHere[(0 - cellColumns) * 2];
            if (!evenRow) {
                sum[0] += upFaces[3] + upFaces[0];
                sum[1] += upFaces[FACE_B_Y] + upFaces[1];
                sum[2] += upFaces[FACE_B_Z] + upFaces[2];
            } else {
                sum[0] += upFaces[0];
                sum[1] += upFaces[1];
                sum[2] += upFaces[2];
            }
        }
        if (y < cellRows) {
            if (!evenRow) {
                sum[0] += ownFaces[3] + ownFaces[0];
                sum[1] += ownFaces[FACE_B_Y] + ownFaces[1];
                sum[2] += ownFaces[FACE_B_Z] + ownFaces[2];
            } else {
                sum[0] += ownFaces[0];
                sum[1] += ownFaces[1];
                sum[2] += ownFaces[2];
            }
        }
    }
}
}
