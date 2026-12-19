#ifndef SYSTEM_WATCHDOG_H
#define SYSTEM_WATCHDOG_H

#include "base_types.h"
#include "nitro/os/os_alarms.h"

typedef struct HangAlarm {
    OSAlarm alarm;
    int unread_2c;
    u64 limit;
    u64 base;
    u8 suspended;

#ifdef __cplusplus
    HangAlarm();
    ~HangAlarm();
#endif
} HangAlarm;

#ifdef __cplusplus
extern "C" {
#endif

extern HangAlarm g_watchdog;

void watchdog_alarm_handler(void*);
u8 watchdog_set_suspended(HangAlarm*, int);
u8 watchdog_suspend(HangAlarm*);
void watchdog_reset_base(HangAlarm*);

void set_alarm_if_available(OSAlarm*, long long, OSAlarmHandler, void*);
void alarm_cancel(OSAlarm*);
OSAlarm* alarm_destruct(OSAlarm*);
void alarm_create(OSAlarm*);
OSAlarm* alarm_construct(OSAlarm*);

#ifdef __cplusplus
}
#endif

HangAlarm* watchdog_construct(HangAlarm*);
HangAlarm* watchdog_destruct(HangAlarm*);

#endif
