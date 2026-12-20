#pragma defer_codegen off

#include "game/game_common.h"
#include "nitro/hw/io_registers.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "nitro/gx/gx_background_control.h"
#include "nitro/gx/gx_2d.h"
#include "nitro/gx/gx_vram_load.h"
#include "base_types.h"
#include "engine/animation/texture_srt_anim_file.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "nitro/gx/gx_2d_oam.h"
#include "engine/render/sprite_attributes.h"
#include "engine/file/shared_file_ref.h"
#include "minigame/psyche_out.h"
#include "minigame/psyche_out_model.h"
#include "minigame/psyche_out_anim_set.h"
#include "engine/model/model_texture_srt.h"
#include "engine/model/model_texture_pattern.h"
#include "engine/model/model_material_anim.h"
#include "nitro/gx/gx_3d_engine.h"
#include "audio/sound_player.h"
#include "game/player/player_controls.h"
#include "engine/model/model_simple.h"
#include "msl/msl_core.h"
#include "engine/math/approach.h"
#include "engine/math/course_random.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "audio/sound_ids.h"
#include "minigame/minigame_banner_ids.h"
#include "engine/animation/frame_control.h"
#include "minigame/minigame_limits.h"

#define ESP3D_NUM_ROWS       3
#define ESP3D_NUM_CARDS      5
#define ESP3D_IDLE_DELAY_RANGE 16
#define ESP3D_IDLE_DELAY_MIN 16
#define ESP3D_START_DELAY_MIN 8
#define ESP3D_PUSH_TIME_RANGE 32
#define ESP3D_PUSH_TIME_MIN 16
#define ESP3D_MIN_LAYOUT_CARDS 2
#define ESP3D_LAYOUT_ENTRY_SHORTS 2
#define ESP3D_DIFFICULTY_2 2
#define ESP3D_DIFFICULTY_3 3
#define ESP3D_FADE_MAX       0x10
#define ESP3D_FADE_TICKS     4
#define ESP3D_POLY_ID_A      0x1e
#define ESP3D_POLY_ID_B      0x1f
#define ESP3D_MAX_LEVEL      9998
#define ESP3D_START_CREDITS  3
#define ESP3D_ACCEL_BASE     0x10
#define ESP3D_CENTER_X       0x80
#define ESP3D_CENTER_Y       0x30
#define ESP3D_CENTER_RADIUS  6

#define ESP3D_TALLY_X        0xe0
#define ESP3D_TALLY_Y        0x14
#define ESP3D_BANNER_X       0x80
#define ESP3D_LEVEL_BANNER_Y 0xa8
#define ESP3D_GAME_OVER_BANNER_Y 0xa0

#define ESP3D_BG2_CHAR_OFFSET 0x4000
#define ESP3D_BG_PLTT_OFFSET  0x1e0
#define ESP3D_BG_PLTT_BYTES   0x20
#define ESP3D_SCREEN_BYTES    0x800
#define ESP3D_OBJ_PLTT_BYTES  0x100
#define ESP3D_TOP_SCREEN_Y_OFFSET 0x20
#define ESP3D_TOP_SCREEN_Y_OFFSET_ALT 0x10
#define ESP3D_ANIM_PERIOD_FRAMES 30
#define ESP3D_FLOAT_SOUND_FRAME_A 0x10
#define ESP3D_FLOAT_SOUND_FRAME_B 0x50
#define ESP3D_WAIT_SOUND_FRAME   0x39
#define ESP3D_INTRO_SPARK_FRAME  0x1e
#define ESP3D_INTRO_BLINK_PERIOD 0xf
#define ESP3D_INTRO_BLINK_REPEATS 3
#define ESP3D_SLOT_TYPE_IDLE     3
#define ESP3D_SLOT_RAND          8
#define ESP3D_SLOT_LAST_FRAME    7
#define ESP3D_ROW_DECAYED        2
#define ESP3D_ROUND_RESULT       2
#define ESP3D_RESULT_FRAMES      144
#define ESP3D_WRONG_EXTRA_FRAMES 64
#define ESP3D_REVEAL_FRAME       64
#define ESP3D_TOUCH_HALF_W       0xa
#define ESP3D_TOUCH_HALF_H       0x18
#define ESP3D_PICK_FRAMES        32
#define ESP3D_CARD_PICKED        2
#define ESP3D_LEVEL_DIFF1        5
#define ESP3D_LEVEL_DIFF2        0xa
#define ESP3D_LEVEL_DIFF3        0xf
#define ESP3D_NO_FLASH           0xff
#define ESP3D_ESPER_ROUNDS       2
#define ESP3D_IDLE_FRAMES        180

#define ASSET_ESP_CARD_BMD           0x01e7
#define ASSET_ESP_CARD_BTP           0x01e8
#define ASSET_ESP_CARD_OPEN_BCA      0x01e9
#define ASSET_ESP_CARD_OPEN_WAIT_BCA 0x01ea
#define ASSET_ESP_CARD_START_BCA     0x01eb
#define ASSET_ESP_CARD_WAIT_BCA      0x01ec
#define ASSET_ESP_HAMON_BCA          0x01ed
#define ASSET_ESP_HAMON_BMD          0x01ee
#define ASSET_ESP_IRIE_BMD           0x01ef
#define ASSET_IRIE_BACK_BMD          0x0202

#define ASSET_D_2D_MG_3D_ESP_NCG_BIN    0x0008
#define ASSET_D_2D_MG_3D_ESP_NCL_BIN    0x0009
#define ASSET_D_2D_MG_BG_3D_ESP_NCG_BIN 0x0012
#define ASSET_D_2D_MG_BG_3D_ESP_NCL_BIN 0x0013
#define ASSET_D_2D_MG_BG_3D_ESP_NSC_BIN 0x0014

#define ESP_PHASE_DEAL    0
#define ESP_PHASE_FADE    1
#define ESP_PHASE_AWAIT   2
#define ESP_PHASE_RESOLVE 3

extern "C" void mg_show_banner(int, int, int, int, int, short);
extern "C" void mg_set_shared_state(s32);
extern "C" void free_gfx_slots_by_id(int);
extern "C" void mg_set_top_screen_y_offset(int);
extern "C" void mg_render_sub_sprite_mtx(OamEntry* a, int, int, Mat2x2* m);
extern "C" int mg_render_sub_sprite_scaled(void*, int, int, int, int, int, unsigned short);
extern "C" void mg_submit_score(int);
void mg_set_next_banner(int);

struct BMDFile;
struct BTPFile;
struct ModelParts;

extern ModelFileRefA g_esp_card_model_file;

extern AnimationFileRef g_esp_card_start_anim_file;

extern TexPatternFileRef g_esp_card_tex_seq_file;

extern AnimationFileRef g_esp_hamon_anim_file;

extern ModelFileRefA g_irie_back_model_file;

extern AnimationFileRef g_esp_card_wait_anim_file;

extern AnimationFileRef g_esp_card_open_wait_anim_file;

extern AnimationFileRef g_esp_card_open_anim_file;

extern ModelFileRefA g_esp_hamon_model_file;

