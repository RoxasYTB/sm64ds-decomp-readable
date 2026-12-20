#define TRMP_NUM_MARIOS             4
#define TRMP_NUM_SCORE_POPUPS       5
#define TRMP_START_SCROLL_Y         0x20
#define TRMP_MAX_SCROLL_Y           0x50
#define TRMP_COMBO_PER_LEVEL        10
#define TRMP_BG2_CHAR_CLEAR_BYTES   0x4000
#define TRMP_BG3_CHAR_CLEAR_BYTES   0x6000
#define TRMP_DOOR_SWITCH_FRAMES     0x2d0
#define TRMP_DOOR_BLINK_START       60
#define TRMP_DOOR_BLINK_FRAMES      10
#define TRMP_SCROLL_HOLD_FRAMES     120
#define TRMP_MARIO_INTERVAL_FRAMES  360
#define TRMP_MARIO_INTERVAL_SPEEDUP 180
#define TRMP_LEVELS_PER_HEIGHT_CYCLE 5
#define TRMP_STROKE_COLOUR          2
#define TRMP_STROKE_WIDTH           0xc
#define TRMP_STROKE_WIDTH_FINE      4
#define TRMP_DRAG_SOUND_TRACK       2
#define TRMP_SCROLL_SPEED           2
#define TRMP_SIGN_PRIORITY          2
#define TRMP_BRUSH_ROW_BYTES        4
#define TRMP_TILE_COORD_MASK        7
#define TRMP_PIXEL_MASK             0xf
#define TRMP_MAX_LIVES              3
#define TRMP_LIFE_ICON_X            0x6e
#define TRMP_LIFE_ICON_STEP         0x12
#define TRMP_LIFE_ICON_Y            12
#define TRMP_SIGN_X                 240
#define TRMP_SIGN_ABOVE_ARROW       32
#define TRMP_BG_PLTT_OFFSET         0x1a0
#define TRMP_PLTT_BYTES             0x60
#define TRMP_BRUSH_LAYER            3
#define TRMP_TOP_SCREEN_Y_OFFSET    0x10
#define TRMP_BLEND_EV               0x10
#define TRMP_PHASE_FRAMES           90
#define TRMP_PLAY_START_FRAMES      30
#define TRMP_EXIT_WAIT_FRAMES       180
#define TRMP_PROMPT_COMBO           3
#define TRMP_FULL_COMBO             5
#define TRMP_MIN_MARIOS             3
#define TRMP_ARROW_REST_X           0x20
#define TRMP_BG2_BASE_Y             0xc0
#define TRMP_EDGE_LEFT              0x24
#define TRMP_EDGE_RIGHT             0xd4
#define TRMP_BRUSH_SCREEN_TILES     768
#define TRMP_BRUSH_PLTT_OFFSET      0xe0
#define TRMP_BRUSH_PLTT_BYTES       0x20
#define TRMP_SCREEN_W               0x100
#define TRMP_SCREEN_H               0xc0
#define TRMP_POPUP_LIFE_FRAMES      0x80
#define TRMP_ROW_MARKER_X           208
#define TRMP_ROW_MARKER_DY          8

#include "engine/display/fader_brightness.h"
#include "nitro/hw/io_registers.h"
#include "engine/math/approach.h"
#include "engine/math/calc.h"
#include "nitro/gx/gx_3d_engine.h"
#include "nitro/fx/fx_coprocessor.h"

enum DSMgTrampolineAssetId {
    ASSET_D_2D_MG_BG_TRAMPOLINE_NCG_BIN = 0x00a5,
    ASSET_D_2D_MG_BG_TRAMPOLINE_NCL_BIN = 0x00a6,
    ASSET_D_2D_MG_BG_TRAMPOLINE_NSC_BIN = 0x00a7,
    ASSET_D_2D_MG_TRAMPOLINE_NCL_BIN = 0x0108
};

#include "minigame/trampoline_time.h"
#include "minigame/trampoline_score_popup.h"
#include "minigame/trampoline_line.h"
#include "game/actor/spawn_params.h"
#include "base_types.h"
#include "engine/render/sprite_attributes.h"
#include "nitro/gx/gx_2d.h"
#include "audio/sound_player.h"
#include "game/player/player_controls.h"
#include "nitro/fx/fx_types.h"
#include "engine/math/course_random.h"
#include "game/game_decls.h"
#include "engine/math/vector_2d.h"
#include "minigame/trampoline_shared.h"
#include "nitro/gx/gx_background_control.h"
#include "nitro/gx/gx_vram_load.h"
#include "nitro/mi/mi_memory_ops.h"
#include "audio/sound_ids.h"
extern const s16 FX_SinCosTable_[];
extern "C" void mg_render_sprite_both(OamEntry* a0, int, int, int, int);
extern "C" void draw_oam_sprite(OamEntry* attr, int, int, Mat2x2* mtx);
extern "C" void render_oam_main_screen(OamEntry* oam, int, int, int, int);
extern "C" void mg_commit_records(void);
extern "C" s32 get_game_language(void);

extern const int s_trmp_row_screen_y[2] = { -48, 120 };

OamEntry s_trmp_row_marker_oam[1] = { { 0x00f0, 0x81f0, 0x101c, 0xffff } };
OamEntry* s_trmp_row_marker_sprite = s_trmp_row_marker_oam;
void trmp_fx_link(TrampolineScorePopup* entry);

extern TrampolineScorePopup* s_trmp_fx_list;

