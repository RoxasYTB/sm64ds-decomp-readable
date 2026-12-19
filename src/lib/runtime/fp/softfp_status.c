extern unsigned int gSoftFpStatus;

unsigned int* __rt_fp_status_addr(void)
{
    return &gSoftFpStatus;
}
