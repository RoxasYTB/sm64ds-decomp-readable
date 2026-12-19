#ifndef TIMER_H
#define TIMER_H
#include "base_types.h"

struct Timer {
    s64 mTime;
    u8  mIsRunning;
#ifdef __cplusplus
    Timer();
    s64 GetTime();
    void ResetTimer();
    void StartTimer();
    void StopTimer();
#endif
};

#endif
