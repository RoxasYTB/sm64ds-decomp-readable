#ifndef DECIMAL_H
#define DECIMAL_H

typedef struct DecimalDigits {
    unsigned char sign;
    char unused;
    short exp;
    struct {
        unsigned char length;
        unsigned char text[32];
        unsigned char unused;
    } sig;
} DecimalDigits;

typedef struct decform {
    char style;
    char unused;
    short digits;
} decform;

#endif
