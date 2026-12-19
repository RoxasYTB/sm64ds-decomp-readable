#include "game/stage/course_timer.h"
#include "nitro/os/os_ticks.h"

#pragma defer_codegen off

extern "C" void random_state_seed(int *p, int v);
#include "engine/math/course_random.h"

inline LevelRng::LevelRng() {
    random_state_seed(&value, 1);
}

LevelRng g_minigame_rng;
Timer g_race_timer;

s64 Timer::get_time()
{
    if (!m_is_running)
        return m_time;
    return OS_GetTick() - m_time;
}

void Timer::stop_timer()
{
    if (!m_is_running)
        return;
    m_is_running = 0;
    m_time = OS_GetTick() - m_time;
}

void Timer::start_timer()
{
    m_is_running = 1;
    m_time = OS_GetTick() - m_time;
}

void Timer::reset_timer()
{
    m_is_running = 0;
    m_time = 0;
}

Timer::Timer() {
    reset_timer();
}
