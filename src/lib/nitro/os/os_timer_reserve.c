extern unsigned short OSi_TimerReserved;

void OSi_SetTimerReserved(int timer_num)
{
    OSi_TimerReserved |= (1 << timer_num);
}
