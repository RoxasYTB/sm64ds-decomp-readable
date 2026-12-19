#include "engine/watchdog/hang_detector.h"

void alarm_create(OSAlarm* alarm)
{
    OS_CreateAlarm(alarm);
}
