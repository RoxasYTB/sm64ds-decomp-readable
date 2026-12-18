//cpp
/* leftovers:
 * #pragma defer_codegen off stays. It emits .text in source order, which is
 * the ROM order 0x02019584..0x02019664. OS_GetTick is the SDK tick read
 * (timer 0 at 0x4000100 plus the counter at OSi_TickCounter).
 */
/* Timer: arm9 stopwatch. mTime is the start tick while running and the
 * frozen elapsed count while stopped.
 */
#include "Timer.h"
#include "nitro/os/tick.h"

#pragma defer_codegen off

/* The shared random state the minigames draw from: a second LevelRng,
   seeded to 1 like gActorRng. The constructor is defined inline here
   the way func_0201fec8.cpp defines it. The destructor is only declared,
   so this file does not emit it: retail registers LevelRng_Destroy, the empty
   destructor defined in func_020196cc.cpp. */
extern "C" void RandomState_Seed(int *p, int v);
#include "LevelRng.h"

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
