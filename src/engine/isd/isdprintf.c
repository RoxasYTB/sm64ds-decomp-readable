/* IS-NITRO debug printf: the formatter core, its soft-double helpers, and
 * the small integer/string output helpers. Isd_AssertPrintf in cstd3.cpp is the
 * variadic entry point; isdconsole.c provides the byte sink callback. The
 * defer_codegen pragma is load-bearing: it makes the opt_common_subs brackets
 * positional and emits the functions in this source order. */
#include "types.h"

#define ISD_RADIX_BIN 2
#define ISD_RADIX_OCT 8
#define ISD_RADIX_DEC 10
#define ISD_RADIX_HEX 16
#define ISD_LETTER_OFFSET_LOWER 39 /* 'a' - '0' - 10: digit value 10 and up prints as a letter */
#define ISD_LETTER_OFFSET_UPPER 7  /* 'A' - '0' - 10 */
#define ISD_NIBBLE_MASK       0xf
#define ISD_HALFWORD_MASK     0xffff
#define ISD_PREFIX_0X_LEN     2   /* "0x", "0X" and "0b" */
#define ISD_DOUBLE_ARG_WORDS  2   /* a double argument takes two argument words */
#define ISD_EXP_MARK_LEN      2   /* the "e" and the sign of an exponent */
#define ISD_EXP_DIGITS        3   /* an exponent is always printed with three digits */
#define ISD_DEFAULT_PREC      6   /* the precision of %e %f %g without one */
#define ISD_GENERAL_MIN_EXP   4   /* %g switches to the e style below 10^-this */
#define ISD_DOUBLE_FIVE       0x4014000000000000ULL /* 5.0: the rounding addend, divided by 10 once per digit kept */
#define ISD_DOUBLE_MANT_TOP_IMPLICIT 0x10 /* the implicit 1, set in the mantissa's top byte before the lower bytes are shifted in */
#define ISD_DOUBLE_BYTE_MANT_NEXT 5 /* the mantissa byte below ISD_DOUBLE_BYTE_MANT_HI */
#define ISD_X10_EXP_SHIFT     3   /* 10 = 2^3 * 1.25: the exponent change of a multiplication or division by 10 */
#define ISD_DIV10_DIVISOR     5   /* the mantissa long division by 10 divides by 5, the factor of 2 is in the exponent */
#define ISD_RECIP10_HI        0x1999 /* the halves of 0x19999999, 2^32 / 10 */
#define ISD_RECIP10_LO        0x9999
#define ISD_PAD_CHUNK         16  /* bytes of sIsdPadSpaces written per call */


/* The format parser's per-character state (the action table's value is the state it enters) */
#define ISD_FMT_STATE_TEXT       0 /* plain text, until a '%' */
#define ISD_FMT_STATE_START      1 /* just after '%' */
#define ISD_FMT_STATE_FLAGS      2 /* '+', '-', ' ', '#', '0' */
#define ISD_FMT_STATE_WIDTH      3 /* width digits */
#define ISD_FMT_STATE_PREC_DOT   4 /* the '.' */
#define ISD_FMT_STATE_PREC       5 /* precision digits */
#define ISD_FMT_STATE_LENGTH     6 /* a length modifier */
#define ISD_FMT_STATE_CONVERSION 7 /* the conversion character */
#define ISD_FMT_ACT_LITERAL      1 /* copy the character out */
/* conversions (conv) */
#define ISD_CONV_STRING  0
#define ISD_CONV_CHAR    1
#define ISD_CONV_INT     2 /* %d, %i */
#define ISD_CONV_UINT    3
#define ISD_CONV_BIN     4
#define ISD_CONV_OCT     5
#define ISD_CONV_HEX     6
#define ISD_CONV_HEX_UP  7
#define ISD_CONV_EXP     8 /* %e */
#define ISD_CONV_EXP_UP  9 /* %E */
#define ISD_CONV_FIXED   10 /* %f */
#define ISD_CONV_GENERAL 11 /* %g */
#define ISD_CONV_GENERAL_UP 12 /* %G */
/* flags */
#define ISD_FLAG_LEFT     0x1    /* '-' */
#define ISD_FLAG_PLUS     0x2    /* '+' */
#define ISD_FLAG_ZERO     0x4    /* '0' */
#define ISD_FLAG_SPACE    0x8    /* ' ' */
#define ISD_FLAG_ALT      0x10   /* '#' */
#define ISD_FLAG_SIGNED   0x1000 /* a %d value (set, never read back) */
#define ISD_FLAG_MAGNITUDE 0x2000 /* the value printed is a magnitude: u, b, o, x, X and floats (set, never read back) */
#define ISD_FLAG_NEGATIVE 0x4000 /* print a '-' */
#define ISD_FMT_BUF_SIZE  64     /* the output chunk and the number scratch buffer */
#define ISD_FMT_BUF_END   63     /* numbers are written backwards from buf + this */
#define ISD_FMT_MAX_WIDTH 60
#define ISD_FMT_MAX_PREC  58
#define ISD_CHAR_MASK     0xff   /* the byte of a halfword at an even address */
#define ISD_CHAR_HI_MASK  0xff00 /* the byte at an odd address is the high half of the halfword before it */
/* IEEE 754 double, as the soft-double helpers take it apart */
#define ISD_DOUBLE_EXP_BIAS      0x3ff
#define ISD_DOUBLE_MANT_BITS     52
#define ISD_DOUBLE_PRECISION     53 /* the mantissa bits with the implicit 1 */
#define ISD_DOUBLE_IMPLICIT_BIT  0x0010000000000000ULL
#define ISD_DOUBLE_MANT_MASK     0x000fffffffffffffULL
#define ISD_DOUBLE_BYTE_MANT_HI  6 /* little-endian byte: exponent low nibble | mantissa top nibble */
#define ISD_DOUBLE_BYTE_SIGN_EXP 7 /* sign | exponent high 7 bits */
#define ISD_DOUBLE_SIGN_BIT      0x80

