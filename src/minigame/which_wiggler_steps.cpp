#define HANA_NUM_POPUPS        16
#define HANA_NUM_SEGMENTS      5
#define HANA_MAX_LEVEL         9998
#define HANA_FRAMES_PER_SECOND 60
#define HANA_ROUND_SECONDS     20
#define HANA_MISS_PENALTY_SECONDS 10
#define HANA_COUNT_SOUND_1_ABOVE  2
#define HANA_PLAY_FRAMES       1200
#define HANA_INTRO_FRAMES      60
#define HANA_RESULT_FRAMES_HIT  180
#define HANA_RESULT_FRAMES_MISS 228
#define HANA_RESULT_HIT_TOUCH_AT 90
#define HANA_RESULT_MISS_STOP_AT 138
#define HANA_SCRIPTED_LEVELS    10
#define HANA_ALL_MOVES_WIGGLERS 15
#define HANA_MIN_RANDOM_WIGGLERS 3
#define HANA_RANDOM_WIGGLER_SPAN 3
#define HANA_RAND_MASK          0x7fffffff

#define STAR_POPUP_GRAVITY   0x100
#define HANA_POPUP_FRAMES    0x18
#define HANA_POPUP_MIN_X     20
#define HANA_POPUP_MAX_X     240

#define WIGGLER_MIN            24
#define WIGGLER_MAX_X          232
#define WIGGLER_MAX_Y          168
#define WIGGLER_EDGE_RIGHT     1
#define WIGGLER_EDGE_LEFT      2
#define WIGGLER_EDGE_TOP       4
#define WIGGLER_EDGE_BOTTOM    8
#define WIGGLER_EDGE_MASK      0xff
#define WIGGLER_TURN_JITTER    0x1e
#define WIGGLER_TURN_FRAMES    0x3c

#define HANA_SCREEN_W          0x100
#define HANA_SCREEN_H          0xc0
#define HANA_TALLY_X           0xe0
#define HANA_TALLY_Y           0x14
#define HANA_CAPTION_X         128
#define HANA_CAPTION_Y         16
#define HANA_TIMER_X           0x80
#define HANA_TIMER_Y           0x28
#define HANA_BANNER_X          0x80
#define HANA_BANNER_Y          0x50
#define HANA_TOP_SCREEN_Y_OFFSET 0x20
#define HANA_OBJ_PLTT_BYTES    0xc0
#define HANA_BG_PLTT_OFFSET    0x60
#define HANA_BG_PLTT_BYTES     0x1a0
#define HANA_SCREEN_BYTES      0x800
#define HANA_BGPART_KEEP_MASK  0xc1fffcff
#define HANA_BGPART_SET        0x100

enum DScMgHanachanCAssetId {
    ASSET_D_2D_MG_BG_HANA_SAGASE1_NCG_BIN = 0x003b,
    ASSET_D_2D_MG_BG_HANA_SAGASE1_NCL_BIN = 0x003c,
    ASSET_D_2D_MG_BG_HANA_SAGASE1_NSC_BIN = 0x003d,
    ASSET_D_2D_MG_BG_HANA_SAGASE2_NCG_BIN = 0x003e,
    ASSET_D_2D_MG_BG_HANA_SAGASE2_NCL_BIN = 0x003f,
    ASSET_D_2D_MG_BG_HANA_SAGASE2_NSC_BIN = 0x0040,
    ASSET_D_2D_MG_HANA_SAGASE_NCG_BIN = 0x00cb,
    ASSET_D_2D_MG_HANA_SAGASE_NCL_BIN = 0x00cc
};

#define HANA_POPUP_STAR_TEXT_SPRITE  13
#define HANA_POPUP_STAR_DIGIT_SPRITE 25
#define HANA_POPUP_STAR_HALF_GAP     8
#define HANA_POPUP_HOLD_FRAMES       64
#define HANA_POPUP_TICK_FRAMES       8
#define HANA_POPUP_TIME_TARGET       0x32
#define HANA_STAR_POPUP_NUM_TICKS    5
#define HANA_STAR_POPUP_RISE_SPEED   FX32_CONST(0.5)
#define HANA_POPUP_TEXT_SPRITE       14
#define HANA_POPUP_DIGIT_SPRITE_A    41
#define HANA_POPUP_DIGIT_SPRITE_B    40
#define HANA_POPUP_SPRITE_SPACING    16

#define WIGGLER_SWAY_PHASE_STEP    DEG(33.75)
#define WIGGLER_SWAY_AMP_START     FX32_CONST(1.5)
#define WIGGLER_SWAY_AMP_STEP      FX32_CONST(0.125)
#define WIGGLER_TARGET_PULSE_BASE  FX32_CONST(0.75)
#define WIGGLER_FIRST_GAP          FX32_CONST(2.0)
#define WIGGLER_CROWD_MIN          6
#define WIGGLER_CROWD_ROT_MASK     0xfc00
#define WIGGLER_STAR_ROT_MASK      0xf800
#define WIGGLER_BLOOM_START        0x3000
#define WIGGLER_BLOOM_DECAY        0x200
#define WIGGLER_HOLD_START         0x31
#define WIGGLER_HOLD_NOTICE        0x30
#define WIGGLER_HINT_FIRST_HOLD    0x1a
#define WIGGLER_HINT_RISE_HOLD     0x26
#define WIGGLER_HINT_RISE_SPEED    0x600
#define WIGGLER_RETARGET_FRAMES    96
#define WIGGLER_BLINK_BIT          0x10
#define WIGGLER_BLINK_AFTER        0x38
#define WIGGLER_RUN_FLASH          0x78
#define WIGGLER_HOLD_FLASH         0x21
#define WIGGLER_FLASH_FAST         0x20
#define WIGGLER_FLASH_SLOW         0x10
#define WIGGLER_HOLD_FRAME_NEAR    0x10
#define WIGGLER_HOLD_FRAME_FAR     0x20
#define WIGGLER_BOB_RATE_RUN       0x900
#define WIGGLER_BOB_RATE_CRUISE    0x600
#define WIGGLER_VOICE_PITCH_BUSY  0x1f4
#define WIGGLER_VOICE_TRACK_PARAMS       2
#define WIGGLER_SLOW_SPEED_SHIFT   2
#define WIGGLER_MAX_RETRIES        3
#define WIGGLER_RETARGET_FRAMES_BASE 0x60
#define WIGGLER_RETARGET_FRAMES_RAND 0x20
#define WIGGLER_COLOR_SPRITE_BASE  7
#define WIGGLER_ASYM_TARGET        0x9800
#define WIGGLER_ASYM_RATE          0x400
#define WIGGLER_POP_SCALE_STEP     0x140
#define WIGGLER_POP_SEGMENT_DELAY  3
#define WIGGLER_FACE_IDLE    0
#define WIGGLER_FACE_BLINK   1
#define WIGGLER_FACE_CRUISE  2
#define WIGGLER_FACE_NOTICE  3
#define WIGGLER_FACE_RUSH    4
#define WIGGLER_FACE_TOUCHED 5
#define WIGGLER_FACE_HURT    6

#define HANA_LAST_SEGMENT          (HANA_NUM_SEGMENTS - 1)
#define WIGGLER_PATTERN_PATH_C     0
#define WIGGLER_PATTERN_PATH_B     1
#define WIGGLER_PATTERN_BOUNCE     2
#define WIGGLER_PATTERN_PATH_A     3
#define WIGGLER_COLOR_ID_MASK      0xff
#define WIGGLER_COLOR_SHARED_MASK  0xf
#define WIGGLER_COLOR_OWN_MASK     0xf0
#define WIGGLER_HEAD_TURN_DIV      8
#define WIGGLER_FOLLOW_TURN_DIV    2
#define WIGGLER_FIRST_FOLLOWER     2
#define WIGGLER_SEGMENT_SPACING    FX32_CONST(2.0)
#define WIGGLER_SEGMENT_LENGTH_BASE 16
#define WIGGLER_TAIL_SPACING       FX32_CONST(8.0)
#define WIGGLER_PATH_A_GROUP       3
#define WIGGLER_PATH_B_TOP_Y       0x28
#define WIGGLER_PATH_B_BOTTOM_Y    0x98
#define WIGGLER_PATH_C_TOP_Y       0x40
#define WIGGLER_PATH_SPREAD_FROM   2
#define WIGGLER_FILE_SPACING       FX32_CONST(32.0)
#define WIGGLER_BOUNCE_FIRST_TURN  30
#define WIGGLER_BOB_RATE_SLOW      0x200
#define WIGGLER_BOB_PHASE_MASK     0xfff0
#define HANA_STARS_SCRIPTED 2
#define HANA_STARS_RANDOM   3
#define HANA_SUB_BG3_PRIORITY 2
#define WIGGLER_STRETCH_START      FX32_CONST(16.0)
#define HANA_TIMER_SCALE           FX32_CONST(0.5)

#pragma defer_codegen off

#include "base_types.h"
#include "engine/math/vector_2d.h"
#include "engine/render/sprite_oam.h"
#include "engine/render/sprite_attributes.h"
#include "nitro/hw/io_registers.h"
#include "minigame/which_wiggler.h"
#include "game/game_decls.h"
#include "game/player/player_controls.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "game/actor/spawn_params.h"
#include "audio/sound_player.h"
#include "engine/math/approach.h"
#include "engine/math/calc.h"
#include "engine/math/course_random.h"
#include "nitro/gx/gx_background_control.h"
#include "nitro/gx/gx_vram_load.h"
#include "nitro/fx/fx_coprocessor.h"
#include "audio/sound_ids.h"
#include "minigame/minigame_banner_ids.h"
#include "minigame/minigame_limits.h"

#define WIGGLER_RANDOM_HEADING_BIT 0x08000000

int s_hana_start_credits = 10;
int s_hana_field_wiggler_count = 3;

void* d_sc_mg_hanachan_c_class_init();
extern "C" BaseSpawnInfo<void> g_profile_mg_hanachan = { d_sc_mg_hanachan_c_class_init, 0x182, 0x182 };

typedef struct {
    int x, y;
} Vec2;

