#include "engine/watchdog/hang_detector.h"

u8 Watchdog_Suspend(WatchdogAlarm *w) {
    return Watchdog_SetSuspended(w, 1);
}
