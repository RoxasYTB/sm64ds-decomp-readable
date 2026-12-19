/* MSL printf.c's conversion helpers. The cartridge keeps only this
 * contiguous helper run from the file; __pformatter and the output wrappers
 * immediately precede it in the legacy cstd4 reconstruction. Source order is
 * the reverse of the ROM because mwcc emits functions in reverse order. */
#include "Decimal.h"
#include "msl/string.h"

#define MSL_BASE_OCT           8
#define MSL_BASE_DEC           10
#define MSL_BASE_HEX           16
#define MSL_BYTE_MASK          0xff
#define MSL_NIBBLE_MASK        0xf
#define MSL_HEX_DIGIT_BITS     4    /* bits per hex digit of a %a mantissa */
#define MSL_DOUBLE_HEADER_BITS 12   /* the sign and 11 exponent bits that precede the mantissa */
#define MSL_DOUBLE_BITS        64
#define MSL_DOUBLE_LAST_BYTE   7    /* index of the last byte of an 8-byte double */
#define MSL_DOUBLE_HALF_BYTES  4    /* the swap of the double's bytes to big-endian runs over half of them */
#define MSL_BYTE_LAST_BIT      7    /* bit index of a byte's top bit; ~ of it clears the bit-in-byte part of a bit position */
#define MSL_ROUND_HALF         5    /* the decimal digit that is exactly half of a unit in the last place kept */
#define MSL_GENERAL_MIN_EXP    4    /* %g uses the e style below 10^-this */
#define MSL_EXP_MIN_DIGITS     2    /* an e-style exponent has at least two digits */


#define MSL_PRINTF_MAX_DIGITS  509  /* the most characters one converted number may take */
#define MSL_INVALID_CONVERSION 0xFF /* conversion_char of a specifier the length modifier does not allow */
#define MSL_DEFAULT_PRECISION  6    /* digits after the point when none is given: f, e, g */
#define MSL_HEXFLOAT_PRECISION 13   /* hex digits of a double's 52-bit mantissa, %a's default */
#define MSL_POINTER_PRECISION  8    /* %p prints a 32-bit pointer as 8 hex digits */
#define MSL_DECIMAL_DIGITS     32   /* significant digits __num2dec is asked for */
#define MSL_DOUBLE_EXP_BIAS    1023
#define MSL_DOUBLE_EXP_MASK    0x7ff
#define MSL_HEX_PREFIX_LEN     2    /* the "0x" of the alternate form */
#define MSL_INF_BUF            4    /* "INF" or "NAN", with the NUL, written back from the buffer end */
#define MSL_NEG_INF_BUF        5    /* "-INF" or "-NAN" with the NUL */
#define MSL_HEX_ZERO_BUF       6    /* sHexZeroString */

typedef struct {
    unsigned char justification_options;
    unsigned char sign_options;
    unsigned char precision_specified;
    unsigned char alternate_form;
    unsigned char argument_options;
    unsigned char conversion_char;
    char fill_char;
    char pad7;
    int field_width;
    int precision;
} print_format;

typedef struct {
    unsigned char sgn;
    unsigned char unused;
    short exp;
    struct {
        unsigned char length;
        unsigned char text[36];
    } sig;
} decimal;

enum { only_minus = 0, sign_always = 1, space_holder = 2 };
enum { left_justification = 0, right_justification = 1, zero_fill = 2 };
enum {
    normal_argument = 0,
    char_argument,
    short_argument,
    long_argument,
    intmax_argument,
    size_t_argument,
    ptrdiff_argument,
    long_long_argument,
    long_double_argument,
    wchar_argument
};

extern void __num2dec(void *f, double x, void *d);
extern int _dls(double a, double b);
extern double fabs(double x);
extern const unsigned short __msl_ctype_map[132];
extern char sNegInfUpperString[];
extern char sNegInfLowerString[];
/* The four specials whose sizes ascend. The signed forms on either side
   are shorter or longer and would sort out of address order. */
char sInfUpperString[4] = "INF";
char sInfLowerString[4] = "inf";
char sNegNanUpperString[8] = "-NAN";
char sNegNanLowerString[8] = "-nan";
extern char sNanUpperString[];
extern char sNanLowerString[];
extern char sHexZeroString[];