struct WigglerColorFields {
    unsigned short segment1_color : 2;
    unsigned short segment2_color : 2;
    unsigned short segment3_color : 2;
    unsigned short segment4_color : 2;
};

typedef dScMgHanachan_c::WigglerCard WigglerCard;

struct MinigameSceneView {
    virtual void init_resources();
    virtual void before_init_resources();
    virtual void after_init_resources();
    virtual void cleanup_resources();
    virtual void before_cleanup_resources();
    virtual void after_cleanup_resources();
    virtual void behavior();
    virtual void before_behavior();
    virtual void after_behavior();
    virtual void render();
    virtual void before_render();
    virtual void after_render();
    virtual void on_pending_destroy();
    virtual void create_fitted_heap();
    virtual void create_sized_heap();
    virtual void on_heap_created();
    virtual void destroy_complete();
    virtual void destroy_deleting();
    virtual void start_round(s32 round);
    char pad[0xa4];
    int m_credits;
    int m_credits_shown;
};


namespace Audio {
u32 play_bank2_2_d(u32 id);
}
namespace CoreLib {
s16 atan2(s32, s32);
}

extern "C" {
extern OamEntry* s_wiggler_sprites[];
OamEntry s_hana_wiggler_target_sprite0[1] = { { 0x00f0, 0x81f0, 0x3104, 0xffff } };
OamEntry s_hana_wiggler_target_sprite1[1] = { { 0x00f8, 0x41f8, 0x305e, 0xffff } };
OamEntry s_hana_wiggler_target_sprite2[1] = { { 0x00f8, 0x41f8, 0x301e, 0xffff } };
OamEntry* s_hana_wiggler_target_sprites[]
        = { s_hana_wiggler_target_sprite0, s_hana_wiggler_target_sprite1, s_hana_wiggler_target_sprite2 };
OamEntry s_hana_wiggler_field_sprite0[1] = { { 0x40f8, 0x81f0, 0x314a, 0xffff } };
OamEntry s_hana_wiggler_field_sprite1[1] = { { 0x40f8, 0x81f0, 0x310a, 0xffff } };
OamEntry* s_hana_wiggler_field_sprites[] = { s_hana_wiggler_field_sprite0, s_hana_wiggler_field_sprite1 };

extern OamEntry* s_mg_text_sprites_english[];
extern OamEntry* s_mg_text_sprites_spanish[];
extern OamEntry* s_mg_text_sprites_french[];
extern OamEntry* s_mg_text_sprites_german[];
extern OamEntry* s_mg_text_sprites_italian[];
OamEntry** s_hana_text_sprites_by_language[5] = {
    s_mg_text_sprites_english, s_mg_text_sprites_spanish, s_mg_text_sprites_french,
    s_mg_text_sprites_german,  s_mg_text_sprites_italian,
};

extern short s_hana_picked_count;
extern unsigned short s_hana_picked_ids[];
extern unsigned short s_hana_used_ids[];
extern void mg_commit_records(void);
extern int get_game_language(void);
extern void draw_oam_sprite(OamEntry* attr, int x, int y, Mat2x2* mtx);
extern void mg_draw_number_rotated(int x, int y, int value, int screen, int priority, int scale, u16 angle);
extern const s16 s_hana_round_patterns[10] = { 0, 0, 0, 1, 1, 2, 2, 2, 3, 3 };
extern const int s_hana_field_wiggler_counts[10] = { 3, 4, 5, 4, 6, 3, 4, 5, 15, 15 };
extern u8 g_main_screen_layers;
extern u8 g_sub_screen_layers;

extern unsigned short s_hana_picked_low;

extern s16 s_hana_round_pattern;
extern void* load_file(int handle);
extern void decompress_lz16(void* src, void* dst);
extern void free_gfx_slots_by_id(int arg);
}
extern int hana_pick_unused(int n, int mask);
extern void hana_choose_star_wiggler(int count);
extern int hana_pick_move_kind(void);
extern void hana_load_background(void);
extern int sound_keep_looping_with_track_params(
        int reg_id, int seq_arc_no, int index, int flags, int volume, int pitch, int pan, short fade_frames
);
extern void star_popup_start(int x, int y);
extern void hana_popup_spawn(int x, int y);

struct HanaPopup {
    int x;
    int y;
    int vel_y;
    unsigned short timer;
    unsigned char active;
    unsigned char visible;
    unsigned char phase;
    unsigned char pad[3];
};

extern "C" {
extern struct HanaPopup s_hana_popups[];
extern OamEntry* s_mg_digit_sprites[];
}

dScMgHanachan_c::~dScMgHanachan_c()
{ }

struct HanaStarPopup {
    int x;
    int y;
    int vy;
    u8 timer;
    u8 active;
    u8 phase;
    u8 ticks;
    u8 visible;
    u8 pad[3];
};
typedef char HanaStarPopupSizeMustBe0x14[sizeof(HanaStarPopup) == 0x14 ? 1 : -1];
extern "C" HanaStarPopup s_hana_star_popup[];

void star_popup_draw(void)
{
    int x;
    int y;
    s32 r;
    HanaStarPopup* popup = s_hana_star_popup;
    if (popup->visible != 1) {
        return;
    }
    x = popup->x >> 12;
    y = popup->y >> 12;
    r = get_game_language();
    mg_render_sub_sprite_mtx(
            s_hana_text_sprites_by_language[r][HANA_POPUP_STAR_TEXT_SPRITE],
            x - HANA_POPUP_STAR_HALF_GAP,
            y,
            0
    );
    mg_render_sub_sprite_mtx(
            s_mg_digit_sprites[HANA_POPUP_STAR_DIGIT_SPRITE], x + HANA_POPUP_STAR_HALF_GAP, y, 0
    );
}

typedef struct {
    u8 t;
    u8 pad[0x13];
} timer20;
extern "C" timer20 s_hana_star_popups[];

void star_popup_update(int* time_left)
{
    int ix;
    HanaStarPopup* f = s_hana_star_popup;
    for (ix = 0; ix < 1; ix++, f++) {
        u8 ph;
        if (f->active != 1)
            continue;
        if (f->y < FX32_CONST(8))
            f->y = FX32_CONST(8);
        ph = f->phase;
        if (ph == 0) {
            f->y += f->vy;
            f->vy -= STAR_POPUP_GRAVITY;
            if (f->timer != 0) {
                int v;
                s_hana_star_popups[ix].t--;
                v = s_hana_star_popups[ix].t;
                if (v < 0)
                    s_hana_star_popups[ix].t = 0;
                return;
            }
            f->timer = HANA_POPUP_HOLD_FRAMES;
            f->phase += 1;
        } else if (ph == 1) {
            if (f->timer != 0) {
                int v;
                s_hana_star_popups[ix].t--;
                v = s_hana_star_popups[ix].t;
                if (v < 0)
                    s_hana_star_popups[ix].t = 0;
                return;
            }
            f->visible = 0;
            f->phase += 1;
            {
                dScMgBase_c* g = g_mg_scene;
                if (g != 0) {
                    if (g->m_hud_score < MG_COUNTER_MAX)
                        g->m_hud_score += 1;
                    if (g->m_hud_score > g->m_best_hud_score)
                        g->m_best_hud_score = g->m_hud_score;
                }
            }
            mg_submit_score(g_mg_scene != 0 ? g_mg_scene->m_hud_score : 0);
        } else {
            if (f->ticks != 0) {
                f->timer += 1;
                if (f->timer >= HANA_POPUP_TICK_FRAMES) {
                    f->timer = 0;
                    f->ticks -= 1;
                    if (time_left != 0)
                        approach_linear(*time_left, HANA_POPUP_TIME_TARGET, 1);
                }
            } else {
                f->active = 0;
            }
        }
    }
}

void star_popup_start(int x, int y)
{
    HanaStarPopup* g = s_hana_star_popup;
    if (g->active != 0)
        return;
    g->active = 1;
    if (x < FX32_CONST(16))
        x = FX32_CONST(16);
    else if (x > FX32_CONST(244))
        x = FX32_CONST(244);
    g->x = x;
    g->y = y;
    g->timer = HANA_POPUP_FRAMES;
    g->phase = 0;
    g->visible = 1;
    g->ticks = HANA_STAR_POPUP_NUM_TICKS;
    g->vy = -HANA_STAR_POPUP_RISE_SPEED;
}

unsigned char star_popup_clear(void)
{
    s_hana_star_popup->active = 0;
    s_hana_star_popup->visible = 0;
    return 0;
}

void hana_popup_draw_all(void)
{
    Mat2x2 *a = 0, *b = 0, *c = 0;
    int ix;
    for (ix = 0; ix < HANA_NUM_POPUPS; ix++) {
        HanaPopup* e = &s_hana_popups[ix];
        if (e->visible != 0) {
            int x = e->x >> 12;
            int y = e->y >> 12;
            int idx = get_game_language();
            OamEntry** obj = s_hana_text_sprites_by_language[idx];
            mg_render_sub_sprite_mtx(obj[HANA_POPUP_TEXT_SPRITE], x - HANA_POPUP_SPRITE_SPACING, y, a);
            mg_render_sub_sprite_mtx(s_mg_digit_sprites[HANA_POPUP_DIGIT_SPRITE_A], x, y, b);
            mg_render_sub_sprite_mtx(
                    s_mg_digit_sprites[HANA_POPUP_DIGIT_SPRITE_B], x + HANA_POPUP_SPRITE_SPACING, y, c
            );
        }
    }
}

void hana_popup_update_all(void)
{
    int ix;
    for (ix = 0; ix < HANA_NUM_POPUPS; ix++) {
        HanaPopup* slot = &s_hana_popups[ix];
        if (slot->active) {
            if (slot->y > FX32_CONST(184))
                slot->y = FX32_CONST(184);
            if (slot->phase == 0) {
                if (slot->timer != 0) {
                    ((HanaPopup*)(int)slot)->timer -= 1;
                    if ((s16)slot->timer < 0)
                        slot->timer = 0;
                    ((HanaPopup*)(int)slot)->y += slot->vel_y;
                    ((HanaPopup*)(int)slot)->vel_y += FX32_CONST(0.0625);
                } else {
                    slot->timer = HANA_POPUP_HOLD_FRAMES;
                    ((HanaPopup*)(int)slot)->phase += 1;
                }
            } else {
                if (slot->timer != 0) {
                    ((HanaPopup*)(int)slot)->timer -= 1;
                    if ((s16)slot->timer < 0)
                        slot->timer = 0;
                } else {
                    slot->timer = 0;
                    slot->active = 0;
                    slot->visible = 0;
                }
            }
        }
    }
}

