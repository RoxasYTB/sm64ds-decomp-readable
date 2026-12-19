#include "msl/msl_decimal.h"
#include "msl/msl_string.h"

#define MSL_BASE_OCT           8
#define MSL_BASE_DEC           10
#define MSL_BASE_HEX           16
#define MSL_BYTE_MASK          0xff
#define MSL_NIBBLE_MASK        0xf
#define MSL_HEX_DIGIT_BITS     4
#define MSL_DOUBLE_HEADER_BITS 12
#define MSL_DOUBLE_BITS        64
#define MSL_DOUBLE_LAST_BYTE   7
#define MSL_DOUBLE_HALF_BYTES  4
#define MSL_BYTE_LAST_BIT      7
#define MSL_ROUND_HALF         5
#define MSL_GENERAL_MIN_EXP    4
#define MSL_EXP_MIN_DIGITS     2

#define MSL_PRINTF_MAX_DIGITS  509
#define MSL_INVALID_CONVERSION 0xFF
#define MSL_DEFAULT_PRECISION  6
#define MSL_HEXFLOAT_PRECISION 13
#define MSL_POINTER_PRECISION  8
#define MSL_DECIMAL_DIGITS     32
#define MSL_DOUBLE_EXP_BIAS    1023
#define MSL_DOUBLE_EXP_MASK    0x7ff
#define MSL_HEX_PREFIX_LEN     2
#define MSL_INF_BUF            4
#define MSL_NEG_INF_BUF        5
#define MSL_HEX_ZERO_BUF       6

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

enum {
    only_minus = 0,
    sign_always = 1,
    space_holder = 2
};
enum {
    left_justification = 0,
    right_justification = 1,
    zero_fill = 2
};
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

extern void __num2dec(void* fval, double x, void* d);
extern int _dls(double a, double b);
extern double fabs(double x);
extern const unsigned short __msl_ctype_map[132];
extern char sNegInfUpperString[];
extern char sNegInfLowerString[];

char sInfUpperString[4] = "INF";
char sInfLowerString[4] = "inf";
char sNegNanUpperString[8] = "-NAN";
char sNegNanLowerString[8] = "-nan";
extern char sNanUpperString[];
extern char sNanLowerString[];
extern char sHexZeroString[];

#define ISUPPER(c) (((c) < 0 || (c) >= 128) ? 0 : (__msl_ctype_map[c] & 0x200))
#define isdigit_(c) ((c) < 0 || (c) >= 128 ? 0 : __msl_ctype_map[c] & 8)

unsigned char* parse_conversion(unsigned char* format_string, char** arg, print_format* format);
char* format_long(long number, char* buff_end, print_format format);
char* format_long_long(long long number, char* buff_end, print_format format);
char* format_double_hex(double x, char* buff_end, print_format format);
void round_decimal_digits(DecimalDigits* dec, int new_length);
char* format_float(double x, char* buff_end, print_format format);

