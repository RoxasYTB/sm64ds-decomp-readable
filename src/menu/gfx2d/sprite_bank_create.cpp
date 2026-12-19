#include "menu/gfx2d/sprite_bank.h"
#include "nitro/mi/mi_memory_ops.h"
#include "menu/core/menu_memory.h"
#include "menu/gfx2d/gfx2d.h"

MenuSpriteBank* MenuSpriteBank::create(int cell_count, int anim_count)
{
    MenuSpriteBank* bank = (MenuSpriteBank*)menu_mem_alloc(0, sizeof(MenuSpriteBank));
    bank->cells = (MenuCell*)menu_mem_alloc(0, cell_count * sizeof(MenuCell));
    bank->anims = (MenuCellAnim*)menu_mem_alloc(0, anim_count * sizeof(MenuCellAnim));
    bank->cell_count = cell_count;
    bank->anim_count = anim_count;
    {
        volatile int zero;
        int i;
        for (i = 0; i < cell_count; i++) {
            zero = 0;
            MI_CpuFill32(&bank->cells[i], zero, sizeof(MenuCell));
        }
    }
    {
        volatile int zero_too;
        int j;
        for (j = 0; j < anim_count; j++) {
            zero_too = 0;
            MI_CpuFill32(&bank->anims[j], zero_too, sizeof(MenuCellAnim));
        }
    }
    return bank;
}
