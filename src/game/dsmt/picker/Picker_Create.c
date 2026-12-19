#include "Ov007Picker.h"
#include "Ov007MenuMem.h"

extern void Picker_Reset(void *self);
extern Ov007Follower *Follower_Create(VecFx32 *target, int mass);
extern Ov007Link *Link_Create(void);
extern void Link_Connect(Ov007Link *link, Ov007Follower *from, Ov007Follower *to);
extern Ov007StrokePath *StrokePath_Create(int unused, int capacity, int ownsPoints);

/* Allocates the 0xd0-byte picker and its per-group tables for maxGroups
 * strokes, resets it (Picker_Reset), builds the pos and anchor
 * followers joined by `link`, and a stroke path of pathCapacity points;
 * Picker_Clear then clears the groups. */
Ov007Picker *Picker_Create(int maxGroups, int maxPoints, int pathCapacity,
                                 struct Ov007Camera *camera, void *params, void *springConstants) {
    Ov007Picker *picker = MenuMem_Alloc(0, sizeof(Ov007Picker));
    int pointerTableSize = maxGroups << 2;
    int indexTableSize;
    int i;

    picker->maxGroups = maxGroups;
    picker->maxPoints = maxPoints;
    picker->springConstants = springConstants;
    picker->params = params;
    picker->camera = camera;

    picker->groupPoints = MenuMem_Alloc(0, pointerTableSize);
    picker->groupPointCopies = MenuMem_Alloc(0, pointerTableSize);
    picker->word30 = 0;
    picker->groups = MenuMem_Alloc(0, pointerTableSize);
    picker->pointLists = MenuMem_Alloc(0, pointerTableSize);

    indexTableSize = maxGroups << 1;
    picker->headLinkGroups = MenuMem_Alloc(0, indexTableSize);
    picker->tailLinkGroups = MenuMem_Alloc(0, indexTableSize);
    picker->headLinkPoints = MenuMem_Alloc(0, indexTableSize);
    picker->tailLinkPoints = MenuMem_Alloc(0, indexTableSize);

    picker->groupLinks = MenuMem_Alloc(0, pointerTableSize);
    picker->headLinks = MenuMem_Alloc(0, pointerTableSize);
    picker->tailLinks = MenuMem_Alloc(0, pointerTableSize);

    Picker_Reset(picker);

    for (i = 0; i < maxGroups; i++) {
        picker->groups[i] = 0;
        picker->tailLinkGroups[i] = PICKER_LINK_UNSET;
        picker->headLinkGroups[i] = picker->tailLinkGroups[i];
        picker->tailLinkPoints[i] = PICKER_LINK_UNSET;
        picker->headLinkPoints[i] = picker->tailLinkPoints[i];
    }

    picker->posPoint = Follower_Create(&picker->pos, FX32_CONST(10));
    picker->anchorPoint = Follower_Create(&picker->anchorPos, FX32_ONE);
    picker->link = Link_Create();
    Link_Connect(picker->link, picker->anchorPoint, picker->posPoint);

    picker->path = StrokePath_Create(OV007_PATH_PLANAR, pathCapacity, OV007_PATH_HAS_PROGRESS);
    picker->pathPoints = MenuMem_Alloc(0, pathCapacity * sizeof(VecFx32));

    Picker_Clear(picker, 1);
    return picker;
}
