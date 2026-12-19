#ifndef OV007_STROKE_PATH_H
#define OV007_STROKE_PATH_H

#include "base_types.h"

typedef struct Ov007StrokePath {
    int representation;
    int flags;
    u16 pointCount;
    u16 capacity;

    u16 minPointIndices[3];
    u16 maxPointIndices[3];
    int *segmentLengths;
    u16 *segmentAngles;
    int *progressThresholds;
    int *xCoords;
    int *yCoords;
    void *pointStorage;
} Ov007StrokePath;

typedef char Ov007StrokePath_size_must_be_48[sizeof(Ov007StrokePath) == 0x30 ? 1 : -1];

enum { OV007_PATH_PLANAR = 0, OV007_PATH_SPATIAL = 1 };
enum { OV007_PATH_HAS_PROGRESS = 1 };

#ifdef __cplusplus
extern "C" {
#endif

Ov007StrokePath *StrokePath_CreateFromBytes(int pointCount, const unsigned char *xCoords,
                                     const unsigned char *yCoords, const int *progressThresholds);
Ov007StrokePath *StrokePath_CreateFromInts(int pointCount, const int *xCoords, const int *yCoords,
                                     const int *progressThresholds);
Ov007StrokePath *StrokePath_CreatePlanar(int pointCount, const int *progressThresholds);

#ifdef __cplusplus
}
#endif

#endif
