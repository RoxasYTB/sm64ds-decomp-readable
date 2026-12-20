#define FLOWER_FACE_HAPPY       0
#define FLOWER_FACE_LIKE        1
#define FLOWER_FACE_IDLE        2
#define FLOWER_FACE_DISLIKE     3
#define FLOWER_FACE_SAD         4
#define FLOWER_BANNER_X         0x80
#define FLOWER_BANNER_Y         0x18
#define FLOWER_STREAK_BONUS     3
#define FLOWER_STREAK_SCORE     3
#define FLOWER_RESULT_FRAMES    60
#define FLOWER_TOP_SCREEN_Y_OFFSET 0x20
#define FLOWER_RARE_ROUND_ODDS 10
#define FLOWER_BUTTON_ROW_Y 0xa0
#define FLOWER_LAST_HOLD        20
#define FLOWER_BLEND_PLANE1     4
#define FLOWER_BLEND_PLANE2     8
#define FLOWER_BLEND_EV1        6
#define FLOWER_BLEND_EV2        0xa
#define FLOWER_BG2_Y_SHIFT      8
#define FLOWER_FACE_X           128
#define FLOWER_FACE_Y           96
#define FLOWER_HINT_FRAMES      60
#define FLOWER_BG_PRIORITY      3
#define FLOWER_BG_PLTT_OFFSET   0x60
#define FLOWER_BG_PLTT_BYTES    0x1a0
#define FLOWER_OBJ_PLTT_BYTES   0x100
#define FLOWER_ATTR_KEEP_MASK   0xc1fffcff
#define FLOWER_ATTR_ROTSCALE    0x100

#include "minigame/flower_garden.h"
#include "nitro/hw/io_registers.h"
#include "base_types.h"
#include "game/game_decls.h"
#include "engine/math/course_random.h"
#include "engine/math/calc.h"
#include "nitro/fx/fx_trigonometry.h"
#include "audio/sound_player.h"
#include "nitro/gx/gx_2d.h"
#include "game/player/player_controls.h"
#include "engine/math/vector_2d.h"
#include "nitro/gx/gx_background_control.h"
#include "nitro/os/os_cache_ops.h"
#include "nitro/gx/gx_vram_load.h"
#include "nitro/fx/fx_trigonometry.h"
#include "audio/sound_ids.h"
#include "minigame/minigame_banner_ids.h"
#include "minigame/minigame_limits.h"

#pragma defer_codegen off

struct SpriteAttr {
    int a, b;
};
extern SpriteAttr* s_flower_petal_sprite;

extern "C" {
char s_flower_bg_up_ncg_path[36] = "/MG/d_2d_mg_bg_flower_up_ncg.bin";
char s_flower_bg_down_ncg_path[36] = "/MG/d_2d_mg_bg_flower_down_ncg.bin";
char s_flower_bg_up_nsc_path[36] = "/MG/d_2d_mg_bg_flower_up_nsc.bin";
char s_flower_bg_down_nsc_path[36] = "/MG/d_2d_mg_bg_flower_down_nsc.bin";
char s_flower_bg_up_ncl_path[36] = "/MG/d_2d_mg_bg_flower_up_ncl.bin";
char s_flower_bg_down_ncl_path[36] = "/MG/d_2d_mg_bg_flower_down_ncl.bin";
char s_flower_ncg_path[28] = "/MG/d_2d_mg_flower_ncg.bin";
char s_flower_ncl_path[28] = "/MG/d_2d_mg_flower_ncl.bin";
extern void mg_set_top_screen_y_offset(int n);
void mg_render_sprite_both(OamEntry* attr, int x, int y, int palette, int priority);
int mg_render_sub_sprite_scaled(void* attr, int x, int y, int palette, int priority, int scale, u16 rotation);
void free_gfx_slots_by_id(int arg);
void* ov004_load_file_by_path(void* arg);
void decompress_lz16(void* src, void* dst);
void ov004_deallocate(void* ptr);
extern int g_frame_step;
extern u8 g_main_screen_layers;
extern u8 g_sub_screen_layers;
}

dScMgFlower_c::~dScMgFlower_c()
{ }

