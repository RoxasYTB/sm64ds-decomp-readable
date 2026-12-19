#define F64_HI_ABS_MASK  0x7fffffff /* the high word without the sign */
#define F64_HI_SIGN_MASK 0x80000000

/* MSL copysign: x with its sign bit replaced by y's. Only the high word of
   x changes. ldexp calls it for its huge/tiny results. */
double copysign(double x, double y) {
    *(1 + (int *)&x) = (*(1 + (int *)&x) & F64_HI_ABS_MASK) | (*(1 + (int *)&y) & F64_HI_SIGN_MASK);
    return x;
}
