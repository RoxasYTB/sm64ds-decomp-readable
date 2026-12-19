#pragma defer_codegen off
#include "game/game_common.h"
#include "game/actor/profile_ids.h"
#include "nitro/os/os_user_info.h"
#include "game/stage/area_ids.h"
#include "game/player/player_controls.h"
#include "nitro/hw/io_registers.h"
#include "game/actor/spawn_params.h"
#include "game/scene/star_select_scene.h"
#include "game/game_decls.h"
#include "nitro/fx/fx_types.h"

extern const VecFx32 s_star_select_camera_up = { 0, 0x1000, 0 };
extern const VecFx32 s_star_select_camera_pos = { 0, 0, 0x00f60000 };
extern const VecFx32 s_star_select_camera_target = { 0, 0, 0 };
#include "engine/display/fader_brightness.h"
#include "engine/display/fader_color.h"
#include "engine/render/sprite_oam.h"
#include "engine/save/save_file.h"
#include "menu/message/message_screen.h"
#include "audio/sound_player.h"
#include "nitro/gx/gx_background_control.h"
#include "nitro/gx/gx_display.h"
#include "nitro/gx/gx_vram_banks.h"
#include "nitro/gx/gx_vram_load.h"
#include "nitro/gx/gx_3d_engine.h"
#include "nitro/gx/gx_3d_util.h"
#include "engine/render/graphics_state.h"
#include "engine/input/controller_state.h"
#include "engine/math/matrix_stack.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/math/calc.h"
#include "audio/sound_ids.h"
#include "nitro/pad/pad_key_masks.h"
#include "engine/file/archive_ids.h"

#define SEL_CHAR_MARIO 0
#define SEL_CHAR_LUIGI 1
#define SEL_CHAR_WARIO 2
#define SEL_CHAR_YOSHI 3

#define STAR_SEL_CURSOR_PLATES 0
#define STAR_SEL_CURSOR_CHARS  1
#define STAR_SEL_CURSOR_FACE   2
#define STAR_SEL_POINTER_HIDDEN 0
#define STAR_SEL_POINTER_WOKEN  1
#define STAR_SEL_POINTER_SHOWN  2
#define STAR_SEL_ANIM_NONE      0
#define STAR_SEL_ANIM_FACE      1
#define STAR_SEL_ANIM_CHARACTER 2
#define STAR_SEL_PICKED_FACE    3
#define STAR_SEL_PLATE_NONE     0xFF
#define STAR_SEL_STRIP_FIXED_ORDER 4
#define STAR_SEL_EXIT_DELAY_FRAMES   16
#define STAR_SEL_REPEAT_FIRST_FRAMES 16
#define STAR_SEL_REPEAT_HELD_FRAMES  8
#define STAR_SEL_BOUNCE_DELAY_FRAMES 120
#define STAR_SEL_NUM_STRIP_CHARS     3
#define STAR_SEL_STRIP_MODE_ONE_CHAR 2
#define STAR_SEL_STRIP_MODE_TWO_CHARS 3
#define STAR_SEL_NUM_CHARACTERS      (SEL_CHAR_YOSHI + 1)
#define STAR_SEL_NUM_DIGITS          3
#define STAR_SEL_DIGIT_PALETTE       8
#define STAR_SEL_LAST_LEVEL_NUMBER   0xf
#define STAR_SEL_TWO_DIGIT_LEVEL     10
#define STAR_SEL_FOV_IDX             0xb
#define STAR_SEL_FACE_STEP_SHRINK    2
#define STAR_SEL_FACE_STEP_SPIN      3
#define STAR_SEL_BOUNCE_BELOW        2
#define STAR_SEL_BOUNCE_BELOW_TURNED 3
#define STAR_SEL_ARCHIVE_EN          0xA000
#define STAR_SEL_ARCHIVE_FR          0xA400
#define STAR_SEL_ARCHIVE_DE          0xA800
#define STAR_SEL_ARCHIVE_IT          0xAC00
#define STAR_SEL_ARCHIVE_ES          0xB000
#define STAR_SEL_PLTT_FILE_INDEX     0xA
#define STAR_SEL_DIGIT_WIDTH         9
#define STAR_SEL_PICKED_NONE         0xFF
#define STAR_SEL_STARS_PER_COURSE    7
#define STAR_SEL_LAST_COURSE_LEVEL   0xE
#define STAR_SEL_SOUND_GROUP         3
#define STAR_SEL_FACE_X              128
#define STAR_SEL_FACE_Y              96
#define STAR_SEL_FACE_Y_LOW          136
#define STAR_SEL_COIN_ROW_Y          76
#define STAR_SEL_COIN_NUMBER_RIGHT_X 184
#define STAR_SEL_TIMES_DY            8
#define STAR_SEL_ICON_DX             16
#define STAR_SEL_COUNTER_Y           172
#define STAR_SEL_BOWSER_COUNTER_Y    160
#define STAR_SEL_STAR_NUMBER_RIGHT_X 244
#define STAR_SEL_STAR_NUMBER_RIGHT_X_BOWSER 184
#define STAR_SEL_LIFE_X              16
#define STAR_SEL_LIFE_X_BOWSER       80
#define STAR_SEL_LIFE_DIGITS_DX      24
#define STAR_SEL_LEVEL_NUM_X         124
#define STAR_SEL_LEVEL_NUM_X_TWO_DIGITS 119
#define STAR_SEL_LEVEL_NUM_Y         122
#define STAR_SEL_BOTTOM_BAR_Y        160
#define STAR_SEL_PLATE_PITCH         35
#define STAR_SEL_PLATE_X_EVEN        146
#define STAR_SEL_PLATE_MARK_Y        24
#define STAR_SEL_PLATE_NUMBER_Y      8
#define STAR_SEL_PLATE_POINTER_Y     6
#define STAR_SEL_CHAR_POINTER_DX     36
#define STAR_SEL_CHAR_POINTER_DY     8
#define STAR_SEL_FACE_POINTER_X      80
#define STAR_SEL_FACE_POINTER_DY     8
#define STAR_SEL_FACE_TOUCH_X        88
#define STAR_SEL_FACE_TOUCH_WIDTH    80
#define STAR_SEL_FACE_TOUCH_HALF_HEIGHT 40
#define STAR_SEL_FACE_TOUCH_HEIGHT   80
#define STAR_SEL_CHAR_TOUCH_HALF_WIDTH 24
#define STAR_SEL_CHAR_TOUCH_WIDTH    48
#define STAR_SEL_CHAR_TOUCH_HEIGHT   43
#define STAR_SEL_FACE_PRESS_FRAMES   6
#define STAR_SEL_PRESS_FRAMES        3
#define STAR_SEL_PRESS_DEPTH         3
#define STAR_SEL_PLATE_PITCH_3D      0x18000
#define STAR_SEL_PULSE_MUL           10
#define STAR_SEL_BOUNCE_LAUNCH       0x400
#define STAR_SEL_BOUNCE_GRAVITY      0x100
#define STAR_SEL_BOUNCE_DAMPING      0x80
#define STAR_SEL_BOUNCE_STOP         0x180
#define STAR_SEL_FOG_SHIFT           2
#define STAR_SEL_BG0_PRIORITY        2
#define STAR_SEL_BG_SCROLL_Y         4
#define STAR_SEL_BG_PLTT_SIZE        0x1A0
#define STAR_SEL_SUB_BACKDROP_BYTES  2
#define STAR_SEL_OBJ_CHAR_OFFSET     0x2000
#define STAR_SEL_OBJ_LANG_PLTT_SIZE  0x120
#define STAR_SEL_OBJ_ICON_PLTT_SIZE  0xE0
#define STAR_SEL_SUB_OBJ_PLTT_SIZE   0x200
#define STAR_SEL_SUB_OBJ_CHAR_OFFSET 0x4000

enum StarSelFileId {
    FILE_OBJ_STAR_BMD = 0x8015,
    FILE_OBJ_STAR_KARA_BMD = 0x8017,
};

