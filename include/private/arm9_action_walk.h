#ifndef ARM9_ACTION_WALK_H
#define ARM9_ACTION_WALK_H

#include "types.h"
#include "MWCPlusLib.h"
#include "private/throw_context.h"
#include "private/eh_action.h"

struct ActionCursor {
    ActionIterator iterator;
    int unknown_14;
};

struct ActionWalk {
    ActionIterator iterator;
    int unknown_14;
    ThrowContext mThrow;
#ifdef __cplusplus
    unsigned char CurrentAction();
#endif
};

typedef char
    ActionWalk_throw_state_must_start_at_0x18[(int)&((struct ActionWalk *)0)->mThrow == 0x18 ? 1
                                                                                             : -1];

#endif
