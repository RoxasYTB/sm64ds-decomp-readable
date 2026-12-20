enum DScMgLuigiCAssetId {
    ASSET_D_2D_MG_BG_LUIGI1_NCL_BIN = 0x0048,
    ASSET_D_2D_MG_BG_LUIGI1_NSC_BIN = 0x0049,
    ASSET_D_2D_MG_BG_LUIGI2_BLACK_NSC_BIN = 0x004a,
    ASSET_D_2D_MG_BG_LUIGI2_NCG_BIN = 0x004b,
    ASSET_D_2D_MG_BG_LUIGI2_NCL_BIN = 0x004c,
    ASSET_D_2D_MG_BG_LUIGI2_NSC_BIN = 0x004d,
    ASSET_D_2D_MG_LUIGI_NCG_BIN = 0x00d3,
    ASSET_D_2D_MG_LUIGI_NCL_BIN = 0x00d4
};

#pragma defer_codegen off

#include "base_types.h"
#include "nitro/hw/io_registers.h"
#include "minigame/wanted.h"
#include "engine/math/course_random.h"
#include "audio/sound_player.h"
#include "nitro/os/os_interrupts.h"
#include "nitro/os/os_irq_check.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "game/actor/spawn_params.h"
#include "game/player/player_controls.h"
#include "engine/render/sprite_attributes.h"
#include "nitro/gx/gx_2d_oam.h"
#include "nitro/gx/gx_background_control.h"
#include "nitro/gx/gx_2d.h"
#include "nitro/gx/gx_display.h"
#include "nitro/gx/gx_vram_load.h"
#include "minigame/minigame_banner_ids.h"
#include "minigame/minigame_limits.h"

#define LUIGI_RAND_MASK   0x7fff
#define LUIGI_MAX_LEVEL   9998
#define LUIGI_MAX_TIME    0x32
#define LUIGI_START_TIME  10
#define LUIGI_FRAMES_PER_SECOND 60
#define LUIGI_ROUNDS_PER_SET 5
#define LUIGI_NUM_CURTAINS   2
#define LUIGI_NUM_CHARACTERS 4
#define LUIGI_CHARACTER_MASK 3
#define LUIGI_NUM_DIRECTIONS 2
#define LUIGI_SPRITE_LIST_END 0xffff
#define LUIGI_PENALTY_FRAMES       64
#define LUIGI_PENALTY_FLASH_FRAMES 16
#define LUIGI_PENALTY_SECONDS      10
#define LUIGI_BLINK_FRAMES         0x40
#define LUIGI_PHASE_STEPS          16
#define LUIGI_PAN_RANGE            0x30

#define LUIGI_SCREEN_H        0xc0
#define LUIGI_CENTER_X        0x80
#define LUIGI_IRIS_HALF_H     96
#define LUIGI_IRIS_MAX_X      255
#define LUIGI_ICON_MIN_X      8
#define LUIGI_ICON_MAX_X      0xf0
#define LUIGI_ICON_MIN_Y      8
#define LUIGI_ICON_MAX_Y      0xb8
#define LUIGI_ICON_START_Y    0x60
#define LUIGI_MARK_MIN_X      0x10
#define LUIGI_MARK_MAX_X      0xe0
#define LUIGI_BOUNCE_MAX_X    0xf8
#define LUIGI_BOUNCE_MIN      8
#define LUIGI_OFFSCREEN_RIGHT_X  0x110
#define LUIGI_OFFSCREEN_BOTTOM_Y 0xd0
#define LUIGI_OFFSCREEN_MARGIN   0x10
#define LUIGI_HIT_RADIUS      0x10
#define LUIGI_CURTAIN_STAGE_1_FRAMES 0x1a
#define LUIGI_CURTAIN_STAGE_2_FRAMES 0x35
#define LUIGI_CURTAIN_OFFSCREEN_RIGHT_X 0x140
#define LUIGI_CURTAIN_OFFSCREEN_LEFT_X  0x40
#define LUIGI_CURTAIN_DELAY   16
#define LUIGI_CAPTION_X       128
#define LUIGI_VF_SUCCESS      2
#define LUIGI_WIN_RECORD_BYTES 4
#define LUIGI_SCANLINE_TABLES_BYTES 0x600
#define LUIGI_IRIS_FULL_RADIUS 0xa0
#define LUIGI_TEXT_PLUS       13
#define LUIGI_TEXT_MINUS      14
#define LUIGI_DIGIT_BONUS_SECONDS 25
#define LUIGI_DIGIT_PENALTY_TENS 41
#define LUIGI_DIGIT_PENALTY_ONES 40
#define LUIGI_TIME_BONUS_DX   8
#define LUIGI_TIME_PENALTY_DX 0x10
#define LUIGI_REWARD_PAUSE_FRAMES 64
#define LUIGI_REWARD_START_FRAMES 16
#define LUIGI_REWARD_SPARKS   5
#define LUIGI_SPARK_FRAMES    4
#define LUIGI_WINDOW_OBJ_BIT  4
#define LUIGI_WARNING_SECONDS 2
#define LUIGI_SFX_TIMEOUT_BASE 0xc0
#define LUIGI_SFX_PAN_BASE    0xbf
#define LUIGI_PHASE_STOPPED   2
#define LUIGI_ICON_FRAMES     0x60
#define LUIGI_CATCH_WAIT_FRAMES 0xc8
#define LUIGI_CATCH_WAIT_EXTRA  8
#define LUIGI_CATCH_WAIT_MISS   0x80
#define LUIGI_TIER1_LEVEL     5
#define LUIGI_TIER2_LEVEL     0xa
#define LUIGI_HOLE_COL_MIN    6
#define LUIGI_HOLE_COL_MAX    10
#define LUIGI_HOLE_ROW_MIN    4
#define LUIGI_HOLE_ROW_MAX    8
#define LUIGI_IS_STACKED_BOARD(b) ((b) == 0xe || (b) == 0x10 || (b) == 0x11 || (b) == 0x13)
#define LUIGI_PICKS_PER_BLOCK 10
#define LUIGI_PICKS_TIME_MID  0xa
#define LUIGI_PICKS_TIME_HIGH 0x14
#define LUIGI_BOARD_FORCED_WANTED 9
#define LUIGI_BOARD_REPEAT_FROM 20
#define LUIGI_REPEAT_BOARDS   10
#define LUIGI_REPEAT_BOARD_BASE 0xa
#define LUIGI_SCAN_COLS       12
#define LUIGI_SCAN_ROWS       11
#define LUIGI_NO_BOARD        0xff
#define LUIGI_BG3_PRIORITY    2
#define LUIGI_CAPTION_Y       16
#define LUIGI_TIMER_X         0x80
#define LUIGI_TIMER_Y         0x28
#define LUIGI_TALLY_X         0xe0
#define LUIGI_TALLY_Y         0x14
#define LUIGI_BANNER_X        0x80
#define LUIGI_BANNER_Y        0xa8

#define LUIGI_GRID2           2
#define LUIGI_GRID2_X0        0x70
#define LUIGI_GRID2_Y0        0x50
#define LUIGI_GRID4           4
#define LUIGI_GRID4_X0        0x50
#define LUIGI_GRID4_Y0        0x30
#define LUIGI_GRID_ROWS       6
#define LUIGI_GRID_COLS       8
#define LUIGI_GRID_X0         0x10
#define LUIGI_GRID_Y0         0x10
#define LUIGI_FALL_START_Y    5
#define LUIGI_FIELD_COLS      13
#define LUIGI_FIELD_ROWS      9
#define LUIGI_FIELD_CELL      20
#define LUIGI_FIELD_X0        8
#define LUIGI_FIELD_Y0        16
#define LUIGI_JITTER_LOW      2
#define LUIGI_JITTER_RANGE    5
#define LUIGI_MAX_PLACE_ATTEMPTS 100
#define LUIGI_PANEL_TILES     8
#define LUIGI_WANTED_PANEL_OFFSET 0x1d8

#define LUIGI_TOP_SCREEN_Y_OFFSET 0x30
#define LUIGI_BG_PLTT_OFFSET  0x60
#define LUIGI_BG_PLTT_BYTES   0x1a0
#define LUIGI_TEXT_PLTT_OFFSET 0x40
#define LUIGI_TEXT_PLTT_BYTES 0x20
#define LUIGI_SUB_PLTT_OFFSET 0x1e0
#define LUIGI_SUB_PLTT_BYTES  0x20
#define LUIGI_OBJ_PLTT_BYTES  0x100
#define LUIGI_SCREEN_BYTES    0x800
#define LUIGI_BG2_CHAR_OFFSET 0x4000
#define LUIGI_MAIN_FILL       0x23e1
#define LUIGI_SUB_FILL        0xf3e1

#define LUIGI_RAND(n) (((((u32)random_int_internal(&g_minigame_rng.value) >> 16) & 0x7fff) * (n)) >> 15)

typedef void (dScMgLuigi_c::*luigi_slot_handler)(int);
typedef void (dScMgLuigi_c::*luigi_state_handler)();

static inline int OS_DisableIrq(void)
{
    u16 prep = REG_IME;
    REG_IME = 0;
    return prep;
}

static inline int OS_EnableIrq(void)
{
    u16 prep = REG_IME;
    REG_IME = 1;
    return prep;
}

struct IrisScanlineTable {
    char _pad[0x300];
};

struct IrisScanline {
    u8 right, left, reserved2, reserved3;
};

extern "C" {
extern s32 get_game_language(void);
extern void mg_render_sub_sprite_mtx(OamEntry* a, int b, int c, Mat2x2* matrix);
extern int mg_render_main_sprite_scaled(
        OamEntry* attr, int x, int y, int palette, int priority, int scale, unsigned short rotation
);
struct Mat2x2;
extern void draw_oam_sprite(OamEntry* attr, int x, int y, Mat2x2* mtx);
extern void mg_draw_number_rotated(int x, int y, int value, int screen, int priority, int scale, u16 angle);
extern void hud_render_sprite(OamEntry* sprite, int b, int c, int d, int e);
extern void free_gfx_slots_by_id(int arg);
extern void mg_set_shared_state(int state);
}
extern void play_sound_with_track_pan(int seq_arc_no, int index, int track_mask, int pan);
extern int sound_play_if_not_active(int reg_id, int seq_arc_no, int index, short fade_frames);
extern void luigi_prepare_scanlines(void);
extern void luigi_push_scanline_record(void);
extern dScMgLuigi_c* d_sc_mg_luigi_c_class_init(void);
#include "nitro/os/os_cache_ops.h"
#include "nitro/mi/mi_memory_ops.h"
#include "engine/math/calc.h"
#include "audio/sound_ids.h"

