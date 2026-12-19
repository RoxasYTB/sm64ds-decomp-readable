#include "engine/watchdog/hang_detector.h"

void SetAlarmIfAvailable(OSAlarm *alarm, long long tick, OSAlarmHandler handler, void *arg) {
    if (OS_IsAlarmAvailable() == 0)
        return;
    OS_SetAlarm(alarm, tick, handler, arg);
}
