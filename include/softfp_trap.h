#ifndef SOFTFP_TRAP_H
#define SOFTFP_TRAP_H

/* The packed code the toolchain's soft-float routines hand to the SoftFp_Trap*
 * handlers when an operation raises an IEEE exception: the exception in the high
 * bits, one bit each in the order of the ARM FP status flags, and the routine's own
 * operation code in the low bits. Each routine passes INEXACT on the rounding path
 * and INVALID or OVERFLOW on the out-of-range one; the operation codes are the
 * values each routine passes, named after it. */
#define SOFTFP_EXC_INVALID   0x04000000
#define SOFTFP_EXC_DIVBYZERO 0x08000000
#define SOFTFP_EXC_OVERFLOW  0x10000000
#define SOFTFP_EXC_UNDERFLOW 0x20000000
#define SOFTFP_EXC_INEXACT   0x40000000

/* Bits 22-23, the rounding mode, as in the FP status word (__ieee_status): a
   conversion to an integer passes round-toward-zero; 0 there means "the current
   mode", which SoftFp_DispatchTrap then reads from the status word. */
#define SOFTFP_ROUNDING_MASK     0x00c00000
#define SOFTFP_ROUND_TOWARD_ZERO 0x00c00000
#define SOFTFP_EXC_MASK          0x7c000000

#define SOFTFP_OP_FADD      0x00000001
#define SOFTFP_OP_FSUB      0x00000002
#define SOFTFP_OP_FFIX      0x00000048
#define SOFTFP_OP_COMPARE_FLOAT 0x00000049
#define SOFTFP_OP_DADD      0x00000091
#define SOFTFP_OP_DSUB      0x00000092
#define SOFTFP_OP_DMUL      0x00000093
#define SOFTFP_OP_COMPARE_DOUBLE 0x000000c9
#define SOFTFP_OP_LL_UFROM_D 0x000000f8

#endif /* SOFTFP_TRAP_H */
