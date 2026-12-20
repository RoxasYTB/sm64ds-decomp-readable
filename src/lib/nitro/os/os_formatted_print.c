#include "base_types.h"
#include "nitro/os/os_formatted_print.h"

#define OSPF_RADIX_DEC      10
#define OSPF_RADIX_OCT      8
#define OSPF_RADIX_HEX      16
#define OSPF_LL_WORDS       2

#define OSPF_FLAG_SPACE    0x1
#define OSPF_FLAG_PLUS     0x2
#define OSPF_FLAG_ALT      0x4
#define OSPF_FLAG_LEFT     0x8
#define OSPF_FLAG_ZERO     0x10
#define OSPF_FLAG_LONG     0x20
#define OSPF_FLAG_SHORT    0x40
#define OSPF_FLAG_LONGLONG 0x80
#define OSPF_FLAG_CHAR     0x100
#define OSPF_FLAG_UNSIGNED 0x1000
#define OSPF_NUMBUF_SIZE   26
#define OSPF_UNBOUNDED    0x7fffffff

typedef struct printfStr {
    s32 space_left;
    char* stringEnd;
    char* stringStart;
} printfStr;

int OS_VSPrintf(char* buffer, const char* format, void* arg_list);
int OS_VSNPrintf(char* buffer, int bufsz, const char* format, int* arg_list);

void string_put_char(printfStr* dest, int value);
void string_fill_char(printfStr* dest, s8 value, int count);
void string_put_string(printfStr* dest, const char* src, int count);

void OS_PutStringInit(const char* str)
{
    (void)str;
}

void string_put_char(printfStr* dest, int value)
{
    if (dest->space_left != 0) {
        dest->stringEnd[0] = value;
        dest->space_left--;
    }

    dest->stringEnd++;
}

void string_fill_char(printfStr* dest, s8 value, int count)
{
    u32 written;
    u32 to_write;

    if (count <= 0)
        return;

    to_write = dest->space_left;
    if (to_write > count)
        to_write = count;

    for (written = 0; written < to_write; written++)
        dest->stringEnd[written] = value;

    dest->space_left -= to_write;
    dest->stringEnd += count;
}

void string_put_string(printfStr* dest, const char* src, int count)
{
    u32 written;
    u32 to_write;

    if (count <= 0)
        return;

    to_write = dest->space_left;
    if (to_write > count)
        to_write = count;

    for (written = 0; written < to_write; written++)
        dest->stringEnd[written] = src[written];

    dest->space_left -= to_write;
    dest->stringEnd += count;
}

int OS_SPrintf(char* buffer, const char* format, ...)
{
    void* arg_list = ((u32*)((u32)&format & ~3) + 1);
    return OS_VSPrintf(buffer, format, arg_list);
}

int OS_VSPrintf(char* buffer, const char* format, void* arg_list)
{
    return OS_VSNPrintf(buffer, OSPF_UNBOUNDED, format, arg_list);
}

