#ifndef DECIMAL_H
#define DECIMAL_H

typedef struct DecimalDigits {
    unsigned char sign;
    char unused;
    short exponent10;
    struct {
        unsigned char length;
        unsigned char digits_text[32];
        unsigned char unused;
    } significand;
} DecimalDigits;

typedef struct decform {
    char style;
    char unused;
    short n_digits;
} decform;

#endif
