enum DScMgPanelCAssetId {
    ASSET_D_2D_MG_BG_PAZZLE_PANEL_DOWN_NSC_BIN = 0x0069,
    ASSET_D_2D_MG_BG_PAZZLE_PANEL_NCG_BIN = 0x006a,
    ASSET_D_2D_MG_BG_PAZZLE_PANEL_NCL_BIN = 0x006b,
    ASSET_D_2D_MG_BG_PAZZLE_PANEL_UP_NSC_BIN = 0x006c,
    ASSET_D_2D_MG_PAZZLE_PANEL_F_NCG_BIN = 0x00e2,
    ASSET_D_2D_MG_PAZZLE_PANEL_G_NCG_BIN = 0x00e3,
    ASSET_D_2D_MG_PAZZLE_PANEL_I_NCG_BIN = 0x00e4,
    ASSET_D_2D_MG_PAZZLE_PANEL_NCG_BIN = 0x00e5,
    ASSET_D_2D_MG_PAZZLE_PANEL_NCL_BIN = 0x00e6,
    ASSET_D_2D_MG_PAZZLE_PANEL_S_NCG_BIN = 0x00e7,
    ASSET_D_2D_YOSIFINX_BIKKURI_NSC_BIN = 0x01e5,
    ASSET_D_2D_YOSIFINX_NORMAL_NSC_BIN = 0x01e6
};

#define PANEL_ANSWER_BUTTON_X      0xe8
#define PANEL_ANSWER_BUTTON_Y      0x10
#define PANEL_ANSWER_BUTTON_HALF_W 15
#define PANEL_ANSWER_BUTTON_HALF_H 12
#define PANEL_CELL_HIT_HALF        0x10
#define PANEL_FLIP_DELAY_FRAMES    8
#define PANEL_RESULT_LONG_FRAMES   80
#define PANEL_RESULT_SHORT_FRAMES  64

#pragma defer_codegen off

#include "base_types.h"
#include "nitro/hw/io_registers.h"
#include "minigame/puzzle_panel.h"
#include "engine/math/course_random.h"
#include "game/actor/spawn_params.h"
#include "minigame/minigame_banner_ids.h"
#include "minigame/minigame_limits.h"

#define PANEL_NUM_PARTICLES   64
#define PANEL_NUM_CELLS       36
#define PANEL_PARTICLE_FRAME_TICKS 4
#define PANEL_PARTICLE_FRAMES 5
#define PANEL_PARTICLE_COLUMNS 7
#define PANEL_PARTICLE_COLUMN_W 5
#define PANEL_PARTICLE_ROW_Y  0xb0
#define PANEL_PARTICLE_ROW_Y_ABOVE 0x20
#define PANEL_SPAWN_DELAY_SIDES 3
#define PANEL_SPAWN_DELAY_FALL  2
#define PANEL_SCROLL_PHASE_FRAMES 60
#define PANEL_SHAKE_FRAMES    32
#define PANEL_BANNER_SETTLE_FRAMES 8
#define PANEL_BANNER_POP_FRAMES 4
#define PANEL_BANNER_SHOW_FRAMES 48
#define PANEL_CURSOR_X        0xf0
#define PANEL_CURSOR_Y        0x24
#define PANEL_HUD_ICON_DX     44
#define PANEL_INTRO_OFFSCREEN_X 0x40
#define PANEL_INTRO_HOLD_X    0x58
#define PANEL_INTRO_HOLD_FRAMES 0x80
#define PANEL_DELAY_32        32
#define PANEL_DELAY_48        48
#define PANEL_DELAY_64        64
#define PANEL_CHECK_DELAY_FRAMES 40
#define PANEL_MIN_WIDTH       4
#define PANEL_MAX_WIDTH       5
#define PANEL_NUM_PUZZLES     15
#define PANEL_NUM_PUZZLES_ALT 25
#define PANEL_NUM_FACE_SETS   8
#define PANEL_HISTORY_ROWS    5
#define PANEL_HISTORY_COLS    10
#define PANEL_FALL_END_Y      0xd0
#define PANEL_ANIM_FRAMES     64
#define PANEL_FAST_FLIP_TICKS 4
#define PANEL_FLIP_TICKS      8
#define PANEL_RESULT_PAUSE_FRAMES 16
#define PANEL_GOAL_LAST_FRAME 2
#define PANEL_GOAL_FRAME_TICKS 8
#define PANEL_FLIP_LOG_SIZE   32
#define PANEL_TOUCH_LOG_SIZE  16
#define PANEL_NONE            0xff
#define PANEL_FLIP_LARGE      3
#define PANEL_FLIP_SMALL      2
#define PANEL_FLIP_FRAMES     5
#define PANEL_FACE_FRAMES     3
#define PANEL_START_CREDITS   3
#define PANEL_MAX_LEVEL       9998
#define PANEL_RAND_MASK       0x7fff

#define PANEL_SCREEN_W        0x100
#define PANEL_SCREEN_H        0xc0
#define PANEL_TALLY_X         0xe0
#define PANEL_TALLY_Y         0x14
#define PANEL_BANNER_X        0x80
#define PANEL_BANNER_Y        0x40

#define PANEL_BG3_CHAR_OFFSET 0x4000
#define PANEL_BG_PLTT_OFFSET  0x1a0
#define PANEL_BG_PLTT_BYTES   0x60
#define PANEL_SCREEN_BYTES    0x800
#define PANEL_BG_FILL         0xf361
#define PANEL_FILL_BYTES      0x1000
#define PANEL_OBJ_PLTT_BYTES  0x100
#define PANEL_TOP_SCREEN_Y_OFFSET 0x20

#define SHAKE_IDLE     0
#define SHAKE_SHAKE    1
#define SHAKE_LOSE_TRY 2

#define BANNER_POP_UP 0
#define BANNER_SETTLE 1
#define BANNER_IDLE   2

#define INTRO_CARD_START     0
#define INTRO_CARD_SLIDE_IN  1
#define INTRO_CARD_HOLD      2
#define INTRO_CARD_SLIDE_OUT 3
#define INTRO_CARD_DONE      4

#define ANSWER_WAIT_BUTTON   0
#define ANSWER_RESET_BOARD   1
#define ANSWER_FIND_SOLUTION 2
#define ANSWER_FLIP_SOLUTION 3

#define PANEL_KIND_IDLE  0
#define PANEL_KIND_FLIP  1
#define PANEL_KIND_BLINK 2
#define PANEL_KIND_FALL  3

#define SCENE_INIT        0
#define SCENE_INTRO       1
#define SCENE_PLAY        2
#define SCENE_SHOW_MISSES 3
#define SCENE_REWIND      4
#define SCENE_SHOW_ANSWER 5
#define SCENE_RESULT      6
#define SCENE_GAME_OVER   7

#include "audio/sound_player.h"
#include "engine/render/sprite_attributes.h"
#include "nitro/gx/gx_background_control.h"
#include "nitro/gx/gx_2d.h"
#include "nitro/gx/gx_vram_load.h"
#include "nitro/mi/mi_memory_ops.h"
#include "engine/math/calc.h"
#include "game/player/player_controls.h"
#include "audio/sound_ids.h"
#include "menu/message/language_ids.h"

extern "C" {
void set_bg2_offset(int x, int y);
void set_sub_bg2_offset(int x, int y);
void set_sub_bg0_offset(int a, int b);
void free_gfx_slots_by_id(int arg);
struct Mat2x2;
void draw_oam_sprite(OamEntry* attr, int x, int y, Mat2x2* mtx);
void hud_render_sprite(OamEntry* attr, int x, int y, int palette, int priority);
void mg_submit_score(int score);
void mg_render_sub_sprite_mtx(OamEntry* a, int b, int c, Mat2x2* d);
void mg_render_sprite_both(OamEntry* attr, int x, int y, int palette, int priority);
void mg_set_shared_state(int state);
void mg_render_sub_sprite_pal_mtx(void* attr, int x, int y, int palette, int priority, Mat2x2* matrix);
void mg_draw_big_number(int x, int y, int num, int screen, int priority, int align, int digit_base);
}

typedef void (dScMgPanel_c::*panel_state_fn)();
typedef void (dScMgPanel_c::*panel_state_fn_i)(int);

