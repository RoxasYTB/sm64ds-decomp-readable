#ifndef DSCMG3DESP_C_H
#define DSCMG3DESP_C_H
#include "minigame/single_screen_3d_base.h"
#include "engine/model/model_simple.h"
#include "minigame/psyche_out_model.h"
#include "engine/model/model_texture_srt.h"

struct dScMg3DEsp_c : dScMgSingle3DBase_c {
    struct PlayingCard {
        s32 m_x;
        s32 m_y;
        s32 m_speed;
        u16 m_timer;
        u16 m_angle;
        u8 m_active;
        u8 m_state;
        u8 m_visible;
        u8 m_face;
        u8 m_priority;
        u8 pad_15[3];
    };

    struct CardRow {
        s32 m_x;
        s32 m_y;
        s32 m_scale;
        u16 m_timer;
        u8 pad_0e[2];
        u8 m_active;
        u8 m_state;
        u8 m_visible;
        u8 m_priority;
    };

    struct CardSlot {
        s32 m_x;
        s32 m_y;
        s32 m_vel_x;
        s32 m_vel_y;
        u16 m_life;
        u16 m_delay;
        u16 m_push_time;
        u16 m_wait;
        u8 m_active;
        u8 m_accel;
        u8 m_gravity;
        u8 m_frame;
        u8 m_visible;
        u8 m_state;
        u8 m_type;
        u8 pad_1f;
    };

    virtual ~dScMg3DEsp_c();
    virtual void start_round(int arg);
    virtual void on_new_record();

    dExtSimpleModel_c m_model1;
    dExtSimpleModel_c m_model2;
    DMg3DEspModelC m_esp_model;
    dExtAnmTexSRT_c m_texture_transformer;
    PlayingCard m_cards[5];
    CardRow m_rows[3];
    static const int SLOT_NUM = 20;
    CardSlot m_slots[SLOT_NUM];
    s32 m_round_state;
    s32 m_phase;
    s32 m_difficulty;
    u16 m_timer;
    u16 m_fade_tick;
    u16 m_idle_timer;
    u8 m_fade;
    u8 m_touched;
    u8 m_correct;
    u8 m_target;
    u8 m_flash_mode;
    u8 m_flash_step;
    u8 m_flash_beats;
    u8 m_done;
    u8 pad_5556[0x2];

    s32 init_resources();
    s32 cleanup_resources();
    s32 behavior();
    s32 render();

    void state_waiting();
    void run_round();
    void results();

    void deal();
    void fade_out();
    void await();
    void resolve();

    void update_flash();
    void flash_once();
    void flash_sync();
    void flash_quick();

    void update_cards();
    void card_seek(int i);
    void card_touch(int idx);
    void card_exit(int i);
    void deal_cards();
    void clear_cards();
    void render_cards();
    void spawn_rows(int idx);

    void update_rows();
    void row_wait(int i);
    void row_decay(int i);
    void row_fade(int i);
    void render_rows();

    void update_slots();
    void slot_wait(int idx);
    void slot_fall(int idx);
    void slot_setup(int idx);
    void slot_rise(int i);
    void slot_kick(int i);
    void slot_dampen(int i);
    void reset_slots();
    void render_slots();

    void set_difficulty();
    void reset_round();
    void draw_banner();
};

typedef char DScMg3DEspCSizeMustBe0x5558[sizeof(dScMg3DEsp_c) == 0x5558 ? 1 : -1];
typedef char DScMg3DEspCCardSizeMustBe0x18[sizeof(dScMg3DEsp_c::PlayingCard) == 0x18 ? 1 : -1];
typedef char DScMg3DEspCRowSizeMustBe0x14[sizeof(dScMg3DEsp_c::CardRow) == 0x14 ? 1 : -1];
typedef char DScMg3DEspCSlotSizeMustBe0x20[sizeof(dScMg3DEsp_c::CardSlot) == 0x20 ? 1 : -1];

#endif
