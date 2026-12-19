#include "engine/task/frame_counters.h"

void reset_global_timers(void) {
    g_global_timer = 0;
    g_unused_global_timer = 0;
}