dScMgPanel_c::~dScMgPanel_c()
{ }

void dScMgPanel_c::particle_draw_all()
{
    extern OamEntry* s_panel_particle_sprites[];
    int i;
    for (i = 0; i < PANEL_NUM_PARTICLES; i++) {
        if (m_particles[i].visible != 0) {
            mg_render_sprite_both(
                    s_panel_particle_sprites[m_particles[i].kind],
                    m_particles[i].x >> 12,
                    m_particles[i].y >> 12,
                    -1,
                    -1
            );
        }
    }
}

void dScMgPanel_c::particle_update_all()
{
    int i;
    for (i = 0; i < PANEL_NUM_PARTICLES; i++) {
        if (m_particles[i].active != 0) {
            if (m_particles[i].stuck == 0) {
                m_particles[i].x += m_particles[i].vx;
                m_particles[i].y += m_particles[i].vy;
                m_particles[i].vy -= FX32_CONST(0.1875);
                if (m_particles[i].vx > 0)
                    m_particles[i].vx += FX32_CONST(0.75);
                else
                    m_particles[i].vx -= FX32_CONST(0.75);
            }
            m_particles[i].tick += 1;
            if (m_particles[i].tick >= PANEL_PARTICLE_FRAME_TICKS) {
                m_particles[i].frame += 1;
                if (m_particles[i].frame >= PANEL_PARTICLE_FRAMES) {
                    m_particles[i].active = 0;
                    m_particles[i].visible = 0;
                }
            }
        }
    }
}

void dScMgPanel_c::particle_spawn(int x, int y, int mode)
{
    int i;
    for (i = 0; i < PANEL_NUM_PARTICLES; i++) {
        if (m_particles[i].active == 0) {
            m_particles[i].active = 1;
            m_particles[i].visible = 1;
            m_particles[i].tick = 0;
            m_particles[i].kind = 0;
            m_particles[i].frame = 0;
            m_particles[i].stuck = mode;
            m_particles[i].vx = 0;
            m_particles[i].vy = 0;
            m_particles[i].x = x;
            m_particles[i].y = y;
            if (mode != 0) {
                m_particles[i].drift = 0;
            } else {
                m_particles[i].drift
                        = ((((u32)random_int_internal(&g_minigame_rng.value) >> 16) & PANEL_RAND_MASK) << 1)
                        >> 15;
            }
            if (x >= FX32_CONST(128))
                m_particles[i].vx = -FX32_CONST(0.0625);
            else
                m_particles[i].vx = FX32_CONST(0.0625);
            return;
        }
    }
}

void dScMgPanel_c::particle_clear_all()
{
    int i;
    for (i = 0; i < PANEL_NUM_PARTICLES; i++) {
        m_particles[i].active = 0;
        m_particles[i].visible = 0;
    }
}

void dScMgPanel_c::scroll_update()
{
    int x;
    int y;
    u32 r;
    u32 random;

    if (m_scroll.phase == 0) {
        m_scroll.timer += 1;
        if (((m_scroll.timer >> 1) & 1) != 0)
            m_scroll.x = FX32_CONST(2);
        else
            m_scroll.x = -FX32_CONST(2);

        if (m_scroll.spawn_delay != 0) {
            m_scroll.spawn_delay -= 1;
        } else {
            r = ((u32)random_int_internal(&g_minigame_rng.value) >> 16) & PANEL_RAND_MASK;
            x = ((r * PANEL_PARTICLE_COLUMNS) >> 15) * PANEL_PARTICLE_COLUMN_W;
            r = ((u32)random_int_internal(&g_minigame_rng.value) >> 16) & PANEL_RAND_MASK;
            y = ((r << 4) >> 15) + PANEL_PARTICLE_ROW_Y;
            particle_spawn(x << 12, y << 12, 0);

            r = random_int_internal(&g_minigame_rng.value);
            random = random_int_internal(&g_minigame_rng.value);
            x = (((r >> 16 & PANEL_RAND_MASK) * PANEL_PARTICLE_COLUMNS) >> 15) * PANEL_PARTICLE_COLUMN_W;
            y = ((((random >> 16) & PANEL_RAND_MASK) << 4) >> 15) + PANEL_PARTICLE_ROW_Y;
            particle_spawn((PANEL_SCREEN_W - x) << 12, y << 12, 0);
            m_scroll.spawn_delay = PANEL_SPAWN_DELAY_SIDES;
        }

        if (m_scroll.timer >= PANEL_SCROLL_PHASE_FRAMES) {
            m_scroll.phase += 1;
            m_scroll.timer = 0;
            m_scroll.spawn_delay = 0;
            m_scroll.x = 0;
            m_scroll.vel = FX32_CONST(1.0);
        }
    } else if (m_scroll.y < FX32_CONST(512)) {
        m_scroll.y += m_scroll.vel;
        m_scroll.vel += FX32_CONST(0.125);
        if (m_scroll.y >= FX32_CONST(512))
            m_scroll.y = FX32_CONST(512);

        if (m_scroll.spawn_delay != 0) {
            m_scroll.spawn_delay -= 1;
        } else {
            y = m_scroll.y >> 12;
            if (y >= 0 && y <= PANEL_SCREEN_H)
                y = (PANEL_SCREEN_H - y) << 12;
            else if (y >= PANEL_SCREEN_W)
                y = (-PANEL_PARTICLE_ROW_Y_ABOVE - (y - PANEL_SCREEN_W)) << 12;

            x = (((((u32)random_int_internal(&g_minigame_rng.value) >> 16) & PANEL_RAND_MASK)
                  * PANEL_PARTICLE_COLUMNS)
                 >> 15)
                    * PANEL_PARTICLE_COLUMN_W;
            particle_spawn(x << 12, y, 1);
            x = (((((u32)random_int_internal(&g_minigame_rng.value) >> 16) & PANEL_RAND_MASK)
                  * PANEL_PARTICLE_COLUMNS)
                 >> 15)
                    * PANEL_PARTICLE_COLUMN_W;
            particle_spawn((PANEL_SCREEN_W - x) << 12, y, 1);
            m_scroll.spawn_delay = PANEL_SPAWN_DELAY_FALL;
        }
    }

    x = m_scroll.x >> 12;
    y = m_scroll.y >> 12;
    set_bg2_offset(x, y);
    if (y >= PANEL_SCREEN_W)
        y = PANEL_SCREEN_W;
    set_sub_bg2_offset(x, y);
}

void dScMgPanel_c::begin_scroll()
{
    m_scroll.on = 1;
    m_scroll.x = 0;
    m_scroll.y = 0;
    m_scroll.z = 0;
    m_scroll.vel = 0;
    m_scroll.timer = 0;
    m_scroll.spawn_delay = 0;
    m_scroll.phase = 0;
    Audio::play_bank2_2_d(NCS_SE_MGS_PNLYOSI2);
}

void dScMgPanel_c::scroll_stop()
{
    m_scroll.on = 0;
    set_bg2_offset(0, 0);
    set_sub_bg2_offset(0, 0);
}

void dScMgPanel_c::enable_overlay_layer()
{
    extern u8 g_sub_screen_layers[];
    if (m_shake[0].state != SHAKE_IDLE)
        return;
    m_shake[0].state = SHAKE_SHAKE;
    m_shake[0].timer = 0;
    g_sub_screen_layers[0] |= 1;
}

extern const int s_panel_shake_offsets[5] = { 2, -2, 2, -2, 2 };
u8 s_panel_flip_frame_sprites[12] = { 3, 4, 5, 1, 0, 0, 1, 2, 4, 3, 0, 0 };
extern const int s_panel_lose_shake_offsets[5] = { 1, -1, 1, -1, 1 };