dScMgFlower_c::GardenPetal::~GardenPetal()
{ }

void dScMgFlower_c::update_petals()
{
    int i;

    m_petals_settled = 1;
    for (i = 0; i < PETAL_NUM; i++) {
        if (m_petals[i].active == 0)
            continue;
        if (m_petals[i].held == 1) {
            m_petals_settled = 0;
            continue;
        }
        if (m_petals[i].released == 0) {
            m_petals_settled = 0;
            continue;
        }
        if (i == m_held_petal)
            continue;
        m_petals[i].fall_speed += FX32_CONST(0.0625);
        if (m_petals[i].fall_speed >= FX32_CONST(4))
            m_petals[i].fall_speed = FX32_CONST(4);
        m_petals[i].pos.x += m_petals[i].drift_x;
        m_petals[i].pos.y += m_petals[i].fall_speed;
        if (m_petals[i].pos.y >= FX32_CONST(256))
            m_petals[i].active = 0;
        else
            m_petals_settled = 0;
    }
}

void dScMgFlower_c::deal_petals()
{
    int shuffle_index;
    int petal_index;
    int clear_index;
    int base_angle;

    m_cursor.x = 0;
    m_cursor.y = 0;
    m_prev_cursor.x = m_cursor.x;
    m_prev_cursor.y = m_cursor.y;
    mg_set_top_screen_y_offset(FLOWER_TOP_SCREEN_Y_OFFSET);
    for (clear_index = 0; clear_index < PETAL_NUM; clear_index++) {
        m_petals[clear_index].active = 0;
        m_petals[clear_index].held = 0;
        m_petals[clear_index].released = 0;
        m_petals[clear_index].counted = 0;
        m_petals[clear_index].pos.x = 0;
        m_petals[clear_index].pos.y = 0;
        m_petals[clear_index].touch_start_x = 0;
        m_petals[clear_index].touch_start_y = 0;
        m_petals[clear_index].drift_x = 0;
        m_petals[clear_index].fall_speed = 0;
    }
    if (m_hold_timer == FLOWER_LAST_HOLD) {
        m_petals_left = MG_RAND(2) + 1;
    } else if (MG_RAND(FLOWER_RARE_ROUND_ODDS) == 0) {
        m_petals_left = MG_RAND(2) + 20;
    } else {
        m_petals_left = MG_RAND(8) + 8;
    }
    base_angle = MG_RAND(DEG(360));
    for (petal_index = 0; petal_index < m_petals_left; petal_index++) {
        m_petals[petal_index].angle = base_angle + petal_index * 0x10000 / m_petals_left;
        m_petals[petal_index].pos.x = 0;
        m_petals[petal_index].pos.y = FX32_CONST(48);
        m_petals[petal_index].pos.rotate(m_petals[petal_index].angle);
        m_petals[petal_index].pos.x += FX32_CONST(128);
        m_petals[petal_index].pos.y += FX32_CONST(96);
        m_petals[petal_index].active = 1;
    }
    for (shuffle_index = 0; shuffle_index < m_petals_left; shuffle_index++) {
        int swap_index;
        swap_index = MG_RAND(m_petals_left);
        if (swap_index != shuffle_index) {
            u16 saved_angle;

            FxVec2 saved_position;
            saved_angle = m_petals[shuffle_index].angle;
            m_petals[shuffle_index].angle = m_petals[swap_index].angle;
            m_petals[swap_index].angle = saved_angle;
            saved_position.x = m_petals[shuffle_index].pos.x;
            saved_position.y = m_petals[shuffle_index].pos.y;
            m_petals[shuffle_index].pos.x = m_petals[swap_index].pos.x;
            m_petals[shuffle_index].pos.y = m_petals[swap_index].pos.y;
            m_petals[swap_index].pos.x = saved_position.x;
            m_petals[swap_index].pos.y = saved_position.y;
        }
    }
    m_held_petal = -1;
    m_petal_toggle = 0;
    m_state = 0;
    m_hint_timer = 0;
    m_result_timer = 0;
    m_face_sprite = FLOWER_FACE_IDLE;
    m_petals_settled = 0;
    m_bg_scroll_phase = 0;
    G2_BlendNone();
    G2S_SetBlendAlpha(FLOWER_BLEND_PLANE1, FLOWER_BLEND_PLANE2, FLOWER_BLEND_EV1, FLOWER_BLEND_EV2);
}

