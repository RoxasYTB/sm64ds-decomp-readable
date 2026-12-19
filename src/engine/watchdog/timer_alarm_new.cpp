#include "engine/watchdog/hang_detector.h"

void Alarm_Create(OSAlarm *alarm) {
    OS_CreateAlarm(alarm);
}
