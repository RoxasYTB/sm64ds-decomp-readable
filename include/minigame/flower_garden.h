#ifndef DSCMGFLOWER_C_H
#define DSCMGFLOWER_C_H
#include "minigame/single_screen_3d_base.h"
#include "minigame/flower_garden_face.h"
#include "engine/math/vector_2d.h"

struct dScMgFlower_c : dScMgSingle3DBase_c {
    virtual ~dScMgFlower_c();

    dScMgFlower_c();

    s32 init_resources();
    virtual void start_round(int arg);
    s32 Behavior();
    s32 Render();

    void update_petals();
    void deal_petals();

    struct Petal {
        Petal();
        ~Petal();

        u8 active;
        u8 released;
        u8 held;
        u8 counted;
        Vector2 pos;
        s32 drift_x;
        s32 fall_speed;
        s32 touch_start_x;
        s32 touch_start_y;
        u16 angle;
        u8 pad_1e[2];
    };
    static const int PETAL_NUM = 22;
    Petal m_petals[PETAL_NUM];
    FlowerFace m_face;   
    u8 pad_5fa4[0x14];
    Vector2 m_cursor;    
    Vector2 m_prev_cursor;
    s32 m_held_petal;
    u8 m_petal_toggle;    
    u8 m_petals_settled;
    u8 pad_5fce[0x2];
    s32 m_hint_timer;     
    s32 m_result_timer;
    s32 m_petals_left;    
    s32 m_win_streak;     
    s32 m_lose_streak;
    s32 m_hold_timer;     
    s32 m_state;
    s32 m_face_sprite;    
    s32 m_score;
    u16 m_bg_scroll_phase; 
    u8 pad_5ff6[0x2];
};

typedef char DScMgFlowerCPetalSizeMustBe0x20[sizeof(dScMgFlower_c::Petal) == 0x20 ? 1 : -1];
typedef char DScMgFlowerCSizeMustBe0x5ff8[sizeof(dScMgFlower_c) == 0x5ff8 ? 1 : -1];

#endif
