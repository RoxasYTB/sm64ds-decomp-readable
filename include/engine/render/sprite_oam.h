#ifndef OAM_H
#define OAM_H
#include "base_types.h"
struct OamEntry;
struct Mat2x2;
struct OamUnusedArg;
union GXOamAttr;

struct g_oam {
    u8 pad_000[0xa8];
    s32 pad_0a8;
    u8 pad_0ac[0x45b4];
    u8 pad_4660;
    u8 pad_4661[0x23];
    u8 pad_4684;
    u8 pad_4685[0xb];
    u8 pad_4690;
    u8 pad_4691[0x23];
    s32 pad_46b4;
#ifdef __cplusplus

    static u8 get_obj_width(int shape, int size_bits);
    static u8 get_obj_height(int shape, int size_bits);
    static u32 enable_sub_oam(OamUnusedArg*);
    static void Flush();
    static void load();
    static void reset();

    static int load_affine_params(OamEntry* attr, int* count, Mat2x2* mtx);
    static void render(bool draw, OamEntry* obj, int x, int y, int palette, int priority, Mat2x2* mtx);
    static void render(bool, OamEntry*, int, int, int, int, int, int, int, int);
    static OamEntry* render(bool, OamEntry*, int, int, int, int, int, int);
    static void render_sub(OamEntry* data, s32 x, s32 y);
    static void render_sub(OamEntry* data, s32 x, s32 y, s32 palette, s32 priority);

    static int obj_count_main;
    static int cur_affine_set_main;
    static int cur_affine_set_sub;
    static int obj_count_sub;
    static GXOamAttr buffer_main[];
    static GXOamAttr buffer_sub[];

    static OamEntry* g_life_icons[];
    static OamEntry* g_numbers[];
    static OamEntry* g_vs_yellow_numbers[];
    static OamEntry* g_controller_mode_texts[];
    static OamEntry g_touch_mode_text[];
    static OamEntry g_standard_mode_text[];
    static OamEntry g_dual_hand_mode_text[];
    static OamEntry* g_mm_player_icons[];
    static OamEntry* g_mm_vs_player_icons[];
    static OamEntry* g_mm_vs_player_icons_s[];
    static OamEntry* g_mm_star_markers[];
    static OamEntry* g_mm_star_keys[];
    static OamEntry g_health_meter_0;
    static OamEntry g_health_meter_1;
    static OamEntry g_health_meter_2;
    static OamEntry g_health_meter_3;
    static OamEntry g_health_meter_4;
    static OamEntry g_health_meter_5;
    static OamEntry g_health_meter_6;
    static OamEntry g_health_meter_7;
    static OamEntry g_health_meter_8;
    static OamEntry* g_health_meters[];

    static OamEntry* g_mm_cap_icons[];
    static OamEntry* g_mm_vs_cap_icons[];

    static OamEntry g_mm_mario_icon;
    static OamEntry g_mm_mario_w_cap_icon[];
    static OamEntry g_mm_mario_l_cap_icon[];
    static OamEntry g_mm_mario_no_cap_icon[];
    static OamEntry g_mm_luigi_icon;
    static OamEntry g_mm_luigi_w_cap_icon[];
    static OamEntry g_mm_luigi_m_cap_icon[];
    static OamEntry g_mm_luigi_no_cap_icon[];
    static OamEntry g_mm_wario_icon;
    static OamEntry g_mm_wario_no_cap_icon[];
    static OamEntry g_mm_wario_l_cap_icon[];
    static OamEntry g_mm_wario_m_cap_icon[];
    static OamEntry g_mm_yoshi_icon;
    static OamEntry g_mm_yoshi_l_cap_icon[];
    static OamEntry g_mm_yoshi_m_cap_icon[];
    static OamEntry g_mm_yoshi_w_cap_icon[];
    static OamEntry g_times;
    static OamEntry COIN;
    static OamEntry g_power_star;
    static OamEntry g_small_star_empty;
    static OamEntry g_tiny_star;
    static OamEntry g_bouncing_arrow[];

    static OamEntry g_player_select_mario[];
    static OamEntry g_player_select_luigi[];
    static OamEntry g_player_select_wario[];
    static OamEntry g_player_select_yoshi[];
    static OamEntry g_pointer_down;
    static OamEntry g_pointer_right;
    static OamEntry g_arrow_pointing_left;
    static OamEntry g_arrow_pointing_right;
    static OamEntry g_small_arrow_pointing_left;
    static OamEntry g_small_arrow_pointing_right;
    static OamEntry g_pause;
    static OamEntry g_vs_pause;
    static OamEntry g_vs_new_star_appeared;

    static OamEntry g_vs_new_star_appeared_fr;
    static OamEntry g_vs_new_star_appeared_de;
    static OamEntry g_vs_new_star_appeared_it;
    static OamEntry g_vs_new_star_appeared_es;
    static OamEntry g_vs_time;
    static OamEntry g_vs_time_up;

    static OamEntry g_vs_time_fr;
    static OamEntry g_vs_time_de;
    static OamEntry g_vs_time_it;
    static OamEntry g_vs_time_es;
    static OamEntry g_vs_time_up_fr;
    static OamEntry g_vs_time_up_de;
    static OamEntry g_vs_time_up_it;
    static OamEntry g_vs_time_up_es;

    static OamEntry* g_vs_red_numbers[];
    static OamEntry g_vs_get_the_star;
    static OamEntry g_vs_go;
    static OamEntry g_vs_get_the_star_fr;
    static OamEntry g_vs_get_the_star_de;
    static OamEntry g_vs_get_the_star_it;
    static OamEntry g_vs_get_the_star_es;
    static OamEntry g_vs_go_fr;
    static OamEntry g_vs_go_de;
    static OamEntry g_vs_go_it;
    static OamEntry g_vs_go_es;

    static OamEntry g_lc_congratulations;
    static OamEntry g_lc_high_score;
    static OamEntry g_lc_congratulations_fr;
    static OamEntry g_lc_congratulations_de;
    static OamEntry g_lc_congratulations_it;
    static OamEntry g_lc_congratulations_es;
    static OamEntry g_lc_high_score_fr;
    static OamEntry g_lc_high_score_de;
    static OamEntry g_lc_high_score_it;
    static OamEntry g_lc_high_score_es;

    static OamEntry SILVER_STAR;
    static OamEntry g_time;

    static OamEntry g_time_fr_it_es;
    static OamEntry g_minutes;
    static OamEntry g_seconds;
    static OamEntry RED_COIN;
    static OamEntry g_health_meter_bg;

    static OamEntry* g_health_meters_es[];
    static OamEntry* g_health_meters_fr_it[];
    static OamEntry g_health_meter_bg_es;
    static OamEntry g_health_meter_bg_fr_it;
    static OamEntry g_mm_small_star;
    static OamEntry g_mm_arrow;
    static OamEntry g_mm_red_coin;
    static OamEntry g_mm_spike_bomb;
    static OamEntry g_cam_button_l;
    static OamEntry g_cam_button_l_pressed;
    static OamEntry g_cam_button_r;
    static OamEntry g_cam_button_r_pressed;
    static OamEntry g_s_cam_button_l;
    static OamEntry g_s_cam_button_l_pressed;
    static OamEntry g_s_cam_button_r;
    static OamEntry g_s_cam_button_r_pressed;
    static OamEntry g_cam_zoom_button;
    static OamEntry g_cam_zoom_button_pressed;
    static OamEntry g_s_cam_zoom_button;
    static OamEntry g_s_cam_zoom_button_pressed;
#endif
};

#endif
