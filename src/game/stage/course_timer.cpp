#include "game/stage/course_timer.h"
#include "nitro/os/os_ticks.h"

#pragma defer_codegen off

extern "C" void RandomState_Seed(int *p, int v);
#include "engine/math/course_random.h"

inline LevelRng::LevelRng() {
    RandomState_Seed(&value, 1);
}

LevelRng gMinigameRng;
Timer gRaceTimer;

s64 Timer::GetTime()
{
    if (!mIsRunning)
        return mTime;
    return OS_GetTick() - mTime;
}

void Timer::StopTimer()
{
    if (!mIsRunning)
        return;
    mIsRunning = 0;
    mTime = OS_GetTick() - mTime;
}

void Timer::StartTimer()
{
    mIsRunning = 1;
    mTime = OS_GetTick() - mTime;
}

void Timer::ResetTimer()
{
    mIsRunning = 0;
    mTime = 0;
}

Timer::Timer() {
    ResetTimer();
}