namespace CoreLib {
int sqrt(unsigned long long x);
}

dScMgLuigi_c::~dScMgLuigi_c()
{ }

void dScMgLuigi_c::after_cleanup_resources(u32 vf_success)
{
    if (vf_success == LUIGI_VF_SUCCESS && OS_GetIrqFunction(OS_IE_H_BLANK) == luigi_prepare_scanlines) {
        while (OS_DisableIrq() != 0) {
        }
        OS_DisableIrqMask(OS_IE_H_BLANK);
        GX_HBlankIntr(0);
        OS_SetIrqFunction(OS_IE_H_BLANK, 0);
        OS_EnableIrq();
    }
    dScMgBase_c::after_cleanup_resources(vf_success);
}

void luigi_prepare_scanlines(void)
{
    extern int g_wipe_irq_table_index;
    extern int g_wipe_scanline_tables[][LUIGI_SCREEN_H];
    int next_line;
    OS_SetIrqCheckFlag(OS_IE_H_BLANK);
    next_line = REG_VCOUNT + 1;
    if (next_line >= LUIGI_SCREEN_H) {
        luigi_push_scanline_record();
    } else if (next_line <= LUIGI_SCREEN_H) {
        if (REG_DISPSTAT & DISPSTAT_HBLANK) {
            MI_CpuCopy32(
                    &g_wipe_scanline_tables[g_wipe_irq_table_index][next_line],
                    (int*)REG_WIN0H_ADDR,
                    LUIGI_WIN_RECORD_BYTES
            );
        }
    }
}

void luigi_push_scanline_record(void)
{
    extern u32 g_wipe_fill_table_index;

    extern volatile u32 g_wipe_irq_table_index;
    extern struct IrisScanlineTable g_wipe_scanline_tables[];
    g_wipe_irq_table_index = g_wipe_fill_table_index;
    MI_CpuCopy32(
            &g_wipe_scanline_tables[g_wipe_irq_table_index], (int*)REG_WIN0H_ADDR, LUIGI_WIN_RECORD_BYTES
    );
}

void dScMgLuigi_c::build_iris_table(int iris_index)
{
    extern int g_wipe_irq_table_index;
    extern struct IrisScanline g_wipe_scanline_tables[][LUIGI_SCREEN_H];
    extern int g_wipe_fill_table_index;
    int write_buffer;
    int radius;
    int scanline, source_line, mirror_line;
    u8 mirrored_left;

    if (g_wipe_irq_table_index == 0)
        write_buffer = 1;
    else
        write_buffer = 0;
    radius = m_iris[iris_index].radius >> 12;

    for (scanline = 0; scanline < LUIGI_IRIS_HALF_H; scanline++) {
        if (LUIGI_IRIS_HALF_H - radius <= scanline) {
            int circle_offset = scanline - LUIGI_IRIS_HALF_H + radius;
            int half_width = CoreLib::sqrt((circle_offset * (radius * 2 - circle_offset)));
            int left = (m_iris[0].x >> 12) - half_width;
            int right = half_width + (m_iris[0].x >> 12);
            if (left < 0)
                left = 0;
            if (right >= LUIGI_IRIS_MAX_X)
                right = LUIGI_IRIS_MAX_X;
            g_wipe_scanline_tables[write_buffer][scanline].left = left;
            g_wipe_scanline_tables[write_buffer][scanline].right = right;
        } else {
            g_wipe_scanline_tables[write_buffer][scanline].right = 0;
            g_wipe_scanline_tables[write_buffer][scanline].left = 0;
        }
    }
    for (source_line = LUIGI_IRIS_HALF_H - 1, mirror_line = 0; mirror_line < LUIGI_IRIS_HALF_H;
         mirror_line++, source_line--) {
        mirrored_left = g_wipe_scanline_tables[write_buffer][source_line].left;
        g_wipe_scanline_tables[write_buffer][mirror_line + LUIGI_IRIS_HALF_H].left = mirrored_left;
        g_wipe_scanline_tables[write_buffer][mirror_line + LUIGI_IRIS_HALF_H].right
                = g_wipe_scanline_tables[write_buffer][source_line].right;
    }
    DC_FlushRange(g_wipe_scanline_tables, LUIGI_SCANLINE_TABLES_BYTES);
    g_wipe_fill_table_index = write_buffer;
}

extern "C" {
extern unsigned char g_sub_screen_layers;
}
void dScMgLuigi_c::iris_stop(int idx)
{
    int saved_irq;
    m_iris[idx].active = 0;
    saved_irq = OS_DisableIrq();
    OS_DisableIrqMask(OS_IE_H_BLANK);
    GX_HBlankIntr(0);
    OS_SetIrqFunction(OS_IE_H_BLANK, 0);
    if (saved_irq != 0)
        OS_EnableIrq();
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    g_sub_screen_layers |= DISPLAY_LAYER_BG2;
}

extern "C" {
extern unsigned char g_main_screen_layers;
}

void dScMgLuigi_c::iris_grow(int idx)
{
    m_iris[idx].radius += FX32_CONST(2);
    build_iris_table(idx);
    if ((m_iris[idx].radius >> 12) < LUIGI_IRIS_FULL_RADIUS)
        return;
    m_iris[idx].state += 1;
    g_main_screen_layers &= ~DISPLAY_LAYER_BG2;
}

void dScMgLuigi_c::iris_hold(int idx)
{
    m_iris[idx].scale = FX32_CONST(1.0);
}

void dScMgLuigi_c::update_iris()
{
    extern luigi_slot_handler s_luigi_iris_table[];
    if (m_iris[0].active == 0)
        return;
    int iris_state = m_iris[0].state;
    (this->*s_luigi_iris_table[iris_state])(0);
}

void dScMgLuigi_c::start_iris()
{
    extern unsigned int g_wipe_irq_table_index;
    extern unsigned char g_main_screen_windows;
    int saved_irq;
    m_iris[0].active = 1;
    m_iris[0].x = FX32_CONST(128);
    m_iris[0].y = FX32_CONST(96);
    m_iris[0].state = IRIS_HOLD;
    m_iris[0].radius = FX32_CONST(64);
    m_iris[0].scale = FX32_CONST(1.0);
    g_wipe_irq_table_index = 0;
    build_iris_table(0);

    g_wipe_irq_table_index = 1;
    build_iris_table(0);

    g_wipe_irq_table_index = 0;
    saved_irq = OS_DisableIrq();
    OS_SetIrqFunction(OS_IE_H_BLANK, luigi_prepare_scanlines);

    GX_SetVisibleWnd(GX_WNDMASK_W0);
    g_main_screen_windows = 1;
    G2_SetWnd0InsidePlane(GX_WND_PLANEMASK_BG3 | GX_WND_PLANEMASK_OBJ, 1);
    G2_SetWndOutsidePlane(GX_WND_PLANEMASK_BG2 | GX_WND_PLANEMASK_OBJ, 0);
    G2_SetWnd0Position(0, 0, 0, LUIGI_SCREEN_H);
    OS_EnableIrqMask(OS_IE_H_BLANK);
    GX_HBlankIntr(1);
    if (saved_irq != 0)
        OS_EnableIrq();
}

extern OamEntry* s_mg_text_sprites_english[];
extern OamEntry* s_mg_text_sprites_spanish[];
extern OamEntry* s_mg_text_sprites_french[];
extern OamEntry* s_mg_text_sprites_german[];
extern OamEntry* s_mg_text_sprites_italian[];
extern OamEntry** s_luigi_text_sprites_by_language[];
extern u8 s_luigi_board_flags[20];
extern u8 s_luigi_board_modes[20];
extern u8 s_luigi_board_movers[20];
extern u8 s_luigi_wanted_picks[32];

void dScMgLuigi_c::draw_reward()
{
    extern OamEntry* s_mg_digit_sprites[];
    if (m_reward.shown == 0)
        return;
    int x = m_reward.x >> 0xc;
    int y = m_reward.y >> 0xc;
    if (x <= LUIGI_ICON_MIN_X)
        x = LUIGI_ICON_MIN_X;
    if (x >= LUIGI_ICON_MAX_X)
        x = LUIGI_ICON_MAX_X;
    if (y <= LUIGI_ICON_MIN_Y)
        y = LUIGI_ICON_MIN_Y;
    if (y >= LUIGI_ICON_MAX_Y)
        y = LUIGI_ICON_MAX_Y;
    s32 language = get_game_language();
    mg_render_sub_sprite_mtx(
            s_luigi_text_sprites_by_language[language][LUIGI_TEXT_PLUS], x - LUIGI_TIME_BONUS_DX, y, 0
    );
    mg_render_sub_sprite_mtx(s_mg_digit_sprites[LUIGI_DIGIT_BONUS_SECONDS], x + LUIGI_TIME_BONUS_DX, y, 0);
}

extern "C" {
extern void mg_submit_score(int self);
}

void dScMgLuigi_c::update_reward()
{
    if (m_reward.active == 0)
        return;

    if (m_reward.phase == 0) {
        m_reward.y += m_reward.vel_y;
        m_reward.vel_y -= FX32_CONST(0.0625);
        if (m_reward.timer != 0) {
            m_reward.timer--;
            if ((s16)m_reward.timer < 0)
                m_reward.timer = 0;
            return;
        }
        m_reward.timer = LUIGI_REWARD_PAUSE_FRAMES;
        m_reward.phase += 1;
        return;
    }

    if (m_reward.phase == 1) {
        if (m_reward.timer != 0) {
            m_reward.timer--;
            if ((s16)m_reward.timer < 0)
                m_reward.timer = 0;
            return;
        }
        m_reward.shown = 0;
        m_reward.phase += 1;
        {
            dScMgBase_c* scene = g_mg_scene;
            if (scene != 0) {
                if (scene->m_hud_score < MG_COUNTER_MAX)
                    scene->m_hud_score += 1;
                if (scene->m_hud_score > scene->m_best_hud_score)
                    scene->m_best_hud_score = scene->m_hud_score;
            }
        }
        mg_submit_score(g_mg_scene != 0 ? g_mg_scene->m_hud_score : 0);
        return;
    }

    if (m_reward.sparks != 0) {
        m_reward.timer += 1;
        if (m_reward.timer < LUIGI_SPARK_FRAMES)
            return;
        Audio::play_bank2_2_d(NCS_SE_MGS_TOUCH2);
        m_reward.timer = 0;
        m_reward.sparks -= 1;
        m_time += 1;
        if (m_time >= LUIGI_MAX_TIME) {
            m_time = LUIGI_MAX_TIME;
            m_time_tick = 0;
        }
        return;
    }

    m_reward.active = 0;
}

