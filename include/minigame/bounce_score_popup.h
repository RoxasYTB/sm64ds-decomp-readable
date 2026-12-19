#ifndef JUMP2POPUP_H
#define JUMP2POPUP_H

#include "engine/math/vector_2d.h"

struct Jump2PopupLink {
    Jump2PopupLink *next;

    void Link();
    void Unlink();
};

struct Jump2Popup : Jump2PopupLink {
    Jump2Popup();
    ~Jump2Popup();

    int x, y;
    int targetX, targetY;
    Vector2 speed;
    short life;
    short number;
    short active;

    short _22;

    void Spawn(int, int, int);
    void Tick();
    void DrawNumber();
};

typedef char Jump2PopupLink_size_must_be_0x4[sizeof(Jump2PopupLink) == 0x4 ? 1 : -1];
typedef char Jump2Popup_size_must_be_0x24[sizeof(Jump2Popup) == 0x24 ? 1 : -1];

#endif
