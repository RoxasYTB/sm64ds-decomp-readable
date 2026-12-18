extern unsigned int gSoftFpStatus;

/* Return the address of the soft-float status word gSoftFpStatus. The
   soft-double routines (SoftFp_Compare3Way among them) read it through this on
   a NaN: bit 8 enabled sends them to the trap, otherwise they set bit 0.
   Those are the invalid-operation trap-enable and cumulative-flag bits of
   the ARM FPSCR layout (IOE, IOC), the word ARM's floating-point library
   reaches through __rt_fp_status_addr. With no source or probe for that
   name here, the address name stays. */
unsigned int *__rt_fp_status_addr(void) {
    return &gSoftFpStatus;
}
