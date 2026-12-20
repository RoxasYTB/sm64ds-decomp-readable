#ifndef ARM9_ACTION_WALK_H
#define ARM9_ACTION_WALK_H

#include "base_types.h"
#include "runtime/cxx_runtime.h"
#include "runtime/eh_throw_context.h"
#include "runtime/eh_actions.h"

struct EhActionCursor {
    EhActionIterator iterator;
    int saved_word;
};

struct EhActionWalk {
    EhActionIterator iterator;
    int saved_word;
    EhThrowContext m_throw;
#ifdef __cplusplus
    unsigned char CurrentAction();
#endif
};

typedef char ActionWalkThrowStateMustStartAt0x18[(int)&((struct EhActionWalk*)0)->m_throw == 0x18 ? 1 : -1];

#endif