void dScMgFlower_c::start_round(int)
{
    if (m_hold_timer <= FLOWER_LAST_HOLD) {
        m_hold_timer++;
    } else {
        m_hold_timer = 0;
    }
    m_face.reset();
    deal_petals();
}

s32 dScMgFlower_c::render()
{
    int i;

    m_bg_scroll_phase += DEG(1.0546875);
    {
        int off = (FX_SinIdx(m_bg_scroll_phase >> 4) + FX32_CONST(0.03125)) / FX32_CONST(0.0625);
        set_sub_bg2_offset(off, off + FLOWER_BG2_Y_SHIFT);
    }
    {
        int off = (FX32_CONST(0.03125) - FX_SinIdx(m_bg_scroll_phase >> 4)) / FX32_CONST(0.0625);
        set_sub_bg3_offset(off, off);
    }
    mg_render_sprite_both(s_flower_face_sprites[m_face_sprite], FLOWER_FACE_X, FLOWER_FACE_Y, -1, 1);

    for (i = 0; i < PETAL_NUM; i++) {
        if (m_petals[i].active != 0) {
            SpriteAttr* sprite_template = s_flower_petal_sprite;
            struct SpriteAttr attr = *sprite_template;
            int palette = 1;
            attr.a = (attr.a & FLOWER_ATTR_KEEP_MASK) | FLOWER_ATTR_ROTSCALE;
            if (m_held_petal == i)
                palette = 0;
            mg_render_sub_sprite_scaled(
                    &attr,
                    m_petals[i].pos.x >> 12,
                    m_petals[i].pos.y >> 12,
                    -1,
                    palette,
                    FX32_CONST(1.0),
                    (s16)(m_petals[i].angle + DEG(180))
            );
        }
    }

    camera_init_flower_view(&m_camera);
    m_face.draw_self();
    return 1;
}

