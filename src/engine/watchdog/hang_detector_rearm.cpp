#include "engine/watchdog/hang_detector.h"
#include "nitro/os/os_ticks.h"

void watchdog_reset_base(WatchdogAlarm* w)
{
    w->base = OS_GetTick();
}