/* Load-bearing: deleting this changes the formatter and six helper bodies. */
#pragma optimize_for_size on
#pragma defer_codegen off

#define READ8(a) ((((int)(a)) & 1) ? (((*(u16 *)((a) - 1)) & 0xff00) >> 8) : ((*(u16 *)(a)) & 0xff))
#define READ8u(a) ((((int)(a)) & ((unsigned int)1)) ? (((*(u16 *)((a) - 1)) & 0xff00) >> 8) : ((*(u16 *)(a)) & 0xff))
#define WRITE8(a, v) \
    if (((int)(a)) & 1) \
        *(u16 *)((a) - 1) = (*(u16 *)((a) - 1) & 0xff) | (((v) & 0xff) << 8); \
    else \
        *(u16 *)(a) = (*(u16 *)(a) & 0xff00) | ((v) & 0xff)

typedef void (*WriteFn)(void *self, const char *buf, int len);
struct Stream {
    char pad[0x10];
    WriteFn fn;
};
struct Ieee754DoubleBytes {
    u8 fractionLow[6];
    u8 exponentLowAndFractionHigh;
    u8 signAndExponent;
};

static inline int ReadByteExp(const void *a) {
    int p = (int)a;
    if (p & 1)
        return (*(unsigned short *)(p - 1) & ISD_CHAR_HI_MASK) >> 8;
    else
        return *(unsigned short *)p & ISD_CHAR_MASK;
}
static inline int ReadByteStr(const void *a) {
    unsigned p = (unsigned)a;
    if (p & 1)
        return (*(unsigned short *)(p - 1) & ISD_CHAR_HI_MASK) >> 8;
    return *(unsigned short *)p & ISD_CHAR_MASK;
}
static inline char *pad(char *a, int b) {
    return a + b;
}
static inline int imin(int a, int b) {
    if (a <= b)
        return a;
    return b;
}
static inline u64 shr_n_mult10(u64 x, int n, int *pj) {
    for (*pj = 0; *pj < n; (*pj)++)
        x >>= 1;
    return x;
}
static inline u64 shr_n_add(u64 x, int n, int *pj) {
    int lim;
    int k;
    lim = n;
    for (k = 0; k < lim; k++)
        x >>= 1;
    *pj = k;
    return x;
}

/* Action for each parser state and class, then the class of each byte. */
u16 sIsdFormatActionTable[8][9] = {
    0, 2, 3, 1, 4, 0, 2, 6, 7, 0, 2, 3, 0, 4, 0, 2, 6, 7, 0, 3, 3, 0, 4, 0,
    0, 6, 7, 0, 5, 5, 0, 0, 0, 0, 6, 7, 0, 5, 5, 0, 0, 0, 0, 6, 7, 0, 0, 0,
    0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
};
u16 sIsdFormatCharClassTable[0x100] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    6, 0, 0, 6, 0, 3, 0, 0, 0, 0, 5, 6, 0, 6, 4, 0, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 8, 8, 8, 0, 8, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 8, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 8, 8, 8, 8, 8, 8, 7, 8, 0, 0, 7, 0, 0, 8, 0, 0, 0, 8, 0, 8, 0, 0, 8, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
};
extern const char sIsdPadSpaces[20];
extern const char sIsdNullString[12];

void ISDi_VFormat(struct Stream *ctx, const char *fmt, int **ap);
/* Extract the leading decimal digit from a positive soft-double. */
int ISDi_SoftDoubleLeadingDigit(u64 d);
/* Divide a soft-double by ten; mode 0 is the comparison form. */
u64 ISDi_SoftDoubleDiv10(u64 d, int mode);
u64 ISDi_SoftDoubleMul10(u64 d);
/* Add two non-negative soft-doubles. */
u64 ISDi_SoftDoubleAdd(u64 a, u64 b);
/* Read the biased exponent from a soft-double bit pattern. */
int ISDi_SoftDoubleExponent(u64 x);
/* Read the sign bit from a soft-double bit pattern. */
int ISDi_SoftDoubleSign(u64 x);
/* Divide by the small radixes used by the formatter. */
unsigned int ISDi_DivideByRadix(unsigned int x, unsigned int base);
/* Write field-padding spaces through the output callback. */
void ISDi_WritePadding(struct Stream *s, unsigned int n);
/* strlen for the formatter's byte-oriented string accesses. */
int ISDi_StrLen(const char *s);

