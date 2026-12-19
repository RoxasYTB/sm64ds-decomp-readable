#include "system/watchdog.h"
#include "nitro/os/tick.h"

void Watchdog_ResetBase(WatchdogAlarm *w) {
    w->base = OS_GetTick();
}