extern int s_trmp_fx_count;

extern TrampolineScorePopup* s_trmp_fx_pool;

extern int s_trmp_brush_word[];

extern const unsigned char s_trmp_brush_pltt[32] = {
    0x00, 0x00, 0x00, 0x00, 0xff, 0x7f, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};

extern dFdBrightness_c* g_scene_fader;

int s_trmp_touch_blocked = 1;
extern "C" {
void set_bg2_offset(int a, int b);
}

extern unsigned char g_main_screen_layers;
struct OamEntry;

struct Mat2x2;
extern int screen_x_to_pan(int a);

extern int sound_keep_looping_with_track_params(
        int reg_id, int seq_arc_no, int index, int flags, int volume, int pitch, int pan, short fade_frames
);

extern short s_trmp_goal_row[];

extern int s_trmp_combo_count;

extern int s_trmp3_d_lives;

extern int s_trmp_marios_in_play;

extern int s_trmp_any_on_ledge[];
void trmp_line_update_all(void);
void trmp_line_create_start_line_t1(void);

extern s16 s_trmp_intro_from_x;

extern s16 s_trmp_start_touch_x;

extern s16 s_trmp_start_touch_y;
extern "C" {
extern void* load_file(int handle);

extern void decompress_lz16(void* src, void* dst);
}

extern "C" void deallocate(void* ptr);

extern int s_trmp_ncg_by_language[];

extern "C" void initialise_vram_globals(void);

extern "C" int trmp3_d_mario_init_pool(unsigned char* pool, int count);
void trmp_fx_init_pool(TrampolineScorePopup* records, int count);
void trmp_line_load_textures(void);
extern "C" void trmp3_d_mario_reset_all(unsigned int n, int spawn_height);
void trmp_fx_clear_all(void);

extern "C" void play_bank2_at_screen_x(int, int);
void trmp_fx_update_all(void);
void trmp_fx_draw_all(void);
OamEntry s_trmp_door_sign_sprite0[1] = { { 0x40fc, 0x01f8, 0x1078, 0xffff } };
OamEntry s_trmp_door_sign_sprite1[1] = { { 0x40fc, 0x01f8, 0x107a, 0xffff } };
OamEntry* s_trmp_door_sign_sprites[] = { s_trmp_door_sign_sprite0, s_trmp_door_sign_sprite1 };

OamEntry s_trmp_arrow_oam[3] = {
    { 0x00e0, 0x81f0, 0x1014, 0x0000 },
    { 0x4000, 0x81f0, 0x1018, 0x0000 },
    { 0x4010, 0x41f0, 0x1058, 0xffff },
};
OamEntry* s_trmp_arrow_sprite = s_trmp_arrow_oam;
extern "C" void trmp3_d_mario_draw_all(void);
void trmp_line_draw_all(void);
dScMgTrampoline_c* d_sc_mg_trampoline_c_class_init(void);

OamEntry s_trmp_puff_german_sprite1[3] = {
    { 0x40f8, 0x81d8, 0x0002, 0x0000 },
    { 0x40f8, 0x81f8, 0x0006, 0x0000 },
    { 0x00f8, 0x4018, 0x0040, 0xffff },
};
OamEntry s_trmp_puff_german_sprite2[3] = {
    { 0x40f8, 0x81d8, 0x0002, 0x0000 },
    { 0x40f8, 0x81f8, 0x0006, 0x0000 },
    { 0x00f8, 0x4018, 0x0044, 0xffff },
};
OamEntry s_trmp_puff_italian_sprite1[3] = {
    { 0x40f8, 0x81d8, 0x0082, 0x0000 },
    { 0x40f8, 0x81f8, 0x0086, 0x0000 },
    { 0x00f8, 0x4018, 0x0040, 0xffff },
};
OamEntry s_trmp_puff_french_sprite1[3] = {
    { 0x40f8, 0x81d8, 0x0002, 0x0000 },
    { 0x40f8, 0x81f8, 0x0006, 0x0000 },
    { 0x00f8, 0x4018, 0x0040, 0xffff },
};
OamEntry s_trmp_puff_english_sprite0[3] = {
    { 0x00f8, 0x4018, 0x0000, 0x0000 },
    { 0x40f8, 0x81d8, 0x0002, 0x0000 },
    { 0x40f8, 0x81f8, 0x0006, 0xffff },
};
OamEntry s_trmp_puff_french_sprite0[3] = {
    { 0x40f8, 0x81d8, 0x0002, 0x0000 },
    { 0x40f8, 0x81f8, 0x0006, 0x0000 },
    { 0x00f8, 0x4018, 0x0000, 0xffff },
};
OamEntry s_trmp_puff_french_sprite2[3] = {
    { 0x40f8, 0x81d8, 0x0002, 0x0000 },
    { 0x40f8, 0x81f8, 0x0006, 0x0000 },
    { 0x00f8, 0x4018, 0x0044, 0xffff },
};
OamEntry s_trmp_puff_spanish_sprite2[3] = {
    { 0x40f8, 0x81e8, 0x0082, 0x0000 },
    { 0x40f8, 0x8008, 0x0086, 0x0000 },
    { 0x00f8, 0x41d8, 0x0044, 0xffff },
};
OamEntry s_trmp_puff_spanish_sprite1[3] = {
    { 0x40f8, 0x81e8, 0x0082, 0x0000 },
    { 0x40f8, 0x8008, 0x0086, 0x0000 },
    { 0x00f8, 0x41d8, 0x0040, 0xffff },
};
OamEntry s_trmp_puff_english_sprite2[3] = {
    { 0x00f8, 0x4018, 0x0044, 0x0000 },
    { 0x40f8, 0x81d8, 0x0002, 0x0000 },
    { 0x40f8, 0x81f8, 0x0006, 0xffff },
};
OamEntry s_trmp_puff_spanish_sprite0[3] = {
    { 0x40f8, 0x81e8, 0x0002, 0x0000 },
    { 0x40f8, 0x8008, 0x0006, 0x0000 },
    { 0x00f8, 0x41d8, 0x0000, 0xffff },
};
OamEntry s_trmp_puff_german_sprite0[3] = {
    { 0x40f8, 0x81d8, 0x0002, 0x0000 },
    { 0x40f8, 0x81f8, 0x0006, 0x0000 },
    { 0x00f8, 0x4018, 0x0000, 0xffff },
};
OamEntry s_trmp_puff_english_sprite1[3] = {
    { 0x40f8, 0x81d8, 0x0002, 0x0000 },
    { 0x40f8, 0x81f8, 0x0006, 0x0000 },
    { 0x00f8, 0x4018, 0x0040, 0xffff },
};
OamEntry s_trmp_puff_italian_sprite0[3] = {
    { 0x40f8, 0x81d8, 0x0002, 0x0000 },
    { 0x40f8, 0x81f8, 0x0006, 0x0000 },
    { 0x00f8, 0x4018, 0x0000, 0xffff },
};
OamEntry s_trmp_puff_italian_sprite2[3] = {
    { 0x40f8, 0x81d8, 0x0082, 0x0000 },
    { 0x40f8, 0x81f8, 0x0086, 0x0000 },
    { 0x00f8, 0x4018, 0x0044, 0xffff },
};

