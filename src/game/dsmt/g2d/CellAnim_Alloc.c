#include "Ov007SpriteBank.h"
#include "Ov007MenuMem.h"

void CellAnim_Alloc(Ov007CellAnim *anim, int frameCount, u16 offsetX, u16 offsetY) {
    anim->frames = MenuMem_Alloc(0, frameCount * 4);
    anim->durations = MenuMem_Alloc(0, frameCount * 2);
    anim->frameCount = frameCount;
    anim->offsetX = offsetX;
    anim->offsetY = offsetY;
}
