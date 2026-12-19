#include "base_types.h"

#define ISD_RADIX_BIN 2
#define ISD_RADIX_OCT 8
#define ISD_RADIX_DEC 10
#define ISD_RADIX_HEX 16
#define ISD_LETTER_OFFSET_LOWER 39
#define ISD_LETTER_OFFSET_UPPER 7
#define ISD_NIBBLE_MASK       0xf
#define ISD_HALFWORD_MASK     0xffff
#define ISD_PREFIX_0X_LEN     2
#define ISD_DOUBLE_ARG_WORDS  2
#define ISD_EXP_MARK_LEN      2
#define ISD_EXP_DIGITS        3
#define ISD_DEFAULT_PREC      6
#define ISD_GENERAL_MIN_EXP   4
#define ISD_DOUBLE_FIVE       0x4014000000000000ULL
#define ISD_DOUBLE_MANT_TOP_IMPLICIT 0x10
#define ISD_DOUBLE_BYTE_MANT_NEXT 5
#define ISD_X10_EXP_SHIFT     3
#define ISD_DIV10_DIVISOR     5
#define ISD_RECIP10_HI        0x1999
#define ISD_RECIP10_LO        0x9999
#define ISD_PAD_CHUNK         16

#define ISD_FMT_STATE_TEXT       0
#define ISD_FMT_STATE_START      1
#define ISD_FMT_STATE_FLAGS      2
#define ISD_FMT_STATE_WIDTH      3
#define ISD_FMT_STATE_PREC_DOT   4
#define ISD_FMT_STATE_PREC       5
#define ISD_FMT_STATE_LENGTH     6
#define ISD_FMT_STATE_CONVERSION 7
#define ISD_FMT_ACT_LITERAL      1
#define ISD_CONV_STRING  0
#define ISD_CONV_CHAR    1
#define ISD_CONV_INT     2
#define ISD_CONV_UINT    3
#define ISD_CONV_BIN     4
#define ISD_CONV_OCT     5
#define ISD_CONV_HEX     6
#define ISD_CONV_HEX_UP  7
#define ISD_CONV_EXP     8
#define ISD_CONV_EXP_UP  9
#define ISD_CONV_FIXED   10
#define ISD_CONV_GENERAL 11
#define ISD_CONV_GENERAL_UP 12
#define ISD_FLAG_LEFT     0x1
#define ISD_FLAG_PLUS     0x2
#define ISD_FLAG_ZERO     0x4
#define ISD_FLAG_SPACE    0x8
#define ISD_FLAG_ALT      0x10
#define ISD_FLAG_SIGNED   0x1000
#define ISD_FLAG_MAGNITUDE 0x2000
#define ISD_FLAG_NEGATIVE 0x4000
#define ISD_FMT_BUF_SIZE  64
#define ISD_FMT_BUF_END   63
#define ISD_FMT_MAX_WIDTH 60
#define ISD_FMT_MAX_PREC  58
#define ISD_CHAR_MASK     0xff
#define ISD_CHAR_HI_MASK  0xff00
#define ISD_DOUBLE_EXP_BIAS      0x3ff
#define ISD_DOUBLE_MANT_BITS     52
#define ISD_DOUBLE_PRECISION     53
#define ISD_DOUBLE_IMPLICIT_BIT  0x0010000000000000ULL
#define ISD_DOUBLE_MANT_MASK     0x000fffffffffffffULL
#define ISD_DOUBLE_BYTE_MANT_HI  6
#define ISD_DOUBLE_BYTE_SIGN_EXP 7
#define ISD_DOUBLE_SIGN_BIT      0x80

#pragma optimize_for_size on
#pragma defer_codegen off

#define READ8(a) ((((int)(a)) & 1) ? (((*(u16 *)((a) - 1)) & 0xff00) >> 8) : ((*(u16 *)(a)) & 0xff))
#define read8_u(a) ((((int)(a)) & ((unsigned int)1)) ? (((*(u16 *)((a) - 1)) & 0xff00) >> 8) : ((*(u16 *)(a)) & 0xff))
#define WRITE8(a, v) \
    if (((int)(a)) & 1) \
        *(u16 *)((a) - 1) = (*(u16 *)((a) - 1) & 0xff) | (((v) & 0xff) << 8); \
    else \
        *(u16 *)(a) = (*(u16 *)(a) & 0xff00) | ((v) & 0xff)