OamEntry* s_trmp_puff_italian[3]
        = { s_trmp_puff_italian_sprite0, s_trmp_puff_italian_sprite1, s_trmp_puff_italian_sprite2 };
OamEntry* s_trmp_puff_german[3]
        = { s_trmp_puff_german_sprite0, s_trmp_puff_german_sprite1, s_trmp_puff_german_sprite2 };
OamEntry* s_trmp_puff_english[3]
        = { s_trmp_puff_english_sprite0, s_trmp_puff_english_sprite1, s_trmp_puff_english_sprite2 };
OamEntry* s_trmp_puff_spanish[3]
        = { s_trmp_puff_spanish_sprite0, s_trmp_puff_spanish_sprite1, s_trmp_puff_spanish_sprite2 };
OamEntry* s_trmp_puff_french[3]
        = { s_trmp_puff_french_sprite0, s_trmp_puff_french_sprite1, s_trmp_puff_french_sprite2 };

extern OamEntry* s_mg_text_sprites_english[];

extern OamEntry* s_mg_text_sprites_spanish[];

extern OamEntry* s_mg_text_sprites_french[];

extern OamEntry* s_mg_text_sprites_german[];

extern OamEntry* s_mg_text_sprites_italian[];

BaseSpawnInfo<dScMgTrampoline_c> g_profile_mg_trampoline = {
    d_sc_mg_trampoline_c_class_init,
    0x180,
    0x180,
};

int s_trmp_ncg_by_language[] = { 0x107, 0x109, 0x104, 0x105, 0x106 };

OamEntry** s_trmp_text_sprites_by_language[] = { s_mg_text_sprites_english,
                                                s_mg_text_sprites_spanish,
                                                s_mg_text_sprites_french,
                                                s_mg_text_sprites_german,
                                                s_mg_text_sprites_italian };

OamEntry** s_trmp_puff_x_by_language[] = {
    s_trmp_puff_english, s_trmp_puff_spanish, s_trmp_puff_french, s_trmp_puff_german, s_trmp_puff_italian
};

TrampolineScorePopup::TrampolineScorePopup()
{ }

dScMgTrampoline_c* d_sc_mg_trampoline_c_class_init(void)
{
    return new dScMgTrampoline_c;
}

void dScMgTrampoline_c::init_display()
{
    void *bg_char, *bg_scr, *bg_pltt, *obj_char, *obj_pltt;
    volatile u16 fill;

    bg_char = load_file(ASSET_D_2D_MG_BG_TRAMPOLINE_NCG_BIN);
    bg_scr = load_file(ASSET_D_2D_MG_BG_TRAMPOLINE_NSC_BIN);
    bg_pltt = load_file(ASSET_D_2D_MG_BG_TRAMPOLINE_NCL_BIN);
    obj_char = load_file(s_trmp_ncg_by_language[get_game_language()]);
    obj_pltt = load_file(ASSET_D_2D_MG_TRAMPOLINE_NCL_BIN);

    G2_SetBG2Priority(2);
    G2_SetBG2ControlText(
            GX_BG_SCRSIZE_TEXT_256x512, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x8800, GX_BG_CHARBASE_0x10000
    );
    G2_BG2Mosaic(0);

    {
        char* dst = (char*)G2_GetBG2CharPtr();
        fill = 0;
        MIi_CpuClear16(fill, dst, TRMP_BG2_CHAR_CLEAR_BYTES);
    }
    decompress_lz16(bg_char, ((char*)G2_GetBG2CharPtr() + TRMP_BG2_CHAR_CLEAR_BYTES));
    decompress_lz16(bg_scr, (void*)G2_GetBG2ScrPtr());
    GX_LoadBGPltt(bg_pltt, TRMP_BG_PLTT_OFFSET, TRMP_PLTT_BYTES);

    G2_SetBG3Priority(1);
    G2_SetBG3ControlText(
            GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x9800, GX_BG_CHARBASE_0x18000
    );
    G2_BG3Mosaic(0);

    decompress_lz16(obj_char, G2_GetOBJCharPtr());
    GX_LoadOBJPltt(obj_pltt, 0, TRMP_PLTT_BYTES);

    deallocate(bg_char);
    deallocate(bg_scr);
    deallocate(bg_pltt);
    deallocate(obj_char);
    deallocate(obj_pltt);

    init_brush(TRMP_BRUSH_LAYER);
}