void hana_popup_spawn(int x, int y)
{
    int ix;
    for (ix = 0; ix < HANA_NUM_POPUPS; ix++) {
        if (s_hana_popups[ix].active == 0) {
            s_hana_popups[ix].active = 1;
            s_hana_popups[ix].visible = 1;
            s_hana_popups[ix].timer = HANA_POPUP_FRAMES;
            if (x < FX32_CONST(HANA_POPUP_MIN_X))
                x = FX32_CONST(HANA_POPUP_MIN_X);
            else if (x > FX32_CONST(HANA_POPUP_MAX_X))
                x = FX32_CONST(HANA_POPUP_MAX_X);
            s_hana_popups[ix].x = x;
            s_hana_popups[ix].y = y;
            s_hana_popups[ix].vel_y = FX32_CONST(0.5);
            s_hana_popups[ix].phase = 0;
            return;
        }
    }
}

void hana_popup_clear_all(void)
{
    int ix;
    for (ix = 0; ix < HANA_NUM_POPUPS; ix++) {
        if (s_hana_popups[ix].active == 0) {
            s_hana_popups[ix].active = 0;
            s_hana_popups[ix].visible = 0;
        }
    }
}

void dScMgHanachan_c::WigglerCard::draw_target()
{
    s32 ix;
    s16 rot;
    s16 ang;
    s32 A;
    s32 B;
    s32 a2i;
    s32 px;
    s32 py;
    s32 res;
    s32 j;

    FxVec2 pos;
    FxVec2 va;
    FxVec2 vb;
    FxVec2 vout;
    FxVec2 pts[HANA_NUM_SEGMENTS];

    pts[HANA_LAST_SEGMENT].x = FX32_CONST(180);
    pts[HANA_LAST_SEGMENT].y = FX32_CONST(128);
    for (j = HANA_LAST_SEGMENT - 1; j >= 1; j--) {
        pts[j].x = pts[j + 1].x;
        pts[j].y = pts[j + 1].y;
        pts[j].x = pts[j].x - (stretch[j] + ((j + 1) << 13));
    }
    pts[0].x = pts[1].x;
    pts[0].y = pts[1].y;
    pts[0].x = pts[0].x - (stretch[0] + WIGGLER_FIRST_GAP);

    for (ix = 0, A = 0, B = 0; ix < HANA_NUM_SEGMENTS; ix++) {
        rot = -DEG(90);
        va.y = FX32_ONE;
        va.x = 0;
        pos.x = pts[ix].x;
        pos.y = pts[ix].y;
        ang = (s16)(bob - A);
        va.rotate(-DEG(90));
        if (bloom == 0) {
            if (ix == 0) {
                rot += FX_SinIdx((u16)ang >> 4) >> 1;
            } else {
                s32 v = FX_SinIdx((u16)ang >> 4);
                rot += (s16)FX_MUL(v, WIGGLER_SWAY_AMP_START - B);
            }
        }
        vout.set_scaled(&va, FX_SinIdx((u16)(ang * 2) >> 4));
        pos.x = pos.x + vout.x;
        pos.y = pos.y + vout.y;
        res = get_frame(ix);
        px = pos.y >> 12;
        py = pos.x >> 12;
        a2i = get_flag(ix);
        g_oam::render(0, s_wiggler_sprites[a2i], py, px, res, -1, FX32_ONE, (u16)rot);
        if (ix == 0) {
            if (bloom != 0) {
                if (is_star_visible() != 0) {
                    vb.x = FX32_CONST(2);
                    vb.y = -FX32_CONST(24);
                    vb.rotate(rot);
                    vb.x = vb.x + pos.x;
                    vb.y = vb.y + pos.y;
                    g_oam::render(
                            0,
                            s_hana_wiggler_target_sprites[0],
                            vb.x >> 12,
                            vb.y >> 12,
                            -1,
                            -1,
                            FX_Inv((FX_SinIdx((u16)ang >> 4) >> 2) + WIGGLER_TARGET_PULSE_BASE),
                            (u16)rot
                    );
                }
            }
        }
        A = A + WIGGLER_SWAY_PHASE_STEP;
        B = B + WIGGLER_SWAY_AMP_STEP;
    }
}

void dScMgHanachan_c::WigglerCard::draw_field()
{
    struct {
        s32 A, B, urot, va0x, res;
    } t;
    Vec2 b_offset;
    struct {
        Vec2 c_offset;
    } s3;
    struct {
        FxVec2 pos, va, vb, vc, vout;
    } s;
    int px, py;
    int a2i;
    int ix;
    short rot, sway;

    ix = 0;
    b_offset.y = -FX32_CONST(24);
    s3.c_offset.y = -FX32_CONST(20);
    t.A = 0;
    t.B = 0;
    b_offset.x = FX32_CONST(2);
    s3.c_offset.x = 0;
    t.va0x = 0;
    for (; ix < HANA_NUM_SEGMENTS; ix++) {
        rot = ang[ix];
        s.pos.x = seg[ix].x;
        s.pos.y = seg[ix].y;
        s.va.x = t.va0x;
        s.va.y = FX32_ONE;
        sway = (short)(bob - t.A);
        s.va.rotate(rot);

        if (bloom == 0) {
            if (ix == 0) {
                rot = (short)(rot + (FX_SinIdx((unsigned short)sway >> 4) >> 1));
            } else {
                int sinv = FX_SinIdx((unsigned short)sway >> 4);
                rot = (short)(rot + (short)FX_MUL(sinv, WIGGLER_SWAY_AMP_START - t.B));
            }
        }

        if (s_hana_field_wiggler_count >= WIGGLER_CROWD_MIN) {
            rot = (short)(rot & WIGGLER_CROWD_ROT_MASK);
        }
        s.vout.set_scaled(&s.va, FX_SinIdx((unsigned short)(sway << 1) >> 4));
        s.pos.x += s.vout.x;
        s.pos.y += s.vout.y;

        t.res = get_frame(ix);
        px = s.pos.y >> 12;
        py = s.pos.x >> 12;
        g_oam::render(
                1,
                s_wiggler_sprites[(a2i = get_flag(ix), (t.urot = (unsigned short)rot), a2i)],
                py,
                px,
                t.res,
                -1,
                FX32_ONE,
                t.urot
        );

        if (ix == 0) {
            if (bloom != 0 && flower > 0) {
                int fp2;
                int scale;
                fp2 = (WIGGLER_BLOOM_START - flower) >> 12;
                s.vb.x = b_offset.x;
                s.vb.y = b_offset.y;
                s.vb.rotate(rot);
                s.vb.x += s.pos.x;
                s.vb.y += s.pos.y;
                if (fp2 != 0)
                    scale = FX32_CONST(1.0);
                else
                    scale = FX_Inv((FX_SinIdx((unsigned short)sway >> 4) >> 2) + WIGGLER_TARGET_PULSE_BASE);
                g_oam::render(
                        1,
                        s_hana_wiggler_target_sprites[fp2],
                        s.vb.x >> 12,
                        s.vb.y >> 12,
                        -1,
                        -1,
                        scale,
                        t.urot
                );
            } else if (state == &WigglerCard::state_wait) {
                if (hold > WIGGLER_HINT_FIRST_HOLD && hold < WIGGLER_HOLD_NOTICE) {
                    int idx = s3.c_offset.x;
                    s.vc.x = s3.c_offset.x;
                    s.vc.y = s3.c_offset.y;
                    if (hold < WIGGLER_HINT_RISE_HOLD) {
                        idx = 1;
                        s.vc.y -= (WIGGLER_HOLD_NOTICE - hold) * WIGGLER_HINT_RISE_SPEED;
                    }
                    s.vc.rotate(rot);
                    s.vc.x += s.pos.x;
                    s.vc.y += s.pos.y;
                    g_oam::render(
                            1,
                            s_hana_wiggler_field_sprites[idx],
                            s.vc.x >> 12,
                            s.vc.y >> 12,
                            -1,
                            -1,
                            FX32_ONE,
                            (unsigned short)(short)(rot & WIGGLER_STAR_ROT_MASK)
                    );
                }
            }
        }

        t.A += WIGGLER_SWAY_PHASE_STEP;
        t.B += WIGGLER_SWAY_AMP_STEP;
    }
}

#pragma push
#pragma O3
void dScMgHanachan_c::WigglerCard::refresh_frame()
{
    (this->*sub)();
    if (face_test != WIGGLER_FACE_TOUCHED)
        return;
    pop_count += 1;
    {
        int ix = 0;
        int max = FX32_CONST(0.125);
        int* p = stretch;
        do {
            if (pop_count > (HANA_NUM_SEGMENTS - ix) * WIGGLER_POP_SEGMENT_DELAY)
                approach_asymptotic(p, WIGGLER_ASYM_TARGET, WIGGLER_ASYM_RATE, max);
            ix++;
            max += WIGGLER_POP_SCALE_STEP;
            p++;
        } while (ix < HANA_NUM_SEGMENTS);
    }
    step_segments_b();
}
#pragma pop
void dScMgHanachan_c::WigglerCard::state_hold()
{
    if (approach_linear2(hold, 0, 1)) {
        bloom = 0;
        busy = 1;
        flash = WIGGLER_HOLD_FLASH;
        speed_target = FX32_CONST(1.0);
        bob_rate = WIGGLER_BOB_RATE_RUN;
        face_test = WIGGLER_FACE_HURT;
    } else {
        (this->*sub)();
        if (hold == WIGGLER_HOLD_NOTICE) {
            if (face_test != WIGGLER_FACE_RUSH)
                face_test = WIGGLER_FACE_NOTICE;
        }
    }

    if (face_test != WIGGLER_FACE_HURT)
        return;

    pop_count += 1;

    int ix = 0;
    int scale = FX32_CONST(0.125);
    int* q = stretch;
    do {
        if (pop_count > (HANA_NUM_SEGMENTS - ix) * WIGGLER_POP_SEGMENT_DELAY) {
            approach_asymptotic(q, WIGGLER_ASYM_TARGET, WIGGLER_ASYM_RATE, scale);
        }
        scale += WIGGLER_POP_SCALE_STEP;
        q += 1;
        ix++;
    } while (ix < HANA_NUM_SEGMENTS);

    step_segments_b();
}