#define ISUPPER(c) (((c) < 0 || (c) >= 128) ? 0 : (__msl_ctype_map[c] & 0x200))
#define isdigit_(c) ((c) < 0 || (c) >= 128 ? 0 : __msl_ctype_map[c] & 8)

unsigned char *parse_format(unsigned char *format_string, char **arg, print_format *format);
char *long2str(long num, char *buff_end, print_format format);
char *longlong2str(long long num, char *buff_end, print_format format);
char *double2hex(double x, char *buff_end, print_format format);
void round_decimal(Decimal *dec, int new_length);
char *float2str(double x, char *buff_end, print_format format);

/* Parse one printf conversion specification into a print_format. */
unsigned char *parse_format(unsigned char *format_string, char **arg, print_format *format) {
    print_format f;
    unsigned char *s = format_string;
    int c;
    int flag_found;

    f.justification_options = right_justification;
    f.sign_options = only_minus;
    f.precision_specified = 0;
    f.alternate_form = 0;
    f.argument_options = normal_argument;
    f.field_width = 0;
    f.precision = 0;

    s = (format_string + 1);
    if ((c = *s) == '%') {
        f.conversion_char = c;
        *format = f;
        return s + 1;
    }

    do {
        flag_found = 1;

        switch (c) {
        case '-':
            f.justification_options = left_justification;
            break;
        case '+':
            f.sign_options = sign_always;
            break;
        case ' ':
            if (f.sign_options != sign_always)
                f.sign_options = space_holder;
            break;
        case '#':
            f.alternate_form = 1;
            break;
        case '0':
            if (f.justification_options != left_justification)
                f.justification_options = zero_fill;
            break;
        default:
            flag_found = 0;
            break;
        }

    } while (flag_found && (c = *++s, 1));

    if (c == '*') {
        *arg += sizeof(int);
        {
            int *slot = (int *)(*arg - sizeof(int));
            if ((f.field_width = *slot) < 0) {
                f.justification_options = left_justification;
                f.field_width = -f.field_width;
            }
        }
        c = *++s;
    } else {
        while (isdigit_(c)) {
            f.field_width = (f.field_width * MSL_BASE_DEC) + (c - '0');
            c = *++s;
        }
    }

    if (f.field_width > MSL_PRINTF_MAX_DIGITS) {
        f.conversion_char = MSL_INVALID_CONVERSION;
        *format = f;
        return s + 1;
    }

    if (c == '.') {
        f.precision_specified = 1;

        c = *++s;

        if (c == '*') {
            *arg += sizeof(int);
            {
                int *slot = (int *)(*arg - sizeof(int));
                if ((f.precision = *slot) < 0)
                    f.precision_specified = 0;
            }
            c = *++s;
        } else {
            while (isdigit_(c)) {
                f.precision = (f.precision * MSL_BASE_DEC) + (c - '0');
                c = *++s;
            }
        }
    }

    flag_found = 1;

    switch (c) {
    case 'h':
        f.argument_options = short_argument;
        if (*(s + 1) == 'h') {
            f.argument_options = char_argument;
            c = *++s;
        }
        break;
    case 'l':
        f.argument_options = long_argument;
        if (*(s + 1) == 'l') {
            f.argument_options = long_long_argument;
            c = *++s;
        }
        break;
    case 'L':
        f.argument_options = long_double_argument;
        break;
    case 'j':
        f.argument_options = intmax_argument;
        break;
    case 'z':
        f.argument_options = size_t_argument;
        break;
    case 't':
        f.argument_options = ptrdiff_argument;
        break;
    default:
        flag_found = 0;
        break;
    }

    if (flag_found)
        c = *++s;

    f.conversion_char = c;

    switch (c) {
    case 'd':
    case 'i':
    case 'o':
    case 'u':
    case 'x':
    case 'X':
        if (f.argument_options == long_double_argument) {
            f.conversion_char = MSL_INVALID_CONVERSION;
            break;
        }
        if (!f.precision_specified)
            f.precision = 1;
        else if (f.justification_options == zero_fill)
            f.justification_options = right_justification;
        break;

    case 'f':
    case 'F':
        if (f.argument_options == short_argument ||
            (unsigned char)(f.argument_options + 0xFC) <= (long_long_argument - intmax_argument)) { // 0xFC: adds -4 (mod 256) to argument_options, so this tests the four options after short_argument
            f.conversion_char = MSL_INVALID_CONVERSION;
            break;
        }
        if (!f.precision_specified)
            f.precision = MSL_DEFAULT_PRECISION;
        break;

    case 'a':
    case 'A':
        if (!f.precision_specified)
            f.precision = MSL_HEXFLOAT_PRECISION;
        if (f.argument_options == short_argument || f.argument_options == intmax_argument ||
            f.argument_options == size_t_argument || f.argument_options == ptrdiff_argument ||
            f.argument_options == long_long_argument || f.argument_options == char_argument)
            f.conversion_char = MSL_INVALID_CONVERSION;
        break;

    case 'g':
    case 'G':
        if (f.precision == 0)
            f.precision = 1;
    case 'e':
    case 'E':
        if (f.argument_options == short_argument || f.argument_options == intmax_argument ||
            f.argument_options == size_t_argument || f.argument_options == ptrdiff_argument ||
            f.argument_options == long_long_argument || f.argument_options == char_argument)
            f.conversion_char = MSL_INVALID_CONVERSION;
        else if (!f.precision_specified)
            f.precision = MSL_DEFAULT_PRECISION;
        break;

    case 'p':
        f.conversion_char = 'x';
        f.alternate_form = 1;
        f.argument_options = long_argument;
        f.precision = MSL_POINTER_PRECISION;
        break;

    case 'c':
        if (f.argument_options == long_argument)
            f.argument_options = wchar_argument;
        else if (f.precision_specified || f.argument_options != normal_argument)
            f.conversion_char = MSL_INVALID_CONVERSION;
        break;

    case 's':
        if (f.argument_options == long_argument)
            f.argument_options = wchar_argument;
        else if (f.argument_options != normal_argument)
            f.conversion_char = MSL_INVALID_CONVERSION;
        break;

    case 'n':
        if (f.argument_options == long_double_argument)
            f.conversion_char = MSL_INVALID_CONVERSION;
        break;

    default:
        f.conversion_char = MSL_INVALID_CONVERSION;
        break;
    }

    *format = f;
    return s + 1;
}

