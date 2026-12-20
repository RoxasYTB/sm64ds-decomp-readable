enum DMeterCAssetId {
    ASSET_D_2D_BTM_ICON_NCG_BIN = 0x0229,
    ASSET_D_2D_BTM_ICON_NCL_BIN = 0x022a,
    ASSET_D_2D_CMN_ICON_E_NCG_BIN = 0x0269,
    ASSET_D_2D_CMN_ICON_F_NCG_BIN = 0x026a,
    ASSET_D_2D_CMN_ICON_G_NCG_BIN = 0x026c,
    ASSET_D_2D_CMN_ICON_I_NCG_BIN = 0x026e,
    ASSET_D_2D_CMN_ICON_S_NCG_BIN = 0x0270,
    ASSET_D_2D_UPR_ICON_P_NCL_BIN = 0x980f
};

#define HEALTH_METER_IDLE          0
#define HEALTH_METER_SHOW          1
#define HEALTH_METER_WAIT_COUNTERS 2
#define HEALTH_METER_SPEND_LIFE    3
#define HEALTH_METER_HIDE          4
#define HEALTH_METER_HIDE_FOR_STAR 5
#define HEALTH_METER_STAR_HIDDEN   6

#define METER_FULL_HEALTH 8

#define METER_DIGIT_WIDTH      9
#define METER_NUM_DIGITS       3
#define METER_TWO_DIGITS_MAX   99
#define METER_ONE_DIGIT_MAX    9
#define METER_DIGIT_Y          2
#define METER_ICON_Y           10
#define METER_ICON_WIDTH       16
#define METER_LIFE_DIGITS_X    0x18
#define METER_ICON_ROW_X       0x10
#define METER_RED_COIN_STEP    0xb
#define METER_RED_COIN_Y_LOWERED 0x1c
#define METER_SILVER_STAR_STEP 0x11
#define METER_LIFE_X           0x10
#define METER_LIFE_HIDDEN_X    (-0x3A)
#define METER_LIFE_OUT_X       (-0x38)
#define METER_STAR_X           0xF0
#define METER_STAR_OFFSCREEN_X 0x120
#define METER_SLIDE_STEP       4
#define METER_COUNTER_FLAG_LIFE 1
#define METER_COUNTER_FLAG_STAR 2
#define METER_HEALTH_X         0x80
#define METER_HEALTH_Y_RESTING 0x19
#define METER_HEALTH_Y_HIDDEN  (-0x18)
#define METER_HEALTH_Y_HIT     0x39
#define METER_HEALTH_TICK_FRAMES        30
#define METER_HEALTH_RECOVER_TICK_FRAMES 16
#define METER_HEALTH_HIT_HOLD_FRAMES    90
#define METER_HEALTH_HOLD_FRAMES        60
#define METER_VS_TIMER_START   30
#define METER_VS_TICK_FRAMES   180
#define METER_VS_TIME_UP_FRAMES 60
#define METER_VS_LAST_UNITS    3
#define METER_VS_WARNING_UNITS 5
#define METER_VS_WARNING_PALETTE 0xb
#define METER_VS_TIMER_Y_START 10
#define METER_VS_TIMER_Y_SLIDE_END 0x30
#define METER_VS_TIMER_Y_FINAL 0x38
#define METER_VS_CAPTION_X     0x84
#define METER_VS_CAPTION_Y     9
#define METER_VS_TENS_X        0x74
#define METER_VS_ONES_X        0x84
#define METER_VS_SINGLE_DIGIT_X 0x7c
#define METER_VS_TIME_UP_X     0x80

#define METER_ICON_BANK_OFFSET 0x2000
#define METER_CMN_PLTT_SIZE    0x120
#define METER_SCREEN_PLTT_SIZE 0xE0
#define METER_LEVEL_CLEAR_STEP_MENU 3

#define METER_CAM_L_LEFT_X     0x19
#define METER_CAM_L_RIGHT_X    0xbf
#define METER_CAM_R_LEFT_X     0x41
#define METER_CAM_R_RIGHT_X    0xe7
#define METER_CAM_ROW_Y        0xa5
#define METER_CAM_S_ROW_Y      0xad
#define METER_CAM_ZOOM_ROW_Y_DUAL 0x85
#define METER_CLOCK_TICKS_PER_MS 33514
#define METER_CLOCK_TICKS_PER_SECOND 33514000

#include "menu/hud/power_meter.h"
#include "game/stage/area_ids.h"
#include "engine/render/sprite_oam.h"
#include "nitro/gx/gx_vram_load.h"
#include "game/stage/course_timer.h"
#include "game/game_decls.h"
#include "engine/display/fader_brightness.h"
#include "base_types.h"
#include "game/player/player_decls.h"
#include "game/player/player_actor.h"
#include "game/camera/camera.h"
#include "game/stage/stage_scene.h"
#include "game/player/player_controls.h"
#include "engine/save/save_file.h"
#include "engine/input/controller_state.h"
#include "audio/sound_player.h"
#include "game/actor/spawn_params.h"
#include "game/stage/stage_events.h"
#include "nitro/gx/gx_background_control.h"
#include "engine/link/wireless_session.h"
#include "audio/sound_ids.h"
#include "menu/message/language_ids.h"
#include "menu/hud/power_meter_ids.h"
#include "nitro/pad/pad_input.h"
#include "nitro/hw/io_registers.h"

#define ASSET_D_2D_BATTLE_BTM_ICON_NCG_BIN   0x8000
#define ASSET_D_2D_BATTLE_BTM_ICON_NCL_BIN   0x8001
#define ASSET_D_2D_BATTLE_CMN_ICON_NCL_BIN   0x8002
#define ASSET_D_2D_BATTLE_UPR_ICON_NCL_BIN   0x8003
#define ASSET_D_2D_BATTLE_CMN_ICON_E_NCG_BIN 0xa003
#define ASSET_D_2D_BATTLE_UPR_ICON_E_NCG_BIN 0xa007
#define ASSET_D_2D_CMN_ICON_E_NCL_BIN        0xa00a
#define ASSET_D_2D_UPR_ICON_E_NCG_BIN        0xa00e
#define ASSET_D_2D_BATTLE_CMN_ICON_F_NCG_BIN 0xa403
#define ASSET_D_2D_BATTLE_UPR_ICON_F_NCG_BIN 0xa407
#define ASSET_D_2D_CMN_ICON_F_NCL_BIN        0xa40a
#define ASSET_D_2D_UPR_ICON_F_NCG_BIN        0xa40e
#define ASSET_D_2D_BATTLE_CMN_ICON_G_NCG_BIN 0xa803
#define ASSET_D_2D_BATTLE_UPR_ICON_G_NCG_BIN 0xa807
#define ASSET_D_2D_CMN_ICON_G_NCL_BIN        0xa80a
#define ASSET_D_2D_UPR_ICON_G_NCG_BIN        0xa80e
#define ASSET_D_2D_BATTLE_CMN_ICON_I_NCG_BIN 0xac03
#define ASSET_D_2D_BATTLE_UPR_ICON_I_NCG_BIN 0xac07
#define ASSET_D_2D_CMN_ICON_I_NCL_BIN        0xac0a
#define ASSET_D_2D_UPR_ICON_I_NCG_BIN        0xac0e
#define ASSET_D_2D_BATTLE_CMN_ICON_S_NCG_BIN 0xb003
#define ASSET_D_2D_BATTLE_UPR_ICON_S_NCG_BIN 0xb007
#define ASSET_D_2D_CMN_ICON_S_NCL_BIN        0xb00a
#define ASSET_D_2D_UPR_ICON_S_NCG_BIN        0xb00e

