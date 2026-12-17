#include "types.h"
#include "Ov007StrokePath.h"
#include "Ov007Picker.h"
#include "Ov007MenuMem.h"

void func_ov007_020c8440(void* p);
void func_ov007_020c8098(void* p);
void func_ov007_020c2bf8(void* p);

/* Frees the picker func_ov007_020c690c built: its per-group tables, the two
 * points and the link between them, the stroke path, and the picker. */
void func_ov007_020c6684(Ov007Picker *p) {
    func_ov007_020c6724(p, 1);
    MenuMem_Free(p->groupPoints);
    MenuMem_Free(p->groupPointCopies);
    MenuMem_Free(p->groups);
    MenuMem_Free(p->pointLists);
    MenuMem_Free(p->headLinkGroups);
    MenuMem_Free(p->tailLinkGroups);
    MenuMem_Free(p->headLinkPoints);
    MenuMem_Free(p->tailLinkPoints);
    MenuMem_Free(p->groupLinks);
    MenuMem_Free(p->headLinks);
    MenuMem_Free(p->tailLinks);
    func_ov007_020c8440(p->posPoint);
    func_ov007_020c8440(p->anchorPoint);
    func_ov007_020c8098(p->link);
    func_ov007_020c2bf8(p->path);
    MenuMem_Free(p->pathPoints);
    MenuMem_Free(p);
}