/* Format a long integer backwards from buff_end. */
char *long2str(long num, char *buff_end, print_format format) {
    unsigned long unsigned_num, base;
    char *p;
    int n, digits;
    int minus_sign = 0;

    unsigned_num = (unsigned long)num;
    digits = minus_sign;
    p = buff_end;
    *--p = digits;

    if (!num && !format.precision && !(format.alternate_form && format.conversion_char == 'o'))
        return p;

    switch (format.conversion_char) {
    case 'd':
    case 'i':
        base = MSL_BASE_DEC;
        if (num < 0) {
            minus_sign = 1;
            unsigned_num = -unsigned_num;
        }
        break;
    case 'o':
        base = MSL_BASE_OCT;
        format.sign_options = only_minus;
        break;
    case 'u':
        base = MSL_BASE_DEC;
        format.sign_options = only_minus;
        break;
    case 'x':
    case 'X':
        base = MSL_BASE_HEX;
        format.sign_options = only_minus;
        break;
    }

    do {
        n = unsigned_num % base;
        unsigned_num /= base;
        if (n < MSL_BASE_DEC)
            n += '0';
        else if (format.conversion_char == 'x')
            n += 'a' - MSL_BASE_DEC;
        else
            n += 'A' - MSL_BASE_DEC;
        *--p = n;
        ++digits;
    } while (unsigned_num != 0);

    if (base == MSL_BASE_OCT && format.alternate_form && *(unsigned char *)p != '0') {
        *--p = '0';
        ++digits;
    }

    if (format.justification_options == zero_fill) {
        format.precision = format.field_width;
        if (minus_sign || format.sign_options != only_minus)
            --format.precision;
        if (base == MSL_BASE_HEX && format.alternate_form)
            format.precision -= MSL_HEX_PREFIX_LEN;
    }

    if ((buff_end - p) + format.precision > MSL_PRINTF_MAX_DIGITS)
        return 0;

    while (digits < format.precision) {
        *--p = '0';
        ++digits;
    }

    if (base == MSL_BASE_HEX && format.alternate_form) {
        *--p = format.conversion_char;
        *--p = '0';
    }

    if (minus_sign)
        *--p = '-';
    else if (format.sign_options == sign_always)
        *--p = '+';
    else if (format.sign_options == space_holder)
        *--p = ' ';

    return p;
}