struct OamEntry;
struct Mat2x2;

extern "C" {
extern unsigned char g_show_race_timer;
extern CourseTimer g_race_timer;
extern unsigned char g_local_player_id;
extern unsigned char g_meter_counter_slide_state;
extern signed char g_num_lives;
struct OamEntry;
extern daPly_c* g_players[];
extern u8 g_zoom_button_active_timer;
extern dCamera_c* g_camera;
extern PadInputState g_controller_inputs[];
extern int g_frame_step;
extern u32 g_next_actor_update_mask;
extern u8 g_msg_box_open;
extern signed char g_num_stage_stars[];
extern unsigned char g_game_mode;
extern unsigned char g_prev_return_state;
extern unsigned char g_new_star_collected;
extern unsigned char g_level_clear_step;
extern int g_global_timer;
extern signed char g_num_red_coins[];
extern signed char g_current_sublevel;
extern int sublevel_to_level(int i);
extern unsigned char g_game_paused;
extern unsigned char g_level_clear_screen_active;
extern unsigned char g_vs_exit_screen_active;
extern unsigned char g_game_over_screen_active;
extern int get_owner_language(void);

extern unsigned char g_vs_countdown_number;
extern unsigned short g_vs_timer_tick_timer;
extern unsigned char g_sub_screen_layers;
extern unsigned char g_meter_shown_health;
extern unsigned char g_show_touch_screen_arrows;
extern dFdBrightness_c* g_scene_fader;
void* load_file(int handle);
void decompress_lz16(void* src, void* dst);
void deallocate(void* handle);
}
extern unsigned char count_stars(void);

static inline int IsVsMode(void)
{
    return g_game_mode == 1;
}

static inline int star_count_visible(void)
{
    if (g_new_star_collected != 0) {
        if (g_level_clear_step == METER_LEVEL_CLEAR_STEP_MENU && (g_global_timer & 0x18) == 0)
            return 0;
        return 1;
    }
    return 1;
}

dMeter_c* d_meter_c_class_init()
{
    return new dMeter_c();
}

extern "C" BaseSpawnInfo<dMeter_c> g_profile_meter = {
    d_meter_c_class_init,
    0x014e,
    0x014e,
};

extern "C" volatile unsigned short g_meter_decimal_divisors[4] = { 100, 10, 1, 0 };

OamEntry* g_oam::g_health_meters[9] = {
    &g_oam::g_health_meter_0, &g_oam::g_health_meter_1, &g_oam::g_health_meter_2,
    &g_oam::g_health_meter_3, &g_oam::g_health_meter_4, &g_oam::g_health_meter_5,
    &g_oam::g_health_meter_6, &g_oam::g_health_meter_7, &g_oam::g_health_meter_8,
};

extern "C" {
extern OamEntry g_health_meter_es0;
extern OamEntry g_health_meter_es1;
extern OamEntry g_health_meter_es2;
extern OamEntry g_health_meter_es3;
extern OamEntry g_health_meter_es4;
extern OamEntry g_health_meter_es5;
extern OamEntry g_health_meter_es6;
extern OamEntry g_health_meter_es7;
extern OamEntry g_health_meter_es8;
extern OamEntry g_health_meter_fr_it0;
extern OamEntry g_health_meter_fr_it1;
extern OamEntry g_health_meter_fr_it2;
extern OamEntry g_health_meter_fr_it3;
extern OamEntry g_health_meter_fr_it4;
extern OamEntry g_health_meter_fr_it5;
extern OamEntry g_health_meter_fr_it6;
extern OamEntry g_health_meter_fr_it7;
extern OamEntry g_health_meter_fr_it8;
}

OamEntry* g_oam::g_health_meters_es[9] = {
    &g_health_meter_es0, &g_health_meter_es1, &g_health_meter_es2, &g_health_meter_es3, &g_health_meter_es4,
    &g_health_meter_es5, &g_health_meter_es6, &g_health_meter_es7, &g_health_meter_es8,
};

OamEntry* g_oam::g_health_meters_fr_it[9] = {
    &g_health_meter_fr_it0, &g_health_meter_fr_it1, &g_health_meter_fr_it2,
    &g_health_meter_fr_it3, &g_health_meter_fr_it4, &g_health_meter_fr_it5,
    &g_health_meter_fr_it6, &g_health_meter_fr_it7, &g_health_meter_fr_it8,
};

extern "C" int g_health_meter_palette_offsets[9] = {
    0x30, 0x30, 0x30, 0x20, 0x20, 0x10, 0x10, 0, 0,
};

extern "C" short g_health_meter_palettes[64] = {
    0x2ebf, 0x29f1, 0x2884, 0x3cc3, 0x60c1, 0x6ce1, 0x5942, 0x7d01, 0x6d61, 0x7d61, 0x79a1, 0x7e01, 0x7e61,
    0x7ec1, 0x7fe5, 0x7fec, 0x2ebf, 0x29aa, 0x04e1, 0x0501, 0x0541, 0x09a2, 0x0e23, 0x0681, 0x0aa4, 0x06e1,
    0x0b22, 0x0761, 0x07a1, 0x07c1, 0x07e1, 0x1b87, 0x2ebf, 0x1d6d, 0x0464, 0x0485, 0x04a6, 0x04c7, 0x04e9,
    0x052a, 0x096d, 0x0dd1, 0x0eb6, 0x0b39, 0x0b9c, 0x07bd, 0x07de, 0x07ff, 0x2ebf, 0x256c, 0x0423, 0x0425,
    0x0426, 0x0826, 0x0428, 0x082a, 0x042d, 0x084d, 0x0432, 0x1095, 0x043b, 0x149b, 0x14bf, 0x18df,
};

