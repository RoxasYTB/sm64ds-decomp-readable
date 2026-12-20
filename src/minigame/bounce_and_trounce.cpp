enum DSMgJump2AssetId {
    ASSET_D_2D_MG_JUMP_NCL_BIN = 0x00d1,
    ASSET_JUMP_BACK01_BMD = 0x0203,
    ASSET_JUMP_BACK02_BMD = 0x0204
};

#include "minigame/bounce_and_trounce.h"

#define JUMP2_START_HEYHOS      3
#define JUMP2_MAX_HEYHOS        6
#define JUMP2_NUM_POPUPS        0x10
#define JUMP2_NUM_PLAYERS       3
#define JUMP2_MAX_LIVES         3
#define JUMP2_OBJ_PLTT_BYTES    0x80
#define JUMP2_TOP_SCREEN_Y_OFFSET 0x10
#define JUMP2_INTRO_FRAMES      120
#define JUMP2_SETTLE_FRAMES     240
#define JUMP2_SETTLE_SPEEDUP    6
#define JUMP2_MIN_SETTLE_FRAMES 0x3c
#define JUMP2_TUNING_BASE       0x1600
#define JUMP2_TUNING_MAX        0x2200
#define JUMP2_COMBO_FOURTH      3
#define JUMP2_COMBO_FIFTH       0xa
#define JUMP2_COMBO_SIXTH       0x14
#define JUMP2_END_FRAMES        32
#define JUMP2_PARTICLE_LIFE_FRAMES 0xf0
#define JUMP2_PARTICLE_INTERVAL 0x2c
#define JUMP2_LIFE_X            0x6e
#define JUMP2_LIFE_Y            12
#define JUMP2_LIFE_STEP         0x12
#define JUMP2_POPUP_LIFE_FRAMES 0x80
#include "nitro/hw/io_registers.h"
#include "nitro/gx/gx_3d_immediate_commands.h"
#include "nitro/gx/gx_3d_immediate_light.h"
#include "engine/model/model_simple.h"
#include "engine/file/shared_file_ref.h"
#include "base_types.h"
#include "game/game_decls.h"
#include "engine/math/vector_2d.h"
#include "engine/particle/particle_engine.h"
#include "engine/math/approach.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "nitro/gx/gx_vram_load.h"
#include "nitro/gx/gx_3d_engine.h"
#include "nitro/fx/fx_coprocessor.h"
#include "nitro/gx/gx_background_control.h"
#include "game/actor/spawn_params.h"
extern const s16 FX_SinCosTable_[];

typedef void (dScMgJump2_c::*d_sc_mg_jump2_c_state)();

extern ModelFileRef g_ov006_jump_back01_model_file;
extern ModelFileRef s_jump2_back02_model_file;

extern "C" {
extern struct BounceScorePopupLink* s_jump2_popup_list;
extern int s_jump2_popup_count;
extern struct BounceScorePopup* s_jump2_popups;
extern SharedFileRef* s_jump2_back_file;
void mg_commit_records(void);
int get_game_language(void);
struct OamEntry;
struct Mat2x2;
void draw_oam_sprite(OamEntry* attr, int x, int y, Mat2x2* mtx);
void render_oam_main_screen(OamEntry* oam, int x, int y, int palette, int priority);
extern void mg_submit_score(int);
extern void mg_set_shared_state(int);
extern int s_jump_combo_count;
extern int s_heyho_unsettled_count;
extern int s_heyho_count;
extern int s_jump3_d_marios_left;
extern void* load_file(int handle);
extern void decompress_lz16(void* src, void* dst);

int s_jump2_ncg_by_language[5] = { 208, 210, 205, 206, 207 };
extern OamEntry* s_mg_text_sprites_english[];
extern OamEntry* s_mg_text_sprites_spanish[];
extern OamEntry* s_mg_text_sprites_french[];
extern OamEntry* s_mg_text_sprites_german[];
extern OamEntry* s_mg_text_sprites_italian[];
OamEntry** s_jump2_text_sprites_by_language[] = { s_mg_text_sprites_english,
                                                 s_mg_text_sprites_spanish,
                                                 s_mg_text_sprites_french,
                                                 s_mg_text_sprites_german,
                                                 s_mg_text_sprites_italian };
extern int mg_get_top_screen_y_offset(void);
extern int jump3_d_init_pool(void* base, int count);
extern u8 g_main_screen_layers;
}
void jump2_popup_update_all(void);
extern int jump3_d_all_idle(void);
extern int heyho_all_idle(void);
extern void heyho_separate_all(void);
extern void jump3_d_update_all(void);
extern void heyho_settle_all(void);
extern void jump3_d_set_tuning(int a);
extern void jump3_d_start_round_layout(void);
extern void jump3_d_set_low_gravity(void);
extern void heyho_react_all(void);
extern int heyho_init_pool(HostShyGuy* ptr, int n);