/* Format a long long integer backwards from buff_end. */
char *longlong2str(long long num, char *buff_end, print_format format) {
    unsigned long long base;
    char *p;
    int n, digits;
    int minus_sign = 0;

    digits = minus_sign;
    p = buff_end;
    *--p = digits;

    if (!num && !format.precision && !(format.alternate_form && format.conversion_char == 'o'))
        return p;

    switch (format.conversion_char) {
    case 'd':
    case 'i':
        base = MSL_BASE_DEC;
        if (num < 0) {
            minus_sign = 1;
            num = -num;
        }
        break;
    case 'o':
        base = MSL_BASE_OCT;
        format.sign_options = only_minus;
        break;
    case 'u':
        base = MSL_BASE_DEC;
        format.sign_options = only_minus;
        break;
    case 'x':
    case 'X':
        base = MSL_BASE_HEX;
        format.sign_options = only_minus;
        break;
    }

    do {
        n = num % base;
        num /= base;
        if (n < MSL_BASE_DEC)
            n += '0';
        else if (format.conversion_char == 'x')
            n += 'a' - MSL_BASE_DEC;
        else
            n += 'A' - MSL_BASE_DEC;
        *--p = n;
        ++digits;
    } while (num != 0);

    if (base == MSL_BASE_OCT && format.alternate_form && (unsigned char)*p != '0') {
        *--p = '0';
        ++digits;
    }

    if (format.justification_options == zero_fill) {
        format.precision = format.field_width;
        if (minus_sign || format.sign_options != only_minus)
            --format.precision;
        if (base == MSL_BASE_HEX && format.alternate_form)
            format.precision -= MSL_HEX_PREFIX_LEN;
    }

    if ((buff_end - p) + format.precision > MSL_PRINTF_MAX_DIGITS)
        return 0;

    while (digits < format.precision) {
        *--p = '0';
        ++digits;
    }

    if (base == MSL_BASE_HEX && format.alternate_form) {
        *--p = format.conversion_char;
        *--p = '0';
    }

    if (minus_sign)
        *--p = '-';
    else if (format.sign_options == sign_always)
        *--p = '+';
    else if (format.sign_options == space_holder)
        *--p = ' ';

    return p;
}

