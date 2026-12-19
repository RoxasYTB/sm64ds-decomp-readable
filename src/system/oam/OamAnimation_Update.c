#include "OamAnimation.h"

extern int OamAnimation_SetFrame(struct OamAnimation *anim, int idx);
extern int OamAnimation_Restart(struct OamAnimation *anim);

extern int gFrameStep;

void OamAnimation_Update(struct OamAnimation *anim) {
    if (anim->enabled == 0)
        return;

    anim->elapsed += gFrameStep;

    if (anim->elapsed < anim->frameDuration)
        return;

    anim->elapsed = 0;

    if (OamAnimation_SetFrame(anim, anim->frame + 1) != 0)
        return;

    if (anim->loops == 0) {
        OamAnimation_Restart(anim);
        return;
    }

    if (anim->loops <= 1) {
        anim->enabled = 0;
        return;
    }

    anim->loops -= 1;
    OamAnimation_Restart(anim);
}
