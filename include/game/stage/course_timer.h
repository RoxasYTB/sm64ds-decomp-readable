#ifndef TIMER_H
#define TIMER_H
#include "base_types.h"

struct CourseTimer {
    s64 m_time;
    u8 m_is_running;
#ifdef __cplusplus
    CourseTimer();
    s64 get_time();
    void reset_timer();
    void start_timer();
    void stop_timer();
#endif
};

#endif
