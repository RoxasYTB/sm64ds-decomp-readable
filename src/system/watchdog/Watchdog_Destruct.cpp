#include "private/watchdog_alarm.h"

WatchdogAlarm *Watchdog_Destruct(WatchdogAlarm *w) {
    Alarm_Destruct(&w->alarm);
    return w;
}