/* Format one variadic debug message in 64-byte chunks. */
/* Load-bearing: this body's retail instruction selection leaves common subexpressions in place. */
#pragma opt_common_subs off
void ISDi_VFormat(struct Stream *ctx, const char *fmt, int **ap) {
    int conv;
    int isg;
    int npfx;
    int radix;
    int letteroff;
    int nbuf;
    int width;
    u64 v;
    int epos;
    int fwidth;
    int nfrac;
    int sch;
    int fi;
    int i;
    int ch;
    int ech;
    u64 v2;
    int k;
    int nz;
    int strip;
    int pfx0;
    int pfx1;
    int lim;
    u32 e8;
    int j;
    int state;
    int flags;
    int prec;
    int c;
    char *fp;
    char *p;
    char *b;
    int ndig;
    int exp;
    int len;
    int act;
    u32 cls;
    int *ip;
    u64 r;
    int cc;
    u64 d;
    char buf[ISD_FMT_BUF_SIZE];
    char frac[ISD_FMT_BUF_SIZE];

    conv = ISD_CONV_INT;
    flags = 0;
    letteroff = 0;
    width = -1;
    prec = -1;
    state = 0;
    nbuf = 0;

    for (;;) {
        c = READ8(fmt);
        if (c == 0)
            break;
        fmt++;
        if (state == 0) {
            if (c == '%') {
                if (nbuf != 0) {
                    ctx->fn(ctx, buf, nbuf);
                    nbuf = 0;
                }
                flags = 0;
                state = 1;
                width = 0;
                prec = -1;
            } else {
                p = buf + nbuf;
                WRITE8(p, c);
                nbuf++;
                if (nbuf == ISD_FMT_BUF_SIZE) {
                    ctx->fn(ctx, buf, nbuf);
                    nbuf = 0;
                }
            }
            continue;
        }

        cls = sIsdFormatCharClassTable[c] & ISD_CHAR_MASK;
        act = sIsdFormatActionTable[state - 1][cls] & ISD_CHAR_MASK;
        switch (act) {
        case 0:
            break;
        case 1:
            p = buf + nbuf;
            WRITE8(p, c);
            nbuf++;
            if (nbuf == ISD_FMT_BUF_SIZE) {
                ctx->fn(ctx, buf, nbuf);
                nbuf = 0;
            }
            state = 0;
            break;
        case ISD_FMT_STATE_FLAGS:
            state = ISD_FMT_STATE_FLAGS;
            switch (c) {
            case '+':
                flags |= ISD_FLAG_PLUS;
                break;
            case '-':
                flags |= 1;
                break;
            case ' ':
                flags |= ISD_FLAG_SPACE;
                break;
            case '#':
                flags |= ISD_FLAG_ALT;
                break;
            case '0':
                flags |= ISD_FLAG_ZERO;
                break;
            }
            break;
        case ISD_FMT_STATE_WIDTH:
            state = ISD_FMT_STATE_WIDTH;
            if (width == -1)
                width = c - '0';
            else
                width = width * ISD_RADIX_DEC + (c - '0');
            break;
        case ISD_FMT_STATE_PREC_DOT:
            state = ISD_FMT_STATE_PREC_DOT;
            break;
        case ISD_FMT_STATE_PREC:
            state = ISD_FMT_STATE_PREC;
            if (prec == -1)
                prec = c - '0';
            else
                prec = prec * ISD_RADIX_DEC + (c - '0');
            break;
        case ISD_FMT_STATE_LENGTH:
            state = ISD_FMT_STATE_LENGTH;
            break;
        case ISD_FMT_STATE_CONVERSION:
            state = ISD_FMT_STATE_CONVERSION;
            switch (c) {
            case 'b':
                conv = ISD_CONV_BIN;
                break;
            case 'c':
                conv = 1;
                break;
            case 's':
                conv = 0;
                break;
            case 'd':
            case 'i':
                conv = ISD_CONV_INT;
                break;
            case 'u':
                conv = ISD_CONV_UINT;
                break;
            case 'o':
                conv = ISD_CONV_OCT;
                break;
            case 'x':
                conv = ISD_CONV_HEX;
                break;
            case 'X':
                conv = ISD_CONV_HEX_UP;
                break;
            case 'f':
                conv = ISD_CONV_FIXED;
                break;
            case 'e':
                conv = ISD_CONV_EXP;
                break;
            case 'E':
                conv = ISD_CONV_EXP_UP;
                break;
            case 'g':
                conv = ISD_CONV_GENERAL;
                break;
            case 'G':
                conv = ISD_CONV_GENERAL_UP;
                break;
            }
            break;
        }

        if (state != ISD_FMT_STATE_CONVERSION)
            continue;

        switch (conv) {
        case 1:
            *ap += 1;
            cc = (*ap)[-1];
            ctx->fn(ctx, (char *)&cc, 1);
            break;
        case 0: {
            const char *s;
            int len;
            int left;
            *ap += 1;
            s = (char *)(*ap)[-1];
            if (s == 0)
                s = sIsdNullString;
            len = ISDi_StrLen(s);
            left = flags & 1;
            if (!left) {
                if (len < width)
                    ISDi_WritePadding(ctx, width - len);
            }
            ctx->fn(ctx, s, len);
            if (left) {
                if (len < width)
                    ISDi_WritePadding(ctx, width - len);
            }
            break;
        }
            {
                int w;
                char *p;
                unsigned int q;
                unsigned int dig;
                int n;
                int len;
            case ISD_CONV_INT:
                *ap += 1;
                n = (*ap)[-1];
                if (n < 0) {
                    flags |= ISD_FLAG_NEGATIVE;
                    n = -n;
                }
                flags |= ISD_FLAG_SIGNED;
                radix = ISD_RADIX_DEC;
                goto number;
            case ISD_CONV_UINT:
                *ap += 1;
                n = (*ap)[-1];
                flags |= ISD_FLAG_MAGNITUDE;
                radix = ISD_RADIX_DEC;
                goto number;
            case ISD_CONV_BIN:
                *ap += 1;
                n = (*ap)[-1];
                flags |= ISD_FLAG_MAGNITUDE;
                radix = ISD_RADIX_BIN;
                goto number;
            case ISD_CONV_OCT:
                *ap += 1;
                n = (*ap)[-1];
                flags |= ISD_FLAG_MAGNITUDE;
                radix = ISD_RADIX_OCT;
                goto number;
            case ISD_CONV_HEX:
                *ap += 1;
                n = (*ap)[-1];
                flags |= ISD_FLAG_MAGNITUDE;
                letteroff = ISD_LETTER_OFFSET_LOWER;
                radix = ISD_RADIX_HEX;
                goto number;
            case ISD_CONV_HEX_UP:
                *ap += 1;
                n = (*ap)[-1];
                flags |= ISD_FLAG_MAGNITUDE;
                radix = ISD_RADIX_HEX;
                letteroff = ISD_LETTER_OFFSET_UPPER;
            number:
                w = width;
                if (width > ISD_FMT_MAX_WIDTH)
                    w = ISD_FMT_MAX_WIDTH;
                p = buf + ISD_FMT_BUF_END;
                if (prec == -1)
                    prec = 1;
                else if (prec > ISD_FMT_MAX_PREC)
                    prec = ISD_FMT_MAX_PREC;
                while (prec-- > 0 || n != 0) {
                    q = ISDi_DivideByRadix(n, radix);
                    dig = n - q * radix + '0';
                    if (dig > '9')
                        dig += letteroff;
                    n = q;
                    WRITE8(p, dig);
                    p--;
                }
                npfx = 0;
                if (radix != ISD_RADIX_DEC) {
                    if (flags & ISD_FLAG_ALT) {
                        if (conv == ISD_CONV_HEX) {
                            pfx0 = '0';
                            pfx1 = 'x';
                            npfx = ISD_PREFIX_0X_LEN;
                        } else if (conv == ISD_CONV_HEX_UP) {
                            pfx0 = '0';
                            pfx1 = 'X';
                            npfx = ISD_PREFIX_0X_LEN;
                        } else if (conv == ISD_CONV_OCT) {
                            pfx0 = '0';
                            npfx = 1;
                        } else if (conv == ISD_CONV_BIN) {
                            pfx0 = '0';
                            pfx1 = 'b';
                            npfx = ISD_PREFIX_0X_LEN;
                        }
                    }
                } else {
                    if (flags & ISD_FLAG_NEGATIVE) {
                        pfx0 = '-';
                        npfx = 1;
                    } else if (flags & ISD_FLAG_PLUS) {
                        pfx0 = '+';
                        npfx = 1;
                    } else if (flags & ISD_FLAG_SPACE) {
                        pfx0 = ' ';
                        npfx = 1;
                    }
                }
                w -= (buf + ISD_FMT_BUF_END - p) - npfx;
                if (w > 0 && (flags & ISD_FLAG_ZERO)) {
                    i = 0;
                    if (w > 0) {
                        for (; i < w; i++) {
                            WRITE8(p, '0');
                            p--;
                        }
                    }
                }
                if (npfx != 0) {
                    if (npfx == ISD_PREFIX_0X_LEN) {
                        WRITE8(p, pfx1);
                        p--;
                    }
                    WRITE8(p, pfx0);
                    p--;
                }
                len = buf + ISD_FMT_BUF_END - p;
                if (w > 0 && !(flags & (ISD_FLAG_LEFT | ISD_FLAG_ZERO)))
                    ISDi_WritePadding(ctx, w);
                ctx->fn(ctx, p + 1, len);
                if (w > 0 && (flags & ISD_FLAG_LEFT))
                    ISDi_WritePadding(ctx, w);
                break;
            }
        case ISD_CONV_EXP:
        case ISD_CONV_EXP_UP:
        case ISD_CONV_FIXED:
        case ISD_CONV_GENERAL:
        case ISD_CONV_GENERAL_UP:
            *ap += ISD_DOUBLE_ARG_WORDS;
            fp = buf + ISD_FMT_BUF_END;
            ip = *ap;
            c = ip[-ISD_DOUBLE_ARG_WORDS];
            fwidth = width;
            ((u32 *)&d)[1] = ip[-1];
            ndig = 0;
            ((u32 *)&d)[0] = c;
            sch = 0;
            nz = 0;
            strip = 1;
            flags |= ISD_FLAG_MAGNITUDE;
            /* Record a negative sign, then clear it in the magnitude. */
            b = (char *)&((struct Ieee754DoubleBytes *)&d)->signAndExponent;
            if (READ8(b) & ISD_DOUBLE_SIGN_BIT) {
                flags |= ISD_FLAG_NEGATIVE;
                b = (char *)&((struct Ieee754DoubleBytes *)&d)->signAndExponent;
                ch = READ8(b) & (ISD_DOUBLE_SIGN_BIT - 1);
                b = (char *)&((struct Ieee754DoubleBytes *)&d)->signAndExponent;
                if (((int)b) & 1)
                    *(u16 *)(b - 1) = (*(u16 *)(b - 1) & ISD_CHAR_MASK) | (ch << 8);
                else
                    *(u16 *)b = (*(u16 *)b & ISD_CHAR_HI_MASK) | ch;
            }
            v = d;
            if (width > ISD_FMT_MAX_WIDTH)
                fwidth = ISD_FMT_MAX_WIDTH;
            if (ISDi_SoftDoubleExponent(v) < ISD_DOUBLE_EXP_BIAS) {
                exp = 0;
                while (ISDi_SoftDoubleExponent(v) < ISD_DOUBLE_EXP_BIAS) {
                    v = ISDi_SoftDoubleMul10(v);
                    exp--;
                }
            } else if (ISDi_SoftDoubleExponent(ISDi_SoftDoubleDiv10(v, 0)) >= ISD_DOUBLE_EXP_BIAS) {
                exp = 0;
                while (ISDi_SoftDoubleExponent(ISDi_SoftDoubleDiv10(v, 0)) >= ISD_DOUBLE_EXP_BIAS) {
                    v = ISDi_SoftDoubleDiv10(v, 1);
                    exp++;
                }
            } else {
                exp = 0;
            }
            if (conv == ISD_CONV_FIXED) {
                if (exp > ISD_FMT_MAX_PREC - prec)
                    conv = ISD_CONV_EXP;
            }
            cls = conv - ISD_CONV_GENERAL;
            if (cls <= 1)
                isg = 1;
            else
                isg = 0;
            if (prec == -1)
                prec = ISD_DEFAULT_PREC;
            if (prec > ISD_FMT_MAX_PREC)
                prec = ISD_FMT_MAX_PREC;
            if (cls <= 1) {
                if (exp < -ISD_GENERAL_MIN_EXP || exp >= prec) {
                    conv = (conv == ISD_CONV_GENERAL) ? ISD_CONV_EXP : ISD_CONV_EXP_UP;
                } else {
                    conv = ISD_CONV_FIXED;
                }
            }
            nfrac = prec;
            if (isg == 1) {
                if (prec == 0)
                    nfrac = 1;
                nfrac -= (conv == ISD_CONV_FIXED) ? exp + 1 : 1;
            }
            e8 = conv - ISD_CONV_EXP;
            if (e8 <= 1)
                d = v;
            r = ISD_DOUBLE_FIVE;
            for (fi = 0; fi <= nfrac; fi++)
                r = ISDi_SoftDoubleDiv10(r, 1);
            d = ISDi_SoftDoubleAdd(d, r);
            if (e8 <= 1) {
                if (isg == 0 || exp != 0) {
                    if (exp >= 0) {
                        epos = 1;
                    } else {
                        exp *= -1;
                        epos = 0;
                    }
                    for (j = 0; j < ISD_EXP_DIGITS; j++) {
                        ech = exp - ISDi_DivideByRadix(exp, ISD_RADIX_DEC) * ISD_RADIX_DEC + '0';
                        exp = ISDi_DivideByRadix(exp, ISD_RADIX_DEC);
                        WRITE8(fp, ech);
                        fp--;
                        ndig++;
                    }
                    ch = epos ? '+' : '-';
                    WRITE8(fp, ch);
                    b = fp - 1;
                    ch = (conv == ISD_CONV_EXP) ? 'e' : 'E';
                    WRITE8(b, ch);
                    fp -= ISD_EXP_MARK_LEN;
                    ndig += ISD_EXP_MARK_LEN;
                }
            }
            v2 = d;
            k = 0;
            while (nfrac > 0) {
                v2 = ISDi_SoftDoubleMul10(v2);
                ch = (u8)(ISDi_SoftDoubleLeadingDigit(v2) + '0');
                b = frac + k;
                WRITE8(b, ch);
                if (READ8(b) < '0') {
                    WRITE8(b, '0');
                }
                k++;
                nfrac--;
            }
            while (k > 0) {
                k--;
                if (isg == 1 && strip != 0) {
                    b = frac + k;
                    if (READ8(b) == '0')
                        continue;
                }
                strip = 0;
                b = frac + k;
                ch = READ8(b);
                WRITE8(fp, ch);
                fp--;
                ndig++;
            }
            if (strip == 0 || (flags & ISD_FLAG_ALT)) {
                WRITE8(fp, '.');
                fp--;
                ndig++;
            }
            lim = ISD_FMT_MAX_PREC - prec;
            while (exp > lim) {
                nz++;
                d = ISDi_SoftDoubleDiv10(d, 1);
                exp--;
            }
            ch = (u8)(ISDi_SoftDoubleLeadingDigit(d) + '0');
            if (ch < '0')
                ch = '0';
            d = ISDi_SoftDoubleDiv10(d, 0);
            c = (u8)ch;
            WRITE8(fp, c);
            fp--;
            ndig++;
            while (ISDi_SoftDoubleExponent(d) >= ISD_DOUBLE_EXP_BIAS) {
                ch = (u8)(ISDi_SoftDoubleLeadingDigit(d) + '0');
                if (ch < '0')
                    ch = '0';
                d = ISDi_SoftDoubleDiv10(d, 0);
                c = (u8)ch;
                WRITE8(fp, c);
                fp--;
                ndig++;
            }
            npfx = 0;
            if (flags & ISD_FLAG_NEGATIVE) {
                sch = '-';
                npfx = 1;
                ndig++;
            } else if (flags & ISD_FLAG_PLUS) {
                sch = '+';
                npfx = 1;
                ndig++;
            } else if (flags & ISD_FLAG_SPACE) {
                sch = ' ';
                npfx = 1;
                ndig++;
            }
            fwidth -= ndig;
            if (fwidth > 0 && (flags & ISD_FLAG_ZERO)) {
                i = 0;
                if (fwidth > 0) {
                    for (; i < fwidth; i++) {
                        WRITE8(fp, '0');
                        fp--;
                    }
                }
            }
            if (npfx != 0) {
                WRITE8(fp, sch);
                fp--;
            }
            len = buf + ISD_FMT_BUF_END - fp;
            if (fwidth > 0 && !(flags & (ISD_FLAG_LEFT | ISD_FLAG_ZERO)))
                ISDi_WritePadding(ctx, fwidth);
            while (len > 0) {
                fp++;
                if (READ8(fp) == '.') {
                    while (nz > 0) {
                        ctx->fn(ctx, sIsdNullString + 8, 1); // sIsdNullString + 8: eight "0" characters, written for the zeros of a fixed-point number
                        nz--;
                    }
                }
                ctx->fn(ctx, fp, 1);
                len--;
            }
            if (fwidth > 0 && (flags & ISD_FLAG_LEFT))
                ISDi_WritePadding(ctx, fwidth);
            break;
        }
        state = 0;
    }
    if (nbuf != 0)
        ctx->fn(ctx, buf, nbuf);
}
/* Load-bearing: restoring the default here keeps ISDi_SoftDoubleDiv10's retail body. */
#pragma opt_common_subs on

