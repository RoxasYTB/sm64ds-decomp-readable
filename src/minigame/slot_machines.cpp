enum DScMgSlotsAssetId {
    ASSET_D_2D_BADWIZER_NSC_BIN = 0x0001,
    ASSET_D_2D_GRADE_NSC_BIN = 0x0004,
    ASSET_D_2D_MG_BG_PAUSE_NSC_BIN = 0x0067,
    ASSET_D_2D_MG_BG_SLOT_DOWN_NCG_BIN = 0x0072,
    ASSET_D_2D_MG_BG_SLOT_DOWN_NCL_BIN = 0x0073,
    ASSET_D_2D_MG_BG_SLOT_DOWN_NSC_BIN = 0x0074,
    ASSET_D_2D_MG_BG_SLOT_FACE02_NSC_BIN = 0x0075,
    ASSET_D_2D_MG_BG_SLOT_FACE_DOWN_NSC_BIN = 0x0076,
    ASSET_D_2D_MG_BG_SLOT_FACE_NCG_BIN = 0x0077,
    ASSET_D_2D_MG_BG_SLOT_FACE_NCL_BIN = 0x0078,
    ASSET_D_2D_MG_BG_SLOT_FACE_NSC_BIN = 0x0079,
    ASSET_D_2D_MG_BG_SLOT_FACE_NUKI_NSC_BIN = 0x007a,
    ASSET_D_2D_MG_BG_SLOT_GRADE_NCG_BIN = 0x007b,
    ASSET_D_2D_MG_BG_SLOT_SCORE_UP_NSC_BIN = 0x007c,
    ASSET_D_2D_MG_BG_SLOT_UP_NCG_BIN = 0x007d,
    ASSET_D_2D_MG_BG_SLOT_UP_NCL_BIN = 0x007e,
    ASSET_D_2D_MG_BG_SLOT_UP_NSC_BIN = 0x007f,
    ASSET_D_2D_MG_SLOT_FACE_NCG_BIN = 0x00eb,
    ASSET_D_2D_MG_SLOT_FACE_NCL_BIN = 0x00ec,
    ASSET_D_2D_MG_SLOT_NCL_BIN = 0x00f1
};

#define SLOT3_WIN_REEL_DY      0x10
#define SLOT3_FIRST_SYMBOL_X   0x30
#define SLOT3_MATCH_SOUND_MASK 0x3f
#define SLOT3_MATCH_SOUND_AT   0x20

#define SLOT3_STRIP_LENGTH_MID 4
#define SLOT3_STRIP_LENGTH_MAX 5
#define SLOT3_SYMBOLS_DRAWN    4
#define SLOT3_STRIP_LENGTH_MIN 3

#include "minigame/minigame_number.h"
#define SLOT_SYMBOL_WILD       5
#define SLOT1_SYMBOL_OVER      0xd
#define SLOT3_PAYOUT_CENTRE    6
#define SLOT3_PAYOUT_SIDE      3
#define SLOT3_COIN_TIMER       20
#define SLOT3_COIN_RETRIGGER   5
#define SLOT3_LOSS_TICK_1      0x14
#define SLOT3_LOSS_TICK_2      0x28
#define SLOT3_LOSS_TICK_3      0x3c
#define SLOT3_WIN_FRAMES       40
#define SLOT3_LOSS_FRAMES      80
#define SLOT3_REEL_ROW_FIRST_Y 0x40
#define SLOT3_REEL_ROW_H       0x18
#define SLOT3_REEL_ROW_1_Y     (SLOT3_REEL_ROW_FIRST_Y + SLOT3_REEL_ROW_H)
#define SLOT3_REEL_ROW_2_Y     (SLOT3_REEL_ROW_1_Y + SLOT3_REEL_ROW_H)
#define SLOT3_GAME_OVER_FRAMES (2 * SLOT_ONE_SECOND)
#define SLOT_SPRITE_PRIORITY   2
#define SLOT3_REEL_ROW_END_Y   0x88
#define SLOT3_MAX_DIFFICULTY   5
#define SLOT3_FACE_PARTS       3
#define SLOT3_REEL_CENTRE_X    128
#define SLOT3_REEL_ROW_Y       0x60
#define SLOT3_MATCH_BLINK_BIT  0x20
#define SLOT3_MATCH_MARKER_Y   0x4c
#define SLOT3_MATCH_MARKER_DY  0x18
#define SLOT3_WIN_PANEL_Y      0x28
#define SLOT3_WIN_ICON_DX      0x20
#define SLOT3_WIN_LABEL_DX     0x30
#define SLOT3_WIN_NUMBER_DX    0x40
#define SLOT3_LOSS_ICON_X      0x70
#define SLOT3_LOSS_LABEL_X     0x80
#define SLOT3_LOSS_NUMBER_X    0x90
#define SLOT3_LAMP1_X          0x18
#define SLOT3_LAMP1_Y          0x30
#define SLOT3_LAMP2_X          0x40
#define SLOT3_LAMP2_Y          0x10
#define SLOT_LANG_SPRITE_BET   2
#define SLOT3_LANG_SPRITE_WIN_LABEL  13
#define SLOT3_LANG_SPRITE_LOSE_LABEL 14
#define SLOT1_LANG_SPRITE_PAYOUT_LABEL 1
#define SLOT_BG3_PRIORITY      3
#define SLOT3_RESULT_BANNER_START_Y (~0x1b)
#define SLOT_BLINK_FRAMES      72
#define SLOT_BLINK_MASK        7
#define SLOT_MAX_BETS          3
#define SLOT_BET_ICON_X        0xb0
#define SLOT_BET_ICON_PITCH    0x10
#define SLOT_BET_ICON_Y        0xb0
#define SLOT_PAYOUT_TICK_MASK  3
#define SLOT1_BET_PLACE_X      0x90
#define SLOT1_BET_PLACE_W      0x10
#define SLOT1_BET_PLACE_H      8
#define SLOT1_MAX_SPEED_OFFSET 2
#define SLOT1_REEL_ROWS_DRAWN  2
#define SLOT1_REEL_ROW_H       0x40
#define SLOT1_CREDITS_X        0x70
#define SLOT1_CREDITS_Y        0xb0
#define SLOT1_WILD_ROW_Y       0x30
#define SLOT1_MATCH_ROW_Y      0x40
#define SLOT1_PAYOUT_ICON_X    0x18
#define SLOT1_PAYOUT_ICON_PITCH 0x10
#define SLOT1_PAYOUT_LABEL_X   0x50
#define SLOT1_PAYOUT_NUMBER_X  0x60
#define SLOT1_WILD_ICON_SPRITE 0xb
#define SLOT1_SYMBOL_ICON_BASE 6
#define SLOT1_TOUCH_RADIUS     0x20
#define SLOT1_PAYOUT_DELAY_FRAMES 100
#define SLOT1_OVER_PAUSE_FRAMES 10
#define SLOT1_SCENE_WIPE_TYPE  2
#define SLOT1_SCENE_FADE_SCENE 5
#define SLOT1_ALT_REELS_MASK   0xff

#include "minigame/slot_machine_single.h"
#include "nitro/hw/io_registers.h"
#include "nitro/gx/gx_background_control.h"
#include "minigame/slot_machine_triple.h"
#include "audio/sound_player.h"
#include "engine/render/sprite_oam.h"
#include "engine/render/sprite_attributes.h"
#include "minigame/minigame_scene_base.h"
#include "game/game_decls.h"
#include "base_types.h"
#include "game/player/player_controls.h"
#include "minigame/minigame_wipe.h"
#include "nitro/gx/gx_2d.h"
#include "nitro/os/os_cache_ops.h"
#include "nitro/gx/gx_vram_load.h"
#include "engine/math/course_random.h"
#include "nitro/mi/mi_memory_ops.h"
#include "engine/math/calc.h"
#include "game/actor/spawn_params.h"
#include "audio/sound_ids.h"
#include "minigame/minigame_banner_ids.h"
#include "minigame/minigame_limits.h"

#define SLOT_ONE_SECOND       60
#define SLOT_HALF_SECOND      30
#define SLOT_MAX_LEVEL        9998
#define SLOT_BANNER_X         0x80
#define SLOT_TOP_SCREEN_Y_OFFSET 0x20
#define SLOT_BG_PLTT_OFFSET   0x60
#define SLOT_BG_PLTT_BYTES    0x1a0
#define SLOT_SCREEN_BYTES     0x800
#define SLOT_SUB_BG1_SCROLL_X 0x100
#define SLOT_CREDITS_X        0xc
#define SLOT_CREDITS_Y        0xc
#define SLOT_TALLY_X          0xe0
#define SLOT_TALLY_Y          0x14
#define SLOT_PRESS_FRAMES     6

