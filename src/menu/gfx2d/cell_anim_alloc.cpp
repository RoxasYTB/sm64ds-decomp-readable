#include "menu/gfx2d/sprite_bank.h"
#include "menu/core/menu_memory.h"
#include "menu/gfx2d/gfx2d.h"

void Ov007CellAnim::Alloc(int frameCount, u16 offsetX, u16 offsetY) {
    frames = (Ov007Cell **)MenuMem_Alloc(0, frameCount * 4);
    durations = (u16 *)MenuMem_Alloc(0, frameCount * 2);
    this->frameCount = frameCount;
    this->offsetX = offsetX;
    this->offsetY = offsetY;
}
