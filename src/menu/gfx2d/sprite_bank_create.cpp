#include "menu/gfx2d/sprite_bank.h"
#include "nitro/mi/mi_memory_ops.h"
#include "menu/core/menu_memory.h"
#include "menu/gfx2d/gfx2d.h"

Ov007SpriteBank *Ov007SpriteBank::Create(int cellCount, int animCount) {
    Ov007SpriteBank *bank = (Ov007SpriteBank *)MenuMem_Alloc(0, sizeof(Ov007SpriteBank));
    bank->cells = (Ov007Cell *)MenuMem_Alloc(0, cellCount * sizeof(Ov007Cell));
    bank->anims = (Ov007CellAnim *)MenuMem_Alloc(0, animCount * sizeof(Ov007CellAnim));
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
