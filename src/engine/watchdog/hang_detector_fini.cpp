#include "engine/watchdog/hang_detector.h"

HangAlarm* watchdog_destruct(HangAlarm* w)
{
    alarm_destruct(&w->alarm);
    return w;
}