void dScMgLuigi_c::start_reward(int picture_index)
{
    m_reward.active = 1;
    m_reward.x = m_pos_x[picture_index];
    m_reward.y = m_pos_y[picture_index];
    m_reward.timer = LUIGI_REWARD_START_FRAMES;
    m_reward.phase = 0;
    m_reward.shown = 1;
    m_reward.sparks = LUIGI_REWARD_SPARKS;
    m_reward.vel_y = -FX32_CONST(0.9375);
}

OamEntry s_luigi_curtain_oam[4] = {
    { 0x00c0, 0xc1c0, 0x0018, 0x0000 },
    { 0x00c0, 0xd000, 0x0018, 0x0000 },
    { 0x0000, 0xe1c0, 0x0018, 0x0000 },
    { 0x0000, 0xf000, 0x0018, 0xffff },
};
OamEntry* s_luigi_curtain_sprite = s_luigi_curtain_oam;

extern const int s_luigi_curtain_x[2] = { 0xffffffc0, 0x140 };
extern const int s_luigi_bounce_speeds[4] = { 0xe00, 0xa00, 0x600, 0xc00 };
extern const int s_luigi_sway_speed[4] = { 0x1000, 0xc00, 0x800, 0xe00 };
extern const int s_luigi_sway_start_vy[4] = { 0xfffff200, 0xa00, 0x800, 0xc00 };
extern const int s_luigi_sway_accel[4] = { 0xc0, 0x80, 0x40, 0xa0 };
extern const int s_luigi_drift_random_speed[4] = { 0xe00, 0xa00, 0x600, 0xc00 };
extern const int s_luigi_drift_by_row_speed[4] = { 0xe00, 0xe00, 0xe00, 0xe00 };
extern const int s_luigi_drift_by_column_speed[4] = { 0xe00, 0xe00, 0xe00, 0xe00 };
extern const int s_luigi_drift_by_level_speed[4] = { 0xe00, 0xa00, 0x600, 0xc00 };
extern const int s_luigi_drift_fixed_speed[4] = { 0xe00, 0xa00, 0x600, 0xc00 };
extern const unsigned short s_luigi_touch_sfx[4] = { 188, 189, 190, 0 };

extern OamEntry* s_mg_text_sprites_english[];
extern OamEntry* s_mg_text_sprites_spanish[];
extern OamEntry* s_mg_text_sprites_french[];
extern OamEntry* s_mg_text_sprites_german[];
extern OamEntry* s_mg_text_sprites_italian[];
OamEntry** s_luigi_text_sprites_by_language[] = { s_mg_text_sprites_english,
                                                 s_mg_text_sprites_spanish,
                                                 s_mg_text_sprites_french,
                                                 s_mg_text_sprites_german,
                                                 s_mg_text_sprites_italian };
