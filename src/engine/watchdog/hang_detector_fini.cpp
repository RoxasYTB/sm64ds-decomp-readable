#include "engine/watchdog/hang_detector.h"

WatchdogAlarm *Watchdog_Destruct(WatchdogAlarm *w) {
    Alarm_Destruct(&w->alarm);
    return w;
}