extern "C" {
extern unsigned char s_star_select_character_order[];
extern unsigned short s_star_select_decimal_divisors[];

extern int g_frame_step;
extern PadSample g_pad_data[];
void oam_render10_d_s_star_sel_methods(int, void*, int, int, int, int, int, int, int, int);
extern s8 g_next_sublevel;
extern s32 g_global_timer;
extern u8 g_player_characters[];
extern signed char g_num_lives;
extern OamEntry g_star_sel_plate_mark_selected;
extern OamEntry g_star_sel_plate_mark_unselected;
extern OamEntry* g_star_sel_plate_numbers[];
extern OamEntry* g_star_sel_char_sprites[];
extern OamEntry g_star_sel_bottom_bar_main_course[];
extern OamEntry g_star_sel_bottom_bar_secret_course[];
}
extern unsigned char count_stars(void);
int is_star_collected_in_level(s8 level_id, s32 star_id);

void copy_to_view_mat(const Mat4x3*);

dScStarSel_c::~dScStarSel_c()
{ }

int dScStarSel_c::get_character_slot(unsigned int chr)
{
    unsigned char mode = m_strip_mode;
    if (mode == STAR_SEL_STRIP_FIXED_ORDER) {
        unsigned char* p = s_star_select_character_order;
        int i;
        for (i = 0; i < STAR_SEL_NUM_STRIP_CHARS; i++) {
            if (chr == *p) {
                return i;
            }
            p++;
        }
    } else if (mode >= STAR_SEL_STRIP_MODE_ONE_CHAR) {
        int slot = 0;
        int other;
        for (other = 0; other < STAR_SEL_NUM_STRIP_CHARS; other++) {
            if (SaveImage::is_character_unlocked(other) != 0) {
                if (other == chr) {
                    return slot;
                }
                slot++;
            }
        }
    }
    return 0;
}

int dScStarSel_c::get_cursor_character()
{
    unsigned char mode = m_strip_mode;
    if (mode == STAR_SEL_STRIP_FIXED_ORDER) {
        return s_star_select_character_order[m_char_cursor];
    }
    if (mode >= STAR_SEL_STRIP_MODE_ONE_CHAR) {
        int slot = 0;
        int chr = 0;
        for (; chr < STAR_SEL_NUM_STRIP_CHARS; chr++) {
            if (SaveImage::is_character_unlocked(chr) != 0) {
                if (slot == m_char_cursor) {
                    return chr;
                }
                slot++;
            }
        }
    }
    return 0;
}

void dScStarSel_c::render_coin_score()
{
    int x = STAR_SEL_COIN_NUMBER_RIGHT_X;
    int lvl = sublevel_to_level(g_next_sublevel);
    int coin = SaveImage::get_coin_record(lvl);
    calculate_digits(coin);
    int i;
    for (i = STAR_SEL_NUM_DIGITS - 1; i >= 0; i--) {
        signed char d = m_digits[i];
        if (d >= 0) {
            g_oam::render(0, g_oam::g_numbers[d], x, STAR_SEL_COIN_ROW_Y, STAR_SEL_DIGIT_PALETTE, -1, 0);
            x -= STAR_SEL_DIGIT_WIDTH;
        }
    }
    g_oam::render(0, &g_oam::g_times, x, STAR_SEL_COIN_ROW_Y + STAR_SEL_TIMES_DY, -1, -1, 0);
    g_oam::render(0, &g_oam::COIN, x - STAR_SEL_ICON_DX, STAR_SEL_COIN_ROW_Y, -1, -1, 0);
}

void dScStarSel_c::render_star_count()
{
    int x;
    int y;
    if (sublevel_to_level(g_next_sublevel) >= COURSE_KOOPA1) {
        y = STAR_SEL_BOWSER_COUNTER_Y;
        x = STAR_SEL_STAR_NUMBER_RIGHT_X_BOWSER;
    } else {
        y = STAR_SEL_COUNTER_Y;
        x = STAR_SEL_STAR_NUMBER_RIGHT_X;
    }
    calculate_digits(count_stars());
    {
        int i = STAR_SEL_NUM_DIGITS - 1;
        do {
            signed char d = m_digits[i];
            if (d >= 0) {
                g_oam::render(0, g_oam::g_numbers[d], x, y, STAR_SEL_DIGIT_PALETTE, -1, 0);
                x -= STAR_SEL_DIGIT_WIDTH;
            }
            i--;
        } while (i >= 0);
    }
    g_oam::render(0, &g_oam::g_times, x, y + STAR_SEL_TIMES_DY, -1, -1, 0);
    g_oam::render(0, &g_oam::g_power_star, x - STAR_SEL_ICON_DX, y + STAR_SEL_TIMES_DY, -1, -1, 0);
}

void dScStarSel_c::calculate_digits(int value)
{
    int found = 0;
    int i;
    for (i = 0; i < STAR_SEL_NUM_DIGITS; i++) {
        unsigned short place = s_star_select_decimal_divisors[i];
        int digit = value / place;
        if (digit == 0 && found == 0 && i != STAR_SEL_NUM_DIGITS - 1) {
            m_digits[i] = -1;
        } else {
            found = 1;
            m_digits[i] = digit;
        }
        value = (unsigned short)(value % place);
    }
}

void dScStarSel_c::render_life_count()
{
    int x;
    int y;
    if (sublevel_to_level(g_next_sublevel) >= COURSE_KOOPA1) {
        y = STAR_SEL_BOWSER_COUNTER_Y;
        x = STAR_SEL_LIFE_X_BOWSER;
    } else {
        x = STAR_SEL_LIFE_X;
        y = STAR_SEL_COUNTER_Y;
    }
    g_oam::render(
            0, g_oam::g_life_icons[m_life_icon], x, y + STAR_SEL_TIMES_DY, -1, -1, FX32_ONE, FX32_ONE, 0, -1
    );
    g_oam::render(0, &g_oam::g_times, x + STAR_SEL_ICON_DX, y + STAR_SEL_TIMES_DY, -1, -1, 0);
    calculate_digits((unsigned short)g_num_lives);
    {
        int i = 0;
        x += STAR_SEL_LIFE_DIGITS_DX;
        do {
            signed char d = m_digits[i];
            if (d >= 0) {
                g_oam::render(0, g_oam::g_numbers[d], x, y, STAR_SEL_DIGIT_PALETTE, -1, 0);
                x += STAR_SEL_DIGIT_WIDTH;
            }
            i++;
        } while (i < STAR_SEL_NUM_DIGITS);
    }
}

