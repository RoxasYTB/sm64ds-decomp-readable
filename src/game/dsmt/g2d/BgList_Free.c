#include "Ov007MenuMem.h"

/* Frees a BG layer list (Display_Destroy passes bgListMain/bgListSub): a
 * plain tail call to MenuMem_Free. */

void BgList_Free(void *block) {
    MenuMem_Free(block);
}
