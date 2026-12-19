#include "menu/doodle/picker.h"
#include "menu/core/menu_memory.h"
#include "menu/doodle/doodle.h"

Ov007Picker *Picker_Create(int maxGroups, int maxPoints, int pathCapacity,
                                 struct Ov007Camera *camera, const Ov007PickerParams *params, const int *springConstants) {
    Ov007Picker *picker = (Ov007Picker *)MenuMem_Alloc(0, sizeof(Ov007Picker));
    int pointerTableSize = maxGroups << 2;
    int indexTableSize;
    int i;

    picker->maxGroups = maxGroups;
    picker->maxPoints = maxPoints;
    picker->springConstants = springConstants;
    picker->params = params;
    picker->camera = camera;

    picker->groupPoints = (VecFx32 **)MenuMem_Alloc(0, pointerTableSize);
    picker->groupPointCopies = (VecFx32 **)MenuMem_Alloc(0, pointerTableSize);
    picker->word30 = 0;
    picker->groups = (Ov007StrokePath **)MenuMem_Alloc(0, pointerTableSize);
    picker->pointLists = (Ov007PointList **)MenuMem_Alloc(0, pointerTableSize);

    indexTableSize = maxGroups << 1;
    picker->headLinkGroups = (u16 *)MenuMem_Alloc(0, indexTableSize);
    picker->tailLinkGroups = (u16 *)MenuMem_Alloc(0, indexTableSize);
    picker->headLinkPoints = (u16 *)MenuMem_Alloc(0, indexTableSize);
    picker->tailLinkPoints = (u16 *)MenuMem_Alloc(0, indexTableSize);

    picker->groupLinks = (Ov007Link ***)MenuMem_Alloc(0, pointerTableSize);
    picker->headLinks = (Ov007Link **)MenuMem_Alloc(0, pointerTableSize);
    picker->tailLinks = (Ov007Link **)MenuMem_Alloc(0, pointerTableSize);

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
    picker->pathPoints = (VecFx32 *)MenuMem_Alloc(0, pathCapacity * sizeof(VecFx32));

    Picker_Clear(picker, 1);
    return picker;
}
