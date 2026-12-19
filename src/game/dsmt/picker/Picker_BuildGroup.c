#include "common.h"
#include "nitro/fx/fx.h"
#include "Ov007Picker.h"
#include "Ov007Camera.h"
#include "nitro/fx/fx_cp.h"
#include "Ov007MenuMem.h"

/* Builds group `groupIndex`'s spring chain: a point list over the stroke's points
 * (PointList_Create), each point's position (the stroke point
 * unprojected through the camera) and a copy of it, a link per point from
 * posPoint, and the head and tail links.
 *
 * The list's flags are 1 (own points), plus 2 (closed) when the path's
 * length (StrokePath_GetLength) times params->closeFactor is at least the
 * distance from the first point to the last. The scaled length has to be
 * computed BEFORE the dx/dz differences: with the multiply after them the
 * compiler colours the two pointer loads the other way round and the whole
 * block moves. The per-point addresses stay int base + byte offset: char *
 * bases lengthen the function by 12 bytes. flagsThenOffset is one variable on
 * purpose: it holds the list flags, then the byte size, then the running byte
 * offset, as the cartridge keeps all three in the same register. */

extern int StrokePath_GetLength(Ov007StrokePath *path);
extern Ov007Link *Link_Create(void);
extern void Link_Connect(Ov007Link *link, Ov007Follower *from, Ov007Follower *to);
extern void Camera_Unproject(Ov007Camera *camera, int screenX, int y, int z, VecFx32 *out);

extern Ov007PointList *PointList_Create(int springMode, int count, int pointMass, int flags);
extern void PointList_BindLinks(Ov007PointList *list);

void Picker_BuildGroup(Ov007Picker *self, int groupIndex) {
    Ov007StrokePath *stroke;
    Ov007PickerParams *params;
    int flagsThenOffset;
    int count;
    int i;
    Ov007PointList *pointList;
    int strokeLength;
    int *xs, *ys;
    int last;
    int dx, dz, closeDistance, endGapSquared;
    Ov007PickerParams *closeParams;

    stroke = self->groups[groupIndex];
    params = self->params;
    count = stroke->pointCount;
    flagsThenOffset = POINTLIST_OWNS_POINTS;
    strokeLength = StrokePath_GetLength(stroke);

    closeParams = self->params;
    xs = stroke->xCoords;
    ys = stroke->yCoords;
    last = count - 1;
    closeDistance = FX_MUL(strokeLength, closeParams->closeFactor);
    dx = xs[0] - xs[last];
    dz = ys[0] - ys[last];
    endGapSquared = FX_MUL(dx, dx) + FX_MUL(dz, dz);
    if (FX_Sqrt(endGapSquared) <= closeDistance)
        flagsThenOffset |= POINTLIST_CLOSED;

    {
        Ov007PointList *newList = PointList_Create(SPRING_MODE_XY, stroke->pointCount, params->pointMass, flagsThenOffset);
        flagsThenOffset = count * (int)sizeof(VecFx32);
        self->pointLists[groupIndex] = newList;
    }
    pointList = self->pointLists[groupIndex];

    self->groupPoints[groupIndex] = MenuMem_Alloc(0, flagsThenOffset);
    self->groupPointCopies[groupIndex] = MenuMem_Alloc(0, flagsThenOffset);
    self->groupLinks[groupIndex] = MenuMem_Alloc(0, count << 2);

    i = 0;
    if (count > 0) {
        flagsThenOffset = 0;
        do {
            Ov007Link *newLink = Link_Create();
            self->groupLinks[groupIndex][i] = newLink;
            Link_Connect(newLink, self->posPoint, pointList->items[i]);
            {
                int base = (int)self->groupPoints[groupIndex];
                pointList->items[i]->target = (VecFx32 *)(base + flagsThenOffset);
            }
            {
                Ov007Camera *camera = self->camera;
                int base = (int)self->groupPoints[groupIndex];
                VecFx32 *out = (VecFx32 *)(base + flagsThenOffset);
                Camera_Unproject(camera, stroke->xCoords[i], stroke->yCoords[i], -camera->distance, out);
            }
            {
                int copyBase = (int)self->groupPointCopies[groupIndex];
                int pointBase = (int)self->groupPoints[groupIndex];
                VecFx32 *copy = (VecFx32 *)(copyBase + flagsThenOffset);
                VecFx32 *point = (VecFx32 *)(pointBase + flagsThenOffset);
                flagsThenOffset += sizeof(VecFx32);
                i++;
                *copy = *point;
            }
        } while (i < count);
    }

    self->headLinks[groupIndex] = Link_Create();
    self->tailLinks[groupIndex] = Link_Create();
    PointList_BindLinks(pointList);
}
