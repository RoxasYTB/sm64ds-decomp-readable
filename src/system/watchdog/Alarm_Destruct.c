#include "private/watchdog_alarm.h"

/* Cancel the alarm (Alarm_Cancel, OS_CancelAlarm) and return it. */
OSAlarm *Alarm_Destruct(OSAlarm *alarm) {
    Alarm_Cancel(alarm);
    return alarm;
}