#define SLOT3_SYMBOL_SIZE     0x50
#define SLOT3_START_CREDITS   12
#define SLOT3_BANNER_X        0x80
#define SLOT3_LEVEL_BANNER_Y  0xa8
#define SLOT3_RESULT_BANNER_Y 0xa0
#define SLOT3_MAIN_BANNER_Y   0x60
#define SLOT3_OBJ_PLTT_BYTES  0xe0
#define SLOT3_BLEND_PLANE2    0xc
#define SLOT3_BLEND_EV1       0xc
#define SLOT3_BLEND_EV2       4

#define SLOT1_START_CREDITS   10
#define SLOT1_BANNER_Y        0x40
#define SLOT1_OBJ_PLTT_BYTES  0x40
#define SLOT1_REEL_SCROLL_UNIT 64
#define SLOT1_BG2_PRIORITY    2
#define SLOT1_GRADE_CHAR_OFFSET 0x7800
#define SLOT1_BG1_FILL        0x43e4
#define SLOT1_BLEND_PLANE2    0x1c
#define SLOT1_BLEND_EV1       7
#define SLOT1_BLEND_EV2       9

#define SLOT3_INTRO       0
#define SLOT3_SPIN        1
#define SLOT3_JUDGE       2
#define SLOT3_PAYOUT_WIN  3
#define SLOT3_PAYOUT_NONE 4
#define SLOT3_WAIT        5
#define SLOT3_GAME_OVER   6
#define SLOT3_DONE        7

#pragma defer_codegen off

#define SLOT1_START        0
#define SLOT1_READY        1
#define SLOT1_SPIN_DELAY   2
#define SLOT1_SPIN         3
#define SLOT1_JUDGE        4
#define SLOT1_PAYOUT_DELAY 5
#define SLOT1_PAYOUT       6
#define SLOT1_NO_WIN       7
#define SLOT1_GAME_OVER    8
#define SLOT1_OVER_REEL0   9
#define SLOT1_OVER_PAUSE0  10
#define SLOT1_OVER_REEL1   11
#define SLOT1_OVER_PAUSE1  12
#define SLOT1_OVER_REEL2   13

#define SLOT_REEL_COUNT    3
#define SLOT1_STRIP_LENGTH 21

typedef void (dScMgSlot3_c::*slot_state)();

#define SLOT3_OFF(member) ((int)&((dScMgSlot3_c *)0)->member)

extern "C" {
extern int s_mg_main_banner_y;
void set_bg1_offset(int a, int b);
int get_game_language(void);
unsigned int load_compressed_file_at(int fileID, void* target);
extern unsigned char g_main_screen_layers;
extern void mg_submit_score(int self);
extern int s_slot3_reel_step_by_stopped_count[];
void oam_render10_d_s_mg_slots(
        int sub,
        void* attr,
        int x,
        int y,
        int palette,
        int priority,
        int scale_x,
        int scale_y,
        int rotation,
        int mode
);
void hud_render_sprite(OamEntry* attr, int x, int y, int palette, int priority);
extern OamEntry** s_slot_lang_sprites[];
extern slot_state s_slot3_state_table[];
extern void* load_file(int handle);

extern u8 g_sub_screen_layers;
extern int g_frame_step;
extern void render_oam_main_screen(OamEntry*, int, int, int, int);
extern OamEntry s_slots_slot_blink_sprites[];
extern void mg_lose_credits(int amount);
void mg_render_sub_sprite_mtx(OamEntry* a, int b, int c, Mat2x2* m);
void mg_gain_credits(int amount);
extern int mg_get_saved_record0(void);
extern int s_slot1_reel_pos[][2];
extern OamEntry* s_slot1_sprites[];
unsigned char s_slot1_payouts[8] = { 15, 10, 10, 5, 5, 20, 0, 0 };
extern void mg_draw_big_number(int x, int y, int num, int screen, int priority, int align, int digit_base);
extern void mg_render_sub_sprite_pal_mtx(void* attr, int x, int y, int palette, int priority, Mat2x2* matrix);
extern void mg_save_record_pair(int first, int second);
extern void mg_play_jingle(void* id);
extern int s_slot_reel_scroll_speeds[];
extern s16 s_slot_match_blink_x[][2];
extern s16 s_slot_match_blink_y[][2];

extern int mg_render_sub_sprite_scaled(
        void* attr, int x, int y, int palette, int priority, int scale, unsigned short rotation
);
}
extern int sound_play_if_not_active(int, int, int, short);

OamEntry s_slot1_symbol_icon0 = { 0x00f8, 0x41f8, 0x009e, 0xffff };
OamEntry s_slot1_symbol_icon1 = { 0x00f8, 0x41f8, 0x005e, 0xffff };
OamEntry s_slot1_symbol_icon2 = { 0x00f8, 0x41f8, 0x00de, 0xffff };
OamEntry s_slot1_symbol_icon3 = { 0x00f8, 0x41f8, 0x001e, 0xffff };
OamEntry s_slot1_symbol_icon4 = { 0x00f8, 0x41f8, 0x00dc, 0xffff };
OamEntry s_slot1_symbol_icon5 = { 0x00f8, 0x41f8, 0x00da, 0xffff };
OamEntry s_slot1_game_over_reel_sprite = { 0x40f0, 0xc1e0, 0x012c, 0xffff };

OamEntry s_slot_bet_icon_sprite = { 0x40f7, 0x81f0, 0x00d6, 0xffff };
OamEntry s_slot_bet_icon_lit_sprite = { 0x40f8, 0x81f0, 0x10d6, 0xffff };
OamEntry* s_slot_bet_icon_sprites[2] = { &s_slot_bet_icon_sprite, &s_slot_bet_icon_lit_sprite };

s16 s_slot_wild_blink_pos[2][2] = { { 0xd8, 0xa0 }, { 0xd8, 0x88 } };

dScMgSlot1_c::~dScMgSlot1_c()
{ }

dScMgSlot3_c::~dScMgSlot3_c()
{ }

void dScMgSlot3_c::restore_screen_from_menu()
{
    G2_SetBG1Control(
            GX_BG_SCRSIZE_TEXT_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE_0x8800,
            GX_BG_CHARBASE_0x18000,
            GX_BG_EXTPLTT_01
    );
    dScMgBase_c::restore_screen_from_menu();
}

void dScMgSlot3_c::save_screen_for_menu()
{
    G2_SetBG1Control(
            GX_BG_SCRSIZE_TEXT_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE_0x8000,
            GX_BG_CHARBASE_0x00000,
            GX_BG_EXTPLTT_01
    );
    dScMgBase_c::save_screen_for_menu();
}

void dScMgSlot3_c::init_main_screen_bg()
{
    int idx;

    G2_SetBG1Priority(0);
    G2_SetBG1Control(
            GX_BG_SCRSIZE_TEXT_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE_0x8000,
            GX_BG_CHARBASE_0x00000,
            GX_BG_EXTPLTT_01
    );
    G2_BG1Mosaic(0);

    set_bg1_offset(0, 0);

    g_main_screen_layers &= ~DISPLAY_LAYER_BG1;

    idx = get_game_language();
    load_compressed_file_at(s_slot_pause_bg_ncg_by_language[idx], G2_GetBG1CharPtr());
    load_compressed_file_at(ASSET_D_2D_MG_BG_PAUSE_NSC_BIN, G2_GetBG1ScrPtr());

    G2_SetBG1Control(
            GX_BG_SCRSIZE_TEXT_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE_0x8800,
            GX_BG_CHARBASE_0x18000,
            GX_BG_EXTPLTT_01
    );
}

void dScMgSlot3_c::reel_digits(int reel_index)
{
    int symbol_index = (m_reel_pos[reel_index] >> 12) / SLOT3_SYMBOL_SIZE;
    int column;
    for (column = 0; column < SLOT_REEL_COUNT; column++) {
        m_result_symbols[reel_index][column] = m_reel_strip[reel_index][symbol_index];
        symbol_index = (symbol_index + 1) % m_strip_length;
    }
}

void dScMgSlot3_c::state_done()
{ }

void dScMgSlot3_c::state_game_over()
{
    if (dec_if_above0_byte(&m_state_timer) == 0) {
        m_state = SLOT3_DONE;
        mg_set_shared_state(MG_STATE_GAME_OVER);
        m_reel_difficulty = 0;
    }
    if (m_state_timer >= SLOT_ONE_SECOND)
        return;
    m_reel_win_pos[0] += FX32_CONST(16);
    m_reel_win_pos[1] -= FX32_CONST(16);
    m_reel_win_pos[2] += FX32_CONST(16);
}

void dScMgSlot3_c::state_wait()
{ }

