#ifndef DEALER_H
#define DEALER_H

#include "base_types.h"
#include "engine/file/shared_file_ref.h"
#include "engine/model/model_blended.h"
#include "minigame/minigame_mascot_walker.h"

#define DEALER_HAND_DEAL_END       0
#define DEALER_HAND_LOSE_FIRST     1
#define DEALER_HAND_DEAL_END2      2

struct Dealer {
    typedef void (Dealer::*state_fn)();

    Dealer();
    ~Dealer();

    int Load();
    void Update();
    void Draw();
    void play_idle();
    int is_idle();
    int is_idle_at_rest();
    void start_shuffle(int, short count, s16 *counter);
    void state_shuffle();
    void start_deal(short count, s16 *counter);
    void state_deal();
    void start_reveal(int count, s16 *counter);
    void state_reveal();
    int is_busy();
    int is_anim_done();
    void start_swap();
    void state_swap();
    void play_lose();
    void state_lose();
    void play_win();
    void state_win();
    void reset_matrices();
    void StateIdle();

    void (Dealer::*m_state)();
    Vector3 m_pos;
    s16 m_rot[3];
    s16 m_hand;

    dExtBlendAnmModel_c m_model;

    dExtSimpleModel_c m_table;
    MascotWalker m_walker;
    s16 *m_deal_counter;
    s16 m_shuffle_left;
    s16 m_deal_done_at;
    s16 m_shuffle_round;
    s16 m_deal_left;
    s16 m_lamp_timer;
    s16 m_lamp_pattern;
    s16 m_light_angle;
    s16 m_reserved;        

    ModelFile m_model_file;
    ModelFile m_table_file;
    AnimFile m_wait_anim;
    AnimFile m_shuffle_start_anim;
    AnimFile m_shuffle_anim;
    AnimFile m_deal_start_anim;
    AnimFile m_deal_anim;
    AnimFile m_deal_end_anim;
    AnimFile m_deal_end2_anim;
    AnimFile m_deal_wait_anim;
    AnimFile m_throw_anim;
    AnimFile m_win_start_anim;
    AnimFile m_win_anim;
    AnimFile m_win_end_anim;
    AnimFile m_lose_anim;
    void *m_model_data;
    void *m_table_data;
    s32 m_shuffle_sound_played;
    s32 m_deal_sound_played;
};

typedef char DealerSizeMustBe0x270[sizeof(Dealer) == 0x270 ? 1 : -1];

#endif
