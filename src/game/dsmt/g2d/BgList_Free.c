#include "Ov007MenuMem.h"

/* Frees a BG layer list (Display_Destroy passes bgListMain/bgListSub).
 * BgList_Free @ 0x20c05f8 (ov007) -- tail-call veneer to MenuMem_Free (0x20c3d1c).
 * ldr ip, [pc]; bx ip; .word 0x20c3d1c
 */

void BgList_Free(void *p) {
    MenuMem_Free(p);
}