void dScMgSlot3_c::state_payout()
{
    if (dec_if_above0_byte(&m_state_timer) == 0) {
        if (m_state == SLOT3_PAYOUT_WIN) {
            if (m_hud_score < MG_COUNTER_MAX)
                m_hud_score += 1;
            if (m_hud_score > m_best_hud_score)
                m_best_hud_score = m_hud_score;
            start_round(MG_STATE_WIN);
        } else {
            if (m_credits <= 0) {
                m_state_timer = SLOT3_GAME_OVER_FRAMES;
                m_state = SLOT3_GAME_OVER;
            } else {
                start_round(MG_STATE_LOSE);
            }
        }
    }

    if (m_state == SLOT3_PAYOUT_WIN) {
        if (m_state_timer != SLOT3_COIN_TIMER)
            return;
        if (m_payout_remaining <= 0)
            return;
        m_payout_remaining -= 1;
        add_credits(1);
        Audio::play_bank2_2_d(NCS_SE_MGM_COIN_GET);
        m_state_timer += SLOT3_COIN_RETRIGGER;
        return;
    }

    if (m_state != SLOT3_PAYOUT_NONE)
        return;

    {
        unsigned char b = m_state_timer;
        if (b != SLOT3_LOSS_TICK_1 && b != SLOT3_LOSS_TICK_2 && b != SLOT3_LOSS_TICK_3)
            return;
    }

    sub_credits(1);
    Audio::play_bank2_2_d(NCS_SE_MGM_COIN_LOST);
}

void dScMgSlot3_c::state_judge()
{
    unsigned char column_symbols[3];
    int column;
    int payout;
    int score;
    char* self;

    if (dec_if_above0_byte(&m_state_timer) != 0)
        return;

    self = (char*)this;
    for (column = 0; column < SLOT_REEL_COUNT; column++) {
        int reel_index;
        column_symbols[column] = ((dScMgSlot3_c*)self)->m_result_symbols[0][column];
        reel_index = 1;
        do {
            int symbol_index
                    = (column + (((dScMgSlot3_c*)self)->m_reel_pos[reel_index] >> 12) / SLOT3_SYMBOL_SIZE)
                    % ((dScMgSlot3_c*)self)->m_strip_length;
            if (column_symbols[column] != ((dScMgSlot3_c*)self)->m_reel_strip[reel_index][symbol_index]) {
                column_symbols[column] = SLOT_SYMBOL_WILD;
                break;
            }
        } while (++reel_index < SLOT_REEL_COUNT);
        self = (char*)((unsigned)self | (column - column));
    }

    m_win_column = -1;
    payout = 0;
    {
        int column_index;
        for (column_index = 0; column_index < SLOT_REEL_COUNT; column_index++) {
            if (column_symbols[column_index] == m_win_symbol) {
                if (column_index == 1) {
                    m_win_column = column_index;
                    payout += SLOT3_PAYOUT_CENTRE;
                } else if (column_index == 0 || column_index == SLOT_REEL_COUNT - 1) {
                    m_win_column = column_index;
                    payout += SLOT3_PAYOUT_SIDE;
                }
                break;
            }
        }
    }

    score = m_hud_score;
    if (payout > 0) {
        m_payout_remaining = payout;
        m_state = SLOT3_PAYOUT_WIN;
        sound_play_bank2_2_d(NCS_SE_SYS_CORRECT_CHIME);
        m_state_timer = SLOT3_WIN_FRAMES;
        score += 1;
    } else {
        m_state = SLOT3_PAYOUT_NONE;
        sound_play_bank2_2_d(NCS_SE_SYS_BUZZER);
        m_state_timer = SLOT3_LOSS_FRAMES;
    }
    mg_submit_score(score);

    m_prompt_enabled = 0;
}

void dScMgSlot3_c::state_spin()
{
    u8 player_slot;
    int touch_pressed;
    int reel_index;
    touch_pressed = 0;
    player_slot = g_active_player_slot;
    if (g_touch_info[player_slot].held) {
        if (g_touch_info[player_slot].edge) {
            touch_pressed = 1;
        }
    }
    if (touch_pressed != 0) {
        unsigned int touch_y = g_touch_info[player_slot].y;
        if (touch_y >= SLOT3_REEL_ROW_FIRST_Y && touch_y < SLOT3_REEL_ROW_1_Y) {
            if (m_reel_spinning[0] == 1)
                m_reel_spinning[0] = 0;
        } else if (touch_y >= SLOT3_REEL_ROW_1_Y && touch_y < SLOT3_REEL_ROW_2_Y) {
            if (m_reel_spinning[1] == 1)
                m_reel_spinning[1] = 0;
        } else if (touch_y >= SLOT3_REEL_ROW_2_Y && touch_y < SLOT3_REEL_ROW_END_Y) {
            if (m_reel_spinning[2] == 1)
                m_reel_spinning[2] = 0;
        }
    }
    for (reel_index = 0; reel_index < SLOT_REEL_COUNT; reel_index++) {
        if (m_reel_stopped[reel_index] == 0) {
            int old_symbol;
            int new_symbol;
            old_symbol = (m_reel_pos[reel_index] >> 12) / SLOT3_SYMBOL_SIZE;
            if (m_reel_reverse[reel_index] == 1) {
                m_reel_pos[reel_index] -= s_slot3_reel_step_by_stopped_count
                        [m_stopped_reel_count * SLOT_REEL_COUNT + reel_index];
                if (m_reel_pos[reel_index] < 0)
                    m_reel_pos[reel_index] += m_reel_period;
            } else {
                m_reel_pos[reel_index] += s_slot3_reel_step_by_stopped_count
                        [m_stopped_reel_count * SLOT_REEL_COUNT + reel_index];
                if (m_reel_pos[reel_index] >= m_reel_period)
                    m_reel_pos[reel_index] -= m_reel_period;
            }
            if (m_reel_spinning[reel_index] == 0) {
                new_symbol = (m_reel_pos[reel_index] >> 12) / SLOT3_SYMBOL_SIZE;
                if (new_symbol != old_symbol) {
                    if (m_reel_reverse[reel_index] == 1)
                        m_reel_pos[reel_index] = (old_symbol * SLOT3_SYMBOL_SIZE) << 12;
                    else
                        m_reel_pos[reel_index] = (new_symbol * SLOT3_SYMBOL_SIZE) << 12;
                    reel_digits(reel_index);
                    m_reel_stopped[reel_index] = 1;
                    m_stopped_reel_count++;
                    m_frame_counter = 0;
                    Audio::play_bank2_2_d(NCS_SE_MGM_MSLOT_STOP);
                }
            }
        }
    }
    m_spin_sound_handle
            = sound_play_if_not_active(m_spin_sound_handle, NCS_SEQARC_SYSTEM, NCS_SE_MGM_MSLOT_DRUM, 0);
    if (m_stopped_reel_count >= (unsigned)SLOT_REEL_COUNT) {
        m_state_timer = SLOT_HALF_SECOND;
        m_state = SLOT3_JUDGE;
    }
}

extern "C" {
void mg_show_banner(int file, int x, int y, int screen, int priority, short style);
void free_gfx_slots_by_id(int arg);
}

void dScMgSlot3_c::run_intro()
{
    if (m_reel_draw_y == SLOT3_SYMBOL_SIZE) {
        m_mascot.turn_to_face(0);
        mg_show_banner(MG_BANNER_LEVEL, SLOT3_BANNER_X, SLOT3_LEVEL_BANNER_Y, 1, -1, MG_BANNER_STYLE_AUTO);
    }

    if (m_reel_draw_y > 0) {
        m_reel_draw_y -= 1;
        if (m_reel_draw_y != 0)
            return;
        m_win_symbol = m_next_win_symbol;
        m_mascot.stop_looking();
        return;
    }

    m_state_timer -= 1;
    if (m_state_timer != 0)
        return;

    free_gfx_slots_by_id(MG_BANNER_NONE);

    if (m_prompt_blink_count == 0) {
        m_prompt_enabled = 1;
        m_prompt_blink_count = 1;
        m_prompt_blink_timer = 0;
    }
    m_state++;
}

