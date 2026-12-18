#include "private/watchdog_alarm.h"

/* Create the alarm (Alarm_Create, OS_CreateAlarm) and return it. The
   watchdog's constructor Watchdog_Construct starts with it. */
OSAlarm *Alarm_Construct(OSAlarm *alarm) {
    Alarm_Create(alarm);
    return alarm;
}
