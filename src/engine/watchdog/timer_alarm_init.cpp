#include "engine/watchdog/hang_detector.h"

OSAlarm *Alarm_Construct(OSAlarm *alarm) {
    Alarm_Create(alarm);
    return alarm;
}