s32 dScMgTrampoline_c::init_resources()
{
    s32 fov;

    this->m_scroll_y = TRMP_START_SCROLL_Y;
    this->m_scroll_target_y = this->m_scroll_y;
    init_display();
    g_main_screen_layers = DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG2 | DISPLAY_LAYER_BG3 | DISPLAY_LAYER_OBJ;
    G3X_SetFog(false, 0, 2, 0x1000);
    REG_DISP3DCNT = (REG_DISP3DCNT & ~0x3000) | 8;
    initialise_vram_globals();
    G2_SetBG0Priority(1);
    fov = FX_Div(FX32_CONST(192), FX_SinCosTable_[128 * 2]);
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
    if (trmp3_d_mario_init_pool((unsigned char*)m_marios, TRMP_NUM_MARIOS) == 0)
        return 0;
    m_score_popups->trmp_fx_init_pool(TRMP_NUM_SCORE_POPUPS);
    TrampolineLine::load_textures();
    mg_set_top_screen_y_offset(TRMP_TOP_SCREEN_Y_OFFSET);
    start_round(-1);
    return 1;
}
void trmp_line_clear_all(u32);

extern Vec2S g_short2_zero;

void dScMgTrampoline_c::start_round(int)
{
    volatile unsigned short fill;
    int height_mix;

    G2_SetBlendAlpha(1, 0x3e, TRMP_BLEND_EV, TRMP_BLEND_EV);

    m_touch_start = g_short2_zero;
    m_touch = g_short2_zero;

    s_trmp_any_on_ledge[0] = 0;
    m_level = 0;
    if (m_level > FX32_CONST(2.4409179688))
        m_level = FX32_CONST(2.4409179688);

    height_mix = (((s32)m_level % TRMP_LEVELS_PER_HEIGHT_CYCLE) << 12) / (TRMP_LEVELS_PER_HEIGHT_CYCLE - 1);
    m_scroll_y = FX_MUL(FX32_ONE - height_mix, TRMP_START_SCROLL_Y) + FX_MUL(height_mix, TRMP_MAX_SCROLL_Y);
    m_scroll_target_y = m_scroll_y;
    m_scroll_hold_timer = 0;
    trmp3_d_mario_reset_all(m_level, m_scroll_y);

    TrampolineLine::clear_all(m_level);
    trmp_fx_clear_all();
    puff_clear_all(0, s_trmp_puff_x_by_language[get_game_language()]);

    m_door_mark.hide();

    m_input_enabled = 0;
    m_round_over = 0;
    m_door_switch_timer = RAND_FX_SCALE(TRMP_DOOR_SWITCH_FRAMES) + TRMP_DOOR_SWITCH_FRAMES;
    m_door_blink_timer = 0;
    m_door_blink_phase = 1;
    m_arrow1_x = 0;
    m_arrow2_x = 0;

    set_door_side(0);

    {
        char* dst = (char*)G2_GetBG3CharPtr();
        fill = 0;
        MIi_CpuClear16(fill, dst, TRMP_BG3_CHAR_CLEAR_BYTES);
    }

    begin_intro();
}

int dScMgTrampoline_c::can_end_state(int)
{
    puff_clear_all(0, s_trmp_puff_x_by_language[get_game_language()]);
    return 1;
}

void dScMgTrampoline_c::begin_intro()
{
    short start_x;
    short start_y;

    m_timer = TRMP_PHASE_FRAMES;
    start_x = s_trmp_start_touch_x;
    m_touch_start.x = start_x;
    start_y = s_trmp_start_touch_y;
    m_touch_start.y = start_y;
    m_touch.x = start_x;
    m_touch.y = start_y;
    m_drag_sound_handle = 0;
    m_state = &dScMgTrampoline_c::run_intro;
}

void dScMgTrampoline_c::run_intro()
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
            MIi_CpuClear16(fill, (char*)dst, TRMP_BG3_CHAR_CLEAR_BYTES);
        }

        TrampolineLine::create_start_line_t1();
        play_bank2_at_screen_x(NCS_SE_MGS_TRPOL2, FX32_CONST(8));
        begin_play();
        return;
    }

    {
        int t = FX_Div(counter << 12, FX32_CONST(90));

        volatile s16 prev_x = m_touch.x;
        volatile s16 prev_y = m_touch.y;
        int pen_x = s_trmp_start_touch_x * t + s_trmp_intro_from_x * (FX32_CONST(1.0) - t);

        m_touch.x = (s16)(pen_x >> 12);
        m_touch.y = s_trmp_start_touch_y;

        m_touch.y += ((RAND_FX() - FX32_CONST(0.5)) << 2) >> 12;

        mg_draw_line(prev_x, prev_y, m_touch.x, m_touch.y, TRMP_STROKE_COLOUR, TRMP_STROKE_WIDTH);

        m_drag_sound_handle = sound_keep_looping_with_track_params(
                m_drag_sound_handle,
                NCS_SEQARC_SYSTEM,
                NCS_SE_MGS_MAKETRP,
                TRMP_DRAG_SOUND_TRACK,
                0,
                screen_x_to_pan(pen_x),
                0,
                0
        );
    }
}

