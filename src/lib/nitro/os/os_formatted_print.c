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

int OS_VSPrintf(char* buffer, const char* format, void* args);
int OS_VSNPrintf(char* buffer, int bufsz, const char* format, int* args);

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
    void* args = ((u32*)((u32)&format & ~3) + 1);
    return OS_VSPrintf(buffer, format, args);
}

int OS_VSPrintf(char* buffer, const char* format, void* args)
{
    return OS_VSNPrintf(buffer, OSPF_UNBOUNDED, format, args);
}

#pragma opt_strength_reduction off
#pragma opt_lifetimes off
int OS_VSNPrintf(char* buffer, int bufsz, const char* fmt, int* args)
{
    int nsave;
    int pf[3];
    int zero;
    int neg1;
    int ten;
    int lca;
    int eight;
    int uca;
    int spc;
    int zch;
    int sixteen;
    int one;
    int two;
    int minus;
    int plus;
    char prefixbuf[2];
    char numbuf[OSPF_NUMBUF_SIZE];
    printfStr str;
    int cnt_value;
    int nprefix;
    int flag_bits;
    s64 v;
    int prec;
    int zeros;
    int lj;
    const char* pct;

    str.space_left = bufsz;
    str.stringStart = buffer;
    str.stringEnd = buffer;
    nsave = bufsz;
    if (*fmt != 0) {
        spc = ' ';
        zch = '0';
        zero = 0;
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
                flag_bits = zero;
                prec = neg1;
                pf[0] = zero;
                pf[1] = ten;
                pf[2] = lca;
                pct = fmt;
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
                    args++;
                    w = args[-1];
                    pf[0] = w;
                    if (w < 0) {
                        pf[0] = -w;
                        flag_bits |= OSPF_FLAG_LEFT;
                    }
                } else {
                    while (*fmt >= '0' && *fmt <= '9') {
                        pf[0] = pf[0] * OSPF_RADIX_DEC + *fmt++ - '0';
                    }
                }
                if (*fmt == '.') {
                    s8 pc2 = *++fmt;
                    prec = zero;
                    if (pc2 == '*') {
                        fmt++;
                        args++;
                        prec = args[-1];
                        if (prec < 0)
                            prec = neg1;
                    } else {
                        while (*fmt >= '0' && *fmt <= '9') {
                            prec = prec * OSPF_RADIX_DEC + *fmt++ - '0';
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
                            pf[1] = eight;
                            flag_bits |= OSPF_FLAG_UNSIGNED;
                            goto num;
                        case 'u':
                            flag_bits |= OSPF_FLAG_UNSIGNED;
                            goto num;
                        case 'X':
                            pf[2] = uca;
                            goto xhex;
                        case 'p':
                            flag_bits |= OSPF_FLAG_ALT;
                            prec = eight;
                            goto xhex;
                        case 'c': {
                            int ch;
                            if (prec >= 0)
                                goto dflt;
                            args++;
                            ch = args[-1];
                            if (flag_bits & OSPF_FLAG_LEFT) {
                                string_put_char(&str, (char)ch);
                                string_fill_char(&str, spc, pf[0] - 1);
                            } else {
                                char padc = (flag_bits & OSPF_FLAG_ZERO) ? zch : spc;
                                string_fill_char(&str, padc, pf[0] - 1);
                                string_put_char(&str, (char)ch);
                            }
                            fmt++;
                            break;
                        }
                        case 's': {
                            char* s;
                            nprefix = zero;
                            args++;
                            s = (char*)args[-1];
                            if (prec < 0) {
                                while (s[nprefix] != 0)
                                    nprefix++;
                            } else {
                                while (nprefix < prec && s[nprefix] != 0)
                                    nprefix++;
                            }
                            pf[0] -= nprefix;
                            if (flag_bits & OSPF_FLAG_LEFT) {
                                string_put_string(&str, s, nprefix);
                                string_fill_char(&str, spc, pf[0]);
                            } else {
                                char padc = (flag_bits & OSPF_FLAG_ZERO) ? zch : spc;
                                string_fill_char(&str, padc, pf[0]);
                                string_put_string(&str, s, nprefix);
                            }
                            fmt++;
                            break;
                        }
                        case 'n': {
                            int count = str.stringEnd - str.stringStart;
                            if (!(flag_bits & OSPF_FLAG_CHAR)) {
                                if (flag_bits & OSPF_FLAG_SHORT) {
                                    args++;
                                    *(short*)args[-1] = count;
                                } else if (flag_bits & OSPF_FLAG_LONGLONG) {
                                    args++;
                                    *(s64*)args[-1] = count;
                                } else {
                                    args++;
                                    *(int*)args[-1] = count;
                                }
                            }
                            fmt++;
                            break;
                        }
                        case '%':
                            if (pct + 1 == fmt) {
                                fmt++;
                                string_put_char(&str, cc);
                                break;
                            }
                        default:
                        dflt:
                            string_put_string(&str, pct, fmt - pct);
                            break;
                        case 'x':
                        xhex:
                            pf[1] = sixteen;
                            flag_bits |= OSPF_FLAG_UNSIGNED;
                        case 'd':
                        case 'i':
                        num:
                            if (flag_bits & OSPF_FLAG_LEFT)
                                flag_bits &= ~OSPF_FLAG_ZERO;
                            nprefix = zero;
                            if (prec >= 0)
                                flag_bits &= ~OSPF_FLAG_ZERO;
                            else
                                prec = one;
                            if (flag_bits & OSPF_FLAG_UNSIGNED) {
                                if (flag_bits & OSPF_FLAG_CHAR) {
                                    args++;

                                    v = *(u8*)&args[-1];
                                } else if (flag_bits & OSPF_FLAG_SHORT) {
                                    args++;
                                    v = *(u16*)&args[-1];
                                } else if (flag_bits & OSPF_FLAG_LONGLONG) {
                                    args += OSPF_LL_WORDS;
                                    v = *(s64*)&args[-OSPF_LL_WORDS];
                                } else {
                                    args++;
                                    v = (u32)args[-1];
                                }
                                flag_bits &= ~(OSPF_FLAG_SPACE | OSPF_FLAG_PLUS);
                                if (flag_bits & OSPF_FLAG_ALT) {
                                    if (pf[1] == OSPF_RADIX_HEX) {
                                        if (v != 0) {
                                            prefixbuf[1] = zch;
                                            nprefix = two;
                                            prefixbuf[0] = pf[2] + ('x' - ('a' - 10));
                                        }
                                    } else if (pf[1] == OSPF_RADIX_OCT) {
                                        prefixbuf[0] = zch;
                                        nprefix = one;
                                    }
                                }
                            } else {
                                if (flag_bits & OSPF_FLAG_CHAR) {
                                    args++;

                                    v = *(s8*)&args[-1];
                                } else if (flag_bits & OSPF_FLAG_SHORT) {
                                    args++;
                                    v = *(short*)&args[-1];
                                } else if (flag_bits & OSPF_FLAG_LONGLONG) {
                                    args += OSPF_LL_WORDS;
                                    v = *(s64*)&args[-OSPF_LL_WORDS];
                                } else {
                                    args++;
                                    v = args[-1];
                                }
                                if ((((s64)zero << 32 | (u32)(v >> 32)) & 0x80000000) != 0) {
                                    prefixbuf[0] = minus;
                                    v = ~v + 1;
                                    nprefix = one;
                                } else if (v != 0 || prec != 0) {
                                    if (flag_bits & OSPF_FLAG_PLUS) {
                                        prefixbuf[0] = plus;
                                        nprefix = one;
                                    } else if (flag_bits & 1) {
                                        prefixbuf[0] = spc;
                                        nprefix = one;
                                    }
                                }
                            }
                            cnt_value = zero;
                            if (v != 0) {
                                do {
                                    int digit = (v % (u64)pf[1]);
                                    int dch;
                                    v = v / (u64)pf[1];
                                    if (digit < OSPF_RADIX_DEC)
                                        dch = digit + '0';
                                    else
                                        dch = digit + pf[2];
                                    numbuf[cnt_value] = dch;
                                    cnt_value++;
                                } while (v != 0);
                            }
                            if (nprefix > 0) {
                                if (prefixbuf[0] == '0') {
                                    numbuf[cnt_value] = zch;
                                    nprefix = zero;
                                    cnt_value++;
                                }
                            }
                            zeros = prec - cnt_value;
                            if (flag_bits & OSPF_FLAG_ZERO) {
                                int t = pf[0] - cnt_value - nprefix;
                                if (zeros < t)
                                    zeros = t;
                            }
                            if (zeros > 0)
                                pf[0] -= zeros;
                            pf[0] -= nprefix + cnt_value;
                            lj = flag_bits & OSPF_FLAG_LEFT;
                            if (!lj)
                                string_fill_char(&str, spc, pf[0]);
                            if (nprefix > 0) {
                                char* p = prefixbuf + nprefix;
                                do {
                                    s8 pch = *--p;
                                    nprefix--;
                                    string_put_char(&str, pch);
                                } while (nprefix > 0);
                            }
                            string_fill_char(&str, zch, zeros);
                            if (cnt_value > 0) {
                                char* p2 = numbuf + cnt_value;
                                do {
                                    s8 dch2 = *--p2;
                                    cnt_value--;
                                    string_put_char(&str, dch2);
                                } while (cnt_value > 0);
                            }
                            if (lj)
                                string_fill_char(&str, spc, pf[0]);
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
