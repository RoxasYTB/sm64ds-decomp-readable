#ifndef DSCMGSOUND_C_H
#define DSCMGSOUND_C_H
#include "minigame/single_screen_3d_base.h"
#include "minigame/minigame_presenter.h"

struct DMgSoundSpriteC {
    s32 x;
    s32 y;
    u16 timer;
    u8  pad_0a[2];
    u8  active;
    u8  visible;
    u8  frame;
    u8  pad_0f;
};

struct DMgSoundNoteC {
    s32 x;
    s32 y;
    u16 timer;
    u8  pad_0a[2];
    u8  state;
    u8  alive;
    u8  shown;
    u8  frame;
    u8  note;
    u8  checked;
    u8  pad_12[2];
};

struct DMgSoundPopC {
    s32 x;
    s32 y;
    s32 vel_x;
    s32 vel_y;
    s32 start_y;
    s32 scale;
    u16 timer;
    u16 pad_1a;
    u8  active;
    u8  visible;
    u8  sprite;
    u8  unused_flag;
    u8  state;
    u8  phase;
    u8  kind;
    u8  dir;
};

typedef char DMgSoundSpriteCSizeMustBe0x10[sizeof(DMgSoundSpriteC) == 0x10 ? 1 : -1];
typedef char DMgSoundNoteCSizeMustBe0x14[sizeof(DMgSoundNoteC) == 0x14 ? 1 : -1];
typedef char DMgSoundPopCSizeMustBe0x24[sizeof(DMgSoundPopC) == 0x24 ? 1 : -1];

struct dScMgSound_c : dScMgSingle3DBase_c {
    virtual ~dScMgSound_c() {}

    dScMgSound_c();
    virtual void start_round(int arg);
    virtual void on_new_record();

    Presenter m_table;
    u8  pad_50e4[4];
    DMgSoundNoteC m_notes[10];
    static const int POP_NUM = 30;
    DMgSoundPopC m_pops[POP_NUM];
    DMgSoundSpriteC m_sprite_a;
    DMgSoundSpriteC m_sprite_b;
    s32 m_state;
    u32 m_bank;
    u16 m_queue[2];
    u16 m_queue_timer;
    u16 m_result_timer;
    u16 m_intro_timer;
    u8  m_pair_uses[5];
    u8  m_pair_notes[5];               

    u8  m_touch_count;
    u8  m_queue_len;
    u8  m_tries;
    u8  m_pattern;
    u8  m_prev_pattern;
    u8  pad_5629[3];

    s32 init_resources();
    s32 Behavior();
    s32 Render();

    void draw_win_sprite_b();
    void update_win_sprite_b();
    void start_win_sprite_b();
    void draw_win_sprite_a();
    void update_win_sprite_a();
    void start_win_sprite_a();
    void draw_tries();
    void draw_notes();
    void draw_pops();
    void pop12_finish(int slot);
    void pop12_fly(int slot);
    void pop12_start(int slot);
    void pop12_update(int slot);
    void pop11_finish(int slot);
    void pop11_fly(int slot);
    void pop11_start(int slot);
    void pop11_update(int slot);
    void pop10_finish(int slot);
    void pop10_fly(int slot);
    void pop10_start(int slot);
    void pop10_update(int slot);
    void pop09_finish(int slot);
    void pop09_fly(int slot);
    void pop09_start(int slot);
    void pop09_update(int slot);
    void pop08_finish(int slot);
    void pop08_fly(int slot);
    void pop08_start(int slot);
    void pop08_update(int slot);
    void pop07_finish(int slot);
    void pop07_fly(int slot);
    void pop07_start(int slot);
    void pop07_update(int slot);
    void pop06_finish(int slot);
    void pop06_fly(int slot);
    void pop06_start(int slot);
    void pop06_update(int slot);
    void pop05_finish(int slot);
    void pop05_fly(int slot);
    void pop05_start(int slot);
    void pop05_update(int slot);
    void pop04_finish(int slot);
    void pop04_fly(int slot);
    void pop04_start(int slot);
    void pop04_update(int slot);
    void pop03_finish(int slot);
    void pop03_fly(int slot);
    void pop03_start(int slot);
    void pop03_update(int slot);
    void pop02_finish(int slot);
    void pop02_fly(int slot);
    void pop02_start(int slot);
    void pop02_update(int slot);
    void pop01_finish(int slot);
    void pop01_fly(int slot);
    void pop01_start(int slot);
    void pop01_update(int slot);
    void pop00_finish(int slot);
    void pop00_fly(int slot);
    void pop00_start(int slot);
    void pop00_update(int slot);
    void update_pops();
    void spawn_pops(int n);
    void check_round_over();
    void check_pair();
    void update_notes();
    void reveal_unmatched();
    void note_state_scroll(int slot);
    void note_state_closing(int slot);
    void note_state_open(int slot);
    void note_state_opening(int idx);
    void note_state_wait(int slot);
    void deal_notes();
    void reset_round();
};

typedef char DScMgSoundCSizeMustBe0x562c[sizeof(dScMgSound_c) == 0x562c ? 1 : -1];

#endif