typedef void (*WriteFn)(void* self, const char* buffer, int len);
struct Stream {
    char pad[0x10];
    WriteFn fn;
};
struct Ieee754DoubleBytes {
    u8 fraction_low[6];
    u8 exponentLowAndFractionHigh;
    u8 sign_and_exponent;
};

static inline int read_byte_exp(const void* a)
{
    int cursor = (int)a;
    if (cursor & 1)
        return (*(unsigned short*)(cursor - 1) & ISD_CHAR_HI_MASK) >> 8;
    else
        return *(unsigned short*)cursor & ISD_CHAR_MASK;
}
static inline int read_byte_str(const void* a)
{
    unsigned cursor = (unsigned)a;
    if (cursor & 1)
        return (*(unsigned short*)(cursor - 1) & ISD_CHAR_HI_MASK) >> 8;
    return *(unsigned short*)cursor & ISD_CHAR_MASK;
}
static inline char* pad(char* a, int b)
{
    return a + b;
}
static inline int imin(int a, int b)
{
    if (a <= b)
        return a;
    return b;
}
static inline u64 shr_n_mult10(u64 x, int num_items, int* pj)
{
    for (*pj = 0; *pj < num_items; (*pj)++)
        x >>= 1;
    return x;
}
static inline u64 shr_n_add(u64 x, int num_items, int* pj)
{
    int lim;
    int k;
    lim = num_items;
    for (k = 0; k < lim; k++)
        x >>= 1;
    *pj = k;
    return x;
}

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

void ISDi_VFormat(struct Stream* context, const char* fmt, int** ap);
int ISDi_SoftDoubleLeadingDigit(u64 d);
u64 ISDi_SoftDoubleDiv10(u64 d, int mode);
u64 ISDi_SoftDoubleMul10(u64 d);
u64 ISDi_SoftDoubleAdd(u64 a, u64 b);
int ISDi_SoftDoubleExponent(u64 x);
int ISDi_SoftDoubleSign(u64 x);
unsigned int ISDi_DivideByRadix(unsigned int x, unsigned int base);
void ISDi_WritePadding(struct Stream* s, unsigned int num_items);
int ISDi_StrLen(const char* s);