/* Format a double in C99 hexadecimal floating-point notation. */
char *double2hex(double x, char *buff_end, print_format format) {
    decform form;
    print_format exp_format;
    decimal dec;
    char *p;
    unsigned char digit;
    unsigned long exponent;
    int prec;
    int sign_opt;
    int alt;
    int code;
    int i;
    unsigned char *q;
    unsigned char *r;
    int n;
    int bitpos;

    prec = format.precision;
    code = format.conversion_char;
    alt = format.alternate_form;
    sign_opt = format.sign_options;

    if (prec > MSL_PRINTF_MAX_DIGITS)
        return 0;

    form.style = 0;
    form.digits = MSL_DECIMAL_DIGITS;

    __num2dec(&form, x, &dec);

    if (fabs(x) == 0.0) {
        p = buff_end - MSL_HEX_ZERO_BUF;
        strcpy(p, sHexZeroString);
        return p;
    }

    if (dec.sig.text[0] == 'I') {
        if (dec.sgn) {
            p = buff_end - MSL_NEG_INF_BUF;
            if (code == 'A')
                strcpy(p, sNegInfUpperString);
            else
                strcpy(p, sNegInfLowerString);
        } else {
            p = buff_end - MSL_INF_BUF;
            if (code == 'A')
                strcpy(p, sInfUpperString);
            else
                strcpy(p, sInfLowerString);
        }
        return p;
    } else if (dec.sig.text[0] == 'N') {
        if (dec.sgn) {
            p = buff_end - MSL_NEG_INF_BUF;
            if (code == 'A')
                strcpy(p, sNegNanUpperString);
            else
                strcpy(p, sNegNanLowerString);
        } else {
            p = buff_end - MSL_INF_BUF;
            if (code == 'A')
                strcpy(p, sNanUpperString);
            else
                strcpy(p, sNanLowerString);
        }
        return p;
    }

    exp_format.justification_options = right_justification;
    exp_format.sign_options = sign_always;
    exp_format.precision_specified = 0;
    exp_format.alternate_form = 0;
    exp_format.argument_options = 0;
    exp_format.field_width = 0;
    exp_format.precision = 1;
    exp_format.conversion_char = 'd';

    q = (unsigned char *)&x;

    for (i = 0; i < MSL_DOUBLE_HALF_BYTES; i++) {
        digit = q[i];
        q[i] = q[MSL_DOUBLE_LAST_BYTE - i];
        q[MSL_DOUBLE_LAST_BYTE - i] = digit;
    }

    exponent = (((unsigned char *)&x)[0] << 25 | ((unsigned char *)&x)[1] << 17);
    exponent = (exponent >> 21) & MSL_DOUBLE_EXP_MASK;

    p = long2str(exponent - MSL_DOUBLE_EXP_BIAS, buff_end, exp_format);

    if (code == 'a')
        *--p = 'p';
    else
        *--p = 'P';

    bitpos = prec * MSL_HEX_DIGIT_BITS + (MSL_DOUBLE_HEADER_BITS - 1);
    r = (unsigned char *)&x;

    for (n = prec; n >= 1; n--) {
        if (bitpos < MSL_DOUBLE_BITS) {
            digit = r[bitpos >> 3] >> (MSL_BYTE_LAST_BIT - (bitpos & MSL_BYTE_LAST_BIT));

            if ((bitpos & ~MSL_BYTE_LAST_BIT) != ((bitpos - MSL_HEX_DIGIT_BITS) & ~MSL_BYTE_LAST_BIT))
                digit |= (r[(bitpos >> 3) - 1] << 8) >> (MSL_BYTE_LAST_BIT - (bitpos & MSL_BYTE_LAST_BIT));

            digit &= MSL_NIBBLE_MASK;

            if (digit < MSL_BASE_DEC)
                digit += '0';
            else if (code == 'a')
                digit += 'a' - MSL_BASE_DEC;
            else
                digit += 'A' - MSL_BASE_DEC;
        } else {
            digit = '0';
        }

        *--p = digit;
        bitpos -= MSL_HEX_DIGIT_BITS;
    }

    if (prec || alt)
        *--p = '.';

    *--p = '1';

    if (code == 'a')
        *--p = 'x';
    else
        *--p = 'X';

    *--p = '0';

    if (dec.sgn)
        *--p = '-';
    else if (sign_opt == sign_always)
        *--p = '+';
    else if (sign_opt == space_holder)
        *--p = ' ';

    return p;
}

/* Round a decimal to new_length digits, half to even. */
void round_decimal(Decimal *dec, int new_length) {
    unsigned char *digits;
    unsigned char *q;
    unsigned char *end;
    unsigned int d;
    unsigned int e;
    int carry;
    int len;

    if (new_length < 0) {
    reset:
        dec->exp = 0;
        dec->sig.length = 1;
        dec->sig.text[0] = '0';
        return;
    }
    len = dec->sig.length;
    if (new_length >= len)
        return;

    digits = &dec->sig.text[0];
    q = digits + new_length + 1;
    d = (*--q - '0') & MSL_BYTE_MASK;
    if (d == MSL_ROUND_HALF) {
        end = digits + len;
        do {
            end--;
        } while (end > q && *end == '0');
        if (end == q)
            carry = q[-1] & 1;
        else
            carry = 1;
    } else {
        carry = (d > MSL_ROUND_HALF);
    }

    if (new_length != 0) {
        do {
            e = ((*--q - '0') + carry) & MSL_BYTE_MASK;
            carry = (e > (MSL_BASE_DEC - 1));
            if (carry != 0 || e == 0) {
                new_length--;
            } else {
                *q = e + '0';
                break;
            }
        } while (new_length != 0);
    }

    if (carry != 0) {
        short *pc = (short *)((int)dec + 2); // dec + 2: the exp field of the decimal record
        *pc = *pc + 1;
        dec->sig.length = 1;
        dec->sig.text[0] = '1';
        return;
    }
    if (new_length == 0)
        goto reset;
    dec->sig.length = new_length;
}