int dMeter_c::init_resources()
{
    if (IsVsMode()) {
        void* h;
        if (get_owner_language() == OWNER_LANGUAGE_SPANISH) {
            h = load_file(ASSET_D_2D_BATTLE_CMN_ICON_S_NCG_BIN);
            decompress_lz16(h, G2_GetOBJCharPtr());
            decompress_lz16(h, G2S_GetOBJCharPtr());
            deallocate(h);
            h = load_file(ASSET_D_2D_BATTLE_UPR_ICON_S_NCG_BIN);
            decompress_lz16(h, (u8*)G2_GetOBJCharPtr() + METER_ICON_BANK_OFFSET);
            deallocate(h);
        } else if (get_owner_language() == OWNER_LANGUAGE_ITALIAN) {
            h = load_file(ASSET_D_2D_BATTLE_CMN_ICON_I_NCG_BIN);
            decompress_lz16(h, G2_GetOBJCharPtr());
            decompress_lz16(h, G2S_GetOBJCharPtr());
            deallocate(h);
            h = load_file(ASSET_D_2D_BATTLE_UPR_ICON_I_NCG_BIN);
            decompress_lz16(h, (u8*)G2_GetOBJCharPtr() + METER_ICON_BANK_OFFSET);
            deallocate(h);
        } else if (get_owner_language() == OWNER_LANGUAGE_GERMAN) {
            h = load_file(ASSET_D_2D_BATTLE_CMN_ICON_G_NCG_BIN);
            decompress_lz16(h, G2_GetOBJCharPtr());
            decompress_lz16(h, G2S_GetOBJCharPtr());
            deallocate(h);
            h = load_file(ASSET_D_2D_BATTLE_UPR_ICON_G_NCG_BIN);
            decompress_lz16(h, (u8*)G2_GetOBJCharPtr() + METER_ICON_BANK_OFFSET);
            deallocate(h);
        } else if (get_owner_language() == OWNER_LANGUAGE_FRENCH) {
            h = load_file(ASSET_D_2D_BATTLE_CMN_ICON_F_NCG_BIN);
            decompress_lz16(h, G2_GetOBJCharPtr());
            decompress_lz16(h, G2S_GetOBJCharPtr());
            deallocate(h);
            h = load_file(ASSET_D_2D_BATTLE_UPR_ICON_F_NCG_BIN);
            decompress_lz16(h, (u8*)G2_GetOBJCharPtr() + METER_ICON_BANK_OFFSET);
            deallocate(h);
        } else {
            h = load_file(ASSET_D_2D_BATTLE_CMN_ICON_E_NCG_BIN);
            decompress_lz16(h, G2_GetOBJCharPtr());
            decompress_lz16(h, G2S_GetOBJCharPtr());
            deallocate(h);
            h = load_file(ASSET_D_2D_BATTLE_UPR_ICON_E_NCG_BIN);
            decompress_lz16(h, (u8*)G2_GetOBJCharPtr() + METER_ICON_BANK_OFFSET);
            deallocate(h);
        }
        h = load_file(ASSET_D_2D_BATTLE_BTM_ICON_NCG_BIN);
        decompress_lz16(h, (u8*)G2S_GetOBJCharPtr() + METER_ICON_BANK_OFFSET);
        deallocate(h);
        h = load_file(ASSET_D_2D_BATTLE_CMN_ICON_NCL_BIN);
        GX_LoadOBJPltt(h, 0, METER_CMN_PLTT_SIZE);
        GXS_LoadOBJPltt(h, 0, METER_CMN_PLTT_SIZE);
        deallocate(h);
        h = load_file(ASSET_D_2D_BATTLE_UPR_ICON_NCL_BIN);
        GX_LoadOBJPltt(h, METER_CMN_PLTT_SIZE, METER_SCREEN_PLTT_SIZE);
        deallocate(h);
        h = load_file(ASSET_D_2D_BATTLE_BTM_ICON_NCL_BIN);
        GXS_LoadOBJPltt(h, METER_CMN_PLTT_SIZE, METER_SCREEN_PLTT_SIZE);
        deallocate(h);
    } else {
        void* h;
        if (get_owner_language() == OWNER_LANGUAGE_SPANISH)
            h = load_file(ASSET_D_2D_CMN_ICON_S_NCG_BIN);
        else if (get_owner_language() == OWNER_LANGUAGE_ITALIAN)
            h = load_file(ASSET_D_2D_CMN_ICON_I_NCG_BIN);
        else if (get_owner_language() == OWNER_LANGUAGE_GERMAN)
            h = load_file(ASSET_D_2D_CMN_ICON_G_NCG_BIN);
        else if (get_owner_language() == OWNER_LANGUAGE_FRENCH)
            h = load_file(ASSET_D_2D_CMN_ICON_F_NCG_BIN);
        else
            h = load_file(ASSET_D_2D_CMN_ICON_E_NCG_BIN);
        decompress_lz16(h, G2_GetOBJCharPtr());
        decompress_lz16(h, G2S_GetOBJCharPtr());
        deallocate(h);
        if (get_owner_language() == OWNER_LANGUAGE_SPANISH)
            h = load_file(ASSET_D_2D_UPR_ICON_S_NCG_BIN);
        else if (get_owner_language() == OWNER_LANGUAGE_ITALIAN)
            h = load_file(ASSET_D_2D_UPR_ICON_I_NCG_BIN);
        else if (get_owner_language() == OWNER_LANGUAGE_GERMAN)
            h = load_file(ASSET_D_2D_UPR_ICON_G_NCG_BIN);
        else if (get_owner_language() == OWNER_LANGUAGE_FRENCH)
            h = load_file(ASSET_D_2D_UPR_ICON_F_NCG_BIN);
        else
            h = load_file(ASSET_D_2D_UPR_ICON_E_NCG_BIN);
        decompress_lz16(h, (u8*)G2_GetOBJCharPtr() + METER_ICON_BANK_OFFSET);
        deallocate(h);
        h = load_file(ASSET_D_2D_BTM_ICON_NCG_BIN);
        decompress_lz16(h, (u8*)G2S_GetOBJCharPtr() + METER_ICON_BANK_OFFSET);
        deallocate(h);
        if (get_owner_language() == OWNER_LANGUAGE_SPANISH)
            h = load_file(ASSET_D_2D_CMN_ICON_S_NCL_BIN);
        else if (get_owner_language() == OWNER_LANGUAGE_ITALIAN)
            h = load_file(ASSET_D_2D_CMN_ICON_I_NCL_BIN);
        else if (get_owner_language() == OWNER_LANGUAGE_GERMAN)
            h = load_file(ASSET_D_2D_CMN_ICON_G_NCL_BIN);
        else if (get_owner_language() == OWNER_LANGUAGE_FRENCH)
            h = load_file(ASSET_D_2D_CMN_ICON_F_NCL_BIN);
        else
            h = load_file(ASSET_D_2D_CMN_ICON_E_NCL_BIN);
        GX_LoadOBJPltt(h, 0, METER_CMN_PLTT_SIZE);
        GXS_LoadOBJPltt(h, 0, METER_CMN_PLTT_SIZE);
        deallocate(h);
        h = load_file(ASSET_D_2D_UPR_ICON_P_NCL_BIN);
        GX_LoadOBJPltt(h, METER_CMN_PLTT_SIZE, METER_SCREEN_PLTT_SIZE);
        deallocate(h);
        h = load_file(ASSET_D_2D_BTM_ICON_NCL_BIN);
        GXS_LoadOBJPltt(h, METER_CMN_PLTT_SIZE, METER_SCREEN_PLTT_SIZE);
        deallocate(h);
    }

    m_unused_vs_count = 0;
    m_unused_vs_tick_timer = METER_VS_TICK_FRAMES;
    m_vs_timer_y = METER_VS_TIMER_Y_START;
    if (IsVsMode()) {
        if (g_current_sublevel == SUBLEVEL_VS_MAIN)
            m_vs_timer = METER_VS_TIMER_START;
        else if (g_current_sublevel == SUBLEVEL_VS_ISLAND)

            *(u16*)&m_vs_timer = METER_VS_TIMER_START;
        else
            m_vs_timer = METER_VS_TIMER_START;
    } else {
        m_vs_timer = METER_VS_TIMER_START;
    }

    g_vs_timer_tick_timer = METER_VS_TICK_FRAMES;
    g_show_race_timer = 0;
    g_meter_shown_health = g_players[g_local_player_id]->get_health();
    if (g_meter_shown_health == METER_FULL_HEALTH) {
        m_health_meter_y = METER_HEALTH_Y_HIDDEN;
        m_unused_health_flag = 0;
        m_health_meter_state = HEALTH_METER_IDLE;
    } else {
        m_health_meter_y = 0x18;
        m_health_meter_state = HEALTH_METER_SHOW;
    }

    int star_digits_width = 0;
    if (!IsVsMode()) {
        int n = count_stars();
        if (n > METER_TWO_DIGITS_MAX)
            star_digits_width = METER_DIGIT_WIDTH * METER_NUM_DIGITS;
        else if (n > METER_ONE_DIGIT_MAX)
            star_digits_width = METER_DIGIT_WIDTH * 2;
        else
            star_digits_width = METER_DIGIT_WIDTH;
    }

    if (IsVsMode()) {
        g_meter_counter_slide_state = COUNTER_SLIDE_IDLE;
        m_life_count_x = METER_LIFE_X;
        m_star_count_x = METER_STAR_X;
        m_star_count_slide_in = 0;
    } else if (!(g_save_block.file.event_flags & FILE_EVENT_INTRO_DONE)) {
        g_meter_counter_slide_state = COUNTER_SLIDE_RETURN;
        m_life_count_x = METER_LIFE_HIDDEN_X;
        m_star_count_x = (s16)(star_digits_width + METER_STAR_OFFSCREEN_X);
        m_star_count_slide_in = 1;
    } else if (g_prev_return_state == LEVEL_RETURN_DEATH) {
        g_meter_counter_slide_state = COUNTER_SLIDE_HIDDEN;
        m_life_count_x = METER_LIFE_HIDDEN_X;
        m_star_count_x = METER_STAR_X;
        m_star_count_slide_in = 0;
    } else if (g_prev_return_state == LEVEL_RETURN_EXIT) {
        g_meter_counter_slide_state = COUNTER_SLIDE_START_IN;
        m_life_count_x = METER_LIFE_HIDDEN_X;
        m_star_count_x = (s16)(star_digits_width + METER_STAR_OFFSCREEN_X);
        m_star_count_slide_in = 0;
    } else {
        g_meter_counter_slide_state = COUNTER_SLIDE_IDLE;
        m_life_count_x = METER_LIFE_X;
        m_star_count_x = METER_STAR_X;
        m_star_count_slide_in = 0;
    }

    clear_link_errors();
    return 1;
}

