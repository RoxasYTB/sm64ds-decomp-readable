#define TRMP2_BG2_PRIORITY      2
#define TRMP2_BRUSH_LAYER       3
#define TRMP2_FOG_SHIFT         2
#define TRMP2_FOG_OFFSET        0x1000
#define TRMP2_HALF_FOV_INDEX    128
#define TRMP2_BLEND_EVA         0x2e
#define TRMP2_BLEND_EV1         0x10
#define TRMP2_BLEND_EV2         0x10
#define TRMP2_INTRO_FRAMES      90
#define TRMP2_RESULTS_FRAMES    90
#define TRMP2_EXIT_FRAMES       180
#define TRMP2_WAVE_DELAY        120
#define TRMP2_FIRST_SCORE_GATE  1000
#define TRMP2_LINE_WIDTH        2
#define TRMP2_LINE_COLOUR_INTRO 0xc
#define TRMP2_LINE_COLOUR       4
#define TRMP2_DRAG_SOUND_TRACKS 2
#define TRMP2_BRUSH_ROW_BYTES   4
#define TRMP2_PIXEL_MASK        0xf
#define TRMP2_NUM_LIVES         3
#define TRMP2_SCREEN_W         256
#define TRMP2_LIVES_X           0x6e
#define TRMP2_LIVES_X_SHIFT     4
#define TRMP2_LIVES_Y           12
#define TRMP2_LIVES_PITCH       0x12
#define TRMP2_SCORE_DIGITS      6
#define TRMP2_TUNING_PER_TEN    64
#define TRMP2_ITEMS_FOR_PROMPT  3
#define TRMP2_NUM_SCORE_GATES   4
#define TRMP2_NUM_PATTERNS      6
#define TRMP2_RANDOM_WAVE_STEPS 4
#define TRMP2_NUM_KINDS         11
#define TRMP2_RARE_KIND_A       7
#define TRMP2_RARE_KIND_B       10
#define TRMP2_MAX_WAVE_ITEMS    7
#define TRMP2_EDGE_MARGIN       0x18
#define TRMP2_ARROW_SCALE       0xA00
#define TRMP2_EMIT_PARTICLE_LIFE 0xf0
#define TRMP2_BRUSH_FIRST_TILE  0x7000
#define TRMP2_TILE_ROW_BYTES    4
#define TRMP2_TILE_BYTES        32
#define TRMP2_TILES_PER_ROW     32
#define TRMP2_TILE_COORD_MASK   7
#define TRMP2_FIRST_SIDE_KIND   5
#define TRMP2_PIXEL_MASK        0xf

#include "engine/display/fader_brightness.h"
#include "nitro/hw/io_registers.h"
#include "nitro/gx/gx_3d_immediate_light.h"
#include "nitro/gx/gx_background_control.h"
#include "nitro/gx/gx_2d.h"
#include "nitro/gx/gx_vram_load.h"
#include "engine/math/approach.h"
#include "nitro/fx/fx_types.h"
#include "nitro/gx/gx_3d_engine.h"
#include "nitro/fx/fx_coprocessor.h"
enum DSMgTrampoline2AssetId {
    ASSET_D_2D_MG_BG_TRAMPOLINE_HARD_NCG_BIN = 0x00a2,
    ASSET_D_2D_MG_BG_TRAMPOLINE_HARD_NCL_BIN = 0x00a3,
    ASSET_D_2D_MG_BG_TRAMPOLINE_HARD_NSC_BIN = 0x00a4,
    ASSET_D_2D_MG_TRAMPOLINE_NCL_BIN = 0x0108,
    ASSET_MINI_STAR_BMD = 0x0219
};

#pragma opt_loop_invariants off

#include "game/game_common.h"
#include "base_types.h"
#include "minigame/trampoline_terror.h"
#include "game/actor/spawn_params.h"
#include "engine/file/shared_file_ref.h"
#include "engine/particle/particle_engine.h"
#include "minigame/trampoline_item.h"
#include "minigame/trampoline_line.h"
#include "minigame/trampoline_spinner.h"
#include "game/game_decls.h"
#include "minigame/trampoline_shared.h"
#include "game/player/player_controls.h"
#include "audio/sound_player.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/course_random.h"
#include "nitro/mi/mi_memory_ops.h"
#include "engine/math/calc.h"
#include "audio/sound_ids.h"
#include "menu/message/language_ids.h"
extern const s16 FX_SinCosTable_[];

#define TRMP2_POOL_MARIOS    5
#define TRMP2_POOL_ITEMS     10
#define TRMP2_POOL_POPUPS    10
#define TRMP2_POOL_SPINNERS  0x14
#define TRMP2_SPINNER_SIZE   0x78
#define TRMP2_SPINNER_LIFE_FRAMES 240
#define TRMP2_MAX_LEVEL      9998
#define TRMP2_RAND_MASK      0x7fffffff

#define TRMP2_SCREEN_W       0x100
#define TRMP2_SCREEN_H       0xc0
#define TRMP2_SCREEN_TILES   768
#define TRMP2_BG2_BYTES      0x6000
#define TRMP2_BG2_CHAR_OFFSET 0x4000
#define TRMP2_BG_PLTT_OFFSET 0x1a0
#define TRMP2_BG_PLTT_BYTES  0x60
#define TRMP2_OBJ_PLTT_BYTES 0x60
#define TRMP2_BRUSH_PLTT_OFFSET 0xe0
#define TRMP2_BRUSH_PLTT_BYTES  0x20
#define TRMP2_TOP_SCREEN_Y_OFFSET 0x10

#define ACTIVE_SLOT (g_active_player_slot)

struct BMDFile;

struct Vector316f;

struct SpinnerSpeeds {
    int a, b, c;
};

typedef unsigned char u8;

typedef unsigned short u16;

struct Trampoline2WaveDef {
    int count;
    const VecFx32* positions;
    const short* angles;
    const short* item_types;
    const short* motion_types;
};

void trmp2_spinner_update(char* obj);
void trmp2_spinner_init(void* obj, int hit_count);
void trmp2_spinner_set_model(void* self);
int trmp2_column_for_kind(int kind);
unsigned short trmp2_occupancy_bits(int column, int side);
int trmp2_pick_face_a(int kind);
int trmp2_pick_face_b(int kind);
dScMgTrampoline2_c* d_sc_mg_trampoline2_c_class_init(void);