void dScStarSel_c::update_character_select()
{
    int idx = g_active_player_slot;
    int valid = 0;
    int i;
    if (g_touch_info[idx].held != 0) {
        valid = g_touch_info[idx].edge != 0;
    }
    if (valid != 0) {
        if ((((unsigned char)(g_touch_info[idx].x - STAR_SEL_FACE_TOUCH_X)) < STAR_SEL_FACE_TOUCH_WIDTH)
            && (((unsigned char)((g_touch_info[idx].y - m_face_y) + STAR_SEL_FACE_TOUCH_HALF_HEIGHT))
                < STAR_SEL_FACE_TOUCH_HEIGHT)) {
            m_cursor_target = STAR_SEL_CURSOR_FACE;
            m_picked_char = STAR_SEL_PICKED_FACE;
            m_pick_press_timer = (g_frame_step * STAR_SEL_FACE_PRESS_FRAMES);
            m_anim_mode = STAR_SEL_ANIM_FACE;
            m_exit_delay = STAR_SEL_EXIT_DELAY_FRAMES;
            sound_play_bank2_2_d(g_save_block.file.m_character + NCS_SE_SYS_LETS_GO);
            return;
        }
        if (m_strip_mode <= 1) {
            return;
        }
        if (g_save_block.file.m_character != SEL_CHAR_YOSHI) {
            return;
        }
        for (i = 0; i < STAR_SEL_NUM_STRIP_CHARS; i++) {
            if (SaveImage::is_character_unlocked(i) != 0) {
                int ri = g_active_player_slot;
                if (((unsigned short)((g_touch_info[g_active_player_slot].x - m_char_x[i])
                                      + STAR_SEL_CHAR_TOUCH_HALF_WIDTH))
                    < STAR_SEL_CHAR_TOUCH_WIDTH) {
                    if (((unsigned short)((g_touch_info[ri].y - m_char_y[i]) + STAR_SEL_CHAR_TOUCH_HALF_WIDTH)
                        )
                        < STAR_SEL_CHAR_TOUCH_HEIGHT) {
                        m_cursor_target = STAR_SEL_CURSOR_CHARS;
                        m_char_cursor = get_character_slot(i);
                        g_player_characters[0] = i;
                        g_star_select_picked_character = i;
                        m_picked_char = i;
                        m_pick_press_timer = (g_frame_step * STAR_SEL_PRESS_FRAMES);
                        m_anim_mode = STAR_SEL_ANIM_CHARACTER;
                        m_exit_delay = STAR_SEL_EXIT_DELAY_FRAMES;
                        sound_play_bank2_2_d(g_save_block.file.m_character + NCS_SE_SYS_LETS_GO);
                        return;
                    }
                }
            }
        }

        return;
    }
    if (g_save_block.file.controller_mode == CONTROLLER_MODE_STANDARD) {
        unsigned short ctrl = g_pad_data[0].held;
        if ((ctrl & (PAD_KEY_LEFT | PAD_KEY_RIGHT)) != 0) {
            unsigned short timer = m_char_repeat_timer;
            unsigned char next;
            if (timer != 0) {
                m_char_repeat_timer -= 1;
                return;
            }
            if (m_cursor_shown == STAR_SEL_POINTER_HIDDEN) {
                return;
            }
            if (m_cursor_target != STAR_SEL_CURSOR_CHARS) {
                return;
            }
            if (m_strip_mode < STAR_SEL_STRIP_MODE_TWO_CHARS) {
                return;
            }
            next = m_char_cursor;
            if (ctrl & PAD_KEY_LEFT) {
                if (((g_pad_data[0].pressed & PAD_KEY_LEFT) != 0) || (timer == 0)) {
                    m_char_repeat_timer = (g_pad_data[idx].pressed & PAD_KEY_LEFT)
                            ? (STAR_SEL_REPEAT_FIRST_FRAMES)
                            : (STAR_SEL_REPEAT_HELD_FRAMES);
                    if (m_char_cursor != 0) {
                        next = next - 1;
                    }
                }
            } else if (ctrl & PAD_KEY_RIGHT) {
                if (((g_pad_data[0].pressed & PAD_KEY_RIGHT) != 0) || (timer == 0)) {
                    m_char_repeat_timer = (g_pad_data[idx].pressed & PAD_KEY_RIGHT)
                            ? (STAR_SEL_REPEAT_FIRST_FRAMES)
                            : (STAR_SEL_REPEAT_HELD_FRAMES);
                    if (m_char_cursor != (m_strip_mode - STAR_SEL_STRIP_MODE_ONE_CHAR)) {
                        next = next + 1;
                    }
                }
            }
            if (next == m_char_cursor) {
                return;
            }
            m_char_cursor = next;
            sound_play_bank2_2_d(NCS_SE_COURSE_IN_STAR_CURSOR);
            return;
        }
    }

    m_char_repeat_timer = 0;
}

void dScStarSel_c::on_pending_destroy()
{ }