void dScMgHanachan_c::WigglerCard::state_move_a()
{
    FxVec2 va;
    FxVec2 vb;
    short tgt;

    approach_linear(flower, 0, WIGGLER_BLOOM_DECAY);
    if (approach_linear2(timer, 0, 1) != 0) {
        if (sub == &WigglerCard::turn_toward_aim) {
            bloom = 1;
            flower = WIGGLER_BLOOM_START;
            busy = 0;
            face_test = WIGGLER_FACE_IDLE;
        }
        return;
    }
    va.x = 0;
    va.y = -FX32_CONST(16);
    tgt = aim - DEG(22.5);
    approach_linear(ang[0], tgt, DEG(5.625));
    va.rotate(ang[0]);
    vb.set_sum(&seg[1], &va);
    seg[0].x = vb.x;
    seg[0].y = vb.y;
    {
        short cnt = timer;
        if ((cnt & WIGGLER_BLINK_BIT) == 0 || cnt < WIGGLER_BLINK_AFTER)
            face_test = WIGGLER_FACE_BLINK;
        else
            face_test = WIGGLER_FACE_IDLE;
    }
}

void dScMgHanachan_c::WigglerCard::state_wait()
{
    short* t = &hold;
    short v = (short)(*t - 1);
    *t = v;
    if (hold == 0) {
        bloom = 0;
        busy = 1;
        speed_target = FX32_CONST(1.0);
        bob_rate = WIGGLER_BOB_RATE_RUN;
        face_test = WIGGLER_FACE_RUSH;
        flash = WIGGLER_RUN_FLASH;
        {
            state = sub;
        }
        return;
    }
    (this->*sub)();
    if (hold != WIGGLER_HOLD_NOTICE)
        return;
    if (decoy == 0)
        Audio::play_bank2_2_d(NCS_SE_MGS_HGEKIDO);
    face_test = WIGGLER_FACE_NOTICE;
}

void dScMgHanachan_c::WigglerCard::state_move_b()
{
    FxVec2 va;
    FxVec2 vb;
    short tgt;
    short cnt;

    approach_linear(flower, 0, WIGGLER_BLOOM_DECAY);
    timer -= 1;
    if (timer == 0) {
        if (sub == &WigglerCard::turn_toward_aim) {
            bloom = 1;
            flower = WIGGLER_BLOOM_START;
            busy = 0;
            face_test = WIGGLER_FACE_IDLE;
        } else {
            bloom = 0;
            busy = 0;
            speed_target = FX32_CONST(0.625);
            bob_rate = WIGGLER_BOB_RATE_CRUISE;
            face_test = WIGGLER_FACE_CRUISE;
            voice = 0;
            voice_id = NCS_SE_MGS_HWALK;
        }
        state = sub;
        return;
    }
    va.x = 0;
    va.y = -FX32_CONST(16);
    tgt = aim - DEG(22.5);
    approach_linear(ang[0], tgt, DEG(5.625));
    va.rotate(ang[0]);
    vb.set_sum(&seg[1], &va);
    seg[0].x = vb.x;
    seg[0].y = vb.y;
    cnt = timer;
    if ((cnt & WIGGLER_BLINK_BIT) == 0 || cnt < WIGGLER_BLINK_AFTER)
        face_test = WIGGLER_FACE_BLINK;
    else
        face_test = WIGGLER_FACE_IDLE;
}

void dScMgHanachan_c::WigglerCard::update_sway()
{
    if (state == &WigglerCard::turn_toward_aim && decoy == 0) {
        short h = bob;
        if (h < 0 && (short)(h + bob_rate) > 0) {
            Audio::play_bank2_2_d(NCS_SE_MGS_HANABUE);
        } else if (h > 0 && (short)(h + bob_rate) < 0) {
            Audio::play_bank2_2_d(NCS_SE_MGS_IBIKIH);
        }
    }
    bob += bob_rate;
}

void dScMgHanachan_c::WigglerCard::move()
{
    FxVec2 v;
    int step;
    int voice_pitch;

    if (alive != 0) {
        step = FX32_ONE;
        if (speed < FX32_CONST(0.625))
            step = step >> WIGGLER_SLOW_SPEED_SHIFT;
        approach_linear(speed, speed_target, step);
        v.y = -speed;
        v.x = 0;
        v.rotate(ang[1]);
        seg[1].x += v.x;
        seg[1].y += v.y;
        if (busy != 0) {
            flash--;
            if (flash == 0) {
                set_cruise_speed();
            }
        }
    }
    if (voice_id != 0 && decoy == 0) {
        voice_pitch = 0;
        if (busy != 0)
            voice_pitch = WIGGLER_VOICE_PITCH_BUSY;
        voice = sound_keep_looping_with_track_params(
                voice, NCS_SEQARC_SYSTEM, voice_id, WIGGLER_VOICE_TRACK_PARAMS, 0, voice_pitch, 0, 0
        );
    } else {
        voice = 0;
    }
    if (state)
        (this->*state)();
    if (alive == 0)
        return;
    step_segments_a();
}

int dScMgHanachan_c::WigglerCard::hit_test(const FxVec2* touch_point)
{
    int segment_index;
    for (segment_index = 0; segment_index < HANA_NUM_SEGMENTS; segment_index++) {
        if (seg[segment_index].distance_to(touch_point) < FX32_CONST(20))
            return 1;
    }
    return 0;
}

int dScMgHanachan_c::WigglerCard::is_star_visible()
{
    if (busy == 0) {
        if (state == saved)
            return 1;
    }
    return 0;
}

void dScMgHanachan_c::WigglerCard::stop_if_idle()
{
    if (state == &WigglerCard::turn_toward_aim) {
        busy = 0;
        timer = WIGGLER_RETARGET_FRAMES;
        if (decoy == 0) {
            Audio::play_bank2_2_d(NCS_SE_MGS_HAJIKE);
        }
        state = &WigglerCard::state_move_a;
    } else {
        if (state != &WigglerCard::state_wait) {
            hold = WIGGLER_HOLD_START;
            sub = saved;
            Audio::play_bank2_2_d(NCS_SE_MGS_HDAMAGE);
        }
        pop_count = 0;
        state = &WigglerCard::state_hold;
    }
}

void dScMgHanachan_c::WigglerCard::on_touched()
{
    if (state == &WigglerCard::turn_toward_aim) {
        busy = 0;
        timer = WIGGLER_RETARGET_FRAMES;
        if (decoy == 0)
            Audio::play_bank2_2_d(NCS_SE_MGS_HAJIKE);
        state = &WigglerCard::state_move_a;
    } else {
        face_test = WIGGLER_FACE_TOUCHED;
        pop_count = 0;
        sub = saved;
        state = &WigglerCard::refresh_frame;
    }
}

void dScMgHanachan_c::WigglerCard::set_cruise_speed()
{
    speed_target = FX32_CONST(0.625);
    bob_rate = WIGGLER_BOB_RATE_CRUISE;
    flash = 0;
    busy = 0;
    bloom = 0;
    face_test = WIGGLER_FACE_CRUISE;
}

void dScMgHanachan_c::WigglerCard::retarget(int v)
{
    tries++;
    if (saved == &WigglerCard::turn_toward_aim && tries < WIGGLER_MAX_RETRIES) {
        busy = 0;
        timer = (random_int_internal(&g_actor_rng.value) & WIGGLER_RETARGET_FRAMES_RAND)
                + WIGGLER_RETARGET_FRAMES_BASE;
        if (tries == 1) {
            sub = &WigglerCard::turn_toward_aim;
            saved = sub;
        } else {
            sub = &WigglerCard::move_bounce;
            saved = sub;
        }
        if (decoy == 0) {
            Audio::play_bank2_2_d(NCS_SE_MGS_HAJIKE);
        }
        state = &WigglerCard::state_move_b;
    } else {
        speed = 0;
        hold = (v >> 12) / 4 + WIGGLER_HOLD_START;
        sub = saved;
        state = &WigglerCard::state_wait;
    }
}

int dScMgHanachan_c::WigglerCard::get_frame(int)
{
    int frame = 0;
    if (busy != 0) {
        if (flash > WIGGLER_FLASH_FAST) {
            frame = 1;
        } else if (flash > WIGGLER_FLASH_SLOW) {
            face_test = WIGGLER_FACE_NOTICE;
            frame = 5;
        } else if (flash > 0) {
            frame = 4;
        }
    } else if (state == &WigglerCard::state_wait || state == &WigglerCard::state_hold) {
        if (hold < WIGGLER_HOLD_FRAME_NEAR)
            frame = 5;
        else if (hold < WIGGLER_HOLD_FRAME_FAR)
            frame = 4;
        else
            frame = 0;
    } else {
        frame = 0;
    }
    return frame;
}

int dScMgHanachan_c::WigglerCard::get_flag(int n)
{
    switch (n) {
        case 0:
            return face_test;
        case 1:
            return ((struct WigglerColorFields*)&color)->segment1_color + WIGGLER_COLOR_SPRITE_BASE;
        case 2:
            return ((struct WigglerColorFields*)&color)->segment2_color + WIGGLER_COLOR_SPRITE_BASE;
        case 3:
            return ((struct WigglerColorFields*)&color)->segment3_color + WIGGLER_COLOR_SPRITE_BASE;
        default:
            return ((struct WigglerColorFields*)&color)->segment4_color + WIGGLER_COLOR_SPRITE_BASE;
    }
}

