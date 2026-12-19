#ifndef TRMPSCOREPOPUP_H
#define TRMPSCOREPOPUP_H

#include "base_types.h"
#include "engine/math/vector_2d.h"

struct TrmpScorePopup {
    TrmpScorePopup();
    ~TrmpScorePopup();

    TrmpScorePopup *next;
    int x;
    int y;
    int targetX;
    int targetY;
    Vector2 speed; 
    s16 life;
    s16 number;
    s16 active;

    void Spawn(int, int);
    void Update();
    void Render();

    void TrmpFx_InitPool(int);
    void TrmpFx_Link();
    void TrmpFx_Unlink();
};

typedef char TrmpScorePopup_size_must_be_0x24[sizeof(TrmpScorePopup) == 0x24 ? 1 : -1];

#endif