s32 dScStarSel_c::render()
{
    s32 x;
    s32 i;
    s32 idx;
    dExtSimpleModel_c* plate;
    s32 press_y;
    Mat4x3 mtx;

    render_life_count();
    render_star_count();

    if (sublevel_to_level(g_next_sublevel) < COURSE_KOOPA1) {
        u8 level_num;
        s32 num_x;
        render_coin_score();
        level_num = sublevel_to_level(g_next_sublevel) + 1;
        if (level_num <= STAR_SEL_LAST_LEVEL_NUMBER) {
            if (level_num >= STAR_SEL_TWO_DIGIT_LEVEL) {
                g_oam::render(
                        0,
                        g_oam::g_numbers[level_num / STAR_SEL_TWO_DIGIT_LEVEL],
                        num_x = STAR_SEL_LEVEL_NUM_X_TWO_DIGITS,
                        STAR_SEL_LEVEL_NUM_Y,
                        STAR_SEL_DIGIT_PALETTE,
                        -1,
                        0
                );
                num_x += STAR_SEL_DIGIT_WIDTH;
            } else {
                num_x = STAR_SEL_LEVEL_NUM_X;
            }
            g_oam::render(
                    0,
                    g_oam::g_numbers[level_num % STAR_SEL_TWO_DIGIT_LEVEL],
                    num_x,
                    STAR_SEL_LEVEL_NUM_Y,
                    STAR_SEL_DIGIT_PALETTE,
                    -1,
                    0
            );
        }
    }

    if (sublevel_to_level(g_next_sublevel) <= COURSE_RAINBOW_CRUISE) {
        G3i_PerspectiveW_(
                FX_SinIdx(STAR_SEL_FOV_IDX),
                FX_CosIdx(STAR_SEL_FOV_IDX),
                FX32_CONST(4.0 / 3.0),
                FX32_ONE,
                FX32_CONST(5000),
                FX32_ONE,
                1,
                0
        );
        G3i_LookAt_(
                &s_star_select_camera_pos,
                &s_star_select_camera_up,
                &s_star_select_camera_target,
                true,
                (MtxFx43*)&mtx
        );
        copy_to_view_mat(&mtx);

        x = -((m_plate_count - 1) * STAR_SEL_PLATE_PITCH_3D / 2);
        for (i = 1; i <= m_plate_count; i++) {
            matrix4_x3_from_translation(&g_scratch_mtx, x, FX32_CONST(40), 0);
            if (i - 1 == m_selected_plate) {
                matrix4_x3_apply_in_place_to_rotation_y(&g_scratch_mtx, (g_global_timer * DEG(4.21875)));
                matrix4_x3_apply_in_place_to_scale(
                        &g_scratch_mtx, FX32_CONST(1.25), FX32_CONST(1.25), FX32_CONST(1.25)
                );
            }
            idx = is_star_collected_in_level(g_next_sublevel, i) == 0;
            plate = &models[idx];
            plate->mat4x3 = g_scratch_mtx;
            plate->render(0);
            x += FX32_CONST(24);
        }

        for (i = 0; i < m_plate_count; i++) {
            if ((m_plate_mask >> i) & 1) {
                if (i == m_selected_plate) {
                    g_oam::render_sub(&g_star_sel_plate_mark_selected, m_plate_x[i], STAR_SEL_PLATE_MARK_Y);
                } else {
                    g_oam::render_sub(&g_star_sel_plate_mark_unselected, m_plate_x[i], STAR_SEL_PLATE_MARK_Y);
                }
            }
            g_oam::render(0, g_star_sel_plate_numbers[i], m_plate_x[i], STAR_SEL_PLATE_NUMBER_Y, -1, -1, 0);
        }

        if (m_cursor_shown != STAR_SEL_POINTER_HIDDEN) {
            if (m_cursor_target == STAR_SEL_CURSOR_PLATES) {
                g_oam::render_sub(
                        &g_oam::g_pointer_down, m_plate_x[m_selected_plate], STAR_SEL_PLATE_POINTER_Y
                );
            } else if (m_cursor_target == STAR_SEL_CURSOR_CHARS) {
                int slot = get_cursor_character();
                g_oam::render_sub(
                        &g_oam::g_pointer_right,
                        m_char_x[slot] - STAR_SEL_CHAR_POINTER_DX,
                        m_char_y[slot] - STAR_SEL_CHAR_POINTER_DY
                );
            } else {
                g_oam::render_sub(
                        &g_oam::g_pointer_right, STAR_SEL_FACE_POINTER_X, m_face_y + STAR_SEL_FACE_POINTER_DY
                );
            }
        }

        if (m_anim_mode != STAR_SEL_ANIM_NONE) {
            if (m_anim_mode == STAR_SEL_ANIM_FACE) {
                switch (m_face_anim_step) {
                    case 0:
                        m_face_scale_x += FX32_CONST(0.25);
                        if (m_face_scale_x >= FX32_CONST(1.5)) {
                            m_face_scale_x = FX32_CONST(1.5);
                            m_face_anim_step = 1;
                        }
                        break;
                    case 1:
                        m_face_scale_x -= FX32_CONST(0.25);
                        if (m_face_scale_x <= FX32_CONST(1.0)) {
                            m_face_scale_x = FX32_CONST(1.0);
                            m_face_anim_step = STAR_SEL_FACE_STEP_SHRINK;
                        }
                        break;
                    case STAR_SEL_FACE_STEP_SHRINK:
                        m_face_scale_x -= FX32_CONST(0.03125);
                        if (m_exit_delay == 0) {
                            m_face_anim_step = STAR_SEL_FACE_STEP_SPIN;
                        }
                        break;
                    case STAR_SEL_FACE_STEP_SPIN:
                        m_face_scale_x += FX32_CONST(0.0625);
                        m_face_angle += DEG(22.5);
                        break;
                }
                m_face_scale_y = m_face_scale_x;
            } else if (m_anim_mode == STAR_SEL_ANIM_CHARACTER) {
                m_icon_scale_x = (FX32_ONE - FX_CosIdx((u16)(s16)(m_pulse_angle - DEG(90)) >> 4))
                                * STAR_SEL_PULSE_MUL
                        + FX32_ONE;
                m_icon_scale_y = FX32_CONST(1.0);
                m_pulse_angle = (m_pulse_angle + DEG(22.5)) & 0x7fff;
                if (m_pulse_angle == DEG(90)) {
                    m_anim_flip ^= 1;
                }
                if (m_idle_icon_scale != 0) {
                    m_idle_icon_scale += FX32_CONST(1.0);
                    if (m_idle_icon_scale >= FX32_CONST(16.0)) {
                        m_idle_icon_scale = 0;
                    }
                }
            }
        }

        switch (g_save_block.file.m_character) {
            case SEL_CHAR_MARIO:
                g_oam::render(
                        1,
                        g_oam::g_player_select_mario,
                        STAR_SEL_FACE_X,
                        m_face_y,
                        -1,
                        -1,
                        m_face_scale_x,
                        m_face_scale_y,
                        (u16)m_face_angle,
                        -1
                );
                break;
            case SEL_CHAR_LUIGI:
                g_oam::render(
                        1,
                        g_oam::g_player_select_luigi,
                        STAR_SEL_FACE_X,
                        m_face_y,
                        -1,
                        -1,
                        m_face_scale_x,
                        m_face_scale_y,
                        (u16)m_face_angle,
                        -1
                );
                break;
            case SEL_CHAR_WARIO:
                g_oam::render(
                        1,
                        g_oam::g_player_select_wario,
                        STAR_SEL_FACE_X,
                        m_face_y,
                        -1,
                        -1,
                        m_face_scale_x,
                        m_face_scale_y,
                        (u16)m_face_angle,
                        -1
                );
                break;
            case SEL_CHAR_YOSHI:
                g_oam::render(
                        1,
                        g_oam::g_player_select_yoshi,
                        STAR_SEL_FACE_X,
                        m_face_y,
                        -1,
                        -1,
                        m_face_scale_x,
                        m_face_scale_y,
                        (u16)m_face_angle,
                        -1
                );
                for (i = 0; i < STAR_SEL_NUM_STRIP_CHARS; i++) {
                    press_y = 0;
                    if (m_picked_char == i && m_pick_press_timer != 0) {
                        press_y = STAR_SEL_PRESS_DEPTH;
                    }
                    if (SaveImage::is_character_unlocked(i) != 0) {
                        if (m_anim_mode == STAR_SEL_ANIM_CHARACTER) {
                            if (i == get_cursor_character()) {
                                if (m_anim_flip == 0) {
                                    g_oam::render(
                                            1,
                                            g_star_sel_char_sprites[i + STAR_SEL_NUM_STRIP_CHARS],
                                            m_char_x[i],
                                            m_char_y[i],
                                            -1,
                                            -1,
                                            m_icon_scale_x,
                                            m_icon_scale_y,
                                            0,
                                            -1
                                    );
                                    g_oam::render(
                                            1,
                                            g_star_sel_char_sprites[m_char_sprite[i]],
                                            m_char_x[i],
                                            m_char_y[i],
                                            -1,
                                            -1,
                                            m_icon_scale_x,
                                            m_icon_scale_y,
                                            0,
                                            -1
                                    );
                                } else {
                                    g_oam::render(
                                            1,
                                            g_star_sel_char_sprites[m_char_sprite[i ^ ((i != 0) ? 3 : 0)]],
                                            m_char_x[i],
                                            m_char_y[i],
                                            -1,
                                            -1,
                                            m_icon_scale_x,
                                            m_icon_scale_y,
                                            0,
                                            -1
                                    );
                                }
                            } else if (m_idle_icon_scale != 0) {
                                g_oam::render(
                                        1,
                                        g_star_sel_char_sprites[i + STAR_SEL_NUM_STRIP_CHARS],
                                        m_char_x[i],
                                        m_char_y[i],
                                        -1,
                                        -1,
                                        m_idle_icon_scale,
                                        m_idle_icon_scale,
                                        0,
                                        -1
                                );
                                g_oam::render(
                                        1,
                                        g_star_sel_char_sprites[m_char_sprite[i]],
                                        m_char_x[i],
                                        m_char_y[i],
                                        -1,
                                        -1,
                                        m_idle_icon_scale,
                                        m_idle_icon_scale,
                                        0,
                                        -1
                                );
                            }
                        } else {
                            g_oam::render_sub(
                                    g_star_sel_char_sprites[i + STAR_SEL_NUM_STRIP_CHARS],
                                    m_char_x[i],
                                    press_y + m_char_y[i]
                            );
                            g_oam::render_sub(
                                    g_star_sel_char_sprites[m_char_sprite[i]],
                                    m_char_x[i],
                                    press_y + m_char_y[i]
                            );
                        }
                    }
                }
                break;
        }

        if (m_strip_mode <= 1 || g_save_block.file.m_character != SEL_CHAR_YOSHI) {
            if (sublevel_to_level(g_next_sublevel) <= COURSE_RAINBOW_CRUISE) {
                g_oam::render_sub(
                        g_star_sel_bottom_bar_main_course,
                        STAR_SEL_FACE_X,
                        (m_prompt_y_offset >> 8) + STAR_SEL_BOTTOM_BAR_Y
                );
            } else {
                g_oam::render_sub(
                        g_star_sel_bottom_bar_secret_course,
                        STAR_SEL_FACE_X,
                        (m_prompt_y_offset >> 8) + STAR_SEL_BOTTOM_BAR_Y
                );
            }
        }
    }
    return 1;
}

extern "C" {
extern dFdBrightness_c* g_scene_fader;
extern dFdColor_c g_scene_color_fader;
}