int hana_pick_unused(int n, int mask)
{
    int v;
    int ix;
    int found = 0;

    for (ix = 0; ix < s_hana_picked_count; ix++) {
        if (n == s_hana_picked_ids[ix]) {
            found = 1;
            break;
        }
    }

    v = (unsigned short)(mask & random_int_internal(&g_actor_rng.value));
    if (found)
        v = s_hana_picked_low | (unsigned short)(v & WIGGLER_COLOR_OWN_MASK);

    for (ix = 0; ix < n; ix++) {
        if (v == s_hana_used_ids[ix]) {
            v = (unsigned short)(mask & random_int_internal(&g_actor_rng.value));
            if (found)
                v = s_hana_picked_low | (unsigned short)(v & WIGGLER_COLOR_OWN_MASK);
            ix = -1;
        }
    }

    s_hana_used_ids[n] = v;
    return v;
}

void hana_choose_star_wiggler(int count)
{
    int ix, j;
    fx32 r;
    s_hana_picked_low = (short)(random_int_internal(&g_actor_rng.value) & WIGGLER_COLOR_SHARED_MASK);
    s_hana_picked_count = (short)count;
    for (ix = 0; ix < count; ix++) {
        r = RAND_FX();
        s_hana_picked_ids[ix] = (unsigned short)(r * s_hana_field_wiggler_count >> 12);
        j = 0;
        while (j < ix) {
            if (s_hana_picked_ids[j] == s_hana_picked_ids[ix]) {
                r = RAND_FX();
                s_hana_picked_ids[ix] = (unsigned short)(r * s_hana_field_wiggler_count >> 12);
                j = 0;
            } else {
                j++;
            }
        }
    }
}

int hana_pick_move_kind(void)
{
    int v = WIGGLER_PATTERN_PATH_A;
    fx32 r = RAND_FX();
    if (r < FX32_CONST(0.25))
        v = WIGGLER_PATTERN_PATH_C;
    else if (r < FX32_CONST(0.5))
        v = WIGGLER_PATTERN_PATH_B;
    else if (r < FX32_CONST(0.75))
        v = WIGGLER_PATTERN_BOUNCE;
    return v;
}

int dScMgHanachan_c::WigglerCard::clamp_to_screen()
{
    int boundary_mask = 0;
    int coordinate = seg[1].x;
    if (coordinate >= FX32_CONST(WIGGLER_MAX_X)) {
        boundary_mask |= 1;
        coordinate = FX32_CONST(WIGGLER_MAX_X);
        seg[1].x = coordinate;
        boundary_mask &= WIGGLER_EDGE_MASK;
    } else if (coordinate <= FX32_CONST(WIGGLER_MIN)) {
        boundary_mask |= WIGGLER_EDGE_LEFT;
        coordinate = FX32_CONST(WIGGLER_MIN);
        seg[1].x = coordinate;
        boundary_mask &= WIGGLER_EDGE_MASK;
    }
    coordinate = seg[1].y;
    if (coordinate >= FX32_CONST(WIGGLER_MAX_Y)) {
        boundary_mask |= WIGGLER_EDGE_BOTTOM;
        coordinate = FX32_CONST(WIGGLER_MAX_Y);
        seg[1].y = coordinate;
        boundary_mask &= WIGGLER_EDGE_MASK;
    } else if (coordinate <= FX32_CONST(WIGGLER_MIN)) {
        boundary_mask |= WIGGLER_EDGE_TOP;
        coordinate = FX32_CONST(WIGGLER_MIN);
        seg[1].y = coordinate;
        boundary_mask &= WIGGLER_EDGE_MASK;
    }
    return boundary_mask;
}

void dScMgHanachan_c::WigglerCard::step_segments_a()
{
    FxVec2 segment_offset;
    FxVec2 head_offset;
    FxVec2 segment_position;
    FxVec2 head_position;
    int segment_index;
    s16 target_angle;
    int previous_index;
    s16 bend_excess;
    int angle_correction;
    FxVec2* previous_segment;
    int zero;
    int step;
    int angle_step;
    FxVec2* segments;

    if (bloom != 0)
        return;

    update_angle(ang[1], aim, WIGGLER_HEAD_TURN_DIV, DEG(1.40625));

    segment_index = WIGGLER_FIRST_FOLLOWER;
    step = WIGGLER_FOLLOW_TURN_DIV;
    zero = 0;
    angle_step = DEG(1.40625);

    for (; segment_index < HANA_NUM_SEGMENTS; segment_index++) {
        previous_index = segment_index - 1;
        previous_segment = &seg[previous_index];
        segment_offset.set_diff(&seg[segment_index], previous_segment);
        if (segment_offset.normalize() != 0) {
            s16 offset_angle, previous_angle, angle_difference;
            segment_offset.scale_by(stretch[segment_index] + segment_index * 0x2000);
            offset_angle = CoreLib::atan2(segment_offset.x, segment_offset.y);
            previous_angle = ang[previous_index];
            bend_excess = zero;
            target_angle = (s16)(-offset_angle);
            angle_difference = (s16)(previous_angle - (s16)(-offset_angle));
            if (angle_difference > DEG(45)) {
                bend_excess = (s16)(angle_difference - DEG(45));
                target_angle = (s16)(previous_angle - DEG(45));
            } else if (angle_difference < -DEG(45)) {
                bend_excess = (s16)(angle_difference + DEG(45));
                target_angle = (s16)(previous_angle + DEG(45));
            }
            update_angle(ang[segment_index], target_angle, step, angle_step);
            angle_correction = ang[segment_index];
            angle_correction = target_angle - angle_correction;
            segment_offset.rotate((s16)(bend_excess - angle_correction));
        }
        segment_position.set_sum(previous_segment, &segment_offset);
        seg[segment_index].x = segment_position.x;
        seg[segment_index].y = segment_position.y;
    }

    {
        s16 dd = (s16)(aim - ang[1]);
        head_offset.x = 0;
        head_offset.y = -FX32_CONST(16);
        update_angle(ang[0], (s16)(ang[1] + dd), WIGGLER_HEAD_TURN_DIV, DEG(1.40625));
    }
    head_offset.rotate(ang[0]);
    segments = seg;
    head_position.set_sum(segments + 1, &head_offset);
    seg[0].x = head_position.x;
    seg[0].y = head_position.y;
}

void dScMgHanachan_c::WigglerCard::step_segments_b()
{
    FxVec2 segment_offset;
    FxVec2 head_offset;
    FxVec2 segment_position;
    FxVec2 head_position;
    int segment_index = HANA_LAST_SEGMENT;
    FxVec2* segment = &seg[segment_index];
    int base_spacing = WIGGLER_TAIL_SPACING;
    int previous_index;

    for (; segment_index >= 1; segment_index--) {
        previous_index = segment_index - 1;
        segment_offset.set_diff(segment, &seg[previous_index]);
        if (segment_offset.normalize() != 0) {
            s16 offset_angle, previous_angle, target_angle, bend_excess, angle_difference, current_angle;
            {
                int extra_spacing = stretch[segment_index];
                segment_offset.scale_by(extra_spacing + base_spacing);
            }
            offset_angle = CoreLib::atan2(segment_offset.x, segment_offset.y);
            previous_angle = ang[previous_index];
            bend_excess = 0;
            target_angle = (s16)(-offset_angle);
            angle_difference = (s16)(previous_angle - (s16)(-offset_angle));
            if (angle_difference > DEG(45)) {
                bend_excess = (s16)(angle_difference - DEG(45));
                target_angle = (s16)(previous_angle - DEG(45));
            } else if (angle_difference < -DEG(45)) {
                bend_excess = (s16)(angle_difference + DEG(45));
                target_angle = (s16)(previous_angle + DEG(45));
            }
            current_angle = ang[segment_index];
            segment_offset.rotate((s16)(bend_excess - (target_angle - current_angle)));
        }
        segment_position.set_diff(segment, &segment_offset);
        seg[previous_index].x = segment_position.x;
        seg[previous_index].y = segment_position.y;
        segment--;
        base_spacing -= WIGGLER_SEGMENT_SPACING;
    }
    head_offset.x = 0;
    head_offset.y = -FX32_CONST(16);
    head_offset.rotate(ang[0]);

    head_position.set_sum((FxVec2*)(seg) + 1, &head_offset);
    seg[0].x = head_position.x;
    seg[0].y = head_position.y;
}

void dScMgHanachan_c::WigglerCard::step_segments_c()
{
    FxVec2 segment_offset;
    FxVec2 head_offset;
    FxVec2 segment_position;
    FxVec2 head_position;
    int segment_index = WIGGLER_FIRST_FOLLOWER;
    FxVec2* segment = &seg[segment_index];
    int previous_index;

    for (; segment_index < HANA_NUM_SEGMENTS; segment_index++) {
        previous_index = segment_index - 1;
        segment_offset.set_diff(segment, &seg[previous_index]);
        if (segment_offset.normalize() != 0) {
            s16 offset_angle, previous_angle, target_angle, bend_excess, angle_difference, current_angle;
            segment_offset.scale_by((segment_index * 2 + WIGGLER_SEGMENT_LENGTH_BASE) << 12);
            offset_angle = CoreLib::atan2(segment_offset.x, segment_offset.y);
            previous_angle = ang[previous_index];
            bend_excess = 0;
            target_angle = (s16)(-offset_angle);
            angle_difference = (s16)(previous_angle - (s16)(-offset_angle));
            if (angle_difference > DEG(45)) {
                bend_excess = (s16)(angle_difference - DEG(45));
                target_angle = (s16)(previous_angle - DEG(45));
            } else if (angle_difference < -DEG(45)) {
                bend_excess = (s16)(angle_difference + DEG(45));
                target_angle = (s16)(previous_angle + DEG(45));
            }
            ang[segment_index] = target_angle;
            current_angle = ang[segment_index];
            segment_offset.rotate((s16)(bend_excess - (target_angle - current_angle)));
        }
        segment_position.set_sum(&seg[previous_index], &segment_offset);
        seg[segment_index].x = segment_position.x;
        seg[segment_index].y = segment_position.y;
        segment++;
    }
    head_offset.x = 0;
    head_offset.y = -FX32_CONST(16);
    ang[0] = (s16)(ang[1] + (((ang[1] - ang[2]) << 14) >> 16));
    head_offset.rotate(ang[0]);
    head_position.set_sum((FxVec2*)(seg) + 1, &head_offset);
    seg[0].x = head_position.x;
    seg[0].y = head_position.y;
}