#pragma opt_common_subs off
void ISDi_VFormat(struct Stream* context, const char* fmt, int** ap)
{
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
    int index;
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
    int flag_bits;
    int prec;
    int c;
    char* fp;
    char* cursor;
    char* b;
    int ndig;
    int exp;
    int len;
    int act;
    u32 cls;
    int* ip;
    u64 r;
    int cc;
    u64 d;
    char buffer[ISD_FMT_BUF_SIZE];
    char frac[ISD_FMT_BUF_SIZE];

    conv = ISD_CONV_INT;
    flag_bits = 0;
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
                    context->fn(context, buffer, nbuf);
                    nbuf = 0;
                }
                flag_bits = 0;
                state = 1;
                width = 0;
                prec = -1;
            } else {
                cursor = buffer + nbuf;
                WRITE8(cursor, c);
                nbuf++;
                if (nbuf == ISD_FMT_BUF_SIZE) {
                    context->fn(context, buffer, nbuf);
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
                cursor = buffer + nbuf;
                WRITE8(cursor, c);
                nbuf++;
                if (nbuf == ISD_FMT_BUF_SIZE) {
                    context->fn(context, buffer, nbuf);
                    nbuf = 0;
                }
                state = 0;
                break;
            case ISD_FMT_STATE_FLAGS:
                state = ISD_FMT_STATE_FLAGS;
                switch (c) {
                    case '+':
                        flag_bits |= ISD_FLAG_PLUS;
                        break;
                    case '-':
                        flag_bits |= 1;
                        break;
                    case ' ':
                        flag_bits |= ISD_FLAG_SPACE;
                        break;
                    case '#':
                        flag_bits |= ISD_FLAG_ALT;
                        break;
                    case '0':
                        flag_bits |= ISD_FLAG_ZERO;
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
                context->fn(context, (char*)&cc, 1);
                break;
            case 0: {
                const char* s;
                int len;
                int left;
                *ap += 1;
                s = (char*)(*ap)[-1];
                if (s == 0)
                    s = sIsdNullString;
                len = ISDi_StrLen(s);
                left = flag_bits & 1;
                if (!left) {
                    if (len < width)
                        ISDi_WritePadding(context, width - len);
                }
                context->fn(context, s, len);
                if (left) {
                    if (len < width)
                        ISDi_WritePadding(context, width - len);
                }
                break;
            }
                {
                    int w;
                    char* cursor;
                    unsigned int q;
                    unsigned int dig;
                    int num_items;
                    int len;
                    case ISD_CONV_INT:
                        *ap += 1;
                        num_items = (*ap)[-1];
                        if (num_items < 0) {
                            flag_bits |= ISD_FLAG_NEGATIVE;
                            num_items = -num_items;
                        }
                        flag_bits |= ISD_FLAG_SIGNED;
                        radix = ISD_RADIX_DEC;
                        goto number;
                    case ISD_CONV_UINT:
                        *ap += 1;
                        num_items = (*ap)[-1];
                        flag_bits |= ISD_FLAG_MAGNITUDE;
                        radix = ISD_RADIX_DEC;
                        goto number;
                    case ISD_CONV_BIN:
                        *ap += 1;
                        num_items = (*ap)[-1];
                        flag_bits |= ISD_FLAG_MAGNITUDE;
                        radix = ISD_RADIX_BIN;
                        goto number;
                    case ISD_CONV_OCT:
                        *ap += 1;
                        num_items = (*ap)[-1];
                        flag_bits |= ISD_FLAG_MAGNITUDE;
                        radix = ISD_RADIX_OCT;
                        goto number;
                    case ISD_CONV_HEX:
                        *ap += 1;
                        num_items = (*ap)[-1];
                        flag_bits |= ISD_FLAG_MAGNITUDE;
                        letteroff = ISD_LETTER_OFFSET_LOWER;
                        radix = ISD_RADIX_HEX;
                        goto number;
                    case ISD_CONV_HEX_UP:
                        *ap += 1;
                        num_items = (*ap)[-1];
                        flag_bits |= ISD_FLAG_MAGNITUDE;
                        radix = ISD_RADIX_HEX;
                        letteroff = ISD_LETTER_OFFSET_UPPER;
                    number:
                        w = width;
                        if (width > ISD_FMT_MAX_WIDTH)
                            w = ISD_FMT_MAX_WIDTH;
                        cursor = buffer + ISD_FMT_BUF_END;
                        if (prec == -1)
                            prec = 1;
                        else if (prec > ISD_FMT_MAX_PREC)
                            prec = ISD_FMT_MAX_PREC;
                        while (prec-- > 0 || num_items != 0) {
                            q = ISDi_DivideByRadix(num_items, radix);
                            dig = num_items - q * radix + '0';
                            if (dig > '9')
                                dig += letteroff;
                            num_items = q;
                            WRITE8(cursor, dig);
                            cursor--;
                        }
                        npfx = 0;
                        if (radix != ISD_RADIX_DEC) {
                            if (flag_bits & ISD_FLAG_ALT) {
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
                            if (flag_bits & ISD_FLAG_NEGATIVE) {
                                pfx0 = '-';
                                npfx = 1;
                            } else if (flag_bits & ISD_FLAG_PLUS) {
                                pfx0 = '+';
                                npfx = 1;
                            } else if (flag_bits & ISD_FLAG_SPACE) {
                                pfx0 = ' ';
                                npfx = 1;
                            }
                        }
                        w -= (buffer + ISD_FMT_BUF_END - cursor) - npfx;
                        if (w > 0 && (flag_bits & ISD_FLAG_ZERO)) {
                            index = 0;
                            if (w > 0) {
                                for (; index < w; index++) {
                                    WRITE8(cursor, '0');
                                    cursor--;
                                }
                            }
                        }
                        if (npfx != 0) {
                            if (npfx == ISD_PREFIX_0X_LEN) {
                                WRITE8(cursor, pfx1);
                                cursor--;
                            }
                            WRITE8(cursor, pfx0);
                            cursor--;
                        }
                        len = buffer + ISD_FMT_BUF_END - cursor;
                        if (w > 0 && !(flag_bits & (ISD_FLAG_LEFT | ISD_FLAG_ZERO)))
                            ISDi_WritePadding(context, w);
                        context->fn(context, cursor + 1, len);
                        if (w > 0 && (flag_bits & ISD_FLAG_LEFT))
                            ISDi_WritePadding(context, w);
                        break;
                }
            case ISD_CONV_EXP:
            case ISD_CONV_EXP_UP:
            case ISD_CONV_FIXED:
            case ISD_CONV_GENERAL:
            case ISD_CONV_GENERAL_UP:
                *ap += ISD_DOUBLE_ARG_WORDS;
                fp = buffer + ISD_FMT_BUF_END;
                ip = *ap;
                c = ip[-ISD_DOUBLE_ARG_WORDS];
                fwidth = width;
                ((u32*)&d)[1] = ip[-1];
                ndig = 0;
                ((u32*)&d)[0] = c;
                sch = 0;
                nz = 0;
                strip = 1;
                flag_bits |= ISD_FLAG_MAGNITUDE;
                b = (char*)&((struct Ieee754DoubleBytes*)&d)->sign_and_exponent;
                if (READ8(b) & ISD_DOUBLE_SIGN_BIT) {
                    flag_bits |= ISD_FLAG_NEGATIVE;
                    b = (char*)&((struct Ieee754DoubleBytes*)&d)->sign_and_exponent;
                    ch = READ8(b) & (ISD_DOUBLE_SIGN_BIT - 1);
                    b = (char*)&((struct Ieee754DoubleBytes*)&d)->sign_and_exponent;
                    if (((int)b) & 1)
                        *(u16*)(b - 1) = (*(u16*)(b - 1) & ISD_CHAR_MASK) | (ch << 8);
                    else
                        *(u16*)b = (*(u16*)b & ISD_CHAR_HI_MASK) | ch;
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
                if (strip == 0 || (flag_bits & ISD_FLAG_ALT)) {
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
                if (flag_bits & ISD_FLAG_NEGATIVE) {
                    sch = '-';
                    npfx = 1;
                    ndig++;
                } else if (flag_bits & ISD_FLAG_PLUS) {
                    sch = '+';
                    npfx = 1;
                    ndig++;
                } else if (flag_bits & ISD_FLAG_SPACE) {
                    sch = ' ';
                    npfx = 1;
                    ndig++;
                }
                fwidth -= ndig;
                if (fwidth > 0 && (flag_bits & ISD_FLAG_ZERO)) {
                    index = 0;
                    if (fwidth > 0) {
                        for (; index < fwidth; index++) {
                            WRITE8(fp, '0');
                            fp--;
                        }
                    }
                }
                if (npfx != 0) {
                    WRITE8(fp, sch);
                    fp--;
                }
                len = buffer + ISD_FMT_BUF_END - fp;
                if (fwidth > 0 && !(flag_bits & (ISD_FLAG_LEFT | ISD_FLAG_ZERO)))
                    ISDi_WritePadding(context, fwidth);
                while (len > 0) {
                    fp++;
                    if (READ8(fp) == '.') {
                        while (nz > 0) {
                            context->fn(context, sIsdNullString + 8, 1);
                            nz--;
                        }
                    }
                    context->fn(context, fp, 1);
                    len--;
                }
                if (fwidth > 0 && (flag_bits & ISD_FLAG_LEFT))
                    ISDi_WritePadding(context, fwidth);
                break;
        }
        state = 0;
    }
    if (nbuf != 0)
        context->fn(context, buffer, nbuf);
}
#pragma opt_common_subs on

int ISDi_SoftDoubleLeadingDigit(u64 d)
{
    unsigned digit;
    int max;
    int j;
    u64 mant;
    int idx;
    int index;
    u64 t;
    int exp;
    char* cursor;
    int count;
    char* q;

    exp = ISDi_SoftDoubleExponent(d);
    mant = 0;
    q = (char*)(&d);
    q = pad(q, ISD_DOUBLE_BYTE_MANT_HI);
    mant |= ISD_DOUBLE_MANT_TOP_IMPLICIT;
    mant |= READ8(q) & ((index = ISD_DOUBLE_BYTE_MANT_NEXT), ISD_NIBBLE_MASK);
    for (; index >= 0; index--) {
        cursor = pad((char*)(&d), index);
        mant <<= 8;
        mant |= READ8(cursor);
    }

    idx = exp - (ISD_DOUBLE_EXP_BIAS - 1);
    max = ISD_DOUBLE_PRECISION;
    digit = 0;
    for (index = 0; index < imin(idx, max); index++) {
        digit <<= 1;
        t = mant;
        count = ISD_DOUBLE_MANT_BITS - index;
        for (j = 0; j < count; j++)
            t >>= 1;
        if ((t & 1) != 0)
            digit++;
        if (digit >= (unsigned)ISD_RADIX_DEC)
            digit -= (unsigned)ISD_RADIX_DEC;
    }
    return digit;
}

u64 ISDi_SoftDoubleDiv10(u64 d, int mode)
{
    int sign;
    int exp;
    u64 m;
    int index;
    char* q;
    char* cursor;
    u64 acc;
    int c35;
    int lim;
    u64 output;
    unsigned exp2;
    int cnt_value;
    int fpflag;
    u64 mm;
    int k;
    u64 t;
    int num_items;
    int j;
    u64 s;
    int b;

    sign = ISDi_SoftDoubleSign(d);
    exp = ISDi_SoftDoubleExponent(d);
    m = 0;
    q = (char*)(&d);
    q = pad(q, ISD_DOUBLE_BYTE_MANT_HI);
    m |= ISD_DOUBLE_MANT_TOP_IMPLICIT;
    m |= READ8(q) & ((index = ISD_DOUBLE_BYTE_MANT_NEXT), ISD_NIBBLE_MASK);
    for (; index >= 0; index--) {
        cursor = pad((char*)(&d), index);
        m <<= 8;
        m |= READ8(cursor);
    }

    exp2 = exp - (ISD_DOUBLE_EXP_BIAS - 2);
    if (exp >= ISD_X10_EXP_SHIFT)
        exp -= ISD_X10_EXP_SHIFT;
    else
        exp = 0;
    c35 = ISD_DOUBLE_PRECISION;
    m |= ISD_DOUBLE_IMPLICIT_BIT;
    acc = 0;
    cnt_value = 0;
    index = 0;
    if (mode == 0)
        fpflag = 1;
    else
        fpflag = 0;

    while (index < (((int)exp2 <= ISD_DOUBLE_PRECISION && fpflag) ? (int)exp2 : c35)) {
        acc <<= 1;
        num_items++;
        num_items--;
        cnt_value <<= 1;
        t = m;
        for (k = 0, lim = ISD_DOUBLE_MANT_BITS - index; k < lim; k++)
            t >>= 1;
        if ((t & 1) != 0)
            cnt_value += 1;
        if ((unsigned)cnt_value >= (unsigned)ISD_DIV10_DIVISOR) {
            acc += 1;
            cnt_value -= ISD_DIV10_DIVISOR;
        }
        index++;
    }
    if (cnt_value != 0)
        acc += 1;

    num_items = ISD_DOUBLE_PRECISION - index;
    for (k = 0; k < num_items; k++)
        acc <<= 1;

    if ((int)exp2 >= ISD_X10_EXP_SHIFT)
        exp2 -= ISD_X10_EXP_SHIFT;
    else
        exp2 = 0;

    m -= acc;

    if (mode == 0) {
        num_items = ISD_DOUBLE_PRECISION - (int)exp2;
        for (k = 0; k < num_items; k++)
            m >>= 1;
        for (k = 0; k < num_items; k++)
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

    output = 0;

    q = pad((char*)(&output), ISD_DOUBLE_BYTE_SIGN_EXP);
    b = READ8(q) | (sign << 7);
    q = pad((char*)(&output), ISD_DOUBLE_BYTE_SIGN_EXP);
    WRITE8(q, b);

    q = pad((char*)(&output), ISD_DOUBLE_BYTE_SIGN_EXP);
    b = READ8(q) | (exp >> 4);
    q = pad((char*)(&output), ISD_DOUBLE_BYTE_SIGN_EXP);
    WRITE8(q, b);

    q = pad((char*)(&output), ISD_DOUBLE_BYTE_MANT_HI);
    b = READ8(q) | ((exp & ISD_NIBBLE_MASK) << 4);
    q = pad((char*)(&output), ISD_DOUBLE_BYTE_MANT_HI);
    WRITE8(q, b);

    for (index = ISD_DOUBLE_BYTE_MANT_HI; index >= 0; index--) {
        m = mm;
        c35 = index << 3;
        for (k = 0; k < c35; k++)
            m >>= 1;
        cursor = pad((char*)(&output), index);
        b = read8_u(cursor) | ((int)m & ISD_CHAR_MASK);
        cursor = pad((char*)(&output), index);
        WRITE8(cursor, b);
    }
    return output;
}

#pragma opt_common_subs off
u64 ISDi_SoftDoubleMul10(u64 d)
{
    int sign;
    int exp;
    int index;
    int j;
    int b;
    u64 t;
    u64 mant;
    u64 output;
    char* q;
    char* cursor;

    sign = ISDi_SoftDoubleSign(d);
    exp = ISDi_SoftDoubleExponent(d);
    {
        u64* pm = &mant;
        *pm = 0;
    }
    q = (char*)&d;
    q = pad(q, ISD_DOUBLE_BYTE_MANT_HI);
    mant |= ISD_DOUBLE_MANT_TOP_IMPLICIT;
    mant |= READ8(q) & ((index = ISD_DOUBLE_BYTE_MANT_NEXT), ISD_NIBBLE_MASK);
    for (; index >= 0; index--) {
        cursor = pad((char*)&d, index);
        mant <<= 8;
        mant |= READ8(cursor);
    }
    mant |= ISD_DOUBLE_IMPLICIT_BIT;
    t = mant >> 2;
    exp += ISD_X10_EXP_SHIFT;
    mant += t;
    while (((mant >> 53) & 1) != 0) {
        mant >>= 1;
        exp++;
    }
    output = 0;
    q = pad((char*)&output, ISD_DOUBLE_BYTE_SIGN_EXP);
    t = READ8(q) | (sign << 7);
    q = pad((char*)&output, ISD_DOUBLE_BYTE_SIGN_EXP);
    WRITE8(q, t);
    q = pad((char*)&output, ISD_DOUBLE_BYTE_SIGN_EXP);
    t = READ8(q) | (exp >> 4);
    q = pad((char*)&output, ISD_DOUBLE_BYTE_SIGN_EXP);
    WRITE8(q, t);
    q = pad((char*)&output, ISD_DOUBLE_BYTE_MANT_HI);
    b = READ8(q);
    b |= (exp & ISD_NIBBLE_MASK) << 4;
    q = pad((char*)&output, ISD_DOUBLE_BYTE_MANT_HI);
    WRITE8(q, b);
    mant &= ISD_DOUBLE_MANT_MASK;

    for (index = ISD_DOUBLE_BYTE_MANT_HI; index >= 0; index--) {
        t = shr_n_mult10(mant, index << 3, &j);
        q = pad((char*)&output, index);
        b = READ8(q) | (t & ISD_CHAR_MASK);
        WRITE8(q, b);
    }

    return output;
}

u64 ISDi_SoftDoubleAdd(u64 a, u64 b)
{
    int tmp;
    int expb;
    int index;
    int j;
    u64 manta;
    u64 mantb;
    u64 output;
    u64 t;
    char* q;
    int bb;
    char* cursor;
    int exp;

    {
        tmp = ISDi_SoftDoubleExponent(a);
        manta = 0;
        exp = tmp;
    }
    expb = ISDi_SoftDoubleExponent(b);
    mantb = 0;
    q = (char*)(&a);
    q = pad(q, ISD_DOUBLE_BYTE_MANT_HI);
    manta |= ISD_DOUBLE_MANT_TOP_IMPLICIT;
    manta |= READ8(q) & ((index = ISD_DOUBLE_BYTE_MANT_NEXT), ISD_NIBBLE_MASK);
    do {
        cursor = pad((char*)(&a), index);
        manta <<= 8;
        manta |= READ8(cursor);
    } while (--index >= 0);
    q = (char*)(&b);
    q = pad(q, ISD_DOUBLE_BYTE_MANT_HI);
    mantb |= ISD_DOUBLE_MANT_TOP_IMPLICIT;
    mantb |= READ8(q) & ((index = ISD_DOUBLE_BYTE_MANT_NEXT), ISD_NIBBLE_MASK);
    do {
        cursor = pad((char*)(&b), index);
        mantb <<= 8;
        mantb |= READ8(cursor);
    } while (--index >= 0);
    if (exp == 0 && manta == 0)
        return b;
    if (expb == 0 && mantb == 0)
        return a;
    manta |= ISD_DOUBLE_IMPLICIT_BIT;
    mantb |= ISD_DOUBLE_IMPLICIT_BIT;
    index = 0;
    if (exp >= expb) {
        for (; index < exp - expb; index++)
            mantb >>= 1;

        {
            volatile u64* pb = &mantb;
            mantb = manta + *pb;
        }
    } else {
        exp = expb - exp;
        for (; index < exp; index++)
            manta >>= 1;
        exp = expb;
        {
            volatile u64* pb = &mantb;
            mantb = manta + *pb;
        }
    }
    while (((mantb >> 53) & 1) != 0) {
        mantb >>= 1;
        exp++;
    }
    output = 0;
    q = pad((char*)&output, ISD_DOUBLE_BYTE_SIGN_EXP);
    t = READ8(q) | (exp >> 4);
    q = pad((char*)&output, ISD_DOUBLE_BYTE_SIGN_EXP);
    WRITE8(q, t);
    q = pad((char*)&output, ISD_DOUBLE_BYTE_MANT_HI);
    bb = READ8(q);
    bb |= (exp & ISD_NIBBLE_MASK) << 4;
    q = pad((char*)&output, ISD_DOUBLE_BYTE_MANT_HI);
    WRITE8(q, bb);
    mantb &= ISD_DOUBLE_MANT_MASK;
    for (index = ISD_DOUBLE_BYTE_MANT_HI; index >= 0; index--) {
        t = shr_n_add(mantb, index << 3, &j);
        q = pad((char*)&output, index);
        bb = read8_u(q) | ((int)t & ISD_CHAR_MASK);
        WRITE8(q, bb);
    }
    return output;
}

int ISDi_SoftDoubleExponent(u64 x)
{
    int hi, lo;

    hi = read_byte_exp((u8*)&x + ISD_DOUBLE_BYTE_SIGN_EXP);
    lo = read_byte_exp((u8*)&x + ISD_DOUBLE_BYTE_MANT_HI);

    return ((hi & ISD_DOUBLE_SIGN_BIT - 1) << 4) + (lo >> 4);
}

int ISDi_SoftDoubleSign(u64 x)
{
    char* q = (char*)&x + ISD_DOUBLE_BYTE_SIGN_EXP;
    int hi;
    if ((int)q & 1)
        hi = (*(u16*)(q - 1) & ISD_CHAR_HI_MASK) >> 8;
    else
        hi = *(u16*)q & ISD_CHAR_MASK;
    return hi & ISD_DOUBLE_SIGN_BIT;
}

unsigned int ISDi_DivideByRadix(unsigned int x, unsigned int base)
{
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

void ISDi_WritePadding(struct Stream* self, unsigned int num_items)
{
    while (num_items != 0) {
        int chunk = ISD_PAD_CHUNK;
        if (num_items < ISD_PAD_CHUNK)
            chunk = num_items;
        self->fn(self, sIsdPadSpaces, chunk);
        num_items -= chunk;
    }
}

int ISDi_StrLen(const char* s)
{
    unsigned cursor = (unsigned)s;
    int count = 0;
    while (read_byte_str((const void*)cursor) != 0) {
        count++;
        cursor++;
    }
    return count;
}

const char sIsdPadSpaces[20] = "                ";

const char sIsdNullString[12] = {
    '(', 'n', 'u', 'l', 'l', ')', 0, 0, '0', 0, 0, 0,
};
