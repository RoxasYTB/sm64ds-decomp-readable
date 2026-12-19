#include "base_types.h"
#include "nitro/snd/snd_alarms.h"

#define SND_ALARM_SLOT_MASK 0xff

#define SND_ALARM_COUNT 8

typedef struct alarm_fired_callback {
    SNDAlarmCallback cb;
    void* data;
    u8 id;
    u8 padding[3];
} alarm_fired_callback;

extern "C" {
#pragma cplusplus off
alarm_fired_callback sCallbackTable[SND_ALARM_COUNT];
#pragma cplusplus on

void SND_AlarmInit(void)
{
    for (s32 i = 0; i < SND_ALARM_COUNT; i++) {
        sCallbackTable[i].cb = 0;
        sCallbackTable[i].data = 0;
        sCallbackTable[i].id = 0;
    }
}

void SNDi_IncAlarmId(u32 idx)
{
    alarm_fired_callback* ac = &sCallbackTable[idx];
    ac->id++;
}

u8 SNDi_SetAlarmHandler(u32 idx, SNDAlarmCallback cb, void* data)
{
    alarm_fired_callback* ac = &sCallbackTable[idx];
    ac->cb = cb;
    ac->data = data;
    ac->id++;
    return ac->id;
}

void SNDi_CallAlarmHandler(s32 idx)
{
    alarm_fired_callback* ac = &sCallbackTable[idx & SND_ALARM_SLOT_MASK];
    if (((idx >> 8) & SND_ALARM_SLOT_MASK) != ac->id)
        return;
    if (ac->cb == 0)
        return;
    ac->cb(ac->data);
}
}
