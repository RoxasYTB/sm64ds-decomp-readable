/* OSi_SetTimerReserved (the Nitro SDK's os_timer.c): mark a hardware timer
 * as taken by the OS. OS_InitTick reserves timer 0 and OS_InitAlarm timer 1. */
extern unsigned short OSi_TimerReserved; /* OSi_TimerReserved */

void OSi_SetTimerReserved(int timerNum) {
    OSi_TimerReserved |= (1 << timerNum);
}