void dScMgHanachan_c::WigglerCard::check_off_left_a()
{
    int ix;
    s16 v = aim;
    if (v < 0 && seg[0].x < -FX32_CONST(96)) {
        for (ix = 0; ix < HANA_NUM_SEGMENTS; ix++)
            seg[ix].x += FX32_CONST(368);
        return;
    }
    if (v > 0 && seg[0].x > FX32_CONST(352)) {
        for (ix = 0; ix < HANA_NUM_SEGMENTS; ix++)
            seg[ix].x -= FX32_CONST(368);
    }
}

void dScMgHanachan_c::WigglerCard::start_path_a(int n)
{
    int b = n % WIGGLER_PATH_A_GROUP;
    int a = n / WIGGLER_PATH_A_GROUP;
    int r_a, r_b, r_c, rD;
    int g1;
    int cm, dm;
    FxVec2 base;

    speed = FX32_CONST(0.625);
    speed_target = FX32_CONST(0.625);
    g1 = s_hana_field_wiggler_count / WIGGLER_PATH_A_GROUP - 1;

    r_a = FX_Div(a << 12, g1 << 12);
    r_b = FX_Div((g1 - a) << 12, g1 << 12);
    r_c = FX_Div(b << 12, FX32_CONST(2));
    rD = FX_Div((WIGGLER_PATH_A_GROUP - 1 - b) << 12, FX32_CONST(WIGGLER_PATH_A_GROUP - 1));

    if (a & 1) {
        aim = -DEG(90);
        bob = -DEG(180);
        cm = FX32_CONST(8);
        dm = FX32_CONST(254);
    } else {
        aim = DEG(90);
        bob = 0;
        cm = FX32_CONST(256);
        dm = FX32_CONST(10);
    }

    {
        int ix = 0;
        int delta;

        base.x = 0;
        base.y = 0;
        delta = 0;
        base.x = FX_MUL(cm, r_c) + FX_MUL(dm, rD);
        base.y = (int)((((long long)r_a << 16) + FX32_CONST(0.5)) >> 12) + FX_MUL(r_b, FX32_CONST(176));

        for (; ix < HANA_NUM_SEGMENTS; ix++) {
            seg[ix].x = base.x;
            seg[ix].y = base.y;
            if (aim < 0)
                seg[ix].x += delta;
            else
                seg[ix].x -= delta;
            ang[ix] = aim;
            delta += WIGGLER_FILE_SPACING;
        }
    }

    step_segments_c();
    voice = 0;
    voice_id = NCS_SE_MGS_HWALK;
    state = &WigglerCard::check_off_left_a;
    saved = state;
}

void dScMgHanachan_c::WigglerCard::move_bounce()
{
    int boundary_mask = clamp_to_screen();
    if (boundary_mask != 0) {
        int target_x;
        int target_y;
        int y;
        int x;
        s16 target_angle;
        s16 angle_difference;
        x = seg[1].x;
        y = seg[1].y;
        target_x = x;
        target_y = y;
        if (boundary_mask | (WIGGLER_EDGE_RIGHT | WIGGLER_EDGE_LEFT))
            target_x = FX32_CONST(128);
        if (boundary_mask | (WIGGLER_EDGE_TOP | WIGGLER_EDGE_BOTTOM))
            target_y = FX32_CONST(96);
        target_angle = CoreLib::atan2(target_x - x, -(target_y - y));
        angle_difference = (s16)(target_angle - ang[0]);
        if (angle_difference > DEG(45))
            angle_difference = DEG(45);
        else if (angle_difference < -DEG(45))
            angle_difference = -DEG(45);
        aim = (s16)(ang[1] + angle_difference);
        return;
    }
    {
        int randomX;
        int randomY;
        s16 target_angle;
        s16 angle_difference;
        timer -= 1;
        if (timer >= 0)
            return;
        timer = (s16)(RAND_FX_SCALE(WIGGLER_TURN_JITTER) + WIGGLER_TURN_FRAMES);
        randomX = random_int_internal(&g_actor_rng.value);
        randomY = random_int_internal(&g_actor_rng.value);
        target_angle = CoreLib::atan2(
                ((int)((unsigned int)(randomX & HANA_RAND_MASK) >> 19) * HANA_SCREEN_W) - seg[1].x,
                -(((int)((unsigned int)(randomY & HANA_RAND_MASK) >> 19) * HANA_SCREEN_H) - seg[1].y)
        );
        angle_difference = (s16)(target_angle - ang[0]);
        if (angle_difference > DEG(45))
            angle_difference = DEG(45);
        else if (angle_difference < -DEG(45))
            angle_difference = -DEG(45);
        aim = (s16)(ang[1] + angle_difference);
    }
}

void dScMgHanachan_c::WigglerCard::start_bounce(int)
{
    int ix;
    speed = FX32_CONST(0.625);
    speed_target = FX32_CONST(0.625);
    for (ix = 0; ix < HANA_NUM_SEGMENTS; ix++) {
        seg[ix].x = RAND_FX() << 8;
        seg[ix].y = RAND_FX() * FX32_CONST(0.046875);
        ang[ix] = (short)((unsigned int)random_int_internal(&g_actor_rng.value) >> 0x10);
    }
    aim = (short)((ang[0] + ang[1]) >> 1);
    clamp_to_screen();
    step_segments_c();
    timer = WIGGLER_BOUNCE_FIRST_TURN;
    voice = 0;
    voice_id = NCS_SE_MGS_HWALK;
    state = &WigglerCard::move_bounce;
    saved = state;
}

void dScMgHanachan_c::WigglerCard::check_off_left_b()
{
    int ix;
    s16 v = aim;
    if (v < 0 && seg[0].x < -FX32_CONST(96)) {
        for (ix = 0; ix < HANA_NUM_SEGMENTS; ix++)
            seg[ix].x += FX32_CONST(368);
        return;
    }
    if (v > 0 && seg[0].x > FX32_CONST(352)) {
        for (ix = 0; ix < HANA_NUM_SEGMENTS; ix++)
            seg[ix].x -= FX32_CONST(368);
    }
}

void dScMgHanachan_c::WigglerCard::start_path_b(int idx)
{
    int n1;
    int A, B;
    int p;
    int val_y;
    FxVec2 pos;
    int ix;
    int off;

    speed = FX32_CONST(0.625);
    speed_target = FX32_CONST(0.625);

    n1 = s_hana_field_wiggler_count - 1;
    A = FX_Div(idx << 12, n1 << 12);
    B = FX_Div((n1 - idx) << 12, n1 << 12);

    p = (n1 - WIGGLER_PATH_SPREAD_FROM) << 3;
    val_y = FX_MUL(((WIGGLER_PATH_B_TOP_Y - p) << 12), A) + FX_MUL(((p + WIGGLER_PATH_B_BOTTOM_Y) << 12), B);

    pos.y = 0;
    pos.x = 0;
    pos.y = val_y;

    if (random_int_internal(&g_actor_rng.value) & WIGGLER_RANDOM_HEADING_BIT) {
        aim = -DEG(90);
        pos.x = FX32_CONST(128);
        pos.x += RAND_FX() << 7;
    } else {
        aim = DEG(90);
        pos.x = FX32_CONST(128);
        pos.x -= RAND_FX() << 7;
    }

    for (ix = 0, off = 0; ix < HANA_NUM_SEGMENTS; ix++) {
        seg[ix].x = pos.x;
        seg[ix].y = pos.y;
        if (aim < 0)
            seg[ix].x += off;
        else
            seg[ix].x -= off;
        ang[ix] = aim;
        off += WIGGLER_FILE_SPACING;
    }

    step_segments_c();
    voice = 0;
    voice_id = NCS_SE_MGS_HWALK;
    state = &WigglerCard::check_off_left_b;
    saved = state;
}

void dScMgHanachan_c::WigglerCard::turn_toward_aim()
{
    approach_linear(ang[0], (short)(aim - DEG(45)), DEG(1.40625));
}

void dScMgHanachan_c::WigglerCard::start_path_c(int wiggler_index)
{
    FxVec2 initial_head;
    FxVec2 segment_offset;
    FxVec2 head_offset;
    FxVec2 segment_position;
    FxVec2 head_position;
    int last_index, index_weight, reverse_weight, spacing_offset, segment_index, previous_index;

    bloom = 1;
    flower = WIGGLER_BLOOM_START;
    face_test = WIGGLER_FACE_IDLE;
    bob_rate = WIGGLER_BOB_RATE_SLOW;
    speed = 0;
    speed_target = 0;

    last_index = s_hana_field_wiggler_count - 1;
    index_weight = FX_Div(wiggler_index << 12, last_index << 12);
    reverse_weight = FX_Div((last_index - wiggler_index) << 12, last_index << 12);
    spacing_offset = (last_index - WIGGLER_PATH_SPREAD_FROM) * 8;

    initial_head.y = 0;
    initial_head.y = (int)(((long long)((WIGGLER_PATH_C_TOP_Y - spacing_offset) << 12) * index_weight
                            + FX32_CONST(0.5))
                           >> 12)
            + (int)(((long long)((spacing_offset + WIGGLER_PATH_B_BOTTOM_Y) << 12) * reverse_weight
                     + FX32_CONST(0.5))
                    >> 12);
    initial_head.x = 0;
    if (wiggler_index & 1)
        initial_head.x = FX32_CONST(168);
    else
        initial_head.x = FX32_CONST(56);

    aim = -DEG(180);
    seg[0] = initial_head;
    ang[0] = aim - DEG(45);

    for (segment_index = 1; segment_index < HANA_NUM_SEGMENTS; segment_index++) {
        previous_index = segment_index - 1;
        segment_offset.x = 0;
        segment_offset.y = (segment_index * 2 + WIGGLER_SEGMENT_LENGTH_BASE) << 12;
        segment_offset.rotate((s16)(ang[previous_index] + DEG(45)));
        ang[segment_index] = ang[previous_index] + DEG(45);
        segment_position.set_sum(&seg[previous_index], &segment_offset);
        seg[segment_index].x = segment_position.x;
        seg[segment_index].y = segment_position.y;
    }

    step_segments_c();

    head_offset.x = 0;
    head_offset.y = -FX32_CONST(16);
    ang[0] = aim - DEG(45);
    head_offset.rotate(ang[0]);
    head_position.set_sum(&seg[1], &head_offset);
    seg[0].x = head_position.x;
    seg[0].y = head_position.y;

    state = &WigglerCard::turn_toward_aim;
    saved = state;
}

