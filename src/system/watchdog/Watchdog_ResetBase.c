#include "private/watchdog_alarm.h"

/* Reset the watchdog's base to the current tick. */
extern s64 OS_GetTick(void);

void Watchdog_ResetBase(WatchdogAlarm *w) {
    w->base = OS_GetTick();
}
