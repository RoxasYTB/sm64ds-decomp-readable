#include "minigame/bounce_and_pounce.h"

#define JUMP_FIRST_RANDOM_LEVEL 0xf
#define JUMP_NUM_RANDOM_LAYOUTS 10
#define JUMP_LEVEL_FIFTH_HEYHO  20
#define JUMP_LEVEL_SIXTH_HEYHO  25
#define JUMP_BONUS_PERIOD       5
#define JUMP_MAX_LIVES          3
#define JUMP_MAX_HEYHOS         6
#define JUMP_RESTORE_FRAMES     60
#define JUMP_OBJ_PLTT_BYTES     0x80
#define JUMP_TOP_SCREEN_Y_OFFSET 0x10
#define JUMP_INTRO_FRAMES       120
#define JUMP_LEVEL_BANNER_FRAME 0x77
#define JUMP_BANNER_X           0x80
#define JUMP_BANNER_Y           0x60
#define JUMP_END_FRAMES         32
#define JUMP_TALLY_X            0xe0
#define JUMP_TALLY_Y            0x14
#define JUMP_LIFE_X             0x6e
#define JUMP_LIFE_Y             12
#define JUMP_LIFE_STEP          0x12
#include "nitro/hw/io_registers.h"
#include "nitro/gx/gx_3d_immediate_light.h"
#include "game/game_decls.h"
#include "engine/file/shared_file_ref.h"
#include "base_types.h"
#include "audio/sound_player.h"
#include "engine/math/approach.h"
#include "nitro/gx/gx_3d_engine.h"
#include "nitro/fx/fx_coprocessor.h"
#include "engine/math/calc.h"
#include "game/actor/spawn_params.h"
#include "minigame/minigame_banner_ids.h"
#include "minigame/minigame_limits.h"

#define ASSET_JUMP_BACK01_BMD 0x0203
#define ASSET_JUMP_BACK02_BMD 0x0204

#define ASSET_D_2D_MG_JUMP_NCL_BIN 0x00d1

dScMgJump_c* d_sc_mg_jump_c_class_init();

BaseSpawnInfo<dScMgJump_c> g_profile_mg_jump = {
    d_sc_mg_jump_c_class_init,
    0x174,
    0x174,
};

#include "engine/math/course_random.h"
#include "nitro/gx/gx_vram_load.h"
#include "nitro/gx/gx_background_control.h"
#include "engine/math/matrix_stack.h"
#include "audio/sound_ids.h"
extern const s16 FX_SinCosTable_[];

struct MaterialState {
    u32 texture_id;
    u32 palette_id;
    fx32 tex_scale_s;
    fx32 tex_scale_t;
    u16 tex_rotation;
    u16 pad_12;
    fx32 tex_trans_s;
    fx32 tex_trans_t;
    u32 tex_image_param;
    u32 tex_pltt_base;
    u32 polygon_attr;
    u32 dif_amb;
    u32 spe_emi;
};
typedef char MaterialStateSizeMustBe0x30[sizeof(MaterialState) == 0x30 ? 1 : -1];

extern ModelFileRef g_jump_back02_model_file;
extern ModelFileRef g_jump_back01_model_file;
extern SharedFileRef* s_jump_back_file;

extern "C" {
void mg_commit_records(void);
void mg_draw_score_tally(void* a, int b, int c, int d);
int get_game_language(void);
struct OamEntry;
struct Mat2x2;
void draw_oam_sprite(OamEntry* attr, int x, int y, Mat2x2* mtx);
void render_oam_main_screen(OamEntry* oam, int x, int y, int palette, int priority);
void free_gfx_slots_by_id(int arg);
void* load_file(int handle);
void decompress_lz16(void* src, void* dst);

int jump3_d_init_pool(void* base, int count);

int s_jump_last_pick = -1;
VecFx32 s_jump_render_scale = { 0x2800, 0x2800, 0x1000 };
extern u8 g_main_screen_layers;
extern int s_jump3_d_mario_count;
extern int s_heyho_unsettled_count;
extern int s_jump3_d_risen_out_count;

int s_jump_ncg_by_language[5] = { 208, 210, 205, 206, 207 };
extern OamEntry* s_mg_text_sprites_english[];
extern OamEntry* s_mg_text_sprites_spanish[];
extern OamEntry* s_mg_text_sprites_french[];
extern OamEntry* s_mg_text_sprites_german[];
extern OamEntry* s_mg_text_sprites_italian[];
OamEntry** s_jump_text_sprites_by_language[] = { s_mg_text_sprites_english,
                                                s_mg_text_sprites_spanish,
                                                s_mg_text_sprites_french,
                                                s_mg_text_sprites_german,
                                                s_mg_text_sprites_italian };
}
void heyho_react_all(void);
void heyho_separate_all(void);
void jump3_d_update_all(void);
void jump3_d_set_low_gravity(void);
void jump3_d_stop_gravity(void);
void jump3_d_start_round_layout(void);
int jump3_d_all_idle(void);
int heyho_all_idle(void);
int heyho_init_pool(HostShyGuy* ptr, int n);
void jump3_d_enable_input(void);

