#include "engine/watchdog/hang_detector.h"

void set_alarm_if_available(OSAlarm* alarm, long long tick, OSAlarmHandler handler, void* arg)
{
    if (OS_IsAlarmAvailable() == 0)
        return;
    OS_SetAlarm(alarm, tick, handler, arg);
}
