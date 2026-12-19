#include "base_types.h"
#include "engine/watchdog/hang_detector.h"
#include "nitro/os/os_cpu_mode.h"
#include "nitro/os/os_alarms.h"

extern "C" {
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

inline WatchdogAlarm::WatchdogAlarm() {
    Watchdog_Construct(this);
}

typedef char WatchdogAlarm_must_be_0x44[sizeof(WatchdogAlarm) == 0x44 ? 1 : -1];

unsigned short gHeldKeysHistory[32];
WatchdogAlarm gWatchdog;

u8 gAsyncJobThread[0x94];
