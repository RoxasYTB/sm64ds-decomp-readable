extern unsigned char gSoftFpHandlerTable[];

void *SoftFp_GetHandlerTable(void)
{
    return gSoftFpHandlerTable;
}
