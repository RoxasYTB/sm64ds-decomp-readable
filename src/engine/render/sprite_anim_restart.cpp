#include "engine/render/sprite_animation.h"

int oam_animation_restart(SpriteAnimation* anim)
{
    return oam_animation_set_frame(anim, 0);
}

struct OamRestartInit {
    OamRestartInit()
    { }
};
static OamRestartInit s_oam_restart_init;