/* Format a double backwards from buff_end for %e/%f/%g. */
char *float2str(double x, char *buff_end, print_format format) {
    int int_digits;
    int code;
    decform form;
    int prec;
    int sign_opt;
    unsigned char *q;
    int power;
    int n;
    char sign;
    int alt;
    int digits;
    Decimal dec;
    unsigned char *p;

    form.style = 0;
    form.digits = MSL_DECIMAL_DIGITS;

    code = format.conversion_char;
    prec = (int)format.precision;
    alt = format.alternate_form;
    sign_opt = format.sign_options;

    __num2dec(&form, x, &dec);

    p = dec.sig.text + dec.sig.length; /* strip off trailing zeroes */

    while (dec.sig.length > 1 && *--p == '0') {
        --dec.sig.length;
        ++dec.exp;
    }

    switch (*dec.sig.text) {
    case '0':
        dec.exp = 0; /* kill spurious exponent */
        break;

    case 'I':
        if (_dls(x, 0.0)) {
            p = (unsigned char *)buff_end - MSL_NEG_INF_BUF;
            if (ISUPPER(code))
                strcpy((char *)p, sNegInfUpperString);
            else
                strcpy((char *)p, sNegInfLowerString);
        } else {
            p = (unsigned char *)buff_end - MSL_INF_BUF;
            if (ISUPPER(code))
                strcpy((char *)p, sInfUpperString);
            else
                strcpy((char *)p, sInfLowerString);
        }
        return (char *)p;

    case 'N':
        if (dec.sign) {
            p = (unsigned char *)buff_end - MSL_NEG_INF_BUF;
            if (ISUPPER(code))
                strcpy((char *)p, sNegNanUpperString);
            else
                strcpy((char *)p, sNegNanLowerString);
        } else {
            p = (unsigned char *)buff_end - MSL_INF_BUF;
            if (ISUPPER(code))
                strcpy((char *)p, sNanUpperString);
            else
                strcpy((char *)p, sNanLowerString);
        }
        return (char *)p;
    }

    dec.exp += dec.sig.length - 1; /* shift decimal point to right of sig */

    p = (unsigned char *)buff_end;
    *--p = 0;

    switch (code) {
    case 'g':
    case 'G':
        if (dec.sig.length > prec)
            round_decimal(&dec, prec);

        if (dec.exp < -MSL_GENERAL_MIN_EXP || dec.exp >= prec) {
            if (alt)
                --prec;
            else
                prec = dec.sig.length - 1;

            if (code == 'g')
                code = 'e';
            else
                code = 'E';

            goto e_format;
        }

        if (alt)
            prec -= dec.exp + 1;
        else if ((prec = dec.sig.length - (dec.exp + 1)) < 0)
            prec = 0;

        goto f_format;

    case 'e':
    case 'E':
    e_format:
        if (dec.sig.length > prec + 1)
            round_decimal(&dec, prec + 1);

        power = dec.exp;
        sign = '+';

        if (power < 0) {
            power = -power;
            sign = '-';
        }

        for (n = 0; power || n < MSL_EXP_MIN_DIGITS;) {
            *--p = power % MSL_BASE_DEC + '0';
            power /= MSL_BASE_DEC;
            ++n;
        }

        *--p = sign;
        *--p = code;

        if (prec + (buff_end - (char *)p) > MSL_PRINTF_MAX_DIGITS)
            return 0;

        if (dec.sig.length < prec + 1) {
            n = prec + 2 - dec.sig.length; // while (--n) below runs n - 1 = prec + 1 - length times

            while (--n)
                *--p = '0';
        }

        q = dec.sig.text + dec.sig.length;
        n = dec.sig.length;

        while (--n)
            *--p = *--q;

        if (prec || alt)
            *--p = '.';

        *--p = *dec.sig.text;

        if (dec.sign)
            *--p = '-';
        else if (sign_opt == sign_always)
            *--p = '+';
        else if (sign_opt == space_holder)
            *--p = ' ';
        break;

    case 'f':
    case 'F':
    f_format:
        if ((digits = dec.sig.length - dec.exp - 1) < 0)
            digits = 0;

        if (digits > prec) {
            round_decimal(&dec, dec.sig.length - (digits - prec));

            if ((digits = dec.sig.length - dec.exp - 1) < 0)
                digits = 0;
        }

        if ((int_digits = dec.exp + 1) < 0)
            int_digits = 0;

        if (int_digits + digits > MSL_PRINTF_MAX_DIGITS)
            return 0;

        q = dec.sig.text + dec.sig.length;

        for (n = 0; n < prec - digits; ++n) /* trailing fractional zeroes */
            *--p = '0';

        {
            int i;
            for (i = 0; i < digits && i < dec.sig.length; ++i) /* fractional digits */
                *--p = *--q;

            for (; i < digits; ++i) /* fractional zeroes */
                *--p = '0';
        }

        if (prec || alt)
            *--p = '.';

        if (int_digits) {
            int i;
            for (i = 0; i < int_digits - dec.sig.length; ++i) /* integral zeroes */
                *--p = '0';

            for (; i < int_digits; ++i) /* integral digits */
                *--p = *--q;
        } else
            *--p = '0';

        if (dec.sign)
            *--p = '-';
        else if (sign_opt == sign_always)
            *--p = '+';
        else if (sign_opt == space_holder)
            *--p = ' ';
        break;
    }

    return (char *)p;
}

