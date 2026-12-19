//cpp
/* OS tick counter (the Nitro SDK's os_tick.c), in arm9 .text.
 *
 * pret/pokediamond's NitroSDK OS_tick.c defines, in this order: OS_InitTick,
 * OS_IsTickAvailable, OSi_CountUpTick, OS_GetTick and OS_GetTickLo. mwccarm
 * defers C bodies and emits them in reverse, so the ROM runs bottom-up from
 * OS_GetTickLo to OS_InitTick. Nothing calls
 * OS_IsTickAvailable, so the linker dropped it.
 *
 * Timer 0 counts at the system clock / 64. Its overflow IRQ increments the
 * 48-bit high part, OSi_TickCounter, and a tick is (high << 16) | TM0CNT_L.
 */
#include "types.h"
#include "nitro/os/system.h"
#include "nitro/os/interrupt.h"
#include "nitro/hw/registers.h"

#define OS_TICK_COUNTER_MASK 0xffffffffffffULL /* OSi_TickCounter keeps 48 bits */
#define OS_TM0CNT_L_TOP_BIT 0x8000

#define OSi_TICK_TIMERCONTROL 0xc1 /* enable, IRQ, prescaler /64 */

extern "C" {

extern void OSi_SetTimerReserved(int timerNum);

u16 OSi_UseTick;          /* OSi_UseTick */
int OSi_NeedResetTimer;          /* OSi_NeedResetTimer */
volatile u64 OSi_TickCounter; /* OSi_TickCounter */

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
    // OSi_CountUpTick is also the timer 0 OSIrqFunction (void(void)), so it
    // is cast to the callback type here, as in the SDK.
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
}
