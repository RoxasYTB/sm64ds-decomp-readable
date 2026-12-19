#ifndef SHORT2_H
#define SHORT2_H

struct Short2 {
    short x, y;

    Short2()
    { }
    Short2(short x_, short y_)
        : x(x_)
        , y(y_)
    { }
    ~Short2()
    { }

    void set_diff(const short* a, const short* b);
};

typedef char Short2SizeMustBe0x4[sizeof(Short2) == 4 ? 1 : -1];

#endif