void dScMgHanachan_c::WigglerCard::spawn(int slot, int round_no)
{
    int ix;

    voice = 0;
    voice_id = 0;
    decoy = 1;
    index = slot;
    tries = 0;
    bob = (short)(random_int_internal(&g_actor_rng.value) & WIGGLER_BOB_PHASE_MASK);
    bob_rate = WIGGLER_BOB_RATE_CRUISE;
    busy = 0;
    bloom = 0;
    face_test = WIGGLER_FACE_CRUISE;
    round = round_no;
    alive = 1;

    for (ix = 0; ix < HANA_NUM_SEGMENTS; ix++)
        stretch[ix] = WIGGLER_STRETCH_START;

    color = (short)hana_pick_unused(slot, WIGGLER_COLOR_ID_MASK);

    switch (s_hana_round_pattern) {
        case WIGGLER_PATTERN_PATH_C:
            start_path_c(slot);
            return;
        case WIGGLER_PATTERN_PATH_B:
            start_path_b(slot);
            return;
        case WIGGLER_PATTERN_BOUNCE:
            start_bounce(slot);
            return;
        case WIGGLER_PATTERN_PATH_A:
        default:
            start_path_a(slot);
            return;
    }
}

s32 dScMgHanachan_c::cleanup_resources()
{
    mg_commit_records();
    return 1;
}

s32 dScMgHanachan_c::render()
{
    draw_score_tally(HANA_TALLY_X, HANA_TALLY_Y, 1);
    hana_popup_draw_all();
    star_popup_draw();

    if (m_phase == &dScMgHanachan_c::phase_play) {
        for (int ix = 0; ix < s_hana_field_wiggler_count; ix++)
            m_wiggler[ix].draw_field();
    } else if (m_phase == &dScMgHanachan_c::phase_result) {
        if ((m_hit != 0 && m_phase_timer < HANA_RESULT_HIT_TOUCH_AT)
            || (m_hit == 0 && m_phase_timer < HANA_RESULT_MISS_STOP_AT)) {
            m_target->draw_field();
        } else {
            for (int ix = 0; ix < s_hana_field_wiggler_count; ix++)
                m_wiggler[ix].draw_field();
        }
    } else if (m_phase == &dScMgHanachan_c::phase_none_b || m_phase == &dScMgHanachan_c::phase_wait_touch) {
        m_target->draw_field();
    }

    m_target->draw_target();

    if (m_phase != &dScMgHanachan_c::phase_wait_intro) {
        int idx = get_game_language();
        OamEntry** e = s_hana_text_sprites_by_language[idx];
        OamEntry* f = e[3];
        draw_oam_sprite(f, HANA_CAPTION_X, HANA_CAPTION_Y, 0);
        mg_draw_number_rotated(HANA_TIMER_X, HANA_TIMER_Y, m_time_left, 1, -1, HANA_TIMER_SCALE, 0);
    }

    return 1;
}

s32 dScMgHanachan_c::behavior()
{
    s_hana_spin_angle[0] = s_hana_spin_angle[0] + DEG(11.25);
    (this->*m_phase)();
    int ix = 0;
    if (s_hana_field_wiggler_count > 0) {
        do {
            m_wiggler[ix].move();
            ix++;
        } while (ix < s_hana_field_wiggler_count);
    }
    int j = 0;
    if (s_hana_field_wiggler_count > 0) {
        do {
            m_wiggler[j].update_sway();
            j++;
        } while (j < s_hana_field_wiggler_count);
    }
    hana_popup_update_all();
    star_popup_update(&m_time_left);
    return 1;
}

void dScMgHanachan_c::phase_none_a()
{ }

void dScMgHanachan_c::phase_wait_touch()
{
    int idx;
    int b;
    m_phase_timer -= 1;
    if (m_phase_timer != 0) {
        idx = g_active_player_slot;
        b = 0;
        if (g_touch_info[idx].held != 0 && g_touch_info[idx].edge != 0)
            b = 1;
        if (b == 0)
            return;
    }
    m_phase = &dScMgHanachan_c::phase_none_a;
}

void dScMgHanachan_c::begin_result_wait()
{
    m_phase_timer = HANA_RESULT_FRAMES_HIT;
    m_phase = &dScMgHanachan_c::phase_wait_touch;
}

void dScMgHanachan_c::phase_none_b()
{ }

void dScMgHanachan_c::set_phase_idle()
{
    m_phase = &dScMgHanachan_c::phase_none_b;
}

void dScMgHanachan_c::phase_result()
{
    int v;
    m_phase_timer -= 1;
    v = m_phase_timer;
    if (v == 0) {
        if (m_hit != 0) {
            mg_set_shared_state(MG_STATE_NEXT_ROUND);
            set_phase_idle();
        } else {
            m_target->decoy = 1;
            mg_set_shared_state(MG_STATE_GAME_OVER);
            begin_result_wait();
        }
        m_prompt_enabled = 0;
    } else if (m_hit != 0) {
        if (v == HANA_RESULT_HIT_TOUCH_AT) {
            m_target->on_touched();
        }
    } else {
        if (v == HANA_RESULT_MISS_STOP_AT) {
            m_target->stop_if_idle();
        }
    }
}

void dScMgHanachan_c::begin_result()
{
    int ix = 0;
    if (ix < s_hana_field_wiggler_count) {
        do {
            m_wiggler[ix].alive = 0;
            ix++;
        } while (ix < s_hana_field_wiggler_count);
    }
    if (m_hit != 0)
        m_phase_timer = HANA_RESULT_FRAMES_HIT;
    else
        m_phase_timer = HANA_RESULT_FRAMES_MISS;
    m_phase = &dScMgHanachan_c::phase_result;
}

void dScMgHanachan_c::phase_play()
{
    FxVec2 a;
    FxVec2 vec;
    FxVec2 popup;
    int b = 0;
    int idx = g_active_player_slot;

    if (g_touch_info[idx].held != 0 && g_touch_info[idx].edge != 0)
        b = 1;

    if (b != 0) {
        WigglerCard* p;
        FxVec2* src;
        a.x = g_touch_info[idx].x << 12;
        a.y = g_touch_info[idx].y << 12;
        p = m_target;
        src = p->seg;
        vec.x = src->x;
        vec.y = src->y;

        if (m_target->is_star_visible() != 0 && m_target->hit_test(&a) != 0) {
            m_hit = 1;
            sound_play_bank2_2_d(NCS_SE_SYS_CORRECT_CHIME);
            p = m_target;
            {
                if (p->state == &WigglerCard::turn_toward_aim)
                    Audio::play_bank2_2_d(NCS_SE_MGS_HNIKO);
                else
                    Audio::play_bank2_2_d(NCS_SE_MGS_HNIKORI);
                if (s_hana_round_pattern == 0)
                    vec.x -= FX32_CONST(40);
                star_popup_start(vec.x, vec.y);
                begin_result();
                return;
            }
        }

        {
            int found = -1;
            int ix = 0;
            WigglerCard* ptr;

            if (s_hana_field_wiggler_count > 0) {
                ptr = m_wiggler;
                do {
                    if (ptr->is_star_visible() != 0 && ptr->hit_test(&a) != 0) {
                        found = ix;
                        break;
                    }
                    ix++;
                    ptr++;
                } while (ix < s_hana_field_wiggler_count);
            }

            if (found != -1) {
                int j;
                WigglerCard* card;
                WigglerCard* sel = m_wiggler + found;
                {
                    if (sel->state == &WigglerCard::turn_toward_aim)
                        Audio::play_bank2_2_d(NCS_SE_MGS_HMEZAME);
                    else
                        Audio::play_bank2_2_d(NCS_SE_MGS_HDAMAGE);
                }

                {
                    j = 0;
                    if (s_hana_field_wiggler_count > 0) {
                        card = m_wiggler;
                        do {
                            FxVec2* s2 = card->seg;
                            vec.x = s2->x;
                            vec.y = s2->y;
                            card->retarget(vec.distance_to(&a));
                            j++;
                            card++;
                        } while (j < s_hana_field_wiggler_count);
                    }
                }

                sound_play_bank2_2_d(NCS_SE_SYS_BUZZER);
                {
                    FxVec2* s3 = sel->seg;
                    popup.x = s3->x;
                    popup.y = s3->y;
                }
                if (s_hana_round_pattern == 0)
                    popup.x -= FX32_CONST(40);
                hana_popup_spawn(popup.x, popup.y);

                {
                    int t = m_time_left - HANA_MISS_PENALTY_SECONDS;
                    if (t < 0)
                        t = 0;
                    m_time_left = t;
                }
            }
        }
    }

    if (approach_linear(m_time_tick, 0, 1) == 0)
        return;

    m_time_tick = HANA_FRAMES_PER_SECOND;
    if (approach_linear(m_time_left, 0, 1) != 0) {
        sound_play_bank2_2_d(NCS_SE_SYS_BUZZER);
        begin_result();
    }

    if (m_time_left > HANA_COUNT_SOUND_1_ABOVE)
        Audio::play_bank2_2_d(NCS_SE_MGT_COUNT_TIMER_1);
    else
        Audio::play_bank2_2_d(NCS_SE_MGT_COUNT_TIMER_0);
}

void dScMgHanachan_c::begin_play()
{
    m_phase_timer = HANA_PLAY_FRAMES;
    m_phase = &dScMgHanachan_c::phase_play;
}

