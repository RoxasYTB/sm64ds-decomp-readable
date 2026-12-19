extern double copysign(double, double);

#define LDEXP_EXP_MASK     0x7ff00000 /* the exponent of a double, in its high word */
#define LDEXP_MANT_MASK_HI 0xfffff    /* the top 20 mantissa bits, in the high word */
#define LDEXP_ABS_MASK_HI  0x7fffffff /* the high word without its sign */
#define LDEXP_KEEP_MASK_HI 0x800fffff /* the high word without its exponent: sign and mantissa */
#define LDEXP_EXP_SHIFT    20
#define LDEXP_EXP_INF      0x7ff      /* the all-ones exponent of an infinity or NaN */
#define LDEXP_EXP_MAX      0x7fe      /* the largest finite exponent */
#define LDEXP_SUBNORMAL_SHIFT 54      /* a subnormal is scaled by 2^54 to normalise it */
#define LDEXP_TWO54        1.80143985094819840000e+16 /* 2^54 */
#define LDEXP_TWOM54       5.55111512312578270212e-17 /* 2^-54 */
#define LDEXP_HUGE         1.0e+300   /* overflow: huge * copysign(huge, x) */
#define LDEXP_TINY         1.0e-300   /* underflow */
#define LDEXP_N_LIMIT      50000      /* |n| beyond this over- or underflows whatever x is */
/* fpclassify's classes */
#define LDEXP_FP_NAN       1
#define LDEXP_FP_INFINITE  2
#define LDEXP_FP_ZERO      3
#define LDEXP_FP_NORMAL    4
#define LDEXP_FP_SUBNORMAL 5

static inline int fpclassify_(double x) {
    union { double d; int w[2]; } u;
    u.d = x;
    switch (u.w[1] & LDEXP_EXP_MASK) {
    case LDEXP_EXP_MASK:
        if ((u.w[1] & LDEXP_MANT_MASK_HI) != 0 || u.w[0] != 0)
            return LDEXP_FP_NAN;
        return LDEXP_FP_INFINITE;
    case 0:
        if ((u.w[1] & LDEXP_MANT_MASK_HI) != 0 || u.w[0] != 0)
            return LDEXP_FP_SUBNORMAL;
        return LDEXP_FP_ZERO;
    }
    return LDEXP_FP_NORMAL;
}

/* MSL ldexp (fdlibm scalbn's body): x * 2^n by editing the exponent field.
   Infinity, NaN and zero (the inlined fpclassify) come back as they are. A
   subnormal x is first scaled by 2^54. Overflow returns huge * copysign
   (huge, x) with huge 1e300 and underflow tiny * copysign(tiny, x) with
   tiny 1e-300, so the soft-float multiply raises the right result. */
double ldexp(double x, int n) {
    int hx, lx, k;
    if (fpclassify_(x) <= LDEXP_FP_INFINITE || x == 0.0) return x;
    hx = ((int*)&x)[1];
    lx = ((int*)&x)[0];
    k = (hx & LDEXP_EXP_MASK) >> LDEXP_EXP_SHIFT;
    if (k == 0) {
        if ((lx | (hx & LDEXP_ABS_MASK_HI)) == 0) return x;
        x = x * LDEXP_TWO54;
        hx = ((int*)&x)[1];
        k = ((hx & LDEXP_EXP_MASK) >> LDEXP_EXP_SHIFT) - LDEXP_SUBNORMAL_SHIFT;
        if (n < -LDEXP_N_LIMIT) return LDEXP_TINY * x;
    }
    if (k == LDEXP_EXP_INF) return x + x;
    k = k + n;
    if (k > LDEXP_EXP_MAX)
        return LDEXP_HUGE * copysign(LDEXP_HUGE, x);
    if (k > 0) {
        ((int*)&x)[1] = (hx & LDEXP_KEEP_MASK_HI) | (k << LDEXP_EXP_SHIFT);
        return x;
    }
    if (k <= -LDEXP_SUBNORMAL_SHIFT) {
        if (n > LDEXP_N_LIMIT)
            return LDEXP_HUGE * copysign(LDEXP_HUGE, x);
        else
            return LDEXP_TINY * copysign(LDEXP_TINY, x);
    }
    k += LDEXP_SUBNORMAL_SHIFT;
    ((int*)&x)[1] = (hx & LDEXP_KEEP_MASK_HI) | (k << LDEXP_EXP_SHIFT);
    return LDEXP_TWOM54 * x;
}
