#ifndef OAM_H
#define OAM_H
#include "base_types.h"
struct OamAttr;
struct Matrix2x2;
struct OamTmp;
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
    static u32 enable_sub_oam(OamTmp*);
    static void Flush();
    static void Load();
    static void Reset();

    static int load_affine_params(OamAttr* attr, int* count, Matrix2x2* mtx);
    static void Render(bool draw, OamAttr* obj, int x, int y, int palette, int priority, Matrix2x2* mtx);
    static void Render(bool, OamAttr*, int, int, int, int, int, int, int, int);
    static OamAttr* Render(bool, OamAttr*, int, int, int, int, int, int);
    static void render_sub(OamAttr* data, s32 x, s32 y);
    static void render_sub(OamAttr* data, s32 x, s32 y, s32 palette, s32 priority);

    static int obj_count_main;
    static int cur_affine_set_main;
    static int cur_affine_set_sub;
    static int obj_count_sub;
    static GXOamAttr buffer_main[];
    static GXOamAttr buffer_sub[];

    static OamAttr* g_life_icons[];
    static OamAttr* g_numbers[];
    static OamAttr* g_vs_yellow_numbers[];
    static OamAttr* g_controller_mode_texts[];
    static OamAttr g_touch_mode_text[];
    static OamAttr g_standard_mode_text[];
    static OamAttr g_dual_hand_mode_text[];
    static OamAttr* g_mm_player_icons[];
    static OamAttr* g_mm_vs_player_icons[];
    static OamAttr* g_mm_vs_player_icons_s[];
    static OamAttr* g_mm_star_markers[];
    static OamAttr* g_mm_star_keys[];
    static OamAttr g_health_meter_0;
    static OamAttr g_health_meter_1;
    static OamAttr g_health_meter_2;
    static OamAttr g_health_meter_3;
    static OamAttr g_health_meter_4;
    static OamAttr g_health_meter_5;
    static OamAttr g_health_meter_6;
    static OamAttr g_health_meter_7;
    static OamAttr g_health_meter_8;
    static OamAttr* g_health_meters[];

    static OamAttr* g_mm_cap_icons[];
    static OamAttr* g_mm_vs_cap_icons[];

    static OamAttr g_mm_mario_icon;
    static OamAttr g_mm_mario_w_cap_icon[];
    static OamAttr g_mm_mario_l_cap_icon[];
    static OamAttr g_mm_mario_no_cap_icon[];
    static OamAttr g_mm_luigi_icon;
    static OamAttr g_mm_luigi_w_cap_icon[];
    static OamAttr g_mm_luigi_m_cap_icon[];
    static OamAttr g_mm_luigi_no_cap_icon[];
    static OamAttr g_mm_wario_icon;
    static OamAttr g_mm_wario_no_cap_icon[];
    static OamAttr g_mm_wario_l_cap_icon[];
    static OamAttr g_mm_wario_m_cap_icon[];
    static OamAttr g_mm_yoshi_icon;
    static OamAttr g_mm_yoshi_l_cap_icon[];
    static OamAttr g_mm_yoshi_m_cap_icon[];
    static OamAttr g_mm_yoshi_w_cap_icon[];
    static OamAttr g_times;
    static OamAttr COIN;
    static OamAttr g_power_star;
    static OamAttr g_small_star_empty;
    static OamAttr g_tiny_star;
    static OamAttr g_bouncing_arrow[];

    static OamAttr g_player_select_mario[];
    static OamAttr g_player_select_luigi[];
    static OamAttr g_player_select_wario[];
    static OamAttr g_player_select_yoshi[];
    static OamAttr g_pointer_down;
    static OamAttr g_pointer_right;
    static OamAttr g_arrow_pointing_left;
    static OamAttr g_arrow_pointing_right;
    static OamAttr g_small_arrow_pointing_left;
    static OamAttr g_small_arrow_pointing_right;
    static OamAttr g_pause;
    static OamAttr g_vs_pause;
    static OamAttr g_vs_new_star_appeared;

    static OamAttr g_vs_new_star_appeared_fr;
    static OamAttr g_vs_new_star_appeared_de;
    static OamAttr g_vs_new_star_appeared_it;
    static OamAttr g_vs_new_star_appeared_es;
    static OamAttr g_vs_time;
    static OamAttr g_vs_time_up;

    static OamAttr g_vs_time_fr;
    static OamAttr g_vs_time_de;
    static OamAttr g_vs_time_it;
    static OamAttr g_vs_time_es;
    static OamAttr g_vs_time_up_fr;
    static OamAttr g_vs_time_up_de;
    static OamAttr g_vs_time_up_it;
    static OamAttr g_vs_time_up_es;

    static OamAttr* g_vs_red_numbers[];
    static OamAttr g_vs_get_the_star;
    static OamAttr g_vs_go;
    static OamAttr g_vs_get_the_star_fr;
    static OamAttr g_vs_get_the_star_de;
    static OamAttr g_vs_get_the_star_it;
    static OamAttr g_vs_get_the_star_es;
    static OamAttr g_vs_go_fr;
    static OamAttr g_vs_go_de;
    static OamAttr g_vs_go_it;
    static OamAttr g_vs_go_es;

    static OamAttr g_lc_congratulations;
    static OamAttr g_lc_high_score;
    static OamAttr g_lc_congratulations_fr;
    static OamAttr g_lc_congratulations_de;
    static OamAttr g_lc_congratulations_it;
    static OamAttr g_lc_congratulations_es;
    static OamAttr g_lc_high_score_fr;
    static OamAttr g_lc_high_score_de;
    static OamAttr g_lc_high_score_it;
    static OamAttr g_lc_high_score_es;

    static OamAttr SILVER_STAR;
    static OamAttr g_time;

    static OamAttr g_time_fr_it_es;
    static OamAttr g_minutes;
    static OamAttr g_seconds;
    static OamAttr RED_COIN;
    static OamAttr g_health_meter_bg;

    static OamAttr* g_health_meters_es[];
    static OamAttr* g_health_meters_fr_it[];
    static OamAttr g_health_meter_bg_es;
    static OamAttr g_health_meter_bg_fr_it;
    static OamAttr g_mm_small_star;
    static OamAttr g_mm_arrow;
    static OamAttr g_mm_red_coin;
    static OamAttr g_mm_spike_bomb;
    static OamAttr g_cam_button_l;
    static OamAttr g_cam_button_l_pressed;
    static OamAttr g_cam_button_r;
    static OamAttr g_cam_button_r_pressed;
    static OamAttr g_s_cam_button_l;
    static OamAttr g_s_cam_button_l_pressed;
    static OamAttr g_s_cam_button_r;
    static OamAttr g_s_cam_button_r_pressed;
    static OamAttr g_cam_zoom_button;
    static OamAttr g_cam_zoom_button_pressed;
    static OamAttr g_s_cam_zoom_button;
    static OamAttr g_s_cam_zoom_button_pressed;
#endif
};

#endif
