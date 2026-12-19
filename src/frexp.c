#define F64_HI_ABS_MASK    0x7fffffff /* the high word without the sign */
#define F64_HI_EXP_ALL_ONES 0x7ff00000 /* the high word of infinity: exponent all ones */
#define F64_HI_IMPLICIT_BIT 0x100000   /* below this the exponent field is 0: a subnormal */
#define F64_EXP_SHIFT      20
#define F64_EXP_BIAS_HALF  0x3fe       /* biased exponent of 0.5 */
#define F64_HI_KEEP_SIGN_MANT 0x800fffff /* sign and the top 20 mantissa bits */
#define F64_HI_EXP_HALF    0x3fe00000  /* exponent field of 0.5 */
#define F64_SUBNORMAL_SCALE 54          /* x is multiplied by 2^54 */


extern double _dmul(double x, double y);
/* MSL frexp (fdlibm's body): split x into a fraction in [0.5, 1) and a
   power of two in *eptr. Zero, infinity and NaN come back as they are with
   *eptr = 0. A subnormal is first scaled by 2^54 (_dmul, the
   soft-double multiply) and the exponent corrected by -54. */
double frexp(double x, int *eptr) {
    int hi = ((int *)(&x))[1];
    int lo = ((int *)(&x))[0];
    int ix;
    *eptr = 0;
    ix = hi & F64_HI_ABS_MASK;
    if ((ix >= F64_HI_EXP_ALL_ONES) || ((ix | lo) == 0)) {
        return x;
    }
    if (ix < F64_HI_IMPLICIT_BIT) {
        x = _dmul(x, 0x1.0p54);
        hi = ((int *)(&x))[1];
        *eptr = -F64_SUBNORMAL_SCALE;
        ix = hi & F64_HI_ABS_MASK;
    }
    *eptr += (ix >> F64_EXP_SHIFT) - F64_EXP_BIAS_HALF;
    hi = (hi & F64_HI_KEEP_SIGN_MANT) | F64_HI_EXP_HALF;
    ((int *)(&x))[1] = hi;
    return x;
}
