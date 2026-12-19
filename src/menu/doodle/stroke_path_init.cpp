#include "menu/doodle/stroke_path.h"
#include "menu/doodle/doodle.h"

void StrokePath_Init(Ov007StrokePath *path) {
    path->representation = 0;
    path->flags = 0;
    path->pointCount = 0;
    path->capacity = 0;
    path->segmentLengths = 0;
    path->xCoords = 0;
    path->yCoords = 0;
    path->pointStorage = 0;
    path->minPointIndices[0] = path->minPointIndices[1] = path->minPointIndices[2] = 0;
    path->maxPointIndices[0] = path->maxPointIndices[1] = path->maxPointIndices[2] = 0;
}