int dMeter_c::behavior()
{
    int vs;

    if (g_scene_fader->is_at_start() == 0
        || ((vs = IsVsMode()) == 0 && (g_save_block.file.event_flags & FILE_EVENT_INTRO_DONE) == 0))
        return 1;
    if (vs != 0) {
        update_vs_timer();
    } else {
        int flags;
        int n;

        update_health_meter();
        n = count_stars();
        flags = 0;
        if (n > METER_TWO_DIGITS_MAX)
            n = METER_DIGIT_WIDTH * METER_NUM_DIGITS;
        else if (n > METER_ONE_DIGIT_MAX)
            n = METER_DIGIT_WIDTH * 2;
        else
            n = METER_DIGIT_WIDTH;

        switch (g_meter_counter_slide_state) {
            case COUNTER_SLIDE_START_IN:
                g_meter_counter_slide_state = COUNTER_SLIDE_IN;
                break;
            case COUNTER_SLIDE_IN:
                if (m_life_count_x >= METER_LIFE_X) {
                    m_life_count_x = METER_LIFE_X;
                    flags = METER_COUNTER_FLAG_LIFE;
                } else {
                    m_life_count_x += METER_SLIDE_STEP;
                }
                if (g_prev_return_state == LEVEL_RETURN_EXIT) {
                    if (m_star_count_x <= METER_STAR_X) {
                        m_star_count_x = METER_STAR_X;
                        flags |= METER_COUNTER_FLAG_STAR;
                    } else {
                        m_star_count_x -= METER_SLIDE_STEP;
                    }
                } else {
                    flags |= METER_COUNTER_FLAG_STAR;
                }
                if (flags == (METER_COUNTER_FLAG_LIFE | METER_COUNTER_FLAG_STAR))
                    g_meter_counter_slide_state = COUNTER_SLIDE_SHOWN;
                break;
            case COUNTER_SLIDE_OUT:
                if (m_health_meter_hold_timer == 0) {
                    if (m_life_count_x < METER_LIFE_OUT_X) {
                        flags = METER_COUNTER_FLAG_LIFE;
                    } else {
                        m_life_count_x -= METER_SLIDE_STEP;
                    }
                    if (g_prev_return_state == LEVEL_RETURN_EXIT) {
                        if (m_star_count_x <= n + METER_STAR_OFFSCREEN_X) {
                            m_star_count_x += METER_SLIDE_STEP;
                        } else {
                            flags |= METER_COUNTER_FLAG_STAR;
                        }
                    } else {
                        flags |= METER_COUNTER_FLAG_STAR;
                    }
                    if (flags == (METER_COUNTER_FLAG_LIFE | METER_COUNTER_FLAG_STAR))
                        g_meter_counter_slide_state = COUNTER_SLIDE_RETURN;
                }
                break;
            case COUNTER_SLIDE_RETURN:
                if (m_life_count_x >= METER_LIFE_X) {
                    m_life_count_x = METER_LIFE_X;
                    flags = METER_COUNTER_FLAG_LIFE;
                } else {
                    m_life_count_x += METER_SLIDE_STEP;
                }
                if (g_prev_return_state == LEVEL_RETURN_EXIT || m_star_count_slide_in != 0) {
                    if (m_star_count_x <= METER_STAR_X) {
                        m_star_count_x = METER_STAR_X;
                        flags |= METER_COUNTER_FLAG_STAR;
                    } else {
                        m_star_count_x -= METER_SLIDE_STEP;
                    }
                } else {
                    flags |= METER_COUNTER_FLAG_STAR;
                }
                if (flags == (METER_COUNTER_FLAG_LIFE | METER_COUNTER_FLAG_STAR)) {
                    g_meter_counter_slide_state = COUNTER_SLIDE_IDLE;
                    m_star_count_slide_in = 0;
                }
                break;
        }
    }
    return 1;
}

int dMeter_c::render()
{
    if (IsVsMode()) {
        if (g_vs_msg_box_open == 0) {
            if ((unsigned char)(g_game_paused | g_level_clear_screen_active | g_vs_exit_screen_active) == 0) {
                render_vs_timer();
                render_star_count();
                render_coin_count();
                render_camera_buttons();
            } else {
                if (g_game_over_screen_active != 0) {
                    render_vs_timer();
                }
            }
        }
    } else if ((g_save_block.file.event_flags & FILE_EVENT_INTRO_DONE) != 0) {
        unsigned char v = g_level_clear_screen_active;
        if ((unsigned char)(g_game_paused | v | g_vs_exit_screen_active) == 0) {
            render_health_meter();
            if (Event::get_bit(EVENT_COLLECTING_STAR) == 0) {
                render_coin_count();
                render_red_coins();
                render_silver_stars();
                render_time_timer();
            }
            if (g_show_touch_screen_arrows != 0) {
                dScStage_c::render_bouncing_arrows();
            }
        } else {
            if (v != 0) {
                render_life_count();
                render_star_count();
            }
        }
        unsigned char v2 = g_level_clear_screen_active;
        if ((unsigned char)(g_game_paused | v2 | g_vs_exit_screen_active) == 0
            || (v2 != 0 && g_level_clear_step < METER_LEVEL_CLEAR_STEP_MENU)) {
            render_star_count();
            render_camera_buttons();
            render_life_count();
        }
    }
    return 1;
}