void dScMgTrampoline_c::begin_play()
{
    m_timer = TRMP_PLAY_START_FRAMES;
    m_input_enabled = 1;
    m_door_mark.show(m_door_side);
    m_drag_sound_handle = 0;
    Audio::play_bank2_2_d(NCS_SE_MGS_GOLDOR);
    m_state = &dScMgTrampoline_c::run_play;
}

void dScMgTrampoline_c::update_scroll()
{
    int level = s_trmp_combo_count / TRMP_COMBO_PER_LEVEL;
    int old_level = m_level;
    trmp3_d_mario_set_spawn_height(m_scroll_y);
    trmp3_d_mario_set_tuning((level << 8) + FX32_CONST(1));
    if (old_level != level) {
        m_level = level;
        if (m_level > FX32_CONST(2.4409179688))
            m_level = FX32_CONST(2.4409179688);
        if (m_scroll_target_y < DEG(0.44)) {
            m_scroll_hold_timer = TRMP_SCROLL_HOLD_FRAMES;
            Audio::play_bank2_2_d(NCS_SE_MGS_TGRNDUP);
        }
    }
    if (approach_linear(m_scroll_hold_timer, 0, 1) != 0) {
        if (m_scroll_y == m_scroll_target_y) {
            int target;
            m_scroll_target_y = (level << 3) + FX32_CONST(0.0078125);
            target = m_scroll_target_y;
            if (target > TRMP_MAX_SCROLL_Y)
                target = TRMP_MAX_SCROLL_Y;
            m_scroll_target_y = target;
        }
        approach_linear(m_scroll_y, m_scroll_target_y, TRMP_SCROLL_SPEED);
        m_scroll_offset_y = 0;
    } else {
        m_scroll_offset_y = (m_scroll_hold_timer & 2) >> 1;
    }
}

void dScMgTrampoline_c::run_play()
{
    int old_combo = s_trmp_combo_count;
    TrampolineLine::update_all();
    trmp3_d_mario_update_all();
    if (s_trmp_combo_count > old_combo) {
        if (s_trmp_combo_count == TRMP_PROMPT_COMBO)
            m_prompt_enabled = 0;
    }
    update_scroll();

    if (s_trmp3_d_lives == 0) {
        m_input_enabled = 0;
        begin_results();
    } else {
        if (approach_linear(m_timer, 0, 1)) {
            if (s_trmp_combo_count >= TRMP_FULL_COMBO || s_trmp_marios_in_play < TRMP_MIN_MARIOS) {
                int i;
                for (i = 0; i < TRMP_NUM_MARIOS; i++) {
                    if (trmp3_d_mario_is_offstage(&m_marios[i])) {
                        m_marios[i].trmp3_d_mario_enter_walk_in();
                        break;
                    }
                }
            }
            m_timer = TRMP_MARIO_INTERVAL_FRAMES;
            {
                int speed_up = s_trmp_combo_count * 2;
                if (speed_up > TRMP_MARIO_INTERVAL_SPEEDUP)
                    speed_up = TRMP_MARIO_INTERVAL_SPEEDUP;
                m_timer -= speed_up;
            }
        }
    }

    if (s_trmp_any_on_ledge[0] == 0) {
        if (approach_linear2(m_door_switch_timer, 0, 1)) {
            if (get_door_side()) {
                set_door_side(0);
                m_door_mark.show(m_door_side);
            } else {
                set_door_side(1);
                m_door_mark.show(m_door_side);
            }
            Audio::play_bank2_2_d(NCS_SE_MGS_GOLDOR);
            {
                unsigned int rnd = random_int_internal(&g_actor_rng.value) & 0x7fffffff;
                int scaled = (rnd >> 19) * TRMP_DOOR_SWITCH_FRAMES;
                m_door_switch_timer = (s16)((scaled >> 12) + TRMP_DOOR_SWITCH_FRAMES);
                m_door_blink_timer = 0;
                m_door_blink_phase = 1;
            }
        }
    }

    if (m_door_switch_timer <= TRMP_DOOR_BLINK_START) {
        if (approach_linear2(m_door_blink_timer, 0, 1)) {
            m_door_blink_timer = TRMP_DOOR_BLINK_FRAMES;
            if (m_door_blink_phase != 0)
                m_door_blink_phase = 0;
            else
                m_door_blink_phase = 1;
        }
    }

    if (m_door_side != 0) {
        approach_linear(m_arrow1_x, 0, 1);
        approach_linear(m_arrow2_x, TRMP_ARROW_REST_X, 1);
    } else {
        approach_linear(m_arrow1_x, TRMP_ARROW_REST_X, 1);
        approach_linear(m_arrow2_x, 0, 1);
    }
}

void dScMgTrampoline_c::begin_results()
{
    trmp3_d_mario_start_all();
    m_timer = TRMP_PHASE_FRAMES;
    m_state = &dScMgTrampoline_c::state_results;
}

