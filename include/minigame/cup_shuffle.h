#ifndef DSCMGCUP_C_H
#define DSCMGCUP_C_H
#include "minigame/single_screen_3d_base.h"
#include "minigame/minigame_presenter.h"
#include "engine/math/vector_2d.h"

struct OamEntry;

struct CupShuffleFx {
    CupShuffleFx();
    ~CupShuffleFx();

    void move(int dx, int dy);
    void draw_self();
    void refresh_frame();
    void init(int kind, int x, int y, s8 cup_no);

    s32 x;
    s32 y;
    s32 vx;
    s32 vy;
    u8 pad_10[2];
    s8 frame;
    u8 row;
    u8 delay;
    u8 active;
    u8 kind;
    s8 cup_no;
};

typedef char CupFxSizeMustBe0x18[sizeof(CupShuffleFx) == 0x18 ? 1 : -1];

struct dScMgCup_c : dScMgSingle3DBase_c {
    dScMgCup_c();
    virtual ~dScMgCup_c();

    void state_setup();
    void state_prepare_shuffle();
    void state_shuffle();
    void state_wait_for_input();
    void state_select();
    void run_result();
    void state_finish();
    void run_idle();
    s32 init_resources();
    virtual void start_round(int arg);
    virtual void on_new_record();
    s32 behavior();
    s32 render();

    void play_anim_sound(int anim, int frame, int cup_no);
    void draw_oam_list(OamEntry* list, int x, int y, int scale, int content);
    void update_anim(int cup_no);
    void setup_swap();

    MinigamePresenter m_model;
    u8 pad_50e4[4];
    CupShuffleFx m_fx[0x20];
    FxVec2 m_cup[3];
    FxVec2 m_mid;
    s32 m_half_x;
    s32 m_cup_scale[3];
    s32 m_state;
    s32 m_timer;
    s32 m_cup_at_slot[3];
    s32 m_swap_slot_a;
    s32 m_swap_slot_b;
    s32 m_anim[3];
    s32 m_frame[3];
    s32 m_tick[3];
    s32 m_shuffle_sound;
    u16 m_shuffle_angle;
    s16 m_shuffle_speed;
    u8 m_swaps_remaining;
    u8 m_round_row;
    u8 m_cup_contents[3];
    u8 m_reveal_requested[3];
    u8 m_target_content;
    u8 m_correct;
    u8 m_fake_out;
    u8 m_sparkle_shuffles;
    u8 m_fake_out_at;
    u8 m_reveal_cup;
    u8 pad_546e[2];
};

typedef char DScMgCupCSizeMustBe0x5470[sizeof(dScMgCup_c) == 0x5470 ? 1 : -1];

#endif