void dScMgSlot3_c::start_round(int mode)
{
    if (mode == MG_STATE_RETRY_PROMPT || mode == MG_STATE_GAME_OVER) {
        m_credits = SLOT3_START_CREDITS;
        m_credits_shown = m_credits;
        m_level = m_reel_difficulty;
        if (m_level > SLOT_MAX_LEVEL) {
            m_level = SLOT_MAX_LEVEL;
        }
        m_hud_score = 0;
        mg_submit_score(m_hud_score);
        mg_show_banner(MG_BANNER_LEVEL, SLOT3_BANNER_X, SLOT3_LEVEL_BANNER_Y, 1, -1, MG_BANNER_STYLE_AUTO);
    } else if (mode == MG_STATE_WIN) {
        if (m_reel_difficulty < SLOT3_MAX_DIFFICULTY) {
            m_reel_difficulty += 1;
        }
        m_level += 1;
        if (m_level > SLOT_MAX_LEVEL) {
            m_level = SLOT_MAX_LEVEL;
        }
    }

    if (mode == MG_STATE_RETRY_PROMPT || mode == MG_STATE_GAME_OVER || mode == MG_STATE_WIN) {
        int v;
        int v2;
        int i;
        int j;
        u8 k;
        int m;

        v = m_reel_difficulty;
        if (v <= 0) {
            m_strip_length = SLOT3_STRIP_LENGTH_MIN;
        } else if (v <= 2) {
            m_strip_length = SLOT3_STRIP_LENGTH_MID;
        } else {
            m_strip_length = SLOT3_STRIP_LENGTH_MAX;
        }

        v2 = m_reel_difficulty;
        if (v2 <= 0 || v2 == 1 || v2 == 3) {
            m_reel_reverse[0] = 0;
            m_reel_reverse[1] = 1;
            m_reel_reverse[2] = 0;
        } else if (v2 == 2 || v2 == 4) {
            m_reel_reverse[0] = 1;
            m_reel_reverse[1] = 0;
            m_reel_reverse[2] = 1;
        } else {
            for (i = 0; i < SLOT_REEL_COUNT; i++) {
                if ((u8)(((u32)random_int_internal(&g_actor_rng.value) >> 16) & 1)) {
                    m_reel_reverse[i] = 1;
                } else {
                    m_reel_reverse[i] = 0;
                }
            }
        }

        m_next_win_symbol = ((u32)random_int_internal(&g_actor_rng.value) >> 16) % m_strip_length;
        if (mode != MG_STATE_WIN) {
            m_reel_draw_y = 0;
            m_win_symbol = m_next_win_symbol;
        } else {
            m_reel_draw_y = SLOT3_SYMBOL_SIZE;
            sound_play_bank2_2_d(NCS_SE_MGM_MSLOT_CHANGE);
        }

        for (j = 0; j < SLOT_REEL_COUNT; j++) {
            for (k = 0; k < m_strip_length; k++) {
                if (j == 1) {
                    m_reel_strip[1][k] = m_strip_length - k - 1;
                } else {
                    m_reel_strip[j][k] = k;
                }
            }
        }
        m_reel_period = (m_strip_length * SLOT3_SYMBOL_SIZE) << 12;
    }

    {
        int j2;
        int k2;
        int m2;
        for (j2 = 0; j2 < SLOT_REEL_COUNT; j2++) {
            m_reel_spinning[j2] = 1;
            m_reel_stopped[j2] = 0;
            for (k2 = 0; k2 < SLOT_REEL_COUNT; k2++) {
                m_result_symbols[j2][k2] = m_strip_length;
            }
        }
        for (m2 = 0; m2 < SLOT_REEL_COUNT; m2++) {
            m_reel_win_pos[m2] = 0;
        }
        m_stopped_reel_count = 0;
        m_state_timer = SLOT_ONE_SECOND;
        m_state = SLOT3_INTRO;
        m_win_column = -1;
        m_payout_remaining = 0;
    }
}

#pragma opt_strength_reduction off

s32 dScMgSlot3_c::render()
{
    char* c = (char*)this;
    int i;

    camera_init_slots_view(&m_camera);
    m_mascot.draw_self();

    if (m_reel_draw_y > 0) {
        for (i = 0; i < SLOT3_FACE_PARTS; i++) {
            g_oam::render(
                    0,
                    s_slot3_face_sprites[m_win_symbol * SLOT3_FACE_PARTS + i],
                    SLOT3_REEL_CENTRE_X,
                    m_reel_draw_y + SLOT3_WIN_REEL_DY,
                    -1,
                    SLOT_SPRITE_PRIORITY,
                    FX32_CONST(1),
                    FX32_CONST(1),
                    0,
                    1
            );
        }
        for (i = 0; i < SLOT3_FACE_PARTS; i++) {
            g_oam::render(
                    0,
                    s_slot3_face_sprites[m_next_win_symbol * SLOT3_FACE_PARTS + i],
                    SLOT3_REEL_CENTRE_X,
                    m_reel_draw_y + SLOT3_REEL_ROW_Y,
                    -1,
                    SLOT_SPRITE_PRIORITY,
                    FX32_CONST(1),
                    FX32_CONST(1),
                    0,
                    1
            );
        }
    } else {
        for (i = 0; i < SLOT3_FACE_PARTS; i++) {
            g_oam::render(
                    0,
                    s_slot3_face_sprites[m_win_symbol * SLOT3_FACE_PARTS + i],
                    SLOT3_REEL_CENTRE_X,
                    SLOT3_REEL_ROW_Y,
                    -1,
                    SLOT_SPRITE_PRIORITY,
                    FX32_CONST(1),
                    FX32_CONST(1),
                    0,
                    1
            );
        }
    }

    if (m_state != SLOT3_DONE) {
        if (m_state == SLOT3_GAME_OVER) {
            int i2, j2;
            char* p = c;
            for (i2 = 0; i2 < SLOT_REEL_COUNT; i2++) {
                int y;
                for (j2 = 0, y = SLOT3_FIRST_SYMBOL_X; j2 < SLOT_REEL_COUNT; j2++) {
                    hud_render_sprite(
                            s_slot3_face_sprites
                                    [((dScMgSlot3_c*)(p + j2))->m_result_symbols[0][0] * SLOT3_FACE_PARTS
                                     + i2],
                            y - (*(int*)((int)c + i2 * 4 + SLOT3_OFF(m_reel_win_pos)) >> 12),
                            SLOT3_REEL_ROW_Y,
                            -1,
                            -1
                    );
                    y += SLOT3_SYMBOL_SIZE;
                }
                p += SLOT_REEL_COUNT;
            }
        } else {
            char* p = c;
            int row, rem;
            int i2, j2;
            for (i2 = 0; i2 < SLOT_REEL_COUNT; i2++) {
                int a = *(int*)(((int)c + i2 * 4 + SLOT3_OFF(m_reel_pos))) >> 12;
                int y;
                row = a / SLOT3_SYMBOL_SIZE;
                rem = a % SLOT3_SYMBOL_SIZE;
                for (j2 = 0, y = SLOT3_FIRST_SYMBOL_X; j2 < SLOT3_SYMBOLS_DRAWN; j2++) {
                    hud_render_sprite(
                            s_slot3_face_sprites
                                    [((dScMgSlot3_c*)(p + row))->m_reel_strip[0][0] * SLOT3_FACE_PARTS + i2],
                            y - rem,
                            SLOT3_REEL_ROW_Y,
                            -1,
                            -1
                    );
                    row = (row + 1) % m_strip_length;
                    y += SLOT3_SYMBOL_SIZE;
                }
                p += SLOT3_STRIP_LENGTH_MAX;
            }
        }
    }

    if (m_stopped_reel_count < SLOT_REEL_COUNT && (m_frame_counter & SLOT3_MATCH_BLINK_BIT)) {
        int slot = SLOT_REEL_COUNT;
        int ok = 1;
        int i3, j3;
        char* p = c;
        for (i3 = 0; i3 < SLOT_REEL_COUNT; i3++) {
            if (m_reel_stopped[i3] != 0) {
                if (slot < SLOT_REEL_COUNT) {
                    if (m_win_symbol != ((dScMgSlot3_c*)(p + slot))->m_result_symbols[0][0])
                        ok = 0;
                } else {
                    u8 t = m_win_symbol;
                    for (j3 = 0; j3 < SLOT_REEL_COUNT; j3++) {
                        if (t == ((dScMgSlot3_c*)(p + j3))->m_result_symbols[0][0]) {
                            slot = j3;
                            break;
                        }
                        if (j3 == SLOT_REEL_COUNT - 1)
                            ok = 0;
                    }
                }
            }
            if (ok == 0)
                break;
            p += SLOT_REEL_COUNT;
        }
        if (ok != 0 && slot < SLOT_REEL_COUNT) {
            int count = 0;
            int i4;
            int y = SLOT3_MATCH_MARKER_Y;
            for (i4 = 0; i4 < SLOT_REEL_COUNT; i4++) {
                if (m_reel_stopped[i4] != 0) {
                    hud_render_sprite(
                            &s_slot3_match_marker_sprite,
                            slot * SLOT3_SYMBOL_SIZE + SLOT3_FIRST_SYMBOL_X,
                            y,
                            -1,
                            -1
                    );
                    count++;
                }
                y += SLOT3_MATCH_MARKER_DY;
            }
            if ((m_frame_counter & SLOT3_MATCH_SOUND_MASK) == SLOT3_MATCH_SOUND_AT) {
                Audio::play_bank2_2_d(count > 1 ? NCS_SE_MGM_MSLOT_REACH2 : NCS_SE_MGM_MSLOT_REACH1);
            }
        }
    }

    draw_credits(SLOT_CREDITS_X, SLOT_CREDITS_Y, 0);
    draw_score_tally(SLOT_TALLY_X, SLOT_TALLY_Y, 1);

    if (m_state == SLOT3_PAYOUT_WIN && m_win_column >= 0) {
        mg_render_sub_sprite_mtx(
                s_slot_lang_sprites[get_game_language()][SLOT_LANG_SPRITE_BET],
                m_win_column * SLOT3_SYMBOL_SIZE + SLOT3_WIN_ICON_DX,
                SLOT3_WIN_PANEL_Y,
                0
        );
        mg_render_sub_sprite_mtx(
                s_slot_lang_sprites[get_game_language()][SLOT3_LANG_SPRITE_WIN_LABEL],
                m_win_column * SLOT3_SYMBOL_SIZE + SLOT3_WIN_LABEL_DX,
                SLOT3_WIN_PANEL_Y,
                0
        );
        if (m_win_column == 1) {
            mg_draw_big_number(
                    m_win_column * SLOT3_SYMBOL_SIZE + SLOT3_WIN_NUMBER_DX,
                    SLOT3_WIN_PANEL_Y,
                    SLOT3_PAYOUT_CENTRE,
                    0,
                    0,
                    MG_BIGNUM_CENTRE,
                    MG_BIGNUM_SET_20
            );
        } else {
            mg_draw_big_number(
                    m_win_column * SLOT3_SYMBOL_SIZE + SLOT3_WIN_NUMBER_DX,
                    SLOT3_WIN_PANEL_Y,
                    SLOT3_PAYOUT_SIDE,
                    0,
                    0,
                    MG_BIGNUM_CENTRE,
                    MG_BIGNUM_SET_20
            );
        }
    } else if (m_state == SLOT3_PAYOUT_NONE && m_win_column < 0) {
        mg_render_sub_sprite_mtx(
                s_slot_lang_sprites[get_game_language()][SLOT_LANG_SPRITE_BET],
                SLOT3_LOSS_ICON_X,
                SLOT3_WIN_PANEL_Y,
                0
        );
        mg_render_sub_sprite_mtx(
                s_slot_lang_sprites[get_game_language()][SLOT3_LANG_SPRITE_LOSE_LABEL],
                SLOT3_LOSS_LABEL_X,
                SLOT3_WIN_PANEL_Y,
                0
        );
        mg_draw_big_number(
                SLOT3_LOSS_NUMBER_X, SLOT3_WIN_PANEL_Y, 3, 0, 0, MG_BIGNUM_CENTRE, MG_BIGNUM_SET_40
        );
    }

    mg_render_main_sprite_scaled(
            s_slot_lamp1_sprite, SLOT3_LAMP1_X, SLOT3_LAMP1_Y, -1, 0, FX32_CONST(1.0), m_lamp1_angle
    );
    mg_render_main_sprite_scaled(
            s_slot_lamp2_sprite, SLOT3_LAMP2_X, SLOT3_LAMP2_Y, -1, 0, FX32_CONST(1.0), m_lamp2_angle
    );

    return 1;
}

