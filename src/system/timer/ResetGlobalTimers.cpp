#include "system/timer.h"

void ResetGlobalTimers(void) {
    gGlobalTimer = 0;
    gUnusedGlobalTimer = 0;
}