void dScMgTrampoline_c::state_results()
{
    trmp3_d_mario_update_all();
    if (approach_linear(m_timer, 0, 1) == 0)
        return;
    if (trmp3_d_mario_count_finished() == 0)
        return;
    mg_set_shared_state(MG_STATE_GAME_OVER);
    m_prompt_enabled = 0;
    m_timer = TRMP_EXIT_WAIT_FRAMES;
    m_state = &dScMgTrampoline_c::state_wait_exit;
}

void dScMgTrampoline_c::state_wait_exit()
{
    int slot, tapped;
    m_timer -= 1;
    if (m_timer != 0) {
        slot = g_active_player_slot;
        tapped = 0;
        if (g_touch_info[slot].held != 0 && g_touch_info[slot].edge != 0)
            tapped = 1;
        if (tapped == 0)
            return;
    }
    {
        int dst;
        volatile u16 fill;
        dst = (int)G2_GetBG3CharPtr();
        fill = 0;
        MIi_CpuClear16(fill, (char*)dst, TRMP_BG3_CHAR_CLEAR_BYTES);
    }
    m_round_over = 1;
    m_state = &dScMgTrampoline_c::state_done;
}

void dScMgTrampoline_c::state_done()
{ }

s16 dScMgTrampoline_c::get_door_side()
{
    return m_door_side;
}

void dScMgTrampoline_c::set_door_side(short value)
{
    s_trmp_goal_row[0] = value;
    m_door_side = value;
}

void dScMgTrampoline_c::update_touch_input()
{
    int slot;
    int edge;

    if (m_input_enabled == 0) {
        m_touching = 0;
        return;
    }

    slot = g_active_player_slot;
    edge = (g_touch_info[slot].held != 0 && g_touch_info[slot].edge != 0);
    if (edge) {
        m_touch.x = g_touch_info[slot].x;
        m_touch_start.x = m_touch.x;
        m_touch.y = g_touch_info[slot].y;
        m_touch_start.y = m_touch.y;
        m_touching = 1;
        m_drag_sound_handle = 0;
    }

    if (m_touching != 1)
        return;

    slot = g_active_player_slot;
    if (g_touch_info[slot].held != 0) {
        mg_draw_line(
                m_touch.x,
                m_touch.y,
                g_touch_info[slot].x,
                g_touch_info[slot].y,
                TRMP_STROKE_COLOUR,
                TRMP_STROKE_WIDTH_FINE
        );
        slot = g_active_player_slot;
        m_touch.x = g_touch_info[slot].x;
        m_touch.y = g_touch_info[slot].y;
        m_drag_sound_handle = sound_keep_looping_with_track_params(
                m_drag_sound_handle,
                NCS_SEQARC_SYSTEM,
                NCS_SE_MGS_MAKETRP,
                TRMP_DRAG_SOUND_TRACK,
                0,
                screen_x_to_pan(m_touch.x << 12),
                0,
                0
        );
    } else {
        edge = (g_touch_info[slot].held == 0 && g_touch_info[slot].edge != 0);
        if (edge != 0) {
            m_touch_released = 1;
        }
    }
}

s32 dScMgTrampoline_c::behavior()
{
    int saved = s_trmp_combo_count;
    trmp_fx_update_all();
    (this->*m_state)();
    update_touch_input();
    m_door_mark.refresh_frame();
    if (saved != s_trmp_combo_count)
        mg_submit_score(s_trmp_combo_count);
    return 1;
}

s32 dScMgTrampoline_c::render()
{
    int lives;
    int icon_x;
    int i;
    int side;
    int door0_frame, door1_frame;
    int row_y;

    m_door_mark.render(m_scroll_y);
    trmp_fx_draw_all();

    if (m_draw_sub_screen == 1) {
        lives = s_trmp3_d_lives;
        icon_x = TRMP_LIFE_ICON_X;
        for (i = 0; i < TRMP_MAX_LIVES; i++) {
            if (i >= lives) {
                int language = get_game_language();
                draw_oam_sprite(s_trmp_text_sprites_by_language[language][1], icon_x, TRMP_LIFE_ICON_Y, 0);
            } else {
                render_oam_main_screen(s_trmp_life_icon_sprite, icon_x, TRMP_LIFE_ICON_Y, -1, -1);
            }
            icon_x += TRMP_LIFE_ICON_STEP;
        }
    }

    mg_draw_top_right_counter(s_trmp_combo_count, 4);

    side = m_door_side;
    door0_frame = 1;
    door1_frame = 1;
    if (side == 0) {
        if (m_door_blink_phase != 0)
            door0_frame = 0;
    }
    if (side != 0) {
        if (m_door_blink_phase != 0)
            door1_frame = 0;
    }

    row_y = s_trmp_row_screen_y[0] - (m_scroll_y + m_scroll_offset_y);
    mg_render_sprite_both(s_trmp_arrow_sprite, m_arrow1_x + TRMP_SIGN_X, row_y, -1, TRMP_SIGN_PRIORITY);
    mg_render_sprite_both(
            s_trmp_door_sign_sprites[door0_frame],
            TRMP_SIGN_X,
            row_y - TRMP_SIGN_ABOVE_ARROW,
            -1,
            TRMP_SIGN_PRIORITY
    );

    row_y = s_trmp_row_screen_y[1] - (m_scroll_y + m_scroll_offset_y);
    mg_render_sprite_both(s_trmp_arrow_sprite, m_arrow2_x + TRMP_SIGN_X, row_y, -1, TRMP_SIGN_PRIORITY);
    mg_render_sprite_both(
            s_trmp_door_sign_sprites[door1_frame],
            TRMP_SIGN_X,
            row_y - TRMP_SIGN_ABOVE_ARROW,
            -1,
            TRMP_SIGN_PRIORITY
    );

    if (m_round_over == 0) {
        trmp3_d_mario_draw_all();
        TrampolineLine::draw_all();
    }
    return 1;
}