extern ModelFileRefA g_esp_irie_model_file;

int set_model_file_of(SharedFileRef* file, dExtModel_c* model, int arg);
extern "C" {
void mg_set_next_banner(int);
}

extern "C" void initialise_vram_globals(void);

extern "C" void deallocate(void*);
extern "C" {
void* load_file(int handle);

void decompress_lz16(void* src, void* dst);
}

extern BMAFile s_esp3_d_material_anim;

extern "C" {
extern fx32 s_esp3_d_texture_anim_key_scales[];
extern u16 s_esp3_d_texture_anim_key_rotations[];
extern fx32 s_esp3_d_texture_anim_key_translations[];
extern BtaMaterialRecord s_esp3_d_texture_anim_material_records[];
}
BTAFile s_esp3_d_texture_anim = { 120,
                                  0,
                                  s_esp3_d_texture_anim_key_scales,
                                  s_esp3_d_texture_anim_key_rotations,
                                  s_esp3_d_texture_anim_key_translations,
                                  1,
                                  0,
                                  s_esp3_d_texture_anim_material_records };

extern unsigned char g_main_screen_layers;

extern unsigned char g_sub_screen_layers;

extern int s_mg_clear_banner_x;

extern int s_mg_clear_banner_y;

Mat4x3 s_esp3_d_model_home_matrix
        = { 0x1000, 0x0, 0x0, 0x0, 0x1000, 0x0, 0x0, 0x0, 0x1000, 0x8c000, 0x8c000, 0x40000 };

Mat4x3 s_esp3_d_identity_mtx = { 0x1000, 0x0, 0x0, 0x0, 0x1000, 0x0, 0x0, 0x0, 0x1000, 0x0, 0x0, 0x0 };

dScMg3DEsp_c::~dScMg3DEsp_c()
{ }

void DMg3DEspAnimSetC::render()
{
    int i;
    matrix4_x3_from_translation(&g_scratch_mtx, FX32_CONST(140), FX32_CONST(128), FX32_CONST(64));
    for (i = 0; i < ESP3D_NUM_ROWS; i++) {
        if (m_active[i] != 0) {
            m_models[i].mat4x3 = g_scratch_mtx;
            m_material_changers[i].refresh_frame(m_models[i].data);
            m_models[i].render(0);
        }
    }
}

void DMg3DEspAnimSetC::behavior()
{
    int start = 0;
    int i;
    if (m_repeats != 0) {
        if (approach_linear2(m_phase, 0, 1)) {
            m_phase = m_period;
            start = 1;
            if (m_repeats > 0) {
                m_repeats -= 1;
            }
        }
    }
    for (i = 0; i < ESP3D_NUM_ROWS; i++) {
        if (m_active[i] != 0) {
            m_models[i].advance();
            m_material_changers[i].advance();
            if (m_models[i].finished()) {
                m_active[i] = 0;
            }
        } else if (start == 1) {
            m_active[i] = 1;
            m_models[i].curr_frame = 0;
            start = 0;
            m_material_changers[i].curr_frame = 0;
        }
    }
}

void DMg3DEspAnimSetC::reset()
{
    m_repeats = 0;
    m_period = ESP3D_ANIM_PERIOD_FRAMES;
    m_phase = 0;
}

void DMg3DEspAnimSetC::set_repeats(s16 v)
{
    m_repeats = v;
    m_phase = 0;
}

void DMg3DEspAnimSetC::set_period(s16 v)
{
    m_period = v;
}

void DMg3DEspAnimSetC::set_speed(s32 v)
{
    m_speed = v;
}

void DMg3DEspAnimSetC::init_resources()
{
    BMDFile* bmd;
    BCAFile* bca;
    int i;
    m_speed = FX32_CONST(0.5);
    bmd = dExtSimpleModel_c::load_file(g_esp_hamon_model_file);
    bca = dExtFrameCtrl_c::load_file(g_esp_hamon_anim_file);
    dExtAnmMaterial_c::prepare(*bmd, s_esp3_d_material_anim);
    for (i = 0; i < ESP3D_NUM_ROWS; i++) {
        m_models[i].set_file(bmd, 1, -1);
        m_models[i].set_anim(bca, ANIM_PLAY_ONCE, m_speed, 0);
        m_material_changers[i].set_file(s_esp3_d_material_anim, ANIM_PLAY_ONCE, m_speed, 0);
        m_models[i].set_polygon_id((i + 1) & 0xff);
        m_active[i] = 0;
    }
    m_repeats = 0;
    m_phase = 0;
}

DMg3DEspAnimSetC::~DMg3DEspAnimSetC()
{
    g_esp_hamon_model_file.release();
    g_esp_hamon_anim_file.release();
}

DMg3DEspAnimSetC::DMg3DEspAnimSetC()
{ }

void DMg3DEspModelC::reset_transform()
{
    m_anm_model.mat4x3 = s_esp3_d_model_home_matrix;
}

void DMg3DEspModelC::render()
{
    if (m_state == &DMg3DEspModelC::idle)
        return;

    m_anm_model.data.set_material_alpha(m_polygon_id, 0);

    m_texture_sequence.curr_frame = (unsigned)((m_texture_frame) << 0x11) >> 4;
    m_texture_sequence.refresh_frame(m_anm_model.data);

    reset_transform();

    m_anm_model.render(0);

    m_anim_set.render();
}

void DMg3DEspModelC::behavior()
{
    if (m_state == &DMg3DEspModelC::idle)
        return;

    (this->*m_state)();

    m_anm_model.advance();
    m_anim_set.behavior();

    if (m_show_sparks == 0)
        return;

    m_particle_sys = ParticleFx::EffectSystem::New(
            m_particle_sys, PTCL_MG3_D_ESP_SPARKS, FX32_CONST(1164), FX32_CONST(320), FX32_CONST(512), 0, 0
    );
}

void DMg3DEspModelC::Hit()
{
    if (m_anm_model.finished() != 0 && m_anm_model.file == (BCAFile*)g_esp_card_open_anim_file.file_ptr) {
        m_anm_model.set_anim(
                (BCAFile*)g_esp_card_open_wait_anim_file.file_ptr, ANIM_LOOP, FX32_CONST(0.5), 0
        );
        return;
    }
    if (m_anm_model.will_hit_frame(ESP3D_FLOAT_SOUND_FRAME_A) == 0
        && m_anm_model.will_hit_frame(ESP3D_FLOAT_SOUND_FRAME_B) == 0)
        return;
    if (m_muted != 0)
        return;
    Audio::play_bank2_2_d(NCS_SE_MGM_ESP_FLOAT);
}

void DMg3DEspModelC::start_hit()
{
    m_anm_model.set_anim((BCAFile*)g_esp_card_open_anim_file.file_ptr, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);
    if (m_muted == 0)
        Audio::play_bank2_2_d(NCS_SE_MGM_ESP_ROLL);
    m_state = &DMg3DEspModelC::Hit;
}