extern "C" {
extern void trmp2_spinner_update_matrix(char* raw);
extern ModelFileRefA s_trmp2_star_model_file;
extern int s_trmp2_spinner_count;
extern char* s_trmp2_spinners;
extern int s_trmp2_brush_word[];
extern const u16 s_trmp2_brush_pltt[];
extern dFdBrightness_c* g_scene_fader;
extern int s_trmp2_touch_blocked;
void jump2_popup_update_all(void);
extern const VecFx32 s_trmp2_random_spawn_positions[];
extern int s_trmp_items_hit;
extern int s_trmp2_lives;
extern int s_trmp2_score;
extern int s_trmp2_mario_count;
extern int s_trmp_items_active;
extern int s_trmp2_score_gates[];
extern const Trampoline2WaveDef s_trmp2_spawn_defs[];
extern s16 s_trmp2_intro_from_x;
extern s16 s_trmp2_intro_to_x;
extern s16 s_trmp_start_touch_y;
extern short s_trmp_start_touch_x;

extern Vec2S g_short2_zero;
extern u8 g_main_screen_layers;
extern void* load_file(int handle);
extern void decompress_lz16(void* src, void* dst);
extern void deallocate(void* ptr);
extern int s_trmp2_ncg_by_language[];
extern OamEntry* s_trmp_puff_english[];
extern OamEntry* s_trmp_puff_spanish[];
extern OamEntry* s_trmp_puff_french[];
extern OamEntry* s_trmp_puff_german[];
extern OamEntry* s_trmp_puff_italian[];
extern OamEntry* s_mg_text_sprites_english[];
extern OamEntry* s_mg_text_sprites_spanish[];
extern OamEntry* s_mg_text_sprites_french[];
extern OamEntry* s_mg_text_sprites_german[];
extern OamEntry* s_mg_text_sprites_italian[];

int s_trmp2_touch_blocked = 1;
BaseSpawnInfo<dScMgTrampoline2_c> g_profile_mg_trampoline2 = {
    d_sc_mg_trampoline2_c_class_init,
    0x181,
    0x181,
};
SpinnerSpeeds s_trmp2_spinner_speeds = { 0x600, 0xc00, 0xe00 };

int s_trmp2_score_gates[] = { 1000, 5000, 10000, 20000 };
OamEntry** s_trmp2_puff_x_by_language[] = {
    s_trmp_puff_english, s_trmp_puff_spanish, s_trmp_puff_french, s_trmp_puff_german, s_trmp_puff_italian
};
int s_trmp2_ncg_by_language[] = { 0x107, 0x109, 0x104, 0x105, 0x106 };
OamEntry** s_trmp2_text_sprites_by_language[] = { s_mg_text_sprites_english,
                                                 s_mg_text_sprites_spanish,
                                                 s_mg_text_sprites_french,
                                                 s_mg_text_sprites_german,
                                                 s_mg_text_sprites_italian };
}

extern "C" void mg_commit_records(void);
extern "C" int get_game_language(void);
extern "C" void draw_oam_sprite(OamEntry* attr, int x, int y, Mat2x2* mtx);
extern "C" void render_oam_main_screen(OamEntry* oam, int x, int y, int palette, int priority);
int screen_x_to_pan(int a);
int sound_keep_looping_with_track_params(
        int reg_id, int seq_arc_no, int index, int flags, int volume, int pitch, int pan, short fade_frames
);

TrampolineItem::TrampolineItem()
{ }

dScMgTrampoline2_c* d_sc_mg_trampoline2_c_class_init(void)
{
    return new dScMgTrampoline2_c;
}

void dScMgTrampoline2_c::init_display()
{
    void *obj_char, *obj_pltt, *bg_char, *bg_scr, *bg_pltt;
    volatile u16 fill;

    obj_char = load_file(s_trmp2_ncg_by_language[get_game_language()]);
    obj_pltt = load_file(ASSET_D_2D_MG_TRAMPOLINE_NCL_BIN);
    bg_char = load_file(ASSET_D_2D_MG_BG_TRAMPOLINE_HARD_NCG_BIN);
    bg_scr = load_file(ASSET_D_2D_MG_BG_TRAMPOLINE_HARD_NSC_BIN);
    bg_pltt = load_file(ASSET_D_2D_MG_BG_TRAMPOLINE_HARD_NCL_BIN);

    G2_SetBG2Priority(TRMP2_BG2_PRIORITY);
    G2_SetBG2ControlText(
            GX_BG_SCRSIZE_TEXT_256x512, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x8800, GX_BG_CHARBASE_0x10000
    );
    G2_BG2Mosaic(0);

    {
        char* dst = (char*)G2_GetBG2CharPtr();
        fill = 0;
        MI_CpuFill16(dst, fill, TRMP2_BG2_CHAR_OFFSET);
    }
    decompress_lz16(bg_char, ((char*)G2_GetBG2CharPtr() + TRMP2_BG2_CHAR_OFFSET));
    decompress_lz16(bg_scr, G2_GetBG2ScrPtr());
    GX_LoadBGPltt(bg_pltt, TRMP2_BG_PLTT_OFFSET, TRMP2_BG_PLTT_BYTES);

    G2_SetBG3Priority(1);
    G2_SetBG3ControlText(
            GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x9800, GX_BG_CHARBASE_0x18000
    );
    G2_BG3Mosaic(0);

    decompress_lz16(obj_char, G2_GetOBJCharPtr());
    GX_LoadOBJPltt(obj_pltt, 0, TRMP2_OBJ_PLTT_BYTES);

    deallocate(bg_char);
    deallocate(bg_scr);
    deallocate(bg_pltt);
    deallocate(obj_char);
    deallocate(obj_pltt);

    init_brush(TRMP2_BRUSH_LAYER);
}

