#include "engine/debug/debug_output.h"
#include "game/stage/area_ids.h"

char sStageDebugNameNotStage[12] = "*NOT STAGE*";

char *GetStageDebugName(void) {
    unsigned int i = gCurrentSublevel;
    return i < STAGE_DEBUG_NAME_COUNT ? STAGE_DEBUG_NAMES[i] : sStageDebugNameNotStage;
}
