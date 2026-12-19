#ifndef DMAP_C_H
#define DMAP_C_H

#include "base_types.h"
#include "game/framework/process_base.h"

struct dMap_c : dBase_c {
    s32 m_bg_matrix_a;
    s32 m_bg_matrix_b;
    s32 m_bg_matrix_c;
    s32 m_bg_matrix_d;
    s32 m_map_center_x;
    s32 m_map_center_y;
    u8  pad_068[0x8];
    s32 m_player_icon_x[4];
    s32 m_player_icon_y[4];

    s32 m_unused_word0;
    s32 m_unused_word1;
    s32 m_unused_word2;
    s32 m_unused_word3;
    s32 m_star_icon_x[12];
    s32 m_star_icon_y[12];
    s32 m_cap_icon_x[9];
    s32 m_cap_icon_y[9];
    u8  pad_148[0x30];
    s32 m_star_key_icon_x;
    s32 m_star_key_icon_y;
    s32 m_spike_bomb_icon_x[8];
    s32 m_spike_bomb_icon_y[8];
    u8  pad_1c0[0x14];
    s32 m_scale;
    s32 m_map_width;
    s32 m_map_center_offset;

    Vector3 m_map_origin;
    s32 m_unused_map_word;
    s32 m_current_scale;

    Vector3 m_map_center_world;

    s32 m_arrow_matrix_a;
    s32 m_arrow_matrix_b;
    s32 m_arrow_matrix_c;
    s32 m_arrow_matrix_d;
    s32 m_arrow_scale;
    s32 m_target_inv_scale;
    s32 m_inv_scale;
    s16 m_angle;
    s8 m_player_map_i_ds[4];
    s8 m_star_map_i_ds[12];

    u8 m_star_icon_anim_frame[12];
    s8 m_cap_map_i_ds[9];
    u8  pad_243[0x5];
    s8 m_star_key_map_id;
    s8 m_spike_bomb_map_i_ds[8];
    u8 m_arrow_type;
    u8  pad_252[0x2];
    u8 m_touch_circle_timer;
    u8 m_in_intro_cutscene;

    u8 m_star_key_blink_timer;

    virtual ~dMap_c();

    int Behavior();
    static void fix_thi_painting_room_pos(Vector3 & v_);
    static void update_level_specific();
    static void get_pos_on_minimap(Vector3 *, Vector3 *, fx32, short, Vector3 *);
    static void get_pos_from_minimap_pos(Vector3 &, Vector3 &, fx32, short, Vector3 &);
    int init_resources();
    int Render();
    s32 cleanup_resources();
    void on_pending_destroy();
};

typedef char MinimapSizeMustBe0x258[sizeof(dMap_c) == 0x258 ? 1 : -1];

#endif
