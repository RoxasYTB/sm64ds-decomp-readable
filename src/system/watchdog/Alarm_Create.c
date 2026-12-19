#include "private/watchdog_alarm.h"

void Alarm_Create(OSAlarm *alarm) {
    OS_CreateAlarm(alarm);
}
