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
    unsigned char justify;
    unsigned char sign_flags;
    unsigned char has_precision;
    unsigned char alt_flag;
    unsigned char arg_size;
    unsigned char conversion;
    char pad_char;
    char pad_byte_07;
    int min_width;
    int prec_digits;
} PrintSpec;

typedef struct {
    unsigned char sign_flag;
    unsigned char unused;
    short exponent10;
    struct {
        unsigned char length;
        unsigned char digits_text[36];
    } significand;
} DecimalForm;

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
    ARG_NORMAL = 0,
    ARG_CHAR,
    ARG_SHORT,
    ARG_LONG,
    ARG_INTMAX,
    ARG_SIZE_T,
    ARG_PTRDIFF,
    ARG_LONG_LONG,
    ARG_LONG_DOUBLE,
    ARG_WCHAR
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

#define ISUPPER(conv_ch) (((conv_ch) < 0 || (conv_ch) >= 128) ? 0 : (__msl_ctype_map[conv_ch] & 0x200))
#define isdigit_(conv_ch) ((conv_ch) < 0 || (conv_ch) >= 128 ? 0 : __msl_ctype_map[conv_ch] & 8)

unsigned char* parse_conversion(unsigned char* format_string, char** arg, PrintSpec* format);
char* format_long(long number, char* buff_end, PrintSpec format);
char* format_long_long(long long number, char* buff_end, PrintSpec format);
char* format_double_hex(double x, char* buff_end, PrintSpec format);
void round_decimal_digits(DecimalDigits* dec, int new_length);
char* format_float(double x, char* buff_end, PrintSpec format);