#pragma opt_strength_reduction on

s32 dScMgSlot3_c::behavior()
{
    int i;
    u8 lights_on;

    (this->*s_slot3_state_table[m_state])();

    m_frame_counter++;
    m_mascot.refresh_frame();

    for (i = 0; i < SLOT_REEL_COUNT; i++) {
        if (m_state == SLOT3_SPIN) {
            m_lamp1_angle -= DEG(2.8125);
            m_lamp2_angle -= DEG(5.625);
            break;
        }
    }

    lights_on = ((unsigned int)random_int_internal(&g_actor_rng.value) >> 16) & 1;
    if (lights_on)
        g_main_screen_layers |= DISPLAY_LAYER_BG1;
    else
        g_main_screen_layers &= ~DISPLAY_LAYER_BG1;

    return 1;
}

s32 dScMgSlot3_c::init_resources()
{
    G2_SetBG1Control(
            GX_BG_SCRSIZE_TEXT_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE_0x8800,
            GX_BG_CHARBASE_0x18000,
            GX_BG_EXTPLTT_01
    );
    G2_BG1Mosaic(0);
    G2_SetBG2ControlText(
            GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x9000, GX_BG_CHARBASE_0x18000
    );
    G2_BG2Mosaic(0);
    G2_SetBG3ControlText(
            GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0xa000, GX_BG_CHARBASE_0x18000
    );
    G2_BG3Mosaic(0);

    G2_SetBG0Priority(0);
    G2_SetBG1Priority(0);
    G2_SetBG2Priority(1);
    G2_SetBG3Priority(SLOT_BG3_PRIORITY);

    load_compressed_file_at(ASSET_D_2D_MG_BG_SLOT_FACE_NCG_BIN, (void*)G2_GetBG3CharPtr());

    {
        void* h = load_file(ASSET_D_2D_MG_BG_SLOT_FACE_NCL_BIN);
        GX_LoadBGPltt(h, SLOT_BG_PLTT_OFFSET, SLOT_BG_PLTT_BYTES);
        GXS_LoadBGPltt(h, SLOT_BG_PLTT_OFFSET, SLOT_BG_PLTT_BYTES);
        deallocate(h);
    }

    load_compressed_file_at(ASSET_D_2D_MG_BG_SLOT_FACE02_NSC_BIN, G2_GetBG1ScrPtr());
    load_compressed_file_at(ASSET_D_2D_MG_BG_SLOT_FACE_NUKI_NSC_BIN, G2_GetBG2ScrPtr());

    {
        void* h = load_file(ASSET_D_2D_MG_BG_SLOT_FACE_NSC_BIN);
        GX_LoadBG3Scr(h, 0, SLOT_SCREEN_BYTES);
        deallocate(h);
    }

    load_compressed_file_at(ASSET_D_2D_MG_SLOT_FACE_NCG_BIN, G2_GetOBJCharPtr());

    g_main_screen_layers = DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG1 | DISPLAY_LAYER_BG2 | DISPLAY_LAYER_BG3
            | DISPLAY_LAYER_OBJ;
    G2S_SetBG2Priority(SLOT_BG3_PRIORITY);
    G2S_SetBG2ControlText(
            GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x9000, GX_BG_CHARBASE_0x18000
    );
    G2S_BG2Mosaic(0);

    load_compressed_file_at(ASSET_D_2D_MG_BG_SLOT_FACE_NCG_BIN, G2S_GetBG2CharPtr());
    load_compressed_file_at(ASSET_D_2D_MG_BG_SLOT_FACE_DOWN_NSC_BIN, G2S_GetBG2ScrPtr());
    load_compressed_file_at(ASSET_D_2D_MG_SLOT_FACE_NCG_BIN, G2S_GetOBJCharPtr());

    {
        void* h = load_file(ASSET_D_2D_MG_SLOT_FACE_NCL_BIN);
        DC_FlushRange(h, SLOT3_OBJ_PLTT_BYTES);
        GX_LoadOBJPltt(h, 0, SLOT3_OBJ_PLTT_BYTES);
        GXS_LoadOBJPltt(h, 0, SLOT3_OBJ_PLTT_BYTES);
        deallocate(h);
    }

    g_sub_screen_layers = DISPLAY_LAYER_BG2 | DISPLAY_LAYER_OBJ;
    G2_SetBlendAlpha(0, SLOT3_BLEND_PLANE2, SLOT3_BLEND_EV1, SLOT3_BLEND_EV2);

    m_mascot.load();
    camera_init_slots_view(&m_camera);

    m_reel_difficulty = m_level;

    start_round(MG_STATE_RETRY_PROMPT);

    m_win_symbol = m_next_win_symbol;
    m_reel_draw_y = 0;

    for (int i = 0; i < SLOT_REEL_COUNT; i++) {
        u32 rnd = random_int_internal(&g_actor_rng.value);
        u32 divisor = m_strip_length;
        u32 val = (rnd >> 16) % divisor;
        m_reel_pos[i] = val * FX32_CONST(SLOT3_SYMBOL_SIZE);
    }

    s_mg_win_banner_x = SLOT_BANNER_X;
    s_mg_win_banner_y = SLOT3_RESULT_BANNER_Y;
    s_mg_lose_banner_x = SLOT_BANNER_X;
    s_mg_lose_banner_y = SLOT3_RESULT_BANNER_Y;
    s_mg_main_banner_x = SLOT_BANNER_X;
    s_mg_main_banner_y = SLOT3_MAIN_BANNER_Y;
    s_mg_results_banner_x = SLOT_BANNER_X;
    s_mg_results_banner_y = SLOT3_RESULT_BANNER_START_Y;

    mg_set_top_screen_y_offset(SLOT_TOP_SCREEN_Y_OFFSET);

    g_frame_step = 1;

    m_lamp1_angle = 0;
    m_lamp2_angle = 0;
    return 1;
}

inline dScMgSlot3_c::dScMgSlot3_c()
{ }

void* d_sc_mg_slot3_c_class_init(void)
{
    return new dScMgSlot3_c;
}

BaseSpawnInfo<void> g_profile_mg_slot3 = { d_sc_mg_slot3_c_class_init, 365, 365 };

void ReelLamp::kick_off()
{
    m_timer = SLOT_BLINK_FRAMES;
    m_on = 1;
    g_sub_screen_layers |= DISPLAY_LAYER_BG1;
}