s32 dScMgTrampoline_c::cleanup_resources()
{
    mg_commit_records();
    return 1;
}

int dScMgTrampoline_c::on_graph_callback2()
{
    if (!dScMgD3DBase_c::on_graph_callback2())
        return 0;
    if (m_menu_open == 0) {
        if (m_draw_sub_screen == 0) {
            g_main_screen_layers &= ~DISPLAY_LAYER_BG3;
            set_bg2_offset(0, m_scroll_y + m_scroll_offset_y);
            G2_SetBG2Offset(0, m_scroll_y + m_scroll_offset_y);
        } else {
            g_main_screen_layers |= DISPLAY_LAYER_BG3;
            set_bg2_offset(0, m_scroll_y + DEG(1.0546875) + m_scroll_offset_y + mg_get_top_screen_y_offset());
            G2_SetBG2Offset(
                    0, m_scroll_y + TRMP_BG2_BASE_Y + m_scroll_offset_y + mg_get_top_screen_y_offset()
            );
        }
    }
    return 1;
}

int dScMgTrampoline_c::on_graph_callback3()
{
    return dScMgD3DBase_c::on_graph_callback3() != 0;
}

int dScMgTrampoline_c::on_graph_callback0()
{
    volatile u16 fill;
    Vec2S from;
    Vec2S to;
    s16 start_x;
    int dst;

    if (!dScMgBase_c::on_graph_callback0())
        return 0;

    if (g_scene_fader->is_at_start()) {
        s_trmp_touch_blocked = 0;
    } else if (g_scene_fader->is_between_start_and_end()) {
        s_trmp_touch_blocked = 1;
    }

    if (s_trmp_touch_blocked != 0)
        return 0;

    if (m_menu_open != 0)
        return 0;

    if (m_touch_released != 0) {
        start_x = m_touch_start.x;
        if ((start_x < TRMP_EDGE_LEFT && m_touch.x < TRMP_EDGE_LEFT)
            || (start_x > TRMP_EDGE_RIGHT && m_touch.x > TRMP_EDGE_RIGHT)) {
            sound_play_bank2_2_d(NCS_SE_SYS_BUZZER);
        } else {
            from = m_touch_start;
            to = m_touch;
            if (TrampolineLine::create(&from.x, &to.x)) {
                play_bank2_at_screen_x(NCS_SE_MGS_TRPOL2, (m_touch_start.x + m_touch.x) << 11);
            } else {
                sound_play_bank2_2_d(NCS_SE_SYS_BUZZER);
            }
        }
        dst = (int)G2_GetBG3CharPtr();
        fill = 0;
        MIi_CpuClear16(fill, (char*)dst, TRMP_BG3_CHAR_CLEAR_BYTES);
        m_touching = 0;
        m_touch_released = 0;
    }
    return 1;
}

void dScMgTrampoline_c::init_brush(int layer)
{
    volatile unsigned short t0;
    volatile unsigned short t1;
    int tile = 0x7000;
    char* scr_ptr;
    char* char_ptr;
    int i;

    m_brush_on_main = 1;
    m_brush_layer = layer;

    switch (m_brush_layer) {
        case MG_BRUSH_BG0:
            scr_ptr = (char*)G2_GetBG0ScrPtr();
            char_ptr = (char*)G2_GetBG0CharPtr();
            break;
        case MG_BRUSH_BG1:
            scr_ptr = (char*)G2_GetBG1ScrPtr();
            char_ptr = (char*)G2_GetBG1CharPtr();
            break;
        case MG_BRUSH_BG2:
            scr_ptr = (char*)G2_GetBG2ScrPtr();
            char_ptr = (char*)G2_GetBG2CharPtr();
            break;
        case MG_BRUSH_BG3:
            scr_ptr = (char*)G2_GetBG3ScrPtr();
            char_ptr = (char*)G2_GetBG3CharPtr();
            break;
        default:
            return;
    }

    for (i = 0; i < TRMP_BRUSH_SCREEN_TILES; i++) {
        t0 = tile;
        MIi_CpuClear16(t0, scr_ptr, sizeof(u16));
        tile = (unsigned short)(tile + 1);
        scr_ptr += sizeof(u16);
    }

    t1 = 0;
    MIi_CpuClear16(t1, char_ptr, TRMP_BG3_CHAR_CLEAR_BYTES);
    GX_LoadBGPltt(s_trmp_brush_pltt, TRMP_BRUSH_PLTT_OFFSET, TRMP_BRUSH_PLTT_BYTES);
}

#pragma opt_loop_invariants off

