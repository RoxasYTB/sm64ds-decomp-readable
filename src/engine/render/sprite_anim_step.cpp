#include "engine/render/sprite_animation.h"
#include "engine/task/frame_counters.h"

void oam_animation_update(struct SpriteAnimation* anim)
{
    if (anim->enabled == 0)
        return;

    anim->elapsed += g_frame_step;

    if (anim->elapsed < anim->frame_duration)
        return;

    anim->elapsed = 0;

    if (oam_animation_set_frame(anim, anim->frame + 1) != 0)
        return;

    if (anim->loops == 0) {
        oam_animation_restart(anim);
        return;
    }

    if (anim->loops <= 1) {
        anim->enabled = 0;
        return;
    }

    anim->loops -= 1;
    oam_animation_restart(anim);
}
