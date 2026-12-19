#pragma unsigned_char on

#include "base_types.h"
#include "msl/msl_decimal.h"

#define MSL_BASE_DEC               10
#define MSL_BYTE_BITS              8
#define MSL_DECIMAL_MAX_DIGIT      9

#define MSL_FP_NAN       1
#define MSL_FP_INFINITE  2
#define MSL_FP_ZERO      3
#define MSL_FP_NORMAL    4
#define MSL_FP_SUBNORMAL 5
#define MSL_DOUBLE_EXP_MASK_HI    0x7ff00000
#define MSL_DOUBLE_MANT_MASK_HI   0x000fffff
#define MSL_DOUBLE_SIGN_BIT       0x80000000
#define MSL_DOUBLE_IMPLICIT_BIT_HI 0x100000
#define MSL_DOUBLE_PRECISION      53
#define MSL_WORD_BITS             32
#define MSL_SIG_DIGITS_MAX        32
#define MSL_ROUND_HALF            5

extern double frexp(double, int*);
extern double ldexp(double, int);

int __count_trailing_zerol(int w0, ...)
{
    unsigned char* cursor;
    int count;
    unsigned int c;
    if (w0 != 0) {
        cursor = (unsigned char*)&w0;
        count = 0;
        c = *cursor;
        if (c == 0) {
            do {
                ++cursor;
                count += MSL_BYTE_BITS;
                c = *cursor;
            } while (c == 0);
        }
        c = ~c;
        *cursor = c;
        if ((*cursor & 1) == 0)
            return count;
        do {
            count++;
            *cursor = ((int)*cursor >> 1);
        } while (*(volatile unsigned char*)cursor & 1);
        return count;
    }
    return MSL_WORD_BITS;
}

int __must_round(const DecimalDigits* d, int n_digits)
{
    const u8* cursor = d->significand.digits_text + n_digits;
    u8 e = *cursor;
    const u8* end;
    if (e > MSL_ROUND_HALF)
        return 1;
    if (e < MSL_ROUND_HALF)
        return -1;
    cursor = cursor + 1;
    end = d->significand.digits_text + d->significand.length;
    while (cursor < end) {
        if (*cursor != 0)
            return 1;
        cursor = cursor + 1;
    }
    return (d->significand.digits_text[n_digits - 1] & 1) ? 1 : -1;
}

void __dorounddecup(DecimalDigits* d, int len)
{
    unsigned char* base = d->significand.digits_text;
    unsigned char* cursor = base + len - 1;
    for (;;) {
        unsigned char c = *cursor;
        if (c < MSL_DECIMAL_MAX_DIGIT) {
            *cursor = c + 1;
            return;
        }
        if (cursor == base) {
            *cursor = 1;
            d->exponent10++;
            return;
        }
        *cursor-- = 0;
    }
}

void __rounddec(DecimalDigits* value, int length)
{
    int r;
    if (length <= 0)
        return;
    if (length >= value->significand.length)
        return;
    r = __must_round(value, length);
    value->significand.length = length;
    if (r < 0)
        return;
    __dorounddecup(value, length);
}

void __ull2dec(DecimalDigits* result, unsigned long long v)
{
    result->sign = 0;
    result->significand.length = 0;
    if (v != 0) {
        do {
            result->significand.digits_text[result->significand.length++] = (v % MSL_BASE_DEC);
            v /= MSL_BASE_DEC;
        } while (v != 0);
    }
    {
        unsigned char len = result->significand.length;
        unsigned char* s = result->significand.digits_text;
        unsigned char* e = (s + len) - 1;
        while (s < e) {
            unsigned char t = *s;
            *s = *e;
            *e = t;
            s++;
            e--;
        }
    }
    result->exponent10 = (result->significand.length - 1);
}