int ISDi_SoftDoubleLeadingDigit(u64 d) {
    unsigned digit;
    int max;
    int j;
    u64 mant;
    int idx;
    int i;
    u64 t;
    int exp;
    char *p;
    int count;
    char *q;

    exp = ISDi_SoftDoubleExponent(d);
    mant = 0;
    q = (char *)(&d);
    q = pad(q, ISD_DOUBLE_BYTE_MANT_HI);
    mant |= ISD_DOUBLE_MANT_TOP_IMPLICIT;
    mant |= READ8(q) & ((i = ISD_DOUBLE_BYTE_MANT_NEXT), ISD_NIBBLE_MASK);
    for (; i >= 0; i--) {
        p = pad((char *)(&d), i);
        mant <<= 8;
        mant |= READ8(p);
    }

    idx = exp - (ISD_DOUBLE_EXP_BIAS - 1);
    max = ISD_DOUBLE_PRECISION;
    digit = 0;
    for (i = 0; i < imin(idx, max); i++) {
        digit <<= 1;
        t = mant;
        count = ISD_DOUBLE_MANT_BITS - i;
        for (j = 0; j < count; j++)
            t >>= 1;
        if ((t & 1) != 0)
            digit++;
        if (digit >= (unsigned)ISD_RADIX_DEC)
            digit -= (unsigned)ISD_RADIX_DEC;
    }
    return digit;
}