void dMeter_c::on_pending_destroy()
{ }

s32 dMeter_c::cleanup_resources()
{
    return 1;
}

void dMeter_c::update_health_meter()
{
    int chr = g_local_player_id;
    daPly_c* player = g_players[chr];
    unsigned int health = (u8)(g_player_health[chr] >> 8);
    if ((unsigned char)(g_game_paused | g_level_clear_screen_active | g_vs_exit_screen_active) != 0)
        return;
    if (m_health_meter_hold_timer != 0)
        m_health_meter_hold_timer -= g_frame_step;
    if (m_health_tick_timer != 0)
        m_health_tick_timer -= g_frame_step;
    if (Event::get_bit(EVENT_COLLECTING_STAR)) {
        unsigned char s = m_health_meter_state;
        if (s != 0) {
            if (s < HEALTH_METER_HIDE_FOR_STAR)
                m_health_meter_state = HEALTH_METER_HIDE_FOR_STAR;
        }
    }
    switch (m_health_meter_state) {
        case HEALTH_METER_IDLE:
            if (player->m_is_underwater != 0) {
                m_health_meter_y = METER_HEALTH_Y_HIT;
                m_health_meter_state = HEALTH_METER_SHOW;
                return;
            }
            if (g_meter_shown_health <= health)
                return;
            m_health_meter_y = METER_HEALTH_Y_HIT;
            g_meter_shown_health--;
            m_health_tick_timer = METER_HEALTH_TICK_FRAMES;
            m_health_meter_hold_timer = METER_HEALTH_HIT_HOLD_FRAMES;
            m_health_meter_state = HEALTH_METER_SHOW;
            return;
        case HEALTH_METER_SHOW:
            if (m_health_meter_hold_timer == 0) {
                if (m_health_meter_y != METER_HEALTH_Y_RESTING) {
                    m_health_meter_y -= METER_SLIDE_STEP;
                    if (m_health_meter_y <= METER_HEALTH_Y_RESTING)
                        m_health_meter_y = METER_HEALTH_Y_RESTING;
                }
            }
            if (m_health_tick_timer != 0)
                return;
            {
                unsigned char cur = g_meter_shown_health;
                if (cur < health) {
                    if ((int)(health - cur) > 1) {
                        g_meter_shown_health = cur + 1;
                        sound_play_bank2_2_d(NCS_SE_SYS_RECOVER);
                        m_health_tick_timer = METER_HEALTH_RECOVER_TICK_FRAMES;
                        return;
                    }
                    g_meter_shown_health = health;
                    sound_play_bank2_2_d(NCS_SE_SYS_RECOVER);
                    if (player->m_is_underwater != 0)
                        return;
                    if (health != METER_FULL_HEALTH)
                        return;
                    if (g_meter_counter_slide_state == COUNTER_SLIDE_HIDDEN) {
                        g_meter_counter_slide_state = COUNTER_SLIDE_IN;
                        m_health_meter_state = HEALTH_METER_WAIT_COUNTERS;
                    } else {
                        m_health_meter_hold_timer = METER_HEALTH_HOLD_FRAMES;
                        m_health_meter_state = HEALTH_METER_HIDE;
                    }
                    return;
                }
                if (cur > health) {
                    g_meter_shown_health = cur - 1;
                    m_health_tick_timer = METER_HEALTH_TICK_FRAMES;
                    return;
                }
                if (cur != METER_FULL_HEALTH)
                    return;
                if (player->m_is_underwater != 0)
                    return;
                if (player->is_in_air())
                    return;
                if (g_meter_counter_slide_state == COUNTER_SLIDE_HIDDEN) {
                    g_meter_counter_slide_state = COUNTER_SLIDE_IN;
                    m_health_meter_state = HEALTH_METER_WAIT_COUNTERS;
                } else {
                    m_health_meter_hold_timer = METER_HEALTH_HOLD_FRAMES;
                    m_health_meter_state = HEALTH_METER_HIDE;
                }
            }
            return;
        case HEALTH_METER_WAIT_COUNTERS:
            if (g_meter_counter_slide_state == COUNTER_SLIDE_SHOWN) {
                m_health_meter_hold_timer = METER_HEALTH_HOLD_FRAMES;
                m_health_meter_state = HEALTH_METER_SPEND_LIFE;
            }
            return;
        case HEALTH_METER_SPEND_LIFE:
            if (m_health_meter_hold_timer != 0)
                return;
            give_lives(-1);
            sound_play_bank2_2_d(NCS_SE_SYS_REST_DECLIMENT);
            g_meter_counter_slide_state = COUNTER_SLIDE_OUT;
            m_health_meter_hold_timer = METER_HEALTH_HOLD_FRAMES;
            m_health_meter_state = HEALTH_METER_HIDE;
            return;
        case HEALTH_METER_HIDE:
        case HEALTH_METER_HIDE_FOR_STAR:
            if (m_health_meter_hold_timer != 0)
                return;
            m_health_meter_y -= METER_SLIDE_STEP;
            if (m_health_meter_y >= METER_HEALTH_Y_HIDDEN)
                return;
            m_health_meter_y = METER_HEALTH_Y_HIDDEN;
            if (m_health_meter_state == HEALTH_METER_HIDE)
                m_health_meter_state = HEALTH_METER_IDLE;
            else
                m_health_meter_state = HEALTH_METER_STAR_HIDDEN;
            return;
        case HEALTH_METER_STAR_HIDDEN:
            if (Event::get_bit(EVENT_COLLECTING_STAR) == 0)
                m_health_meter_state = HEALTH_METER_SHOW;
            return;
    }
}