unsigned char* parse_conversion(unsigned char* format_string, char** arg, print_format* format)
{
    print_format fval;
    unsigned char* s = format_string;
    int c;
    int flag_found;

    fval.justification_options = right_justification;
    fval.sign_options = only_minus;
    fval.precision_specified = 0;
    fval.alternate_form = 0;
    fval.argument_options = normal_argument;
    fval.field_width = 0;
    fval.precision = 0;

    s = (format_string + 1);
    if ((c = *s) == '%') {
        fval.conversion_char = c;
        *format = fval;
        return s + 1;
    }

    do {
        flag_found = 1;

        switch (c) {
            case '-':
                fval.justification_options = left_justification;
                break;
            case '+':
                fval.sign_options = sign_always;
                break;
            case ' ':
                if (fval.sign_options != sign_always)
                    fval.sign_options = space_holder;
                break;
            case '#':
                fval.alternate_form = 1;
                break;
            case '0':
                if (fval.justification_options != left_justification)
                    fval.justification_options = zero_fill;
                break;
            default:
                flag_found = 0;
                break;
        }
    } while (flag_found && (c = *++s, 1));

    if (c == '*') {
        *arg += sizeof(int);
        {
            int* slot = (int*)(*arg - sizeof(int));
            if ((fval.field_width = *slot) < 0) {
                fval.justification_options = left_justification;
                fval.field_width = -fval.field_width;
            }
        }
        c = *++s;
    } else {
        while (isdigit_(c)) {
            fval.field_width = (fval.field_width * MSL_BASE_DEC) + (c - '0');
            c = *++s;
        }
    }

    if (fval.field_width > MSL_PRINTF_MAX_DIGITS) {
        fval.conversion_char = MSL_INVALID_CONVERSION;
        *format = fval;
        return s + 1;
    }

    if (c == '.') {
        fval.precision_specified = 1;

        c = *++s;

        if (c == '*') {
            *arg += sizeof(int);
            {
                int* slot = (int*)(*arg - sizeof(int));
                if ((fval.precision = *slot) < 0)
                    fval.precision_specified = 0;
            }
            c = *++s;
        } else {
            while (isdigit_(c)) {
                fval.precision = (fval.precision * MSL_BASE_DEC) + (c - '0');
                c = *++s;
            }
        }
    }

    flag_found = 1;

    switch (c) {
        case 'h':
            fval.argument_options = short_argument;
            if (*(s + 1) == 'h') {
                fval.argument_options = char_argument;
                c = *++s;
            }
            break;
        case 'l':
            fval.argument_options = long_argument;
            if (*(s + 1) == 'l') {
                fval.argument_options = long_long_argument;
                c = *++s;
            }
            break;
        case 'L':
            fval.argument_options = long_double_argument;
            break;
        case 'j':
            fval.argument_options = intmax_argument;
            break;
        case 'z':
            fval.argument_options = size_t_argument;
            break;
        case 't':
            fval.argument_options = ptrdiff_argument;
            break;
        default:
            flag_found = 0;
            break;
    }

    if (flag_found)
        c = *++s;

    fval.conversion_char = c;

    switch (c) {
        case 'd':
        case 'i':
        case 'o':
        case 'u':
        case 'x':
        case 'X':
            if (fval.argument_options == long_double_argument) {
                fval.conversion_char = MSL_INVALID_CONVERSION;
                break;
            }
            if (!fval.precision_specified)
                fval.precision = 1;
            else if (fval.justification_options == zero_fill)
                fval.justification_options = right_justification;
            break;

        case 'f':
        case 'F':
            if (fval.argument_options == short_argument
                || (unsigned char)(fval.argument_options + 0xFC) <= (long_long_argument - intmax_argument)) {
                fval.conversion_char = MSL_INVALID_CONVERSION;
                break;
            }
            if (!fval.precision_specified)
                fval.precision = MSL_DEFAULT_PRECISION;
            break;

        case 'a':
        case 'A':
            if (!fval.precision_specified)
                fval.precision = MSL_HEXFLOAT_PRECISION;
            if (fval.argument_options == short_argument || fval.argument_options == intmax_argument
                || fval.argument_options == size_t_argument || fval.argument_options == ptrdiff_argument
                || fval.argument_options == long_long_argument || fval.argument_options == char_argument)
                fval.conversion_char = MSL_INVALID_CONVERSION;
            break;

        case 'g':
        case 'G':
            if (fval.precision == 0)
                fval.precision = 1;
        case 'e':
        case 'E':
            if (fval.argument_options == short_argument || fval.argument_options == intmax_argument
                || fval.argument_options == size_t_argument || fval.argument_options == ptrdiff_argument
                || fval.argument_options == long_long_argument || fval.argument_options == char_argument)
                fval.conversion_char = MSL_INVALID_CONVERSION;
            else if (!fval.precision_specified)
                fval.precision = MSL_DEFAULT_PRECISION;
            break;

        case 'p':
            fval.conversion_char = 'x';
            fval.alternate_form = 1;
            fval.argument_options = long_argument;
            fval.precision = MSL_POINTER_PRECISION;
            break;

        case 'c':
            if (fval.argument_options == long_argument)
                fval.argument_options = wchar_argument;
            else if (fval.precision_specified || fval.argument_options != normal_argument)
                fval.conversion_char = MSL_INVALID_CONVERSION;
            break;

        case 's':
            if (fval.argument_options == long_argument)
                fval.argument_options = wchar_argument;
            else if (fval.argument_options != normal_argument)
                fval.conversion_char = MSL_INVALID_CONVERSION;
            break;

        case 'n':
            if (fval.argument_options == long_double_argument)
                fval.conversion_char = MSL_INVALID_CONVERSION;
            break;

        default:
            fval.conversion_char = MSL_INVALID_CONVERSION;
            break;
    }

    *format = fval;
    return s + 1;
}

