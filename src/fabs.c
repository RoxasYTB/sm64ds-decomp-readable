#define F64_HI_ABS_MASK 0x7fffffff /* the high word without the sign */

/* MSL fabs: clear the sign bit in x's high word. */
double fabs(double x) {
    ((int *)&x)[1] &= F64_HI_ABS_MASK;
    return x;
}
