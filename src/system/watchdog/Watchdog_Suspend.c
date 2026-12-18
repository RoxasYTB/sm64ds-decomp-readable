#include "private/watchdog_alarm.h"

/* Suspend the watchdog (Watchdog_SetSuspended) and answer whether it already was. */
u8 Watchdog_Suspend(WatchdogAlarm *w) {
    return Watchdog_SetSuspended(w, 1);
}
