#include "engine/watchdog/hang_detector.h"
#include "boot/fatal_halt.h"
#include "nitro/os/os_ticks.h"
#include "engine/link/wireless_session.h"

#define TICKS_PER_MSEC 33514

extern "C" void watchdog_alarm_handler(void *arg) {
    WatchdogAlarm *w = (WatchdogAlarm *)arg;
    unsigned long long elapsed = (unsigned long long)OS_GetTick() - w->base;

    if (elapsed < w->limit) {
        unsigned long long rest = w->limit - elapsed;
        if ((unsigned int)((rest << 6) / TICKS_PER_MSEC) != 0)
            set_alarm_if_available(&w->alarm, rest, watchdog_alarm_handler, w);
    } else {
        if (get_link_status(LINK_STATUS_BUSY) == 0)
            FatalSpin::spin_on_crash_screen();
    }
}
