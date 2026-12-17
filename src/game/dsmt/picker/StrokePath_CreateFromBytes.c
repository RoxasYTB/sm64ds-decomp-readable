#include "Ov007StrokePath.h"

extern Ov007StrokePath *StrokePath_Create(int representation, int capacity, int flags);
extern void StrokePath_UpdateSegment(Ov007StrokePath *path, int pointIndex);

/* An empty planar path with room for pointCount points (StrokePath_Create);
 * copies progressThresholds when given, and sets pointCount. */
Ov007StrokePath *StrokePath_CreatePlanar(int pointCount, const int *progressThresholds) {
    int flags = 0;
    Ov007StrokePath *path;
    if (progressThresholds != 0)
        flags |= OV007_PATH_HAS_PROGRESS;
    path = StrokePath_Create(OV007_PATH_PLANAR, pointCount, flags);
    if ((flags & OV007_PATH_HAS_PROGRESS) != 0) {
        int i;
        for (i = 0; i < pointCount; i++) {
            path->progressThresholds[i] = progressThresholds[i];
        }
    }
    path->pointCount = (u16)pointCount;
    return path;
}

/* A planar path from Q12 int coordinate tables, every segment computed. */
Ov007StrokePath *StrokePath_CreateFromInts(int pointCount, const int *xCoords, const int *yCoords,
                                     const int *progressThresholds) {
    Ov007StrokePath *path = StrokePath_CreatePlanar(pointCount, progressThresholds);
    int i;
    for (i = 0; i < pointCount; i++) {
        path->xCoords[i] = xCoords[i];
        path->yCoords[i] = yCoords[i];
        StrokePath_UpdateSegment(path, i);
    }
    return path;
}

/* A planar path from whole-pixel byte coordinate tables (shifted to Q12),
 * every segment computed. */
Ov007StrokePath *StrokePath_CreateFromBytes(int pointCount, const unsigned char *xCoords,
                                     const unsigned char *yCoords, const int *progressThresholds) {
    Ov007StrokePath *path = StrokePath_CreatePlanar(pointCount, progressThresholds);
    int i;
    for (i = 0; i < pointCount; i++) {
        path->xCoords[i] = xCoords[i] << 12; /* whole pixels to fixed point */
        path->yCoords[i] = yCoords[i] << 12; /* whole pixels to fixed point */
        StrokePath_UpdateSegment(path, i);
    }
    return path;
}
