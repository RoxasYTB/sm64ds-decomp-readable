#include "engine/watchdog/hang_detector.h"

u8 watchdog_suspend(WatchdogAlarm *w) {
    return watchdog_set_suspended(w, 1);
}
