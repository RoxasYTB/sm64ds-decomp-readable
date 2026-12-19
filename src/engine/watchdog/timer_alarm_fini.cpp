#include "engine/watchdog/hang_detector.h"

OSAlarm* alarm_destruct(OSAlarm* alarm)
{
    alarm_cancel(alarm);
    return alarm;
}