s32 dScMgFlower_c::behavior()
{
    int release_index;
    int player_slot;
    int newly_counted;
    FxVec2 to_cursor;
    FxVec2 to_cursor2;
    FxVec2 drag;

    if (m_prompt_blink_count == 0) {
        m_prompt_enabled = 1;
        m_prompt_blink_count = 1;
        m_prompt_blink_timer = 0;
    }
    if (m_hint_timer > 0) {
        if (m_held_petal == -1) {
            m_hint_timer -= 1;
            if (m_hint_timer <= 0) {
                if (m_petals_left >= 1)
                    m_face_sprite = FLOWER_FACE_IDLE;
            }
        } else {
            m_hint_timer = FLOWER_HINT_FRAMES;
        }
    }
    switch (m_state) {
        case 0:
            m_prev_cursor.x = m_cursor.x;
            m_prev_cursor.y = m_cursor.y;
            player_slot = g_active_player_slot;
            if (g_touch_info[player_slot].held != 0) {
                int touch_y = g_touch_info[player_slot].y;
                int touch_x = g_touch_info[player_slot].x;
                m_cursor.x = touch_x << 12;
                m_cursor.y = touch_y << 12;
            }
            if (m_hold_timer > FLOWER_LAST_HOLD) {
                if (m_petals_left > 0) {
                    for (release_index = 0; release_index < m_petals_left; release_index++) {
                        m_petals[release_index].released = 1;
                        m_petals[release_index].counted = 1;
                    }
                    m_petals_left = 0;
                    Audio::play_bank2_2_d(NCS_SE_MGH_CHIGIRU_ALL);
                    free_gfx_slots_by_id(MG_BANNER_NONE);
                }
            } else if (m_held_petal < 0) {
                int touch_pressed;
                if (g_touch_info[player_slot].held != 0 && g_touch_info[player_slot].edge != 0)
                    touch_pressed = 1;
                else
                    touch_pressed = 0;
                if (touch_pressed != 0) {
                    int attached_index;
                    for (attached_index = 0; attached_index < PETAL_NUM; attached_index++) {
                        if (m_petals[attached_index].active != 0 && m_petals[attached_index].held != 1
                            && m_petals[attached_index].released != 1) {
                            int within_grab_radius;
                            to_cursor.set_diff(&m_petals[attached_index].pos, &m_cursor);
                            within_grab_radius = to_cursor.vec_length() < FX32_CONST(24);
                            if (within_grab_radius != 0) {
                                Audio::play_bank2_2_d(NCS_SE_MGH_HANA_CHIGIRU);
                                m_petals[attached_index].held = 1;
                                m_petals[attached_index].drift_x = 0;
                                m_petals[attached_index].fall_speed = 0;
                                m_held_petal = attached_index;
                                m_petals[attached_index].touch_start_x = m_cursor.x;
                                m_petals[attached_index].touch_start_y = m_cursor.y;
                                free_gfx_slots_by_id(MG_BANNER_NONE);
                                m_face_sprite = FLOWER_FACE_IDLE;
                                break;
                            }
                        }
                    }
                    if (m_held_petal < 0) {
                        int freeIndex;
                        for (freeIndex = 0; freeIndex < PETAL_NUM; freeIndex++) {
                            if (m_petals[freeIndex].active != 0 && m_petals[freeIndex].held != 1) {
                                int within_grab_radius2;
                                to_cursor2.set_diff(&m_petals[freeIndex].pos, &m_cursor);
                                within_grab_radius2 = to_cursor2.vec_length() < FX32_CONST(24);
                                if (within_grab_radius2 != 0) {
                                    m_petals[freeIndex].held = 1;
                                    m_petals[freeIndex].drift_x = 0;
                                    m_petals[freeIndex].fall_speed = 0;
                                    m_held_petal = freeIndex;
                                    m_petals[freeIndex].touch_start_x = m_cursor.x;
                                    m_petals[freeIndex].touch_start_y = m_cursor.y;
                                    break;
                                }
                            }
                        }
                    }
                }
            } else {
                newly_counted = 0;
                if (g_touch_info[player_slot].held != 0) {
                    drag.set_diff(&m_cursor, &m_prev_cursor);
                    FxVec2* pos = &m_petals[m_held_petal].pos;
                    pos->x += drag.x;
                    pos->y += drag.y;
                } else {
                    if (m_petals[m_held_petal].released == 0) {
                        m_petals[m_held_petal].released = 1;
                        if (m_petals[m_held_petal].counted == 0) {
                            newly_counted = 1;
                            m_petals[m_held_petal].counted = 1;
                            m_face.play_petal_pulled();
                        }
                    }
                    m_petals[m_held_petal].held = 0;
                    m_held_petal = -1;
                }
                if (newly_counted != 0) {
                    m_petals_left -= 1;
                    if (m_petal_toggle == 1) {
                        m_petal_toggle = 0;
                        if (m_petals_left >= 1) {
                            free_gfx_slots_by_id(MG_BANNER_NONE);
                            mg_show_banner(
                                    MG_BANNER_DISLIKE,
                                    FLOWER_BANNER_X,
                                    FLOWER_BANNER_Y,
                                    0,
                                    -1,
                                    MG_BANNER_STYLE_AUTO
                            );
                            m_face_sprite = FLOWER_FACE_DISLIKE;
                            Audio::play_bank2_2_d(NCS_SE_MGH_HANA_REL_KIRAI);
                        }
                    } else {
                        m_petal_toggle = 1;
                        if (m_petals_left >= 1) {
                            free_gfx_slots_by_id(MG_BANNER_NONE);
                            mg_show_banner(
                                    MG_BANNER_LIKE,
                                    FLOWER_BANNER_X,
                                    FLOWER_BANNER_Y,
                                    0,
                                    -1,
                                    MG_BANNER_STYLE_AUTO
                            );
                            m_face_sprite = FLOWER_FACE_LIKE;
                            Audio::play_bank2_2_d(NCS_SE_MGH_HANA_REL_SUKI);
                        }
                    }
                    m_hint_timer = FLOWER_HINT_FRAMES;
                }
            }
            if (m_petals_left <= 0 && m_petals_settled == 1) {
                if (m_result_timer > 0) {
                    m_result_timer -= 1;
                    if (m_result_timer <= 0) {
                        m_state = 1;
                        mg_set_shared_state(MG_STATE_RETRY_PROMPT_WIDE);
                    }
                    if (m_face.is_idle() != 0) {
                        if (m_petal_toggle == 1)
                            m_face.play_like();
                        else
                            m_face.play_hate();
                    }
                } else {
                    free_gfx_slots_by_id(MG_BANNER_NONE);
                    if (m_hold_timer > FLOWER_LAST_HOLD) {
                        if (m_petals_settled == 1) {
                            Audio::play_bank2_2_d(NCS_SE_MGH_HANA_KIRAI2);
                            m_face_sprite = FLOWER_FACE_SAD;
                            m_result_timer = FLOWER_RESULT_FRAMES;
                        }
                    } else {
                        if (m_petal_toggle == 1) {
                            m_face_sprite = FLOWER_FACE_HAPPY;
                            m_win_streak += 1;
                            m_lose_streak = 0;
                            if (m_win_streak >= FLOWER_STREAK_BONUS) {
                                mg_show_banner(
                                        MG_BANNER_LOVE,
                                        FLOWER_BANNER_X,
                                        FLOWER_BANNER_Y,
                                        0,
                                        -1,
                                        MG_BANNER_STYLE_AUTO
                                );
                                Audio::play_bank2_2_d(NCS_SE_MGH_HANA_SUKI);
                                m_score += FLOWER_STREAK_SCORE;
                                if (m_score > MG_COUNTER_MAX)
                                    m_score = MG_COUNTER_MAX;
                            } else {
                                mg_show_banner(
                                        MG_BANNER_LIKE,
                                        FLOWER_BANNER_X,
                                        FLOWER_BANNER_Y,
                                        0,
                                        -1,
                                        MG_BANNER_STYLE_AUTO
                                );
                                Audio::play_bank2_2_d(NCS_SE_MGH_HANA_SUKI2);
                                m_score += 1;
                                if (m_score > MG_COUNTER_MAX)
                                    m_score = MG_COUNTER_MAX;
                            }
                        } else {
                            m_face_sprite = FLOWER_FACE_SAD;
                            m_lose_streak += 1;
                            m_win_streak = 0;
                            if (m_lose_streak >= FLOWER_STREAK_BONUS) {
                                mg_show_banner(
                                        MG_BANNER_HATE,
                                        FLOWER_BANNER_X,
                                        FLOWER_BANNER_Y,
                                        0,
                                        -1,
                                        MG_BANNER_STYLE_AUTO
                                );
                                Audio::play_bank2_2_d(NCS_SE_MGH_HANA_KIRAI);
                            } else {
                                mg_show_banner(
                                        MG_BANNER_DISLIKE,
                                        FLOWER_BANNER_X,
                                        FLOWER_BANNER_Y,
                                        0,
                                        -1,
                                        MG_BANNER_STYLE_AUTO
                                );
                                Audio::play_bank2_2_d(NCS_SE_MGH_HANA_KIRAI2);
                            }
                        }
                        m_result_timer = FLOWER_RESULT_FRAMES;
                    }
                }
            }
            update_petals();
            break;
        case 1:
            if (m_face.is_idle() != 0) {
                if (m_petal_toggle == 1)
                    m_face.play_like();
                else
                    m_face.play_hate();
            }
            m_prompt_enabled = 0;
            update_petals();
            break;
        default:
            break;
    }
    m_face.refresh_frame();
    return 1;
}