unsigned char* parse_conversion(unsigned char* format_string, char** arg, PrintSpec* format)
{
    PrintSpec fval;
    unsigned char* s = format_string;
    int conv_ch;
    int flag_found;

    fval.justify = right_justification;
    fval.sign_flags = only_minus;
    fval.has_precision = 0;
    fval.alt_flag = 0;
    fval.arg_size = ARG_NORMAL;
    fval.min_width = 0;
    fval.prec_digits = 0;

    s = (format_string + 1);
    if ((conv_ch = *s) == '%') {
        fval.conversion = conv_ch;
        *format = fval;
        return s + 1;
    }

    do {
        flag_found = 1;

        switch (conv_ch) {
            case '-':
                fval.justify = left_justification;
                break;
            case '+':
                fval.sign_flags = sign_always;
                break;
            case ' ':
                if (fval.sign_flags != sign_always)
                    fval.sign_flags = space_holder;
                break;
            case '#':
                fval.alt_flag = 1;
                break;
            case '0':
                if (fval.justify != left_justification)
                    fval.justify = zero_fill;
                break;
            default:
                flag_found = 0;
                break;
        }
    } while (flag_found && (conv_ch = *++s, 1));

    if (conv_ch == '*') {
        *arg += sizeof(int);
        {
            int* slot = (int*)(*arg - sizeof(int));
            if ((fval.min_width = *slot) < 0) {
                fval.justify = left_justification;
                fval.min_width = -fval.min_width;
            }
        }
        conv_ch = *++s;
    } else {
        while (isdigit_(conv_ch)) {
            fval.min_width = (fval.min_width * MSL_BASE_DEC) + (conv_ch - '0');
            conv_ch = *++s;
        }
    }

    if (fval.min_width > MSL_PRINTF_MAX_DIGITS) {
        fval.conversion = MSL_INVALID_CONVERSION;
        *format = fval;
        return s + 1;
    }

    if (conv_ch == '.') {
        fval.has_precision = 1;

        conv_ch = *++s;

        if (conv_ch == '*') {
            *arg += sizeof(int);
            {
                int* slot = (int*)(*arg - sizeof(int));
                if ((fval.prec_digits = *slot) < 0)
                    fval.has_precision = 0;
            }
            conv_ch = *++s;
        } else {
            while (isdigit_(conv_ch)) {
                fval.prec_digits = (fval.prec_digits * MSL_BASE_DEC) + (conv_ch - '0');
                conv_ch = *++s;
            }
        }
    }

    flag_found = 1;

    switch (conv_ch) {
        case 'h':
            fval.arg_size = ARG_SHORT;
            if (*(s + 1) == 'h') {
                fval.arg_size = ARG_CHAR;
                conv_ch = *++s;
            }
            break;
        case 'l':
            fval.arg_size = ARG_LONG;
            if (*(s + 1) == 'l') {
                fval.arg_size = ARG_LONG_LONG;
                conv_ch = *++s;
            }
            break;
        case 'L':
            fval.arg_size = ARG_LONG_DOUBLE;
            break;
        case 'j':
            fval.arg_size = ARG_INTMAX;
            break;
        case 'z':
            fval.arg_size = ARG_SIZE_T;
            break;
        case 't':
            fval.arg_size = ARG_PTRDIFF;
            break;
        default:
            flag_found = 0;
            break;
    }

    if (flag_found)
        conv_ch = *++s;

    fval.conversion = conv_ch;

    switch (conv_ch) {
        case 'd':
        case 'i':
        case 'o':
        case 'u':
        case 'x':
        case 'X':
            if (fval.arg_size == ARG_LONG_DOUBLE) {
                fval.conversion = MSL_INVALID_CONVERSION;
                break;
            }
            if (!fval.has_precision)
                fval.prec_digits = 1;
            else if (fval.justify == zero_fill)
                fval.justify = right_justification;
            break;

        case 'f':
        case 'F':
            if (fval.arg_size == ARG_SHORT
                || (unsigned char)(fval.arg_size + 0xFC) <= (ARG_LONG_LONG - ARG_INTMAX)) {
                fval.conversion = MSL_INVALID_CONVERSION;
                break;
            }
            if (!fval.has_precision)
                fval.prec_digits = MSL_DEFAULT_PRECISION;
            break;

        case 'a':
        case 'A':
            if (!fval.has_precision)
                fval.prec_digits = MSL_HEXFLOAT_PRECISION;
            if (fval.arg_size == ARG_SHORT || fval.arg_size == ARG_INTMAX
                || fval.arg_size == ARG_SIZE_T || fval.arg_size == ARG_PTRDIFF
                || fval.arg_size == ARG_LONG_LONG || fval.arg_size == ARG_CHAR)
                fval.conversion = MSL_INVALID_CONVERSION;
            break;

        case 'g':
        case 'G':
            if (fval.prec_digits == 0)
                fval.prec_digits = 1;
        case 'e':
        case 'E':
            if (fval.arg_size == ARG_SHORT || fval.arg_size == ARG_INTMAX
                || fval.arg_size == ARG_SIZE_T || fval.arg_size == ARG_PTRDIFF
                || fval.arg_size == ARG_LONG_LONG || fval.arg_size == ARG_CHAR)
                fval.conversion = MSL_INVALID_CONVERSION;
            else if (!fval.has_precision)
                fval.prec_digits = MSL_DEFAULT_PRECISION;
            break;

        case 'p':
            fval.conversion = 'x';
            fval.alt_flag = 1;
            fval.arg_size = ARG_LONG;
            fval.prec_digits = MSL_POINTER_PRECISION;
            break;

        case 'c':
            if (fval.arg_size == ARG_LONG)
                fval.arg_size = ARG_WCHAR;
            else if (fval.has_precision || fval.arg_size != ARG_NORMAL)
                fval.conversion = MSL_INVALID_CONVERSION;
            break;

        case 's':
            if (fval.arg_size == ARG_LONG)
                fval.arg_size = ARG_WCHAR;
            else if (fval.arg_size != ARG_NORMAL)
                fval.conversion = MSL_INVALID_CONVERSION;
            break;

        case 'n':
            if (fval.arg_size == ARG_LONG_DOUBLE)
                fval.conversion = MSL_INVALID_CONVERSION;
            break;

        default:
            fval.conversion = MSL_INVALID_CONVERSION;
            break;
    }

    *format = fval;
    return s + 1;
}

