#include "Ov007MenuMem.h"

/* func_ov007_020c05f8 @ 0x20c05f8 (ov007) -- tail-call veneer to MenuMem_Free (0x20c3d1c).
 * ldr ip, [pc]; bx ip; .word 0x20c3d1c
 */

void func_ov007_020c05f8(void *p) {
    MenuMem_Free(p);
}