u8 s_luigi_board_flags[20] = { 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
u8 s_luigi_board_modes[20] = { 1, 2, 3, 0, 0, 3, 0, 0, 0, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
u8 s_luigi_board_movers[20] = { 0, 0, 0, 0, 0, 3, 0, 0, 0, 0, 2, 6, 0, 7, 0, 2, 0, 0, 6, 0 };
u8 s_luigi_wanted_picks[32]
        = { 0, 3, 1, 2, 0, 3, 1, 2, 3, 0, 2, 0, 3, 1, 2, 0, 1, 3, 2, 1, 3, 1, 2, 1, 0, 1, 2, 1, 1, 0, 0, 0 };

u16 s_luigi_place_limits[20] = {
    4, 16, 48, 80, 100, 48, 80, 100, 100, 8, 80, 80, 100, 80, 100, 90, 100, 110, 90, 110,
};

void dScMgLuigi_c::draw_curtains()
{
    int curtain_index;
    for (curtain_index = 0; curtain_index < LUIGI_NUM_CURTAINS; curtain_index++) {
        if (m_curtain[curtain_index].shown != 0) {
            int x = m_curtain[curtain_index].x >> 0xc;
            int y = m_curtain[curtain_index].y >> 0xc;
            OamEntry* entry = s_luigi_curtain_sprite;
            for (;;) {
                GXOamAttr* oam
                        = (GXOamAttr*)mg_render_main_sprite_scaled(entry, x, y, -1, 1, FX32_CONST(1.0), 0);
                if (oam != 0) {
                    G2_SetOBJMode(oam, GX_OAM_MODE_OBJWND, oam->c_param);
                }
                if (entry->attr3 == LUIGI_SPRITE_LIST_END)
                    break;
                entry++;
            }
        }
    }
}

void dScMgLuigi_c::curtain_state_slow(int curtain_index)
{
    int screen_x;
    m_curtain[curtain_index].count = m_curtain[curtain_index].count + 1;
    if (m_curtain[curtain_index].count == LUIGI_CURTAIN_STAGE_1_FRAMES)
        Audio::play_bank2_2_d(NCS_SE_MGS_SNR1);
    m_curtain[curtain_index].x += m_curtain[curtain_index].vel_x;
    screen_x = m_curtain[curtain_index].x >> 12;
    if (curtain_index == 0) {
        m_curtain[curtain_index].vel_x -= FX32_CONST(0.078125);
        if (screen_x < LUIGI_CENTER_X)
            return;
        if (m_curtain[curtain_index].vel_x <= 0)
            return;
        m_curtain[curtain_index].x = FX32_CONST(128);
        m_curtain[curtain_index].active = 0;
        m_curtain[curtain_index].phase = CURTAIN_BOUNCE;
        free_gfx_slots_by_id(MG_BANNER_LEVEL);
    } else {
        m_curtain[curtain_index].vel_x += FX32_CONST(0.078125);
        if (screen_x > LUIGI_CENTER_X)
            return;
        if (m_curtain[curtain_index].vel_x >= 0)
            return;
        m_curtain[curtain_index].x = FX32_CONST(128);
        m_curtain[curtain_index].active = 0;
        m_curtain[curtain_index].phase = CURTAIN_BOUNCE;
    }
}

void dScMgLuigi_c::curtain_state_fast(int curtain_index)
{
    int screen_x;

    m_curtain[curtain_index].x += m_curtain[curtain_index].vel_x;
    screen_x = m_curtain[curtain_index].x >> 12;

    if (curtain_index == 0) {
        m_curtain[curtain_index].vel_x += FX32_CONST(0.078125);
        if (screen_x >= LUIGI_CENTER_X && m_curtain[curtain_index].vel_x > 0) {
            m_curtain[curtain_index].x = FX32_CONST(128);
            m_curtain[curtain_index].active = 0;
            m_curtain[curtain_index].phase = CURTAIN_BOUNCE;
            if (curtain_index == 0)
                Audio::play_bank2_2_d(NCS_SE_MGS_SNR1);
            return;
        }
        if (curtain_index != 0)
            return;
        m_curtain[curtain_index].sound = sound_play_if_not_active(
                m_curtain[curtain_index].sound, NCS_SEQARC_SYSTEM, NCS_SE_MGS_SNRR1, 0
        );
    } else {
        m_curtain[curtain_index].vel_x -= FX32_CONST(0.078125);
        if (screen_x <= LUIGI_CENTER_X && m_curtain[curtain_index].vel_x < 0) {
            m_curtain[curtain_index].x = FX32_CONST(128);
            m_curtain[curtain_index].active = 0;
            m_curtain[curtain_index].phase = CURTAIN_BOUNCE;
            if (curtain_index != 0)
                return;
            Audio::play_bank2_2_d(NCS_SE_MGS_SNR1);
            return;
        }
        if (curtain_index != 0)
            return;
        m_curtain[curtain_index].sound = sound_play_if_not_active(
                m_curtain[curtain_index].sound, NCS_SEQARC_SYSTEM, NCS_SE_MGS_SNRR1, 0
        );
    }
}

void dScMgLuigi_c::curtain_state_hold(int curtain_index)
{
    int screen_x;
    m_curtain[curtain_index].count = m_curtain[curtain_index].count + 1;
    if (m_curtain[curtain_index].count == LUIGI_CURTAIN_STAGE_2_FRAMES)
        Audio::play_bank2_2_d(NCS_SE_MGS_SNR1);
    if (curtain_index == 0) {
        if (m_curtain[curtain_index].count <= LUIGI_CURTAIN_STAGE_2_FRAMES) {
            m_curtain[curtain_index].sound = sound_play_if_not_active(
                    m_curtain[curtain_index].sound, NCS_SEQARC_SYSTEM, NCS_SE_MGS_SNRR1, 0
            );
        }
    }
    if (m_curtain[curtain_index].delay != 0) {
        m_curtain[curtain_index].delay--;
        if ((s16)m_curtain[curtain_index].delay < 0)
            m_curtain[curtain_index].delay = 0;
        return;
    }
    m_curtain[curtain_index].x += m_curtain[curtain_index].vel_x;
    screen_x = m_curtain[curtain_index].x >> 12;
    if (curtain_index == 0) {
        m_curtain[curtain_index].vel_x += FX32_CONST(0.078125);
        if (screen_x > LUIGI_CENTER_X)
            return;
        m_curtain[curtain_index].x = FX32_CONST(128);
        m_curtain[curtain_index].active = 0;
        m_curtain[curtain_index].phase = CURTAIN_BOUNCE;
        free_gfx_slots_by_id(MG_BANNER_NONE);
        if (m_prompt_blink_count != 0)
            return;
        m_prompt_enabled = 1;
        m_prompt_blink_count = 1;
        m_prompt_blink_timer = 0;
    } else {
        m_curtain[curtain_index].vel_x -= FX32_CONST(0.078125);
        if (screen_x < LUIGI_CENTER_X)
            return;
        m_curtain[curtain_index].x = FX32_CONST(128);
        m_curtain[curtain_index].active = 0;
        m_curtain[curtain_index].phase = CURTAIN_BOUNCE;
        free_gfx_slots_by_id(MG_BANNER_NONE);
        if (m_prompt_blink_count == 0) {
            m_prompt_enabled = 1;
            m_prompt_blink_count = 1;
            m_prompt_blink_timer = 0;
        }
    }
}

void dScMgLuigi_c::curtain_state_bounce(int curtain_index)
{
    int screen_x;
    m_curtain[curtain_index].x += m_curtain[curtain_index].vel_x;
    screen_x = m_curtain[curtain_index].x >> 12;
    if (curtain_index == 0) {
        m_curtain[curtain_index].vel_x -= FX32_CONST(0.0625);
        if (screen_x >= LUIGI_CURTAIN_OFFSCREEN_RIGHT_X) {
            m_curtain[curtain_index].x = FX32_CONST(320);
            m_curtain[curtain_index].phase++;
            m_curtain[curtain_index].delay = LUIGI_CURTAIN_DELAY;
            m_curtain[curtain_index].vel_x = -FX32_CONST(6);
        }
    } else {
        m_curtain[curtain_index].vel_x += FX32_CONST(0.0625);
        if (screen_x <= -LUIGI_CURTAIN_OFFSCREEN_LEFT_X) {
            m_curtain[curtain_index].x = -FX32_CONST(64);
            m_curtain[curtain_index].phase++;
            m_curtain[curtain_index].delay = LUIGI_CURTAIN_DELAY;
            m_curtain[curtain_index].vel_x = FX32_CONST(6);
        }
    }
    if (curtain_index == 0) {
        m_curtain[curtain_index].sound = sound_play_if_not_active(
                m_curtain[curtain_index].sound, NCS_SEQARC_SYSTEM, NCS_SE_MGS_SNRR1, 0
        );
    }
}

void dScMgLuigi_c::curtain_update(int i)
{
    extern luigi_slot_handler s_luigi_curtain_state_table[];
    (this->*(s_luigi_curtain_state_table[m_curtain[i].phase]))(i);
}

void dScMgLuigi_c::curtain_start(int curtain_index)
{
    extern unsigned char g_main_screen_windows;
    int round_in_set;

    if (m_curtain[curtain_index].delay != 0) {
        m_curtain[curtain_index].delay--;
        if ((s16)m_curtain[curtain_index].delay < 0)
            m_curtain[curtain_index].delay = 0;
        return;
    }

    G2_SetWndOBJInsidePlane(GX_WND_PLANEMASK_BG3 | GX_WND_PLANEMASK_OBJ, 1);
    G2_SetWndOutsidePlane(GX_WND_PLANEMASK_BG2 | GX_WND_PLANEMASK_OBJ, 0);
    GX_SetVisibleWnd(GX_WNDMASK_OW);
    g_main_screen_windows = LUIGI_WINDOW_OBJ_BIT;

    m_curtain[curtain_index].x = s_luigi_curtain_x[curtain_index] << 12;
    m_curtain[curtain_index].y = FX32_CONST(96);
    m_curtain[curtain_index].shown = 1;
    m_curtain[curtain_index].state = CURTAIN_UPDATE;
    if (curtain_index != 0)
        m_curtain[curtain_index].vel_x = -FX32_CONST(8);
    else
        m_curtain[curtain_index].vel_x = FX32_CONST(8);

    round_in_set = m_level;
    while (round_in_set >= LUIGI_ROUNDS_PER_SET)
        round_in_set -= LUIGI_ROUNDS_PER_SET;
    if (round_in_set != 0) {
        m_curtain[curtain_index].state = CURTAIN_SLOW;
        if (curtain_index != 0)
            m_curtain[curtain_index].vel_x = -FX32_CONST(7);
        else
            m_curtain[curtain_index].vel_x = FX32_CONST(7);
    }
    m_curtain[curtain_index].sound = 0;
}

int dScMgLuigi_c::curtains_done()
{
    extern luigi_slot_handler s_luigi_curtain_table[];
    int active_curtains = 0;
    int curtain_index = 0;
    do {
        if (m_curtain[curtain_index].active != 0) {
            (this->*s_luigi_curtain_table[m_curtain[curtain_index].state])(curtain_index);
            active_curtains++;
        }
        curtain_index++;
    } while (curtain_index < LUIGI_NUM_CURTAINS);
    return active_curtains == 0;
}

void dScMgLuigi_c::reset_curtains()
{
    int i;
    for (i = 0; i < LUIGI_NUM_CURTAINS; i++) {
        m_curtain[i].active = 1;
        m_curtain[i].state = CURTAIN_START;
        m_curtain[i].delay = 0;
        m_curtain[i].count = 0;
        m_curtain[i].shown = 0;
        m_curtain[i].phase = CURTAIN_BOUNCE;
    }
}

void dScMgLuigi_c::draw_timer()
{
    int language;
    if (m_state < STEP_PLAY_ROUND)
        return;
    language = get_game_language();
    draw_oam_sprite(s_luigi_text_sprites_by_language[language][3], LUIGI_CAPTION_X, LUIGI_CAPTION_Y, 0);
    mg_draw_number_rotated(LUIGI_TIMER_X, LUIGI_TIMER_Y, m_time, 1, -1, FX32_CONST(0.5), 0);
}

void dScMgLuigi_c::tick_timer()
{
    if (m_time != 0) {
        m_time_tick++;
        if (m_time_tick < LUIGI_FRAMES_PER_SECOND)
            return;
        m_time_tick = 0;
        m_time--;
        if ((s16)m_time <= 0)
            m_time = 0;
        if (m_time <= LUIGI_WARNING_SECONDS) {
            Audio::play_bank2_2_d(NCS_SE_MGT_COUNT_TIMER_0);
            return;
        }
        Audio::play_bank2_2_d(NCS_SE_MGT_COUNT_TIMER_1);
        return;
    }
    Audio::play_bank2_2_d((m_wanted << 3) + LUIGI_SFX_TIMEOUT_BASE);
    sound_play_bank2_2_d(NCS_SE_SYS_BUZZER);
    begin_catch(0);
}

OamEntry s_luigi_picture_sprite0[1] = { { 0x00f0, 0x81f0, 0x4084, 0xffff } };
OamEntry s_luigi_picture_sprite1[1] = { { 0x00f0, 0x81f0, 0x5088, 0xffff } };
OamEntry s_luigi_picture_sprite2[1] = { { 0x00f0, 0x81f0, 0x608c, 0xffff } };
OamEntry s_luigi_picture_sprite3[1] = { { 0x00f0, 0x81f0, 0x7080, 0xffff } };
OamEntry* s_luigi_picture_sprites[] = {
    s_luigi_picture_sprite0, s_luigi_picture_sprite1, s_luigi_picture_sprite2, s_luigi_picture_sprite3
};

void dScMgLuigi_c::draw_pictures()
{
    int i;
    if (m_state == STATE_SETUP)
        return;
    for (i = 0; i < PICTURE_NUM; i++) {
        if (m_shown[i] == 1) {
            hud_render_sprite(
                    s_luigi_picture_sprites[m_character[i]], m_pos_x[i] >> 12, m_pos_y[i] >> 12, -1, 0
            );
        }
    }
}

void dScMgLuigi_c::draw_penalties()
{
    extern OamEntry* s_mg_digit_sprites[];
    int penalty_index;
    for (penalty_index = 0; penalty_index < PENALTY_NUM; penalty_index++) {
        if (m_penalty[penalty_index].shown != 0) {
            int x = m_penalty[penalty_index].x >> 0xc;
            int y = m_penalty[penalty_index].y >> 0xc;
            s32 language;
            if (x <= LUIGI_MARK_MIN_X)
                x = LUIGI_MARK_MIN_X;
            if (x >= LUIGI_MARK_MAX_X)
                x = LUIGI_MARK_MAX_X;
            if (y <= LUIGI_ICON_MIN_Y)
                y = LUIGI_ICON_MIN_Y;
            if (y >= LUIGI_ICON_MAX_Y)
                y = LUIGI_ICON_MAX_Y;
            language = get_game_language();
            mg_render_sub_sprite_mtx(
                    s_luigi_text_sprites_by_language[language][LUIGI_TEXT_MINUS],
                    x - LUIGI_TIME_PENALTY_DX,
                    y,
                    0
            );
            mg_render_sub_sprite_mtx(s_mg_digit_sprites[LUIGI_DIGIT_PENALTY_TENS], x, y, 0);
            mg_render_sub_sprite_mtx(
                    s_mg_digit_sprites[LUIGI_DIGIT_PENALTY_ONES], x + LUIGI_TIME_PENALTY_DX, y, 0
            );
        }
    }
}

void dScMgLuigi_c::update_penalties()
{
    for (int i = 0; i < PENALTY_NUM; i++) {
        if (m_penalty[i].active != 0) {
            if (m_penalty[i].phase == 0) {
                if (m_penalty[i].timer != 0) {
                    m_penalty[i].timer--;
                    if ((s16)m_penalty[i].timer < 0)
                        m_penalty[i].timer = 0;
                    m_penalty[i].y += m_penalty[i].vel_y;
                    m_penalty[i].vel_y += FX32_CONST(0.0625);
                } else {
                    m_penalty[i].timer = LUIGI_PENALTY_FRAMES;
                    m_penalty[i].phase += 1;
                }
            } else {
                if (m_penalty[i].timer != 0) {
                    m_penalty[i].timer--;
                    if ((s16)m_penalty[i].timer < 0)
                        m_penalty[i].timer = 0;
                } else {
                    m_penalty[i].timer = 0;
                    m_penalty[i].active = 0;
                    m_penalty[i].shown = 0;
                }
            }
        }
    }
}

void dScMgLuigi_c::add_penalty(int picture_index)
{
    int penalty_index;
    for (penalty_index = 0; penalty_index < PENALTY_NUM; penalty_index++) {
        if (m_penalty[penalty_index].active != 0)
            continue;
        m_penalty[penalty_index].active = 1;
        m_penalty[penalty_index].shown = 1;
        m_penalty[penalty_index].timer = LUIGI_PENALTY_FLASH_FRAMES;
        m_penalty[penalty_index].x = m_pos_x[picture_index];
        m_penalty[penalty_index].y = m_pos_y[picture_index];
        m_penalty[penalty_index].vel_y = FX32_CONST(1.0625);
        m_penalty[penalty_index].phase = 0;
        m_time -= LUIGI_PENALTY_SECONDS;
        if ((s16)m_time < 0)
            m_time = 0;
        return;
    }
}

void dScMgLuigi_c::draw_wanted_icon()
{
    if (m_icon_on == 0)
        return;
    mg_render_sub_sprite_mtx(s_luigi_picture_sprites[m_wanted], m_icon_x, m_icon_y, 0);
}

void dScMgLuigi_c::tick_picture_flash(int picture_index)
{
    m_blink[picture_index]--;
    if ((s16)m_blink[picture_index] < 0)
        m_blink[picture_index] = 0;

    if ((m_blink[picture_index] >> 2) & 1)
        m_shown[picture_index] = 0;
    else
        m_shown[picture_index] = 1;

    if (m_blink[picture_index] != 0)
        return;
    m_kind[picture_index] = 0;
    m_shown[picture_index] = 1;
}

void dScMgLuigi_c::move_picture_bounce(int picture_index)
{
    if (m_started[picture_index] == 0) {
        m_move_phase[picture_index] = LUIGI_RAND(LUIGI_PHASE_STEPS) << 12;
        m_started[picture_index]++;
        return;
    }

    {
        fx16 c = FX_CosIdx(m_move_phase[picture_index] >> 4);
        m_pos_x[picture_index] += FX_MUL(c, s_luigi_bounce_speeds[m_character[picture_index]]);
    }
    {
        fx16 s = FX_SinIdx(m_move_phase[picture_index] >> 4);
        m_pos_y[picture_index] += FX_MUL(s, s_luigi_bounce_speeds[m_character[picture_index]]);
    }

    int x = m_pos_x[picture_index] >> 0xc;
    int y = m_pos_y[picture_index] >> 0xc;

    if (x > LUIGI_BOUNCE_MAX_X) {
        m_move_phase[picture_index] = DEG(180) - m_move_phase[picture_index];
        m_pos_x[picture_index] = FX32_CONST(248);
    } else if (x < LUIGI_BOUNCE_MIN) {
        m_move_phase[picture_index] = DEG(180) - m_move_phase[picture_index];
        m_pos_x[picture_index] = FX32_CONST(8);
    }

    if (y > LUIGI_ICON_MAX_Y) {
        m_move_phase[picture_index] = -m_move_phase[picture_index];
        m_pos_y[picture_index] = FX32_CONST(184);
    } else if (y < LUIGI_BOUNCE_MIN) {
        m_move_phase[picture_index] = -m_move_phase[picture_index];
        m_pos_y[picture_index] = FX32_CONST(8);
    }
}

void dScMgLuigi_c::move_picture_sway(int idx)
{
    if (m_started[idx] == 0) {
        m_move_phase[idx] = 0;
        m_started[idx]++;
        if (m_character[idx] == 0) {
            m_vel_x[idx] = s_luigi_sway_speed[m_character[idx]];
        } else {
            m_vel_x[idx] = -s_luigi_sway_speed[m_character[idx]];
        }
        m_vel_y[idx] = s_luigi_sway_start_vy[m_character[idx]];
        return;
    }
    m_pos_x[idx] += m_vel_x[idx];
    m_pos_y[idx] += m_vel_y[idx];
    if (m_move_phase[idx] == 0) {
        if (m_vel_x[idx] > 0) {
            m_vel_x[idx] -= s_luigi_sway_accel[m_character[idx]];
            if (m_vel_x[idx] <= 0) {
                m_vel_x[idx] = 0;
                m_move_phase[idx] = LUIGI_PHASE_STOPPED;
            }
        } else if (m_vel_x[idx] < 0) {
            m_vel_x[idx] += s_luigi_sway_accel[m_character[idx]];
            if (m_vel_x[idx] >= 0) {
                m_vel_x[idx] = 0;
                m_move_phase[idx] = 1;
            }
        }
    } else if (m_move_phase[idx] == 1) {
        m_vel_x[idx] += s_luigi_sway_accel[m_character[idx]];
        if (m_vel_x[idx] >= s_luigi_sway_speed[m_character[idx]]) {
            m_move_phase[idx] = 0;
        }
    } else {
        m_vel_x[idx] -= s_luigi_sway_accel[m_character[idx]];
        if (m_vel_x[idx] <= -s_luigi_sway_speed[m_character[idx]]) {
            m_move_phase[idx] = 0;
        }
    }
    wrap_picture(idx);
}

void dScMgLuigi_c::move_picture_drift_random(int picture_index)
{
    if (m_started[picture_index] == 0) {
        m_move_phase[picture_index] = LUIGI_RAND(LUIGI_PHASE_STEPS) << 12;
        m_started[picture_index]++;
        return;
    }
    {
        fx16 c = FX_CosIdx(m_move_phase[picture_index] >> 4);
        m_pos_x[picture_index] += FX_MUL(c, s_luigi_drift_random_speed[m_character[picture_index]]);
    }
    {
        fx16 s = FX_SinIdx(m_move_phase[picture_index] >> 4);
        m_pos_y[picture_index] += FX_MUL(s, s_luigi_drift_random_speed[m_character[picture_index]]);
    }
    wrap_picture(picture_index);
}

void dScMgLuigi_c::move_picture_drift_by_row(int picture_index)
{
    int row_index;
    int column_index;
    if (m_started[picture_index] == 0) {
        m_started[picture_index]++;
        row_index = 0;
        column_index = picture_index;
        if (picture_index >= LUIGI_GRID_COLS) {
            do {
                column_index -= LUIGI_GRID_COLS;
                row_index++;
            } while (column_index >= LUIGI_GRID_COLS);
        }
        if (m_row_dir[row_index] != 0) {
            m_move_phase[picture_index] = DEG(180);
        } else {
            m_move_phase[picture_index] = 0;
        }
        return;
    }
    {
        fx16 c = FX_CosIdx(m_move_phase[picture_index] >> 4);
        m_pos_x[picture_index] += FX_MUL(c, s_luigi_drift_by_row_speed[m_character[picture_index]]);
    }
    {
        fx16 s = FX_SinIdx(m_move_phase[picture_index] >> 4);
        m_pos_y[picture_index] += FX_MUL(s, s_luigi_drift_by_row_speed[m_character[picture_index]]);
    }
    wrap_picture(picture_index);
}

void dScMgLuigi_c::move_picture_drift_by_column(int picture_index)
{
    if (m_started[picture_index] == 0) {
        m_started[picture_index]++;
        if (m_col_dir[picture_index & (LUIGI_GRID_COLS - 1)] != 0) {
            m_move_phase[picture_index] = DEG(90);
        } else {
            m_move_phase[picture_index] = DEG(270);
        }
        return;
    }
    {
        fx16 c = FX_CosIdx(m_move_phase[picture_index] >> 4);
        m_pos_x[picture_index] += FX_MUL(c, s_luigi_drift_by_column_speed[m_character[picture_index]]);
    }
    {
        fx16 s = FX_SinIdx(m_move_phase[picture_index] >> 4);
        m_pos_y[picture_index] += FX_MUL(s, s_luigi_drift_by_column_speed[m_character[picture_index]]);
    }
    wrap_picture(picture_index);
}

void dScMgLuigi_c::move_picture_drift_by_level(int picture_index)
{
    if (m_started[picture_index] == 0) {
        u8 character = m_character[picture_index];
        m_move_phase[picture_index] = m_level_phase[character];
        m_started[picture_index]++;
    } else {
        {
            fx16 c = FX_CosIdx(m_move_phase[picture_index] >> 4);
            m_pos_x[picture_index] += FX_MUL(c, s_luigi_drift_by_level_speed[m_character[picture_index]]);
        }
        {
            fx16 s = FX_SinIdx(m_move_phase[picture_index] >> 4);
            m_pos_y[picture_index] += FX_MUL(s, s_luigi_drift_by_level_speed[m_character[picture_index]]);
        }
        wrap_picture(picture_index);
    }
}

void dScMgLuigi_c::move_picture_drift_fixed(int picture_index)
{
    if (m_started[picture_index] == 0) {
        m_move_phase[picture_index] = DEG(135);
        m_started[picture_index]++;
        return;
    }
    {
        fx16 c = FX_CosIdx(m_move_phase[picture_index] >> 4);
        m_pos_x[picture_index] += FX_MUL(c, s_luigi_drift_fixed_speed[m_character[picture_index]]);
    }
    {
        fx16 s = FX_SinIdx(m_move_phase[picture_index] >> 4);
        m_pos_y[picture_index] += FX_MUL(s, s_luigi_drift_fixed_speed[m_character[picture_index]]);
    }
    wrap_picture(picture_index);
}

void dScMgLuigi_c::wrap_picture(int i)
{
    int x = m_pos_x[i] >> 12;
    int y = m_pos_y[i] >> 12;
    if (x > LUIGI_OFFSCREEN_RIGHT_X)
        m_pos_x[i] = -FX32_CONST(16);
    if (x < -LUIGI_OFFSCREEN_MARGIN)
        m_pos_x[i] = FX32_CONST(272);
    if (y > LUIGI_OFFSCREEN_BOTTOM_Y)
        m_pos_y[i] = -FX32_CONST(16);
    if (y < -LUIGI_OFFSCREEN_MARGIN)
        m_pos_y[i] = FX32_CONST(208);
}

void dScMgLuigi_c::stop_picture(int idx)
{
    m_vel_x[idx] = 0;
    m_vel_y[idx] = 0;
}

void dScMgLuigi_c::restart_picture(int idx)
{
    unsigned short board = m_board;
    m_shown[idx] = 1;
    m_started[idx] = 0;
    m_kind[idx] = s_luigi_board_movers[board] + 1;
}

void dScMgLuigi_c::update_pictures()
{
    extern luigi_slot_handler s_luigi_slot_handlers[];
    int picture_index;
    for (picture_index = 0; picture_index < PICTURE_NUM; picture_index++) {
        if (m_active[picture_index] != 0) {
            unsigned char picture_state = m_kind[picture_index];
            (this->*s_luigi_slot_handlers[picture_state])(picture_index);
        }
    }
}

void dScMgLuigi_c::begin_catch(int found)
{
    int round_in_set;
    m_icon_x = m_pos_x[m_target - 1] >> 0xc;
    m_icon_y = m_pos_y[m_target - 1] >> 0xc;
    m_icon_on = LUIGI_ICON_FRAMES;
    m_state = STATE_CATCH;
    m_catch_wait = LUIGI_CATCH_WAIT_FRAMES;
    round_in_set = m_level;
    while (round_in_set >= LUIGI_ROUNDS_PER_SET)
        round_in_set -= LUIGI_ROUNDS_PER_SET;
    if (round_in_set != LUIGI_ROUNDS_PER_SET - 1)
        m_catch_wait += LUIGI_CATCH_WAIT_EXTRA;
    if (found == 0)
        m_catch_wait = LUIGI_CATCH_WAIT_MISS;
    m_found = (unsigned char)found;
    start_iris();
    m_iris[0].state = IRIS_GROW;
}

void dScMgLuigi_c::check_touch()
{
    int player_slot = g_active_player_slot;
    int touch_pressed = 0;
    int target;
    int picture_index;

    if (g_touch_info[player_slot].held != 0) {
        if (g_touch_info[player_slot].edge != 0)
            touch_pressed = 1;
    }
    if (touch_pressed == 0)
        return;

    target = m_target;
    {
        int dx = g_touch_info[player_slot].x - (m_pos_x[target - 1] >> 12);
        int dy = g_touch_info[player_slot].y - (m_pos_y[target - 1] >> 12);
        if (dx <= LUIGI_HIT_RADIUS && dx >= -LUIGI_HIT_RADIUS && dy <= LUIGI_HIT_RADIUS
            && dy >= -LUIGI_HIT_RADIUS) {
            int level, sound_tier;

            begin_catch(1);
            target = m_target;
            start_reward(target - 1);

            level = m_level;
            sound_tier = 0;
            if (level >= LUIGI_TIER2_LEVEL)
                sound_tier = 2;
            else if (level >= LUIGI_TIER1_LEVEL)
                sound_tier = 1;
            sound_play_bank2_2_d(NCS_SE_SYS_CORRECT_CHIME);

            {
                int sound_base = s_luigi_touch_sfx[sound_tier];
                sound_play_bank2_2_d(sound_base + (m_wanted << 3));
            }
            return;
        }
    }

    for (picture_index = 0; picture_index < PICTURE_NUM; picture_index++) {
        if (m_active[picture_index] == 1) {
            if (m_kind[picture_index] != PIC_FLASH) {
                int dx2 = g_touch_info[player_slot].x - (m_pos_x[picture_index] >> 12);
                int dy2 = g_touch_info[player_slot].y - (m_pos_y[picture_index] >> 12);
                if (dx2 <= LUIGI_HIT_RADIUS && dx2 >= -LUIGI_HIT_RADIUS && dy2 <= LUIGI_HIT_RADIUS
                    && dy2 >= -LUIGI_HIT_RADIUS) {
                    add_penalty(picture_index);
                    m_found = 0;
                    m_kind[picture_index] = PIC_FLASH;
                    m_blink[picture_index] = LUIGI_BLINK_FRAMES;
                    if (m_time != 0) {
                        int target_index = m_target;
                        int target_offset_x = (m_pos_x[target_index - 1] >> 12) - LUIGI_CENTER_X;
                        int pan = (target_offset_x * LUIGI_PAN_RANGE) >> 7;
                        if (pan >= LUIGI_PAN_RANGE)
                            pan = LUIGI_PAN_RANGE;
                        if (pan <= -LUIGI_PAN_RANGE)
                            pan = -LUIGI_PAN_RANGE;
                        play_sound_with_track_pan(
                                NCS_SEQARC_SYSTEM, (m_wanted << 3) + LUIGI_SFX_PAN_BASE, 0xffff, pan
                        );
                        sound_play_bank2_2_d(NCS_SE_SYS_BUZZER);
                    }
                    return;
                }
            }
        }
    }
}

void dScMgLuigi_c::place_board_layout()
{
    int layout;
    u32 randomValue;
    int i;

    layout = s_luigi_board_modes[m_board];
    if (layout == 1) {
        int i;
        int picture_index;
        int column;
        int first_character;
        picture_index = 0;
        randomValue = random_int_internal(&g_minigame_rng.value);
        first_character = ((randomValue >> 16) & LUIGI_RAND_MASK) * LUIGI_NUM_CHARACTERS >> 15;
        randomValue = random_int_internal(&g_minigame_rng.value);
        m_target = ((randomValue >> 16) & LUIGI_RAND_MASK) * LUIGI_NUM_CHARACTERS >> 15;
        for (i = 0; i < LUIGI_GRID2; i++) {
            for (column = 0; column < LUIGI_GRID2; column++) {
                m_pos_x[picture_index] = (LUIGI_GRID2_X0 + column * 0x20) << 12;
                m_pos_y[picture_index] = (LUIGI_GRID2_Y0 + i * 0x20) << 12;
                m_active[picture_index] = 1;
                m_kind[picture_index] = PIC_RESTART;
                m_character[picture_index] = (first_character + picture_index) & LUIGI_CHARACTER_MASK;
                if (m_wanted == m_character[picture_index])
                    m_target = picture_index + 1;
                picture_index++;
            }
        }
    } else if (layout == 2) {
        int i;
        int picture_index;
        int column;
        picture_index = 0;
        randomValue = random_int_internal(&g_minigame_rng.value);
        m_target = (((randomValue >> 16) & LUIGI_RAND_MASK) * (LUIGI_GRID4 * LUIGI_GRID4) >> 15) + 1;
        for (i = 0; i < LUIGI_GRID4; i++) {
            for (column = 0; column < LUIGI_GRID4; column++) {
                u8 character_offset;
                m_pos_x[picture_index] = (LUIGI_GRID4_X0 + column * 0x20) << 12;
                m_pos_y[picture_index] = (LUIGI_GRID4_Y0 + i * 0x20) << 12;
                m_active[picture_index] = 1;
                m_kind[picture_index] = PIC_RESTART;
                randomValue = random_int_internal(&g_minigame_rng.value);
                m_character[picture_index]
                        = ((randomValue >> 16) & LUIGI_RAND_MASK) * LUIGI_NUM_CHARACTERS >> 15;
                if (m_wanted == m_character[picture_index]) {
                    randomValue = random_int_internal(&g_minigame_rng.value);
                    character_offset
                            = ((randomValue >> 16) & LUIGI_RAND_MASK) * (LUIGI_NUM_CHARACTERS - 1) >> 15;
                    m_character[picture_index] += character_offset + 1;
                    m_character[picture_index] &= LUIGI_CHARACTER_MASK;
                }
                if (picture_index == m_target - 1)
                    m_character[picture_index] = m_wanted;
                picture_index++;
            }
        }
    } else if (layout == 3) {
        int i;
        int picture_index;
        int column;
        picture_index = 0;
        randomValue = random_int_internal(&g_minigame_rng.value);
        m_target = (((randomValue >> 16) & LUIGI_RAND_MASK) * (LUIGI_GRID_ROWS * LUIGI_GRID_COLS) >> 15) + 1;
        for (i = 0; i < LUIGI_GRID_ROWS; i++) {
            for (column = 0; column < LUIGI_GRID_COLS; column++) {
                u8 character_offset;
                m_pos_x[picture_index] = (LUIGI_GRID_X0 + column * 0x20) << 12;
                m_pos_y[picture_index] = (LUIGI_GRID_X0 + i * 0x20) << 12;
                m_active[picture_index] = 1;
                m_kind[picture_index] = PIC_RESTART;
                randomValue = random_int_internal(&g_minigame_rng.value);
                m_character[picture_index]
                        = ((randomValue >> 16) & LUIGI_RAND_MASK) * LUIGI_NUM_CHARACTERS >> 15;
                if (m_wanted == m_character[picture_index]) {
                    randomValue = random_int_internal(&g_minigame_rng.value);
                    character_offset
                            = ((randomValue >> 16) & LUIGI_RAND_MASK) * (LUIGI_NUM_CHARACTERS - 1) >> 15;
                    m_character[picture_index] += character_offset + 1;
                    m_character[picture_index] &= LUIGI_CHARACTER_MASK;
                }
                if (picture_index == m_target - 1)
                    m_character[picture_index] = m_wanted;
                picture_index++;
            }
        }
    } else {
        int picture_index;
        int i;
        picture_index = 0;
        randomValue = random_int_internal(&g_minigame_rng.value);
        m_target = (((randomValue >> 16) & LUIGI_RAND_MASK) * LUIGI_GRID_COLS >> 15) + 1;
        for (i = 0; i < LUIGI_GRID_COLS; i++) {
            u8 character_offset;
            m_pos_x[picture_index] = (LUIGI_GRID_X0 + i * 0x20) << 12;
            m_pos_y[picture_index] = -(LUIGI_FALL_START_Y << 12);
            m_active[picture_index] = 1;
            m_kind[picture_index] = PIC_RESTART;
            randomValue = random_int_internal(&g_minigame_rng.value);
            m_character[picture_index]
                    = ((randomValue >> 16) & LUIGI_RAND_MASK) * (LUIGI_NUM_CHARACTERS - 1) >> 15;
            if (m_wanted == m_character[picture_index]) {
                randomValue = random_int_internal(&g_minigame_rng.value);
                character_offset = (((randomValue >> 16) & LUIGI_RAND_MASK) * 2 >> 15) + 1;
                m_character[picture_index] += character_offset;
                if (m_character[picture_index] >= LUIGI_NUM_CHARACTERS - 1)
                    m_character[picture_index] = 0;
            }
            if (picture_index == m_target - 1)
                m_character[picture_index] = m_wanted;
            picture_index++;
        }
    }

    for (i = 0; i < LUIGI_GRID_COLS; i++)
        m_col_dir[i] = LUIGI_RAND(LUIGI_NUM_DIRECTIONS);
    for (i = 0; i < LUIGI_GRID_ROWS; i++)
        m_row_dir[i] = LUIGI_RAND(LUIGI_NUM_DIRECTIONS);
    m_filled++;
}

void dScMgLuigi_c::place_next_picture()
{
    int board_index;
    int picture_index;
    int capacity;
    int col;
    int row;
    int attempts;
    u32 randomValue;

    if (m_filled != 0)
        return;

    board_index = m_board;
    if (s_luigi_board_modes[board_index] != 0) {
        place_board_layout();
        return;
    }

    capacity = s_luigi_place_limits[board_index];
    picture_index = m_target;

    randomValue = random_int_internal(&g_minigame_rng.value);
    m_character[picture_index] = ((randomValue >> 16) & LUIGI_RAND_MASK) * LUIGI_NUM_CHARACTERS >> 15;
    {
        u8* character = &m_character[picture_index];
        if (m_wanted == m_character[picture_index]) {
            *character += LUIGI_RAND(LUIGI_NUM_CHARACTERS - 1) + 1;
            *character &= LUIGI_CHARACTER_MASK;
        }
    }

    if (picture_index == 0) {
        int jitter_x;
        int jitter_y;
        do {
            col = LUIGI_RAND(LUIGI_FIELD_COLS);
            row = LUIGI_RAND(LUIGI_FIELD_ROWS);
        } while (col >= LUIGI_HOLE_COL_MIN && col <= LUIGI_HOLE_COL_MAX && row >= LUIGI_HOLE_ROW_MIN
                 && row <= LUIGI_HOLE_ROW_MAX);

        jitter_y = -LUIGI_JITTER_LOW;
        jitter_x = jitter_y;
        jitter_x += LUIGI_RAND(LUIGI_JITTER_RANGE);
        jitter_y += LUIGI_RAND(LUIGI_JITTER_RANGE);

        if (s_luigi_board_flags[board_index] != 0) {
            m_pos_x[0] = (col * LUIGI_FIELD_CELL + (jitter_x + LUIGI_FIELD_X0)) << 12;
            m_pos_y[0] = (row * LUIGI_FIELD_CELL + (jitter_y + LUIGI_FIELD_Y0)) << 12;
            m_active[0] = 1;
            m_kind[0] = PIC_RESTART;
            m_character[0] = m_wanted;
            m_grid[col][row] = 1;
            m_target++;
            return;
        } else {
            int target_index = capacity - 1;
            m_pos_x[target_index] = (col * LUIGI_FIELD_CELL + LUIGI_FIELD_X0) << 12;
            m_pos_y[target_index] = (row * LUIGI_FIELD_CELL + LUIGI_FIELD_Y0) << 12;
            m_active[target_index] = 1;
            m_kind[target_index] = PIC_RESTART;
            m_character[target_index] = m_wanted;
            m_grid[col][row] = 1;
        }
    }

    attempts = 0;
    while (1) {
        if (attempts >= LUIGI_MAX_PLACE_ATTEMPTS) {
            col++;
            if (col >= LUIGI_SCAN_COLS) {
                row++;
                col = 0;
                if (row >= LUIGI_SCAN_ROWS)
                    row = 0;
            }
        } else {
            col = LUIGI_RAND(LUIGI_FIELD_COLS);
            row = LUIGI_RAND(LUIGI_FIELD_ROWS);
        }
        if (m_grid[col][row] == 0) {
            int jitter_x;
            int jitter_y;
            jitter_y = -LUIGI_JITTER_LOW;
            jitter_x = jitter_y;
            jitter_x += LUIGI_RAND(LUIGI_JITTER_RANGE);
            jitter_y += LUIGI_RAND(LUIGI_JITTER_RANGE);
            m_pos_x[picture_index] = (col * LUIGI_FIELD_CELL + (jitter_x + LUIGI_FIELD_X0)) << 12;
            m_pos_y[picture_index] = (row * LUIGI_FIELD_CELL + (jitter_y + LUIGI_FIELD_Y0)) << 12;
            m_grid[col][row] = 1;
            break;
        }
        attempts++;
    }

    m_active[picture_index] = 1;
    m_kind[picture_index] = PIC_RESTART;
    m_target++;

    const u8* target_first = &s_luigi_board_flags[board_index];
    if (m_target >= (s_luigi_board_flags[board_index] != 0 ? capacity : capacity - 1)) {
        if (LUIGI_IS_STACKED_BOARD(board_index)) {
            m_pos_x[picture_index] = m_pos_x[capacity - 1];
            m_pos_y[picture_index] = m_pos_y[capacity - 1] - FX32_CONST(20);
        }
        m_filled = 1;
        if (*target_first != 0)
            m_target = 1;
        else
            m_target = capacity;
    }

    if (m_filled == 0)
        return;

    m_level_phase[0] = LUIGI_RAND(LUIGI_PHASE_STEPS) << 12;
    m_level_phase[1] = LUIGI_RAND(LUIGI_PHASE_STEPS) << 12;
    m_level_phase[2] = LUIGI_RAND(LUIGI_PHASE_STEPS) << 12;
    m_level_phase[3] = LUIGI_RAND(LUIGI_PHASE_STEPS) << 12;
}

void dScMgLuigi_c::choose_target()
{
    extern u16 s_luigi_wanted_poster_tiles[];
    s32 tile_row;
    s32 choice_offset;
    u16* dst;
    u16 source_tile;
    u16 t;
    s32 tile_column;
    volatile u16 tile;

    t = m_time;
    choice_offset = 0;
    if (t >= LUIGI_PICKS_TIME_HIGH) {
        choice_offset = LUIGI_PICKS_TIME_HIGH;
    } else if (t >= LUIGI_PICKS_TIME_MID) {
        choice_offset = LUIGI_PICKS_TIME_MID;
    }

    m_wanted = (s_luigi_wanted_picks + choice_offset)[LUIGI_RAND(LUIGI_PICKS_PER_BLOCK)];

    t = m_board;
    if (t == LUIGI_BOARD_FORCED_WANTED) {
        m_wanted = 1;
    }
    if (LUIGI_IS_STACKED_BOARD(t)) {
        if (m_wanted == LUIGI_NUM_CHARACTERS - 1) {
            m_wanted = (u8)LUIGI_RAND(LUIGI_NUM_CHARACTERS - 1);
        }
    }

    for (tile_row = 0; tile_row < LUIGI_PANEL_TILES; tile_row++) {
        dst = (u16*)((char*)G2_GetBG3ScrPtr() + LUIGI_WANTED_PANEL_OFFSET) + tile_row * 0x20;
        source_tile = s_luigi_wanted_poster_tiles[m_wanted] + tile_row * 0x20;
        for (tile_column = 0; tile_column < LUIGI_PANEL_TILES; tile_column++) {
            tile = ((u16*)G2_GetBG3ScrPtr())[source_tile];
            MI_CpuFill16(dst, tile, sizeof(u16));
            source_tile++;
            dst++;
        }
    }
}

void dScMgLuigi_c::choose_board()
{
    int board_index;
    m_prev_board = m_board;
    board_index = m_level;
    if (board_index >= LUIGI_BOARD_REPEAT_FROM) {
        int pick = LUIGI_RAND(LUIGI_REPEAT_BOARDS);
        if (pick + LUIGI_REPEAT_BOARD_BASE == m_prev_board) {
            int step = LUIGI_RAND(LUIGI_REPEAT_BOARDS - 1) + 1;
            pick += step;
            if (pick >= LUIGI_REPEAT_BOARDS)
                pick -= LUIGI_REPEAT_BOARDS;
        }
        board_index = pick + LUIGI_REPEAT_BOARD_BASE;
    }
    m_board = board_index;
}

void dScMgLuigi_c::reset_board()
{
    s32 picture_index;
    s32 penalty_index;
    s32 curtain_index;
    s32 column;
    s32 row;

    for (picture_index = 0; picture_index < PICTURE_NUM; picture_index++) {
        m_pos_x[picture_index] = 0;
        m_pos_y[picture_index] = 0;
        m_vel_x[picture_index] = 0;
        m_vel_y[picture_index] = 0;
        m_kind[picture_index] = PIC_RESTART;
        m_active[picture_index] = 0;
        m_character[picture_index] = 0;
        m_blink[picture_index] = 0;
        m_move_phase[picture_index] = 0;
        m_shown[picture_index] = 0;
    }

    for (penalty_index = 0; penalty_index < PENALTY_NUM; penalty_index++) {
        m_penalty[penalty_index].x = 0;
        m_penalty[penalty_index].y = 0;
        m_penalty[penalty_index].timer = 0;
        m_penalty[penalty_index].active = 0;
        m_penalty[penalty_index].shown = 0;
    }

    for (curtain_index = 0; curtain_index < LUIGI_NUM_CURTAINS; curtain_index++) {
        m_curtain[curtain_index].active = 0;
        m_curtain[curtain_index].shown = 0;
    }

    m_reward.active = 0;
    m_reward.shown = 0;
    m_iris[0].active = 0;
    m_iris[0].x = 0;
    m_iris[0].y = 0;
    m_iris[0].state = IRIS_HOLD;
    m_iris[0].radius = 0;

    for (column = 0; column < LUIGI_FIELD_COLS; column++) {
        for (row = 0; row < LUIGI_FIELD_ROWS; row++) {
            m_grid[column][row] = 0;
        }
    }

    m_icon_on = 0;
    m_icon_x = LUIGI_CENTER_X;
    m_icon_y = LUIGI_ICON_START_Y;
    m_catch_wait = 0;

    m_target = 0;
    m_board_pending = 1;
    m_found = 0;
    m_filled = 0;
}

void dScMgLuigi_c::state_catch()
{
    extern luigi_slot_handler s_luigi_slot_handlers[];
    int flashing_count;
    int picture_index;

    update_iris();
    update_penalties();
    update_reward();

    flashing_count = 0;
    for (picture_index = 0; picture_index < PICTURE_NUM; picture_index++) {
        if (m_active[picture_index] != 0) {
            int picture_state = m_kind[picture_index];
            if (picture_state == PIC_FLASH) {
                flashing_count++;
                (this->*s_luigi_slot_handlers[picture_state])(picture_index);
            }
        }
    }
    if (flashing_count != 0)
        return;

    for (picture_index = 0; picture_index < PICTURE_NUM; picture_index++) {
        if (m_shown[picture_index] == 1)
            m_shown[picture_index] = 0;
    }

    if (m_catch_wait == 0)
        return;
    m_icon_on = 1;
    m_catch_wait -= 1;
    if ((s16)m_catch_wait > 0)
        return;
    m_catch_wait = 0;
    m_icon_on = 0;

    if (m_found != 0) {
        int round_in_set = m_level;
        while (round_in_set >= LUIGI_ROUNDS_PER_SET)
            round_in_set -= LUIGI_ROUNDS_PER_SET;
        if (round_in_set != LUIGI_ROUNDS_PER_SET - 1)
            start_round(-1);
        else
            mg_set_shared_state(MG_STATE_NEXT_ROUND);
    } else {
        mg_set_shared_state(MG_STATE_GAME_OVER);
    }
    m_prompt_enabled = 0;
}

void dScMgLuigi_c::run_play()
{
    tick_timer();
    if (m_state == STATE_CATCH)
        return;
    update_pictures();
    check_touch();
    update_penalties();
}

void dScMgLuigi_c::state_place()
{
    int i;
    for (i = 0; i < LUIGI_GRID_COLS; i++)
        place_next_picture();
    if (curtains_done() == 0)
        return;
    if (m_filled == 0)
        return;
    m_state = STEP_PLAY_ROUND;
    m_board_pending = 0;
    m_unused_timer = 0xa;
    m_unused_count = 0;
}

void dScMgLuigi_c::state_setup()
{
    m_icon_on = 0;
    reset_curtains();
    m_state = STATE_PLACE;
    choose_target();
}

extern "C" {
extern void free_gfx_slots_by_id(int arg);
extern void mg_submit_score(int);
extern void mg_show_banner(int, int, int, int, int, short);
extern unsigned char g_main_screen_layers;
extern unsigned char g_sub_screen_layers;
extern luigi_state_handler s_luigi_state_table[];
extern const char s_luigi_bg1_ncg_path[];
extern void* ov004_load_file_by_path(const char* path);
extern void decompress_lz16(void* src, void* dst);
extern void* load_file(int handle);
extern void ov004_deallocate(void* ptr);
extern void GX_LoadBG3Scr(void*, u32, u32);
extern void deallocate(void*);
extern void mg_set_top_screen_y_offset(int);
extern int s_mg_results_banner_x;
extern int s_mg_results_banner_y;
}

void dScMgLuigi_c::start_round(int mode)
{
    if (m_found != 0) {
        m_clears += 1;
        m_level += 1;
        if (m_level > LUIGI_MAX_LEVEL)
            m_level = LUIGI_MAX_LEVEL;
    }

    if (mode == MG_STATE_GAME_OVER) {
        m_time = LUIGI_START_TIME;
        m_level = 0;
        if (m_level > LUIGI_MAX_LEVEL)
            m_level = FX32_CONST(2.4409179688);

        if (g_mg_scene != 0)
            g_mg_scene->m_hud_score = 0;

        mg_submit_score(g_mg_scene != 0 ? g_mg_scene->m_hud_score : 0);
    }

    free_gfx_slots_by_id(MG_BANNER_NONE);
    reset_board();
    choose_board();

    m_state = STATE_SETUP;
    g_main_screen_layers |= DISPLAY_LAYER_BG2;
    g_sub_screen_layers &= ~DISPLAY_LAYER_BG2;

    mg_show_banner(MG_BANNER_LEVEL, LUIGI_BANNER_X, LUIGI_BANNER_Y, 1, -1, MG_BANNER_STYLE_AUTO);
}

s32 dScMgLuigi_c::render()
{
    draw_score_tally(LUIGI_TALLY_X, LUIGI_TALLY_Y, 1);
    draw_curtains();
    draw_reward();
    draw_penalties();
    draw_wanted_icon();
    draw_timer();
    draw_pictures();
    return 1;
}

s32 dScMgLuigi_c::behavior()
{
    int state = m_state;
    (this->*s_luigi_state_table[state])();
    return 1;
}

s32 dScMgLuigi_c::init_resources()
{
    char* screen_map;
    volatile u16 fill_main;
    volatile u16 fill_sub;
    void* arc;
    void* file_data;
    void* object_tiles;

    arc = ov004_load_file_by_path(s_luigi_bg1_ncg_path);
    if (arc == 0)
        return 0;

    g_main_screen_layers |= DISPLAY_LAYER_BG3;
    G2_SetBG3Priority(LUIGI_BG3_PRIORITY);
    G2_SetBG3ControlText(
            GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x9000, GX_BG_CHARBASE_0x18000
    );

    decompress_lz16(arc, (void*)G2_GetBG3CharPtr());

    file_data = load_file(ASSET_D_2D_MG_BG_LUIGI1_NCL_BIN);
    GX_LoadBGPltt(file_data, LUIGI_BG_PLTT_OFFSET, LUIGI_BG_PLTT_BYTES);
    deallocate(file_data);

    file_data = load_file(ASSET_D_2D_MG_BG_LUIGI1_NSC_BIN);
    GX_LoadBG3Scr(file_data, 0, LUIGI_SCREEN_BYTES);
    deallocate(file_data);

    g_main_screen_layers |= DISPLAY_LAYER_BG2;
    G2_SetBG2Priority(0);
    REG_BG2CNT &= ~BGCNT_MOSAIC;
    G2_SetBG2Offset(0, 0);
    G2_SetBG2ControlText(
            GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0xa000, GX_BG_CHARBASE_0x10000
    );

    file_data = load_file(ASSET_D_2D_MG_BG_LUIGI2_NCG_BIN);
    decompress_lz16(file_data, ((char*)G2_GetBG2CharPtr() + LUIGI_BG2_CHAR_OFFSET));
    deallocate(file_data);

    file_data = load_file(ASSET_D_2D_MG_BG_LUIGI2_NCL_BIN);
    GX_LoadBGPltt(file_data, LUIGI_TEXT_PLTT_OFFSET, LUIGI_TEXT_PLTT_BYTES);
    deallocate(file_data);

    screen_map = (char*)G2_GetBG2ScrPtr();
    fill_main = LUIGI_MAIN_FILL;
    MI_CpuFill16(screen_map, fill_main, LUIGI_SCREEN_BYTES);

    object_tiles = load_file(ASSET_D_2D_MG_LUIGI_NCG_BIN);
    file_data = load_file(ASSET_D_2D_MG_LUIGI_NCL_BIN);
    decompress_lz16(object_tiles, G2_GetOBJCharPtr());
    GX_LoadOBJPltt(file_data, 0, LUIGI_OBJ_PLTT_BYTES);

    G2S_SetBG2Priority(0);
    REG_DB_BG2CNT &= ~BGCNT_MOSAIC;
    G2S_SetBG2Offset(0, 0);
    G2S_SetBG2ControlText(
            GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x9000, GX_BG_CHARBASE_0x10000
    );

    {
        void* sub_file_data;
        sub_file_data = load_file(ASSET_D_2D_MG_BG_LUIGI2_NCG_BIN);
        decompress_lz16(sub_file_data, (void*)((u32)G2S_GetBG2CharPtr() + LUIGI_BG2_CHAR_OFFSET));
        deallocate(sub_file_data);

        sub_file_data = load_file(ASSET_D_2D_MG_BG_LUIGI2_NCL_BIN);
        GXS_LoadBGPltt(sub_file_data, LUIGI_SUB_PLTT_OFFSET, LUIGI_SUB_PLTT_BYTES);
        deallocate(sub_file_data);

        sub_file_data = load_file(ASSET_D_2D_MG_BG_LUIGI2_NSC_BIN);
        GXS_LoadBG2Scr(sub_file_data, 0, LUIGI_SCREEN_BYTES);
        deallocate(sub_file_data);

        g_sub_screen_layers |= DISPLAY_LAYER_BG3;
        G2S_SetBG3Priority(0);
        G2S_SetBG3ControlText(
                GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0xa000, GX_BG_CHARBASE_0x10000
        );

        sub_file_data = load_file(ASSET_D_2D_MG_BG_LUIGI2_BLACK_NSC_BIN);
        screen_map = (char*)G2S_GetBG3ScrPtr();
        fill_sub = LUIGI_SUB_FILL;
        MI_CpuFill16(screen_map, fill_sub, LUIGI_SCREEN_BYTES);
        deallocate(sub_file_data);
    }

    decompress_lz16(object_tiles, G2S_GetOBJCharPtr());
    GXS_LoadOBJPltt(file_data, 0, LUIGI_OBJ_PLTT_BYTES);
    deallocate(object_tiles);
    deallocate(file_data);

    m_clears = 0;
    reset_board();
    m_board = LUIGI_NO_BOARD;
    choose_board();

    m_state = STATE_SETUP;
    ov004_deallocate(arc);
    mg_set_top_screen_y_offset(LUIGI_TOP_SCREEN_Y_OFFSET);
    m_time = LUIGI_START_TIME;
    mg_show_banner(MG_BANNER_LEVEL, LUIGI_BANNER_X, LUIGI_BANNER_Y, 1, -1, MG_BANNER_STYLE_AUTO);
    s_mg_results_banner_x = LUIGI_BANNER_X;
    s_mg_results_banner_y = ~0x1b;
    m_hud_score = 0;
    return 1;
}

dScMgLuigi_c* d_sc_mg_luigi_c_class_init(void)
{
    return new dScMgLuigi_c;
}

luigi_state_handler s_luigi_state_table[4] = {
    &dScMgLuigi_c::state_setup,
    &dScMgLuigi_c::state_place,
    &dScMgLuigi_c::run_play,
    &dScMgLuigi_c::state_catch,
};
luigi_slot_handler s_luigi_slot_handlers[10] = {
    &dScMgLuigi_c::restart_picture,
    &dScMgLuigi_c::stop_picture,
    &dScMgLuigi_c::move_picture_drift_fixed,
    &dScMgLuigi_c::move_picture_drift_by_level,
    &dScMgLuigi_c::move_picture_drift_by_column,
    &dScMgLuigi_c::move_picture_drift_by_row,
    &dScMgLuigi_c::move_picture_drift_random,
    &dScMgLuigi_c::move_picture_sway,
    &dScMgLuigi_c::move_picture_bounce,
    &dScMgLuigi_c::tick_picture_flash,
};
luigi_slot_handler s_luigi_curtain_table[3] = {
    &dScMgLuigi_c::curtain_start,
    &dScMgLuigi_c::curtain_update,
    &dScMgLuigi_c::curtain_state_slow,
};
luigi_slot_handler s_luigi_curtain_state_table[3] = {
    &dScMgLuigi_c::curtain_state_bounce,
    &dScMgLuigi_c::curtain_state_hold,
    &dScMgLuigi_c::curtain_state_fast,
};
luigi_slot_handler s_luigi_iris_table[3] = {
    &dScMgLuigi_c::iris_hold,
    &dScMgLuigi_c::iris_grow,
    &dScMgLuigi_c::iris_stop,
};

BaseSpawnInfo<dScMgLuigi_c> g_profile_mg_luigi = {
    d_sc_mg_luigi_c_class_init,
    0x16e,
    0x16e,
};

u16 s_luigi_wanted_poster_tiles[4] = { 0x0308, 0x0300, 0x0318, 0x0310 };
