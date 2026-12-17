#include "Ov007Picker.h"
#include "Ov007MenuMem.h"

extern void Picker_Reset(void *self);
extern Ov007Follower *Follower_Create(VecFx32 *picker, int q);
extern Ov007Link *Link_Create(void);
extern void Link_Connect(Ov007Link *link, Ov007Follower *from, Ov007Follower *to);
extern Ov007StrokePath *StrokePath_Create(int a, int b, int c);

/* Allocates the 0xd0-byte picker and its per-group tables for maxGroups
 * strokes, resets it (Picker_Reset), builds the pos and anchor
 * followers joined by `link`, and a stroke path of pathCapacity points;
 * Picker_Clear then clears the groups. */
Ov007Picker *Picker_Create(int maxGroups, int maxPoints, int pathCapacity,
                                 struct Ov007Camera *camera, void *params, void *springConstants) {
    Ov007Picker *picker = MenuMem_Alloc(0, 0xd0);
    int n4 = maxGroups << 2;
    int n2;
    int i;

    picker->maxGroups = maxGroups;
    picker->maxPoints = maxPoints;
    picker->springConstants = springConstants;
    picker->params = params;
    picker->camera = camera;

    picker->groupPoints = MenuMem_Alloc(0, n4);
    picker->groupPointCopies = MenuMem_Alloc(0, n4);
    picker->word30 = 0;
    picker->groups = MenuMem_Alloc(0, n4);
    picker->pointLists = MenuMem_Alloc(0, n4);

    n2 = maxGroups << 1;
    picker->headLinkGroups = MenuMem_Alloc(0, n2);
    picker->tailLinkGroups = MenuMem_Alloc(0, n2);
    picker->headLinkPoints = MenuMem_Alloc(0, n2);
    picker->tailLinkPoints = MenuMem_Alloc(0, n2);

    picker->groupLinks = MenuMem_Alloc(0, n4);
    picker->headLinks = MenuMem_Alloc(0, n4);
    picker->tailLinks = MenuMem_Alloc(0, n4);

    Picker_Reset(picker);

    for (i = 0; i < maxGroups; i++) {
        picker->groups[i] = 0;
        picker->tailLinkGroups[i] = 0xffff;
        picker->headLinkGroups[i] = picker->tailLinkGroups[i];
        picker->tailLinkPoints[i] = 0xffff;
        picker->headLinkPoints[i] = picker->tailLinkPoints[i];
    }

    picker->posPoint = Follower_Create(&picker->pos, 0xa000);
    picker->anchorPoint = Follower_Create(&picker->anchorPos, 0x1000);
    picker->link = Link_Create();
    Link_Connect(picker->link, picker->anchorPoint, picker->posPoint);

    picker->path = StrokePath_Create(0, pathCapacity, 1);
    picker->pathPoints = MenuMem_Alloc(0, pathCapacity * 0xc);

    Picker_Clear(picker, 1);
    return picker;
}