BounceScorePopup::BounceScorePopup()
{ }

dScMgJump2_c* d_sc_mg_jump2_c_class_init()
{
    return new dScMgJump2_c;
}

BaseSpawnInfo<dScMgJump2_c> g_profile_mg_jump2 = {
    d_sc_mg_jump2_c_class_init,
    0x175,
    0x175,
};

void dScMgJump2_c::start_round(int)
{
    jump3_d_disable_input();
    jump3_d_arrange(0, 0);
    s_heyho_count = JUMP2_START_HEYHOS;
    heyho_spawn_all(0, 0);
    jump2_popup_clear_all();
    begin_intro();
}

int dScMgJump2_c::can_end_state(int)
{
    puff_clear_all(0, 0);
    return 1;
}

s32 dScMgJump2_c::init_resources()
{
    void *tiles, *palette;
    s32 fov;
    void* bmd_file;

    tiles = load_file(s_jump2_ncg_by_language[get_game_language()]);
    palette = load_file(ASSET_D_2D_MG_JUMP_NCL_BIN);
    decompress_lz16(tiles, G2_GetOBJCharPtr());
    GX_LoadOBJPltt(palette, 0, JUMP2_OBJ_PLTT_BYTES);
    deallocate(tiles);
    deallocate(palette);

    g_main_screen_layers = DISPLAY_LAYER_BG0 | DISPLAY_LAYER_OBJ;
    G3X_SetFog(false, 0, 2, 0x1000);
    initialise_vram_globals();
    G2_SetBG0Priority(1);
    fov = FX_Div(FX32_CONST(192), FX_SinCosTable_[256 * 2]);

    this->m_cameras[0].m_look_at.x = 0;
    this->m_cameras[0].m_look_at.y = -FX32_CONST(100);
    this->m_cameras[0].m_look_at.z = 0;
    this->m_cameras[0].m_pos.x = 0;
    this->m_cameras[0].m_pos.y = 0;
    this->m_cameras[0].m_pos.z = fov;
    this->m_cameras[0].m_fov_angle = DEG(11.25);
    camera_update_matrices(&m_cameras[0]);

    this->m_cameras[1].m_look_at.x = 0;
    this->m_cameras[1].m_look_at.y = FX32_CONST(130);
    this->m_cameras[1].m_look_at.z = 0;
    this->m_cameras[1].m_pos.x = 0;
    this->m_cameras[1].m_pos.y = 0;
    this->m_cameras[1].m_pos.z = fov;
    this->m_cameras[1].m_fov_angle = DEG(11.25);
    camera_update_matrices(&m_cameras[1]);

    if (heyho_init_pool(m_heyhos, JUMP2_MAX_HEYHOS) == 0)
        return 0;

    jump2_popup_init_pool((int)m_popups, JUMP2_NUM_POPUPS);

    s_heyho_score_popups = 1;
    if (jump3_d_init_pool(m_players, JUMP2_NUM_PLAYERS) == 0)
        return 0;

    s_jump2_back_file = &s_jump2_back02_model_file;
    bmd_file = dExtSimpleModel_c::load_file(s_jump2_back02_model_file);

    if (m_model.set_file((BMDFile*)bmd_file, 1, -1) == 0) {
        matrix4_x3_from_translation(&g_scratch_mtx, 0, 0, 0);
        m_model.mat4x3 = g_scratch_mtx;
        return 0;
    }

    mg_set_top_screen_y_offset(JUMP2_TOP_SCREEN_Y_OFFSET);
    start_round(-1);
    return 1;
}

void dScMgJump2_c::begin_intro()
{
    m_state_timer = JUMP2_INTRO_FRAMES;
    m_texture_offset_t = 0;
    m_texture_scroll_rate = DEG(90);
    m_state = &dScMgJump2_c::step_intro;
}

void dScMgJump2_c::step_intro()
{
    m_state_timer--;
    if (m_state_timer == 0) {
        if (m_prompt_blink_count == 0) {
            m_prompt_enabled = 1;
            m_prompt_blink_count = 1;
            m_prompt_blink_timer = 0;
        }
        jump3_d_start_round_layout();
        begin_play();
    }
    heyho_separate_all();
}

void dScMgJump2_c::begin_play()
{
    m_state_timer = JUMP2_SETTLE_FRAMES;
    m_state = &dScMgJump2_c::step_play;
}