void dScMgTrampoline_c::paint_square(int cx, int cy, int colour, int size)
{
    int half;
    int left;
    int inner;
    int x;
    int* addr;
    int i;
    int y;

    half = size / 2;
    inner = 0;
    if (inner < size) {
        y = cy - half;
        left = cx - half;
        do {
            for (i = 0; i < size; i++) {
                x = i + left;
                if (x >= 0 && x < TRMP_SCREEN_W) {
                    if (y >= 0 && y < TRMP_SCREEN_H) {
                        void* char_base;
                        switch (m_brush_layer) {
                            case MG_BRUSH_BG0:
                                char_base = G2_GetBG0CharPtr();
                                break;
                            case MG_BRUSH_BG1:
                                char_base = G2_GetBG1CharPtr();
                                break;
                            case MG_BRUSH_BG2:
                                char_base = G2_GetBG2CharPtr();
                                break;
                            case MG_BRUSH_BG3:
                                char_base = (void*)G2_GetBG3CharPtr();
                                break;
                            default:
                                return;
                        }

                        addr = (int*)((char*)char_base + ((x / 8) + (y / 8) * 32) * 32
                                      + (y & TRMP_TILE_COORD_MASK) * 4);

                        MIi_CpuCopy32(addr, s_trmp_brush_word, TRMP_BRUSH_ROW_BYTES);
                        s_trmp_brush_word[0]
                                = (s_trmp_brush_word[0]
                                   & (-1 ^ (TRMP_PIXEL_MASK << ((x & TRMP_TILE_COORD_MASK) * 4))))
                                | (colour << ((x & TRMP_TILE_COORD_MASK) * 4));
                        MIi_CpuCopy32(s_trmp_brush_word, addr, TRMP_BRUSH_ROW_BYTES);
                    }
                }
            }
            y++;
            inner++;
        } while (inner < size);
    }
}

void TrampolineScorePopup::trmp_fx_init_pool(int count)
{
    s_trmp_fx_pool = this;
    s_trmp_fx_count = count;
}

void trmp_fx_spawn(int x, int y)
{
    int i;
    for (i = s_trmp_fx_count - 1; i >= 0; i--) {
        if (s_trmp_fx_pool[i].active == 0) {
            s_trmp_fx_pool[i].spawn(x, y);
            return;
        }
    }
}

void trmp_fx_clear_all(void)
{
    int i;
    for (i = 0; i < s_trmp_fx_count; i++) {
        s_trmp_fx_pool[i].active = 0;
    }
    s_trmp_fx_list = 0;
}

void trmp_fx_update_all(void)
{
    int i;
    for (i = 0; i < s_trmp_fx_count; i++) {
        s_trmp_fx_pool[i].refresh_frame();
    }
}

void trmp_fx_draw_all(void)
{
    TrampolineScorePopup* node = s_trmp_fx_list;
    if (node == 0)
        return;
    do {
        node->render();
        node = node->next;
    } while (node != 0);
}

void TrampolineScorePopup::trmp_fx_link()
{
    TrampolineScorePopup* node;
    next = s_trmp_fx_list;
    s_trmp_fx_list = this;
    node = next;
    int target_y = y - FX32_CONST(16);
    while (node) {
        node->target_y = target_y;
        node = node->next;
        target_y -= FX32_CONST(16);
    }
}

void TrampolineScorePopup::trmp_fx_unlink()
{
    TrampolineScorePopup* prev = s_trmp_fx_list;
    if (prev == this) {
        s_trmp_fx_list = next;
        return;
    }
    TrampolineScorePopup* cur = prev->next;
    while (cur) {
        if (cur == this) {
            prev->next = next;
            return;
        }
        prev = cur;
        cur = cur->next;
    }
}

void TrampolineScorePopup::spawn(int y, int number)
{
    x = FX32_CONST(272);
    this->y = y;
    speed.x = -FX32_CONST(4);
    speed.y = 0;
    target_x = FX32_CONST(192);
    target_y = y;
    life = TRMP_POPUP_LIFE_FRAMES;
    active = 1;
    this->number = number;
    this->trmp_fx_link();
}

void TrampolineScorePopup::refresh_frame()
{
    if (active == 0) {
        return;
    }
    if (approach_linear2(life, 0, 1)) {
        this->trmp_fx_unlink();
        active = 0;
    }
    x += speed.x;
    approach_linear(y, target_y, FX32_CONST(1.5));
    speed.scale_by(FX32_CONST(0.9375));
}

void TrampolineScorePopup::render()
{
    if (active == 0)
        return;
    mg_draw_big_number(x >> 12, y >> 12, number, -1, -1, 0, 0);
}

void DScMgTrampolineDoorMark::init()
{
    active = 0;
    shown = 0;
}

void DScMgTrampolineDoorMark::hide()
{
    active = 0;
    shown = 0;
}

void DScMgTrampolineDoorMark::show(int side)
{
    row = (s16)side;
    timer = TRMP_DOOR_BLINK_START;
    shown = 1;
    active = 1;
    Audio::play_bank2_2_d(NCS_SE_MGS_GOLSIG);
}

void DScMgTrampolineDoorMark::refresh_frame()
{
    if (active == 0)
        return;
    if (approach_linear2(timer, 0, 1) != 0) {
        active = 0;
    }
    if (((timer / TRMP_DOOR_BLINK_FRAMES) & 1) != 0) {
        shown = 0;
    } else {
        shown = 1;
    }
}

void DScMgTrampolineDoorMark::render(int scroll_y)
{
    if (active == 0)
        return;
    if (shown == 0)
        return;
    mg_render_sprite_both(
            s_trmp_row_marker_sprite,
            TRMP_ROW_MARKER_X,
            s_trmp_row_screen_y[row] - scroll_y - TRMP_ROW_MARKER_DY,
            -1,
            -1
    );
}

TrampolineScorePopup::~TrampolineScorePopup()
{ }
