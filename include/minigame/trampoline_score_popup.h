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
    int target_x;
    int target_y;
    Vector2 speed; 
    s16 life;
    s16 number;
    s16 active;

    void spawn(int, int);
    void Update();
    void Render();

    void trmp_fx_init_pool(int);
    void trmp_fx_link();
    void trmp_fx_unlink();
};

typedef char TrmpScorePopupSizeMustBe0x24[sizeof(TrmpScorePopup) == 0x24 ? 1 : -1];

#endif
