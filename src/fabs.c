#define F64_HI_ABS_MASK 0x7fffffff

double fabs(double x) {
    ((int *)&x)[1] &= F64_HI_ABS_MASK;
    return x;
}
