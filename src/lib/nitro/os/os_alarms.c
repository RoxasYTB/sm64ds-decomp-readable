#include "base_types.h"
#include "nitro/os/os_cpu_mode.h"
#include "nitro/os/os_interrupts.h"
#include "nitro/os/os_irq_check.h"
#include "nitro/os/os_alarms.h"
#include "nitro/os/os_ticks.h"
#include "nitro/hw/io_registers.h"

#define OS_ALARM_TIMER_OVERDUE 0xfffe
#define OS_ALARM_TIMER_RANGE   0x10000

#define OSi_TICK_TIMERCONTROL 0xc1

typedef struct OSiAlarmQueue {
    OSAlarm* head;
    OSAlarm* tail;
} OSiAlarmQueue;

extern void OSi_SetTimerReserved(int timer_num);

u16 OSi_UseAlarm;
OSiAlarmQueue OSi_AlarmQueue;

void OSi_AlarmHandler(void* arg);
void OSi_InsertAlarm(OSAlarm* alarm, u64 fire);
void OSi_ArrangeTimer(void);

void OSi_SetTimer(OSAlarm* alarm)
{
    long long tick;
    long long delta;
    u16 timer_count;
    tick = OS_GetTick();
    REG_TM1CNT_H = 0;
    delta = alarm->fire - tick;
    OSi_EnterTimerCallback(1, OSi_AlarmHandler, 0);
    if (delta < 0)
        timer_count = OS_ALARM_TIMER_OVERDUE;
    else if (delta < OS_ALARM_TIMER_RANGE)
        timer_count = (u16) ~(u32)delta;
    else
        timer_count = 0;
    REG_TM1CNT_L = timer_count;
    REG_TM1CNT_H = OSi_TICK_TIMERCONTROL;
    OS_EnableIrqMask(OS_IE_TIMER1);
}

void OS_InitAlarm(void)
{
    if (OSi_UseAlarm != 0)
        return;
    OSi_UseAlarm = 1;
    OSi_SetTimerReserved(1);
    OSi_AlarmQueue.head = 0;
    OSi_AlarmQueue.tail = 0;
    OS_DisableIrqMask(OS_IE_TIMER1);
}

int OS_IsAlarmAvailable(void)
{
    return OSi_UseAlarm;
}

void OS_CreateAlarm(OSAlarm* alarm)
{
    alarm->handler = 0;
    alarm->tag = 0;
}

void OSi_InsertAlarm(OSAlarm* alarm, u64 fire)
{
    OSAlarm* next;

    if (alarm->period != 0) {
        u64 now_tick = OS_GetTick();
        fire = alarm->start;
        if (fire < now_tick)
            fire = fire + ((now_tick - fire) / alarm->period + 1) * alarm->period;
    }
    alarm->fire = fire;

    next = OSi_AlarmQueue.head;
    if (next != 0) {
        do {
            if ((long long)(fire - next->fire) < 0) {
                alarm->prev = next->prev;
                next->prev = alarm;
                alarm->next = next;
                if (alarm->prev) {
                    alarm->prev->next = alarm;
                    return;
                }
                OSi_AlarmQueue.head = alarm;
                OSi_SetTimer(alarm);
                return;
            }
            next = next->next;
        } while (next);
    }

    alarm->next = 0;
    {
        OSAlarm* prev = OSi_AlarmQueue.tail;
        OSi_AlarmQueue.tail = alarm;
        alarm->prev = prev;
        if (prev) {
            prev->next = alarm;
            return;
        }
    }
    OSi_AlarmQueue.tail = alarm;
    OSi_AlarmQueue.head = alarm;
    OSi_SetTimer(alarm);
}

void OS_SetAlarm(OSAlarm* alarm, long long now_tick, OSAlarmHandler handler, void* arg)
{
    OSIntrMode prev_intr;
    if (alarm == 0 || alarm->handler != 0)
        OS_Terminate();
    prev_intr = OS_DisableInterrupts();
    alarm->period = 0;
    alarm->handler = handler;
    alarm->arg = arg;
    OSi_InsertAlarm(alarm, OS_GetTick() + now_tick);
    OS_RestoreInterrupts(prev_intr);
}

void OS_CancelAlarm(OSAlarm* alarm)
{
    OSIntrMode prev_intr = OS_DisableInterrupts();
    OSAlarm* next;
    if (alarm->handler == 0) {
        OS_RestoreInterrupts(prev_intr);
        return;
    }
    next = alarm->next;
    if (next == 0)
        OSi_AlarmQueue.tail = alarm->prev;
    else
        next->prev = alarm->prev;
    if (alarm->prev != 0) {
        alarm->prev->next = next;
    } else {
        OSi_AlarmQueue.head = next;
        if (next != 0)
            OSi_SetTimer(next);
    }
    alarm->handler = 0;
    alarm->period = 0;
    OS_RestoreInterrupts(prev_intr);
}

asm void OSi_AlarmHandler(void *arg) {
    stmdb sp!, {lr}
    bl OSi_ArrangeTimer
    ldmia sp!, {lr}
    bx lr
}

void OSi_ArrangeTimer(void)
{
    OSAlarm* alarm;
    OSAlarmHandler handler;
    OSAlarm* next;
    u64 now_tick;
    REG_TM1CNT_H = 0;
    OS_DisableIrqMask(OS_IE_TIMER1);
    OS_SetIrqCheckFlag(OS_IE_TIMER1);
    now_tick = OS_GetTick();
    alarm = OSi_AlarmQueue.head;
    if (alarm == 0)
        return;
    if (now_tick < alarm->fire) {
        OSi_SetTimer(alarm);
        return;
    }
    next = alarm->next;
    OSi_AlarmQueue.head = next;
    if (next == 0)
        OSi_AlarmQueue.tail = 0;
    else
        next->prev = 0;
    handler = alarm->handler;
    if (alarm->period == 0)
        alarm->handler = 0;
    if (handler != 0)
        handler(alarm->arg);
    if (alarm->period != 0) {
        alarm->handler = handler;
        OSi_InsertAlarm(alarm, 0);
    }
    if (OSi_AlarmQueue.head != 0)
        OSi_SetTimer(OSi_AlarmQueue.head);
}
