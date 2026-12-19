#ifndef SYSTEM_TIMER_H
#define SYSTEM_TIMER_H

#include "base_types.h"

#ifdef __cplusplus
extern "C" {
#endif

extern int g_frame_step;
extern int g_global_timer;
extern int g_unused_global_timer;

void reset_global_timers(void);

#ifdef __cplusplus
}
#endif

#endif
