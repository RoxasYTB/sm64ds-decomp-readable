#include "engine/render/sprite_animation.h"

int OamAnimation_Restart(OamAnimation *anim) {
    return OamAnimation_SetFrame(anim, 0);
}

struct OamRestartInit {
    OamRestartInit() {}
};
static OamRestartInit sOamRestartInit;
