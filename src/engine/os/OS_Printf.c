/* String formatting (the Nitro SDK's os_printf.c), in arm9 .text.
 *
 * OS_VSNPrintf is a small vsnprintf: flags, width and precision (each may be
 * '*'), the h/hh/l/ll size modifiers and the d i o u x X p c s n % specs. A
 * Shift-JIS lead byte is copied with the byte after it, so a two-byte
 * character is never split. The three string_ helpers write into a printfStr,
 * which counts every character but stores only those that still fit.
 *
 * pret's pokediamond OS_printf.c defines string_put_char, string_fill_char,
 * string_put_string, OS_SPrintf, OS_VSPrintf, OS_SNPrintf and OS_VSNPrintf
 * in this order. mwccarm emits the bodies in reverse, so the ROM runs from
 * OS_VSNPrintf up to string_put_char.
 * OS_SNPrintf is not in this ROM: nothing calls it, so the linker dropped it.
 *
 * The SDK file opens with the debug-output hook OS_PutString, a function
 * pointer that starts at OS_PutStringInit (ntrtwl/NitroSDK os_printf.c). On
 * a development unit OS_PutStringInit picks the real console writer; in a
 * final ROM its body is compiled out, so it is empty and OS_PutString never
 * prints. Defined first, it lands highest, above
 * string_put_char.
 *
 * leftover: the pointer is this file's one .data word, still
 * unclaimed: owning .data makes this an intact-object TU, which needs its
 * own linkcheck admission. Until then OS_PutStringInit is global, not the
 * SDK's static, because the pointer that names it is defined outside.
 */
#include "types.h"
#include "nitro/os/printf.h"

#define OSPF_RADIX_DEC      10
#define OSPF_RADIX_OCT      8
#define OSPF_RADIX_HEX      16
#define OSPF_LL_WORDS       2   /* a long long argument takes two argument words */


/* OS_VSNPrintf's conversion flags */
#define OSPF_FLAG_SPACE    0x1    /* ' ' */
#define OSPF_FLAG_PLUS     0x2    /* '+' */
#define OSPF_FLAG_ALT      0x4    /* '#', and %p */
#define OSPF_FLAG_LEFT     0x8    /* '-' */
#define OSPF_FLAG_ZERO     0x10   /* '0' */
#define OSPF_FLAG_LONG     0x20   /* 'l' */
#define OSPF_FLAG_SHORT    0x40   /* 'h' */
#define OSPF_FLAG_LONGLONG 0x80   /* 'll' */
#define OSPF_FLAG_CHAR     0x100  /* 'hh' */
#define OSPF_FLAG_UNSIGNED 0x1000 /* %u, %o, %x, %X, %p */
#define OSPF_NUMBUF_SIZE   26     /* the digits of a number, written backwards */
#define OSPF_UNBOUNDED    0x7fffffff /* OS_SPrintf's buffer size: no limit */

typedef struct printfStr {
    s32 spaceLeft;
    char *stringEnd;
    char *stringStart;
} printfStr;

int OS_VSPrintf(char *buffer, const char *format, void *args);
int OS_VSNPrintf(char *buffer, int bufsz, const char *format, int *args);

void string_put_char(printfStr *dest, int value);
void string_fill_char(printfStr *dest, s8 value, int count);
void string_put_string(printfStr *dest, const char *src, int count);

void OS_PutStringInit(const char *str) {
    (void)str;
}

/* value is an int, not pret's s8: OS_VSNPrintf passes it both a u8 and an
 * s8, and with a char parameter those calls would narrow them first. */
void string_put_char(printfStr *dest, int value) {
    if (dest->spaceLeft != 0) {
        dest->stringEnd[0] = value;
        dest->spaceLeft--;
    }

    dest->stringEnd++;
}

/* Both fill and put advance stringEnd by the whole count, even past the
 * space left, so OS_VSNPrintf returns the length the output would have. */
void string_fill_char(printfStr *dest, s8 value, int count) {
    u32 written;
    u32 toWrite;

    if (count <= 0)
        return;

    toWrite = dest->spaceLeft;
    if (toWrite > count)
        toWrite = count;

    for (written = 0; written < toWrite; written++)
        dest->stringEnd[written] = value;

    dest->spaceLeft -= toWrite;
    dest->stringEnd += count;
}

void string_put_string(printfStr *dest, const char *src, int count) {
    u32 written;
    u32 toWrite;

    if (count <= 0)
        return;

    toWrite = dest->spaceLeft;
    if (toWrite > count)
        toWrite = count;

    for (written = 0; written < toWrite; written++)
        dest->stringEnd[written] = src[written];

    dest->spaceLeft -= toWrite;
    dest->stringEnd += count;
}

