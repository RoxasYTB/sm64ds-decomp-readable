#include "engine/watchdog/hang_detector.h"

OSAlarm *Alarm_Destruct(OSAlarm *alarm) {
    Alarm_Cancel(alarm);
    return alarm;
}
