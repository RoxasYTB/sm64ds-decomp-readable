#include "nitro/os/interrupt.h"

extern "C" {
extern volatile u16 OSi_UseVAlarm;
extern u32 OSi_VAlarmQueue[2];

void OS_InitVAlarm(void) {
    if (OSi_UseVAlarm != 0)
        return;
    u32 *queue = OSi_VAlarmQueue;
    OSi_UseVAlarm = 1;
    queue[0] = 0;
    queue[1] = 0;
    OS_DisableIrqMask(OS_IE_V_COUNT);
}
}