void __timesdec(DecimalDigits* result, const DecimalDigits* x, const DecimalDigits* y)
{
    unsigned int accumulator = 0;
    unsigned char mantissa[2 * MSL_SIG_DIGITS_MAX];
    int index = x->significand.length + y->significand.length - 1;
    unsigned char* ip = mantissa + index + 1;
    unsigned char* ep = ip;

    result->sign = 0;

    for (; index > 0; index--) {
        int k = y->significand.length - 1;
        int inner = index - k - 1;
        int l;
        int t;
        const unsigned char* jp;
        const unsigned char* kp;

        if (inner < 0) {
            inner = 0;
            k = index - 1;
        }

        jp = x->significand.digits_text + inner;
        kp = y->significand.digits_text + k;
        l = k + 1;
        t = x->significand.length - inner;

        if (l > t) {
            l = t;
        }

        for (; l > 0; l--, jp++, kp--) {
            accumulator += *jp * *kp;
        }

        *--ip = (accumulator % MSL_BASE_DEC);
        accumulator /= MSL_BASE_DEC;
    }

    result->exponent10 = (x->exponent10 + y->exponent10);

    if (accumulator) {
        *--ip = accumulator;
        result->exponent10++;
    }

    for (index = 0; index < MSL_SIG_DIGITS_MAX && ip < ep; index++, ip++) {
        result->significand.digits_text[index] = *ip;
    }
    result->significand.length = index;

    if (ip < ep && *ip >= MSL_ROUND_HALF) {
        if (*ip == MSL_ROUND_HALF) {
            unsigned char* jp = ip + 1;
            for (; jp < ep; jp++) {
                if (*jp != 0) {
                    goto round;
                }
            }
            if ((ip[-1] & 1) == 0) {
                return;
            }
        }
    round:
        __dorounddecup(result, result->significand.length);
    }
}

void __str2dec(DecimalDigits* result, const char* n_digits, short exponent10)
{
    int index;
    char c;
    result->exponent10 = exponent10;
    result->sign = 0;
    index = 0;
    while (index < MSL_SIG_DIGITS_MAX && n_digits[0] != 0) {
        result->significand.digits_text[index++] = (*n_digits++ - '0');
    }
    result->significand.length = index;
    if (n_digits[0] == 0)
        return;
    if (n_digits[0] < MSL_ROUND_HALF)
        return;
    if (n_digits[0] <= MSL_ROUND_HALF) {
        c = n_digits[1];
        n_digits++;
        while (c != 0) {
            if (c != '0')
                goto docall;
            c = *++n_digits;
        }
        if ((result->significand.digits_text[index - 1] & 1) == 0)
            return;
    }
docall:
    __dorounddecup(result, result->significand.length);
}

void __two_exp(DecimalDigits* output, int num_items)
{
    DecimalDigits half;
    DecimalDigits copy;

    switch (num_items) {
        case -64:
            __str2dec(output, "542101086242752217003726400434970855712890625", -20);
            return;
        case -53:
            __str2dec(output, "11102230246251565404236316680908203125", -16);
            return;
        case -32:
            __str2dec(output, "23283064365386962890625", -10);
            return;
        case -16:
            __str2dec(output, "152587890625", -5);
            return;
        case -8:
            __str2dec(output, "390625", -3);
            return;
        case -7:
            __str2dec(output, "78125", -3);
            return;
        case -6:
            __str2dec(output, "15625", -2);
            return;
        case -5:
            __str2dec(output, "3125", -2);
            return;
        case -4:
            __str2dec(output, "625", -2);
            return;
        case -3:
            __str2dec(output, "125", -1);
            return;
        case -2:
            __str2dec(output, "25", -1);
            return;
        case -1:
            __str2dec(output, "5", -1);
            return;
        case 0:
            __str2dec(output, "1", 0);
            return;
        case 1:
            __str2dec(output, "2", 0);
            return;
        case 2:
            __str2dec(output, "4", 0);
            return;
        case 3:
            __str2dec(output, "8", 0);
            return;
        case 4:
            __str2dec(output, "16", 1);
            return;
        case 5:
            __str2dec(output, "32", 1);
            return;
        case 6:
            __str2dec(output, "64", 1);
            return;
        case 7:
            __str2dec(output, "128", 2);
            return;
        case 8:
            __str2dec(output, "256", 2);
            return;
        default:
            __two_exp(&half, (int)(num_items + ((num_items & MSL_DOUBLE_SIGN_BIT) >> 31)) >> 1);
            __timesdec(output, &half, &half);
            if (num_items & 1) {
                copy = *output;
                if (num_items > 0)
                    __str2dec(&half, "2", 0);
                else
                    __str2dec(&half, "5", -1);
                __timesdec(output, &copy, &half);
            }
            return;
    }
}