char* format_long(long number, char* buff_end, PrintSpec format)
{
    unsigned long unsigned_num, base;
    char* cursor;
    int count, n_digits;
    int minus_sign = 0;

    unsigned_num = (unsigned long)number;
    n_digits = minus_sign;
    cursor = buff_end;
    *--cursor = n_digits;

    if (!number && !format.prec_digits && !(format.alt_flag && format.conversion == 'o'))
        return cursor;

    switch (format.conversion) {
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
            format.sign_flags = only_minus;
            break;
        case 'u':
            base = MSL_BASE_DEC;
            format.sign_flags = only_minus;
            break;
        case 'x':
        case 'X':
            base = MSL_BASE_HEX;
            format.sign_flags = only_minus;
            break;
    }

    do {
        count = unsigned_num % base;
        unsigned_num /= base;
        if (count < MSL_BASE_DEC)
            count += '0';
        else if (format.conversion == 'x')
            count += 'a' - MSL_BASE_DEC;
        else
            count += 'A' - MSL_BASE_DEC;
        *--cursor = count;
        ++n_digits;
    } while (unsigned_num != 0);

    if (base == MSL_BASE_OCT && format.alt_flag && *(unsigned char*)cursor != '0') {
        *--cursor = '0';
        ++n_digits;
    }

    if (format.justify == zero_fill) {
        format.prec_digits = format.min_width;
        if (minus_sign || format.sign_flags != only_minus)
            --format.prec_digits;
        if (base == MSL_BASE_HEX && format.alt_flag)
            format.prec_digits -= MSL_HEX_PREFIX_LEN;
    }

    if ((buff_end - cursor) + format.prec_digits > MSL_PRINTF_MAX_DIGITS)
        return 0;

    while (n_digits < format.prec_digits) {
        *--cursor = '0';
        ++n_digits;
    }

    if (base == MSL_BASE_HEX && format.alt_flag) {
        *--cursor = format.conversion;
        *--cursor = '0';
    }

    if (minus_sign)
        *--cursor = '-';
    else if (format.sign_flags == sign_always)
        *--cursor = '+';
    else if (format.sign_flags == space_holder)
        *--cursor = ' ';

    return cursor;
}

char* format_long_long(long long number, char* buff_end, PrintSpec format)
{
    unsigned long long base;
    char* cursor;
    int count, n_digits;
    int minus_sign = 0;

    n_digits = minus_sign;
    cursor = buff_end;
    *--cursor = n_digits;

    if (!number && !format.prec_digits && !(format.alt_flag && format.conversion == 'o'))
        return cursor;

    switch (format.conversion) {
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
            format.sign_flags = only_minus;
            break;
        case 'u':
            base = MSL_BASE_DEC;
            format.sign_flags = only_minus;
            break;
        case 'x':
        case 'X':
            base = MSL_BASE_HEX;
            format.sign_flags = only_minus;
            break;
    }

    do {
        count = number % base;
        number /= base;
        if (count < MSL_BASE_DEC)
            count += '0';
        else if (format.conversion == 'x')
            count += 'a' - MSL_BASE_DEC;
        else
            count += 'A' - MSL_BASE_DEC;
        *--cursor = count;
        ++n_digits;
    } while (number != 0);

    if (base == MSL_BASE_OCT && format.alt_flag && (unsigned char)*cursor != '0') {
        *--cursor = '0';
        ++n_digits;
    }

    if (format.justify == zero_fill) {
        format.prec_digits = format.min_width;
        if (minus_sign || format.sign_flags != only_minus)
            --format.prec_digits;
        if (base == MSL_BASE_HEX && format.alt_flag)
            format.prec_digits -= MSL_HEX_PREFIX_LEN;
    }

    if ((buff_end - cursor) + format.prec_digits > MSL_PRINTF_MAX_DIGITS)
        return 0;

    while (n_digits < format.prec_digits) {
        *--cursor = '0';
        ++n_digits;
    }

    if (base == MSL_BASE_HEX && format.alt_flag) {
        *--cursor = format.conversion;
        *--cursor = '0';
    }

    if (minus_sign)
        *--cursor = '-';
    else if (format.sign_flags == sign_always)
        *--cursor = '+';
    else if (format.sign_flags == space_holder)
        *--cursor = ' ';

    return cursor;
}