/* The variable arguments start on the stack word after format, which is
 * how pret's file spells va_start. */
int OS_SPrintf(char *buffer, const char *format, ...) {
    void *args = ((u32 *)((u32)&format & ~3) + 1); // the arguments follow the format on the stack: align down to a word, step past the format
    return OS_VSPrintf(buffer, format, args);
}

int OS_VSPrintf(char *buffer, const char *format, void *args) {
    return OS_VSNPrintf(buffer, OSPF_UNBOUNDED, format, args);
}

/* The pragmas reach to the end of the file, so they cover OS_VSNPrintf alone.
 * The named constant locals (zero, neg1, ten, ...) are a matching device,
 * not SDK source: the shard reached the ROM's register use with them. */
#pragma opt_strength_reduction off
#pragma opt_lifetimes off
int OS_VSNPrintf(char *buffer, int bufsz, const char *fmt, int *args) {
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
    int cnt;
    int nprefix;
    int flags;
    s64 v;
    int prec;
    int zeros;
    int lj;
    const char *pct;

    str.spaceLeft = bufsz;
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
            u8 c = *(u8 *)fmt;
            if ((u32)((c ^ 0x20) - 0xa1) < 0x3c) { // Shift-JIS lead byte: 0x81 to 0x9f or 0xe0 to 0xfc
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
                flags = zero;
                prec = neg1;
                pf[0] = zero;
                pf[1] = ten;
                pf[2] = lca;
                pct = fmt;
                for (;;) {
                    s8 fc = *++fmt;
                    switch (fc) {
                    case '+':
                        if (fmt[-1] != ' ')
                            break;
                        flags |= OSPF_FLAG_PLUS;
                        continue;
                    case ' ':
                        flags |= OSPF_FLAG_SPACE;
                        continue;
                    case '-':
                        flags |= OSPF_FLAG_LEFT;
                        continue;
                    case '0':
                        flags |= OSPF_FLAG_ZERO;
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
                        flags |= OSPF_FLAG_LEFT;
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
                            flags |= OSPF_FLAG_SHORT;
                        } else {
                            fmt++;
                            flags |= OSPF_FLAG_CHAR;
                        }
                        break;
                    case 'l':
                        if (*++fmt != 'l') {
                            flags |= OSPF_FLAG_LONG;
                        } else {
                            fmt++;
                            flags |= OSPF_FLAG_LONGLONG;
                        }
                        break;
                    }
                }
                {
                    s8 cc = *fmt;
                    switch (cc) {
                    case 'o':
                        pf[1] = eight;
                        flags |= OSPF_FLAG_UNSIGNED;
                        goto num;
                    case 'u':
                        flags |= OSPF_FLAG_UNSIGNED;
                        goto num;
                    case 'X':
                        pf[2] = uca;
                        goto xhex;
                    case 'p':
                        flags |= OSPF_FLAG_ALT;
                        prec = eight;
                        goto xhex;
                    case 'c': {
                        int ch;
                        if (prec >= 0)
                            goto dflt;
                        args++;
                        ch = args[-1];
                        if (flags & OSPF_FLAG_LEFT) {
                            string_put_char(&str, (char)ch);
                            string_fill_char(&str, spc, pf[0] - 1);
                        } else {
                            char padc = (flags & OSPF_FLAG_ZERO) ? zch : spc;
                            string_fill_char(&str, padc, pf[0] - 1);
                            string_put_char(&str, (char)ch);
                        }
                        fmt++;
                        break;
                    }
                    case 's': {
                        char *s;
                        nprefix = zero;
                        args++;
                        s = (char *)args[-1];
                        if (prec < 0) {
                            while (s[nprefix] != 0)
                                nprefix++;
                        } else {
                            while (nprefix < prec && s[nprefix] != 0)
                                nprefix++;
                        }
                        pf[0] -= nprefix;
                        if (flags & OSPF_FLAG_LEFT) {
                            string_put_string(&str, s, nprefix);
                            string_fill_char(&str, spc, pf[0]);
                        } else {
                            char padc = (flags & OSPF_FLAG_ZERO) ? zch : spc;
                            string_fill_char(&str, padc, pf[0]);
                            string_put_string(&str, s, nprefix);
                        }
                        fmt++;
                        break;
                    }
                    case 'n': {
                        int count = str.stringEnd - str.stringStart;
                        if (!(flags & OSPF_FLAG_CHAR)) {
                            if (flags & OSPF_FLAG_SHORT) {
                                args++;
                                *(short *)args[-1] = count;
                            } else if (flags & OSPF_FLAG_LONGLONG) {
                                args++;
                                *(s64 *)args[-1] = count;
                            } else {
                                args++;
                                *(int *)args[-1] = count;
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
                        flags |= OSPF_FLAG_UNSIGNED;
                    case 'd':
                    case 'i':
                    num:
                        if (flags & OSPF_FLAG_LEFT)
                            flags &= ~OSPF_FLAG_ZERO;
                        nprefix = zero;
                        if (prec >= 0)
                            flags &= ~OSPF_FLAG_ZERO;
                        else
                            prec = one;
                        if (flags & OSPF_FLAG_UNSIGNED) {
                            if (flags & OSPF_FLAG_CHAR) {
                                args++;
                                /* Kept (#821 r76): genuine SDK varargs reads, each slot at its
                                   declared width (here and below). */
                                v = *(u8 *)&args[-1];
                            } else if (flags & OSPF_FLAG_SHORT) {
                                args++;
                                v = *(u16 *)&args[-1];
                            } else if (flags & OSPF_FLAG_LONGLONG) {
                                args += OSPF_LL_WORDS;
                                v = *(s64 *)&args[-OSPF_LL_WORDS];
                            } else {
                                args++;
                                v = (u32)args[-1];
                            }
                            flags &= ~(OSPF_FLAG_SPACE | OSPF_FLAG_PLUS);
                            if (flags & OSPF_FLAG_ALT) {
                                if (pf[1] == OSPF_RADIX_HEX) {
                                    if (v != 0) {
                                        prefixbuf[1] = zch;
                                        nprefix = two;
                                        prefixbuf[0] = pf[2] + ('x' - ('a' - 10)); // pf[2] is 'a' - 10 or 'A' - 10: this makes 'x' or 'X'
                                    }
                                } else if (pf[1] == OSPF_RADIX_OCT) {
                                    prefixbuf[0] = zch;
                                    nprefix = one;
                                }
                            }
                        } else {
                            if (flags & OSPF_FLAG_CHAR) {
                                args++;
                                /* Kept (#821 r76): genuine SDK varargs reads, each slot at its
                                   declared width (here and below). */
                                v = *(s8 *)&args[-1];
                            } else if (flags & OSPF_FLAG_SHORT) {
                                args++;
                                v = *(short *)&args[-1];
                            } else if (flags & OSPF_FLAG_LONGLONG) {
                                args += OSPF_LL_WORDS;
                                v = *(s64 *)&args[-OSPF_LL_WORDS];
                            } else {
                                args++;
                                v = args[-1];
                            }
                            if ((((s64)zero << 32 | (u32)(v >> 32)) & 0x80000000) != 0) { // bit 31 of the high word: the sign of the 64-bit value
                                prefixbuf[0] = minus;
                                v = ~v + 1;
                                nprefix = one;
                            } else if (v != 0 || prec != 0) {
                                if (flags & OSPF_FLAG_PLUS) {
                                    prefixbuf[0] = plus;
                                    nprefix = one;
                                } else if (flags & 1) {
                                    prefixbuf[0] = spc;
                                    nprefix = one;
                                }
                            }
                        }
                        cnt = zero;
                        if (v != 0) {
                            do {
                                int digit = (v % (u64)pf[1]);
                                int dch;
                                v = v / (u64)pf[1];
                                if (digit < OSPF_RADIX_DEC)
                                    dch = digit + '0';
                                else
                                    dch = digit + pf[2];
                                numbuf[cnt] = dch;
                                cnt++;
                            } while (v != 0);
                        }
                        if (nprefix > 0) {
                            if (prefixbuf[0] == '0') {
                                numbuf[cnt] = zch;
                                nprefix = zero;
                                cnt++;
                            }
                        }
                        zeros = prec - cnt;
                        if (flags & OSPF_FLAG_ZERO) {
                            int t = pf[0] - cnt - nprefix;
                            if (zeros < t)
                                zeros = t;
                        }
                        if (zeros > 0)
                            pf[0] -= zeros;
                        pf[0] -= nprefix + cnt;
                        lj = flags & OSPF_FLAG_LEFT;
                        if (!lj)
                            string_fill_char(&str, spc, pf[0]);
                        if (nprefix > 0) {
                            char *p = prefixbuf + nprefix;
                            do {
                                s8 pch = *--p;
                                nprefix--;
                                string_put_char(&str, pch);
                            } while (nprefix > 0);
                        }
                        string_fill_char(&str, zch, zeros);
                        if (cnt > 0) {
                            char *p2 = numbuf + cnt;
                            do {
                                s8 dch2 = *--p2;
                                cnt--;
                                string_put_char(&str, dch2);
                            } while (cnt > 0);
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
    if (str.spaceLeft != 0) {
        *str.stringEnd = 0;
    } else if (nsave != 0) {
        *((str.stringStart + nsave) - 1) = 0;
    }
    return str.stringEnd - str.stringStart;
}
