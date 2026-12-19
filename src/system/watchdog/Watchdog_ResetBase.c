#include "private/watchdog_alarm.h"

extern s64 OS_GetTick(void);

void Watchdog_ResetBase(WatchdogAlarm *w) {
    w->base = OS_GetTick();
}