s32 dScMgTrampoline2_c::init_resources()
{
    s32 fov;

    init_display();
    g_main_screen_layers = DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG2 | DISPLAY_LAYER_BG3 | DISPLAY_LAYER_OBJ;
    G3X_SetFog(false, 0, TRMP2_FOG_SHIFT, TRMP2_FOG_OFFSET);
    G3X_AlphaBlend(true);
    initialise_vram_globals();
    G2_SetBG0Priority(1);
    fov = FX_Div(FX32_CONST(192), FX_SinCosTable_[TRMP2_HALF_FOV_INDEX * 2]);
    this->m_cameras[0].m_look_at.x = 0;
    this->m_cameras[0].m_look_at.y = -FX32_CONST(100);
    this->m_cameras[0].m_look_at.z = 0;
    this->m_cameras[0].m_pos.x = 0;
    this->m_cameras[0].m_pos.y = 0;
    this->m_cameras[0].m_pos.z = fov;
    this->m_cameras[0].m_fov_angle = DEG(5.625);
    camera_update_matrices(&m_cameras[0]);
    this->m_cameras[1].m_look_at.x = 0;
    this->m_cameras[1].m_look_at.y = FX32_CONST(130);
    this->m_cameras[1].m_look_at.z = 0;
    this->m_cameras[1].m_pos.x = 0;
    this->m_cameras[1].m_pos.y = 0;
    this->m_cameras[1].m_pos.z = fov;
    this->m_cameras[1].m_fov_angle = DEG(5.625);
    camera_update_matrices(&m_cameras[1]);
    if (trmp2_mario_init_pool(m_marios, TRMP2_POOL_MARIOS) == 0)
        return 0;
    m_score_popups->trmp_fx_init_pool(TRMP2_POOL_MARIOS);
    TrampolineLine::load_textures();
    TrampolineItem::load_all((char*)m_items, TRMP2_POOL_ITEMS);
    jump2_popup_init_pool((int)m_popups, TRMP2_POOL_POPUPS);
    s_jump2_popup_digit_base = 0;
    trmp2_spinner_load_all((int)m_spinners, TRMP2_POOL_SPINNERS);
    mg_set_top_screen_y_offset(TRMP2_TOP_SCREEN_Y_OFFSET);
    start_round(-1);
    return 1;
}

void dScMgTrampoline2_c::start_round(int)
{
    G2_SetBlendAlpha(1, TRMP2_BLEND_EVA, TRMP2_BLEND_EV1, TRMP2_BLEND_EV2);

    m_touch_start = g_short2_zero;
    m_touch = g_short2_zero;

    m_level = 0;
    if (m_level > TRMP2_MAX_LEVEL)
        m_level = TRMP2_MAX_LEVEL;

    trmp2_mario_set_tuning(FX32_CONST(1));
    trmp2_mario_reset_all(m_level);
    s_trmp2_mario_count = 1;
    TrampolineLine::clear_all(m_level);
    TrampolineItem::hide_all(m_level);
    jump2_popup_clear_all();
    trmp2_spinner_hide_all();
    trmp_fx_clear_all();
    puff_clear_all(0, s_trmp2_puff_x_by_language[get_game_language()]);

    m_input_enabled = 0;
    m_round_over = 0;
    m_pattern = 0;
    m_script_done = 0;
    m_wave_step = 0;
    m_ramp = FX32_CONST(20);

    {
        volatile u16 z;
        char* dst = (char*)G2_GetBG3CharPtr();
        z = 0;
        MI_CpuFill16(dst, z, TRMP2_BG2_BYTES);
    }

    begin_intro();
}

int dScMgTrampoline2_c::can_end_state(int)
{
    puff_clear_all(0, s_trmp2_puff_x_by_language[get_game_language()]);
    return 1;
}

void dScMgTrampoline2_c::begin_intro()
{
    short a, b;
    m_timer = TRMP2_INTRO_FRAMES;
    a = s_trmp_start_touch_x;
    m_touch_start.x = a;
    b = s_trmp_start_touch_y;
    m_touch_start.y = b;
    m_touch.x = a;
    m_touch.y = b;
    m_drag_sound_handle = 0;
    m_score_gate = TRMP2_FIRST_SCORE_GATE;
    m_state = &dScMgTrampoline2_c::run_intro;
}

void dScMgTrampoline2_c::run_intro()
{
    int counter;

    TrampolineLine::update_all();
    m_timer -= 1;
    counter = m_timer;

    if (counter == 0) {
        if (m_prompt_blink_count == 0) {
            m_prompt_enabled = 1;
            m_prompt_blink_count = 1;
            m_prompt_blink_timer = 0;
        }

        {
            int dst = (int)G2_GetBG3CharPtr();
            volatile u16 fill = 0;
            MI_CpuFill16((void*)dst, fill, TRMP2_BG2_BYTES);
        }

        TrampolineLine::create_start_line_t2();
        play_bank2_at_screen_x(NCS_SE_MGS_TRPOL2, FX32_CONST(8));
        begin_play();
        return;
    }

    {
        int t = FX_Div(counter << 12, FX32_CONST(90));

        volatile s16 prev_touch_x = m_touch.x;
        volatile s16 prev_touch_y = m_touch.y;
        int mix_raw = s_trmp2_intro_to_x * t + s_trmp2_intro_from_x * (FX32_ONE - t);
        m_touch.x = (mix_raw >> 12);
        m_touch.y = s_trmp_start_touch_y;

        m_touch.y += ((RAND_FX() - FX32_CONST(0.5)) << 2) >> 12;

        mg_draw_line(
                prev_touch_x, prev_touch_y, m_touch.x, m_touch.y, TRMP2_LINE_WIDTH, TRMP2_LINE_COLOUR_INTRO
        );

        m_drag_sound_handle = sound_keep_looping_with_track_params(
                m_drag_sound_handle,
                NCS_SEQARC_SYSTEM,
                NCS_SE_MGS_MAKETRP,
                TRMP2_DRAG_SOUND_TRACKS,
                0,
                screen_x_to_pan(mix_raw),
                0,
                0
        );
    }
}

void dScMgTrampoline2_c::begin_play()
{
    m_timer = TRMP2_EXIT_FRAMES;
    m_input_enabled = 1;
    trmp2_mario_place_at_start();
    m_state = &dScMgTrampoline2_c::run_play;
}

