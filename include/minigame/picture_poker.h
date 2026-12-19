#ifndef DSCMGCARD_C_H
#define DSCMGCARD_C_H
#include "minigame/single_screen_3d_base.h"
#include "minigame/card_dealer.h"
#include "engine/math/vector_2d.h"

struct dMgCardObj_c {
    ~dMgCardObj_c();

    virtual void Render();
    virtual void Update();
    virtual s32 get_offscreen_y();

    void deal_in(const s32 *src);
    void redeal();
    void set_home(s32 n);
    void fly_off();

    Vector2 m_pos;
    Vector2 m_target;
    Vector2 m_step;
    Vector2 m_home;
    s32 m_lift;
    s16 m_fly_delay;
    u8  m_value;
    u8  m_state;
    u8  m_lift_flag;
    u8  m_combo_flag;
    u8  pad_2e[0x2];
};

struct dMgDilarCardObj_c : dMgCardObj_c {
    ~dMgDilarCardObj_c();

    virtual void Render();
    virtual void Update();
    virtual s32 get_offscreen_y();
};

typedef char DMgCardObjCSizeMustBe0x30[sizeof(dMgCardObj_c) == 0x30 ? 1 : -1];
typedef char DMgDilarCardObjCSizeMustBe0x30[sizeof(dMgDilarCardObj_c) == 0x30 ? 1 : -1];

struct dScMgCard_c : dScMgSingle3DBase_c {
    virtual ~dScMgCard_c() {}

    virtual s32 init_resources();
    virtual s32 cleanup_resources();
    virtual s32 Behavior();
    virtual s32 Render();
    virtual void start_round(int arg);
    virtual int  can_end_state(int mode);

    virtual void on_deal_done();

    void update_state();
    void render_hud();

    static int  compare_hands(const dMgCardObj_c *a, const dMgCardObj_c *b);
    static int  evaluate_hand(const dMgCardObj_c *hand, s16 *out);
    static void mark_singles(dMgCardObj_c *hand);
    static int  arrange_hand(dMgCardObj_c *hand);
    static void settle_hand(dMgCardObj_c *hand);
    static int  all_lifted(const dMgCardObj_c *hand);
    static int  all_in_state(const dMgCardObj_c *hand, int state);
    static int  count_in_state(const dMgCardObj_c *hand, int state);
    static int  find_in_state(const dMgCardObj_c *hand, int state);
    static int  draw_card_value();
    static void fill_weights(int v);

    Dealer m_dealer;
    dMgCardObj_c m_array1[5];
    dMgDilarCardObj_c m_array2[5];
    s16 m_state;              
    s16 m_state_timer;         

    s16 m_deal_count;
    s16 m_player_hand_face;
    s16 m_player_hand_face2;
    s16 m_dealer_hand_face;
    s16 m_dealer_hand_face2;
    s16 m_frame_counter;       
    s16 m_score;              
    s8  m_unused_flag;
    u8  pad_539b[0x1];
};

typedef char DScMgCardCSizeMustBe0x539c[sizeof(dScMgCard_c) == 0x539c ? 1 : -1];

#endif
