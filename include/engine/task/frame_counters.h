#ifndef SYSTEM_TIMER_H
#define SYSTEM_TIMER_H

#include "base_types.h"

#ifdef __cplusplus
extern "C" {
#endif

extern int gFrameStep;
extern int gGlobalTimer;
extern int gUnusedGlobalTimer;

void ResetGlobalTimers(void);

#ifdef __cplusplus
}
#endif

#endif
