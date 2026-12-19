#include "private/watchdog_alarm.h"

OSAlarm *Alarm_Destruct(OSAlarm *alarm) {
    Alarm_Cancel(alarm);
    return alarm;
}
