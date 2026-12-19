#include "engine/watchdog/hang_detector.h"

void Alarm_Cancel(OSAlarm *alarm) {
    OS_CancelAlarm(alarm);
}