void dScMgPanel_c::shake_state_lose_try(int index)
{
    extern u8 g_sub_screen_layers;
    m_shake[index].timer++;
    if (m_shake[index].timer >= PANEL_SHAKE_FRAMES) {
        m_shake[index].timer = 0;
        m_shake[index].state = SHAKE_IDLE;
        set_sub_bg0_offset(0, 0);
        g_sub_screen_layers &= ~DISPLAY_LAYER_BG0;
        sound_play_bank2_2_d(NCS_SE_MGM_HERU_HEART);
        m_credits--;
        return;
    }
    m_shake[index].offset = s_panel_lose_shake_offsets[m_shake[index].timer >> 3];
    if (m_shake[index].timer == 1 || m_shake[index].timer == PANEL_SHAKE_FRAMES / 2 + 1)
        Audio::play_bank2_2_d(NCS_SE_MGS_PNLYOSI);
    set_sub_bg0_offset(0, m_shake[index].offset);
}

extern "C" {
void set_sub_bg0_offset(int a, int b);
}
void dScMgPanel_c::shake_state_shake(int index)
{
    m_shake[index].timer++;
    if (m_shake[index].timer >= PANEL_SHAKE_FRAMES) {
        m_shake[index].timer = 0;
        m_shake[index].state = SHAKE_LOSE_TRY;
        return;
    }
    m_shake[index].offset = s_panel_shake_offsets[m_shake[index].timer >> 3];
    if (m_shake[index].timer == 1 || m_shake[index].timer == PANEL_SHAKE_FRAMES / 2 + 1)
        Audio::play_bank2_2_d(NCS_SE_MGS_PNLYOSI);
    set_sub_bg0_offset(0, m_shake[index].offset);
}

void dScMgPanel_c::shake_state_idle(int index)
{ }

void dScMgPanel_c::shake_update()
{
    extern panel_state_fn_i s_panel_shake_state_table[];
    if (m_shake[0].active == 0)
        return;
    int state = m_shake[0].state;
    (this->*s_panel_shake_state_table[state])(0);
}

void dScMgPanel_c::shake_start()
{
    m_shake[0].active = 1;
    m_shake[0].unused_word = 0;
    m_shake[0].offset = 0;
    m_shake[0].timer = 0;
    m_shake[0].state = SHAKE_IDLE;
}

void dScMgPanel_c::shake_stop()
{
    m_shake[0].active = 0;
}

void dScMgPanel_c::banner_draw()
{
    extern OamEntry* s_panel_banner_sprites[];
    if (m_banner.visible == 0)
        return;
    mg_render_sub_sprite_mtx(s_panel_banner_sprites[0], m_banner.x >> 12, m_banner.y >> 12, 0);
}

void dScMgPanel_c::banner_state_idle()
{ }

void dScMgPanel_c::banner_state_settle()
{
    m_banner.hold++;
    if (m_banner.hold < PANEL_BANNER_SETTLE_FRAMES)
        return;
    m_banner.hold = 0;
    m_banner.y += FX32_CONST(4);
    m_banner.state = BANNER_IDLE;
}

void dScMgPanel_c::banner_state_pop_up()
{
    m_banner.hold++;
    if (m_banner.hold < PANEL_BANNER_POP_FRAMES)
        return;
    m_banner.hold = 0;
    m_banner.y -= FX32_CONST(4);
    m_banner.state = BANNER_SETTLE;
}

void dScMgPanel_c::banner_update()
{
    extern panel_state_fn s_panel_banner_state_table[];
    if (m_banner.active == 0)
        return;
    m_banner.timer--;
    if ((s16)m_banner.timer <= 0) {
        m_banner.timer = 0;
        m_banner.active = 0;
        m_banner.visible = 0;
        return;
    }
    (this->*s_panel_banner_state_table[m_banner.state])();
}

void dScMgPanel_c::banner_show(int i)
{
    m_banner.active = 1;
    m_banner.visible = 1;
    m_banner.x = m_x[i];
    m_banner.y = m_y[i] + FX32_CONST(8);
    m_banner.timer = PANEL_BANNER_SHOW_FRAMES;
    m_banner.hold = 0;
    m_banner.state = BANNER_POP_UP;
}

void dScMgPanel_c::draw_cursor()
{
    extern OamEntry* s_panel_cursor_sprites[];
    if (m_credits_on == 0)
        return;
    hud_render_sprite(s_panel_cursor_sprites[m_credits], PANEL_CURSOR_X, PANEL_CURSOR_Y, -1, -1);
}

void dScMgPanel_c::draw_hud()
{
    extern OamEntry* s_panel_hud_sprites[];
    extern OamEntry* s_panel_flip_countdown_sprites[];
    if (m_slide_flag == 0)
        return;
    if (m_slide_step != INTRO_CARD_DONE) {
        int a = m_slide >> 12;
        int b = m_slide_y >> 12;
        int index;
        mg_draw_big_number(a, b, m_flip_count, -1, -1, 0, 0);
        index = 1;
        if (m_flip_count >= PANEL_FLIP_SMALL)
            index = 0;
        mg_render_sprite_both(s_panel_hud_sprites[index], a + PANEL_HUD_ICON_DX, b, -1, -1);
    } else {
        int x = m_slide_left;
        hud_render_sprite(s_panel_flip_countdown_sprites[x], m_slide >> 12, m_slide_y >> 12, -1, -1);
    }
}

void dScMgPanel_c::reload_slide_delay()
{
    m_slide_left = m_flip_count;
}

void dScMgPanel_c::tick_slide_delay()
{
    if (m_slide_left)
        m_slide_left -= 1;
}

void dScMgPanel_c::clear_slide_flag()
{
    m_slide_flag = 0;
}

void dScMgPanel_c::set_slide_flag()
{
    m_slide_flag = 1;
}

void dScMgPanel_c::intro_card_state_done()
{ }

void dScMgPanel_c::intro_card_state_slide_out()
{
    m_slide += m_slide_vel;
    m_slide_vel -= FX32_CONST(0.25);
    if ((m_slide >> 12) > -PANEL_INTRO_OFFSCREEN_X)
        return;
    m_intro++;
    m_slide_step = INTRO_CARD_DONE;
    m_slide = FX32_CONST(16);
    m_slide_y = FX32_CONST(36);
    free_gfx_slots_by_id(MG_BANNER_NONE);
    if (m_prompt_blink_count == 0) {
        m_prompt_enabled = 1;
        m_prompt_blink_count = 1;
        m_prompt_blink_timer = 0;
    }
    m_credits_on = 1;
    m_slide_left = m_flip_count;
    m_hold = 0;
    show_all_panels();
    Audio::play_bank2_2_d(NCS_SE_MGS_PNLBACK);
}

void dScMgPanel_c::intro_card_state_hold()
{
    if (m_hold != 0) {
        m_hold--;
        if ((s16)m_hold < 0)
            m_hold = 0;
    } else {
        m_slide_vel = -FX32_CONST(3);
        m_slide_step = INTRO_CARD_SLIDE_OUT;
    }
}

void dScMgPanel_c::intro_card_state_slide_in()
{
    m_slide += m_slide_vel;
    m_slide_vel -= FX32_CONST(0.25);
    if (m_slide >> 12 > PANEL_INTRO_HOLD_X)
        return;
    m_slide = FX32_CONST(88);
    m_slide_step = INTRO_CARD_HOLD;
    m_hold = PANEL_INTRO_HOLD_FRAMES;
}

void dScMgPanel_c::intro_card_state_start()
{
    m_slide = FX32_CONST(272);
    m_slide_y = FX32_CONST(96);
    m_slide_vel = -FX32_CONST(3);
    m_slide_flag = 1;
    m_slide_step = INTRO_CARD_SLIDE_IN;
}

void dScMgPanel_c::intro_card_update()
{
    extern panel_state_fn s_panel_intro_card_state_table[];
    if (!m_slide_on)
        return;
    (this->*s_panel_intro_card_state_table[m_slide_step])();
}

void dScMgPanel_c::intro_card_start()
{
    m_slide_on = 1;
    m_slide_step = INTRO_CARD_START;
    m_slide_left = 0;
}

void dScMgPanel_c::start_solve_check()
{
    if (m_busy != 0)
        return;
    if (m_state == SCENE_RESULT)
        return;
    if (m_moves_used < m_flip_count)
        return;

    sound_play_bank2_2_d(NCS_SE_SYS_BUZZER);
    enable_overlay_layer();

    if (m_credits > 1) {
        m_state = SCENE_SHOW_MISSES;
        count_matches();
    } else {
        m_solved = 0;
        count_matches();
        m_state = SCENE_RESULT;
        m_result_timer = PANEL_RESULT_LONG_FRAMES;
    }
}

