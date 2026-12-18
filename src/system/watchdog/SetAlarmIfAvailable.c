#include "private/watchdog_alarm.h"

/* OS_SetAlarm, but only once the alarm system is up (OS_IsAlarmAvailable).
   The watchdog (Watchdog_AlarmHandler, Watchdog_SetSuspended) arms its alarm through it. */
void SetAlarmIfAvailable(OSAlarm *alarm, long long tick, OSAlarmHandler handler, void *arg) {
    if (OS_IsAlarmAvailable() == 0)
        return;
    OS_SetAlarm(alarm, tick, handler, arg);
}
