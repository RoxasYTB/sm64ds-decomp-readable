#include "OamAnimation.h"

int OamAnimation_Restart(OamAnimation *anim) {
    return OamAnimation_SetFrame(anim, 0);
}

struct OamRestartInit {
    OamRestartInit() {}
};
static OamRestartInit sOamRestartInit;
