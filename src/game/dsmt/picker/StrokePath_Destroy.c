#include "Ov007MenuMem.h"
#include "Ov007StrokePath.h"
struct StrokePathWords {
    int representation; /* +0 */
    int flags;        /* +4 */
    int pad08;
    int pad0c;
    int pad10;
    int pad14;
    void *segmentLengths;        /* +0x18 */
    void *segmentAngles;        /* +0x1c */
    void *progressThresholds;        /* +0x20 */
    void *xCoords;        /* +0x24 */
    void *yCoords;        /* +0x28 */
    void *pointStorage;        /* +0x2c */
};

/* Frees a stroke path: the tables its representation keeps (separate x and
 * y coordinates with angles for a planar path, else one point array), its
 * segment lengths, its progress thresholds when it has them, then the path.
 * The path is read through StrokePathWords, Ov007StrokePath's layout seen
 * as plain words. */
void StrokePath_Destroy(struct StrokePathWords *path)
{
    switch (path->representation) {
    case OV007_PATH_PLANAR:
        MenuMem_Free(path->xCoords);
        MenuMem_Free(path->yCoords);
        MenuMem_Free(path->segmentAngles);
        break;
    case OV007_PATH_SPATIAL:
        MenuMem_Free(path->pointStorage);
        break;
    }
    MenuMem_Free(path->segmentLengths);
    if (path->flags & OV007_PATH_HAS_PROGRESS)
        MenuMem_Free(path->progressThresholds);
    MenuMem_Free(path);
}
