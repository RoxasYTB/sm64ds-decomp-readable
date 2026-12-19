#include "private/watchdog_alarm.h"

void Alarm_Cancel(OSAlarm *alarm) {
    OS_CancelAlarm(alarm);
}
