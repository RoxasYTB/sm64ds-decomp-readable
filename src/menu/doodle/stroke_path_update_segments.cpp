#include "menu/doodle/stroke_path.h"
#include "menu/doodle/doodle.h"

void StrokePath_UpdateSegments(Ov007StrokePath *path) {
    int i;
    switch (path->representation) {
    case OV007_PATH_PLANAR:
        for (i = 0; i < path->pointCount; i++)
            StrokePath_UpdateSegment(path, i);
        break;
    case 1:
        break;
    }
}