void dScMgJump2_c::step_play()
{
    s16 done;
    int prev_score = s_jump_combo_count;
    int mode;

    m_texture_offset_t += m_texture_scroll_rate >> 12;
    if (m_texture_offset_t > FX32_CONST(1.0))
        m_texture_offset_t -= FX32_CONST(1.0);

    done = 0;
    mode = s_heyho_unsettled_count;
    switch (mode) {
        case 0:
            done = 1;
            break;
        case 1:
            if (approach_linear2(m_state_timer, 0, 2))
                done = 1;
            break;
        default:
            if (approach_linear2(m_state_timer, 0, 1))
                done = 1;
            break;
    }

    if (done != 0 && s_heyho_unsettled_count < s_heyho_count) {
        int value;
        s16 countdown;
        heyho_settle_all();
        m_state_timer = JUMP2_SETTLE_FRAMES - s_jump_combo_count * JUMP2_SETTLE_SPEEDUP;
        countdown = m_state_timer;
        if (countdown < JUMP2_MIN_SETTLE_FRAMES)
            countdown = JUMP2_MIN_SETTLE_FRAMES;
        m_state_timer = countdown;
        value = (s_jump_combo_count << 4) + JUMP2_TUNING_BASE;
        if (value > JUMP2_TUNING_MAX)
            value = JUMP2_TUNING_MAX;
        jump3_d_set_tuning(value);
    }

    heyho_separate_all();
    jump3_d_update_all();

    if (prev_score != s_jump_combo_count) {
        switch (s_jump_combo_count) {
            case JUMP2_COMBO_FOURTH:
                s_heyho_count = 4;
                m_prompt_enabled = 0;
                break;
            case JUMP2_COMBO_FIFTH:
                s_heyho_count = 5;
                break;
            case JUMP2_COMBO_SIXTH:
                s_heyho_count = JUMP2_MAX_HEYHOS;
                break;
        }
        mg_submit_score(s_jump_combo_count);
    }

    if (s_jump3_d_marios_left != 0)
        return;
    begin_end();
}

void dScMgJump2_c::begin_end()
{
    m_state_timer = JUMP2_END_FRAMES;
    m_state = &dScMgJump2_c::state_end;
}

void dScMgJump2_c::state_end()
{
    m_texture_offset_t += m_texture_scroll_rate >> 12;
    if (m_texture_offset_t > FX32_CONST(1.0))
        m_texture_offset_t -= FX32_CONST(1.0);
    heyho_separate_all();
    jump3_d_update_all();
    if (approach_linear2(m_state_timer, 0, 1) == 0) {
        return;
    }
    jump3_d_set_low_gravity();
    heyho_react_all();
    m_state = &dScMgJump2_c::step_result;
}

void dScMgJump2_c::step_result()
{
    if (jump3_d_all_idle()) {
        if (heyho_all_idle()) {
            mg_submit_score(s_jump_combo_count);
            mg_set_shared_state(MG_STATE_GAME_OVER);
            m_prompt_enabled = 0;
            m_state = &dScMgJump2_c::step_idle;
        }
    }
    heyho_separate_all();
    jump3_d_update_all();
}

void dScMgJump2_c::step_idle()
{ }

s32 dScMgJump2_c::behavior()
{
    mParticleID = ParticleFx::EffectSystem::new_clean_particle(
            mParticleID, JUMP2_PARTICLE_LIFE_FRAMES, FX32_CONST(1024), FX32_CONST(2048), -FX32_CONST(1152), 0
    );
    ParticleFx::EffectSystem* system = ParticleFx::EffectSystem::from_unique_id(mParticleID);
    if (system != 0) {
        system->callback_scale = FX32_CONST(4.0);
        system->emit_interval = JUMP2_PARTICLE_INTERVAL;
    }
    jump2_popup_update_all();
    (this->*m_state)();
    return 1;
}

void jump2_set_lights(void)
{
    FxVec3 light0;
    FxVec3 light1;
    G3_LightColor(GX_LIGHTID_0, GX_RGB(31, 31, 31));
    G3_LightColor(GX_LIGHTID_1, GX_RGB(31, 31, 31));
    light0.x = 0;
    light0.y = 0;
    light0.z = -FX32_CONST(0.998);
    vec3_rotate_x(&light0, DEG(45));
    vec3_rotate_y(&light0, 0);
    G3_LightVector(GX_LIGHTID_0, light0.x, light0.y, light0.z);
    light1.z = -FX32_CONST(0.998);
    light1.x = 0;
    light1.y = 0;
    G3_MtxMode(GX_MTXMODE_POSITION_VECTOR);
    G3_Identity();
    vec3_rotate_x(&light1, DEG(45));
    vec3_rotate_y(&light1, 0);
    G3_LightVector(GX_LIGHTID_1, light1.x, light1.y, light1.z);
}

struct MaterialScrollView {
    u8 prefix[0x18];
    s32 texture_offset_t;
};

