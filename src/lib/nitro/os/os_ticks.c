#include "base_types.h"
#include "nitro/os/os_cpu_mode.h"
#include "nitro/os/os_interrupts.h"
#include "nitro/hw/io_registers.h"

#define OS_TICK_COUNTER_MASK 0xffffffffffffULL
#define OS_TM0CNT_L_TOP_BIT 0x8000

#define OSi_TICK_TIMERCONTROL 0xc1

extern void OSi_SetTimerReserved(int timerNum);

u16 OSi_UseTick;
int OSi_NeedResetTimer;
volatile u64 OSi_TickCounter;

void OSi_CountUpTick(void);

void OS_InitTick(void) {
    if (OSi_UseTick != 0)
        return;
    OSi_UseTick = 1;
    OSi_SetTimerReserved(0);
    OSi_TickCounter = 0;
    REG_TM0CNT_H = 0;
    REG_TM0CNT_L = 0;
    REG_TM0CNT_H = OSi_TICK_TIMERCONTROL;
    OS_SetIrqFunction(OS_IE_TIMER0, OSi_CountUpTick);
    OS_EnableIrqMask(OS_IE_TIMER0);
    OSi_NeedResetTimer = 0;
}

void OSi_CountUpTick(void) {
    OSi_TickCounter++;
    if (OSi_NeedResetTimer != 0) {
        REG_TM0CNT_H = 0;
        REG_TM0CNT_L = 0;
        REG_TM0CNT_H = OSi_TICK_TIMERCONTROL;
        OSi_NeedResetTimer = 0;
    }
    OSi_EnterTimerCallback(0, (void (*)(void *))OSi_CountUpTick, 0);
}

long long OS_GetTick(void) {
    OSIntrMode saved = OS_DisableInterrupts();
    volatile u16 countL = REG_TM0CNT_L;
    volatile u64 countH = OSi_TickCounter & OS_TICK_COUNTER_MASK;
    if ((REG_IF & OS_IE_TIMER0) && !(countL & OS_TM0CNT_L_TOP_BIT))
        countH = countH + 1;
    OS_RestoreInterrupts(saved);
    return (countH << 16) | countL;
}

int OS_GetTickLo(void) {
    return REG_TM0CNT_L;
}