void dScMgHanachan_c::phase_wait_intro()
{
    if (approach_linear(m_delay, 0, 1) == 0)
        return;
    free_gfx_slots_by_id(MG_BANNER_NONE);
    if (m_prompt_blink_count == 0) {
        m_prompt_enabled = 1;
        m_prompt_blink_count = 1;
        m_prompt_blink_timer = 0;
    }
    begin_play();
}

void dScMgHanachan_c::phase_setup_round()
{
    if ((s32)m_level < HANA_SCRIPTED_LEVELS) {
        int bc = m_level;
        s_hana_round_pattern = s_hana_round_patterns[bc];
        s_hana_field_wiggler_count = s_hana_field_wiggler_counts[bc];
    } else {
        int ret = hana_pick_move_kind();
        s_hana_round_pattern = ret;
        if (ret == WIGGLER_PATTERN_PATH_A) {
            s_hana_field_wiggler_count = HANA_ALL_MOVES_WIGGLERS;
        } else {
            unsigned int rnd = random_int_internal(&g_actor_rng.value) & HANA_RAND_MASK;
            s_hana_field_wiggler_count
                    = ((int)(rnd >> 19) * HANA_RANDOM_WIGGLER_SPAN >> 12) + HANA_MIN_RANDOM_WIGGLERS;
        }
    }

    if (m_level < HANA_SCRIPTED_LEVELS)
        hana_choose_star_wiggler(HANA_STARS_SCRIPTED);
    else
        hana_choose_star_wiggler(HANA_STARS_RANDOM);

    {
        int ix = 0;
        if (s_hana_field_wiggler_count > 0) {
            WigglerCard* p = m_wiggler;
            do {
                p->spawn(ix, m_level);
                ix++;
                p++;
            } while (ix < s_hana_field_wiggler_count);
        }
    }

    {
        unsigned int rnd = random_int_internal(&g_actor_rng.value) & HANA_RAND_MASK;
        int k = (int)(rnd >> 19) * s_hana_field_wiggler_count >> 12;
        m_target = m_wiggler + k;
        m_target->decoy = 0;
        m_delay = HANA_INTRO_FRAMES;
        mg_show_banner(MG_BANNER_LEVEL, HANA_BANNER_X, HANA_BANNER_Y, 1, -1, MG_BANNER_STYLE_AUTO);
        m_time_tick = HANA_FRAMES_PER_SECOND;
        m_hit = 0;
        m_phase = &dScMgHanachan_c::phase_wait_intro;
    }
}

inline u32 dScMgBase_c::get_level() const
{
    return m_level;
}

void dScMgHanachan_c::start_round(int state)
{
    if (state == MG_STATE_NEXT_ROUND) {
        m_level = get_level() + 1;
        if (m_level > HANA_MAX_LEVEL)
            m_level = HANA_MAX_LEVEL;
    } else if (state == MG_STATE_GAME_OVER) {
        m_level = 0;
        if (m_level > HANA_MAX_LEVEL)
            m_level = HANA_MAX_LEVEL;
        if (g_mg_scene != 0)
            g_mg_scene->m_hud_score = 0;
        mg_submit_score(m_hud_score);
        m_time_left = HANA_ROUND_SECONDS;
    } else {
        int v = m_level;
        if (g_mg_scene != 0)
            g_mg_scene->m_hud_score = v;
        m_time_left = HANA_ROUND_SECONDS;
    }
    hana_popup_clear_all();
    star_popup_clear();
    phase_setup_round();
}

s32 dScMgHanachan_c::init_resources()
{
    void* ncg;
    void* ncl;

    hana_load_background();
    ncg = load_file(ASSET_D_2D_MG_HANA_SAGASE_NCG_BIN);
    ncl = load_file(ASSET_D_2D_MG_HANA_SAGASE_NCL_BIN);
    decompress_lz16(ncg, G2_GetOBJCharPtr());
    decompress_lz16(ncg, G2S_GetOBJCharPtr());
    GXS_LoadOBJPltt(ncl, 0, HANA_OBJ_PLTT_BYTES);
    GX_LoadOBJPltt(ncl, 0, HANA_OBJ_PLTT_BYTES);
    deallocate(ncg);
    deallocate(ncl);
    m_credits = s_hana_start_credits;
    m_credits_shown = m_credits;
    mg_set_top_screen_y_offset(HANA_TOP_SCREEN_Y_OFFSET);
    start_round(-1);
    *s_hana_background_parts[0] = (*s_hana_background_parts[0] & HANA_BGPART_KEEP_MASK) | HANA_BGPART_SET;
    *s_hana_background_parts[1] = (*s_hana_background_parts[1] & HANA_BGPART_KEEP_MASK) | HANA_BGPART_SET;
    *s_hana_background_parts[2] = (*s_hana_background_parts[2] & HANA_BGPART_KEEP_MASK) | HANA_BGPART_SET;
    *s_hana_background_parts[3] = (*s_hana_background_parts[3] & HANA_BGPART_KEEP_MASK) | HANA_BGPART_SET;
    *s_hana_background_parts[4] = (*s_hana_background_parts[4] & HANA_BGPART_KEEP_MASK) | HANA_BGPART_SET;
    *s_hana_background_parts[5] = (*s_hana_background_parts[5] & HANA_BGPART_KEEP_MASK) | HANA_BGPART_SET;
    *s_hana_background_parts[6] = (*s_hana_background_parts[6] & HANA_BGPART_KEEP_MASK) | HANA_BGPART_SET;
    *s_hana_background_parts[7] = (*s_hana_background_parts[7] & HANA_BGPART_KEEP_MASK) | HANA_BGPART_SET;
    *s_hana_background_parts[8] = (*s_hana_background_parts[8] & HANA_BGPART_KEEP_MASK) | HANA_BGPART_SET;
    *s_hana_background_parts[9] = (*s_hana_background_parts[9] & HANA_BGPART_KEEP_MASK) | HANA_BGPART_SET;
    *s_hana_background_parts[10] = (*s_hana_background_parts[10] & HANA_BGPART_KEEP_MASK) | HANA_BGPART_SET;
    *s_hana_background_parts[11] = (*s_hana_background_parts[11] & HANA_BGPART_KEEP_MASK) | HANA_BGPART_SET;
    return 1;
}

extern "C" {
void hana_load_background(void)
{
    void* ncg = load_file(ASSET_D_2D_MG_BG_HANA_SAGASE1_NCG_BIN);
    void* nsc = load_file(ASSET_D_2D_MG_BG_HANA_SAGASE1_NSC_BIN);
    void* ncl = load_file(ASSET_D_2D_MG_BG_HANA_SAGASE1_NCL_BIN);
    G2_SetBG3Priority(1);
    G2_SetBG3ControlText(
            GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x3000, GX_BG_CHARBASE_0x14000
    );
    decompress_lz16(ncg, (void*)G2_GetBG3CharPtr());
    GX_LoadBG3Scr(nsc, 0, HANA_SCREEN_BYTES);
    GX_LoadBGPltt(ncl, HANA_BG_PLTT_OFFSET, HANA_BG_PLTT_BYTES);
    g_main_screen_layers |= DISPLAY_LAYER_BG3;
    deallocate(ncg);
    deallocate(nsc);
    deallocate(ncl);

    ncg = load_file(ASSET_D_2D_MG_BG_HANA_SAGASE2_NCG_BIN);
    nsc = load_file(ASSET_D_2D_MG_BG_HANA_SAGASE2_NSC_BIN);
    ncl = load_file(ASSET_D_2D_MG_BG_HANA_SAGASE2_NCL_BIN);
    G2S_SetBG3Priority(HANA_SUB_BG3_PRIORITY);
    G2S_SetBG3ControlText(
            GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x3000, GX_BG_CHARBASE_0x14000
    );
    decompress_lz16(ncg, G2S_GetBG3CharPtr());
    GXS_LoadBG3Scr(nsc, 0, HANA_SCREEN_BYTES);
    GXS_LoadBGPltt(ncl, HANA_BG_PLTT_OFFSET, HANA_BG_PLTT_BYTES);
    g_sub_screen_layers |= DISPLAY_LAYER_BG3;
    deallocate(ncg);
    deallocate(nsc);
    deallocate(ncl);
}

OamEntry s_wiggler_sprite0_oam[1] = { { 0x80e0, 0xc1f0, 0x0018, 0xffff } };
OamEntry* s_wiggler_sprite0 = s_wiggler_sprite0_oam;
OamEntry s_wiggler_sprite1_oam[1] = { { 0x80e0, 0xc1f0, 0x0100, 0xffff } };
OamEntry* s_wiggler_sprite1 = s_wiggler_sprite1_oam;
OamEntry s_wiggler_sprite2_oam[1] = { { 0x80e0, 0xc1f0, 0x0000, 0xffff } };
OamEntry* s_wiggler_sprite2 = s_wiggler_sprite2_oam;
extern OamEntry* s_wiggler_sprite3;
OamEntry s_wiggler_sprite4_oam[1] = { { 0x80e0, 0xc1f0, 0x1006, 0xffff } };
OamEntry* s_wiggler_sprite4 = s_wiggler_sprite4_oam;
OamEntry s_wiggler_sprite5_oam[1] = { { 0x80e8, 0xc1f0, 0x010e, 0xffff } };
OamEntry s_wiggler_sprite6_oam[1] = { { 0x80e8, 0xc1f0, 0x1112, 0xffff } };
OamEntry* s_hana_background_parts_b[] = { s_wiggler_sprite5_oam, s_wiggler_sprite6_oam };

OamEntry* s_wiggler_sprites[11] = {
    s_wiggler_sprite0,
    s_wiggler_sprite1,
    s_wiggler_sprite2,
    s_wiggler_sprite3,
    s_wiggler_sprite4,
    s_hana_background_parts_b[0],
    s_hana_background_parts_b[1],
    (OamEntry*)s_hana_background_parts[0],
    (OamEntry*)s_hana_background_parts[3],
    (OamEntry*)s_hana_background_parts[6],
    (OamEntry*)s_hana_background_parts[9],
};
}