void dMeter_c::render_health_meter()
{
    if (g_players[g_local_player_id]->is_inside_of_cannon())
        return;

    if (get_owner_language() == OWNER_LANGUAGE_SPANISH) {
        g_oam::render(
                0,
                g_oam::g_health_meters_es[g_meter_shown_health],
                METER_HEALTH_X,
                m_health_meter_y,
                -1,
                1,
                FX32_ONE,
                FX32_ONE,
                0,
                -1
        );
        g_oam::render(
                0,
                &g_oam::g_health_meter_bg_es,
                METER_HEALTH_X,
                m_health_meter_y,
                -1,
                1,
                FX32_ONE,
                FX32_ONE,
                0,
                -1
        );
    } else if (get_owner_language() == OWNER_LANGUAGE_ITALIAN
               || get_owner_language() == OWNER_LANGUAGE_FRENCH) {
        g_oam::render(
                0,
                g_oam::g_health_meters_fr_it[g_meter_shown_health],
                METER_HEALTH_X,
                m_health_meter_y,
                -1,
                1,
                FX32_ONE,
                FX32_ONE,
                0,
                -1
        );
        g_oam::render(
                0,
                &g_oam::g_health_meter_bg_fr_it,
                METER_HEALTH_X,
                m_health_meter_y,
                -1,
                1,
                FX32_ONE,
                FX32_ONE,
                0,
                -1
        );
    } else {
        g_oam::render(
                0,
                g_oam::g_health_meters[g_meter_shown_health],
                METER_HEALTH_X,
                m_health_meter_y,
                -1,
                1,
                FX32_ONE,
                FX32_ONE,
                0,
                -1
        );
        g_oam::render(
                0,
                &g_oam::g_health_meter_bg,
                METER_HEALTH_X,
                m_health_meter_y,
                -1,
                1,
                FX32_ONE,
                FX32_ONE,
                0,
                -1
        );
    }

    GX_LoadOBJPltt(
            &g_health_meter_palettes[g_health_meter_palette_offsets[g_meter_shown_health]], 0x60, 0x20
    );
}

void dMeter_c::update_vs_timer()
{
    unsigned int v;

    if (g_vs_countdown_number != 0)
        return;
    if ((unsigned char)(g_game_paused | g_level_clear_screen_active | g_vs_exit_screen_active) != 0)
        return;

    if (g_vs_timer_tick_timer != 0)
        g_vs_timer_tick_timer = g_vs_timer_tick_timer - g_frame_step;

    if (g_game_over_screen_active != 0)
        return;

    if (g_vs_timer_tick_timer == 0) {
        g_vs_timer_tick_timer = METER_VS_TICK_FRAMES;
        m_vs_timer -= 1;
        v = m_vs_timer;
        if (v <= METER_VS_LAST_UNITS && v != 0)
            sound_play_bank2_2_d(NCS_SE_SYS_TIMER_T);
        if (m_vs_timer == 0) {
            g_game_over_screen_active = 1;
            g_vs_timer_tick_timer = METER_VS_TIME_UP_FRAMES;
            sound_play_bank2_2_d(NCS_SE_SYS_FINISH);
            g_sub_screen_layers &= ~DISPLAY_LAYER_BG2;
        }
    }

    if (m_vs_timer > METER_VS_LAST_UNITS)
        return;
    if (m_vs_timer_y < METER_VS_TIMER_Y_SLIDE_END) {
        m_vs_timer_y += METER_SLIDE_STEP;
    } else {
        m_vs_timer_y = METER_VS_TIMER_Y_FINAL;
    }
}

void dMeter_c::render_vs_timer()
{
    int t = m_vs_timer;

    if ((unsigned char)(g_game_paused | g_level_clear_screen_active | g_vs_exit_screen_active) == 0) {
        if (get_owner_language() == OWNER_LANGUAGE_SPANISH) {
            g_oam::render(
                    0,
                    &g_oam::g_vs_time_es,
                    METER_VS_CAPTION_X,
                    METER_VS_CAPTION_Y,
                    -1,
                    -1,
                    FX32_ONE,
                    FX32_ONE,
                    0,
                    -1
            );
        } else if (get_owner_language() == OWNER_LANGUAGE_ITALIAN) {
            g_oam::render(
                    0,
                    &g_oam::g_vs_time_it,
                    METER_VS_CAPTION_X,
                    METER_VS_CAPTION_Y,
                    -1,
                    -1,
                    FX32_ONE,
                    FX32_ONE,
                    0,
                    -1
            );
        } else if (get_owner_language() == OWNER_LANGUAGE_GERMAN) {
            g_oam::render(
                    0,
                    &g_oam::g_vs_time_de,
                    METER_VS_CAPTION_X,
                    METER_VS_CAPTION_Y,
                    -1,
                    -1,
                    FX32_ONE,
                    FX32_ONE,
                    0,
                    -1
            );
        } else if (get_owner_language() == OWNER_LANGUAGE_FRENCH) {
            g_oam::render(
                    0,
                    &g_oam::g_vs_time_fr,
                    METER_VS_CAPTION_X,
                    METER_VS_CAPTION_Y,
                    -1,
                    -1,
                    FX32_ONE,
                    FX32_ONE,
                    0,
                    -1
            );
        } else {
            g_oam::render(
                    0,
                    &g_oam::g_vs_time,
                    METER_VS_CAPTION_X,
                    METER_VS_CAPTION_Y,
                    -1,
                    -1,
                    FX32_ONE,
                    FX32_ONE,
                    0,
                    -1
            );
        }
    }

    if (g_game_over_screen_active == 0) {
        int pal = (m_vs_timer <= METER_VS_WARNING_UNITS) ? METER_VS_WARNING_PALETTE : -1;
        unsigned short tens = t / 10;
        if (tens != 0) {
            g_oam::render(false, g_oam::g_vs_yellow_numbers[tens], METER_VS_TENS_X, m_vs_timer_y, pal, -1, 0);
            g_oam::render(
                    false, g_oam::g_vs_yellow_numbers[t % 10], METER_VS_ONES_X, m_vs_timer_y, pal, -1, 0
            );
        } else {
            int ones = t % 10;
            if (ones > METER_VS_LAST_UNITS) {
                g_oam::render(
                        0,
                        g_oam::g_vs_yellow_numbers[ones],
                        METER_VS_SINGLE_DIGIT_X,
                        m_vs_timer_y,
                        -1,
                        -1,
                        FX32_ONE,
                        0
                );
            } else {
                g_oam::render(
                        false,
                        g_oam::g_vs_red_numbers[METER_VS_LAST_UNITS - ones],
                        METER_VS_ONES_X,
                        m_vs_timer_y,
                        -1,
                        -1,
                        0
                );
            }
        }
    } else {
        if (get_owner_language() == OWNER_LANGUAGE_SPANISH) {
            g_oam::render(
                    0,
                    &g_oam::g_vs_time_up_es,
                    METER_VS_TIME_UP_X,
                    m_vs_timer_y,
                    -1,
                    -1,
                    FX32_ONE,
                    FX32_ONE,
                    0,
                    -1
            );
        } else if (get_owner_language() == OWNER_LANGUAGE_ITALIAN) {
            g_oam::render(
                    0,
                    &g_oam::g_vs_time_up_it,
                    METER_VS_TIME_UP_X,
                    m_vs_timer_y,
                    -1,
                    -1,
                    FX32_ONE,
                    FX32_ONE,
                    0,
                    -1
            );
        } else if (get_owner_language() == OWNER_LANGUAGE_GERMAN) {
            g_oam::render(
                    0,
                    &g_oam::g_vs_time_up_de,
                    METER_VS_TIME_UP_X,
                    m_vs_timer_y,
                    -1,
                    -1,
                    FX32_ONE,
                    FX32_ONE,
                    0,
                    -1
            );
        } else if (get_owner_language() == OWNER_LANGUAGE_FRENCH) {
            g_oam::render(
                    0,
                    &g_oam::g_vs_time_up_fr,
                    METER_VS_TIME_UP_X,
                    m_vs_timer_y,
                    -1,
                    -1,
                    FX32_ONE,
                    FX32_ONE,
                    0,
                    -1
            );
        } else {
            g_oam::render(
                    0,
                    &g_oam::g_vs_time_up,
                    METER_VS_TIME_UP_X,
                    m_vs_timer_y,
                    -1,
                    -1,
                    FX32_ONE,
                    FX32_ONE,
                    0,
                    -1
            );
        }
    }
}

