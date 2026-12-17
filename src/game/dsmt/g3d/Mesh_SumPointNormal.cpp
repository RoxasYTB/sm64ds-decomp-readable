//cpp

extern "C" {
typedef short s16;

/* Sums into `sum` the face normals (two per cell) of the cells around grid
 * point (x, y); which triangles touch it depends on the row's parity. */
void Mesh_SumPointNormal(s16 *sum, s16 *faceNormals, int cellColumns, int cellRows, int x, int y) {
    int evenRow = (y & 1) == 0;
    int pointIndex = y * cellColumns + x;
    s16(*faceTable)[3] = (s16(*)[3])faceNormals;
    s16 *ownFaces = faceTable[2 * pointIndex];
    s16(*facesHere)[3] = (s16(*)[3])ownFaces;

    sum[2] = 0;
    sum[1] = sum[2];
    sum[0] = sum[1];

    if (x > 0) {
        if (y > 0) {
            s16 *upLeftFaces = facesHere[(-1 - cellColumns) * 2];
            if (evenRow) {
                sum[0] += upLeftFaces[0] + upLeftFaces[3];
                sum[1] += upLeftFaces[1] + upLeftFaces[4];
                sum[2] += upLeftFaces[2] + upLeftFaces[5];
            } else {
                sum[0] += upLeftFaces[3];
                sum[1] += upLeftFaces[4];
                sum[2] += upLeftFaces[5];
            }
        }
        if (y < cellRows) {
            s16 *leftFaces = facesHere[-2];
            if (evenRow) {
                sum[0] += leftFaces[0] + leftFaces[3];
                sum[1] += leftFaces[1] + leftFaces[4];
                sum[2] += leftFaces[2] + leftFaces[5];
            } else {
                sum[0] += leftFaces[3];
                sum[1] += leftFaces[4];
                sum[2] += leftFaces[5];
            }
        }
    }

    if (x < cellColumns) {
        if (y > 0) {
            s16 *upFaces = facesHere[(0 - cellColumns) * 2];
            if (!evenRow) {
                sum[0] += upFaces[3] + upFaces[0];
                sum[1] += upFaces[4] + upFaces[1];
                sum[2] += upFaces[5] + upFaces[2];
            } else {
                sum[0] += upFaces[0];
                sum[1] += upFaces[1];
                sum[2] += upFaces[2];
            }
        }
        if (y < cellRows) {
            if (!evenRow) {
                sum[0] += ownFaces[3] + ownFaces[0];
                sum[1] += ownFaces[4] + ownFaces[1];
                sum[2] += ownFaces[5] + ownFaces[2];
            } else {
                sum[0] += ownFaces[0];
                sum[1] += ownFaces[1];
                sum[2] += ownFaces[2];
            }
        }
    }
}
}
