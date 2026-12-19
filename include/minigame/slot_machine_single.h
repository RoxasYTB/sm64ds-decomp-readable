#ifndef DSCMGSLOT1_C_H
#define DSCMGSLOT1_C_H
#include "minigame/minigame_scene_base.h"

struct SlotBlink {
    s16 m_x;
    s16 m_y;
    s32 m_timer;
    u8 m_visible;

    void Start(s16, s16);
    void Draw();
    void Tick();
    void clear();
};

struct SlotLamp {
    s32 m_timer;
    u8 m_on;

    void Start();
    void Tick();
    void clear();
};

struct dScMgSlot1_c : dScMgBase_c {
    struct betIcon_c : dThIcon_c {
        betIcon_c()
        { }
        ~betIcon_c()
        { }
        virtual void behavior();
        virtual void render();
        void arm_payout(int);
        void on_touch();
        void reset();
        void Place();
    };

    dScMgSlot1_c();
    virtual ~dScMgSlot1_c();
    virtual s32 init_resources();
    virtual s32 behavior();
    virtual s32 render();

    virtual void start_round(int arg);
    virtual void open_menu();
    virtual void close_menu();
    int slot_reels_check_stopped();
    void init_hud();

    betIcon_c m_bet_icon;
    SlotBlink m_match_blink;
    SlotBlink m_wild_blink;
    SlotLamp m_payout_lamp;
    u32 m_reel_scroll[3];
    s32 m_spin_sound_handle;
    s32 m_state;
    s32 m_payout_multiplier;
    s32 m_start_credits;
    u8 m_reel_strip[3][21];
    u8 m_symbol_index[3];
    u8 m_reel_spinning[3];
    u8 m_stopped_reel_count;
    s8 m_prev_matched_symbol;
    u8 m_unused_flag;
    u8 m_speed_table_offset;
    u8 m_matched_symbol;
    u8 m_has_match;
    u8 m_wild_count;
    u8 m_state_timer;
    u8 pad_470d[0x3];
};

typedef char DScMgSlot1CSizeMustBe0x4710[sizeof(dScMgSlot1_c) == 0x4710 ? 1 : -1];

#endif