s32 dScStarSel_c::behavior()
{
    u8 hit;
    int pressed;
    s32 cur;
    u32 found;
    s32 i;
    long tx;
    s32 number;
    u8 val;
    unsigned char idx;

    if (g_scene_fader->is_at_start() != 0) {
        dec_if_above0_byte(&m_plate_press_timer);
        dec_if_above0_byte(&m_pick_press_timer);
        if (m_exit_delay != 0
            || (sublevel_to_level(g_next_sublevel) > COURSE_RAINBOW_CRUISE && is_button_input_valid() != 0)) {
            if (m_exit_delay != 0) {
                m_exit_delay -= g_frame_step;
            }
            if (m_exit_delay == 0
                || (sublevel_to_level(g_next_sublevel) > COURSE_RAINBOW_CRUISE && is_button_input_valid() != 0
                )) {
                start_scene_fade(PROFILE_STAGE, 0, FADE_COLOR_BLACK);
                g_scene_color_fader.color = GX_RGB(31, 31, 31);
                if (sublevel_to_level(g_next_sublevel) <= COURSE_RAINBOW_CRUISE) {
                    g_next_star_id = m_selected_plate + 1;
                } else {
                    g_next_star_id = 1;
                }
            }
        } else if (m_cursor_shown != STAR_SEL_POINTER_HIDDEN && is_button_input_valid() != 0) {
            val = m_cursor_target;
            if (val == 0 && m_strip_mode > 1 && g_save_block.file.m_character == SEL_CHAR_YOSHI) {
                m_cursor_target = STAR_SEL_CURSOR_FACE;
                sound_play_bank2_2_d(NCS_SE_COURSE_IN_STAR_CURSOR);
            } else if (m_anim_mode == STAR_SEL_ANIM_NONE) {
                if (val == 1) {
                    number = get_cursor_character();
                    g_player_characters[0] = number;
                    g_star_select_picked_character = number;
                    m_picked_char = number;
                    m_pick_press_timer = g_frame_step * STAR_SEL_PRESS_FRAMES;
                    m_anim_mode = STAR_SEL_ANIM_CHARACTER;
                } else {
                    m_cursor_target = STAR_SEL_CURSOR_FACE;
                    m_picked_char = STAR_SEL_PICKED_FACE;
                    m_pick_press_timer = g_frame_step * STAR_SEL_FACE_PRESS_FRAMES;
                    m_anim_mode = STAR_SEL_ANIM_FACE;
                }
                m_exit_delay = STAR_SEL_EXIT_DELAY_FRAMES;
                sound_play_bank2_2_d(g_save_block.file.m_character + NCS_SE_SYS_LETS_GO);
            }
        } else if (sublevel_to_level(g_next_sublevel) <= COURSE_RAINBOW_CRUISE) {
            idx = g_active_player_slot;
            cur = m_selected_plate;
            found = 0;
            val = g_touch_info[idx].held;
            if (val != 0) {
                number = m_plate_count;
                i = 0;
                if (number > 0) {
                    TouchSample* touch = &g_touch_info[idx];
                    tx = touch->x;
                    do {
                        if ((u8)(tx - m_plate_x[i] + 8) < 16 && g_touch_info[idx].y < 40
                            && ((m_plate_mask >> i) & 1)) {
                            hit = (val != 0 && g_touch_info[idx].edge != 0);
                            if (hit != 0 || cur != i) {
                                m_plate_press_timer = g_frame_step * STAR_SEL_PRESS_FRAMES;
                            }
                            if (cur != i) {
                                cur = i;
                                sound_play_bank2_2_d(NCS_SE_COURSE_IN_STAR_CURSOR);
                            }
                            m_cursor_target = STAR_SEL_CURSOR_PLATES;
                            found = 1;
                            break;
                        }
                        i++;
                    } while (i < number);
                }
            }
            if (found == 0 && m_cursor_shown == STAR_SEL_POINTER_SHOWN
                && m_cursor_target == STAR_SEL_CURSOR_PLATES
                && g_save_block.file.controller_mode == CONTROLLER_MODE_STANDARD) {
                if (g_pad_data[0].held & PAD_KEY_LEFT) {
                    pressed = g_pad_data[0].pressed & PAD_KEY_LEFT;
                    if (pressed != 0 || m_plate_repeat_timer == 0) {
                        m_plate_repeat_timer
                                = pressed ? STAR_SEL_REPEAT_FIRST_FRAMES : STAR_SEL_REPEAT_HELD_FRAMES;
                        if (cur != 0) {
                            u8 mask = m_plate_mask;
                            cur--;
                            while (!((mask >> cur) & 1)) {
                                cur--;
                            }
                            sound_play_bank2_2_d(NCS_SE_COURSE_IN_STAR_CURSOR);
                        }
                    }
                } else if (g_pad_data[0].held & PAD_KEY_RIGHT) {
                    pressed = g_pad_data[0].pressed & PAD_KEY_RIGHT;
                    if (pressed != 0 || m_plate_repeat_timer == 0) {
                        m_plate_repeat_timer
                                = pressed ? STAR_SEL_REPEAT_FIRST_FRAMES : STAR_SEL_REPEAT_HELD_FRAMES;
                        if (cur < m_plate_count - 1) {
                            u8 mask = m_plate_mask;
                            cur++;
                            while (!((mask >> cur) & 1)) {
                                cur++;
                            }
                            sound_play_bank2_2_d(NCS_SE_COURSE_IN_STAR_CURSOR);
                        }
                    }
                }
            }
            if (m_selected_plate != cur) {
                m_selected_plate = cur;
                DialogMessage::display_star_name_for_star_select((s16)cur);
                m_plate_press_timer = g_frame_step * STAR_SEL_PRESS_FRAMES;
            }
            if (m_anim_mode == STAR_SEL_ANIM_NONE) {
                update_character_select();
            }
        }

        if (sublevel_to_level(g_next_sublevel) <= COURSE_RAINBOW_CRUISE) {
            if (m_cursor_shown == STAR_SEL_POINTER_HIDDEN) {
                if (is_button_input_valid() != 0
                    || (g_save_block.file.controller_mode == CONTROLLER_MODE_STANDARD
                        && (g_pad_data[g_active_player_slot].pressed & PAD_PLUS_KEY_MASK))) {
                    sound_play_bank2_2_d(NCS_SE_COURSE_IN_STAR_CURSOR);
                    if (g_save_block.file.controller_mode == CONTROLLER_MODE_STANDARD
                        && (g_pad_data[0].pressed & (PAD_KEY_LEFT | PAD_KEY_RIGHT))) {
                        m_cursor_shown = STAR_SEL_POINTER_WOKEN;
                    } else {
                        m_cursor_shown = STAR_SEL_POINTER_SHOWN;
                    }
                    if (sublevel_to_level(g_next_sublevel) <= COURSE_RAINBOW_CRUISE) {
                        m_cursor_target = STAR_SEL_CURSOR_PLATES;
                    } else if (m_strip_mode > 1 && g_save_block.file.m_character == SEL_CHAR_YOSHI) {
                        m_cursor_target = STAR_SEL_CURSOR_CHARS;
                        if (m_strip_mode != STAR_SEL_STRIP_FIXED_ORDER) {
                            m_char_cursor = 0;
                        } else {
                            m_char_cursor = 1;
                        }
                    } else {
                        m_cursor_target = STAR_SEL_CURSOR_FACE;
                    }
                }
            } else if (m_cursor_shown == STAR_SEL_POINTER_WOKEN) {
                if (g_pad_data[0].pressed != 0) {
                    m_cursor_shown = STAR_SEL_POINTER_SHOWN;
                }
            } else if (g_save_block.file.controller_mode == CONTROLLER_MODE_STANDARD
                       && (g_pad_data[0].held & (PAD_KEY_UP | PAD_KEY_DOWN))) {
                u16 keys = g_pad_data[0].pressed;
                if (keys & PAD_KEY_UP) {
                    if (m_cursor_target != STAR_SEL_CURSOR_PLATES) {
                        m_cursor_target -= 1;
                        if (m_cursor_target == STAR_SEL_CURSOR_CHARS) {
                            if (m_strip_mode > 1 && g_save_block.file.m_character == SEL_CHAR_YOSHI) {
                                if (m_strip_mode != STAR_SEL_STRIP_FIXED_ORDER) {
                                    m_char_cursor = 0;
                                } else {
                                    m_char_cursor = 1;
                                }
                            } else {
                                m_cursor_target = STAR_SEL_CURSOR_PLATES;
                            }
                        }
                        sound_play_bank2_2_d(NCS_SE_COURSE_IN_STAR_CURSOR);
                    }
                } else if (keys & PAD_KEY_DOWN) {
                    if (m_cursor_target != STAR_SEL_CURSOR_FACE) {
                        m_cursor_target += 1;
                        if (m_cursor_target == STAR_SEL_CURSOR_CHARS) {
                            if (m_strip_mode > 1 && g_save_block.file.m_character == SEL_CHAR_YOSHI) {
                                if (m_strip_mode != STAR_SEL_STRIP_FIXED_ORDER) {
                                    m_char_cursor = 0;
                                } else {
                                    m_char_cursor = 1;
                                }
                            } else {
                                m_cursor_target = STAR_SEL_CURSOR_FACE;
                            }
                        }
                        sound_play_bank2_2_d(NCS_SE_COURSE_IN_STAR_CURSOR);
                    }
                }
            }

            if (m_strip_mode <= 1 || g_save_block.file.m_character != SEL_CHAR_YOSHI) {
                if (m_bounce_delay != 0) {
                    m_bounce_delay -= 1;
                    if (m_bounce_delay == 0) {
                        m_prompt_y_offset = 0;
                        m_bounce_launch = -STAR_SEL_BOUNCE_LAUNCH;
                        m_bounce_velocity = m_bounce_launch;
                        m_bounce_phase = 1;
                    }
                } else {
                    if (!(m_bounce_phase & STAR_SEL_BOUNCE_BELOW)) {
                        m_bounce_velocity += STAR_SEL_BOUNCE_GRAVITY;
                        if (m_bounce_velocity >= 0) {
                            m_bounce_phase = 1;
                        }
                    } else {
                        m_bounce_velocity -= STAR_SEL_BOUNCE_GRAVITY;
                        if (m_bounce_velocity >= 0) {
                            m_bounce_phase = STAR_SEL_BOUNCE_BELOW_TURNED;
                        }
                    }
                    m_prompt_y_offset += m_bounce_velocity;
                    if (m_bounce_phase == 1 && m_prompt_y_offset >= 0) {
                        m_bounce_phase = STAR_SEL_BOUNCE_BELOW;
                    } else if (m_bounce_phase == STAR_SEL_BOUNCE_BELOW_TURNED && m_prompt_y_offset <= 0) {
                        m_bounce_launch += STAR_SEL_BOUNCE_DAMPING;
                        if (m_bounce_launch >= -STAR_SEL_BOUNCE_STOP) {
                            m_bounce_delay = STAR_SEL_BOUNCE_DELAY_FRAMES;
                            m_prompt_y_offset = 0;
                        } else {
                            m_bounce_velocity = m_bounce_launch;
                            m_bounce_phase = 1;
                        }
                    }
                }
            }
        }
    }
    dec_if_above0_short(&m_plate_repeat_timer);
    return 1;
}

