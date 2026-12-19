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

extern WatchdogAlarm g_watchdog;

void watchdog_alarm_handler(void *);
u8 watchdog_set_suspended(WatchdogAlarm *, int);
u8 watchdog_suspend(WatchdogAlarm *);
void watchdog_reset_base(WatchdogAlarm *);

void set_alarm_if_available(OSAlarm *, long long, OSAlarmHandler, void *);
void alarm_cancel(OSAlarm *);
OSAlarm *alarm_destruct(OSAlarm *);
void alarm_create(OSAlarm *);
OSAlarm *alarm_construct(OSAlarm *);

#ifdef __cplusplus
}
#endif

WatchdogAlarm *watchdog_construct(WatchdogAlarm *);
WatchdogAlarm *watchdog_destruct(WatchdogAlarm *);

#endif
