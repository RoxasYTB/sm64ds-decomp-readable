#include "system/watchdog.h"

OSAlarm *Alarm_Destruct(OSAlarm *alarm) {
    Alarm_Cancel(alarm);
    return alarm;
}
