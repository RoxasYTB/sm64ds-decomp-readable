#include "private/watchdog_alarm.h"

/* The watchdog alarm's destructor, which __sinit_Watchdog_SetSuspended.cpp registers:
   cancel it (Alarm_Destruct) and return it. */
WatchdogAlarm *Watchdog_Destruct(WatchdogAlarm *w) {
    Alarm_Destruct(&w->alarm);
    return w;
}
