#include "base_types.h"
#include "engine/watchdog/hang_detector.h"
#include "nitro/os/os_cpu_mode.h"
#include "nitro/os/os_alarms.h"

extern "C" {
u8 watchdog_set_suspended(WatchdogAlarm *self, int suspended) {
    OSIntrMode saved = OS_DisableInterrupts();
    u8 old_val = self->suspended;
    self->suspended = suspended;

    if (old_val != 0 && suspended == 0) {
        set_alarm_if_available(&self->alarm, self->limit, watchdog_alarm_handler, self);
    } else if (old_val == 0 && suspended != 0) {
        alarm_cancel(&self->alarm);
    }

    OS_RestoreInterrupts(saved);
    return old_val;
}
}

inline WatchdogAlarm::WatchdogAlarm() {
    watchdog_construct(this);
}

typedef char WatchdogAlarmMustBe0x44[sizeof(WatchdogAlarm) == 0x44 ? 1 : -1];

unsigned short g_held_keys_history[32];
WatchdogAlarm g_watchdog;

u8 g_async_job_thread[0x94];
