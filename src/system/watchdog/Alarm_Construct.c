#include "private/watchdog_alarm.h"

OSAlarm *Alarm_Construct(OSAlarm *alarm) {
    Alarm_Create(alarm);
    return alarm;
}