void ReelLamp::tick_reel()
{
    if (m_timer <= 0)
        return;
    m_timer -= 1;
    if ((m_timer & SLOT_BLINK_MASK) != 0)
        return;
    m_on ^= 1;
    if (m_on != 0)
        g_sub_screen_layers |= DISPLAY_LAYER_BG1;
    else
        g_sub_screen_layers &= ~DISPLAY_LAYER_BG1;
}

void ReelLamp::clear()
{
    m_timer = 0;
    m_on = 0;
}

void ReelBlink::kick_off(s16 x, s16 y)
{
    m_x = x;
    m_y = y;
    m_timer = SLOT_BLINK_FRAMES;
    m_visible = 1;
}

void ReelBlink::draw_self()
{
    if (m_visible == 0)
        return;
    render_oam_main_screen(s_slots_slot_blink_sprites, m_x, m_y, -1, -1);
}

void ReelBlink::tick_reel()
{
    if (m_timer <= 0)
        return;
    m_timer -= 1;
    if ((m_timer & SLOT_BLINK_MASK) == 0) {
        m_visible ^= 1;
    }
}

void ReelBlink::clear()
{
    m_timer = 0;
    m_visible = 0;
}

struct SlotBetIcon {
    u8 m_icon[0x1c];
    s32 m_bet_count;
    s32 m_payout_ticks;
};
typedef char SlotBetIconSizeMustBe0x24[sizeof(SlotBetIcon) == 0x24 ? 1 : -1];
#define BET_ICON(p) ((SlotBetIcon *)(p))

void dScMgSlot1_c::betIcon_c::arm_payout(int value)
{
    BET_ICON(this)->m_payout_ticks = (BET_ICON(this)->m_bet_count * value) << 2;
}

void dScMgSlot1_c::betIcon_c::on_touch()
{
    void* scene;
    int count;
    unsigned int sid;

    if (BET_ICON(this)->m_bet_count >= SLOT_MAX_BETS) {
        return;
    }
    if (m_on != 0) {
        return;
    }
    scene = g_mg_scene;
    count = (scene != 0) ? ((dScMgBase_c*)scene)->m_credits : 0;
    if (count <= 0) {
        return;
    }
    BET_ICON(this)->m_bet_count += 1;
    mg_lose_credits(1);
    this->press();
    sid = NCS_SE_MGM_SLOT_BET;
    Audio::play_bank2_2_d(sid);
}

void dScMgSlot1_c::betIcon_c::reset()
{
    BET_ICON(this)->m_bet_count = 0;
    BET_ICON(this)->m_payout_ticks = 0;
    if (m_touch_kind >= 1)
        m_ready = 1;
}

void dScMgSlot1_c::betIcon_c::render()
{
    g_oam::render_sub(s_slot_bet_icon_sprites[m_on], m_x, m_y, -1, 1);
    int i;
    for (i = 0; i < BET_ICON(this)->m_bet_count; i++) {
        mg_render_sub_sprite_mtx(
                s_slot_lang_sprites[get_game_language()][SLOT_LANG_SPRITE_BET],
                SLOT_BET_ICON_X + i * SLOT_BET_ICON_PITCH,
                SLOT_BET_ICON_Y,
                0
        );
    }
}

void dScMgSlot1_c::betIcon_c::behavior()
{
    int val;
    if (this->touch_area_update(-1))
        on_touch();
    val = BET_ICON(this)->m_payout_ticks;
    if (val != 0) {
        if ((val & SLOT_PAYOUT_TICK_MASK) == 0) {
            mg_gain_credits(1);
            Audio::play_bank2_2_d(NCS_SE_MGM_COIN_GET);
        }
        BET_ICON(this)->m_payout_ticks -= 1;
    }
    dThIcon_c::behavior();
}

void dScMgSlot1_c::betIcon_c::place_at()
{
    dThIcon_c::place_at(1, SLOT1_BET_PLACE_X, SLOT_BET_ICON_Y, SLOT1_BET_PLACE_W, SLOT1_BET_PLACE_H);
    m_press_time = SLOT_PRESS_FRAMES;
}

void dScMgSlot1_c::close_menu()
{
    dScMgBase_c::close_menu();
    set_sub_bg1_offset(SLOT_SUB_BG1_SCROLL_X, 0);
}

void dScMgSlot1_c::open_menu()
{
    set_sub_bg1_offset(0, 0);
    dScMgBase_c::open_menu();
}

int dScMgSlot1_c::slot_reels_check_stopped()
{
    int matches;
    int matched_symbol;
    int reel_index;

    m_wild_count = 0;
    matches = 1;
    for (reel_index = 0; reel_index < SLOT_REEL_COUNT; reel_index++) {
        if (m_reel_strip[reel_index][m_symbol_index[reel_index]] == SLOT_SYMBOL_WILD) {
            m_wild_count++;
        } else {
            matched_symbol = m_reel_strip[reel_index][m_symbol_index[reel_index]];
            break;
        }
    }
    if (m_wild_count >= SLOT_REEL_COUNT) {
        matched_symbol = SLOT_SYMBOL_WILD;
    } else if (reel_index < SLOT_REEL_COUNT - 1) {
        for (reel_index = reel_index + 1; reel_index < SLOT_REEL_COUNT; reel_index++) {
            u8 symbol = m_reel_strip[reel_index][m_symbol_index[reel_index]];
            if (symbol == SLOT_SYMBOL_WILD) {
                m_wild_count++;
            } else if (matched_symbol != symbol) {
                matches = 0;
            }
        }
    }
    if (matches) {
        if (m_speed_table_offset < SLOT1_MAX_SPEED_OFFSET) {
            m_speed_table_offset += 1;
        }
        m_matched_symbol = matched_symbol;
    }
    return matches;
}

void dScMgSlot1_c::init_hud()
{
    m_prev_matched_symbol = -1;
    m_unused_flag = 1;
    m_speed_table_offset = 0;
    m_credits = mg_get_saved_record0();
    m_credits_shown = m_credits;
}

void dScMgSlot1_c::start_round(int i)
{
    if (i == MG_STATE_WIN) {
        m_prev_matched_symbol = m_matched_symbol;
    } else if (i == MG_STATE_RETRY_PROMPT) {
        init_hud();
    }
    m_bet_icon.reset();
    m_state = SLOT1_START;
}

s32 dScMgSlot1_c::render()
{
    int i, pos, draw_y, j;
    unsigned char wild_count;
    for (i = 0; i < SLOT_REEL_COUNT; i++) {
        pos = m_symbol_index[i];
        draw_y = s_slot1_reel_pos[i][1] - ((s32)m_reel_scroll[i] >> 12);
        for (j = 0; j < SLOT1_REEL_ROWS_DRAWN; j++) {
            hud_render_sprite(
                    s_slot1_sprites[m_reel_strip[i][pos]],
                    s_slot1_reel_pos[i][0],
                    draw_y,
                    -1,
                    SLOT_BG3_PRIORITY
            );
            pos--;
            draw_y += SLOT1_REEL_ROW_H;
            if (pos < 0)
                pos += SLOT1_STRIP_LENGTH;
        }
    }
    m_bet_icon.render();
    mg_draw_big_number(SLOT1_CREDITS_X, SLOT1_CREDITS_Y, m_credits, 0, 1, MG_BIGNUM_END, MG_BIGNUM_SET_20);
    if (m_state >= SLOT1_PAYOUT_DELAY
        && (m_has_match != 0 || (m_wild_count != 0 && m_wild_count < SLOT_REEL_COUNT))) {
        wild_count = m_wild_count;
        if (wild_count != 0 && wild_count < SLOT_REEL_COUNT) {
            i = 0;
            if ((int)wild_count > 0) {
                pos = SLOT1_PAYOUT_ICON_X;
                do {
                    mg_render_sub_sprite_scaled(
                            s_slot1_sprites[SLOT1_WILD_ICON_SPRITE],
                            pos,
                            SLOT1_WILD_ROW_Y,
                            -1,
                            SLOT_SPRITE_PRIORITY,
                            FX32_CONST(1.0),
                            0
                    );
                    pos += SLOT1_PAYOUT_ICON_PITCH;
                    i++;
                } while (i < m_wild_count);
            }
            mg_render_sub_sprite_pal_mtx(
                    s_slot_lang_sprites[get_game_language()][SLOT1_LANG_SPRITE_PAYOUT_LABEL],
                    SLOT1_PAYOUT_LABEL_X,
                    SLOT1_WILD_ROW_Y,
                    -1,
                    SLOT_SPRITE_PRIORITY,
                    0
            );
            mg_draw_big_number(
                    SLOT1_PAYOUT_NUMBER_X,
                    SLOT1_WILD_ROW_Y,
                    m_wild_count * 2,
                    0,
                    SLOT_SPRITE_PRIORITY,
                    MG_BIGNUM_START,
                    MG_BIGNUM_SET_20
            );
        }
        if (m_has_match != 0) {
            i = 0;
            pos = SLOT1_PAYOUT_ICON_X;
            for (; i < SLOT_REEL_COUNT; i++) {
                mg_render_sub_sprite_scaled(
                        s_slot1_sprites[m_matched_symbol + SLOT1_SYMBOL_ICON_BASE],
                        pos,
                        SLOT1_MATCH_ROW_Y,
                        -1,
                        SLOT_SPRITE_PRIORITY,
                        FX32_CONST(1.0),
                        0
                );
                pos += SLOT1_PAYOUT_ICON_PITCH;
            }
            mg_render_sub_sprite_pal_mtx(
                    s_slot_lang_sprites[get_game_language()][SLOT1_LANG_SPRITE_PAYOUT_LABEL],
                    SLOT1_PAYOUT_LABEL_X,
                    SLOT1_MATCH_ROW_Y,
                    -1,
                    SLOT_SPRITE_PRIORITY,
                    0
            );
            mg_draw_big_number(
                    SLOT1_PAYOUT_NUMBER_X,
                    SLOT1_MATCH_ROW_Y,
                    s_slot1_payouts[m_matched_symbol],
                    0,
                    SLOT_SPRITE_PRIORITY,
                    MG_BIGNUM_START,
                    MG_BIGNUM_SET_20
            );
        }
    }
    m_match_blink.draw_self();
    m_wild_blink.draw_self();
    return 1;
}

