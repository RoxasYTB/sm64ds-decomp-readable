#include "Ov007StrokePath.h"

extern void StrokePath_UpdateSegment(Ov007StrokePath *path, int n);

void StrokePath_RemovePoint(Ov007StrokePath *path, int idx) {
    int *lengths;
    int *xs;
    int *ys;
    unsigned short *angles;
    int i;

    if (path->pointCount == 0)
        return;
    if (idx >= path->pointCount)
        return;
    path->pointCount--;
    if (idx == path->pointCount)
        return;

    i = (int)idx;
    while (i < path->pointCount) {
        switch (path->representation) {
        case OV007_PATH_PLANAR:
            xs = path->xCoords;
            xs[i] = xs[i + 1];
            ys = path->yCoords;
            ys[i] = ys[i + 1];
            angles = path->segmentAngles;
            angles[i] = angles[i + 1];
            break;
        case 1:
            ((Vector3 *)path->pointStorage)[i] = ((Vector3 *)path->pointStorage)[i + 1];
            break;
        }
        lengths = path->segmentLengths;
        lengths[i] = lengths[i + 1];
        if (path->flags & OV007_PATH_HAS_PROGRESS)
            path->progressThresholds[i] = path->progressThresholds[i + 1];
        i++;
    }

    switch (path->representation) {
    case OV007_PATH_PLANAR:
        StrokePath_UpdateSegment(path, idx);
        break;
    case 1:
        break;
    }
}