void dScMgPanel_c::answer_state_flip_solution()
{
    int index;
    int w;
    int column;
    int row;
    int half_h;
    int half_w;
    int y;
    int x;

    if (m_delay != 0) {
        m_delay--;
        if ((s16)m_delay < 0)
            m_delay = 0;
        return;
    }

    if (m_replay_step >= m_flip_count) {
        m_result_timer = PANEL_RESULT_LONG_FRAMES;
        m_state = SCENE_RESULT;
        m_solved = 0;
        return;
    }

    index = m_flip_at[m_replay_step];
    w = m_width;
    half_h = PANEL_FLIP_LARGE;
    half_w = half_h;

    column = index % w;
    row = index / w;

    if (column == 0 || column == w - 1)
        half_w = PANEL_FLIP_SMALL;
    if (row == 0 || row == w - 1)
        half_h = PANEL_FLIP_SMALL;

    if (--column < 0)
        column = 0;
    if (--row < 0)
        row = 0;

    for (y = 0; y < half_h; y++) {
        for (x = 0; x < half_w; x++) {
            int cell = m_width * (row + y) + (column + x);

            m_kind[cell] = PANEL_KIND_FLIP;
            m_face[cell] ^= 1;
            m_flip_delay[cell] = PANEL_FLIP_DELAY_FRAMES;
        }
    }

    banner_show(index);
    m_flip_delay[index] = 0;
    m_delay = PANEL_DELAY_48;
    m_replay_step++;
}

void dScMgPanel_c::answer_state_find_solution()
{
    extern u8* s_panel_puzzles[];
    extern u8* s_panel_puzzles_alt[];
    int found;
    int i;
    int j;
    int li;
    int arr[PANEL_NUM_CELLS];
    int idx;
    int half_w;
    int half_h;
    int column;
    int row;
    int y;
    int x;

    if (m_delay != 0) {
        m_delay--;
        if ((s16)m_delay < 0) {
            m_delay = 0;
        }
        return;
    }

    found = 0;
    for (i = 0; i < m_count; i++) {
        if (m_kind[i] != PANEL_KIND_IDLE) {
            found++;
            break;
        }
    }
    if (found) {
        return;
    }

    for (i = 0; i < PANEL_NUM_CELLS; i++) {
        arr[i] = 0;
    }

    for (j = 0; j < m_count; j++) {
        idx = m_face_set;
        if (is_alt_variant() != 0) {
            arr[j] = s_panel_puzzles_alt[idx][j];
        } else {
            arr[j] = s_panel_puzzles[idx][j];
        }
    }

    for (li = 0; li < m_flip_count; li++) {
        idx = m_flip_at[li];
        half_w = PANEL_FLIP_LARGE;
        half_h = PANEL_FLIP_LARGE;
        column = idx % m_width;
        row = idx / m_width;
        if (column == 0 || column == m_width - 1) {
            half_w = PANEL_FLIP_SMALL;
        }
        if (row == 0 || row == m_width - 1) {
            half_h = PANEL_FLIP_SMALL;
        }
        if (--column < 0) {
            column = 0;
        }
        if (--row < 0) {
            row = 0;
        }
        for (y = 0; y < half_h; y++) {
            for (x = 0; x < half_w; x++) {
                arr[m_width * (row + y) + (column + x)] ^= 1;
            }
        }
    }

    for (j = 0; j < m_count; j++) {
        if (m_face[j] != arr[j]) {
            m_kind[j] = PANEL_KIND_FLIP;
            m_face[j] ^= 1;
            m_fast_flip[j] = 1;
        }
    }

    m_delay = PANEL_DELAY_64;
    m_input_state = ANSWER_FLIP_SOLUTION;
    m_replay_step = 0;
}

void dScMgPanel_c::answer_state_reset_board()
{
    if (m_delay != 0) {
        m_delay--;
        if ((s16)m_delay < 0) {
            m_delay = 0;
        }
        return;
    } else {
        int k;
        for (k = 0; k < m_count; k++) {
            m_kind[k] = PANEL_KIND_FLIP;
            m_face[k] ^= 1;
            m_fast_flip[k] = 1;
        }
        m_input_state = ANSWER_FIND_SOLUTION;
        m_delay = PANEL_DELAY_32;
    }
}

void dScMgPanel_c::answer_state_wait_button()
{
    u8 idx;
    s32 b;
    s32 dx;
    s32 dy;

    if (m_busy != 0) {
        return;
    }
    idx = g_active_player_slot;
    b = 0;
    if (g_touch_info[idx].held != 0) {
        b = (g_touch_info[idx].edge != 0);
    }
    if (b == 0) {
        return;
    }
    dx = g_touch_info[idx].x - PANEL_ANSWER_BUTTON_X;
    dy = g_touch_info[idx].y - PANEL_ANSWER_BUTTON_Y;
    if (dx < -PANEL_ANSWER_BUTTON_HALF_W) {
        return;
    }
    if (dx > PANEL_ANSWER_BUTTON_HALF_W) {
        return;
    }
    if (dy < -PANEL_ANSWER_BUTTON_HALF_H) {
        return;
    }
    if (dy > PANEL_ANSWER_BUTTON_HALF_H) {
        return;
    }
    m_input_state = ANSWER_RESET_BOARD;
    m_state = SCENE_SHOW_ANSWER;
    m_delay = PANEL_DELAY_32;
}

void dScMgPanel_c ::answer_update()
{
    extern panel_state_fn s_panel_answer_state_table[];
    if (is_alt_variant() != 0)
        return;
    (this->*s_panel_answer_state_table[m_input_state])();
    banner_update();
}

void dScMgPanel_c::update_moves()
{
    if (m_delay != 0) {
        m_delay--;
        if ((s16)m_delay < 0)
            m_delay = 0;
        return;
    }

    {
        int found = 0;
        int i;
        int n = m_count;
        for (i = 0; i < n; i++) {
            if (m_kind[i] != PANEL_KIND_IDLE) {
                found++;
                break;
            }
        }
        if (found)
            return;
    }

    if (m_touch_count == PANEL_NONE) {
        m_touch_count = 0;
        m_state = SCENE_PLAY;
        set_slide_flag();
        reload_slide_delay();
        return;
    }

    m_touch_count--;

    if (m_touch_count == PANEL_NONE) {
        m_touch_count = 0;
        m_state = SCENE_PLAY;
        m_moves_used = 0;
        set_slide_flag();
        reload_slide_delay();
        return;
    }

    {
        u8 slot = m_touch_count;
        int half_h = PANEL_FLIP_LARGE;
        int index = m_touch_log[slot];
        int w = m_width;
        int half_w = PANEL_FLIP_LARGE;
        int column = index % w;
        int row = index / w;
        int x, y;

        if (column == 0 || column == w - 1)
            half_w = PANEL_FLIP_SMALL;
        if (row == 0 || row == w - 1)
            half_h = PANEL_FLIP_SMALL;
        if (--column < 0)
            column = 0;
        if (--row < 0)
            row = 0;

        for (y = 0; y < half_h; y++) {
            for (x = 0; x < half_w; x++) {
                int cell = m_width * (row + y) + (column + x);
                m_kind[cell] = PANEL_KIND_FLIP;
                m_face[cell] ^= 1;
                m_flip_delay[cell] = PANEL_FLIP_DELAY_FRAMES;
                m_fast_flip[cell] = 1;
            }
        }
        m_flip_delay[index] = 0;
        Audio::play_bank2_2_d(NCS_SE_MGS_PNLBACK);
    }
}

