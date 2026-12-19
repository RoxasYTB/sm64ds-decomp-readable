//cpp
#include "private/watchdog_alarm.h"
#include "FatalSpin.h"
#include "nitro/os/tick.h"
#include "Link.h"

#define TICKS_PER_MSEC 33514 /* system ticks per millisecond (33.514 MHz) */

/* The watchdog alarm's handler. While the time since base is under limit it
 * re-arms itself for the rest, provided the rest is at least a millisecond
 * (ticks * 64 / (HW_SYSTEM_CLOCK / 1000), as in Tick_GetMilliseconds). Once the
 * limit is used up it enters the fatal-error spin (SpinOnCrashScreen), unless
 * the link is busy (GetLinkStatus bit 0x2000, held while a link step waits
 * for the other consoles). */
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