void DMg3DEspModelC::intro()
{
    if (m_anm_model.finished()) {
        if (m_muted == 0)
            Audio::play_bank2_2_d(NCS_SE_MGM_ESP_FLOAT);
        start_wait();
        return;
    }
    if (m_anm_model.will_hit_frame(ESP3D_INTRO_SPARK_FRAME) == 0)
        return;
    m_anim_set.set_period(ESP3D_INTRO_SPARK_FRAME);
    m_anim_set.set_speed(FX32_CONST(0.5));
    m_anim_set.set_repeats(-1);
    m_show_sparks = 1;
}

void DMg3DEspModelC::start_intro()
{
    m_anm_model.set_anim((BCAFile*)g_esp_card_start_anim_file.file_ptr, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);
    m_anim_set.set_period(ESP3D_INTRO_BLINK_PERIOD);
    m_anim_set.set_speed(FX32_CONST(1.0));
    m_anim_set.set_repeats(ESP3D_INTRO_BLINK_REPEATS);
    if (m_muted == 0)
        Audio::play_bank2_2_d(NCS_SE_MGM_ESP_UP);
    m_state = &DMg3DEspModelC::intro;
}

void DMg3DEspModelC::state_waiting()
{
    if (m_muted)
        return;
    if (!m_anm_model.will_hit_frame(0)) {
        if (!m_anm_model.will_hit_frame(ESP3D_WAIT_SOUND_FRAME))
            return;
    }
    Audio::play_bank2_2_d(NCS_SE_MGM_ESP_FLOAT);
}

void DMg3DEspModelC::start_wait()
{
    m_anm_model.set_anim((BCAFile*)g_esp_card_wait_anim_file.file_ptr, ANIM_LOOP, FX32_CONST(0.5), 0);
    m_state = &DMg3DEspModelC::state_waiting;
}

void DMg3DEspModelC::idle()
{ }

void DMg3DEspModelC::reset()
{
    m_anim_set.reset();
    m_show_sparks = 0;
    m_state = &DMg3DEspModelC::idle;
}