dScMgJump_c* d_sc_mg_jump_c_class_init(void)
{
    return new dScMgJump_c;
}

void dScMgJump_c::start_round(int arg)
{
    u32 idx;

    if (arg == MG_STATE_ROUND_CLEAR) {
        m_level = m_level + 1;
        if (m_level > FX32_CONST(2.4409179688))
            m_level = FX32_CONST(2.4409179688);
    } else if (arg == MG_STATE_GAME_OVER) {
        m_level = 0;
        if (m_level > FX32_CONST(2.4409179688))
            m_level = FX32_CONST(2.4409179688);
        if (g_mg_scene != 0)
            g_mg_scene->m_hud_score = 0;
        mg_submit_score(m_hud_score);
    } else {
        u32 count = m_level;
        if (g_mg_scene != 0)
            g_mg_scene->m_hud_score = count;
    }

    if (m_level != 0)
        jump3_d_disable_input();
    else
        jump3_d_enable_input();

    if (m_level < JUMP_FIRST_RANDOM_LEVEL) {
        idx = m_level;
    } else {
        do {
            idx = RAND_FX_SCALE(JUMP_NUM_RANDOM_LAYOUTS);
        } while (idx == s_jump_last_pick);
        s_jump_last_pick = idx;
    }

    jump3_d_arrange(m_level, idx);

    if (m_level < JUMP_FIRST_RANDOM_LEVEL)
        s_heyho_count = 3;
    else if (m_level < JUMP_LEVEL_FIFTH_HEYHO)
        s_heyho_count = 4;
    else if (m_level < JUMP_LEVEL_SIXTH_HEYHO)
        s_heyho_count = 5;
    else
        s_heyho_count = JUMP_MAX_HEYHOS;

    heyho_spawn_all((void*)m_level, idx);
    begin_intro();
}

int dScMgJump_c::can_end_state(int sel)
{
    if (sel == MG_STATE_ROUND_CLEAR) {
        if (m_level % JUMP_BONUS_PERIOD == JUMP_BONUS_PERIOD - 1) {
            if (approach_linear2(m_state_timer, 0, 1) != 0) {
                if (s_jump3_d_marios_left < JUMP_MAX_LIVES) {
                    jump3_d_restore_count();
                    sound_play_bank2_2_d(NCS_SE_SYS_CORRECT_CHIME);
                    m_state_timer = JUMP_RESTORE_FRAMES;
                    return 0;
                }
            } else {
                return 0;
            }
        }
    }
    puff_clear_all(0, 0);
    return 1;
}

s32 dScMgJump_c::init_resources()
{
    s32 idx;
    void *obj_chars, *obj_palette;
    s32 fov;
    void* model_file;
    int r;

    idx = get_game_language();
    obj_chars = load_file(s_jump_ncg_by_language[idx]);
    obj_palette = load_file(ASSET_D_2D_MG_JUMP_NCL_BIN);
    decompress_lz16(obj_chars, G2_GetOBJCharPtr());
    GX_LoadOBJPltt(obj_palette, 0, JUMP_OBJ_PLTT_BYTES);
    deallocate(obj_chars);
    deallocate(obj_palette);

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

    if (heyho_init_pool(m_heyhos, JUMP_MAX_HEYHOS) == 0)
        return 0;
    if (jump3_d_init_pool(m_players, JUMP_MAX_LIVES) == 0)
        return 0;

    if (create_param & 1) {
        s_jump_back_file = &g_jump_back02_model_file;
    } else {
        s_jump_back_file = &g_jump_back01_model_file;
    }
    model_file = dExtSimpleModel_c::load_file(*s_jump_back_file);
    r = m_model.set_file((BMDFile*)model_file, 1, -1);
    if (r == 0) {
        matrix4_x3_from_translation(&g_scratch_mtx, 0, 0, 0);
        m_model.mat4x3 = g_scratch_mtx;
        return 0;
    }
    mg_set_top_screen_y_offset(JUMP_TOP_SCREEN_Y_OFFSET);
    start_round(-1);
    return 1;
}

void dScMgJump_c::begin_intro()
{
    m_state_timer = JUMP_INTRO_FRAMES;
    m_accum = 0;
    m_accum_step = DEG(90);
    m_state = &dScMgJump_c::step_intro;
}

void dScMgJump_c::step_intro()
{
    int left;
    m_state_timer--;
    left = m_state_timer;
    if (left == 0) {
        free_gfx_slots_by_id(MG_BANNER_NONE);
        if (m_prompt_blink_count == 0) {
            m_prompt_enabled = 1;
            m_prompt_blink_count = 1;
            m_prompt_blink_timer = 0;
        }
        jump3_d_start_round_layout();
        begin_play();
    } else if (left == JUMP_LEVEL_BANNER_FRAME) {
        mg_show_banner(MG_BANNER_LEVEL, JUMP_BANNER_X, JUMP_BANNER_Y, 1, -1, MG_BANNER_STYLE_AUTO);
    }
    heyho_separate_all();
}

void dScMgJump_c::begin_play()
{
    m_state = &dScMgJump_c::step_play;
}