char* format_double_hex(double x, char* buff_end, PrintSpec format)
{
    decform form;
    PrintSpec e_spec;
    DecimalForm dec;
    char* cursor;
    unsigned char digit_value;
    unsigned long exp_value;
    int prec_value;
    int sign_mode;
    int alt_form;
    int conv_code;
    int i;
    unsigned char* q;
    unsigned char* r;
    int count;
    int bitpos;

    prec_value = format.prec_digits;
    conv_code = format.conversion;
    alt_form = format.alt_flag;
    sign_mode = format.sign_flags;

    if (prec_value > MSL_PRINTF_MAX_DIGITS)
        return 0;

    form.style = 0;
    form.n_digits = MSL_DECIMAL_DIGITS;

    __num2dec(&form, x, &dec);

    if (fabs(x) == 0.0) {
        cursor = buff_end - MSL_HEX_ZERO_BUF;
        strcpy(cursor, sHexZeroString);
        return cursor;
    }

    if (dec.significand.digits_text[0] == 'I') {
        if (dec.sign_flag) {
            cursor = buff_end - MSL_NEG_INF_BUF;
            if (conv_code == 'A')
                strcpy(cursor, sNegInfUpperString);
            else
                strcpy(cursor, sNegInfLowerString);
        } else {
            cursor = buff_end - MSL_INF_BUF;
            if (conv_code == 'A')
                strcpy(cursor, sInfUpperString);
            else
                strcpy(cursor, sInfLowerString);
        }
        return cursor;
    } else if (dec.significand.digits_text[0] == 'N') {
        if (dec.sign_flag) {
            cursor = buff_end - MSL_NEG_INF_BUF;
            if (conv_code == 'A')
                strcpy(cursor, sNegNanUpperString);
            else
                strcpy(cursor, sNegNanLowerString);
        } else {
            cursor = buff_end - MSL_INF_BUF;
            if (conv_code == 'A')
                strcpy(cursor, sNanUpperString);
            else
                strcpy(cursor, sNanLowerString);
        }
        return cursor;
    }

    e_spec.justify = right_justification;
    e_spec.sign_flags = sign_always;
    e_spec.has_precision = 0;
    e_spec.alt_flag = 0;
    e_spec.arg_size = 0;
    e_spec.min_width = 0;
    e_spec.prec_digits = 1;
    e_spec.conversion = 'd';

    q = (unsigned char*)&x;

    for (i = 0; i < MSL_DOUBLE_HALF_BYTES; i++) {
        digit_value = q[i];
        q[i] = q[MSL_DOUBLE_LAST_BYTE - i];
        q[MSL_DOUBLE_LAST_BYTE - i] = digit_value;
    }

    exp_value = (((unsigned char*)&x)[0] << 25 | ((unsigned char*)&x)[1] << 17);
    exp_value = (exp_value >> 21) & MSL_DOUBLE_EXP_MASK;

    cursor = format_long(exp_value - MSL_DOUBLE_EXP_BIAS, buff_end, e_spec);

    if (conv_code == 'a')
        *--cursor = 'p';
    else
        *--cursor = 'P';

    bitpos = prec_value * MSL_HEX_DIGIT_BITS + (MSL_DOUBLE_HEADER_BITS - 1);
    r = (unsigned char*)&x;

    for (count = prec_value; count >= 1; count--) {
        if (bitpos < MSL_DOUBLE_BITS) {
            digit_value = r[bitpos >> 3] >> (MSL_BYTE_LAST_BIT - (bitpos & MSL_BYTE_LAST_BIT));

            if ((bitpos & ~MSL_BYTE_LAST_BIT) != ((bitpos - MSL_HEX_DIGIT_BITS) & ~MSL_BYTE_LAST_BIT))
                digit_value |= (r[(bitpos >> 3) - 1] << 8) >> (MSL_BYTE_LAST_BIT - (bitpos & MSL_BYTE_LAST_BIT));

            digit_value &= MSL_NIBBLE_MASK;

            if (digit_value < MSL_BASE_DEC)
                digit_value += '0';
            else if (conv_code == 'a')
                digit_value += 'a' - MSL_BASE_DEC;
            else
                digit_value += 'A' - MSL_BASE_DEC;
        } else {
            digit_value = '0';
        }

        *--cursor = digit_value;
        bitpos -= MSL_HEX_DIGIT_BITS;
    }

    if (prec_value || alt_form)
        *--cursor = '.';

    *--cursor = '1';

    if (conv_code == 'a')
        *--cursor = 'x';
    else
        *--cursor = 'X';

    *--cursor = '0';

    if (dec.sign_flag)
        *--cursor = '-';
    else if (sign_mode == sign_always)
        *--cursor = '+';
    else if (sign_mode == space_holder)
        *--cursor = ' ';

    return cursor;
}

