#include "Ov007SpriteBank.h"
#include "nitro/mi/memory.h"
#include "Ov007MenuMem.h"

/* Allocates a sprite bank for `cellCount` cells and `animCount`
 * animations, each table zeroed record by record. */
Ov007SpriteBank *SpriteBank_Create(int cellCount, int animCount) {
    Ov007SpriteBank *bank = MenuMem_Alloc(0, sizeof(Ov007SpriteBank));
    bank->cells = MenuMem_Alloc(0, cellCount * sizeof(Ov007Cell));
    bank->anims = MenuMem_Alloc(0, animCount * sizeof(Ov007CellAnim));
    bank->cellCount = cellCount;
    bank->animCount = animCount;
    {
        volatile int zero;
        int i;
        for (i = 0; i < cellCount; i++) {
            zero = 0;
            MI_CpuFill32(&bank->cells[i], zero, sizeof(Ov007Cell));
        }
    }
    {
        volatile int zeroToo;
        int j;
        for (j = 0; j < animCount; j++) {
            zeroToo = 0;
            MI_CpuFill32(&bank->anims[j], zeroToo, sizeof(Ov007CellAnim));
        }
    }
    return bank;
}
