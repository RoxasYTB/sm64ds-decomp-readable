#include "system/watchdog.h"

void Alarm_Create(OSAlarm *alarm) {
    OS_CreateAlarm(alarm);
}