int DMg3DEspModelC::init_resources()
{
    if (g_esp_card_model_file.set_model_file_of(&m_anm_model, 1) == 0)
        return 0;
    dExtAnmTexPat_c::load_file(g_esp_card_tex_seq_file);
    dExtFrameCtrl_c::load_file(g_esp_card_start_anim_file);
    dExtFrameCtrl_c::load_file(g_esp_card_wait_anim_file);
    dExtFrameCtrl_c::load_file(g_esp_card_open_anim_file);
    dExtFrameCtrl_c::load_file(g_esp_card_open_wait_anim_file);
    dExtAnmTexPat_c::prepare(
            *(BMDFile*)g_esp_card_model_file.file_ptr, *(BTPFile*)g_esp_card_tex_seq_file.file_ptr
    );
    m_texture_sequence.set_file(*(BTPFile*)g_esp_card_tex_seq_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    m_anm_model.set_anim((BCAFile*)g_esp_card_start_anim_file.file_ptr, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);
    m_anim_set.init_resources();
    reset_transform();
    reset();
    m_show_sparks = 0;
    return 1;
}

DMg3DEspModelC::~DMg3DEspModelC()
{
    g_esp_card_model_file.release();
    g_esp_card_start_anim_file.release();
    g_esp_card_wait_anim_file.release();
    g_esp_card_open_anim_file.release();
    g_esp_card_open_wait_anim_file.release();
    g_esp_card_tex_seq_file.release();
}

DMg3DEspModelC::DMg3DEspModelC()
    : m_unused_pos_x(0x8c000)
    , m_unused_pos_y(0x8c000)
    , m_unused_pos_z(0)
    , m_muted(0)
    , m_texture_frame(0)
    , m_polygon_id(0x1f)
{ }

typedef void (dScMg3DEsp_c::*d_sc_mg3_d_esp_c_state)();
typedef void (dScMg3DEsp_c::*d_sc_mg3_d_esp_c_obj_state)(int);
extern d_sc_mg3_d_esp_c_state s3_d_esp_round_table[];
extern d_sc_mg3_d_esp_c_state s3_d_esp_phase_table[];
extern d_sc_mg3_d_esp_c_state s3_d_esp_flash_table[];
extern d_sc_mg3_d_esp_c_obj_state s3_d_esp_slot_fall_table[];
extern d_sc_mg3_d_esp_c_obj_state s3_d_esp_card_table[];
extern d_sc_mg3_d_esp_c_obj_state s3_d_esp_row_table[];
extern d_sc_mg3_d_esp_c_obj_state s3_d_esp_slot_rise_table[];

void dScMg3DEsp_c::draw_banner()
{
    if (m_done != 0)
        draw_score_tally(ESP3D_TALLY_X, ESP3D_TALLY_Y, 1);
}

void dScMg3DEsp_c::flash_quick()
{
    if (m_flash_step)
        return;
    m_esp_model.m_polygon_id = ESP3D_POLY_ID_A;
    m_flash_step += 1;
}

void dScMg3DEsp_c::flash_sync()
{
    if (m_flash_step == 0) {
        m_esp_model.m_polygon_id = ESP3D_POLY_ID_A;
        m_flash_step++;
        return;
    }
    if (m_flash_step != 1)
        return;
    if (m_esp_model.m_anm_model.will_hit_frame(0))
        m_flash_beats++;
    if (m_flash_beats < 1)
        return;
    m_flash_step++;
    m_esp_model.m_polygon_id = ESP3D_POLY_ID_B;
}

void dScMg3DEsp_c::flash_once()
{
    if (m_flash_step != 0)
        return;
    m_flash_step += 1;
    m_esp_model.m_polygon_id = ESP3D_POLY_ID_B;
}

void dScMg3DEsp_c::update_flash()
{
    unsigned char idx = m_flash_mode;
    if (idx >= ESP3D_NUM_ROWS)
        return;
    (this->*s3_d_esp_flash_table[idx])();
}

OamEntry s_esp3_d_anim_set_slots_sprite0[1] = { { 0x00fc, 0x01fc, 0x010c, 0xffff } };
OamEntry s_esp3_d_anim_set_slots_sprite1[1] = { { 0x00fb, 0x01fc, 0x00ec, 0xffff } };
OamEntry s_esp3_d_anim_set_slots_sprite2[1] = { { 0x00fc, 0x01fc, 0x00cc, 0xffff } };
OamEntry s_esp3_d_anim_set_slots_sprite3[1] = { { 0x00f8, 0x41f8, 0x008c, 0xffff } };
OamEntry s_esp3_d_anim_set_slots_sprite4[1] = { { 0x00f8, 0x41f8, 0x0006, 0xffff } };
OamEntry s_esp3_d_anim_set_slots_sprite5[1] = { { 0x00f8, 0x41f8, 0x0004, 0xffff } };
OamEntry s_esp3_d_anim_set_slots_sprite6[1] = { { 0x00f8, 0x41f8, 0x0002, 0xffff } };
OamEntry s_esp3_d_anim_set_slots_sprite7[1] = { { 0x00f8, 0x41f8, 0x0000, 0xffff } };
OamEntry* s_esp3_d_anim_set_slots_sprites[] = {
    s_esp3_d_anim_set_slots_sprite0, s_esp3_d_anim_set_slots_sprite1, s_esp3_d_anim_set_slots_sprite2,
    s_esp3_d_anim_set_slots_sprite3, s_esp3_d_anim_set_slots_sprite4, s_esp3_d_anim_set_slots_sprite5,
    s_esp3_d_anim_set_slots_sprite6, s_esp3_d_anim_set_slots_sprite7,
};

void dScMg3DEsp_c::render_slots()
{
    int i;
    for (i = 0; i < SLOT_NUM; i++) {
        if (m_slots[i].m_visible) {
            int x = m_slots[i].m_x >> 12;
            int y = m_slots[i].m_y >> 12;
            OamEntry* sprite = s_esp3_d_anim_set_slots_sprites[m_slots[i].m_frame];
            mg_render_sub_sprite_mtx(sprite, x, y, 0);
        }
    }
}

void dScMg3DEsp_c::slot_dampen(int i)
{
    m_slots[i].m_x += m_slots[i].m_vel_x;
    m_slots[i].m_y += m_slots[i].m_vel_y;
    if (m_slots[i].m_vel_x > 0) {
        m_slots[i].m_vel_x -= ((m_slots[i].m_accel * 16) + ESP3D_ACCEL_BASE);
        if ((short)m_slots[i].m_vel_x < 0) {
            m_slots[i].m_vel_x = 0;
        }
    } else if (m_slots[i].m_vel_x < 0) {
        m_slots[i].m_vel_x += ((m_slots[i].m_accel * 16) + ESP3D_ACCEL_BASE);
        if ((short)m_slots[i].m_vel_x > 0) {
            m_slots[i].m_vel_x = 0;
        }
    } else {
        m_slots[i].m_type = 0;
    }
}

void dScMg3DEsp_c::slot_kick(int i)
{
    m_slots[i].m_x += m_slots[i].m_vel_x;
    m_slots[i].m_y += m_slots[i].m_vel_y;
    if (m_slots[i].m_delay != 0) {
        m_slots[i].m_delay -= 1;
        if ((s16)m_slots[i].m_delay < 0)
            m_slots[i].m_delay = 0;
        return;
    }
    m_slots[i].m_vel_x -= (m_slots[i].m_accel << 4) + ESP3D_ACCEL_BASE;
    if (m_slots[i].m_push_time != 0) {
        m_slots[i].m_push_time -= 1;
        if ((s16)m_slots[i].m_push_time < 0)
            m_slots[i].m_push_time = 0;
        return;
    }
    m_slots[i].m_delay = (u8)(MG_RAND(ESP3D_IDLE_DELAY_RANGE) + ESP3D_IDLE_DELAY_MIN);
    m_slots[i].m_type = ESP3D_SLOT_TYPE_IDLE;
}

void dScMg3DEsp_c::slot_rise(int i)
{
    m_slots[i].m_x += m_slots[i].m_vel_x;
    m_slots[i].m_y += m_slots[i].m_vel_y;

    if (m_slots[i].m_delay != 0) {
        m_slots[i].m_delay -= 1;
        {
            short s = m_slots[i].m_delay;
            if (s < 0) {
                s = 0;
                m_slots[i].m_delay = s;
            }
        }
        return;
    }

    {
        unsigned char b = m_slots[i].m_accel;
        m_slots[i].m_vel_x += (b << 4) + ESP3D_ACCEL_BASE;
    }

    if (m_slots[i].m_push_time != 0) {
        m_slots[i].m_push_time -= 1;
        {
            short s = m_slots[i].m_push_time;
            if (s < 0) {
                s = 0;
                m_slots[i].m_push_time = s;
            }
        }
        return;
    }

    m_slots[i].m_delay = (u8)(MG_RAND(ESP3D_IDLE_DELAY_RANGE) + ESP3D_IDLE_DELAY_MIN);
    m_slots[i].m_type = ESP3D_SLOT_TYPE_IDLE;
}

extern const unsigned char s_esp3_d_slot_types[4] = { 1, 2, 0, 0 };

void dScMg3DEsp_c::slot_setup(int idx)
{
    m_slots[idx].m_vel_x = 0;
    m_slots[idx].m_accel = MG_RAND(ESP3D_SLOT_RAND);
    m_slots[idx].m_gravity = MG_RAND(ESP3D_SLOT_RAND);
    m_slots[idx].m_visible = 1;
    m_slots[idx].m_delay = (u8)(MG_RAND(ESP3D_IDLE_DELAY_RANGE) + ESP3D_START_DELAY_MIN);
    m_slots[idx].m_push_time = (u8)(MG_RAND(ESP3D_PUSH_TIME_RANGE) + ESP3D_PUSH_TIME_MIN);
    m_slots[idx].m_type = s_esp3_d_slot_types[MG_RAND(2)];
}

void dScMg3DEsp_c::slot_fall(int idx)
{
    unsigned char b = m_slots[idx].m_type;
    (this->*s3_d_esp_slot_rise_table[b])(idx);

    unsigned char c = m_slots[idx].m_gravity;
    m_slots[idx].m_vel_y -= (c << 3) + FX32_CONST(0.00390625);
    int sh = m_slots[idx].m_life >> 3;
    if (sh >= ESP3D_SLOT_LAST_FRAME)
        sh = ESP3D_SLOT_LAST_FRAME;
    m_slots[idx].m_frame = ESP3D_SLOT_LAST_FRAME - sh;
    if (m_slots[idx].m_life != 0) {
        m_slots[idx].m_life -= 1;
        if ((s16)m_slots[idx].m_life < 0)
            m_slots[idx].m_life = 0;
    } else {
        m_slots[idx].m_state = 0;
    }
}

void dScMg3DEsp_c::slot_wait(int idx)
{
    if (m_slots[idx].m_wait != 0) {
        m_slots[idx].m_wait -= 1;
        if ((s16)m_slots[idx].m_wait < 0)
            m_slots[idx].m_wait = 0;
    } else {
        m_slots[idx].m_life = MG_RAND(32) + 64;
        m_slots[idx].m_state = 1;
        m_slots[idx].m_type = 0;
        m_slots[idx].m_visible = 0;
        m_slots[idx].m_x = MG_RAND(32) << 15;
        m_slots[idx].m_y = ((MG_RAND(16) << 3) + 0x40) << 12;
        m_slots[idx].m_vel_y = -FX32_CONST(0.125);
        m_slots[idx].m_frame = 0;
    }
}

void dScMg3DEsp_c::update_slots()
{
    for (int i = 0; i < SLOT_NUM; i++) {
        if (m_slots[i].m_active) {
            u8 k = m_slots[i].m_state;
            (this->*s3_d_esp_slot_fall_table[k])(i);
        }
    }
}

void dScMg3DEsp_c::reset_slots()
{
    int i;
    for (i = 0; i < SLOT_NUM; i++) {
        m_slots[i].m_active = 0;
        m_slots[i].m_visible = 0;
    }

    for (i = 0; i < SLOT_NUM; i++) {
        m_slots[i].m_active = 1;
        m_slots[i].m_state = 0;
        m_slots[i].m_type = 0;
        m_slots[i].m_life = 0;
        m_slots[i].m_wait = ((i & 0xf) << 3) << 2;
    }
}

OamEntry s_esp3_d_anim_set_rows_sprite0[1] = { { 0x00e0, 0xc1e0, 0x1040, 0xffff } };
OamEntry* s_esp3_d_anim_set_rows_sprites = s_esp3_d_anim_set_rows_sprite0;

void dScMg3DEsp_c::render_rows()
{
    int i;
    for (i = 0; i < ESP3D_NUM_ROWS; i++) {
        if (m_rows[i].m_visible != 0) {
            int x = m_rows[i].m_x >> 12;
            int y = m_rows[i].m_y >> 12;
            int priority = m_rows[i].m_priority;
            int scale = m_rows[i].m_scale;
            GXOamAttr* oam = (GXOamAttr*)mg_render_sub_sprite_scaled(
                    s_esp3_d_anim_set_rows_sprites, x, y, -1, priority, scale, 0
            );
            if (m_rows[i].m_state == ESP3D_ROW_DECAYED) {
                G2_SetOBJMode(oam, GX_OAM_MODE_XLU, oam->c_param);
            }
        }
    }
}

void dScMg3DEsp_c::row_fade(int i)
{
    int x = m_rows[i].m_scale;
    x = x - (x >> 7);
    m_rows[i].m_scale = x;
    m_fade += 1;
    {
        unsigned char ip = m_fade;
        G2S_SetBlendAlpha(0, GX_WND_PLANEMASK_BG2, ESP3D_FADE_MAX - ip, ip);
    }
    if (m_fade < ESP3D_FADE_MAX)
        return;
    m_fade = 0;
    m_rows[i].m_visible = 0;
    m_rows[i].m_active = 0;
}

void dScMg3DEsp_c::row_decay(int i)
{
    int x = m_rows[i].m_scale;
    x = x - (x >> 6);
    m_rows[i].m_scale = x;
    if (m_rows[i].m_scale <= FX32_CONST(0.5625)) {
        m_rows[i].m_state = ESP3D_ROW_DECAYED;
    }
}

void dScMg3DEsp_c::row_wait(int i)
{
    if (m_rows[i].m_timer != 0) {
        m_rows[i].m_timer -= 1;
        if ((s16)m_rows[i].m_timer < 0)
            m_rows[i].m_timer = 0;
        return;
    }

    m_rows[i].m_visible = 1;
    m_rows[i].m_state = 1;
}

void dScMg3DEsp_c::update_rows()
{
    int i;
    for (i = 0; i < ESP3D_NUM_ROWS; i++) {
        if (m_rows[i].m_active) {
            (this->*s3_d_esp_row_table[m_rows[i].m_state])(i);
        }
    }
}

extern const unsigned short s_esp3_d_row_start_timers[4] = { 0, 17, 34, 0 };

void dScMg3DEsp_c::spawn_rows(int idx)
{
    int i;
    for (i = 0; i < ESP3D_NUM_ROWS; i++) {
        m_rows[i].m_active = 1;
        m_rows[i].m_x = m_cards[idx].m_x;
        m_rows[i].m_y = m_cards[idx].m_y;
        m_rows[i].m_visible = 0;
        m_rows[i].m_state = 0;
        m_rows[i].m_timer = s_esp3_d_row_start_timers[i];
        m_rows[i].m_priority = 0;
        m_rows[i].m_scale = FX32_CONST(1.25);
    }
}

struct EspCardOamAttr {
    u16 f0, f2, f4, f6;
};
EspCardOamAttr s_esp3_d_card_face0_oam[] = {
    { 0x00f0, 0x81f0, 0x2018, 0x0000 },
    { 0x00e8, 0x81f0, 0x2088, 0x0000 },
    { 0x4008, 0x81f0, 0x2108, 0xffff },
};
EspCardOamAttr s_esp3_d_card_face1_oam[] = {
    { 0x00f0, 0x81f0, 0x201c, 0x0000 },
    { 0x00e8, 0x81f0, 0x2088, 0x0000 },
    { 0x4008, 0x81f0, 0x2108, 0xffff },
};
EspCardOamAttr s_esp3_d_card_face2_oam[] = {
    { 0x00f0, 0x81f0, 0x2008, 0x0000 },
    { 0x00e8, 0x81f0, 0x2088, 0x0000 },
    { 0x4008, 0x81f0, 0x2108, 0xffff },
};
EspCardOamAttr s_esp3_d_card_face3_oam[] = {
    { 0x00f0, 0x81f0, 0x200c, 0x0000 },
    { 0x00e8, 0x81f0, 0x2088, 0x0000 },
    { 0x4008, 0x81f0, 0x2108, 0xffff },
};
EspCardOamAttr s_esp3_d_card_face4_oam[] = {
    { 0x00f0, 0x81f0, 0x2010, 0x0000 },
    { 0x00e8, 0x81f0, 0x2088, 0x0000 },
    { 0x4008, 0x81f0, 0x2108, 0xffff },
};
EspCardOamAttr* s_esp3_d_card_face_sprites[] = {
    s_esp3_d_card_face0_oam, s_esp3_d_card_face1_oam, s_esp3_d_card_face2_oam,
    s_esp3_d_card_face3_oam, s_esp3_d_card_face4_oam,
};

void dScMg3DEsp_c::render_cards()
{
    int i;
    for (i = 0; i < ESP3D_NUM_CARDS; i++) {
        if (m_cards[i].m_visible != 0) {
            int x = m_cards[i].m_x >> 12;
            int y = m_cards[i].m_y >> 12;
            int priority = m_cards[i].m_priority;
            EspCardOamAttr* face_sprite = s_esp3_d_card_face_sprites[m_cards[i].m_face];
            for (;;) {
                GXOamAttr* oam = (GXOamAttr*)mg_render_sub_sprite_scaled(
                        face_sprite, x, y, -1, priority, FX32_CONST(1.0), 0
                );
                if (m_fade && !m_cards[i].m_state) {
                    G2_SetOBJMode(oam, GX_OAM_MODE_XLU, oam->c_param);
                }
                if (face_sprite->f6 == 0xffff)
                    break;
                face_sprite++;
            }
        }
    }
}

void dScMg3DEsp_c::card_seek(int i)
{
    u16 timer;
    s16 cosine;
    s16 sine;
    int speed2;
    int speed1;

    timer = m_cards[i].m_timer;
    if (timer != 0) {
        m_cards[i].m_timer = timer - 1;
        if ((s16)m_cards[i].m_timer <= 0) {
            m_cards[i].m_timer = 0;
        }
        return;
    }

    speed1 = m_cards[i].m_speed;
    cosine = FX_CosIdx(m_cards[i].m_angle >> 4);
    m_cards[i].m_x += FX_MUL(cosine, speed1);

    sine = FX_SinIdx(m_cards[i].m_angle >> 4);
    speed2 = m_cards[i].m_speed;
    m_cards[i].m_y += FX_MUL(sine, speed2);
    m_cards[i].m_speed += FX32_CONST(0.1875);

    {
        int dx = ESP3D_CENTER_X - (m_cards[i].m_x >> 0xc);
        int dz = ESP3D_CENTER_Y - (m_cards[i].m_y >> 0xc);
        if (dx < -ESP3D_CENTER_RADIUS)
            return;
        if (dx > ESP3D_CENTER_RADIUS)
            return;
        if (dz < -ESP3D_CENTER_RADIUS)
            return;
        if (dz > ESP3D_CENTER_RADIUS)
            return;
    }

    m_cards[i].m_x = FX32_CONST(128);
    m_cards[i].m_y = FX32_CONST(48);
    m_cards[i].m_active = 0;

    if (m_flash_mode == 0) {
        if (m_target == m_cards[i].m_face) {
            m_correct = 1;
        } else {
            if (MG_RAND(2) == 0) {
                m_correct = 0;
            } else {
                m_target = m_cards[i].m_face;
                m_esp_model.m_texture_frame = m_cards[i].m_face;
                m_correct = 1;
            }
        }
    } else {
        if (m_target == m_cards[i].m_face) {
            m_correct = 1;
        } else {
            m_correct = 0;
        }
    }

    m_round_state = ESP3D_ROUND_RESULT;
    m_phase = ESP_PHASE_DEAL;
    m_timer = ESP3D_RESULT_FRAMES;
    if (m_correct == 0) {
        m_timer += ESP3D_WRONG_EXTRA_FRAMES;
    }

    m_esp_model.start_hit();
}

void dScMg3DEsp_c::card_touch(int idx)
{
    unsigned int i = g_active_player_slot;
    int ok = 0;
    int v, w;

    if (g_touch_info[i].held != 0) {
        if (g_touch_info[i].edge != 0) {
            ok = 1;
        }
    }
    if (ok == 0)
        return;

    v = g_touch_info[g_active_player_slot].x - (m_cards[idx].m_x >> 12);
    w = g_touch_info[g_active_player_slot].y - (m_cards[idx].m_y >> 12);

    if (v < -ESP3D_TOUCH_HALF_W)
        return;
    if (v > ESP3D_TOUCH_HALF_W)
        return;
    if (w < -ESP3D_TOUCH_HALF_H)
        return;
    if (w > ESP3D_TOUCH_HALF_H)
        return;

    m_touched += 1;
    m_cards[idx].m_timer = ESP3D_PICK_FRAMES;
    m_cards[idx].m_speed = 0;
    m_cards[idx].m_state = ESP3D_CARD_PICKED;

    int dy = ESP3D_CENTER_Y - (m_cards[idx].m_y >> 12);
    int dx = ESP3D_CENTER_X - (m_cards[idx].m_x >> 12);
    m_cards[idx].m_angle = CoreLib::atan2(dy, dx);

    spawn_rows(idx);
    Audio::play_bank2_2_d(NCS_SE_MGM_ESP_TOUCH);
}

void dScMg3DEsp_c::card_exit(int i)
{
    unsigned char st = m_fade;
    if (st == 1) {
        if (m_cards[i].m_priority == 1)
            m_cards[i].m_priority = 0;
    }
    if (m_fade >= ESP3D_FADE_MAX) {
        m_cards[i].m_state = 1;
    }
}

void dScMg3DEsp_c::update_cards()
{
    int i;
    for (i = 0; i < ESP3D_NUM_CARDS; i++) {
        if (m_cards[i].m_active) {
            (this->*s3_d_esp_card_table[m_cards[i].m_state])(i);
        }
    }
}

extern const unsigned char s_esp3_d_cards_per_difficulty[4] = { 2, 3, 4, 5 };

extern int volatile s_esp3_d_card_layout_by_count[];

void dScMg3DEsp_c::deal_cards()
{
    int a[ESP3D_NUM_CARDS];
    int b[ESP3D_NUM_CARDS];
    int n;
    int i;
    int k;
    int l;
    int m;
    int j;
    int v;
    int o;

    n = s_esp3_d_cards_per_difficulty[m_difficulty];
    m_target = MG_RAND(ESP3D_NUM_CARDS);
    for (i = 0; i < ESP3D_NUM_CARDS; i++) {
        a[i] = 0;
        b[i] = 0;
    }
    for (i = 0; i < ESP3D_NUM_CARDS; i++) {
        do {
            k = MG_RAND(ESP3D_NUM_CARDS);
        } while (b[k] != 0);
        b[k] = 1;
        a[i] = k & 0xff;
    }
    m = MG_RAND(n);
    v = m_target;
    for (j = 0; j < ESP3D_NUM_CARDS; j++) {
        if (v == a[j]) {
            a[j] = a[m];
            a[m] = v;
            break;
        }
    }
    l = 0;
    if (l < n) {
        o = 0;
        do {
            m_cards[l].m_x = ((unsigned short*)s_esp3_d_card_layout_by_count[n - ESP3D_MIN_LAYOUT_CARDS])[o]
                    << 12;
            m_cards[l].m_y = ((unsigned short*)s_esp3_d_card_layout_by_count[n - ESP3D_MIN_LAYOUT_CARDS]
                             )[l * ESP3D_LAYOUT_ENTRY_SHORTS + 1]
                    << 12;
            m_cards[l].m_active = 1;
            m_cards[l].m_visible = 1;
            m_cards[l].m_priority = 1;
            m_cards[l].m_face = (unsigned char)a[l];
            m_cards[l].m_state = 0;
            o += ESP3D_LAYOUT_ENTRY_SHORTS;
            l++;
        } while (l < n);
    }
    m_esp_model.m_texture_frame = m_target;
}

void dScMg3DEsp_c::clear_cards()
{
    int i;
    for (i = 0; i < ESP3D_NUM_CARDS; i++) {
        m_cards[i].m_x = 0;
        m_cards[i].m_y = 0;
        m_cards[i].m_timer = 0;
        m_cards[i].m_active = 0;
        m_cards[i].m_visible = 0;
        m_cards[i].m_face = 0;
        m_cards[i].m_priority = 0;
    }
}

void dScMg3DEsp_c::set_difficulty()
{
    int v = m_level;
    int mult = 2;
    if (v >= ESP3D_LEVEL_DIFF3) {
        m_difficulty = ESP3D_DIFFICULTY_3;
    } else if (v >= ESP3D_LEVEL_DIFF2) {
        m_difficulty = ESP3D_DIFFICULTY_2;
    } else if (v >= ESP3D_LEVEL_DIFF1) {
        m_difficulty = 1;
    } else {
        m_difficulty = 0;
        mult = 3;
    }
    m_flash_mode = MG_RAND(mult);
}

void dScMg3DEsp_c::resolve()
{
    update_rows();
    update_cards();
}

void dScMg3DEsp_c::await()
{
    int i;
    update_cards();
    if (m_touched == 0)
        return;
    m_phase = ESP_PHASE_RESOLVE;
    for (i = 0; i < ESP3D_NUM_CARDS; i++) {
        if (m_cards[i].m_active != 0) {
            if (m_cards[i].m_state != ESP3D_CARD_PICKED) {
                m_cards[i].m_active = 0;
                m_cards[i].m_visible = 0;
            }
        }
    }
}

void dScMg3DEsp_c::fade_out()
{
    m_fade_tick += 1;
    if (m_fade_tick >= ESP3D_FADE_TICKS) {
        m_fade_tick = 0;
        m_fade += 1;
        G2S_SetBlendAlpha(0, GX_WND_PLANEMASK_BG2, m_fade, ESP3D_FADE_MAX - m_fade);
    }
    update_cards();
    if (m_fade < ESP3D_FADE_MAX)
        return;
    m_fade = 0;
    m_fade_tick = 0;
    m_phase = ESP_PHASE_AWAIT;
    m_timer = 0;
}

void dScMg3DEsp_c::deal()
{
    if (m_timer != 0) {
        m_timer -= 1;
        if ((s16)m_timer < 0)
            m_timer = 0;
        return;
    }
    set_difficulty();
    m_esp_model.start_intro();
    deal_cards();
    m_phase = ESP_PHASE_FADE;
    free_gfx_slots_by_id(MG_BANNER_NONE);
    if (m_prompt_blink_count == 0) {
        m_prompt_enabled = 1;
        m_prompt_blink_count = 1;
        m_prompt_blink_timer = 0;
    }
}

void dScMg3DEsp_c::reset_round()
{
    clear_cards();
    m_timer = 0;
    m_fade_tick = 0;
    m_fade = 0;
    m_touched = 0;
    m_correct = 0;
    m_flash_mode = ESP3D_NO_FLASH;
    m_flash_step = 0;
    m_idle_timer = 0;
    m_flash_beats = 0;
    m_done = 1;
}
extern const unsigned int s_esp3_d_result_sfx[5] = { 402, 403, 404, 405, 406 };

void dScMg3DEsp_c::results()
{
    update_rows();
    if (m_timer != 0) {
        m_timer--;
        if (m_timer == ESP3D_REVEAL_FRAME) {
            if (m_correct != 0) {
                int idx = g_mg_scene != 0 ? g_mg_scene->m_hud_score : 0;
                while (idx >= ESP3D_NUM_CARDS)
                    idx -= ESP3D_NUM_CARDS;
                if (g_mg_scene != 0) {
                    dScMgBase_c* g = g_mg_scene;
                    if (g->m_hud_score < MG_COUNTER_MAX)
                        g->m_hud_score++;
                    if (g->m_hud_score > g->m_best_hud_score)
                        g->m_best_hud_score = g->m_hud_score;
                }
                Audio::play_bank2_2_d(s_esp3_d_result_sfx[idx]);
            } else {
                sound_play_bank2_2_d(NCS_SE_SYS_BUZZER);
            }
        }
        if ((s16)m_timer > 0)
            return;
        if (m_correct != 0) {
            int rem, quot;
            int score = g_mg_scene != 0 ? g_mg_scene->m_hud_score : 0;
            mg_submit_score(score);
            rem = g_mg_scene != 0 ? g_mg_scene->m_hud_score : 0;
            quot = 0;
            while (rem >= ESP3D_NUM_CARDS) {
                rem -= ESP3D_NUM_CARDS;
                quot++;
            }
            if (rem == 0 && quot != 0) {
                if (quot <= ESP3D_ESPER_ROUNDS)
                    mg_set_next_banner(MG_BANNER_ESPER);
                else
                    mg_set_next_banner(MG_BANNER_SUPER_ESPER);
                mg_set_shared_state(MG_STATE_ROUND_CLEAR);
            } else {
                m_level++;
                if (m_level > ESP3D_MAX_LEVEL)
                    m_level = ESP3D_MAX_LEVEL;
                start_round(-1);
            }
        } else {
            m_idle_timer = 0;
            m_done = 0;
            mg_show_banner(
                    MG_BANNER_GAME_OVER, ESP3D_BANNER_X, ESP3D_GAME_OVER_BANNER_Y, 1, -1, MG_BANNER_STYLE_AUTO
            );
            mg_set_shared_state(MG_STATE_GAME_OVER);
            m_esp_model.m_muted = 1;
        }
        m_prompt_enabled = 0;
        m_timer = 0;
    } else {
        int b;
        u8 i;
        if (m_correct != 0)
            return;
        b = 0;
        i = g_active_player_slot;
        if (g_touch_info[i].held != 0) {
            if (g_touch_info[i].edge != 0)
                b = 1;
        }
        if (b != 0)
            clear_cards();
        m_idle_timer++;
        if (m_idle_timer == ESP3D_IDLE_FRAMES)
            clear_cards();
        if (m_idle_timer >= ESP3D_IDLE_FRAMES + 1)
            m_idle_timer = ESP3D_IDLE_FRAMES + 1;
    }
}

void dScMg3DEsp_c::run_round()
{
    (this->*s3_d_esp_phase_table[m_phase])();
    update_flash();
}

void dScMg3DEsp_c::state_waiting()
{
    if (m_timer != 0) {
        m_timer -= 1;
        if ((s16)m_timer < 0)
            m_timer = 0;
        return;
    }
    m_round_state = 1;
    m_timer = ESP3D_REVEAL_FRAME;
}

void dScMg3DEsp_c::on_new_record()
{
    free_gfx_slots_by_id(MG_BANNER_GAME_OVER);
}

void dScMg3DEsp_c::start_round(int a)
{
    reset_round();
    m_round_state = 0;
    if (a == MG_STATE_ROUND_CLEAR) {
        m_level++;
        if (m_level > ESP3D_MAX_LEVEL)
            m_level = ESP3D_MAX_LEVEL;
    } else if (a == MG_STATE_GAME_OVER) {
        if (g_mg_scene != 0)
            g_mg_scene->m_hud_score = 0;
        m_level = 0;
        if (m_level > 9998)
            m_level = 9998;
    }
    m_esp_model.m_muted = 0;
    m_esp_model.reset();
    mg_show_banner(MG_BANNER_LEVEL, ESP3D_BANNER_X, ESP3D_LEVEL_BANNER_Y, 1, -1, MG_BANNER_STYLE_AUTO);
}

s32 dScMg3DEsp_c::cleanup_resources()
{
    g_esp_irie_model_file.release();
    g_irie_back_model_file.release();
    return 1;
}

s32 dScMg3DEsp_c::render()
{
    draw_banner();
    render_cards();
    render_rows();
    render_slots();
    m_camera.m_look_at.x = 0;
    m_camera.m_look_at.y = FX32_CONST(208);
    m_camera.m_look_at.z = FX32_CONST(64);
    m_camera.m_pos.x = -FX32_CONST(301);
    m_camera.m_pos.y = FX32_CONST(224);
    m_camera.m_pos.z = FX32_CONST(64);
    m_camera.m_fov_angle = DEG(16.875);
    camera_update_matrices(&m_camera);
    m_texture_transformer.refresh_frame(m_model1.data);
    m_model1.render(0);
    m_esp_model.render();
    m_model2.render(0);
    return 1;
}

s32 dScMg3DEsp_c::behavior()
{
    (this->*s3_d_esp_round_table[m_round_state])();
    update_slots();
    m_texture_transformer.advance();
    m_esp_model.behavior();
    return 1;
}

s32 dScMg3DEsp_c::init_resources()
{
    Mat4x3 identity;
    void* f;
    void* r5v;
    void* r4v;

    g_main_screen_layers = DISPLAY_LAYER_BG0 | DISPLAY_LAYER_OBJ;
    g_sub_screen_layers = DISPLAY_LAYER_OBJ;
    G3X_SetFog(false, 0, 2, 0x1000);
    initialise_vram_globals();

    G2_SetBG0Priority(1);
    mg_set_top_screen_y_offset(ESP3D_TOP_SCREEN_Y_OFFSET_ALT);

    m_camera.m_look_at.x = 0;
    m_camera.m_look_at.y = FX32_CONST(208);
    m_camera.m_look_at.z = FX32_CONST(64);
    m_camera.m_pos.x = -FX32_CONST(301);
    m_camera.m_pos.y = FX32_CONST(224);
    m_camera.m_pos.z = FX32_CONST(64);
    m_camera.m_fov_angle = DEG(16.875);
    camera_update_matrices(&m_camera);

    if (g_esp_irie_model_file.set_model_file_of(&m_model1, 1) == 0)
        return 0;

    dExtAnmTexSRT_c::prepare(*(BMDFile*)g_esp_irie_model_file.file_ptr, s_esp3_d_texture_anim);
    m_texture_transformer.set_file(s_esp3_d_texture_anim, ANIM_LOOP, FX32_ONE, 0);

    if (m_esp_model.init_resources() == 0)
        return 0;

    if (g_irie_back_model_file.set_model_file_of(&m_model2, 1) == 0)
        return 0;

    identity = s_esp3_d_identity_mtx;
    m_model1.mat4x3 = s_esp3_d_identity_mtx;
    m_model2.mat4x3 = identity;

    g_sub_screen_layers |= DISPLAY_LAYER_BG2;
    G2S_SetBG2Priority(0);
    G2S_BG2Mosaic(0);
    G2S_SetBG2Offset(0, 0);
    G2S_SetBG2ControlText(
            GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x1000, GX_BG_CHARBASE_0x10000
    );

    f = load_file(ASSET_D_2D_MG_BG_3D_ESP_NCG_BIN);
    decompress_lz16(f, (void*)((unsigned)G2S_GetBG2CharPtr() + ESP3D_BG2_CHAR_OFFSET));
    deallocate(f);

    f = load_file(ASSET_D_2D_MG_BG_3D_ESP_NCL_BIN);
    GXS_LoadBGPltt(f, ESP3D_BG_PLTT_OFFSET, ESP3D_BG_PLTT_BYTES);
    deallocate(f);

    f = load_file(ASSET_D_2D_MG_BG_3D_ESP_NSC_BIN);
    GXS_LoadBG2Scr(f, 0, ESP3D_SCREEN_BYTES);
    deallocate(f);

    r5v = load_file(ASSET_D_2D_MG_3D_ESP_NCG_BIN);
    r4v = load_file(ASSET_D_2D_MG_3D_ESP_NCL_BIN);
    decompress_lz16(r5v, G2S_GetOBJCharPtr());
    GXS_LoadOBJPltt(r4v, 0, ESP3D_OBJ_PLTT_BYTES);
    deallocate(r5v);
    deallocate(r4v);

    mg_set_top_screen_y_offset(ESP3D_TOP_SCREEN_Y_OFFSET);

    start_round(-1);

    m_timer = ESP3D_REVEAL_FRAME;

    m_credits = ESP3D_START_CREDITS;
    m_credits_shown = m_credits;
    m_round_state = 1;

    reset_slots();

    m_run_during_fade = 1;

    mg_show_banner(MG_BANNER_LEVEL, ESP3D_BANNER_X, ESP3D_LEVEL_BANNER_Y, 1, -1, MG_BANNER_STYLE_AUTO);

    s_mg_clear_banner_x = ESP3D_BANNER_X;
    s_mg_clear_banner_y = ~0x3f;

    m_hud_score = 0;

    return 1;
}

dScMg3DEsp_c* d_sc_mg3_d_esp_c_class_init(void)
{
    return new dScMg3DEsp_c;
}

ModelFileRefA g_esp_irie_model_file(ASSET_ESP_IRIE_BMD);
ModelFileRefA g_irie_back_model_file(ASSET_IRIE_BACK_BMD);
ModelFileRefA g_esp_card_model_file(ASSET_ESP_CARD_BMD);
ModelFileRefA g_esp_hamon_model_file(ASSET_ESP_HAMON_BMD);
AnimationFileRef g_esp_card_start_anim_file(ASSET_ESP_CARD_START_BCA);
AnimationFileRef g_esp_card_wait_anim_file(ASSET_ESP_CARD_WAIT_BCA);
AnimationFileRef g_esp_card_open_anim_file(ASSET_ESP_CARD_OPEN_BCA);
AnimationFileRef g_esp_card_open_wait_anim_file(ASSET_ESP_CARD_OPEN_WAIT_BCA);
AnimationFileRef g_esp_hamon_anim_file(ASSET_ESP_HAMON_BCA);
TexPatternFileRef g_esp_card_tex_seq_file(ASSET_ESP_CARD_BTP);

d_sc_mg3_d_esp_c_state s3_d_esp_round_table[3] = {
    &dScMg3DEsp_c::state_waiting,
    &dScMg3DEsp_c::run_round,
    &dScMg3DEsp_c::results,
};
d_sc_mg3_d_esp_c_state s3_d_esp_phase_table[4] = {
    &dScMg3DEsp_c::deal,
    &dScMg3DEsp_c::fade_out,
    &dScMg3DEsp_c::await,
    &dScMg3DEsp_c::resolve,
};
d_sc_mg3_d_esp_c_obj_state s3_d_esp_card_table[3] = {
    &dScMg3DEsp_c::card_exit,
    &dScMg3DEsp_c::card_touch,
    &dScMg3DEsp_c::card_seek,
};
d_sc_mg3_d_esp_c_obj_state s3_d_esp_row_table[3] = {
    &dScMg3DEsp_c::row_wait,
    &dScMg3DEsp_c::row_decay,
    &dScMg3DEsp_c::row_fade,
};
d_sc_mg3_d_esp_c_obj_state s3_d_esp_slot_fall_table[2] = {
    &dScMg3DEsp_c::slot_wait,
    &dScMg3DEsp_c::slot_fall,
};
d_sc_mg3_d_esp_c_obj_state s3_d_esp_slot_rise_table[4] = {
    &dScMg3DEsp_c::slot_setup,
    &dScMg3DEsp_c::slot_rise,
    &dScMg3DEsp_c::slot_kick,
    &dScMg3DEsp_c::slot_dampen,
};
d_sc_mg3_d_esp_c_state s3_d_esp_flash_table[3] = {
    &dScMg3DEsp_c::flash_once,
    &dScMg3DEsp_c::flash_sync,
    &dScMg3DEsp_c::flash_quick,
};

unsigned short s_hana_spin_angle[0x26];