u64 ISDi_SoftDoubleDiv10(u64 d, int mode) {
    int sign;
    int exp;
    u64 m;
    int i;
    char *q;
    char *p;
    u64 acc;
    int c35;
    int lim;
    u64 out;
    unsigned exp2;
    int cnt;
    int fpflag;
    u64 mm;
    int k;
    u64 t;
    int n;
    int j;
    u64 s;
    int b;

    sign = ISDi_SoftDoubleSign(d);
    exp = ISDi_SoftDoubleExponent(d);
    m = 0;
    q = (char *)(&d);
    q = pad(q, ISD_DOUBLE_BYTE_MANT_HI);
    m |= ISD_DOUBLE_MANT_TOP_IMPLICIT;
    m |= READ8(q) & ((i = ISD_DOUBLE_BYTE_MANT_NEXT), ISD_NIBBLE_MASK);
    for (; i >= 0; i--) {
        p = pad((char *)(&d), i);
        m <<= 8;
        m |= READ8(p);
    }

    exp2 = exp - (ISD_DOUBLE_EXP_BIAS - 2); // unbiased exponent less one more bit: the quotient is built from the mantissa shifted by one
    if (exp >= ISD_X10_EXP_SHIFT)
        exp -= ISD_X10_EXP_SHIFT;
    else
        exp = 0;
    c35 = ISD_DOUBLE_PRECISION;
    m |= ISD_DOUBLE_IMPLICIT_BIT;
    acc = 0;
    cnt = 0;
    i = 0;
    if (mode == 0)
        fpflag = 1;
    else
        fpflag = 0;

    while (i < (((int)exp2 <= ISD_DOUBLE_PRECISION && fpflag) ? (int)exp2 : c35)) {
        acc <<= 1;
        n++;
        n--;
        cnt <<= 1;
        t = m;
        for (k = 0, lim = ISD_DOUBLE_MANT_BITS - i; k < lim; k++)
            t >>= 1;
        if ((t & 1) != 0)
            cnt += 1;
        if ((unsigned)cnt >= (unsigned)ISD_DIV10_DIVISOR) {
            acc += 1;
            cnt -= ISD_DIV10_DIVISOR;
        }
        i++;
    }
    if (cnt != 0)
        acc += 1;

    n = ISD_DOUBLE_PRECISION - i;
    for (k = 0; k < n; k++)
        acc <<= 1;

    if ((int)exp2 >= ISD_X10_EXP_SHIFT)
        exp2 -= ISD_X10_EXP_SHIFT;
    else
        exp2 = 0;

    m -= acc;

    if (mode == 0) {
        n = ISD_DOUBLE_PRECISION - (int)exp2;
        for (k = 0; k < n; k++)
            m >>= 1;
        for (k = 0; k < n; k++)
            m <<= 1;
    }

    while (((m >> 52) & 1) == 0 && m != 0) {
        exp -= 1;
        m <<= 1;
    }

    mm = m & ISD_DOUBLE_MANT_MASK;
    if (mm == 0) {
        if (exp < ISD_DOUBLE_EXP_BIAS) {
            if (mode == 0) {
                sign = 0;
                exp = 0;
            }
        }
    }

    out = 0;

    q = pad((char *)(&out), ISD_DOUBLE_BYTE_SIGN_EXP);
    b = READ8(q) | (sign << 7);
    q = pad((char *)(&out), ISD_DOUBLE_BYTE_SIGN_EXP);
    WRITE8(q, b);

    q = pad((char *)(&out), ISD_DOUBLE_BYTE_SIGN_EXP);
    b = READ8(q) | (exp >> 4);
    q = pad((char *)(&out), ISD_DOUBLE_BYTE_SIGN_EXP);
    WRITE8(q, b);

    q = pad((char *)(&out), ISD_DOUBLE_BYTE_MANT_HI);
    b = READ8(q) | ((exp & ISD_NIBBLE_MASK) << 4);
    q = pad((char *)(&out), ISD_DOUBLE_BYTE_MANT_HI);
    WRITE8(q, b);

    for (i = ISD_DOUBLE_BYTE_MANT_HI; i >= 0; i--) {
        m = mm;
        c35 = i << 3;
        for (k = 0; k < c35; k++)
            m >>= 1;
        p = pad((char *)(&out), i);
        b = READ8u(p) | ((int)m & ISD_CHAR_MASK);
        p = pad((char *)(&out), i);
        WRITE8(p, b);
    }
    return out;
}