s32 dScMgFlower_c::init_resources()
{
    void* file_data;

    m_score = mg_get_saved_record0();

    g_frame_step = 1;

    G2_SetBG2ControlText(
            GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0xa000, GX_BG_CHARBASE_0x14000
    );
    G2_BG2Mosaic(0);
    G2_SetBG2Offset(0, 0);
    G2_SetBG2Priority(FLOWER_BG_PRIORITY);

    G2S_SetBG2ControlText(
            GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0xa000, GX_BG_CHARBASE_0x14000
    );
    G2S_BG2Mosaic(0);
    G2S_SetBG2Offset(0, 0);
    G2S_SetBG2Priority(FLOWER_BG_PRIORITY);

    G2S_SetBG3ControlText(
            GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0xa000, GX_BG_CHARBASE_0x14000
    );
    G2S_BG3Mosaic(0);
    G2S_SetBG3Offset(0, 0);
    G2S_SetBG3Priority(FLOWER_BG_PRIORITY);

    file_data = ov004_load_file_by_path(&s_flower_bg_up_ncg_path);
    decompress_lz16(file_data, G2_GetBG2CharPtr());
    ov004_deallocate(file_data);

    file_data = ov004_load_file_by_path(&s_flower_bg_down_ncg_path);
    decompress_lz16(file_data, G2S_GetBG2CharPtr());
    ov004_deallocate(file_data);

    file_data = ov004_load_file_by_path(&s_flower_bg_up_nsc_path);
    decompress_lz16(file_data, G2_GetBG2ScrPtr());
    ov004_deallocate(file_data);

    file_data = ov004_load_file_by_path(&s_flower_bg_down_nsc_path);
    decompress_lz16(file_data, G2S_GetBG2ScrPtr());
    decompress_lz16(file_data, G2S_GetBG3ScrPtr());
    ov004_deallocate(file_data);

    file_data = ov004_load_file_by_path(&s_flower_bg_up_ncl_path);
    DC_FlushRange(file_data, FLOWER_BG_PLTT_BYTES);
    GX_LoadBGPltt(file_data, FLOWER_BG_PLTT_OFFSET, FLOWER_BG_PLTT_BYTES);
    ov004_deallocate(file_data);

    file_data = ov004_load_file_by_path(&s_flower_bg_down_ncl_path);
    DC_FlushRange(file_data, FLOWER_BG_PLTT_BYTES);
    GXS_LoadBGPltt(file_data, FLOWER_BG_PLTT_OFFSET, FLOWER_BG_PLTT_BYTES);
    ov004_deallocate(file_data);

    G2_BlendNone();
    G2S_SetBlendAlpha(FLOWER_BLEND_PLANE1, FLOWER_BLEND_PLANE2, FLOWER_BLEND_EV1, FLOWER_BLEND_EV2);

    g_main_screen_layers |= DISPLAY_LAYER_BG2;
    g_sub_screen_layers |= DISPLAY_LAYER_BG2 | DISPLAY_LAYER_BG3;

    file_data = ov004_load_file_by_path(&s_flower_ncg_path);
    decompress_lz16(file_data, G2_GetOBJCharPtr());
    decompress_lz16(file_data, G2S_GetOBJCharPtr());
    ov004_deallocate(file_data);

    file_data = ov004_load_file_by_path(&s_flower_ncl_path);
    DC_FlushRange(file_data, FLOWER_OBJ_PLTT_BYTES);
    GX_LoadOBJPltt(file_data, 0, FLOWER_OBJ_PLTT_BYTES);
    GXS_LoadOBJPltt(file_data, 0, FLOWER_OBJ_PLTT_BYTES);
    ov004_deallocate(file_data);

    s_mg_play_again_x = 0x40;
    s_mg_play_again_y = FLOWER_BUTTON_ROW_Y;
    s_mg_quit_x = 0xc0;
    s_mg_quit_y = FLOWER_BUTTON_ROW_Y;

    m_win_streak = 0;
    m_lose_streak = 0;
    m_hold_timer = 0;
    deal_petals();

    g_main_screen_layers |= DISPLAY_LAYER_BG0;
    G2_SetBG0Priority(1);
    m_face.load();
    camera_init_flower_view(&m_camera);

    return 1;
}

inline dScMgFlower_c::dScMgFlower_c()
{ }

void* d_sc_mg_flower_c_class_init()
{
    return new dScMgFlower_c;
}

dScMgFlower_c::GardenPetal::GardenPetal()
{ }
