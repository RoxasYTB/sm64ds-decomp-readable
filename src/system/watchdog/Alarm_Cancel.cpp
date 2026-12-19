#include "system/watchdog.h"

void Alarm_Cancel(OSAlarm *alarm) {
    OS_CancelAlarm(alarm);
}