void dScMgPanel_c::draw_panels()
{
    extern OamEntry* s_panel_sprites[];
    int x;
    int y;
    int sprite_priority;
    int kind;
    int face_test;
    int sprite_index;
    int panel;

    for (panel = 0; panel < m_count; panel++) {
        if (m_visible[panel] != 0) {
            sprite_priority = 0;

            if (m_state == SCENE_RESULT) {
                sprite_priority = 1;
            }

            kind = m_kind[panel];
            face_test = m_face[panel];
            x = m_x[panel] >> 12;
            y = m_y[panel] >> 12;

            sprite_index = face_test * PANEL_FACE_FRAMES;
            if (kind == 1) {
                int flip_frame = m_flip_frame[panel];
                sprite_index = s_panel_flip_frame_sprites[face_test * PANEL_FLIP_FRAMES + flip_frame];
            }

            mg_render_sub_sprite_pal_mtx(s_panel_sprites[sprite_index], x, y, -1, sprite_priority, 0);

            if (m_state == SCENE_INTRO) {
                int goal_face = m_goal[panel];
                int goal_frame = m_goal_frame;
                draw_oam_sprite(s_panel_sprites[goal_face * PANEL_FACE_FRAMES + goal_frame], x, y, 0);
            } else {
                int goal_face = m_goal[panel];
                draw_oam_sprite(s_panel_sprites[goal_face * PANEL_FACE_FRAMES], x, y, 0);
            }
        }
    }
}

void dScMgPanel_c::count_matches()
{
    int i;

    for (i = 0; i < m_count; i++) {
        if (m_face[i] != m_goal[i]) {
            m_kind[i] = PANEL_KIND_BLINK;
            m_anim_timer[i] = 0;
        }
    }
}

void dScMgPanel_c::count_flipping()
{
    int cnt;
    int i;
    cnt = 0;
    if (m_busy != 0)
        return;

    for (i = 0; i < m_count; i++) {
        if (m_face[i] != m_goal[i]) {
            cnt++;
            break;
        }
    }
    if (cnt != 0)
        return;

    m_state = SCENE_RESULT;
    m_solved = 1;
    m_result_timer = PANEL_RESULT_SHORT_FRAMES;
}

void dScMgPanel_c::check_solved()
{
    int found;
    int i;
    if (m_busy == 0)
        return;
    if (m_check_delay == 0)
        return;
    m_check_delay--;
    if (m_check_delay != 0)
        return;
    found = 0;
    for (i = 0; i < m_count; i++) {
        if (m_face[i] != m_goal[i]) {
            found++;
            break;
        }
    }
    if (found != 0)
        return;
    Audio::play_bank2_2_d(NCS_SE_MGS_SITAHIT);
}

void dScMgPanel_c::update_touch()
{
    u8 player_slot;
    int n;
    int i;
    int touch_x, touch_y;

    if (m_busy != 0)
        return;

    player_slot = g_active_player_slot;
    n = 0;
    if (g_touch_info[player_slot].held != 0)
        n = g_touch_info[player_slot].edge != 0;
    if (n == 0)
        return;

    i = 0;
    n = m_count;
    if (n <= 0)
        return;

    {
        TouchSample* touch = &g_touch_info[player_slot];
        touch_x = touch->x;
        touch_y = touch->y;
    }

    do {
        int dx = touch_x - (m_x[i] >> 12);
        int dy = touch_y - (m_y[i] >> 12);
        if (dx >= -PANEL_CELL_HIT_HALF && dx <= PANEL_CELL_HIT_HALF && dy >= -PANEL_CELL_HIT_HALF
            && dy <= PANEL_CELL_HIT_HALF) {
            int flip_width = PANEL_FLIP_LARGE;
            int flip_height = PANEL_FLIP_LARGE;
            int grid_width, column, row;

            m_touch_log[m_touch_count] = i;
            m_touch_count++;
            grid_width = m_width;
            column = i % grid_width;
            row = i / grid_width;

            if (column == 0 || column == grid_width - 1)
                flip_width = PANEL_FLIP_SMALL;
            if (row == 0 || row == grid_width - 1)
                flip_height = PANEL_FLIP_SMALL;

            if (--column < 0)
                column = 0;
            if (--row < 0)
                row = 0;

            {
                int y;
                for (y = 0; y < flip_height; y++) {
                    int x;
                    for (x = 0; x < flip_width; x++) {
                        int index = m_width * (row + y) + (column + x);
                        m_kind[index] = PANEL_KIND_FLIP;
                        m_face[index] ^= 1;
                        m_flip_delay[index] = PANEL_FLIP_DELAY_FRAMES;
                    }
                }
            }

            m_flip_delay[i] = 0;
            m_check_delay = PANEL_CHECK_DELAY_FRAMES;
            m_moves_used++;
            Audio::play_bank2_2_d(NCS_SE_MGS_PNLTURN);
            tick_slide_delay();
            return;
        }
    } while (++i < n);
}

void dScMgPanel_c::show_all_panels()
{
    int i;
    for (i = 0; i < m_count; i++) {
        m_visible[i] = 1;
    }
}

void dScMgPanel_c::flip_at(int index)
{
    int w = m_width;
    int half_w = PANEL_FLIP_LARGE;
    int half_h = PANEL_FLIP_LARGE;
    int column = index % w;
    int row = index / w;
    if (column == 0 || column == w - 1)
        half_w = PANEL_FLIP_SMALL;
    if (row == 0 || row == w - 1)
        half_h = PANEL_FLIP_SMALL;
    column = column - 1;
    if (column < 0)
        column = 0;
    row = row - 1;
    if (row < 0)
        row = 0;
    int y, x;
    for (y = 0; y < half_h; y++) {
        for (x = 0; x < half_w; x++) {
            m_face[m_width * (row + y) + (column + x)] ^= 1;
        }
    }
}

void dScMgPanel_c::deal_puzzle()
{
    extern u16* s_panel_puzzle_x_per_mode[];
    extern u16* s_panel_puzzle_y_per_mode[];
    extern u8* s_panel_puzzles_alt[];
    extern u8* s_panel_puzzles[];
    int i;
    int v;
    int cnt2;
    int j;
    int cnt1;
    u8** pd;
    u8** pe;
    int mismatch, dup, a, b, k;
    do {
        m_flip_count = 0;
        for (i = 0; i < (cnt1 = m_count); i++) {
            int m = m_width - PANEL_MIN_WIDTH;
            int idx4 = m_face_set;
            m_x[i] = s_panel_puzzle_x_per_mode[m][i] << 12;
            m_y[i] = s_panel_puzzle_y_per_mode[m][i] << 12;
            pe = s_panel_puzzles;
            pd = s_panel_puzzles_alt;
            if (is_alt_variant()) {
                m_face[i] = pd[idx4][i];
                m_goal[i] = pd[idx4][i];
            } else {
                m_face[i] = pe[idx4][i];
                m_goal[i] = pe[idx4][i];
            }
        }
        cnt2 = m_flips;
        for (j = 0; j < cnt2; j++) {
            u32 rnd = random_int_internal(&g_minigame_rng.value);
            u32 s = (rnd >> 16) & PANEL_RAND_MASK;
            v = (cnt1 * s) >> 15;
            flip_at(v);
            m_flip_at[m_flip_count] = v;
            m_flip_count++;
        }
        mismatch = 0;
        for (k = 0; k < m_count; k++) {
            if (m_face[k] != m_goal[k]) {
                mismatch++;
                break;
            }
        }
        dup = 0;
        for (a = 0; a < cnt2; a++) {
            for (b = a + 1; b < cnt2; b++) {
                if (m_flip_at[a] == m_flip_at[b]) {
                    dup++;
                    break;
                }
            }
        }
        if (dup != 0)
            mismatch = 0;
    } while (has_duplicate_rows() == 0 || mismatch == 0);
}

#define PANEL_RAND ((((u32)random_int_internal(&g_minigame_rng.value)) >> 16) & 0x7fff)