char* format_long(long number, char* buff_end, print_format format)
{
    unsigned long unsigned_num, base;
    char* cursor;
    int count, digits;
    int minus_sign = 0;

    unsigned_num = (unsigned long)number;
    digits = minus_sign;
    cursor = buff_end;
    *--cursor = digits;

    if (!number && !format.precision && !(format.alternate_form && format.conversion_char == 'o'))
        return cursor;

    switch (format.conversion_char) {
        case 'd':
        case 'i':
            base = MSL_BASE_DEC;
            if (number < 0) {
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
        count = unsigned_num % base;
        unsigned_num /= base;
        if (count < MSL_BASE_DEC)
            count += '0';
        else if (format.conversion_char == 'x')
            count += 'a' - MSL_BASE_DEC;
        else
            count += 'A' - MSL_BASE_DEC;
        *--cursor = count;
        ++digits;
    } while (unsigned_num != 0);

    if (base == MSL_BASE_OCT && format.alternate_form && *(unsigned char*)cursor != '0') {
        *--cursor = '0';
        ++digits;
    }

    if (format.justification_options == zero_fill) {
        format.precision = format.field_width;
        if (minus_sign || format.sign_options != only_minus)
            --format.precision;
        if (base == MSL_BASE_HEX && format.alternate_form)
            format.precision -= MSL_HEX_PREFIX_LEN;
    }

    if ((buff_end - cursor) + format.precision > MSL_PRINTF_MAX_DIGITS)
        return 0;

    while (digits < format.precision) {
        *--cursor = '0';
        ++digits;
    }

    if (base == MSL_BASE_HEX && format.alternate_form) {
        *--cursor = format.conversion_char;
        *--cursor = '0';
    }

    if (minus_sign)
        *--cursor = '-';
    else if (format.sign_options == sign_always)
        *--cursor = '+';
    else if (format.sign_options == space_holder)
        *--cursor = ' ';

    return cursor;
}

char* format_long_long(long long number, char* buff_end, print_format format)
{
    unsigned long long base;
    char* cursor;
    int count, digits;
    int minus_sign = 0;

    digits = minus_sign;
    cursor = buff_end;
    *--cursor = digits;

    if (!number && !format.precision && !(format.alternate_form && format.conversion_char == 'o'))
        return cursor;

    switch (format.conversion_char) {
        case 'd':
        case 'i':
            base = MSL_BASE_DEC;
            if (number < 0) {
                minus_sign = 1;
                number = -number;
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
        count = number % base;
        number /= base;
        if (count < MSL_BASE_DEC)
            count += '0';
        else if (format.conversion_char == 'x')
            count += 'a' - MSL_BASE_DEC;
        else
            count += 'A' - MSL_BASE_DEC;
        *--cursor = count;
        ++digits;
    } while (number != 0);

    if (base == MSL_BASE_OCT && format.alternate_form && (unsigned char)*cursor != '0') {
        *--cursor = '0';
        ++digits;
    }

    if (format.justification_options == zero_fill) {
        format.precision = format.field_width;
        if (minus_sign || format.sign_options != only_minus)
            --format.precision;
        if (base == MSL_BASE_HEX && format.alternate_form)
            format.precision -= MSL_HEX_PREFIX_LEN;
    }

    if ((buff_end - cursor) + format.precision > MSL_PRINTF_MAX_DIGITS)
        return 0;

    while (digits < format.precision) {
        *--cursor = '0';
        ++digits;
    }

    if (base == MSL_BASE_HEX && format.alternate_form) {
        *--cursor = format.conversion_char;
        *--cursor = '0';
    }

    if (minus_sign)
        *--cursor = '-';
    else if (format.sign_options == sign_always)
        *--cursor = '+';
    else if (format.sign_options == space_holder)
        *--cursor = ' ';

    return cursor;
}

char* format_double_hex(double x, char* buff_end, print_format format)
{
    decform form;
    print_format exp_format;
    decimal dec;
    char* cursor;
    unsigned char digit;
    unsigned long exponent;
    int prec;
    int sign_opt;
    int alt;
    int code;
    int i;
    unsigned char* q;
    unsigned char* r;
    int count;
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
        cursor = buff_end - MSL_HEX_ZERO_BUF;
        strcpy(cursor, sHexZeroString);
        return cursor;
    }

    if (dec.sig.text[0] == 'I') {
        if (dec.sgn) {
            cursor = buff_end - MSL_NEG_INF_BUF;
            if (code == 'A')
                strcpy(cursor, sNegInfUpperString);
            else
                strcpy(cursor, sNegInfLowerString);
        } else {
            cursor = buff_end - MSL_INF_BUF;
            if (code == 'A')
                strcpy(cursor, sInfUpperString);
            else
                strcpy(cursor, sInfLowerString);
        }
        return cursor;
    } else if (dec.sig.text[0] == 'N') {
        if (dec.sgn) {
            cursor = buff_end - MSL_NEG_INF_BUF;
            if (code == 'A')
                strcpy(cursor, sNegNanUpperString);
            else
                strcpy(cursor, sNegNanLowerString);
        } else {
            cursor = buff_end - MSL_INF_BUF;
            if (code == 'A')
                strcpy(cursor, sNanUpperString);
            else
                strcpy(cursor, sNanLowerString);
        }
        return cursor;
    }

    exp_format.justification_options = right_justification;
    exp_format.sign_options = sign_always;
    exp_format.precision_specified = 0;
    exp_format.alternate_form = 0;
    exp_format.argument_options = 0;
    exp_format.field_width = 0;
    exp_format.precision = 1;
    exp_format.conversion_char = 'd';

    q = (unsigned char*)&x;

    for (i = 0; i < MSL_DOUBLE_HALF_BYTES; i++) {
        digit = q[i];
        q[i] = q[MSL_DOUBLE_LAST_BYTE - i];
        q[MSL_DOUBLE_LAST_BYTE - i] = digit;
    }

    exponent = (((unsigned char*)&x)[0] << 25 | ((unsigned char*)&x)[1] << 17);
    exponent = (exponent >> 21) & MSL_DOUBLE_EXP_MASK;

    cursor = format_long(exponent - MSL_DOUBLE_EXP_BIAS, buff_end, exp_format);

    if (code == 'a')
        *--cursor = 'p';
    else
        *--cursor = 'P';

    bitpos = prec * MSL_HEX_DIGIT_BITS + (MSL_DOUBLE_HEADER_BITS - 1);
    r = (unsigned char*)&x;

    for (count = prec; count >= 1; count--) {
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

        *--cursor = digit;
        bitpos -= MSL_HEX_DIGIT_BITS;
    }

    if (prec || alt)
        *--cursor = '.';

    *--cursor = '1';

    if (code == 'a')
        *--cursor = 'x';
    else
        *--cursor = 'X';

    *--cursor = '0';

    if (dec.sgn)
        *--cursor = '-';
    else if (sign_opt == sign_always)
        *--cursor = '+';
    else if (sign_opt == space_holder)
        *--cursor = ' ';

    return cursor;
}

void round_decimal_digits(DecimalDigits* dec, int new_length)
{
    unsigned char* digits;
    unsigned char* q;
    unsigned char* end;
    unsigned int d;
    unsigned int e;
    int carry;
    int len;

    if (new_length < 0) {
    reset_value:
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
        short* pc = (short*)((int)dec + 2);
        *pc = *pc + 1;
        dec->sig.length = 1;
        dec->sig.text[0] = '1';
        return;
    }
    if (new_length == 0)
        goto reset_value;
    dec->sig.length = new_length;
}

char* format_float(double x, char* buff_end, print_format format)
{
    int int_digits;
    int code;
    decform form;
    int prec;
    int sign_opt;
    unsigned char* q;
    int power;
    int count;
    char sign;
    int alt;
    int digits;
    DecimalDigits dec;
    unsigned char* cursor;

    form.style = 0;
    form.digits = MSL_DECIMAL_DIGITS;

    code = format.conversion_char;
    prec = (int)format.precision;
    alt = format.alternate_form;
    sign_opt = format.sign_options;

    __num2dec(&form, x, &dec);

    cursor = dec.sig.text + dec.sig.length;

    while (dec.sig.length > 1 && *--cursor == '0') {
        --dec.sig.length;
        ++dec.exp;
    }

    switch (*dec.sig.text) {
        case '0':
            dec.exp = 0;
            break;

        case 'I':
            if (_dls(x, 0.0)) {
                cursor = (unsigned char*)buff_end - MSL_NEG_INF_BUF;
                if (ISUPPER(code))
                    strcpy((char*)cursor, sNegInfUpperString);
                else
                    strcpy((char*)cursor, sNegInfLowerString);
            } else {
                cursor = (unsigned char*)buff_end - MSL_INF_BUF;
                if (ISUPPER(code))
                    strcpy((char*)cursor, sInfUpperString);
                else
                    strcpy((char*)cursor, sInfLowerString);
            }
            return (char*)cursor;

        case 'N':
            if (dec.sign) {
                cursor = (unsigned char*)buff_end - MSL_NEG_INF_BUF;
                if (ISUPPER(code))
                    strcpy((char*)cursor, sNegNanUpperString);
                else
                    strcpy((char*)cursor, sNegNanLowerString);
            } else {
                cursor = (unsigned char*)buff_end - MSL_INF_BUF;
                if (ISUPPER(code))
                    strcpy((char*)cursor, sNanUpperString);
                else
                    strcpy((char*)cursor, sNanLowerString);
            }
            return (char*)cursor;
    }

    dec.exp += dec.sig.length - 1;

    cursor = (unsigned char*)buff_end;
    *--cursor = 0;

    switch (code) {
        case 'g':
        case 'G':
            if (dec.sig.length > prec)
                round_decimal_digits(&dec, prec);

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
                round_decimal_digits(&dec, prec + 1);

            power = dec.exp;
            sign = '+';

            if (power < 0) {
                power = -power;
                sign = '-';
            }

            for (count = 0; power || count < MSL_EXP_MIN_DIGITS;) {
                *--cursor = power % MSL_BASE_DEC + '0';
                power /= MSL_BASE_DEC;
                ++count;
            }

            *--cursor = sign;
            *--cursor = code;

            if (prec + (buff_end - (char*)cursor) > MSL_PRINTF_MAX_DIGITS)
                return 0;

            if (dec.sig.length < prec + 1) {
                count = prec + 2 - dec.sig.length;

                while (--count)
                    *--cursor = '0';
            }

            q = dec.sig.text + dec.sig.length;
            count = dec.sig.length;

            while (--count)
                *--cursor = *--q;

            if (prec || alt)
                *--cursor = '.';

            *--cursor = *dec.sig.text;

            if (dec.sign)
                *--cursor = '-';
            else if (sign_opt == sign_always)
                *--cursor = '+';
            else if (sign_opt == space_holder)
                *--cursor = ' ';
            break;

        case 'f':
        case 'F':
        f_format:
            if ((digits = dec.sig.length - dec.exp - 1) < 0)
                digits = 0;

            if (digits > prec) {
                round_decimal_digits(&dec, dec.sig.length - (digits - prec));

                if ((digits = dec.sig.length - dec.exp - 1) < 0)
                    digits = 0;
            }

            if ((int_digits = dec.exp + 1) < 0)
                int_digits = 0;

            if (int_digits + digits > MSL_PRINTF_MAX_DIGITS)
                return 0;

            q = dec.sig.text + dec.sig.length;

            for (count = 0; count < prec - digits; ++count)
                *--cursor = '0';

            {
                int i;
                for (i = 0; i < digits && i < dec.sig.length; ++i)
                    *--cursor = *--q;

                for (; i < digits; ++i)
                    *--cursor = '0';
            }

            if (prec || alt)
                *--cursor = '.';

            if (int_digits) {
                int i;
                for (i = 0; i < int_digits - dec.sig.length; ++i)
                    *--cursor = '0';

                for (; i < int_digits; ++i)
                    *--cursor = *--q;
            } else
                *--cursor = '0';

            if (dec.sign)
                *--cursor = '-';
            else if (sign_opt == sign_always)
                *--cursor = '+';
            else if (sign_opt == space_holder)
                *--cursor = ' ';
            break;
    }

    return (char*)cursor;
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
