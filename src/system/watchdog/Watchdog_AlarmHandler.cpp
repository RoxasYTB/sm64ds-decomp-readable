#include "private/watchdog_alarm.h"
#include "FatalSpin.h"
#include "nitro/os/tick.h"
#include "Link.h"

#define TICKS_PER_MSEC 33514

extern "C" void Watchdog_AlarmHandler(void *arg) {
    WatchdogAlarm *w = (WatchdogAlarm *)arg;
    unsigned long long elapsed = (unsigned long long)OS_GetTick() - w->base;

    if (elapsed < w->limit) {
        unsigned long long rest = w->limit - elapsed;
        if ((unsigned int)((rest << 6) / TICKS_PER_MSEC) != 0)
            SetAlarmIfAvailable(&w->alarm, rest, Watchdog_AlarmHandler, w);
    } else {
        if (GetLinkStatus(LINK_STATUS_BUSY) == 0)
            FatalSpin::SpinOnCrashScreen();
    }
}
