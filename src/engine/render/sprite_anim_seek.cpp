#include "engine/render/sprite_animation.h"

int oam_animation_set_frame(struct SpriteAnimation* anim, int idx)
{
    if (idx >= anim->frameCount)
        return 0;
    anim->frame = idx;
    anim->tile = anim->frames[idx].tile;
    anim->frame_duration = anim->frames[idx].duration;
    anim->elapsed = 0;
    return 1;
}
