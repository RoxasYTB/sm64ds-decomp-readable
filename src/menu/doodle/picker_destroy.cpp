#include "base_types.h"
#include "menu/doodle/stroke_path.h"
#include "menu/doodle/picker.h"
#include "menu/core/menu_memory.h"
#include "menu/doodle/doodle.h"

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
