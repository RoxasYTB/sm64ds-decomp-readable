#ifndef SYSTEM_WATCHDOG_H
#define SYSTEM_WATCHDOG_H

#include "base_types.h"
#include "nitro/os/os_alarms.h"

typedef struct WatchdogAlarm {
    OSAlarm alarm;
    int unread_2c;
    u64 limit;
    u64 base;
    u8 suspended;

#ifdef __cplusplus
    WatchdogAlarm();
    ~WatchdogAlarm();
#endif
} WatchdogAlarm;

#ifdef __cplusplus
extern "C" {
#endif

extern WatchdogAlarm gWatchdog;

void Watchdog_AlarmHandler(void *);
u8 Watchdog_SetSuspended(WatchdogAlarm *, int);
u8 Watchdog_Suspend(WatchdogAlarm *);
void Watchdog_ResetBase(WatchdogAlarm *);

void SetAlarmIfAvailable(OSAlarm *, long long, OSAlarmHandler, void *);
void Alarm_Cancel(OSAlarm *);
OSAlarm *Alarm_Destruct(OSAlarm *);
void Alarm_Create(OSAlarm *);
OSAlarm *Alarm_Construct(OSAlarm *);

#ifdef __cplusplus
}
#endif

WatchdogAlarm *Watchdog_Construct(WatchdogAlarm *);
WatchdogAlarm *Watchdog_Destruct(WatchdogAlarm *);

#endif