s32 dScMgSlot1_c::behavior()
{
    int i;

    switch (m_state) {
        case SLOT1_START:
            for (i = 0; i < SLOT_REEL_COUNT; i++) {
                m_reel_spinning[i] = 1;
            }
            m_stopped_reel_count = 0;
            m_has_match = 0;
            m_wild_count = 0;
            m_state = SLOT1_READY;
            m_bet_icon.on_touch();
            if (m_prompt_blink_count == 0) {
                m_prompt_enabled = 1;
                m_prompt_blink_count = 1;
                m_prompt_blink_timer = 0;
            }
            m_state_timer = SLOT_ONE_SECOND;
            break;
        case SLOT1_READY:
            if (dec_if_above0_byte(&m_state_timer) == 0) {
                Audio::play_bank2_2_d(NCS_SE_MGM_SLOT_START);
                m_state_timer = SLOT_HALF_SECOND;
                m_state = SLOT1_SPIN_DELAY;
            }
            break;
        case SLOT1_SPIN_DELAY:
            if (dec_if_above0_byte(&m_state_timer) == 0) {
                m_state = SLOT1_SPIN;
            }
            break;
        case SLOT1_SPIN: {
            int moving = 0;
            for (i = 0; i < SLOT_REEL_COUNT; i++) {
                if (m_reel_spinning[i] == 1 || m_reel_scroll[i] != 0) {
                    moving++;
                    m_reel_scroll[i] -= s_slot_reel_scroll_speeds[m_speed_table_offset + i];
                    if ((int)m_reel_scroll[i] < 0) {
                        if (m_reel_spinning[i] == 1) {
                            m_symbol_index[i]++;
                            m_symbol_index[i] %= SLOT1_STRIP_LENGTH;
                            m_reel_scroll[i] += FX32_CONST(SLOT1_REEL_SCROLL_UNIT);
                        } else {
                            m_reel_scroll[i] = 0;
                        }
                    }
                }
            }
            if (moving != 0) {
                m_spin_sound_handle = sound_play_if_not_active(
                        m_spin_sound_handle, NCS_SEQARC_SYSTEM, NCS_SE_MGM_SLOT_DRUM, 0
                );
            }
            if (m_stopped_reel_count < SLOT_REEL_COUNT) {
                int hit = 0;
                u8 idx = g_active_player_slot;
                if (g_touch_info[idx].held != 0) {
                    if (g_touch_info[idx].edge != 0) {
                        hit = 1;
                    }
                }
                if (hit != 0) {
                    for (i = 0; i < SLOT_REEL_COUNT; i++) {
                        if (m_reel_spinning[i] == 1) {
                            int dx = g_touch_info[idx].x - s_slot1_reel_pos[i][0];
                            int dy = g_touch_info[idx].y - s_slot1_reel_pos[i][1];
                            if (dx <= SLOT1_TOUCH_RADIUS && dx >= -SLOT1_TOUCH_RADIUS
                                && dy <= SLOT1_TOUCH_RADIUS && dy >= -SLOT1_TOUCH_RADIUS) {
                                m_reel_spinning[i] = 0;
                                m_stopped_reel_count++;
                                if (m_bet_icon.m_ready != 0) {
                                    m_bet_icon.m_ready = 0;
                                    mg_save_record_pair(m_credits, m_hud_score);
                                }
                                play_bank2_at_screen_x(NCS_SE_MGM_SLOT_STOP, s_slot1_reel_pos[i][0] << 12);
                                break;
                            }
                        }
                    }
                }
            } else {
                int stopped = 1;
                for (i = 0; i < SLOT_REEL_COUNT; i++) {
                    if (m_reel_scroll[i] != 0) {
                        stopped = 0;
                    }
                }
                if (stopped == 1) {
                    m_has_match = slot_reels_check_stopped();
                    m_payout_multiplier = 0;
                    if (m_has_match != 0) {
                        m_payout_multiplier += s_slot1_payouts[m_matched_symbol];
                    }
                    if (m_wild_count != 0 && m_wild_count < SLOT_REEL_COUNT) {
                        m_payout_multiplier += m_wild_count << 1;
                    }
                    mg_save_record_pair(
                            m_credits + m_payout_multiplier * BET_ICON(&m_bet_icon)->m_bet_count, m_hud_score
                    );
                    m_state = SLOT1_JUDGE;
                    m_state_timer = SLOT_ONE_SECOND;
                }
            }
            break;
        }
        case SLOT1_JUDGE:
            if (dec_if_above0_byte(&m_state_timer) == 0) {
                if (m_has_match != 0) {
                    m_match_blink.kick_off(
                            s_slot_match_blink_x[m_matched_symbol][0],
                            s_slot_match_blink_y[m_matched_symbol][0]
                    );
                }
                if (m_wild_count != 0 && m_wild_count < SLOT_REEL_COUNT) {
                    m_wild_blink.kick_off(
                            s_slot_wild_blink_pos[m_wild_count - 1][0],
                            s_slot_wild_blink_pos[m_wild_count - 1][1]
                    );
                }
                if (m_payout_multiplier != 0) {
                    m_state = SLOT1_PAYOUT_DELAY;
                    m_state_timer = SLOT1_PAYOUT_DELAY_FRAMES;
                    m_payout_lamp.kick_off();
                    sound_play_bank2_2_d(NCS_SE_SYS_CORRECT_CHIME);
                } else {
                    m_state = SLOT1_NO_WIN;
                    m_state_timer = SLOT_ONE_SECOND;
                    sound_play_bank2_2_d(NCS_SE_SYS_BUZZER);
                }
                m_prompt_enabled = 0;
            }
            break;
        case SLOT1_PAYOUT_DELAY:
            if (dec_if_above0_byte(&m_state_timer) == 0) {
                m_bet_icon.arm_payout(m_payout_multiplier);
                m_state_timer = SLOT_ONE_SECOND;
                m_state = SLOT1_PAYOUT;
            }
            break;
        case SLOT1_PAYOUT: {
            int done = BET_ICON(&m_bet_icon)->m_payout_ticks == 0;
            if (done != 0) {
                mg_submit_score(m_credits);
                if (dec_if_above0_byte(&m_state_timer) == 0) {
                    start_round(MG_STATE_WIN);
                }
            }
            break;
        }
        case SLOT1_NO_WIN:
            if (dec_if_above0_byte(&m_state_timer) == 0) {
                if (m_credits > 0) {
                    start_round(MG_STATE_LOSE);
                } else {
                    int j;
                    for (j = 0; j < SLOT_REEL_COUNT; j++) {
                        m_reel_scroll[j] += FX32_CONST(SLOT1_REEL_SCROLL_UNIT);
                        m_symbol_index[j]++;
                        m_symbol_index[j] %= SLOT1_STRIP_LENGTH;
                        m_reel_strip[j][m_symbol_index[j]] = SLOT1_SYMBOL_OVER;
                    }
                    m_state = SLOT1_OVER_REEL0;
                }
            }
            break;
        case SLOT1_OVER_REEL0:
        case SLOT1_OVER_REEL1: {
            int idx = (m_state - SLOT1_OVER_REEL0) >> 1;
            m_reel_scroll[idx] -= DEG(45);
            if ((int)m_reel_scroll[idx] < 0) {
                m_reel_scroll[idx] = 0;
                m_state_timer = SLOT1_OVER_PAUSE_FRAMES;
                m_state++;
                play_bank2_at_screen_x(NCS_SE_MGM_SLOT_OVER, s_slot1_reel_pos[idx][0] << 12);
                if (idx == 0) {
                    mg_play_jingle((void*)NCS_BGM_OVERSLOT);
                }
            }
            break;
        }
        case SLOT1_OVER_REEL2:
            m_reel_scroll[2] -= DEG(45);
            if ((int)m_reel_scroll[2] < 0) {
                m_reel_scroll[2] = 0;
                m_state_timer = SLOT_ONE_SECOND;
                m_state = SLOT1_GAME_OVER;
                play_bank2_at_screen_x(NCS_SE_MGM_SLOT_OVER, s_slot1_reel_pos[2][0] << 12);
            }
            break;
        case SLOT1_GAME_OVER:
            if (dec_if_above0_byte(&m_state_timer) == 0) {
                dScene_c::set_faders(&g_scene_wipe);
                g_scene_wipe.set_type(SLOT1_SCENE_WIPE_TYPE);
                dScene_c::start_scene_fade(SLOT1_SCENE_FADE_SCENE, 0, 0);
            }
            break;
        case SLOT1_OVER_PAUSE0:
        case SLOT1_OVER_PAUSE1:
            if (dec_if_above0_byte(&m_state_timer) == 0) {
                m_state++;
            }
            break;
    }
    m_bet_icon.behavior();
    m_match_blink.tick_reel();
    m_wild_blink.tick_reel();
    m_payout_lamp.tick_reel();
    return 1;
}

