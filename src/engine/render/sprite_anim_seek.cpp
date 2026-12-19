#include "engine/render/sprite_animation.h"

int OamAnimation_SetFrame(struct OamAnimation *anim, int idx) {
    if (idx >= anim->frameCount)
        return 0;
    anim->frame = idx;
    anim->tile = anim->frames[idx].tile;
    anim->frameDuration = anim->frames[idx].duration;
    anim->elapsed = 0;
    return 1;
}