void dMeter_c::render_coin_count()
{
    if (IsVsMode()) {
        int sb = METER_STAR_X;
        calculate_digits(g_num_coins[g_local_player_id]);
        for (int i = METER_NUM_DIGITS - 1; i >= 0; i--) {
            signed char d = m_digits[i];
            if (d >= 0) {
                g_oam::render(true, g_oam::g_numbers[d], sb, METER_DIGIT_Y, -1, 1, 0);
                sb -= METER_DIGIT_WIDTH;
            }
        }
        g_oam::render(true, &g_oam::g_times, sb, METER_ICON_Y, -1, 1, 0);
        g_oam::render(true, &g_oam::COIN, sb - METER_ICON_WIDTH, METER_DIGIT_Y, -1, 1, 0);
    } else {
        if (sublevel_to_level(g_current_sublevel) == COURSE_CASTLE)
            return;
        int i;
        int sb = METER_STAR_X;
        calculate_digits(g_num_coins[g_local_player_id]);
        for (i = METER_NUM_DIGITS - 1; i >= 0; i--) {
            signed char d = m_digits[i];
            if (d >= 0) {
                g_oam::render(false, g_oam::g_numbers[d], sb, METER_DIGIT_Y, -1, 1, 0);
                sb -= METER_DIGIT_WIDTH;
            }
        }
        g_oam::render(false, &g_oam::g_times, sb, METER_ICON_Y, -1, 1, 0);
        g_oam::render(false, &g_oam::COIN, sb - METER_ICON_WIDTH, METER_DIGIT_Y, -1, 1, 0);
    }
}

void dMeter_c::render_red_coins()
{
    int idx = g_local_player_id;
    int flag = g_num_stage_stars[idx];
    int count = (unsigned char)g_num_red_coins[idx];
    int sl = flag ? METER_RED_COIN_Y_LOWERED : METER_ICON_Y;
    for (int i = 0; i < count; i++) {
        g_oam::render(false, &g_oam::RED_COIN, METER_ICON_ROW_X + i * METER_RED_COIN_STEP, sl, -1, 1, 0);
    }
}

void dMeter_c::render_star_count()
{
    int x = m_star_count_x;
    int i;

    if (IsVsMode()) {
        calculate_digits(g_num_stage_stars[g_local_player_id]);
        for (i = METER_NUM_DIGITS - 1; i >= 0; i--) {
            if (m_digits[i] >= 0) {
                g_oam::render(false, g_oam::g_numbers[m_digits[i]], x, METER_DIGIT_Y, -1, 1, 0);
                x -= METER_DIGIT_WIDTH;
            }
        }
        g_oam::render(false, &g_oam::g_times, x, METER_ICON_Y, -1, 1, 0);
        g_oam::render(false, &g_oam::g_power_star, x - METER_ICON_WIDTH, METER_ICON_Y, -1, 1, 0);
        return;
    }

    calculate_digits(count_stars());

    {
        unsigned char mode = g_prev_return_state;
        if ((mode != LEVEL_RETURN_DEATH && g_meter_counter_slide_state == COUNTER_SLIDE_SHOWN)
            || (mode == LEVEL_RETURN_EXIT && g_meter_counter_slide_state >= COUNTER_SLIDE_IN
                && g_meter_counter_slide_state < COUNTER_SLIDE_RETURN)) {
            if (!star_count_visible()) {
                return;
            }
            for (i = METER_NUM_DIGITS - 1; i >= 0; i--) {
                if (m_digits[i] >= 0) {
                    g_oam::render(false, g_oam::g_numbers[m_digits[i]], x, METER_DIGIT_Y, -1, 1, 0);
                    x -= METER_DIGIT_WIDTH;
                }
            }
            g_oam::render(false, &g_oam::g_times, x, METER_ICON_Y, -1, 1, 0);
            g_oam::render(false, &g_oam::g_power_star, x - METER_ICON_WIDTH, METER_ICON_Y, -1, 1, 0);
            return;
        }
    }

    for (i = METER_NUM_DIGITS - 1; i >= 0; i--) {
        if (m_digits[i] >= 0) {
            g_oam::render(true, g_oam::g_numbers[m_digits[i]], x, METER_DIGIT_Y, -1, 1, 0);
            x -= METER_DIGIT_WIDTH;
        }
    }
    g_oam::render(true, &g_oam::g_times, x, METER_ICON_Y, -1, 1, 0);
    g_oam::render(true, &g_oam::g_power_star, x - METER_ICON_WIDTH, METER_ICON_Y, -1, 1, 0);
}

void dMeter_c::render_silver_stars()
{
    int sl = 0;
    unsigned short n = (short)g_num_stage_stars[g_local_player_id];
    int sb;
    if (sl < n) {
        sb = METER_ICON_ROW_X;
        do {
            g_oam::render(0, &g_oam::SILVER_STAR, sb, METER_ICON_Y, -1, 1, 0);
            sl++;
            sb += METER_SILVER_STAR_STEP;
        } while (sl < n);
    }
}