const unsigned short __msl_ctype_map[132] = {
    0x0004, 0x0004, 0x0004, 0x0004, 0x0004, 0x0004, 0x0004, 0x0004, 0x0004, 0x0106, 0x0104, 0x0104,
    0x0104, 0x0104, 0x0004, 0x0004, 0x0004, 0x0004, 0x0004, 0x0004, 0x0004, 0x0004, 0x0004, 0x0004,
    0x0004, 0x0004, 0x0004, 0x0004, 0x0004, 0x0004, 0x0004, 0x0004, 0x0142, 0x00d0, 0x00d0, 0x00d0,
    0x00d0, 0x00d0, 0x00d0, 0x00d0, 0x00d0, 0x00d0, 0x00d0, 0x00d0, 0x00d0, 0x00d0, 0x00d0, 0x00d0,
    0x0458, 0x0458, 0x0458, 0x0458, 0x0458, 0x0458, 0x0458, 0x0458, 0x0458, 0x0458, 0x00d0, 0x00d0,
    0x00d0, 0x00d0, 0x00d0, 0x00d0, 0x00d0, 0x0651, 0x0651, 0x0651, 0x0651, 0x0651, 0x0651, 0x0251,
    0x0251, 0x0251, 0x0251, 0x0251, 0x0251, 0x0251, 0x0251, 0x0251, 0x0251, 0x0251, 0x0251, 0x0251,
    0x0251, 0x0251, 0x0251, 0x0251, 0x0251, 0x0251, 0x0251, 0x00d0, 0x00d0, 0x00d0, 0x00d0, 0x00d0,
    0x00d0, 0x0471, 0x0471, 0x0471, 0x0471, 0x0471, 0x0471, 0x0071, 0x0071, 0x0071, 0x0071, 0x0071,
    0x0071, 0x0071, 0x0071, 0x0071, 0x0071, 0x0071, 0x0071, 0x0071, 0x0071, 0x0071, 0x0071, 0x0071,
    0x0071, 0x0071, 0x0071, 0x00d0, 0x00d0, 0x00d0, 0x00d0, 0x0004, 0x0000, 0x0000, 0x0000, 0x0000,
};
