#ifndef JUMP2POPUP_H
#define JUMP2POPUP_H

#include "engine/math/vector_2d.h"

struct Jump2PopupLink {
    Jump2PopupLink* next;

    void Link();
    void unlink();
};

struct Jump2Popup : Jump2PopupLink {
    Jump2Popup();
    ~Jump2Popup();

    int x, y;
    int target_x, target_y;
    Vector2 speed;
    short life;
    short number;
    short active;

    short _22;

    void spawn(int, int, int);
    void Tick();
    void draw_number();
};

typedef char Jump2PopupLinkSizeMustBe0x4[sizeof(Jump2PopupLink) == 0x4 ? 1 : -1];
typedef char Jump2PopupSizeMustBe0x24[sizeof(Jump2Popup) == 0x24 ? 1 : -1];

#endif