void dScMgTrampoline2_c::run_play()
{
    int old;

    old = s_trmp_items_hit;
    TrampolineLine::update_all();
    TrampolineItem::update_all();
    trmp2_mario_update_all();
    if (old < s_trmp_items_hit) {
        int n = s_trmp_items_hit - old;
        int i;
        for (i = 0; i < n; i++)
            approach_linear(m_ramp, FX32_CONST(7), -FX32_CONST(0.5));
        if (s_trmp_items_hit == TRMP2_ITEMS_FOR_PROMPT)
            m_prompt_enabled = 0;
    }
    trmp2_mario_set_tuning((s_trmp_items_hit / 10) * TRMP2_TUNING_PER_TEN + FX32_ONE);
    if (s_trmp2_lives == 0) {
        m_input_enabled = 0;
        begin_results();
        return;
    }
    if (s_trmp2_score >= m_score_gate && s_trmp2_mario_count < TRMP2_POOL_MARIOS) {
        unsigned int v;
        trmp2_mario_move_to_start();
        m_level++;
        if (m_level > TRMP2_MAX_LEVEL)
            m_level = TRMP2_MAX_LEVEL;
        v = m_level;
        if (v < TRMP2_NUM_SCORE_GATES)
            m_score_gate = s_trmp2_score_gates[v];
        else
            m_score_gate = TRMP2_RAND_MASK;
        return;
    }
    if (s_trmp_items_active != 0)
        return;
    if (approach_linear(m_timer, 0, 1) == 0)
        return;
    if (m_script_done == 0) {
        const Trampoline2WaveDef* d = &s_trmp2_spawn_defs[m_pattern];
        int i;
        FxVec3 vec_a;
        for (i = 0; i < d->count; i++) {
            vec_a.x = 0;
            vec_a.y = FX32_ONE;
            vec_a.z = 0;
            vec3_rotate_z(&vec_a, d->angles[i]);
            TrampolineItem::spawn(&d->positions[i], &vec_a, d->item_types[i], d->motion_types[i]);
        }
        if (approach_linear(m_pattern, TRMP2_NUM_PATTERNS, 1)) {
            m_script_done = 1;
            m_wave_step = 0;
        }
    } else {
        if (approach_linear(m_wave_step, TRMP2_RANDOM_WAVE_STEPS, 1)) {
            unsigned int rnd = random_int_internal(&g_actor_rng.value) & TRMP2_RAND_MASK;
            const Trampoline2WaveDef* d = &s_trmp2_spawn_defs[(int)((rnd >> 19) * TRMP2_NUM_PATTERNS) >> 12];
            int i;
            FxVec3 vec_b;
            for (i = 0; i < d->count; i++) {
                vec_b.x = 0;
                vec_b.y = FX32_ONE;
                vec_b.z = 0;
                vec3_rotate_z(&vec_b, d->angles[i]);
                TrampolineItem::spawn(&d->positions[i], &vec_b, d->item_types[i], d->motion_types[i]);
            }
            m_wave_step = 0;
        } else {
            spawn_wave();
        }
    }
    m_timer = TRMP2_WAVE_DELAY;
}

void dScMgTrampoline2_c::begin_results()
{
    trmp2_mario_enter_all();
    m_timer = TRMP2_RESULTS_FRAMES;
    m_state = &dScMgTrampoline2_c::state_results;
}

void dScMgTrampoline2_c::state_results()
{
    TrampolineItem::update_all();
    trmp2_mario_update_all();
    if (approach_linear(m_timer, 0, 1) == 0)
        return;
    if (trmp2_mario_hide() == 0)
        return;
    mg_set_shared_state(MG_STATE_GAME_OVER);
    m_prompt_enabled = 0;
    m_timer = TRMP2_EXIT_FRAMES;
    m_state = &dScMgTrampoline2_c::state_wait_exit;
}

void dScMgTrampoline2_c::state_wait_exit()
{
    int index, b;
    m_timer -= 1;
    if (m_timer != 0) {
        index = ACTIVE_SLOT;
        b = 0;
        if (g_touch_info[index].held != 0 && g_touch_info[index].edge != 0)
            b = 1;
        if (b == 0)
            return;
    }
    {
        int r;
        volatile unsigned short h;
        r = (int)G2_GetBG3CharPtr();
        h = 0;
        MI_CpuFill16((void*)r, h, TRMP2_BG2_BYTES);
    }
    m_round_over = 1;
    m_state = &dScMgTrampoline2_c::state_done;
}

void dScMgTrampoline2_c::state_done()
{ }

void dScMgTrampoline2_c::update_touch_input()
{
    int i;
    int b;

    if (m_input_enabled == 0 || m_touch_released != 0) {
        m_touching = 0;
        return;
    }

    i = ACTIVE_SLOT;
    b = (g_touch_info[i].held != 0 && g_touch_info[i].edge != 0);
    if (b) {
        m_touch.x = g_touch_info[i].x;
        m_touch_start.x = m_touch.x;
        m_touch.y = g_touch_info[i].y;
        m_touch_start.y = m_touch.y;
        m_touching = 1;
        m_drag_sound_handle = 0;
    }

    if (m_touching != 1)
        return;

    i = ACTIVE_SLOT;
    if (g_touch_info[i].held != 0) {
        mg_draw_line(
                m_touch.x,
                m_touch.y,
                g_touch_info[i].x,
                g_touch_info[i].y,
                TRMP2_LINE_WIDTH,
                TRMP2_LINE_COLOUR
        );
        i = ACTIVE_SLOT;
        m_touch.x = g_touch_info[i].x;
        m_touch.y = g_touch_info[i].y;
        m_drag_sound_handle = sound_keep_looping_with_track_params(
                m_drag_sound_handle,
                NCS_SEQARC_SYSTEM,
                NCS_SE_MGS_MAKETRP,
                TRMP2_DRAG_SOUND_TRACKS,
                0,
                screen_x_to_pan(m_touch.x << 12),
                0,
                0
        );
    } else {
        b = (g_touch_info[i].held == 0 && g_touch_info[i].edge != 0);
        if (b != 0) {
            m_touch_released = 1;
        }
    }
}

int trmp2_column_for_kind(int x)
{
    switch (x) {
        case 0:
        case 1:
        case 2:
            return 0;
        case 5:
        case 8:
            return 1;
        case 3:
        case 4:
            return 2;
        case 6:
        case 9:
            return 3;
        case 7:
        case 10:
            return 4;
    }
    return 0;
}