s32 dScMgSlot1_c::init_resources()
{
    volatile unsigned short fill;
    int i, j;

    G2_SetBG2Priority(SLOT1_BG2_PRIORITY);
    G2_SetBG2ControlText(
            GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x9000, GX_BG_CHARBASE_0x10000
    );
    G2_BG2Mosaic(0);
    G2_SetBG3Priority(SLOT_BG3_PRIORITY);
    G2_SetBG3ControlText(
            GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x9800, GX_BG_CHARBASE_0x10000
    );
    G2_BG3Mosaic(0);

    load_compressed_file_at(ASSET_D_2D_MG_BG_SLOT_UP_NCG_BIN, (void*)G2_GetBG3CharPtr());
    load_compressed_file_at(
            ASSET_D_2D_MG_BG_SLOT_GRADE_NCG_BIN, (char*)G2_GetBG2CharPtr() + SLOT1_GRADE_CHAR_OFFSET
    );
    {
        void* h = load_file(ASSET_D_2D_MG_BG_SLOT_UP_NCL_BIN);
        GX_LoadBGPltt(h, SLOT_BG_PLTT_OFFSET, SLOT_BG_PLTT_BYTES);
        deallocate(h);
    }
    load_compressed_file_at(ASSET_D_2D_MG_BG_SLOT_SCORE_UP_NSC_BIN, G2_GetBG2ScrPtr());
    load_compressed_file_at(ASSET_D_2D_MG_BG_SLOT_UP_NSC_BIN, G2_GetBG3ScrPtr());

    g_main_screen_layers = DISPLAY_LAYER_BG2 | DISPLAY_LAYER_BG3 | DISPLAY_LAYER_OBJ;

    G2S_SetBG0Priority(1);
    G2S_SetBG0Control(
            GX_BG_SCRSIZE_TEXT_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE_0xa000,
            GX_BG_CHARBASE_0x10000,
            GX_BG_EXTPLTT_01
    );
    G2S_BG0Mosaic(0);
    G2S_SetBG1Priority(1);
    G2S_SetBG1Control(
            GX_BG_SCRSIZE_TEXT_512x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE_0x0000,
            GX_BG_CHARBASE_0x10000,
            GX_BG_EXTPLTT_01
    );
    G2S_BG0Mosaic(0);
    set_sub_bg1_offset(SLOT_SUB_BG1_SCROLL_X, 0);

    G2S_SetBG2Priority(SLOT1_BG2_PRIORITY);
    G2S_SetBG2ControlText(
            GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x9000, GX_BG_CHARBASE_0x18000
    );
    G2S_BG2Mosaic(0);
    G2S_SetBG3Priority(SLOT_BG3_PRIORITY);
    G2S_SetBG3ControlText(
            GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x9800, GX_BG_CHARBASE_0x10000
    );
    G2S_BG3Mosaic(0);

    load_compressed_file_at(ASSET_D_2D_MG_BG_SLOT_DOWN_NCG_BIN, G2S_GetBG2CharPtr());
    load_compressed_file_at(
            ASSET_D_2D_MG_BG_SLOT_GRADE_NCG_BIN, (char*)G2S_GetBG0CharPtr() + SLOT1_GRADE_CHAR_OFFSET
    );
    {
        void* h = load_file(ASSET_D_2D_MG_BG_SLOT_DOWN_NCL_BIN);
        GXS_LoadBGPltt(h, SLOT_BG_PLTT_OFFSET, SLOT_BG_PLTT_BYTES);
        deallocate(h);
    }
    load_compressed_file_at(ASSET_D_2D_GRADE_NSC_BIN, G2S_GetBG0ScrPtr());
    load_compressed_file_at(ASSET_D_2D_BADWIZER_NSC_BIN, (char*)G2S_GetBG1ScrPtr() + SLOT_SCREEN_BYTES);
    load_compressed_file_at(ASSET_D_2D_MG_BG_SLOT_DOWN_NSC_BIN, G2S_GetBG2ScrPtr());

    {
        char* d3 = (char*)G2S_GetBG3ScrPtr();
        fill = SLOT1_BG1_FILL;
        MI_CpuFill16(d3, fill, SLOT_SCREEN_BYTES);
    }

    load_compressed_file_at(s_slot_ncg_by_language[get_game_language()], G2_GetOBJCharPtr());
    load_compressed_file_at(s_slot_ncg_by_language[get_game_language()], G2S_GetOBJCharPtr());

    {
        void* h = load_file(ASSET_D_2D_MG_SLOT_NCL_BIN);
        GX_LoadOBJPltt(h, 0, SLOT1_OBJ_PLTT_BYTES);
        GXS_LoadOBJPltt(h, 0, SLOT1_OBJ_PLTT_BYTES);
        deallocate(h);
    }

    g_sub_screen_layers = DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG2 | DISPLAY_LAYER_BG3 | DISPLAY_LAYER_OBJ;
    G2_BlendNone();
    G2S_SetBlendAlpha(1, SLOT1_BLEND_PLANE2, SLOT1_BLEND_EV1, SLOT1_BLEND_EV2);

    s_mg_win_banner_x = SLOT_BANNER_X;
    s_mg_win_banner_y = SLOT1_BANNER_Y;
    s_mg_lose_banner_x = SLOT_BANNER_X;
    s_mg_lose_banner_y = SLOT1_BANNER_Y;
    s_mg_main_banner_x = SLOT_BANNER_X;
    s_mg_main_banner_y = SLOT1_BANNER_Y;

    if (create_param & SLOT1_ALT_REELS_MASK) {
        unsigned char* tbl = s_slot_reel_symbols_alt;
        for (j = 0; j < SLOT_REEL_COUNT; j++) {
            for (i = 0; i < SLOT1_STRIP_LENGTH; i++) {
                m_reel_strip[j][i] = tbl[i];
            }
            m_symbol_index[j] = 0;
            m_reel_scroll[j] = FX32_CONST(SLOT1_REEL_SCROLL_UNIT);
            m_reel_spinning[j] = 1;
            tbl += SLOT1_STRIP_LENGTH;
        }
    } else {
        int k;
        unsigned char* tbl = s_slot_reel_symbols;
        for (k = 0; k < SLOT_REEL_COUNT; k++) {
            for (i = 0; i < SLOT1_STRIP_LENGTH; i++) {
                m_reel_strip[k][i] = tbl[i];
            }
            m_symbol_index[k] = 0;
            m_reel_scroll[k] = FX32_CONST(SLOT1_REEL_SCROLL_UNIT);
            m_reel_spinning[k] = 1;
            tbl += SLOT1_STRIP_LENGTH;
        }
    }

    m_matched_symbol = SLOT_SYMBOL_WILD;
    m_start_credits = SLOT1_START_CREDITS;
    mg_submit_score(m_start_credits);
    m_bet_icon.place_at();
    start_round(MG_STATE_RETRY_PROMPT);
    mg_set_top_screen_y_offset(SLOT_TOP_SCREEN_Y_OFFSET);
    g_frame_step = 1;
    return 1;
}

inline dScMgSlot1_c::dScMgSlot1_c()
{
    m_match_blink.clear();
    m_wild_blink.clear();
    m_payout_lamp.clear();
}

void* d_sc_mg_slot1_c_class_init(void)
{
    return new dScMgSlot1_c;
}

BaseSpawnInfo<void> g_profile_mg_slot1 = { d_sc_mg_slot1_c_class_init, 364, 364 };

slot_state s_slot3_state_table[8] = {
    &dScMgSlot3_c::run_intro,      &dScMgSlot3_c::state_spin,   &dScMgSlot3_c::state_judge,
    &dScMgSlot3_c::state_payout,    &dScMgSlot3_c::state_payout, &dScMgSlot3_c::state_wait,
    &dScMgSlot3_c::state_game_over, &dScMgSlot3_c::state_done,
};

int s_smartball_cell_order[41];
