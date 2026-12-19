#include "engine/watchdog/hang_detector.h"

OSAlarm *alarm_construct(OSAlarm *alarm) {
    alarm_create(alarm);
    return alarm;
}
