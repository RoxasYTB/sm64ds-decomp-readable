//cpp
/* OS_InitVAlarm (the Nitro SDK's os_valarm.c). This SDK's version keeps no
 * frame counters: it only empties the alarm queue and masks V-count. */
#include "nitro/os/interrupt.h"

extern "C" {
extern volatile u16 OSi_UseVAlarm;
extern u32 OSi_VAlarmQueue[2]; /* head, tail */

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
