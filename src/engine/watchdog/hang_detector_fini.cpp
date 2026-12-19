#include "engine/watchdog/hang_detector.h"

WatchdogAlarm *watchdog_destruct(WatchdogAlarm *w) {
    alarm_destruct(&w->alarm);
    return w;
}
