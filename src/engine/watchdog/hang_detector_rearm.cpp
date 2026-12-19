#include "engine/watchdog/hang_detector.h"
#include "nitro/os/os_ticks.h"

void Watchdog_ResetBase(WatchdogAlarm *w) {
    w->base = OS_GetTick();
}
