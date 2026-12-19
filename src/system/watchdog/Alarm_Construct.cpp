#include "system/watchdog.h"

OSAlarm *Alarm_Construct(OSAlarm *alarm) {
    Alarm_Create(alarm);
    return alarm;
}
