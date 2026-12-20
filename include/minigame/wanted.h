#ifndef DSCMGLUIGI_C_H
#define DSCMGLUIGI_C_H
#include "minigame/minigame_scene_base.h"

struct DScMgLuigiPenalty {
    fx32 x;
    fx32 y;
    fx32 vel_y;
    u16 timer;
    u8 pad_e[2];
    u8 active;
    u8 shown;
    u8 phase;
    u8 pad_13;
};
typedef char DScMgLuigiPenaltySizeMustBe0x14[sizeof(DScMgLuigiPenalty) == 0x14 ? 1 : -1];

struct DScMgLuigiCurtain {
    fx32 x;
    fx32 y;
    fx32 vel_x;
    s32 sound;
    u16 delay;
    u16 count;
    u8 active;
    u8 shown;
    u8 state;
    u8 phase;
};
typedef char DScMgLuigiCurtainSizeMustBe0x18[sizeof(DScMgLuigiCurtain) == 0x18 ? 1 : -1];

struct DScMgLuigiReward {
    fx32 x;
    fx32 y;
    fx32 vel_y;
    u8 pad_c[3];
    u8 timer;
    u8 active;
    u8 phase;
    u8 sparks;
    u8 shown;
};
typedef char DScMgLuigiRewardSizeMustBe0x14[sizeof(DScMgLuigiReward) == 0x14 ? 1 : -1];

struct DScMgLuigiIris {
    fx32 x;
    fx32 y;
    fx32 radius;
    s32 scale;
    u8 active;
    u8 state;
    u8 pad[2];
};
typedef char DScMgLuigiIrisSizeMustBe0x14[sizeof(DScMgLuigiIris) == 0x14 ? 1 : -1];

struct dScMgLuigi_c : dScMgBase_c {
    virtual ~dScMgLuigi_c();
    virtual s32 init_resources();
    virtual void after_cleanup_resources(u32 vf_success);
    virtual s32 behavior();
    virtual s32 render();
    virtual void start_round(int arg);

    enum SceneMode {
        STATE_SETUP = 0,
        STATE_PLACE,
        STEP_PLAY_ROUND,
        STATE_CATCH
    };

    enum WantedPictureState {
        PIC_RESTART = 0,
        PIC_STOP,
        PIC_DRIFT_FIXED,
        PIC_DRIFT_BY_LEVEL,
        PIC_DRIFT_BY_COLUMN,
        PIC_DRIFT_BY_ROW,
        PIC_DRIFT_RANDOM,
        PIC_SWAY,
        PIC_BOUNCE,
        PIC_FLASH
    };

    enum CurtainMode {
        CURTAIN_START = 0,
        CURTAIN_UPDATE,
        CURTAIN_SLOW
    };

    enum CurtainStep {
        CURTAIN_BOUNCE = 0,
        CURTAIN_HOLD,
        CURTAIN_FAST
    };

    enum IrisMode {
        IRIS_HOLD = 0,
        IRIS_GROW,
        IRIS_STOP
    };

    void build_iris_table(int iris_index);
    void iris_stop(int idx);
    void iris_grow(int idx);
    void iris_hold(int idx);
    void update_iris();
    void start_iris();
    void draw_reward();
    void update_reward();
    void start_reward(int picture_index);
    void draw_curtains();
    void curtain_state_slow(int curtain_index);
    void curtain_state_fast(int curtain_index);
    void curtain_state_hold(int curtain_index);
    void curtain_state_bounce(int curtain_index);
    void curtain_update(int i);
    void curtain_start(int curtain_index);
    int curtains_done();
    void reset_curtains();
    void draw_timer();
    void tick_timer();
    void draw_pictures();
    void draw_penalties();
    void update_penalties();
    void add_penalty(int idx);
    void draw_wanted_icon();
    void tick_picture_flash(int idx);
    void move_picture_bounce(int picture_index);
    void move_picture_sway(int idx);
    void move_picture_drift_random(int idx);
    void move_picture_drift_by_row(int idx);
    void move_picture_drift_by_column(int idx);
    void move_picture_drift_by_level(int idx);
    void move_picture_drift_fixed(int idx);
    void wrap_picture(int i);
    void stop_picture(int idx);
    void restart_picture(int idx);
    void update_pictures();
    void begin_catch(int found);
    void check_touch();
    void place_board_layout();
    void place_next_picture();
    void choose_target();
    void choose_board();
    void reset_board();
    void state_catch();
    void run_play();
    void state_place();
    void state_setup();

    static const int PENALTY_NUM = 16;
    DScMgLuigiPenalty m_penalty[PENALTY_NUM];
    DScMgLuigiCurtain m_curtain[2];
    DScMgLuigiReward m_reward;
    DScMgLuigiIris m_iris[1];

    static const int PICTURE_NUM = 120;
    fx32 m_pos_x[PICTURE_NUM];
    fx32 m_pos_y[PICTURE_NUM];
    fx32 m_vel_x[PICTURE_NUM];
    fx32 m_vel_y[PICTURE_NUM];
    s32 m_state;
    u16 m_move_phase[PICTURE_NUM];
    u16 m_blink[PICTURE_NUM];
    u16 m_level_phase[4];
    u16 m_icon_on;
    u16 m_icon_x;
    u16 m_icon_y;
    u16 m_catch_wait;
    s16 m_unused_timer;
    s16 m_unused_count;
    u8 pad_5170[2];
    u16 m_time;

    u16 m_board;
    u16 m_prev_board;
    u8 m_grid[13][9];
    u8 m_col_dir[8];
    u8 m_row_dir[6];
    u8 m_time_tick;
    u8 pad_51fc;
    u8 m_kind[PICTURE_NUM];
    u8 m_started[PICTURE_NUM];
    u8 m_active[PICTURE_NUM];
    u8 m_character[PICTURE_NUM];
    u8 m_shown[PICTURE_NUM];
    u8 m_filled;
    u8 m_target;
    u8 m_clears;
    u8 m_board_pending;
    u8 m_found;
    u8 m_wanted;
};

typedef char DScMgLuigiCSizeMustBe0x545c[sizeof(dScMgLuigi_c) == 0x545c ? 1 : -1];

#endif