s32 dScMgJump2_c::render()
{
    MaterialScrollView* material;
    int count;
    int x;
    int i;

    mg_draw_top_right_counter(s_jump_combo_count, 4);
    jump2_popup_draw_all();
    jump2_set_lights();
    matrix4_x3_from_translation(&g_scratch_mtx, 0, -FX32_CONST(339), -FX32_CONST(160));
    m_model.mat4x3 = g_scratch_mtx;

    VecFx32 scale = s_jump2_render_scale;

    {
        ModelParts* components = &m_model.data;
        material = (MaterialScrollView*)components->materials;
        components->set_material_tex_coord_gen(1, 0);
    }
    material->texture_offset_t = m_texture_offset_t;
    m_model.render(&scale);

    jump3_d_draw_all();
    heyho_draw_all();

    if (m_draw_sub_screen == 1) {
        x = JUMP2_LIFE_X;
        count = s_jump3_d_marios_left;
        for (i = 0; i < JUMP2_MAX_LIVES; i++) {
            if (i >= count) {
                int idx = get_game_language();
                draw_oam_sprite(s_jump2_text_sprites_by_language[idx][1], x, JUMP2_LIFE_Y, 0);
            } else {
                render_oam_main_screen(s_jump_life_icon_sprite, x, JUMP2_LIFE_Y, -1, -1);
            }
            x += JUMP2_LIFE_STEP;
        }
    }

    return 1;
}

s32 dScMgJump2_c::cleanup_resources()
{
    s_jump2_back_file->release();
    s_jump2_back_file = 0;
    mg_commit_records();
    return 1;
}

void jump2_popup_init_pool(int table, int count)
{
    s_jump2_popups = (struct BounceScorePopup*)table;
    s_jump2_popup_count = count;
    s_jump2_popup_digit_base = 0;
}

void jump2_popup_spawn(int x, int y, int number)
{
    int i;
    for (i = s_jump2_popup_count - 1; i >= 0; i--) {
        if (s_jump2_popups[i].active == 0) {
            s_jump2_popups[i].spawn(x, y, number);
            return;
        }
    }
}

void jump2_popup_clear_all(void)
{
    int i;
    for (i = 0; i < s_jump2_popup_count; i++) {
        s_jump2_popups[i].active = 0;
    }
    s_jump2_popup_list = 0;
}

void jump2_popup_update_all(void)
{
    int i;
    for (i = 0; i < s_jump2_popup_count; i++) {
        s_jump2_popups[i].tick_reel();
    }
}

void jump2_popup_draw_all(void)
{
    BounceScorePopupLink* node;
    for (node = s_jump2_popup_list; node != 0; node = node->next)
        ((BounceScorePopup*)node)->draw_number();
}

void BounceScorePopupLink::attach_to()
{
    next = s_jump2_popup_list;
    s_jump2_popup_list = this;
}

void BounceScorePopupLink::unlink()
{
    struct BounceScorePopupLink* prev = s_jump2_popup_list;
    if (prev == this) {
        s_jump2_popup_list = this->next;
        return;
    }
    struct BounceScorePopupLink* cur = prev->next;
    while (cur) {
        if (cur == this) {
            prev->next = this->next;
            return;
        }
        prev = cur;
        cur = cur->next;
    }
}

void BounceScorePopup ::spawn(int start_x, int start_y, int value)
{
    x = start_x;
    y = start_y;
    speed.x = 0;
    speed.y = FX32_CONST(4);
    target_x = start_x;
    target_y = start_y - FX32_CONST(64);
    if (target_y < FX32_CONST(8) && target_y > -(mg_get_top_screen_y_offset() << 12))
        target_y = FX32_CONST(8);
    else if (target_y < -FX32_CONST(184) - (mg_get_top_screen_y_offset() << 12))
        target_y = -FX32_CONST(184) - (mg_get_top_screen_y_offset() << 12);
    life = JUMP2_POPUP_LIFE_FRAMES;
    active = 1;
    number = (short)value;
    attach_to();
}

void BounceScorePopup::tick_reel()
{
    if (active == 0)
        return;
    if (approach_linear2(life, 0, 1) != 0) {
        unlink();
        active = 0;
    }
    approach_linear(x, target_x, speed.x);
    approach_linear(y, target_y, speed.y);
    speed.scale_by(FX32_CONST(0.9375));
}

void BounceScorePopup::draw_number()
{
    if (active == 0)
        return;
    mg_draw_big_number(x >> 12, y >> 12, number, -1, -1, 0, s_jump2_popup_digit_base);
}

BounceScorePopup::~BounceScorePopup()
{ }

ModelFileRef g_ov006_jump_back01_model_file(ASSET_JUMP_BACK01_BMD);
ModelFileRef s_jump2_back02_model_file(ASSET_JUMP_BACK02_BMD);
