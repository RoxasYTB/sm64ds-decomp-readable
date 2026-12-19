#include "system/debug.h"
#include "Sublevel.h"

char sStageDebugNameNotStage[12] = "*NOT STAGE*";

char *GetStageDebugName(void) {
    unsigned int i = gCurrentSublevel;
    return i < STAGE_DEBUG_NAME_COUNT ? STAGE_DEBUG_NAMES[i] : sStageDebugNameNotStage;
}
