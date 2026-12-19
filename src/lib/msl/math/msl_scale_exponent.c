extern double copysign(double, double);

#define LDEXP_EXP_MASK     0x7ff00000
#define LDEXP_MANT_MASK_HI 0xfffff
#define LDEXP_ABS_MASK_HI  0x7fffffff
#define LDEXP_KEEP_MASK_HI 0x800fffff
#define LDEXP_EXP_SHIFT    20
#define LDEXP_EXP_INF      0x7ff
#define LDEXP_EXP_MAX      0x7fe
#define LDEXP_SUBNORMAL_SHIFT 54
#define LDEXP_TWO54        1.80143985094819840000e+16
#define LDEXP_TWOM54       5.55111512312578270212e-17
#define LDEXP_HUGE         1.0e+300
#define LDEXP_TINY         1.0e-300
#define LDEXP_N_LIMIT      50000
#define LDEXP_FP_NAN       1
#define LDEXP_FP_INFINITE  2
#define LDEXP_FP_ZERO      3
#define LDEXP_FP_NORMAL    4
#define LDEXP_FP_SUBNORMAL 5

static inline int fpclassify_(double x)
{
    union {
        double d;
        int w[2];
    } u;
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

double ldexp(double x, int n)
{
    int hx, lx, k;
    if (fpclassify_(x) <= LDEXP_FP_INFINITE || x == 0.0)
        return x;
    hx = ((int*)&x)[1];
    lx = ((int*)&x)[0];
    k = (hx & LDEXP_EXP_MASK) >> LDEXP_EXP_SHIFT;
    if (k == 0) {
        if ((lx | (hx & LDEXP_ABS_MASK_HI)) == 0)
            return x;
        x = x * LDEXP_TWO54;
        hx = ((int*)&x)[1];
        k = ((hx & LDEXP_EXP_MASK) >> LDEXP_EXP_SHIFT) - LDEXP_SUBNORMAL_SHIFT;
        if (n < -LDEXP_N_LIMIT)
            return LDEXP_TINY * x;
    }
    if (k == LDEXP_EXP_INF)
        return x + x;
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
