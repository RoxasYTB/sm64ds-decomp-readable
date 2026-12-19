#include "OamAnimation.h"

extern "C" int OamAnimation_SetFrame(OamAnimation *anim, int idx);

extern "C" int OamAnimation_Restart(OamAnimation *anim) {
    return OamAnimation_SetFrame(anim, 0);
}

struct OamRestartInit {
    OamRestartInit() {}
};
static OamRestartInit sOamRestartInit;