#pragma opt_strength_reduction off
#pragma opt_lifetimes off
int OS_VSNPrintf(char* buffer, int bufsz, const char* fmt, int* arg_list)
{
    s32 nsave;
    s32 pad_flags[3];
    s32 zero_pad;
    s32 neg1;
    s32 ten;
    s32 lca;
    s32 eight;
    s32 uca;
    s32 spc;
    s32 zch;
    s32 sixteen;
    s32 one;
    s32 two;
    s32 minus;
    s32 plus;
    char prefix_buf[2];
    char numbuf[OSPF_NUMBUF_SIZE];
    printfStr str;
    int cnt_value;
    int prefix_len;
    int flag_bits;
    s64 v;
    int prec_value;
    int zeros;
    int lj;
    const char* percent_ptr;

    str.space_left = bufsz;
    str.stringStart = buffer;
    str.stringEnd = buffer;
    nsave = bufsz;
    if (*fmt != 0) {
        spc = ' ';
        zch = '0';
        zero_pad = 0;
        neg1 = -1;
        ten = OSPF_RADIX_DEC;
        lca = 'a' - OSPF_RADIX_DEC;
        eight = OSPF_RADIX_OCT;
        uca = 'A' - OSPF_RADIX_DEC;
        sixteen = OSPF_RADIX_HEX;
        one = 1;
        plus = '+';
        minus = '-';
        two = OSPF_LL_WORDS;
        do {
            u8 c = *(u8*)fmt;
            if ((u32)((c ^ 0x20) - 0xa1) < 0x3c) {
                s8 c2;
                string_put_char(&str, c);
                c2 = *++fmt;
                if (c2 != 0) {
                    fmt++;
                    string_put_char(&str, c2);
                }
            } else if (c != '%') {
                fmt++;
                string_put_char(&str, c);
            } else {
                flag_bits = zero_pad;
                prec_value = neg1;
                pad_flags[0] = zero_pad;
                pad_flags[1] = ten;
                pad_flags[2] = lca;
                percent_ptr = fmt;
                for (;;) {
                    s8 frame_count = *++fmt;
                    switch (frame_count) {
                        case '+':
                            if (fmt[-1] != ' ')
                                break;
                            flag_bits |= OSPF_FLAG_PLUS;
                            continue;
                        case ' ':
                            flag_bits |= OSPF_FLAG_SPACE;
                            continue;
                        case '-':
                            flag_bits |= OSPF_FLAG_LEFT;
                            continue;
                        case '0':
                            flag_bits |= OSPF_FLAG_ZERO;
                            continue;
                    }
                    break;
                }
                if (*fmt == '*') {
                    int w;
                    fmt++;
                    arg_list++;
                    w = arg_list[-1];
                    pad_flags[0] = w;
                    if (w < 0) {
                        pad_flags[0] = -w;
                        flag_bits |= OSPF_FLAG_LEFT;
                    }
                } else {
                    while (*fmt >= '0' && *fmt <= '9') {
                        pad_flags[0] = pad_flags[0] * OSPF_RADIX_DEC + *fmt++ - '0';
                    }
                }
                if (*fmt == '.') {
                    s8 pc2 = *++fmt;
                    prec_value = zero_pad;
                    if (pc2 == '*') {
                        fmt++;
                        arg_list++;
                        prec_value = arg_list[-1];
                        if (prec_value < 0)
                            prec_value = neg1;
                    } else {
                        while (*fmt >= '0' && *fmt <= '9') {
                            prec_value = prec_value * OSPF_RADIX_DEC + *fmt++ - '0';
                        }
                    }
                }
                {
                    s8 mc = *fmt;
                    switch (mc) {
                        case 'h':
                            if (*++fmt != 'h') {
                                flag_bits |= OSPF_FLAG_SHORT;
                            } else {
                                fmt++;
                                flag_bits |= OSPF_FLAG_CHAR;
                            }
                            break;
                        case 'l':
                            if (*++fmt != 'l') {
                                flag_bits |= OSPF_FLAG_LONG;
                            } else {
                                fmt++;
                                flag_bits |= OSPF_FLAG_LONGLONG;
                            }
                            break;
                    }
                }
                {
                    s8 cc = *fmt;
                    switch (cc) {
                        case 'o':
                            pad_flags[1] = eight;
                            flag_bits |= OSPF_FLAG_UNSIGNED;
                            goto num;
                        case 'u':
                            flag_bits |= OSPF_FLAG_UNSIGNED;
                            goto num;
                        case 'X':
                            pad_flags[2] = uca;
                            goto xhex;
                        case 'p':
                            flag_bits |= OSPF_FLAG_ALT;
                            prec_value = eight;
                            goto xhex;
                        case 'c': {
                            int ch;
                            if (prec_value >= 0)
                                goto dflt;
                            arg_list++;
                            ch = arg_list[-1];
                            if (flag_bits & OSPF_FLAG_LEFT) {
                                string_put_char(&str, (char)ch);
                                string_fill_char(&str, spc, pad_flags[0] - 1);
                            } else {
                                char padc = (flag_bits & OSPF_FLAG_ZERO) ? zch : spc;
                                string_fill_char(&str, padc, pad_flags[0] - 1);
                                string_put_char(&str, (char)ch);
                            }
                            fmt++;
                            break;
                        }
                        case 's': {
                            char* s;
                            prefix_len = zero_pad;
                            arg_list++;
                            s = (char*)arg_list[-1];
                            if (prec_value < 0) {
                                while (s[prefix_len] != 0)
                                    prefix_len++;
                            } else {
                                while (prefix_len < prec_value && s[prefix_len] != 0)
                                    prefix_len++;
                            }
                            pad_flags[0] -= prefix_len;
                            if (flag_bits & OSPF_FLAG_LEFT) {
                                string_put_string(&str, s, prefix_len);
                                string_fill_char(&str, spc, pad_flags[0]);
                            } else {
                                char padc = (flag_bits & OSPF_FLAG_ZERO) ? zch : spc;
                                string_fill_char(&str, padc, pad_flags[0]);
                                string_put_string(&str, s, prefix_len);
                            }
                            fmt++;
                            break;
                        }
                        case 'n': {
                            int count = str.stringEnd - str.stringStart;
                            if (!(flag_bits & OSPF_FLAG_CHAR)) {
                                if (flag_bits & OSPF_FLAG_SHORT) {
                                    arg_list++;
                                    *(short*)arg_list[-1] = count;
                                } else if (flag_bits & OSPF_FLAG_LONGLONG) {
                                    arg_list++;
                                    *(s64*)arg_list[-1] = count;
                                } else {
                                    arg_list++;
                                    *(int*)arg_list[-1] = count;
                                }
                            }
                            fmt++;
                            break;
                        }
                        case '%':
                            if (percent_ptr + 1 == fmt) {
                                fmt++;
                                string_put_char(&str, cc);
                                break;
                            }
                        default:
                        dflt:
                            string_put_string(&str, percent_ptr, fmt - percent_ptr);
                            break;
                        case 'x':
                        xhex:
                            pad_flags[1] = sixteen;
                            flag_bits |= OSPF_FLAG_UNSIGNED;
                        case 'd':
                        case 'i':
                        num:
                            if (flag_bits & OSPF_FLAG_LEFT)
                                flag_bits &= ~OSPF_FLAG_ZERO;
                            prefix_len = zero_pad;
                            if (prec_value >= 0)
                                flag_bits &= ~OSPF_FLAG_ZERO;
                            else
                                prec_value = one;
                            if (flag_bits & OSPF_FLAG_UNSIGNED) {
                                if (flag_bits & OSPF_FLAG_CHAR) {
                                    arg_list++;

                                    v = *(u8*)&arg_list[-1];
                                } else if (flag_bits & OSPF_FLAG_SHORT) {
                                    arg_list++;
                                    v = *(u16*)&arg_list[-1];
                                } else if (flag_bits & OSPF_FLAG_LONGLONG) {
                                    arg_list += OSPF_LL_WORDS;
                                    v = *(s64*)&arg_list[-OSPF_LL_WORDS];
                                } else {
                                    arg_list++;
                                    v = (u32)arg_list[-1];
                                }
                                flag_bits &= ~(OSPF_FLAG_SPACE | OSPF_FLAG_PLUS);
                                if (flag_bits & OSPF_FLAG_ALT) {
                                    if (pad_flags[1] == OSPF_RADIX_HEX) {
                                        if (v != 0) {
                                            prefix_buf[1] = zch;
                                            prefix_len = two;
                                            prefix_buf[0] = pad_flags[2] + ('x' - ('a' - 10));
                                        }
                                    } else if (pad_flags[1] == OSPF_RADIX_OCT) {
                                        prefix_buf[0] = zch;
                                        prefix_len = one;
                                    }
                                }
                            } else {
                                if (flag_bits & OSPF_FLAG_CHAR) {
                                    arg_list++;

                                    v = *(s8*)&arg_list[-1];
                                } else if (flag_bits & OSPF_FLAG_SHORT) {
                                    arg_list++;
                                    v = *(short*)&arg_list[-1];
                                } else if (flag_bits & OSPF_FLAG_LONGLONG) {
                                    arg_list += OSPF_LL_WORDS;
                                    v = *(s64*)&arg_list[-OSPF_LL_WORDS];
                                } else {
                                    arg_list++;
                                    v = arg_list[-1];
                                }
                                if ((((s64)zero_pad << 32 | (u32)(v >> 32)) & 0x80000000) != 0) {
                                    prefix_buf[0] = minus;
                                    v = ~v + 1;
                                    prefix_len = one;
                                } else if (v != 0 || prec_value != 0) {
                                    if (flag_bits & OSPF_FLAG_PLUS) {
                                        prefix_buf[0] = plus;
                                        prefix_len = one;
                                    } else if (flag_bits & 1) {
                                        prefix_buf[0] = spc;
                                        prefix_len = one;
                                    }
                                }
                            }
                            cnt_value = zero_pad;
                            if (v != 0) {
                                do {
                                    int digit = (v % (u64)pad_flags[1]);
                                    int dch;
                                    v = v / (u64)pad_flags[1];
                                    if (digit < OSPF_RADIX_DEC)
                                        dch = digit + '0';
                                    else
                                        dch = digit + pad_flags[2];
                                    numbuf[cnt_value] = dch;
                                    cnt_value++;
                                } while (v != 0);
                            }
                            if (prefix_len > 0) {
                                if (prefix_buf[0] == '0') {
                                    numbuf[cnt_value] = zch;
                                    prefix_len = zero_pad;
                                    cnt_value++;
                                }
                            }
                            zeros = prec_value - cnt_value;
                            if (flag_bits & OSPF_FLAG_ZERO) {
                                int t = pad_flags[0] - cnt_value - prefix_len;
                                if (zeros < t)
                                    zeros = t;
                            }
                            if (zeros > 0)
                                pad_flags[0] -= zeros;
                            pad_flags[0] -= prefix_len + cnt_value;
                            lj = flag_bits & OSPF_FLAG_LEFT;
                            if (!lj)
                                string_fill_char(&str, spc, pad_flags[0]);
                            if (prefix_len > 0) {
                                char* p = prefix_buf + prefix_len;
                                do {
                                    s8 pch = *--p;
                                    prefix_len--;
                                    string_put_char(&str, pch);
                                } while (prefix_len > 0);
                            }
                            string_fill_char(&str, zch, zeros);
                            if (cnt_value > 0) {
                                char* digit_end = numbuf + cnt_value;
                                do {
                                    s8 digit = *--digit_end;
                                    cnt_value--;
                                    string_put_char(&str, digit);
                                } while (cnt_value > 0);
                            }
                            if (lj)
                                string_fill_char(&str, spc, pad_flags[0]);
                            fmt++;
                            break;
                    }
                }
            }
        } while (*fmt != 0);
    }
    if (str.space_left != 0) {
        *str.stringEnd = 0;
    } else if (nsave != 0) {
        *((str.stringStart + nsave) - 1) = 0;
    }
    return str.stringEnd - str.stringStart;
}