/* Multiply a soft-double by ten. */
/* Load-bearing: this body's retail instruction selection leaves common subexpressions in place; later bodies are unaffected. */
#pragma opt_common_subs off
u64 ISDi_SoftDoubleMul10(u64 d) {
    int sign;
    int exp;
    int i;
    int j;
    int b;
    u64 t;
    u64 mant;
    u64 out;
    char *q;
    char *p;

    sign = ISDi_SoftDoubleSign(d);
    exp = ISDi_SoftDoubleExponent(d);
    {
        u64 *pm = &mant;
        *pm = 0;
    }
    q = (char *)&d;
    q = pad(q, ISD_DOUBLE_BYTE_MANT_HI);
    mant |= ISD_DOUBLE_MANT_TOP_IMPLICIT;
    mant |= READ8(q) & ((i = ISD_DOUBLE_BYTE_MANT_NEXT), ISD_NIBBLE_MASK);
    for (; i >= 0; i--) {
        p = pad((char *)&d, i);
        mant <<= 8;
        mant |= READ8(p);
    }
    mant |= ISD_DOUBLE_IMPLICIT_BIT;
    t = mant >> 2;
    exp += ISD_X10_EXP_SHIFT;
    mant += t;
    while (((mant >> 53) & 1) != 0) {
        mant >>= 1;
        exp++;
    }
    out = 0;
    q = pad((char *)&out, ISD_DOUBLE_BYTE_SIGN_EXP);
    t = READ8(q) | (sign << 7);
    q = pad((char *)&out, ISD_DOUBLE_BYTE_SIGN_EXP);
    WRITE8(q, t);
    q = pad((char *)&out, ISD_DOUBLE_BYTE_SIGN_EXP);
    t = READ8(q) | (exp >> 4);
    q = pad((char *)&out, ISD_DOUBLE_BYTE_SIGN_EXP);
    WRITE8(q, t);
    q = pad((char *)&out, ISD_DOUBLE_BYTE_MANT_HI);
    b = READ8(q);
    b |= (exp & ISD_NIBBLE_MASK) << 4;
    q = pad((char *)&out, ISD_DOUBLE_BYTE_MANT_HI);
    WRITE8(q, b);
    mant &= ISD_DOUBLE_MANT_MASK;

    for (i = ISD_DOUBLE_BYTE_MANT_HI; i >= 0; i--) {
        t = shr_n_mult10(mant, i << 3, &j);
        q = pad((char *)&out, i);
        b = READ8(q) | (t & ISD_CHAR_MASK);
        WRITE8(q, b);
    }

    return out;
}

