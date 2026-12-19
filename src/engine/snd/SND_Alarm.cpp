//cpp
/* Sound alarm callbacks (the Nitro SDK's SND_alarm.c), in arm9 .text.
 *
 * The ARM7 driver's alarms call back into the ARM9 through the sound PXI
 * FIFO with the alarm index in the low byte and its id in the next.
 * SNDi_SetAlarmHandler installs a callback and bumps the id, and
 * SNDi_IncAlarmId bumps it when an alarm stops. SNDi_CallAlarmHandler runs
 * the callback only if the id still matches, so a late message from a
 * stopped alarm is dropped.
 *
 * pret's pokediamond SND_alarm.c defines these four functions in this
 * order. mwccarm emits the bodies in reverse, so the ROM runs from
 * SNDi_CallAlarmHandler up to SND_AlarmInit.
 */
#include "types.h"
#include "nitro/snd/alarm.h"

#define SND_ALARM_SLOT_MASK 0xff /* the alarm index: bits 0-7 the callback slot, bits 8-15 its id */

#define SND_ALARM_COUNT 8

typedef struct AlarmCallback {
    SNDAlarmCallback cb; /* 0x0 */
    void *data;          /* 0x4 */
    u8 id;               /* 0x8 */
    u8 padding[3];       /* 0x9 */
} AlarmCallback;

extern "C" {

/* sCallbackTable: eight {callback, argument, id} rows. C linkage so mwcc
 * does not emit an empty __sinit for this zero-filled POD array. */
#pragma cplusplus off
AlarmCallback sCallbackTable[SND_ALARM_COUNT];
#pragma cplusplus on

void SND_AlarmInit(void) {
    for (s32 i = 0; i < SND_ALARM_COUNT; i++) {
        sCallbackTable[i].cb = 0;
        sCallbackTable[i].data = 0;
        sCallbackTable[i].id = 0;
    }
}

void SNDi_IncAlarmId(u32 idx) {
    AlarmCallback *ac = &sCallbackTable[idx];
    ac->id++;
}

u8 SNDi_SetAlarmHandler(u32 idx, SNDAlarmCallback cb, void *data) {
    AlarmCallback *ac = &sCallbackTable[idx];
    ac->cb = cb;
    ac->data = data;
    ac->id++;
    return ac->id;
}

void SNDi_CallAlarmHandler(s32 idx) {
    AlarmCallback *ac = &sCallbackTable[idx & SND_ALARM_SLOT_MASK];
    if (((idx >> 8) & SND_ALARM_SLOT_MASK) != ac->id)
        return;
    if (ac->cb == 0)
        return;
    ac->cb(ac->data);
}
}
