#ifndef PRIVATE_WATCHDOG_ALARM_H
#define PRIVATE_WATCHDOG_ALARM_H

/*
 * The game's watchdog: one file-scope object, gWatchdog, built around a
 * Nitro SDK alarm. __sinit_Watchdog_SetSuspended.cpp constructs it (Watchdog_Construct)
 * and registers its destructor (Watchdog_Destruct).
 *
 * Watchdog_AlarmHandler, the alarm handler, re-arms the alarm for what is left of
 * limit since base, and once it is used up enters the fatal-error spin
 * (SpinOnCrashScreen) unless input bit 0x2000 is held. Watchdog_ResetBase resets base
 * to the current tick; long jobs call it between steps. Watchdog_SetSuspended sets
 * suspended and answers the old value, cancelling the alarm while it is set
 * and re-arming it for limit when it is cleared; Watchdog_Suspend suspends.
 *
 * The alarm goes through a thin layer over the SDK calls: Alarm_Construct
 * creates it (Alarm_Create, OS_CreateAlarm) and Alarm_Destruct cancels it
 * (Alarm_Cancel, OS_CancelAlarm), each answering the alarm; SetAlarmIfAvailable
 * sets it (OS_SetAlarm) once OS_IsAlarmAvailable says the alarm system is up.
 *
 * The parameters are unnamed on purpose: a named parameter in a shared
 * declaration costs every including C++ file an @NNN number.
 */

#include "types.h"
#include "nitro/os/alarm.h"

typedef struct WatchdogAlarm {
    OSAlarm alarm; /* 0x00 */
    int unread_2c; /* 0x2c -- zeroed by Watchdog_Construct, never read */
    u64 limit;     /* 0x30 */
    u64 base;      /* 0x38 */
    u8 suspended;  /* 0x40 */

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

/* C++ linkage. The constructor and destructor match these bodies and also
   emit C2 and D2, and the next function starts where each of these ends. */
WatchdogAlarm *Watchdog_Construct(WatchdogAlarm *);
WatchdogAlarm *Watchdog_Destruct(WatchdogAlarm *);

#endif