void dScMgPanel_c::scramble_panels()
{
    extern u8 s_panel_scramble_flip_enabled[];
    extern u8 s_panel_scramble_flips[];
    extern u8 s_panel_scramble_widths[];
    extern u8 s_panel_scramble_flip_enabled_alt[];
    extern u8 s_panel_scramble_flips_alt[];
    extern u8 s_panel_puzzle_sizes[];
    int t = m_level;
    if (is_alt_variant() != 0) {
        int nv;
        if (t >= PANEL_NUM_PUZZLES) {
            t = (PANEL_RAND * PANEL_NUM_PUZZLES) >> 15;
            if (t == m_last_puzzle) {
                t += ((PANEL_RAND * (PANEL_NUM_PUZZLES - 1)) >> 15) + 1;
                if (t >= PANEL_NUM_PUZZLES)
                    t -= PANEL_NUM_PUZZLES;
            }
        }
        if (s_panel_scramble_flip_enabled[t] != 0 || m_dealt == 0) {
            if (m_dealt == 0)
                m_dealt += 1;
            nv = (PANEL_RAND * PANEL_NUM_FACE_SETS) >> 15;
            if (nv == m_face_set) {
                nv = (nv + (((PANEL_RAND * (PANEL_NUM_FACE_SETS - 1)) >> 15) + 1))
                        & (PANEL_NUM_FACE_SETS - 1);
            }
            m_face_set = nv;
        }
        m_width = s_panel_scramble_widths[t];
        m_count = m_width * m_width;
        m_flips = s_panel_scramble_flips[t];
        m_last_puzzle = t;
    } else {
        int nv;
        while (t >= PANEL_NUM_PUZZLES_ALT)
            t -= PANEL_NUM_PUZZLES_ALT;
        if (s_panel_scramble_flip_enabled_alt[t] != 0 || m_dealt == 0) {
            if (m_dealt == 0)
                m_dealt += 1;
            nv = (PANEL_RAND * 4) >> 15;
            if (s_panel_puzzle_sizes[t] == PANEL_MAX_WIDTH) {
                nv = ((PANEL_RAND * PANEL_MAX_WIDTH) >> 15) + PANEL_MIN_WIDTH;
            }
            if (nv == m_face_set) {
                if (s_panel_puzzle_sizes[t] == PANEL_MIN_WIDTH) {
                    nv = (nv + (((PANEL_RAND * 3) >> 15) + 1)) & 3;
                } else {
                    nv = nv + (((PANEL_RAND * 4) >> 15) + 1);
                    if (nv >= PANEL_MAX_WIDTH + PANEL_MIN_WIDTH)
                        nv -= PANEL_MAX_WIDTH;
                }
            }
            m_face_set = nv;
        }
        m_width = s_panel_puzzle_sizes[t];
        m_count = m_width * m_width;
        m_flips = s_panel_scramble_flips_alt[t];
    }
}
#undef PANEL_RAND

int dScMgPanel_c::has_duplicate_rows()
{
    int i, bad, j;

    for (i = 0; i < PANEL_HISTORY_ROWS; i++) {
        bad = 0;
        for (j = 0; j < PANEL_HISTORY_COLS; j++) {
            if (m_flip_at[j] != m_past_flips[i][j]) {
                bad = 1;
                break;
            }
        }
        if (bad == 0)
            return 0;
    }
    {
        int r, k;
        for (r = 0; r < PANEL_HISTORY_ROWS - 1; r++) {
            for (k = 0; k < PANEL_HISTORY_COLS; k++) {
                m_past_flips[r + 1][k] = m_past_flips[r][k];
            }
        }
    }
    for (i = 0; i < PANEL_HISTORY_COLS; i++) {
        m_past_flips[0][i] = m_flip_at[i];
    }
    return 1;
}

void dScMgPanel_c::clear_grid()
{
    int i, j;
    for (i = 0; i < PANEL_HISTORY_ROWS; i++) {
        for (j = 0; j < PANEL_HISTORY_COLS; j++) {
            m_past_flips[i][j] = PANEL_NONE;
        }
    }
}

void dScMgPanel_c::reset_round()
{
    int i;
    for (i = 0; i < PANEL_NUM_CELLS; i++) {
        m_x[i] = 0;
        m_y[i] = 0;
        m_flip_frame[i] = 0;
        m_anim_timer[i] = 0;
        m_flip_delay[i] = 0;
        m_face[i] = 0;
        m_kind[i] = PANEL_KIND_IDLE;
        m_goal[i] = 0;
        m_visible[i] = 0;
        m_fast_flip[i] = 0;
    }
    m_state = SCENE_INIT;
    m_busy = 0;
    m_result_timer = 0;
    m_unused_delay = 0;
    m_flip_count = 0;
    m_moves_used = 0;
    m_credits = 0;
    for (i = 0; i < PANEL_FLIP_LOG_SIZE; i++) {
        m_flip_at[i] = PANEL_NONE;
    }
    for (i = 0; i < PANEL_TOUCH_LOG_SIZE; i++) {
        m_touch_log[i] = 0;
    }
    m_touch_count = 0;
    m_input_state = ANSWER_WAIT_BUTTON;
    m_slide = 0;
    m_slide_y = 0;
    m_slide_vel = 0;
    m_unused_slide_word = 0;
    m_hold = 0;
    m_slide_step = INTRO_CARD_START;
    m_slide_flag = 0;
    m_slide_on = 0;
    m_banner.x = 0;
    m_banner.y = 0;
    m_banner.timer = 0;
    m_banner.active = 0;
    m_banner.visible = 0;
    m_banner.state = BANNER_POP_UP;
    m_solved = 0;
    m_scroll_frames = 0;
    shake_stop();
    scroll_stop();
    particle_clear_all();
}

void dScMgPanel_c::panel_start_all()
{
    int i;
    for (i = 0; i < m_width; i++) {
        m_kind[i] = PANEL_KIND_FALL;
    }
}

void dScMgPanel_c::panel_state_fall(int index)
{
    int old = m_y[index];
    m_y[index] = old + FX32_CONST(16);
    if ((m_y[index] >> 12) >= PANEL_FALL_END_Y) {
        m_kind[index] = PANEL_KIND_IDLE;
        m_visible[index] = 0;
    }

    {
        u8* flag = &m_fast_flip[index];
        if (*flag != 0)
            return;
        {
            int column = index;
            int row = 0;
            int div = m_width;
            if (index >= div) {
                do {
                    column -= div;
                    row++;
                } while (column >= div);
            }
            if (row == div - 1) {
                *flag = 1;
                return;
            }
            {
                int nxt = (row + 1) * div + column;
                if (((m_y[nxt] - m_y[index]) >> 12) > 0)
                    return;
                *flag = 1;
                m_kind[nxt] = PANEL_KIND_FALL;
            }
        }
    }
}

void dScMgPanel_c::panel_state_blink(int idx)
{
    m_anim_timer[idx]++;
    if ((m_anim_timer[idx] >> 3) & 1) {
        m_visible[idx] = 1;
    } else {
        m_visible[idx] = 0;
    }
    if (m_anim_timer[idx] < PANEL_ANIM_FRAMES)
        return;
    m_anim_timer[idx] = 0;
    m_kind[idx] = PANEL_KIND_IDLE;
    m_visible[idx] = 1;
}

void dScMgPanel_c::panel_state_flip(int index)
{
    m_busy++;
    if (m_flip_delay[index] != 0) {
        m_flip_delay[index]--;
        if ((s16)m_flip_delay[index] < 0) {
            m_flip_delay[index] = 0;
        }
    } else {
        m_anim_timer[index]++;
        u32 limit = m_fast_flip[index] != 0 ? PANEL_FAST_FLIP_TICKS : PANEL_FLIP_TICKS;
        if (m_anim_timer[index] < limit) {
            return;
        }
        m_anim_timer[index] = 0;
        m_flip_frame[index]++;
        if (m_flip_frame[index] >= PANEL_FLIP_FRAMES) {
            m_flip_frame[index] = 0;
            m_kind[index] = PANEL_KIND_IDLE;
        }
    }
}

void dScMgPanel_c::panel_state_idle(int index)
{
    m_fast_flip[index] = 0;
}

void dScMgPanel_c::scene_state_game_over()
{
    extern panel_state_fn_i s_panel_panel_state_table[];
    int i;
    for (i = 0; i < m_count; i++) {
        (this->*s_panel_panel_state_table[m_kind[i]])(i);
    }
    if (m_result_timer == 0)
        return;
    m_result_timer--;
    if ((s16)m_result_timer > 0)
        return;
    m_result_timer = 0;
    mg_set_shared_state(MG_STATE_GAME_OVER);
    m_prompt_enabled = 0;
    m_credits_on = 0;
    clear_slide_flag();
}

