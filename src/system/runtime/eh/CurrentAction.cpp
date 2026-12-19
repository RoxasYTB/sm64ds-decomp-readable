#include "private/arm9_action_walk.h"

unsigned char ActionWalk::CurrentAction() {
    unsigned char *p = iterator.mAction;
    int r;
    if (p)
        r = p[0] & EH_ACTION_OP_MASK;
    else
        r = 0;
    return (unsigned char)r;
}
