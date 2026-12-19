#define F64_HI_ABS_MASK    0x7fffffff
#define F64_HI_EXP_ALL_ONES 0x7ff00000
#define F64_HI_IMPLICIT_BIT 0x100000
#define F64_EXP_SHIFT      20
#define F64_EXP_BIAS_HALF  0x3fe
#define F64_HI_KEEP_SIGN_MANT 0x800fffff
#define F64_HI_EXP_HALF    0x3fe00000
#define F64_SUBNORMAL_SCALE 54

extern double _dmul(double x, double y);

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
