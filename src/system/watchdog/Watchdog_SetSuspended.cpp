//cpp
#include "types.h"
#include "private/watchdog_alarm.h"
#include "nitro/os/system.h"
#include "nitro/os/alarm.h"

extern "C" {

/* Set the suspended flag and return the old one. Clearing it re-arms the
   alarm for the full limit with Watchdog_AlarmHandler as the handler; setting it
   cancels the alarm through Alarm_Cancel. */
u8 Watchdog_SetSuspended(WatchdogAlarm *self, int suspended) {
    OSIntrMode saved = OS_DisableInterrupts();
    u8 oldVal = self->suspended;
    self->suspended = suspended;

    if (oldVal != 0 && suspended == 0) {
        SetAlarmIfAvailable(&self->alarm, self->limit, Watchdog_AlarmHandler, self);
    } else if (oldVal == 0 && suspended != 0) {
        Alarm_Cancel(&self->alarm);
    }

    OS_RestoreInterrupts(saved);
    return oldVal;
}
}

/* File-scope watchdog. mwcc emits __sinit_Watchdog_SetSuspended.cpp: the
   constructor calls Watchdog_Construct, then registers the destructor.
   ~WatchdogAlarm is not defined here. It is aliased onto Watchdog_Destruct,
   which stays in Watchdog_Destruct.cpp. The registration node is the 12 bytes
   at gWatchdogDtorNode. The main loop's 32-entry ring gHeldKeysHistory sits
   between that node and the alarm, so this TU's one .bss run owns it
   too. The alarm is 0x44 bytes; gAsyncJobThread is the next symbol. */
inline WatchdogAlarm::WatchdogAlarm() {
    Watchdog_Construct(this);
}

typedef char WatchdogAlarm_must_be_0x44[sizeof(WatchdogAlarm) == 0x44 ? 1 : -1];

unsigned short gHeldKeysHistory[32];
WatchdogAlarm gWatchdog;

/* The OSThread AsyncJob_IsDone runs the card/IRQ work on, laid out after this
   file's own .bss (gWatchdogDtorNode..gAsyncJobThread). One object so the thread
   structure's configured interior labels keep their addresses. */
u8 gAsyncJobThread[0x94];
