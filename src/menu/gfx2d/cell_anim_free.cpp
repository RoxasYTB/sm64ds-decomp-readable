#include "menu/gfx2d/sprite_bank.h"
#include "menu/core/menu_memory.h"
#include "menu/gfx2d/gfx2d.h"

void Ov007CellAnim::Free()
{
    menu_mem_free(frames);
    menu_mem_free(durations);
}