void dMeter_c::render_camera_buttons()
{
    int idx = g_active_player_slot;
    u8 mode = g_controller_inputs[idx].mode;
    dCamera_c* cam = g_camera;
    u8 t = g_zoom_button_active_timer;

    if (t != 0)
        g_zoom_button_active_timer = t - g_frame_step;

    if (g_next_actor_update_mask & ACTOR_UPDATE_MASK_STAGE_ENDING)
        return;

    if (cam->m_flags & CAMERA_FLAG_USER_TURN) {
        if (mode == 0) {
            if (g_controller_inputs[idx].held & PAD_BUTTON_L) {
                g_oam::render_sub(&g_oam::g_cam_button_l_pressed, METER_CAM_L_LEFT_X, METER_CAM_ROW_Y, -1, 1);
                g_oam::render_sub(
                        &g_oam::g_cam_button_l_pressed, METER_CAM_L_RIGHT_X, METER_CAM_ROW_Y, -1, 1
                );
            } else {
                g_oam::render_sub(&g_oam::g_cam_button_l, METER_CAM_L_LEFT_X, METER_CAM_ROW_Y, -1, 1);
                g_oam::render_sub(&g_oam::g_cam_button_l, METER_CAM_L_RIGHT_X, METER_CAM_ROW_Y, -1, 1);
            }
            if (g_controller_inputs[g_active_player_slot].held & PAD_BUTTON_R) {
                g_oam::render_sub(&g_oam::g_cam_button_r_pressed, METER_CAM_R_LEFT_X, METER_CAM_ROW_Y, -1, 1);
                g_oam::render_sub(
                        &g_oam::g_cam_button_r_pressed, METER_CAM_R_RIGHT_X, METER_CAM_ROW_Y, -1, 1
                );
            } else {
                g_oam::render_sub(&g_oam::g_cam_button_r, METER_CAM_R_LEFT_X, METER_CAM_ROW_Y, -1, 1);
                g_oam::render_sub(&g_oam::g_cam_button_r, METER_CAM_R_RIGHT_X, METER_CAM_ROW_Y, -1, 1);
            }
        } else if (mode == CONTROLLER_MODE_DUAL_HAND) {
            if (g_controller_inputs[idx].held & PAD_BUTTON_L) {
                g_oam::render_sub(
                        &g_oam::g_s_cam_button_l_pressed, METER_CAM_L_RIGHT_X, METER_CAM_S_ROW_Y, -1, 1
                );
            } else {
                g_oam::render_sub(&g_oam::g_s_cam_button_l, METER_CAM_L_RIGHT_X, METER_CAM_S_ROW_Y, -1, 1);
            }
            if (g_controller_inputs[g_active_player_slot].held & PAD_BUTTON_R) {
                g_oam::render_sub(
                        &g_oam::g_s_cam_button_r_pressed, METER_CAM_R_RIGHT_X, METER_CAM_S_ROW_Y, -1, 1
                );
            } else {
                g_oam::render_sub(&g_oam::g_s_cam_button_r, METER_CAM_R_RIGHT_X, METER_CAM_S_ROW_Y, -1, 1);
            }
        }
    }

    if (mode == 0)
        return;
    if (g_msg_box_open != 0)
        return;

    int y = (mode == CONTROLLER_MODE_TOUCH) ? METER_CAM_ROW_Y : METER_CAM_ZOOM_ROW_Y_DUAL;
    if (mode == 1) {
        if (g_zoom_button_active_timer != 0) {
            g_oam::render_sub(&g_oam::g_cam_zoom_button_pressed, METER_CAM_R_RIGHT_X, y, -1, 1);
            return;
        }
        g_oam::render_sub(&g_oam::g_cam_zoom_button, METER_CAM_R_RIGHT_X, y, -1, 1);
        return;
    }
    if (g_zoom_button_active_timer != 0) {
        g_oam::render_sub(&g_oam::g_s_cam_zoom_button_pressed, METER_CAM_R_RIGHT_X, y, -1, 1);
        return;
    }
    g_oam::render_sub(&g_oam::g_s_cam_zoom_button, METER_CAM_R_RIGHT_X, y, -1, 1);
}

void dMeter_c::render_life_count()
{
    unsigned char idx = g_local_player_id;
    daPly_c* player = g_players[idx];
    unsigned char state = g_meter_counter_slide_state;

    if (state >= COUNTER_SLIDE_IN && state < COUNTER_SLIDE_RETURN) {
        g_oam::render(
                0,
                g_oam::g_life_icons[player->m_character],
                m_life_count_x,
                METER_ICON_Y,
                -1,
                1,
                FX32_ONE,
                FX32_ONE,
                0,
                -1
        );
        g_oam::render(false, &g_oam::g_times, m_life_count_x + METER_ICON_WIDTH, METER_ICON_Y, -1, 1, 0);
        calculate_digits(g_num_lives);
        int x = m_life_count_x + METER_LIFE_DIGITS_X;
        for (int i = 0; i < METER_NUM_DIGITS; i++) {
            signed char d = m_digits[i];
            if (d >= 0) {
                g_oam::render(false, g_oam::g_numbers[d], x, METER_DIGIT_Y, -1, 1, 0);
                x += METER_DIGIT_WIDTH;
            }
        }
    } else {
        g_oam::render_sub(g_oam::g_life_icons[player->m_character], m_life_count_x, METER_ICON_Y, -1, 1);
        g_oam::render(true, &g_oam::g_times, m_life_count_x + METER_ICON_WIDTH, METER_ICON_Y, -1, 1, 0);
        calculate_digits(g_num_lives);
        int i;
        int x = m_life_count_x + METER_LIFE_DIGITS_X;
        for (i = 0; i < METER_NUM_DIGITS; i++) {
            signed char d = m_digits[i];
            if (d >= 0) {
                g_oam::render(true, g_oam::g_numbers[d], x, METER_DIGIT_Y, -1, 1, 0);
                x += METER_DIGIT_WIDTH;
            }
        }
    }
}

void dMeter_c::calculate_digits(unsigned short value)
{
    int flag = 0;
    int i;
    for (i = 0; i < METER_NUM_DIGITS; i++) {
        int digit = value / g_meter_decimal_divisors[i];
        if (digit == 0 && flag == 0 && i != METER_NUM_DIGITS - 1) {
            m_digits[i] = -1;
        } else {
            m_digits[i] = digit;
            flag = 1;
        }
        value = value % g_meter_decimal_divisors[i];
    }
}

void dMeter_c::render_time_timer()
{
    unsigned long long t;
    unsigned long long minimum;
    unsigned long long sec;
    unsigned long long centi;

    if (g_show_race_timer == 0)
        return;

    t = g_race_timer.get_time() << 6;
    sec = t / METER_CLOCK_TICKS_PER_SECOND;
    centi = t / METER_CLOCK_TICKS_PER_MS % 1000 / 10;
    minimum = sec / 60;
    sec = sec % 60;

    if (minimum >= 100) {
        minimum = 99;
        sec = 59;
        centi = 99;
    }

    if (minimum / 10 != 0) {
        if (get_owner_language() == OWNER_LANGUAGE_SPANISH || get_owner_language() == OWNER_LANGUAGE_ITALIAN
            || get_owner_language() == OWNER_LANGUAGE_FRENCH) {
            g_oam::render(0, &g_oam::g_time_fr_it_es, 0xa4, 0x1e, -1, 1, FX32_ONE, FX32_ONE, 0, -1);
        } else {
            g_oam::render(0, &g_oam::g_time, 0xa4, 0x1e, -1, 1, FX32_ONE, FX32_ONE, 0, -1);
        }
        g_oam::render(false, g_oam::g_numbers[minimum / 10], 0xb8, 0x16, -1, 1, 0);
    } else {
        if (get_owner_language() == OWNER_LANGUAGE_SPANISH || get_owner_language() == OWNER_LANGUAGE_ITALIAN
            || get_owner_language() == OWNER_LANGUAGE_FRENCH) {
            g_oam::render(0, &g_oam::g_time_fr_it_es, 0xac, 0x1e, -1, 1, FX32_ONE, FX32_ONE, 0, -1);
        } else {
            g_oam::render(0, &g_oam::g_time, 0xac, 0x1e, -1, 1, FX32_ONE, FX32_ONE, 0, -1);
        }
    }

    g_oam::render(false, g_oam::g_numbers[minimum % 10], 0xc0, 0x16, -1, 1, 0);
    g_oam::render(false, &g_oam::g_minutes, 0xc4, 0x1e, -1, 1, 0);
    g_oam::render(false, g_oam::g_numbers[sec / 10], 0xcf, 0x16, -1, 1, 0);
    g_oam::render(false, g_oam::g_numbers[sec % 10], 0xd7, 0x16, -1, 1, 0);
    g_oam::render(false, &g_oam::g_seconds, 0xdb, 0x1e, -1, 1, 0);
    g_oam::render(false, g_oam::g_numbers[centi / 10], 0xe8, 0x16, -1, 1, 0);
    g_oam::render(false, g_oam::g_numbers[centi % 10], 0xf0, 0x16, -1, 1, 0);
}