unsigned short trmp2_occupancy_bits(int sel_index, int second_slot)
{
    unsigned short r = 0;
    switch (sel_index) {
        case 0:
            if (second_slot == 0)
                r |= 4;
            break;
        case 1:
            if (second_slot == 0)
                r |= 0x60;
            else
                r |= 2;
            break;
        case 2:
            if (second_slot == 0)
                r |= 0x48;
            break;
        case 3:
            if (second_slot == 0)
                r |= 0x100;
            else
                r |= 0x28;
            break;
        case 4:
            if (second_slot == 1)
                r |= 0x80;
            break;
    }
    return r;
}

int trmp2_pick_face_a(int x)
{
    fx32 r;
    if (x < 5) {
        r = RAND_FX();
        return r < FX32_CONST(0.75) ? TRMP_MOTION_SWAY : TRMP_MOTION_SPIN_SWAY;
    }
    r = RAND_FX();
    return r < FX32_CONST(0.75) ? TRMP_MOTION_HOVER : TRMP_MOTION_SPIN_HOVER;
}

int trmp2_pick_face_b(int a)
{
    fx32 r;
    if (a < TRMP2_FIRST_SIDE_KIND) {
        r = RAND_FX();
        if (r < FX32_CONST(0.75))
            return TRMP_MOTION_SWAY;
        if (r < FX32_CONST(0.875))
            return TRMP_MOTION_SPIN_SWAY;
        return TRMP_MOTION_SPIN_DRIFT;
    }
    r = RAND_FX();
    if (r < FX32_CONST(0.75))
        return TRMP_MOTION_HOVER;
    if (r < FX32_CONST(0.875))
        return TRMP_MOTION_SPIN_DRIFT;
    return TRMP_MOTION_SPIN_HOVER;
}

void dScMgTrampoline2_c::spawn_wave()
{
    u32 occupancy;
    int column;
    int kind;
    int kinds[TRMP2_MAX_WAVE_ITEMS];
    short faces[TRMP2_MAX_WAVE_ITEMS];
    FxVec3 up;
    int i;
    int j;
    int variant;

    occupancy = 0;
    for (i = 0; i < TRMP2_POOL_MARIOS; i++) {
        do {
            kind = RAND_FX_SCALE(TRMP2_NUM_KINDS);
        } while ((kind == TRMP2_RARE_KIND_A || kind == TRMP2_RARE_KIND_B) && (int)RAND_FX() > FX32_CONST(0.25)
        );

        for (;;) {
            for (j = 0; j < i; j++) {
                if (kind == kinds[j]) {
                    kind = RAND_FX_SCALE(TRMP2_NUM_KINDS);
                    j = -1;
                }
            }

            column = trmp2_column_for_kind(kind);
            {
                int shift = column * 2;
                int right_bit = 2 << shift;
                int left_bit = 1 << shift;
                int saved_occupancy;

                if ((occupancy & right_bit) != 0 && (occupancy & left_bit) != 0) {
                    do {
                        if (approach_linear(kind, TRMP2_NUM_KINDS, 1) != 0)
                            kind = 0;
                    } while ((kind == TRMP2_RARE_KIND_A || kind == TRMP2_RARE_KIND_B)
                             && (int)RAND_FX() > FX32_CONST(0.5));
                    continue;
                }

                if ((saved_occupancy = occupancy, (saved_occupancy & right_bit) != 0)) {
                    kinds[i] = kind;
                    faces[i] = TRMP_MOTION_SPIN_DRIFT;
                    occupancy |= trmp2_occupancy_bits(column, 1);
                } else if ((saved_occupancy & left_bit) != 0) {
                    kinds[i] = kind;
                    faces[i] = trmp2_pick_face_a(kind);
                    occupancy |= trmp2_occupancy_bits(column, 0);
                } else {
                    kinds[i] = kind;
                    faces[i] = trmp2_pick_face_b(kind);
                    switch (faces[i]) {
                        case TRMP_MOTION_SWAY:
                        case TRMP_MOTION_SPIN_SWAY:
                        case TRMP_MOTION_HOVER:
                        case TRMP_MOTION_SPIN_HOVER:
                            occupancy |= trmp2_occupancy_bits(column, 0);
                            break;
                        default:
                            occupancy |= trmp2_occupancy_bits(column, 1);
                            break;
                    }
                }
            }
            break;
        }

        up.x = 0;
        up.y = FX32_ONE;
        up.z = 0;
        if (kind >= TRMP2_FIRST_SIDE_KIND
            || ((kind & 1) != 0 && (faces[i] == TRMP_MOTION_SPIN_DRIFT || faces[i] == TRMP_MOTION_SPIN_SWAY)
            )) {
            vec3_rotate_z(&up, DEG(90));
        }

        variant = TRMP_ITEM_RING_B;
        if (faces[i] == TRMP_MOTION_HOVER)
            variant = TRMP_ITEM_RING_C;
        TrampolineItem::spawn(&s_trmp2_random_spawn_positions[kinds[i]], &up, variant, faces[i]);
    }
}

s32 dScMgTrampoline2_c::behavior()
{
    int saved = s_trmp2_score;

    trmp_fx_update_all();
    jump2_popup_update_all();
    trmp2_spinner_update_all();
    mParticleID = ParticleFx::EffectSystem::new_clean_particle(
            mParticleID, TRMP2_EMIT_PARTICLE_LIFE, FX32_CONST(640), FX32_CONST(1792), -FX32_CONST(1408), 0
    );
    ParticleFx::EffectSystem* trail = ParticleFx::EffectSystem::from_unique_id(mParticleID);
    if (trail != 0) {
        trail->emit_interval = m_ramp >> 12;
        approach_linear(m_ramp, FX32_CONST(20), FX32_CONST(0.125));
    }
    (this->*m_state)();
    update_touch_input();
    if (saved != s_trmp2_score) {
        mg_submit_score(s_trmp2_score);
    }
    return 1;
}

