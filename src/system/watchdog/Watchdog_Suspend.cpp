#include "system/watchdog.h"

u8 Watchdog_Suspend(WatchdogAlarm *w) {
    return Watchdog_SetSuspended(w, 1);
}
