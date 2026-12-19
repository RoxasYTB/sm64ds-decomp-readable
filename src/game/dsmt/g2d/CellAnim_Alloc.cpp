#include "Ov007SpriteBank.h"
#include "Ov007MenuMem.h"
#include "dsmt/g2d.h"

void Ov007CellAnim::Alloc(int frameCount, u16 offsetX, u16 offsetY) {
    frames = (Ov007Cell **)MenuMem_Alloc(0, frameCount * 4);
    durations = (u16 *)MenuMem_Alloc(0, frameCount * 2);
    this->frameCount = frameCount;
    this->offsetX = offsetX;
    this->offsetY = offsetY;
}