s32 dScMgTrampoline2_c::render()
{
    FxVec3 m;
    int count;
    int a1v;
    int i;

    m.x = 0;
    m.y = 0;
    m.z = -FX32_CONST(0.998);
    vec3_rotate_x(&m, -DEG(90));

    G3_LightVector(GX_LIGHTID_0, m.x, m.y, m.z);
    G3_LightColor(GX_LIGHTID_0, GX_RGB(31, 31, 31));
    G3_LightColor(GX_LIGHTID_1, GX_RGB(31, 31, 31));

    trmp_fx_draw_all();
    jump2_popup_draw_all();

    if (m_draw_sub_screen == 1) {
        count = s_trmp2_lives;
        a1v = TRMP2_LIVES_X;
        if (get_owner_language() == OWNER_LANGUAGE_SPANISH || get_owner_language() == OWNER_LANGUAGE_ITALIAN)
            a1v -= TRMP2_LIVES_X_SHIFT;
        for (i = 0; i < TRMP2_NUM_LIVES; i++) {
            if (i >= count) {
                int index = get_game_language();
                draw_oam_sprite(s_trmp2_text_sprites_by_language[index][1], a1v, TRMP2_LIVES_Y, 0);
            } else {
                render_oam_main_screen(s_trmp_life_icon_sprite, a1v, TRMP2_LIVES_Y, -1, -1);
            }
            a1v += TRMP2_LIVES_PITCH;
        }
    }

    mg_draw_top_right_counter(s_trmp2_score, TRMP2_SCORE_DIGITS);

    if (m_round_over == 0) {
        trmp2_mario_draw_all();
        TrampolineLine::draw_all();
        TrampolineItem::update_matrices_all();
    }
    trmp2_spinner_update_matrices_all();
    return 1;
}

s32 dScMgTrampoline2_c::cleanup_resources()
{
    TrampolineItem::release_files();
    mg_commit_records();
    return 1;
}

int dScMgTrampoline2_c::on_graph_callback2()
{
    if (!dScMgD3DBase_c::on_graph_callback2())
        return 0;
    if (m_menu_open == 0) {
        if (m_draw_sub_screen == 0) {
            g_main_screen_layers = g_main_screen_layers & ~DISPLAY_LAYER_BG3;
            set_bg2_offset(0, 0);
            G2_SetBG2Offset(0, 0);
        } else {
            g_main_screen_layers = g_main_screen_layers | DISPLAY_LAYER_BG3;
            set_bg2_offset(0, TRMP2_SCREEN_H);
            G2_SetBG2Offset(0, TRMP2_SCREEN_H);
        }
    }
    return 1;
}

int dScMgTrampoline2_c::on_graph_callback3()
{
    return dScMgD3DBase_c::on_graph_callback3() != 0;
}

static inline s16 point_x(const Vec2S* point)
{
    return point->x;
}

int dScMgTrampoline2_c::on_graph_callback0()
{
    s16 buf[5];

    if (!dScMgBase_c::on_graph_callback0())
        return 0;

    if (g_scene_fader->is_at_start()) {
        s_trmp2_touch_blocked = 0;
    } else if (g_scene_fader->is_between_start_and_end()) {
        s_trmp2_touch_blocked = 1;
    }

    if (s_trmp2_touch_blocked != 0)
        return 0;

    if (m_menu_open != 0)
        return 0;

    if (m_touch_released != 0) {
        s16 a = point_x(&m_touch_start);
        if ((a < TRMP2_EDGE_MARGIN && m_touch.x < TRMP2_EDGE_MARGIN)
            || (a > TRMP2_SCREEN_W - TRMP2_EDGE_MARGIN && m_touch.x > TRMP2_SCREEN_W - TRMP2_EDGE_MARGIN)) {
            sound_play_bank2_2_d(NCS_SE_SYS_BUZZER);
        } else {
            buf[1] = m_touch_start.x;
            buf[2] = m_touch_start.y;
            buf[3] = m_touch.x;
            buf[4] = m_touch.y;
            if (TrampolineLine::create(&buf[1], &buf[3])) {
                play_bank2_at_screen_x(NCS_SE_MGS_TRPOL2, (m_touch_start.x + m_touch.x) << 11);
            } else {
                sound_play_bank2_2_d(NCS_SE_SYS_BUZZER);
            }
        }
        {
            char* dst = (char*)G2_GetBG3CharPtr();
            buf[0] = 0;
            MI_CpuFill16(dst, buf[0], TRMP2_BG2_BYTES);
        }
        m_touching = 0;
        m_touch_released = 0;
    }
    return 1;
}

void dScMgTrampoline2_c::init_brush(int layer)
{
    volatile unsigned short t0;
    volatile unsigned short t1;
    int v = TRMP2_BRUSH_FIRST_TILE;
    char* scr_ptr;
    char* char_ptr;
    int i;

    m_brush_on_main = 1;
    m_brush_layer = layer;

    switch (m_brush_layer) {
        case 0:
            scr_ptr = (char*)G2_GetBG0ScrPtr();
            char_ptr = (char*)G2_GetBG0CharPtr();
            break;
        case 1:
            scr_ptr = (char*)G2_GetBG1ScrPtr();
            char_ptr = (char*)G2_GetBG1CharPtr();
            break;
        case 2:
            scr_ptr = (char*)G2_GetBG2ScrPtr();
            char_ptr = (char*)G2_GetBG2CharPtr();
            break;
        case 3:
            scr_ptr = (char*)G2_GetBG3ScrPtr();
            char_ptr = (char*)G2_GetBG3CharPtr();
            break;
        default:
            return;
    }

    for (i = 0; i < TRMP2_SCREEN_TILES; i++) {
        t0 = v;
        MI_CpuFill16(scr_ptr, t0, sizeof(u16));
        v = (unsigned short)(v + 1);
        scr_ptr += sizeof(u16);
    }

    t1 = 0;
    MI_CpuFill16(char_ptr, t1, TRMP2_BG2_BYTES);
    GX_LoadBGPltt(s_trmp2_brush_pltt, TRMP2_BRUSH_PLTT_OFFSET, TRMP2_BRUSH_PLTT_BYTES);
}