s32 dScStarSel_c::cleanup_resources()
{
    clean_common_model_data_arr();
    Audio::unset_player_voice_group();
    GX_SetDispSelect(GX_DISP_SELECT_MAIN_SUB);
    return 1;
}

enum ZN12DScStarSelC13InitResourcesEvAssetId {
    ASSET_D_2D_BTM_ICON_NCG_BIN = 0x0229,
    ASSET_D_2D_BTM_ICON_NCL_BIN = 0x022a,
    ASSET_D_2D_PLAYER_SELECT_KOOPA_BG_NCG_BIN = 0x023f,
    ASSET_D_2D_PLAYER_SELECT_KOOPA_BG_NCL_BIN = 0x0240,
    ASSET_D_2D_PLAYER_SELECT_KOOPA_BG_NSC_BIN = 0x0241,
    ASSET_D_2D_PLAYER_SELECT_LUIGI_8BIT_NCG_BIN = 0x0242,
    ASSET_D_2D_PLAYER_SELECT_LUIGI_8BIT_NCL_BIN = 0x0243,
    ASSET_D_2D_PLAYER_SELECT_MARIO_8BIT_NCG_BIN = 0x0244,
    ASSET_D_2D_PLAYER_SELECT_MARIO_8BIT_NCL_BIN = 0x0245,
    ASSET_D_2D_PLAYER_SELECT_WARIO_8BIT_NCG_BIN = 0x0246,
    ASSET_D_2D_PLAYER_SELECT_WARIO_8BIT_NCL_BIN = 0x0247,
    ASSET_D_2D_PLAYER_SELECT_YOSHI_8BIT_NCG_BIN = 0x0248,
    ASSET_D_2D_PLAYER_SELECT_YOSHI_8BIT_NCL_BIN = 0x0249,
    ASSET_D_2D_SCENARIO_PLAYER_SELECT_COURSE_NUMBER_BG_NCG_BIN = 0x024a,
    ASSET_D_2D_SCENARIO_PLAYER_SELECT_COURSE_NUMBER_BG_NCL_BIN = 0x024b,
    ASSET_D_2D_SCENARIO_PLAYER_SELECT_COURSE_NUMBER_BG_NSC_BIN = 0x024c,
    ASSET_D_2D_SCENARIO_PLAYER_SELECT_NCG_BIN = 0x024d,
    ASSET_D_2D_SCENARIO_PLAYER_SELECT_NCL_BIN = 0x024e,
    ASSET_D_2D_SCENARIO_PLAYER_SELECT_COURSE_NUMBER_BG_F_NCG_BIN = 0x025f,
    ASSET_D_2D_SCENARIO_PLAYER_SELECT_COURSE_NUMBER_BG_G_NCG_BIN = 0x0260,
    ASSET_D_2D_SCENARIO_PLAYER_SELECT_COURSE_NUMBER_BG_I_NCG_BIN = 0x0261,
    ASSET_D_2D_SCENARIO_PLAYER_SELECT_COURSE_NUMBER_BG_S_NCG_BIN = 0x0262,
    ASSET_D_2D_SCENARIO_PLAYER_SELECT_F_NCG_BIN = 0x0263,
    ASSET_D_2D_SCENARIO_PLAYER_SELECT_G_NCG_BIN = 0x0264,
    ASSET_D_2D_SCENARIO_PLAYER_SELECT_I_NCG_BIN = 0x0265,
    ASSET_D_2D_SCENARIO_PLAYER_SELECT_S_NCG_BIN = 0x0266,
    ASSET_D_2D_CMN_ICON_E_NCG_BIN = 0x0269,
    ASSET_D_2D_CMN_ICON_F_NCG_BIN = 0x026a,
    ASSET_D_2D_CMN_ICON_G_NCG_BIN = 0x026c,
    ASSET_D_2D_CMN_ICON_I_NCG_BIN = 0x026e,
    ASSET_D_2D_CMN_ICON_S_NCG_BIN = 0x0270
};

extern "C" {
void enable3_d_engines(void);
void* load_file(int);
void decompress_lz16(void*, void*);

extern u8 g_main_screen_layers;
extern u8 g_sub_screen_layers;
}
int is_star_collected(int, int);

