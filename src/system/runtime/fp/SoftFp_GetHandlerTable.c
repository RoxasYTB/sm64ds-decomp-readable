extern unsigned char gSoftFpHandlerTable[];

/* Return the address of the floating-point handler table gSoftFpHandlerTable:
   a head word, then the five handlers func_0206de14 in cstd4.cpp picks by
   the exception bits 26..30 of its flags word (its FpHandlerTable).
   _fp_init clears it at startup. */
void *SoftFp_GetHandlerTable(void)
{
    return gSoftFpHandlerTable;
}