u64 ISDi_SoftDoubleAdd(u64 a, u64 b) {
    int tmp;
    int expb;
    int i;
    int j;
    u64 manta;
    u64 mantb;
    u64 out;
    u64 t;
    char *q;
    int bb;
    char *p;
    int exp;

    {
        tmp = ISDi_SoftDoubleExponent(a);
        manta = 0;
        exp = tmp;
    }
    expb = ISDi_SoftDoubleExponent(b);
    mantb = 0;
    q = (char *)(&a);
    q = pad(q, ISD_DOUBLE_BYTE_MANT_HI);
    manta |= ISD_DOUBLE_MANT_TOP_IMPLICIT;
    manta |= READ8(q) & ((i = ISD_DOUBLE_BYTE_MANT_NEXT), ISD_NIBBLE_MASK);
    do {
        p = pad((char *)(&a), i);
        manta <<= 8;
        manta |= READ8(p);
    } while (--i >= 0);
    q = (char *)(&b);
    q = pad(q, ISD_DOUBLE_BYTE_MANT_HI);
    mantb |= ISD_DOUBLE_MANT_TOP_IMPLICIT;
    mantb |= READ8(q) & ((i = ISD_DOUBLE_BYTE_MANT_NEXT), ISD_NIBBLE_MASK);
    do {
        p = pad((char *)(&b), i);
        mantb <<= 8;
        mantb |= READ8(p);
    } while (--i >= 0);
    if (exp == 0 && manta == 0)
        return b;
    if (expb == 0 && mantb == 0)
        return a;
    manta |= ISD_DOUBLE_IMPLICIT_BIT;
    mantb |= ISD_DOUBLE_IMPLICIT_BIT;
    i = 0;
    if (exp >= expb) {
        for (; i < exp - expb; i++)
            mantb >>= 1;
        /* Kept (#821 r63): the ROM reads mantb back through memory for the
           sum. `mantb = manta + mantb` and `mantb += manta` differ by 44
           words; only a pointer alias of mantb matches, and a const one is
           the same launder without the volatile. */
        {
            /* Kept (#821 r79): an inline get64(&mantb) read, an inline add64(manta, mantb), and
               get64 as the left operand are 90, 44 and 90 words off. */
            volatile u64 *pb = &mantb;
            mantb = manta + *pb;
        }
    } else {
        exp = expb - exp;
        for (; i < exp; i++)
            manta >>= 1;
        exp = expb;
        {
            volatile u64 *pb = &mantb;
            mantb = manta + *pb;
        }
    }
    while (((mantb >> 53) & 1) != 0) {
        mantb >>= 1;
        exp++;
    }
    out = 0;
    q = pad((char *)&out, ISD_DOUBLE_BYTE_SIGN_EXP);
    t = READ8(q) | (exp >> 4);
    q = pad((char *)&out, ISD_DOUBLE_BYTE_SIGN_EXP);
    WRITE8(q, t);
    q = pad((char *)&out, ISD_DOUBLE_BYTE_MANT_HI);
    bb = READ8(q);
    bb |= (exp & ISD_NIBBLE_MASK) << 4;
    q = pad((char *)&out, ISD_DOUBLE_BYTE_MANT_HI);
    WRITE8(q, bb);
    mantb &= ISD_DOUBLE_MANT_MASK;
    for (i = ISD_DOUBLE_BYTE_MANT_HI; i >= 0; i--) {
        t = shr_n_add(mantb, i << 3, &j);
        q = pad((char *)&out, i);
        bb = READ8u(q) | ((int)t & ISD_CHAR_MASK);
        WRITE8(q, bb);
    }
    return out;
}