s32 dScStarSel_c::init_resources()
{
    void* file;
    s32 star_no;
    u8 collected;
    s32 any_missing;
    u8 plate;
    u32 total_stars;
    u8 level;
    u8 count;
    u8 plate_x;
    s32 i;
    s32 chr;
    u8 unlocked;
    s32 row;
    u8 char_y;
    u8 char_sprite;
    s32 placed;
    s32 step_idx;
    s8* y_step;
    s32 next_chr;
    u8 char_x;

    load_text_narcs();
    load_archive(ARCHIVE_AR0);
    enable3_d_engines();
    Audio::load_initial_group(STAR_SEL_SOUND_GROUP);
    if (g_next_sublevel == SUBLEVEL_KOOPA1_BOSS || g_next_sublevel == SUBLEVEL_KOOPA2_BOSS
        || g_next_sublevel == SUBLEVEL_KOOPA3_BOSS) {
        Audio::load_and_set_music_layer1(NCS_BGM_KUPPAMSG);
        sound_play_bank3_2_d(NCS_SE_SCT_KPP_MESSAGE_MUTE);
    } else {
        Audio::load_and_set_music_layer1(NCS_BGM_START);
    }
    GX_SetDispSelect(GX_DISP_SELECT_MAIN_SUB);
    ::initialise3_d_graphics(0);
    G3X_SetClearColor(GX_RGB(31, 31, 31), 0x1F, GX_RGB(31, 31, 31), GX_RGB(31, 1, 0), false);
    Gfx::disable_all_banks();
    GX_SetBankForTex(GX_VRAM_TEX_01_AB);
    GX_SetBankForTexPltt(GX_VRAM_TEXPLTT_01234_EF);
    GX_SetBankForBG(GX_VRAM_BG_128_C);
    GX_SetBankForOBJ(GX_VRAM_OBJ_16_G);
    GX_SetBankForSubBG(GX_VRAM_SUB_BG_32_H);
    GX_SetBankForSubOBJ(GX_VRAM_SUB_OBJ_128_D);
    GX_SetBankForSubOBJExtPltt(GX_VRAM_SUB_OBJEXTPLTT_0_I);
    GX_SetOBJVRamModeChar(GX_OBJVRAMMODE_CHAR_2D);
    GXS_SetOBJVRamModeChar(GX_OBJVRAMMODE_CHAR_2D);
    GX_SetGraphicsMode(GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BG0_AS_3D);
    GXS_SetGraphicsMode(GX_BGMODE_0);
    GX_SetBGScrOffset(1);
    GX_SetPower(GX_POWER_ALL);
    GX_DispOn();
    GXS_DispOn();
    G3X_SetFog(false, 0, STAR_SEL_FOG_SHIFT, FX32_ONE);
    initialise_vram_globals();
    models[0].load_and_set_file(FILE_OBJ_STAR_BMD, 1, -1);
    models[1].load_and_set_file(FILE_OBJ_STAR_KARA_BMD, 1, -1);
    G2_SetBG0Priority(STAR_SEL_BG0_PRIORITY);
    g_main_screen_layers = DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG3 | DISPLAY_LAYER_OBJ;
    G2_SetBG3Priority(0);
    G2_SetBG3ControlText(
            GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0xb800, GX_BG_CHARBASE_0x00000
    );
    G2_BG3Mosaic(0);
    load_font(0);
    if (sublevel_to_level(g_next_sublevel) >= COURSE_KOOPA1) {
        G2_SetBG2Priority(1);
        G2_SetBG2ControlText(
                GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0xb000, GX_BG_CHARBASE_0x10000
        );
        G2_BG2Mosaic(0);
        file = load_file(ASSET_D_2D_PLAYER_SELECT_KOOPA_BG_NCG_BIN);
        decompress_lz16(file, G2_GetBG2CharPtr());
        deallocate(file);
        file = load_file(ASSET_D_2D_PLAYER_SELECT_KOOPA_BG_NCL_BIN);
        GX_LoadBGPltt(file, 0, STAR_SEL_BG_PLTT_SIZE);
        GXS_LoadBGPltt(file, 0, STAR_SEL_SUB_BACKDROP_BYTES);
        deallocate(file);
        file = load_file(ASSET_D_2D_PLAYER_SELECT_KOOPA_BG_NSC_BIN);
        decompress_lz16(file, G2_GetBG2ScrPtr());
        deallocate(file);
        set_bg2_offset(0, 0);
        g_main_screen_layers |= DISPLAY_LAYER_BG2;
        g_main_screen_layers &= ~DISPLAY_LAYER_BG0;
    } else {
        G2_SetBG2Priority(1);
        G2_SetBG2ControlText(
                GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0xb000, GX_BG_CHARBASE_0x10000
        );
        G2_BG2Mosaic(0);
        if (get_owner_language() == OS_LANGUAGE_SPANISH) {
            file = load_file(ASSET_D_2D_SCENARIO_PLAYER_SELECT_COURSE_NUMBER_BG_S_NCG_BIN);
        } else if (get_owner_language() == OS_LANGUAGE_ITALIAN) {
            file = load_file(ASSET_D_2D_SCENARIO_PLAYER_SELECT_COURSE_NUMBER_BG_I_NCG_BIN);
        } else if (get_owner_language() == OS_LANGUAGE_GERMAN) {
            file = load_file(ASSET_D_2D_SCENARIO_PLAYER_SELECT_COURSE_NUMBER_BG_G_NCG_BIN);
        } else if (get_owner_language() == OS_LANGUAGE_FRENCH) {
            file = load_file(ASSET_D_2D_SCENARIO_PLAYER_SELECT_COURSE_NUMBER_BG_F_NCG_BIN);
        } else {
            file = load_file(ASSET_D_2D_SCENARIO_PLAYER_SELECT_COURSE_NUMBER_BG_NCG_BIN);
        }
        decompress_lz16(file, G2_GetBG2CharPtr());
        deallocate(file);
        file = load_file(ASSET_D_2D_SCENARIO_PLAYER_SELECT_COURSE_NUMBER_BG_NCL_BIN);
        GX_LoadBGPltt(file, 0, STAR_SEL_BG_PLTT_SIZE);
        deallocate(file);
        file = load_file(ASSET_D_2D_SCENARIO_PLAYER_SELECT_COURSE_NUMBER_BG_NSC_BIN);
        decompress_lz16(file, G2_GetBG2ScrPtr());
        deallocate(file);
        set_bg2_offset(0, -STAR_SEL_BG_SCROLL_Y);
        g_main_screen_layers |= DISPLAY_LAYER_BG2;
        GXS_LoadBGPltt(&s_star_select_sub_backdrop_color, 0, STAR_SEL_SUB_BACKDROP_BYTES);
    }
    if (get_owner_language() == OS_LANGUAGE_SPANISH) {
        file = load_file(ASSET_D_2D_CMN_ICON_S_NCG_BIN);
    } else if (get_owner_language() == OS_LANGUAGE_ITALIAN) {
        file = load_file(ASSET_D_2D_CMN_ICON_I_NCG_BIN);
    } else if (get_owner_language() == OS_LANGUAGE_GERMAN) {
        file = load_file(ASSET_D_2D_CMN_ICON_G_NCG_BIN);
    } else if (get_owner_language() == OS_LANGUAGE_FRENCH) {
        file = load_file(ASSET_D_2D_CMN_ICON_F_NCG_BIN);
    } else {
        file = load_file(ASSET_D_2D_CMN_ICON_E_NCG_BIN);
    }
    decompress_lz16(file, G2_GetOBJCharPtr());
    deallocate(file);
    file = load_file(ASSET_D_2D_BTM_ICON_NCG_BIN);
    decompress_lz16(file, (u8*)G2_GetOBJCharPtr() + STAR_SEL_OBJ_CHAR_OFFSET);
    deallocate(file);
    if (get_owner_language() == OS_LANGUAGE_SPANISH) {
        file = load_file(STAR_SEL_ARCHIVE_ES + STAR_SEL_PLTT_FILE_INDEX);
    } else if (get_owner_language() == OS_LANGUAGE_ITALIAN) {
        file = load_file(STAR_SEL_ARCHIVE_IT + STAR_SEL_PLTT_FILE_INDEX);
    } else if (get_owner_language() == OS_LANGUAGE_GERMAN) {
        file = load_file(STAR_SEL_ARCHIVE_DE + STAR_SEL_PLTT_FILE_INDEX);
    } else if (get_owner_language() == OS_LANGUAGE_FRENCH) {
        file = load_file(STAR_SEL_ARCHIVE_FR + STAR_SEL_PLTT_FILE_INDEX);
    } else {
        file = load_file(STAR_SEL_ARCHIVE_EN + STAR_SEL_PLTT_FILE_INDEX);
    }
    GX_LoadOBJPltt(file, 0, STAR_SEL_OBJ_LANG_PLTT_SIZE);
    deallocate(file);
    file = load_file(ASSET_D_2D_BTM_ICON_NCL_BIN);
    GX_LoadOBJPltt(file, STAR_SEL_OBJ_LANG_PLTT_SIZE, STAR_SEL_OBJ_ICON_PLTT_SIZE);
    deallocate(file);
    if (get_owner_language() == OS_LANGUAGE_SPANISH) {
        file = load_file(ASSET_D_2D_SCENARIO_PLAYER_SELECT_S_NCG_BIN);
    } else if (get_owner_language() == OS_LANGUAGE_ITALIAN) {
        file = load_file(ASSET_D_2D_SCENARIO_PLAYER_SELECT_I_NCG_BIN);
    } else if (get_owner_language() == OS_LANGUAGE_GERMAN) {
        file = load_file(ASSET_D_2D_SCENARIO_PLAYER_SELECT_G_NCG_BIN);
    } else if (get_owner_language() == OS_LANGUAGE_FRENCH) {
        file = load_file(ASSET_D_2D_SCENARIO_PLAYER_SELECT_F_NCG_BIN);
    } else {
        file = load_file(ASSET_D_2D_SCENARIO_PLAYER_SELECT_NCG_BIN);
    }
    decompress_lz16(file, G2S_GetOBJCharPtr());
    deallocate(file);
    file = load_file(ASSET_D_2D_SCENARIO_PLAYER_SELECT_NCL_BIN);
    GXS_LoadOBJPltt(file, 0, STAR_SEL_SUB_OBJ_PLTT_SIZE);
    deallocate(file);
    g_player_characters[0] = g_save_block.file.m_character;
    switch (g_save_block.file.m_character) {
        case SEL_CHAR_MARIO:
            file = load_file(ASSET_D_2D_PLAYER_SELECT_MARIO_8BIT_NCG_BIN);
            decompress_lz16(file, (u8*)G2S_GetOBJCharPtr() + STAR_SEL_SUB_OBJ_CHAR_OFFSET);
            deallocate(file);
            file = load_file(ASSET_D_2D_PLAYER_SELECT_MARIO_8BIT_NCL_BIN);
            GXS_BeginLoadOBJExtPltt();
            GXS_LoadOBJExtPltt(file, 0, STAR_SEL_SUB_OBJ_PLTT_SIZE);
            GXS_EndLoadOBJExtPltt();
            deallocate(file);
            break;
        case SEL_CHAR_LUIGI:
            file = load_file(ASSET_D_2D_PLAYER_SELECT_LUIGI_8BIT_NCG_BIN);
            decompress_lz16(file, (u8*)G2S_GetOBJCharPtr() + STAR_SEL_SUB_OBJ_CHAR_OFFSET);
            deallocate(file);
            file = load_file(ASSET_D_2D_PLAYER_SELECT_LUIGI_8BIT_NCL_BIN);
            GXS_BeginLoadOBJExtPltt();
            GXS_LoadOBJExtPltt(file, 0, STAR_SEL_SUB_OBJ_PLTT_SIZE);
            GXS_EndLoadOBJExtPltt();
            deallocate(file);
            break;
        case SEL_CHAR_WARIO:
            file = load_file(ASSET_D_2D_PLAYER_SELECT_WARIO_8BIT_NCG_BIN);
            decompress_lz16(file, (u8*)G2S_GetOBJCharPtr() + STAR_SEL_SUB_OBJ_CHAR_OFFSET);
            deallocate(file);
            file = load_file(ASSET_D_2D_PLAYER_SELECT_WARIO_8BIT_NCL_BIN);
            GXS_BeginLoadOBJExtPltt();
            GXS_LoadOBJExtPltt(file, 0, STAR_SEL_SUB_OBJ_PLTT_SIZE);
            GXS_EndLoadOBJExtPltt();
            deallocate(file);
            break;
        case SEL_CHAR_YOSHI:
            file = load_file(ASSET_D_2D_PLAYER_SELECT_YOSHI_8BIT_NCG_BIN);
            decompress_lz16(file, (u8*)G2S_GetOBJCharPtr() + STAR_SEL_SUB_OBJ_CHAR_OFFSET);
            deallocate(file);
            file = load_file(ASSET_D_2D_PLAYER_SELECT_YOSHI_8BIT_NCL_BIN);
            GXS_BeginLoadOBJExtPltt();
            GXS_LoadOBJExtPltt(file, 0, STAR_SEL_SUB_OBJ_PLTT_SIZE);
            GXS_EndLoadOBJExtPltt();
            deallocate(file);
            break;
    }

    level = sublevel_to_level(g_next_sublevel);
    if ((u32)level <= STAR_SEL_LAST_COURSE_LEVEL) {
        collected = 0;
        any_missing = 0;
        plate = 0;
        total_stars = count_stars_collected_in_level_to_display(level);
        if (is_star_collected(level, 0) != 0) {
            total_stars = (u8)(total_stars - 1);
        }
        m_selected_plate = STAR_SEL_PLATE_NONE;
        m_plate_mask = 0;
        star_no = 1;
        if ((u32)collected < total_stars) {
            do {
                if (is_star_collected(level, star_no) != 0) {
                    m_plate_mask |= (u8)(1 << plate);
                    collected += 1;
                } else {
                    if (m_selected_plate == STAR_SEL_PLATE_NONE) {
                        m_selected_plate = plate;
                        m_plate_mask |= (u8)(1 << plate);
                    }
                    any_missing = 1;
                }
                plate += 1;
                star_no += 1;
            } while ((u32)collected < total_stars);
        }
        m_plate_count = plate;
        if ((any_missing == 0) && (total_stars != STAR_SEL_STARS_PER_COURSE)) {
            m_plate_count += 1;
            if (m_selected_plate == STAR_SEL_PLATE_NONE) {
                m_selected_plate = plate;
                m_plate_mask |= (u8)(1 << plate);
            }
        }
        if (m_selected_plate == STAR_SEL_PLATE_NONE) {
            m_selected_plate = 0;
        }
        count = m_plate_count;
        if (count & 1)
            plate_x = STAR_SEL_FACE_X;
        else
            plate_x = STAR_SEL_PLATE_X_EVEN;
        plate_x -= (count >> 1) * STAR_SEL_PLATE_PITCH;
        for (i = 0; i < m_plate_count; i++) {
            m_plate_x[i] = plate_x;
            plate_x += STAR_SEL_PLATE_PITCH;
        }
    }

    if (sublevel_to_level(g_next_sublevel) <= COURSE_EX_WARIO) {
        DialogMessage::display_course_name_for_star_select((s16)sublevel_to_level(g_next_sublevel));
        if (sublevel_to_level(g_next_sublevel) <= COURSE_RAINBOW_CRUISE) {
            DialogMessage::display_star_name_for_star_select(m_selected_plate);
        }
        set_bg3_offset(0, -STAR_SEL_BG_SCROLL_Y);
    } else {
        g_main_screen_layers &= ~DISPLAY_LAYER_BG3;
    }

    chr = 0;
    m_strip_mode = 0;
    do {
        if (SaveImage::is_character_unlocked(chr) != 0) {
            m_strip_mode++;
        }
        chr += 1;
    } while (chr < STAR_SEL_NUM_CHARACTERS);

    if (sublevel_to_level(g_next_sublevel) <= COURSE_RAINBOW_CRUISE) {
        if ((m_strip_mode != 1) && (g_save_block.file.m_character == SEL_CHAR_YOSHI)) {
            m_face_y = STAR_SEL_FACE_Y_LOW;
            m_bounce_delay = 0;
        } else {
            m_face_y = STAR_SEL_FACE_Y;
            m_bounce_delay = 0;
        }
        unlocked = m_strip_mode;
        row = unlocked - 1;
        char_x = s_star_select_char_x_start[row];
        char_y = s_star_select_char_y_start[row];
        if ((u32)unlocked > 1U) {
            placed = 0;
            next_chr = 0;
            char_sprite = s_star_select_char_sprite_start[row];
            step_idx = (unlocked - 2) * STAR_SEL_NUM_CHARACTERS;
            if (row > 0) {
                y_step = &s_star_select_char_y_step[step_idx];
                do {
                    if (SaveImage::is_character_unlocked(next_chr) != 0) {
                        m_char_x[next_chr] = char_x;
                        m_char_y[next_chr] = char_y;
                        m_char_sprite[next_chr] = char_sprite;
                        placed += 1;
                        char_x = (char_x + s_star_select_char_x_step[step_idx]);
                        char_y = (char_y + *y_step);
                        char_sprite = (char_sprite + 1);
                        y_step += 1;
                        step_idx += 1;
                    }
                    next_chr += 1;
                } while (placed < (m_strip_mode - 1));
            }
        }
    }

    m_picked_char = STAR_SEL_PICKED_NONE;
    m_cursor_shown = 0;
    m_cursor_target = 0;
    m_face_scale_x = FX32_CONST(1.0);
    m_face_scale_y = FX32_CONST(1.0);
    m_idle_icon_scale = FX32_CONST(1.0);
    m_face_angle = 0;
    m_anim_mode = 0;
    m_face_anim_step = 0;
    m_face_angle = 0;
    m_bounce_delay = STAR_SEL_BOUNCE_DELAY_FRAMES;
    m_anim_flip = 0;
    g_sub_screen_layers = DISPLAY_LAYER_OBJ;
    GX_SetVisiblePlane(g_main_screen_layers);
    GXS_SetVisiblePlane(DISPLAY_LAYER_OBJ);
    m_life_icon = g_save_block.file.m_character;
    g_frame_step = 1;
    return 1;
}

dScStarSel_c* d_sc_star_sel_c_class_init(void)
{
    return new dScStarSel_c;
}

extern "C" {
u16 s_star_select_sub_backdrop_color = 32767;
u8 s_star_select_character_order[3] = { 1, 0, 2 };

u8 s_star_select_char_y_start[4] = { 0, 72, 72, 72 };
u8 s_star_select_char_sprite_start[4] = { 0, 0, 1, 0 };
u8 s_star_select_char_x_start[4] = { 0, 128, 92, 128 };
u16 s_star_select_decimal_divisors[3] = { 100, 10, 1 };

s8 s_star_select_char_y_step[12] = { 0, 0, 0, 0, 0, 0, 0, 0, 32, 0, 0, 0 };
s16 s_star_select_char_x_step[12] = { 0, 0, 0, 0, 72, 0, 0, 0, -68, 136, 0, 0 };
BaseSpawnInfo<dScStarSel_c> g_profile_star_select = { d_sc_star_sel_c_class_init, 4, 7 };
}