void dScMgTrampoline2_c::paint_square(int x_base_value, int y, int val, int n)
{
    int half;
    int x0;
    int j;
    int x;
    int* addr;
    int i;
    int yy;

    half = n / 2;
    j = 0;
    if (j < n) {
        yy = y - half;
        x0 = x_base_value - half;
        do {
            for (i = 0; i < n; i++) {
                x = i + x0;
                if (x >= 0 && x < TRMP2_SCREEN_W) {
                    if (yy >= 0 && yy < TRMP2_SCREEN_H) {
                        void* ret;
                        switch (m_brush_layer) {
                            case 0:
                                ret = G2_GetBG0CharPtr();
                                break;
                            case 1:
                                ret = G2_GetBG1CharPtr();
                                break;
                            case 2:
                                ret = (char*)G2_GetBG2CharPtr();
                                break;
                            case 3:
                                ret = G2_GetBG3CharPtr();
                                break;
                            default:
                                return;
                        }

                        addr = (int*)((char*)ret
                                      + ((x / 8) + (yy / 8) * TRMP2_TILES_PER_ROW) * TRMP2_TILE_BYTES
                                      + (yy & TRMP2_TILE_COORD_MASK) * TRMP2_TILE_ROW_BYTES);

                        MI_CpuCopy32(addr, s_trmp2_brush_word, TRMP2_BRUSH_ROW_BYTES);
                        s_trmp2_brush_word[0]
                                = (s_trmp2_brush_word[0]
                                   & (-1 ^ (TRMP2_PIXEL_MASK << ((x & TRMP2_TILE_COORD_MASK) * 4))))
                                | (val << ((x & TRMP2_TILE_COORD_MASK) * 4));
                        MI_CpuCopy32(s_trmp2_brush_word, addr, TRMP2_BRUSH_ROW_BYTES);
                    }
                }
            }
            yy++;
            j++;
        } while (j < n);
    }
}

#define SPINNER(p) ((TrampolineSpinner *)(p))

TrampolineSpinner::TrampolineSpinner()
{
    m_life_timer = 0;
}

TrampolineSpinner::~TrampolineSpinner()
{
    s_trmp2_star_model_file.release();
}

extern "C" {
void trmp2_spinner_load_all(int x, int count)
{
    int i;
    s_trmp2_spinners = (char*)x;
    s_trmp2_spinner_count = count;
    for (i = 0; i < s_trmp2_spinner_count; i++) {
        trmp2_spinner_set_model((s_trmp2_spinners + i * TRMP2_SPINNER_SIZE));
    }
}
}

extern "C" {
void trmp2_spinner_init_all(int hit_count)
{
    int i = 0;
    int n = s_trmp2_spinner_count;
    char* base;
    char* p;
    if (n <= 0) {
        return;
    }
    base = s_trmp2_spinners;
    p = base;
    do {
        if (((TrampolineSpinner*)p)->m_life_timer == 0) {
            trmp2_spinner_init(base + (i * TRMP2_SPINNER_SIZE), hit_count);
            return;
        }
        i++;
        p += TRMP2_SPINNER_SIZE;
    } while (i < s_trmp2_spinner_count);
}
}

extern "C" {
void trmp2_spinner_hide_all(void)
{
    int i = 0;
    if (s_trmp2_spinner_count > 0) {
        int off = 0;
        do {
            ((TrampolineSpinner*)(s_trmp2_spinners + off))->m_life_timer = 0;
            i++;
            off += TRMP2_SPINNER_SIZE;
        } while (i < s_trmp2_spinner_count);
    }
}
}

extern "C" {
void trmp2_spinner_update_all(void)
{
    int i;
    for (i = 0; i < s_trmp2_spinner_count; i++) {
        char* obj = s_trmp2_spinners + i * TRMP2_SPINNER_SIZE;
        if (((TrampolineSpinner*)obj)->m_life_timer != 0) {
            trmp2_spinner_update(obj);
        }
    }
}
}

extern "C" {
void trmp2_spinner_update_matrices_all(void)
{
    int i;
    for (i = 0; i < s_trmp2_spinner_count; i++) {
        char* obj = s_trmp2_spinners + i * TRMP2_SPINNER_SIZE;
        if (((TrampolineSpinner*)obj)->m_life_timer != 0) {
            trmp2_spinner_update_matrix(obj);
        }
    }
}
}

void trmp2_spinner_set_model(void* raw)
{
    BMDFile* file = dExtSimpleModel_c::load_file(s_trmp2_star_model_file);
    ((dExtModel_c*)raw)->set_file(file, 1, -1);
}

extern "C" {
extern struct SpinnerSpeeds s_trmp2_spinner_speeds;
extern const u16 s_trmp2_spinner_colors[];
}

void trmp2_spinner_init(void* object, int value)
{
    TrampolineSpinner* spinner = (TrampolineSpinner*)object;
    struct SpinnerSpeeds t = s_trmp2_spinner_speeds;
    fx32 rnd = RAND_FX();
    int index;
    if (rnd < t.a) {
        index = 0;
    } else if (rnd < t.b) {
        index = 1;
    } else if (rnd < t.c) {
        index = 2;
    } else {
        index = 3;
    }
    spinner->m_model.set_emission_color(s_trmp2_spinner_colors[index]);
    int scale = value * TRMP2_ARROW_SCALE;
    spinner->m_life_timer = TRMP2_SPINNER_LIFE_FRAMES;
    if (scale > FX32_CONST(4.0)) {
        scale = FX32_CONST(4.0);
    }
    int size = scale + FX32_CONST(4.0);
    spinner->m_scale.x = size;
    spinner->m_scale.y = size;
    spinner->m_scale.z = size;
    spinner->m_pos.x = FX32_CONST(96);
    spinner->m_pos.y = FX32_CONST(256);
    spinner->m_pos.z = FX32_CONST(24);
    spinner->m_vel.x = -FX32_CONST(1.75);
    spinner->m_vel.y = -FX32_CONST(1.75);
    spinner->m_vel.z = 0;
    spinner->m_pos.x += (RAND_FX() - FX32_CONST(0.5)) * 0x40;
    spinner->m_vel.x -= RAND_FX() >> 1;
    spinner->m_vel.y -= RAND_FX() >> 1;
    spinner->m_model.set_diffuse_color(0);
    spinner->m_model.set_ambient_color(0);
}

void trmp2_spinner_update(char* raw)
{
    approach_linear2(SPINNER(raw)->m_life_timer, 0, 1);
    SPINNER(raw)->m_angle_z += DEG(5.625);
    VEC_Add(&SPINNER(raw)->m_pos, &SPINNER(raw)->m_vel, &SPINNER(raw)->m_pos);
}

