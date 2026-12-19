#include "engine/watchdog/hang_detector.h"

void alarm_cancel(OSAlarm *alarm) {
    OS_CancelAlarm(alarm);
}