void __num2dec_internal(DecimalDigits* d, double x)
{
    int e;
    double t1;
    double t2;
    double mm;
    DecimalDigits dec;
    DecimalDigits big;
    double v = x;
    unsigned char neg = (((int*)&x)[1] & MSL_DOUBLE_SIGN_BIT) != 0;
    s32 cls;
    s32 cls2;

    if (v == 0.0) {
        d->sign = neg;
        d->exponent10 = 0;
        d->significand.length = 1;
        d->significand.digits_text[0] = 0;
        return;
    }

    t1 = v;

    switch (((int*)&t1)[1] & MSL_DOUBLE_EXP_MASK_HI) {
        case MSL_DOUBLE_EXP_MASK_HI:
            if ((((int*)&t1)[1] & MSL_DOUBLE_MANT_MASK_HI) != 0 || ((int*)&t1)[0] != 0)
                cls = 1;
            else
                cls = MSL_FP_INFINITE;
            break;
        case 0:
            if ((((int*)&t1)[1] & MSL_DOUBLE_MANT_MASK_HI) != 0 || ((int*)&t1)[0] != 0)
                cls = MSL_FP_SUBNORMAL;
            else
                cls = MSL_FP_ZERO;
            break;
        default:
            cls = MSL_FP_NORMAL;
            break;
    }
    if (cls <= MSL_FP_INFINITE) {
        d->sign = neg;
        d->exponent10 = 0;
        d->significand.length = 1;

        t2 = x;
        switch (((int*)&t2)[1] & MSL_DOUBLE_EXP_MASK_HI) {
            case MSL_DOUBLE_EXP_MASK_HI:
                if ((((int*)&t2)[1] & MSL_DOUBLE_MANT_MASK_HI) != 0 || ((int*)&t2)[0] != 0)
                    cls2 = 1;
                else
                    cls2 = MSL_FP_INFINITE;
                break;
            case 0:
                if ((((int*)&t2)[1] & MSL_DOUBLE_MANT_MASK_HI) != 0 || ((int*)&t2)[0] != 0)
                    cls2 = MSL_FP_SUBNORMAL;
                else
                    cls2 = MSL_FP_ZERO;
                break;
            default:
                cls2 = MSL_FP_NORMAL;
                break;
        }
        d->significand.digits_text[0] = (cls2 == MSL_FP_NAN) ? 'N' : 'I';
    } else {
        double m;
        int nbits, k;
        int* mp;

        if (neg)
            x = -v;
        m = frexp(x, &e);
        mm = m;
        mp = (int*)&mm;
        if (mp[0] != 0)
            nbits = __count_trailing_zerol(mp[0]);
        else
            nbits = __count_trailing_zerol(mp[1] | MSL_DOUBLE_IMPLICIT_BIT_HI) + MSL_WORD_BITS;
        k = MSL_DOUBLE_PRECISION - nbits;
        __two_exp(&big, e - k);
        __ull2dec(&dec, ldexp(m, k));
        __timesdec(d, &dec, &big);
        d->sign = neg;
    }
}

void __num2dec(void* a0, double x, void* d)
{
    int num_items;
    DecimalDigits* c = (DecimalDigits*)d;
    int index;
    num_items = ((decform*)a0)->n_digits;
    __num2dec_internal(c, x);
    if (c->significand.digits_text[0] > 9)
        return;
    if (num_items > MSL_SIG_DIGITS_MAX)
        num_items = MSL_SIG_DIGITS_MAX;
    __rounddec(c, num_items);
    while (c->significand.length < num_items) {
        c->significand.digits_text[c->significand.length++] = 0;
    }
    c->exponent10 -= c->significand.length - 1;
    for (index = 0; index < c->significand.length; index++) {
        c->significand.digits_text[index] += '0';
    }
}
