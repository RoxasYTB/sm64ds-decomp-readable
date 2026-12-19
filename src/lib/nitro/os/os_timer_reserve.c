extern unsigned short OSi_TimerReserved;

void OSi_SetTimerReserved(int timerNum)
{
    OSi_TimerReserved |= (1 << timerNum);
}
