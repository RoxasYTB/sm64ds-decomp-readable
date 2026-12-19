#include "game/stage/course_timer.h"
#include "nitro/os/os_ticks.h"

#pragma defer_codegen off

extern "C" void random_state_seed(int* p, int v);
#include "engine/math/course_random.h"

inline CourseRandom::CourseRandom()
{
    random_state_seed(&value, 1);
}

CourseRandom g_minigame_rng;
CourseTimer g_race_timer;

s64 CourseTimer::get_time()
{
    if (!m_is_running)
        return m_time;
    return OS_GetTick() - m_time;
}

void CourseTimer::stop_timer()
{
    if (!m_is_running)
        return;
    m_is_running = 0;
    m_time = OS_GetTick() - m_time;
}

void CourseTimer::start_timer()
{
    m_is_running = 1;
    m_time = OS_GetTick() - m_time;
}

void CourseTimer::reset_timer()
{
    m_is_running = 0;
    m_time = 0;
}

CourseTimer::CourseTimer()
{
    reset_timer();
}
