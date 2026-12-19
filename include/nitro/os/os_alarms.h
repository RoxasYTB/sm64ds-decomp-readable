#ifndef NITRO_OS_ALARM_H
#define NITRO_OS_ALARM_H

#include "base_types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef void (*OSAlarmHandler)(void *);

typedef struct OSiAlarm {
    OSAlarmHandler handler;
    void *arg;
    u32 tag;
    u64 fire;
    struct OSiAlarm *prev;
    struct OSiAlarm *next;
    u64 period;
    u64 start;
} OSAlarm;

void OS_InitAlarm(void);
int OS_IsAlarmAvailable(void);
void OS_CreateAlarm(OSAlarm *);
void OS_SetAlarm(OSAlarm *, long long, OSAlarmHandler, void *);
void OS_CancelAlarm(OSAlarm *);

#ifdef __cplusplus
}
#endif

#endif
