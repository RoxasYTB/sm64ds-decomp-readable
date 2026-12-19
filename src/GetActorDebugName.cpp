#include "system/debug.h"

char sActorDebugNameError[8] = "*ERROR*";

char *GetActorDebugName(unsigned int i) {
    return (i < ACTOR_DEBUG_NAME_COUNT) ? ACTOR_DEBUG_NAMES[i] : sActorDebugNameError;
}