void round_decimal_digits(DecimalDigits* dec, int new_length)
{
    unsigned char* n_digits;
    unsigned char* q;
    unsigned char* end;
    unsigned int d;
    unsigned int e;
    int carry;
    int len;

    if (new_length < 0) {
    reset_value:
        dec->exponent10 = 0;
        dec->significand.length = 1;
        dec->significand.digits_text[0] = '0';
        return;
    }
    len = dec->significand.length;
    if (new_length >= len)
        return;

    n_digits = &dec->significand.digits_text[0];
    q = n_digits + new_length + 1;
    d = (*--q - '0') & MSL_BYTE_MASK;
    if (d == MSL_ROUND_HALF) {
        end = n_digits + len;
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
        dec->significand.length = 1;
        dec->significand.digits_text[0] = '1';
        return;
    }
    if (new_length == 0)
        goto reset_value;
    dec->significand.length = new_length;
}

char* format_float(double x, char* buff_end, PrintSpec format)
{
    int int_digits;
    int conv_code;
    decform form;
    int prec_value;
    int sign_mode;
    unsigned char* q;
    int power;
    int count;
    char sign;
    int alt_form;
    int n_digits;
    DecimalDigits dec;
    unsigned char* cursor;

    form.style = 0;
    form.n_digits = MSL_DECIMAL_DIGITS;

    conv_code = format.conversion;
    prec_value = (int)format.prec_digits;
    alt_form = format.alt_flag;
    sign_mode = format.sign_flags;

    __num2dec(&form, x, &dec);

    cursor = dec.significand.digits_text + dec.significand.length;

    while (dec.significand.length > 1 && *--cursor == '0') {
        --dec.significand.length;
        ++dec.exponent10;
    }

    switch (*dec.significand.digits_text) {
        case '0':
            dec.exponent10 = 0;
            break;

        case 'I':
            if (_dls(x, 0.0)) {
                cursor = (unsigned char*)buff_end - MSL_NEG_INF_BUF;
                if (ISUPPER(conv_code))
                    strcpy((char*)cursor, sNegInfUpperString);
                else
                    strcpy((char*)cursor, sNegInfLowerString);
            } else {
                cursor = (unsigned char*)buff_end - MSL_INF_BUF;
                if (ISUPPER(conv_code))
                    strcpy((char*)cursor, sInfUpperString);
                else
                    strcpy((char*)cursor, sInfLowerString);
            }
            return (char*)cursor;

        case 'N':
            if (dec.sign) {
                cursor = (unsigned char*)buff_end - MSL_NEG_INF_BUF;
                if (ISUPPER(conv_code))
                    strcpy((char*)cursor, sNegNanUpperString);
                else
                    strcpy((char*)cursor, sNegNanLowerString);
            } else {
                cursor = (unsigned char*)buff_end - MSL_INF_BUF;
                if (ISUPPER(conv_code))
                    strcpy((char*)cursor, sNanUpperString);
                else
                    strcpy((char*)cursor, sNanLowerString);
            }
            return (char*)cursor;
    }

    dec.exponent10 += dec.significand.length - 1;

    cursor = (unsigned char*)buff_end;
    *--cursor = 0;

    switch (conv_code) {
        case 'g':
        case 'G':
            if (dec.significand.length > prec_value)
                round_decimal_digits(&dec, prec_value);

            if (dec.exponent10 < -MSL_GENERAL_MIN_EXP || dec.exponent10 >= prec_value) {
                if (alt_form)
                    --prec_value;
                else
                    prec_value = dec.significand.length - 1;

                if (conv_code == 'g')
                    conv_code = 'e';
                else
                    conv_code = 'E';

                goto use_e_format;
            }

            if (alt_form)
                prec_value -= dec.exponent10 + 1;
            else if ((prec_value = dec.significand.length - (dec.exponent10 + 1)) < 0)
                prec_value = 0;

            goto use_f_format;

        case 'e':
        case 'E':
        use_e_format:
            if (dec.significand.length > prec_value + 1)
                round_decimal_digits(&dec, prec_value + 1);

            power = dec.exponent10;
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
            *--cursor = conv_code;

            if (prec_value + (buff_end - (char*)cursor) > MSL_PRINTF_MAX_DIGITS)
                return 0;

            if (dec.significand.length < prec_value + 1) {
                count = prec_value + 2 - dec.significand.length;

                while (--count)
                    *--cursor = '0';
            }

            q = dec.significand.digits_text + dec.significand.length;
            count = dec.significand.length;

            while (--count)
                *--cursor = *--q;

            if (prec_value || alt_form)
                *--cursor = '.';

            *--cursor = *dec.significand.digits_text;

            if (dec.sign)
                *--cursor = '-';
            else if (sign_mode == sign_always)
                *--cursor = '+';
            else if (sign_mode == space_holder)
                *--cursor = ' ';
            break;

        case 'f':
        case 'F':
        use_f_format:
            if ((n_digits = dec.significand.length - dec.exponent10 - 1) < 0)
                n_digits = 0;

            if (n_digits > prec_value) {
                round_decimal_digits(&dec, dec.significand.length - (n_digits - prec_value));

                if ((n_digits = dec.significand.length - dec.exponent10 - 1) < 0)
                    n_digits = 0;
            }

            if ((int_digits = dec.exponent10 + 1) < 0)
                int_digits = 0;

            if (int_digits + n_digits > MSL_PRINTF_MAX_DIGITS)
                return 0;

            q = dec.significand.digits_text + dec.significand.length;

            for (count = 0; count < prec_value - n_digits; ++count)
                *--cursor = '0';

            {
                int i;
                for (i = 0; i < n_digits && i < dec.significand.length; ++i)
                    *--cursor = *--q;

                for (; i < n_digits; ++i)
                    *--cursor = '0';
            }

            if (prec_value || alt_form)
                *--cursor = '.';

            if (int_digits) {
                int i;
                for (i = 0; i < int_digits - dec.significand.length; ++i)
                    *--cursor = '0';

                for (; i < int_digits; ++i)
                    *--cursor = *--q;
            } else
                *--cursor = '0';

            if (dec.sign)
                *--cursor = '-';
            else if (sign_mode == sign_always)
                *--cursor = '+';
            else if (sign_mode == space_holder)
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