extern "C" void trmp2_spinner_update_matrix(char* raw)
{
    matrix4_x3_from_translation(
            &g_scratch_mtx, SPINNER(raw)->m_pos.x, SPINNER(raw)->m_pos.y, SPINNER(raw)->m_pos.z
    );
    matrix4_x3_apply_in_place_to_rotation_z(&g_scratch_mtx, SPINNER(raw)->m_angle_z);
    SPINNER(raw)->m_model.mat4x3 = g_scratch_mtx;
    SPINNER(raw)->m_model.render(&SPINNER(raw)->m_scale);
}

TrampolineItem::~TrampolineItem()
{ }

ModelFileRefA s_trmp2_star_model_file(ASSET_MINI_STAR_BMD);

extern const short s_trmp2_wave3_motion_types[2] = { 2, 2 };
extern const short s_trmp2_wave3_angles[2] = { 0x4000, 0x4000 };
extern const short s_trmp2_wave3_item_types[2] = { 2, 2 };
extern const short s_trmp2_wave4_angles[3] = { 0, 0, 0 };
extern const short s_trmp2_wave4_motion_types[3] = { 3, 3, 3 };
extern const short s_trmp2_wave0_angles[3] = { 0x4000, 0x4000, 0x4000 };
extern const short s_trmp2_wave0_item_types[3] = { 2, 1, 2 };
extern const short s_trmp2_wave1_item_types[3] = { 2, 1, 2 };
extern const short s_trmp2_wave4_item_types[3] = { 1, 1, 1 };
extern const short s_trmp2_wave0_motion_types[3] = { 0, 0, 0 };
extern const short s_trmp2_wave1_motion_types[3] = { 0, 0, 0 };
extern const short s_trmp2_wave1_angles[3] = { 0x4000, 0x4000, 0x4000 };
extern const u16 s_trmp2_spinner_colors[4] = { 0x7fff, 0x03ff, 0x001f, 0x7c00 };
extern const short s_trmp2_wave2_angles[5] = { 0, 0, 0, 0, 0 };
extern const short s_trmp2_wave5_angles[5] = { -0x2000, -0x2000, -0x2000, -0x2000, -0x2000 };
extern const short s_trmp2_wave2_item_types[5] = { 2, 1, 2, 1, 0 };
extern const short s_trmp2_wave5_item_types[5] = { 2, 2, 2, 2, 2 };
extern const short s_trmp2_wave2_motion_types[5] = { 1, 1, 1, 1, 1 };
extern const short s_trmp2_wave5_motion_types[5] = { 0, 0, 0, 0, 0 };
extern const VecFx32 s_trmp2_wave3_positions[2] = { { 0x54000, 0x70000, 0x0 }, { -0x54000, 0x70000, 0x0 } };
extern const u16 s_trmp2_brush_pltt[16] = { 0x0000, 0x0000, 0x7fff, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
                                            0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000 };
extern const VecFx32 s_trmp2_wave0_positions[3]
        = { { 0x40000, 0x48000, 0x0 }, { 0x40000, 0xb0000, 0x0 }, { 0x40000, -0x30000, 0x0 } };
extern const VecFx32 s_trmp2_wave1_positions[3]
        = { { -0x40000, 0x48000, 0x0 }, { -0x40000, 0xb0000, 0x0 }, { -0x40000, -0x30000, 0x0 } };
extern const VecFx32 s_trmp2_wave4_positions[3]
        = { { -0x40000, 0x50000, 0x0 }, { 0x0, 0x88000, 0x0 }, { 0x40000, 0x50000, 0x0 } };
extern const VecFx32 s_trmp2_wave2_positions[5] = { { -0x38000, 0x30000, 0x0 },
                                                    { 0x40000, 0x48000, 0x0 },
                                                    { -0x38000, 0x60000, 0x0 },
                                                    { 0x40000, 0x78000, 0x0 },
                                                    { -0x48000, 0x90000, 0x0 } };
extern const VecFx32 s_trmp2_wave5_positions[5] = { { -0x3c000, 0x38000, 0x0 },
                                                    { -0x1e000, 0x56000, 0x0 },
                                                    { 0x0, 0x74000, 0x0 },
                                                    { 0x1e000, 0x92000, 0x0 },
                                                    { 0x3c000, 0xb0000, 0x0 } };
extern const VecFx32 s_trmp2_random_spawn_positions[11]
        = { { 0x0, 0xc0000, 0x0 },      { 0x0, 0x9a000, 0x0 },       { 0x0, 0x74000, 0x0 },
            { 0x0, 0x4e000, 0x0 },      { 0x0, 0x28000, 0x0 },       { -0x50000, 0x98000, 0x0 },
            { -0x50000, 0x3c000, 0x0 }, { -0x50000, -0x20000, 0x0 }, { 0x50000, 0x98000, 0x0 },
            { 0x50000, 0x3c000, 0x0 },  { 0x50000, -0x20000, 0x0 } };
extern const Trampoline2WaveDef s_trmp2_spawn_defs[6] = {
    { 3,
      s_trmp2_wave0_positions,
      s_trmp2_wave0_angles,
      s_trmp2_wave0_item_types,
      s_trmp2_wave0_motion_types },
    { 3,
      s_trmp2_wave1_positions,
      s_trmp2_wave1_angles,
      s_trmp2_wave1_item_types,
      s_trmp2_wave1_motion_types },
    { 5,
      s_trmp2_wave2_positions,
      s_trmp2_wave2_angles,
      s_trmp2_wave2_item_types,
      s_trmp2_wave2_motion_types },
    { 2,
      s_trmp2_wave3_positions,
      s_trmp2_wave3_angles,
      s_trmp2_wave3_item_types,
      s_trmp2_wave3_motion_types },
    { 3,
      s_trmp2_wave4_positions,
      s_trmp2_wave4_angles,
      s_trmp2_wave4_item_types,
      s_trmp2_wave4_motion_types },
    { 5, s_trmp2_wave5_positions, s_trmp2_wave5_angles, s_trmp2_wave5_item_types, s_trmp2_wave5_motion_types }
};

int s_trmp_any_on_ledge[8];
