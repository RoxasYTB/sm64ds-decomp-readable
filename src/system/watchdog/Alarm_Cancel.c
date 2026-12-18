/* Alarm_Cancel -- tail-call veneer to OS_CancelAlarm:
 * ldr ip, [pc]; bx ip; then the target's address.
 * The veneer never touches r0: the alarm it is called with (the watchdog's)
 * rides straight into OS_CancelAlarm.
 */
#include "private/watchdog_alarm.h"

void Alarm_Cancel(OSAlarm *alarm) {
    OS_CancelAlarm(alarm);
}
