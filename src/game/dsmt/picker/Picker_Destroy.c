#include "types.h"
#include "Ov007StrokePath.h"
#include "Ov007Picker.h"
#include "Ov007MenuMem.h"

void Follower_Free(void* picker);
void Link_Free(void* picker);
void StrokePath_Destroy(void* picker);

/* Frees the picker Picker_Create built: its per-group tables, the two
 * points and the link between them, the stroke path, and the picker. */
void Picker_Destroy(Ov007Picker *picker) {
    Picker_Clear(picker, 1);
    MenuMem_Free(picker->groupPoints);
    MenuMem_Free(picker->groupPointCopies);
    MenuMem_Free(picker->groups);
    MenuMem_Free(picker->pointLists);
    MenuMem_Free(picker->headLinkGroups);
    MenuMem_Free(picker->tailLinkGroups);
    MenuMem_Free(picker->headLinkPoints);
    MenuMem_Free(picker->tailLinkPoints);
    MenuMem_Free(picker->groupLinks);
    MenuMem_Free(picker->headLinks);
    MenuMem_Free(picker->tailLinks);
    Follower_Free(picker->posPoint);
    Follower_Free(picker->anchorPoint);
    Link_Free(picker->link);
    StrokePath_Destroy(picker->path);
    MenuMem_Free(picker->pathPoints);
    MenuMem_Free(picker);
}