void dScMgPanel_c::scene_state_result()
{
    extern panel_state_fn_i s_panel_panel_state_table[];
    int found;
    int i;

    intro_card_update();
    found = 0;
    for (i = 0; i < m_count; i++) {
        (this->*s_panel_panel_state_table[m_kind[i]])(i);
        if (m_kind[i] != PANEL_KIND_IDLE)
            found++;
    }
    if (found != 0)
        return;

    if (m_result_timer != 0) {
        m_result_timer--;
        if (m_solved == 0) {
            int hit;
            u8 index;
            hit = 0;
            index = g_active_player_slot;
            if (g_touch_info[index].held != 0) {
                if (g_touch_info[index].edge != 0)
                    hit = 1;
            }
            if (hit)
                m_result_timer = 0;
        }
        if ((s16)m_result_timer > 0)
            return;
        m_result_timer = 0;
        if (m_solved != 0) {
            dScMgBase_c* g;
            begin_scroll();
            mg_set_shared_state(MG_STATE_ROUND_CLEAR);
            clear_slide_flag();
            m_credits_on = 0;
            m_prompt_enabled = 0;
            g = g_mg_scene;
            if (g != 0) {
                if (g->m_hud_score < MG_COUNTER_MAX)
                    g->m_hud_score++;
                if (g->m_hud_score > g->m_best_hud_score)
                    g->m_best_hud_score = g->m_hud_score;
            }
            mg_submit_score(g_mg_scene != 0 ? g_mg_scene->m_hud_score : 0);
            return;
        }
        m_result_timer = PANEL_RESULT_PAUSE_FRAMES;
        m_state = SCENE_GAME_OVER;
        panel_start_all();
        return;
    }
    scroll_update();
    m_scroll_frames++;
}

void dScMgPanel_c::scene_state_show_answer()
{
    extern panel_state_fn_i s_panel_panel_state_table[];
    int i;
    intro_card_update();
    answer_update();
    for (i = 0; i < m_count; i++) {
        (this->*s_panel_panel_state_table[m_kind[i]])(i);
    }
}

void dScMgPanel_c::scene_state_rewind()
{
    extern panel_state_fn_i s_panel_panel_state_table[];
    int i;
    intro_card_update();
    m_busy = 1;
    update_moves();
    for (i = 0; i < m_count; i++) {
        (this->*s_panel_panel_state_table[m_kind[i]])(i);
    }
}

void dScMgPanel_c::scene_state_show_misses()
{
    extern panel_state_fn_i s_panel_panel_state_table[];
    u8 index;
    int found;
    int i;
    intro_card_update();
    found = 0;
    m_busy = 1;
    for (i = 0; i < m_count; i++) {
        index = m_kind[i];
        (this->*s_panel_panel_state_table[index])(i);
        if (index != 0)
            found++;
    }
    if (found == 0) {
        m_state = SCENE_REWIND;
        m_clear = 1;
        m_delay = PANEL_DELAY_64;
    }
}

void dScMgPanel_c::scene_state_play()
{
    extern panel_state_fn_i s_panel_panel_state_table[];
    int i;
    update_touch();
    intro_card_update();
    m_busy = 0;
    for (i = 0; i < m_count; i++) {
        (this->*s_panel_panel_state_table[m_kind[i]])(i);
    }
    check_solved();
    count_flipping();
    start_solve_check();
}

void dScMgPanel_c::scene_state_intro()
{
    if (m_intro == 0) {
        intro_card_update();
        m_goal_timer = 0;
        m_goal_frame = PANEL_GOAL_LAST_FRAME;
        return;
    }
    m_goal_timer += 1;
    if (m_goal_timer >= PANEL_GOAL_FRAME_TICKS) {
        m_goal_timer = 0;
        m_goal_frame -= 1;
    }
    if (m_goal_frame == 0)
        m_state = SCENE_PLAY;
}

void dScMgPanel_c::scene_state_init()
{
    intro_card_start();
    m_state = SCENE_INTRO;
    m_intro = 0;
}

extern "C" {
extern void deallocate(void*);
extern int get_owner_language(void);
extern void* load_file(int handle);
extern void decompress_lz16(void* src, void* dst);
extern void free_gfx_slots_by_id(int arg);
extern void set_sub_bg0_offset(int, int);

extern void GX_LoadBG3Scr(void*, u32, u32);
extern void mg_submit_score(int);
extern void mg_set_top_screen_y_offset(int);
extern void mg_show_banner(int, int, int, int, int, s16);
extern void mg_draw_score_tally(void* a, int b, int c, int d);
}

void dScMgPanel_c::start_round(int flag)
{
    extern u8 g_sub_screen_layers;

    if (flag == MG_STATE_ROUND_CLEAR) {
        m_level++;
        if (m_level > PANEL_MAX_LEVEL)
            m_level = PANEL_MAX_LEVEL;
    } else {
        m_unused_flag = 0;
        m_level = 0;
        if (m_level > PANEL_MAX_LEVEL)
            m_level = PANEL_MAX_LEVEL;

        if (g_mg_scene != 0)
            g_mg_scene->m_hud_score = 0;

        mg_submit_score(g_mg_scene != 0 ? g_mg_scene->m_hud_score : 0);
    }

    free_gfx_slots_by_id(MG_BANNER_NONE);
    reset_round();
    scramble_panels();
    deal_puzzle();
    shake_start();

    m_credits = PANEL_START_CREDITS;
    m_state = SCENE_INIT;
    mg_show_banner(MG_BANNER_LEVEL, PANEL_BANNER_X, PANEL_BANNER_Y, 0, -1, MG_BANNER_STYLE_AUTO);
    set_sub_bg0_offset(0, 0);

    g_sub_screen_layers &= ~DISPLAY_LAYER_BG0;
}

s32 dScMgPanel_c::render()
{
    draw_score_tally(PANEL_TALLY_X, PANEL_TALLY_Y, 1);
    draw_cursor();
    draw_hud();
    particle_draw_all();
    banner_draw();
    draw_panels();
    return 1;
}

s32 dScMgPanel_c::behavior()
{
    extern panel_state_fn s_panel_scene_state_table[];
    (this->*s_panel_scene_state_table[m_state])();
    shake_update();
    particle_update_all();
    return 1;
}