void dScMgJump_c::step_play()
{
    m_accum += m_accum_step >> 12;
    if (m_accum > FX32_CONST(1.0)) {
        m_accum -= FX32_CONST(1.0);
    }
    heyho_separate_all();
    jump3_d_update_all();
    if (s_jump3_d_marios_left == 0) {
        begin_end();
        return;
    }
    if (s_heyho_unsettled_count != 0)
        return;
    begin_final();
}

void dScMgJump_c::begin_end()
{
    m_state_timer = JUMP_END_FRAMES;
    m_state = &dScMgJump_c::state_end;
}

void dScMgJump_c::state_end()
{
    m_accum += m_accum_step >> 12;
    if (m_accum > FX32_CONST(1.0)) {
        m_accum -= FX32_CONST(1.0);
    }
    heyho_separate_all();
    jump3_d_update_all();
    if (approach_linear2(m_state_timer, 0, 1) == 0) {
        return;
    }
    jump3_d_set_low_gravity();
    heyho_react_all();
    m_state = &dScMgJump_c::step_result;
}

void dScMgJump_c::step_result()
{
    int ready = jump3_d_all_idle();
    if (ready) {
        ready = heyho_all_idle();
        if (ready) {
            mg_set_shared_state(MG_STATE_GAME_OVER);
            m_prompt_enabled = 0;
            m_state_timer = 0;
            m_state = &dScMgJump_c::step_idle;
        }
    }
    heyho_separate_all();
    jump3_d_update_all();
}

void dScMgJump_c::begin_final()
{
    jump3_d_stop_gravity();
    m_state = &dScMgJump_c::state_final;
}

static inline int all_marios_risen_out()
{
    return s_jump3_d_risen_out_count == s_jump3_d_mario_count;
}

void dScMgJump_c::state_final()
{
    m_accum += m_accum_step >> 12;
    m_accum_step += DEG(8.4375);
    jump3_d_update_all();
    if (!all_marios_risen_out())
        return;
    dScMgBase_c* shared = g_mg_scene;
    if (shared != 0) {
        if (shared->m_hud_score < MG_COUNTER_MAX) {
            shared->m_hud_score += 1;
        }
        if (shared->m_hud_score > shared->m_best_hud_score) {
            shared->m_best_hud_score = shared->m_hud_score;
        }
    }
    mg_submit_score(m_hud_score);
    mg_set_shared_state(MG_STATE_ROUND_CLEAR);
    m_prompt_enabled = 0;
    m_state_timer = 0;
    m_state = &dScMgJump_c::step_idle;
}

void dScMgJump_c::step_idle()
{ }

s32 dScMgJump_c::behavior()
{
    (this->*m_state)();
    return 1;
}

s32 dScMgJump_c::render()
{
    if (m_draw_sub_screen == 1) {
        int count;
        int y;
        int i;

        draw_score_tally(JUMP_TALLY_X, JUMP_TALLY_Y, 1);

        count = s_jump3_d_marios_left;
        y = JUMP_LIFE_X;
        for (i = 0; i < JUMP_MAX_LIVES; i++) {
            if (i >= count) {
                int idx = get_game_language();
                draw_oam_sprite(s_jump_text_sprites_by_language[idx][1], y, JUMP_LIFE_Y, 0);
            } else {
                render_oam_main_screen(s_jump_life_icon_sprite, y, JUMP_LIFE_Y, -1, -1);
            }
            y += JUMP_LIFE_STEP;
        }
    }

    {
        FxVec3 m;
        m.x = 0;
        m.y = 0;
        m.z = -FX32_CONST(0.998);
        vec3_rotate_x(&m, -DEG(45));
        G3_LightVector(GX_LIGHTID_0, m.x, m.y, m.z);
        G3_LightColor(GX_LIGHTID_0, GX_RGB(31, 31, 31));
        G3_LightColor(GX_LIGHTID_1, GX_RGB(31, 31, 31));
        matrix4_x3_from_translation(&g_scratch_mtx, 0, -FX32_CONST(239), 0);
    }
    {
        FxVec3 m;
        m.x = 0;
        m.y = 0;
        m.z = -FX32_CONST(0.998);
        vec3_rotate_x(&m, -DEG(45));
        G3_LightVector(GX_LIGHTID_1, m.x, m.y, m.z);
    }

    m_model.mat4x3 = g_scratch_mtx;

    {
        VecFx32 t = s_jump_render_scale;
        ModelParts* obj;
        MaterialState* mat;

        obj = &m_model.data;
        mat = (MaterialState*)obj->materials;
        obj->set_material_tex_coord_gen(1, 0);
        mat->tex_trans_t = m_accum;

        m_model.render(&t);
    }

    jump3_d_draw_all();
    heyho_draw_all();

    return 1;
}

s32 dScMgJump_c::cleanup_resources()
{
    s_jump_back_file->release();
    s_jump_back_file = 0;
    mg_commit_records();
    return 1;
}

ModelFileRef g_jump_back01_model_file(ASSET_JUMP_BACK01_BMD);
ModelFileRef g_jump_back02_model_file(ASSET_JUMP_BACK02_BMD);

unsigned char s_hana_popups[0x144];
int s_jump2_popups[5];