int ISDi_SoftDoubleExponent(u64 x) {
    int hi, lo;

    hi = ReadByteExp((u8 *)&x + ISD_DOUBLE_BYTE_SIGN_EXP);
    lo = ReadByteExp((u8 *)&x + ISD_DOUBLE_BYTE_MANT_HI);

    return ((hi & ISD_DOUBLE_SIGN_BIT - 1) << 4) + (lo >> 4);
}

int ISDi_SoftDoubleSign(u64 x) {
    char *q = (char *)&x + ISD_DOUBLE_BYTE_SIGN_EXP;
    int hi;
    if ((int)q & 1)
        hi = (*(u16 *)(q - 1) & ISD_CHAR_HI_MASK) >> 8;
    else
        hi = *(u16 *)q & ISD_CHAR_MASK;
    return hi & ISD_DOUBLE_SIGN_BIT;
}

unsigned int ISDi_DivideByRadix(unsigned int x, unsigned int base) {
    unsigned int q, lo, hi;
    switch (base) {
    case ISD_RADIX_BIN:
        return x >> 1;
    case ISD_RADIX_OCT:
        return x >> 3;
    case ISD_RADIX_HEX:
        return x >> 4;
    case ISD_RADIX_DEC:
        lo = x & ISD_HALFWORD_MASK;
        hi = x >> 16;
        q = hi * ISD_RECIP10_HI + ((hi * ISD_RECIP10_LO + lo * ISD_RECIP10_HI) >> 16);
        if (x >= ISD_RADIX_DEC) {
            base = x - (ISD_RADIX_DEC - 1);
            x = ISD_RADIX_DEC;
            while (q * x < base) {
                q++;
            }
        }
        return q;
    }
    return 0;
}

void ISDi_WritePadding(struct Stream *self, unsigned int n) {
    while (n != 0) {
        int chunk = ISD_PAD_CHUNK;
        if (n < ISD_PAD_CHUNK)
            chunk = n;
        self->fn(self, sIsdPadSpaces, chunk);
        n -= chunk;
    }
}

int ISDi_StrLen(const char *s) {
    unsigned p = (unsigned)s;
    int count = 0;
    while (ReadByteStr((const void *)p) != 0) {
        count++;
        p++;
    }
    return count;
}

/* Sixteen spaces: ISDi_WritePadding writes them through the stream callback up
   to 16 bytes at a time to pad fields to width. */
const char sIsdPadSpaces[20] = "                ";

/* The printf %s fallback for a null argument, then the single-character
   zero string the float conversions pad with, at +8. */
const char sIsdNullString[12] = {
    '(', 'n', 'u', 'l', 'l', ')', 0, 0, '0', 0, 0, 0,
};