s32 dScMgPanel_c::init_resources()
{
    extern u8 g_main_screen_layers;
    extern u8 g_sub_screen_layers;
    char* b;
    volatile u16 main_fill;
    volatile u16 sub_fill;
    void* file;
    void* msg_file;

    g_main_screen_layers |= DISPLAY_LAYER_BG3;
    G2_SetBG3Priority(1);
    G2_BG3Mosaic(false);
    G2_SetBG3Offset(0, 0);
    G2_SetBG3Priority(1);
    G2_SetBG3ControlText(
            GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x9000, GX_BG_CHARBASE_0x10000
    );

    file = load_file(ASSET_D_2D_MG_BG_PAZZLE_PANEL_NCG_BIN);
    decompress_lz16(file, (void*)((int)G2_GetBG3CharPtr() + PANEL_BG3_CHAR_OFFSET));
    deallocate(file);

    file = load_file(ASSET_D_2D_MG_BG_PAZZLE_PANEL_NCL_BIN);
    GX_LoadBGPltt(file, PANEL_BG_PLTT_OFFSET, PANEL_BG_PLTT_BYTES);
    deallocate(file);

    file = load_file(ASSET_D_2D_MG_BG_PAZZLE_PANEL_UP_NSC_BIN);
    GX_LoadBG3Scr(file, 0, PANEL_SCREEN_BYTES);
    deallocate(file);

    g_main_screen_layers |= DISPLAY_LAYER_BG2;
    G2_BG2Mosaic(false);
    G2_SetBG2Offset(0, 0);
    G2_SetBG2Priority(1);
    G2_SetBG2ControlText(
            GX_BG_SCRSIZE_TEXT_256x512, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0xa000, GX_BG_CHARBASE_0x10000
    );

    b = (char*)G2_GetBG2ScrPtr();
    main_fill = PANEL_BG_FILL;
    MI_CpuFill16(b, main_fill, PANEL_FILL_BYTES);

    file = load_file(ASSET_D_2D_YOSIFINX_NORMAL_NSC_BIN);
    GX_LoadBG2Scr(file, PANEL_SCREEN_BYTES, PANEL_SCREEN_BYTES);
    deallocate(file);

    msg_file = load_file(ASSET_D_2D_MG_PAZZLE_PANEL_NCG_BIN);
    if (get_owner_language() == OWNER_LANGUAGE_SPANISH) {
        msg_file = load_file(ASSET_D_2D_MG_PAZZLE_PANEL_S_NCG_BIN);
    } else if (get_owner_language() == OWNER_LANGUAGE_ITALIAN) {
        msg_file = load_file(ASSET_D_2D_MG_PAZZLE_PANEL_I_NCG_BIN);
    } else if (get_owner_language() == OWNER_LANGUAGE_GERMAN) {
        msg_file = load_file(ASSET_D_2D_MG_PAZZLE_PANEL_G_NCG_BIN);
    } else if (get_owner_language() == OWNER_LANGUAGE_FRENCH) {
        msg_file = load_file(ASSET_D_2D_MG_PAZZLE_PANEL_F_NCG_BIN);
    }

    file = load_file(ASSET_D_2D_MG_PAZZLE_PANEL_NCL_BIN);
    decompress_lz16(msg_file, G2_GetOBJCharPtr());
    GX_LoadOBJPltt(file, 0, PANEL_OBJ_PLTT_BYTES);

    g_sub_screen_layers |= DISPLAY_LAYER_BG3;
    G2S_SetBG3Priority(1);
    G2S_BG3Mosaic(false);
    G2S_SetBG3Offset(0, 0);
    G2S_SetBG3Priority(1);
    G2S_SetBG3ControlText(
            GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x1000, GX_BG_CHARBASE_0x10000
    );

    {
        void* sub_file = load_file(ASSET_D_2D_MG_BG_PAZZLE_PANEL_NCG_BIN);
        decompress_lz16(sub_file, ((char*)G2S_GetBG3CharPtr() + PANEL_BG3_CHAR_OFFSET));
        deallocate(sub_file);

        sub_file = load_file(ASSET_D_2D_MG_BG_PAZZLE_PANEL_NCL_BIN);
        GXS_LoadBGPltt(sub_file, PANEL_BG_PLTT_OFFSET, PANEL_BG_PLTT_BYTES);
        deallocate(sub_file);

        sub_file = load_file(ASSET_D_2D_MG_BG_PAZZLE_PANEL_DOWN_NSC_BIN);
        GXS_LoadBG3Scr(sub_file, 0, PANEL_SCREEN_BYTES);
        deallocate(sub_file);

        g_sub_screen_layers |= DISPLAY_LAYER_BG2;
        G2S_BG2Mosaic(false);
        G2S_SetBG2Offset(0, 0);
        G2S_SetBG2Priority(1);
        G2S_SetBG2ControlText(
                GX_BG_SCRSIZE_TEXT_256x512, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x2000, GX_BG_CHARBASE_0x10000
        );

        b = (char*)G2S_GetBG2ScrPtr();
        sub_fill = PANEL_BG_FILL;
        MI_CpuFill16(b, sub_fill, PANEL_FILL_BYTES);

        sub_file = load_file(ASSET_D_2D_YOSIFINX_NORMAL_NSC_BIN);
        GXS_LoadBG2Scr(sub_file, 0, PANEL_SCREEN_BYTES);
        deallocate(sub_file);

        G2S_SetBG0Priority(0);
        G2S_SetBG0Control(
                GX_BG_SCRSIZE_TEXT_256x256,
                GX_BG_COLORMODE_16,
                GX_BG_SCRBASE_0x3000,
                GX_BG_CHARBASE_0x10000,
                GX_BG_EXTPLTT_01
        );

        sub_file = load_file(ASSET_D_2D_YOSIFINX_BIKKURI_NSC_BIN);
        GXS_LoadBG0Scr(sub_file, 0, PANEL_SCREEN_BYTES);
        deallocate(sub_file);
    }

    decompress_lz16(msg_file, G2S_GetOBJCharPtr());
    GXS_LoadOBJPltt(file, 0, PANEL_OBJ_PLTT_BYTES);
    deallocate(msg_file);
    deallocate(file);

    free_gfx_slots_by_id(MG_BANNER_NONE);
    reset_round();
    clear_grid();

    m_dealt = 0;
    m_unused_flag = 0;
    m_face_set = PANEL_NONE;

    scramble_panels();
    deal_puzzle();
    intro_card_start();
    shake_start();

    m_state = SCENE_INTRO;
    m_intro = 0;
    m_credits = PANEL_START_CREDITS;

    mg_set_top_screen_y_offset(PANEL_TOP_SCREEN_Y_OFFSET);
    mg_show_banner(MG_BANNER_LEVEL, PANEL_BANNER_X, PANEL_BANNER_Y, 0, -1, MG_BANNER_STYLE_AUTO);
    m_hud_score = 0;
    return 1;
}

dScMgPanel_c* d_sc_mg_panel_c_class_init()
{
    return new dScMgPanel_c;
}

extern "C" OamEntry* s_panel_face0_sprites[3];
extern "C" OamEntry* s_panel_face1_sprites[3];

OamEntry* s_panel_sprites[6] = {
    s_panel_face0_sprites[0], s_panel_face0_sprites[1], s_panel_face0_sprites[2],
    s_panel_face1_sprites[0], s_panel_face1_sprites[1], s_panel_face1_sprites[2],
};
panel_state_fn s_panel_scene_state_table[8] = {
    &dScMgPanel_c::scene_state_init,   &dScMgPanel_c::scene_state_intro,
    &dScMgPanel_c::scene_state_play,   &dScMgPanel_c::scene_state_show_misses,
    &dScMgPanel_c::scene_state_rewind, &dScMgPanel_c::scene_state_show_answer,
    &dScMgPanel_c::scene_state_result, &dScMgPanel_c::scene_state_game_over,
};
panel_state_fn_i s_panel_panel_state_table[4] = {
    &dScMgPanel_c::panel_state_idle,
    &dScMgPanel_c::panel_state_flip,
    &dScMgPanel_c::panel_state_blink,
    &dScMgPanel_c::panel_state_fall,
};
panel_state_fn s_panel_answer_state_table[4] = {
    &dScMgPanel_c::answer_state_wait_button,
    &dScMgPanel_c::answer_state_reset_board,
    &dScMgPanel_c::answer_state_find_solution,
    &dScMgPanel_c::answer_state_flip_solution,
};
panel_state_fn s_panel_intro_card_state_table[5] = {
    &dScMgPanel_c::intro_card_state_start, &dScMgPanel_c::intro_card_state_slide_in,
    &dScMgPanel_c::intro_card_state_hold,  &dScMgPanel_c::intro_card_state_slide_out,
    &dScMgPanel_c::intro_card_state_done,
};
panel_state_fn s_panel_banner_state_table[3] = {
    &dScMgPanel_c::banner_state_pop_up,
    &dScMgPanel_c::banner_state_settle,
    &dScMgPanel_c::banner_state_idle,
};
panel_state_fn_i s_panel_shake_state_table[3] = {
    &dScMgPanel_c::shake_state_idle,
    &dScMgPanel_c::shake_state_shake,
    &dScMgPanel_c::shake_state_lose_try,
};

u16 s_panel_puzzle_y_mode2[36] = {
    0x0010, 0x0010, 0x0010, 0x0010, 0x0010, 0x0010, 0x0030, 0x0030, 0x0030, 0x0030, 0x0030, 0x0030,
    0x0050, 0x0050, 0x0050, 0x0050, 0x0050, 0x0050, 0x0070, 0x0070, 0x0070, 0x0070, 0x0070, 0x0070,
    0x0090, 0x0090, 0x0090, 0x0090, 0x0090, 0x0090, 0x00b0, 0x00b0, 0x00b0, 0x00b0, 0x00b0, 0x00b0,
};

BaseSpawnInfo<dScMgPanel_c> g_profile_mg_panel = {
    d_sc_mg_panel_c_class_init,
    0x17c,
    0x17c,
};
unsigned int s_panel_particle_sprite7[2] = { 0x01fc00fc, 0xffff2099 };
int s_panel_puzzle7[7];
