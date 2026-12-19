#include "menu/gfx2d/sprite_bank.h"
#include "nitro/mi/mi_memory_ops.h"
#include "menu/core/menu_memory.h"
#include "menu/gfx2d/gfx2d.h"

Ov007SpriteBank *Ov007SpriteBank::create(int cell_count, int anim_count) {
    Ov007SpriteBank *bank = (Ov007SpriteBank *)menu_mem_alloc(0, sizeof(Ov007SpriteBank));
    bank->cells = (Ov007Cell *)menu_mem_alloc(0, cell_count * sizeof(Ov007Cell));
    bank->anims = (Ov007CellAnim *)menu_mem_alloc(0, anim_count * sizeof(Ov007CellAnim));
    bank->cell_count = cell_count;
    bank->anim_count = anim_count;
    {
        volatile int zero;
        int i;
        for (i = 0; i < cell_count; i++) {
            zero = 0;
            MI_CpuFill32(&bank->cells[i], zero, sizeof(Ov007Cell));
        }
    }
    {
        volatile int zero_too;
        int j;
        for (j = 0; j < anim_count; j++) {
            zero_too = 0;
            MI_CpuFill32(&bank->anims[j], zero_too, sizeof(Ov007CellAnim));
        }
    }
    return bank;
}
