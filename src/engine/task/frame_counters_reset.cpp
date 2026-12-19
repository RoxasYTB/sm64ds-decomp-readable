#include "engine/task/frame_counters.h"

void ResetGlobalTimers(void) {
    gGlobalTimer = 0;
    gUnusedGlobalTimer = 0;
}
