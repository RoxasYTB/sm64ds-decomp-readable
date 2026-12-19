#include "menu/gfx2d/sprite_bank.h"
#include "menu/core/menu_memory.h"
#include "menu/gfx2d/gfx2d.h"

void Ov007CellAnim::Alloc(int frameCount, u16 offset_x, u16 offset_y) {
    frames = (Ov007Cell **)menu_mem_alloc(0, frameCount * 4);
    durations = (u16 *)menu_mem_alloc(0, frameCount * 2);
    this->frameCount = frameCount;
    this->offset_x = offset_x;
    this->offset_y = offset_y;
}
