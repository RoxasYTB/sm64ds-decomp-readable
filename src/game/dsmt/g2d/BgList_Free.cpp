#include "Ov007MenuMem.h"
#include "dsmt/g2d.h"

void BgList_Free(void *block) {
    MenuMem_Free(block);
}
