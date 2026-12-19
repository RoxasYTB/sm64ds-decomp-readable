#ifndef SHORT2_H
#define SHORT2_H

struct ShortVec2 {
    short x, y;

    ShortVec2()
    { }
    ShortVec2(short x_, short y_)
        : x(x_)
        , y(y_)
    { }
    ~ShortVec2()
    { }

    void set_diff(const short* a, const short* b);
};

typedef char Short2SizeMustBe0x4[sizeof(ShortVec2) == 4 ? 1 : -1];

#endif
