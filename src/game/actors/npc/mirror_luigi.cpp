#include "game/actors/npc/mirror_luigi.h"
#include "audio/sound_ids.h"
#include "engine/file/shared_file_ref.h"
#include "game/player/player_actor.h"
#include "game/camera/camera.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/matrix_stack.h"
#include "nitro/fx/fx_matrix43_internal.h"
#include "nitro/fx/fx_types.h"
#include "engine/save/save_section.h"
#include "engine/math/calc.h"

#define LUIGI_POS_SHIFT 3

#define current_player() g_players[g_local_player_id]

#define MAT_CLEAR 0x80
#define MAT_SET 0x40
#define FX_ONE 0x1000
#define FADE_FULL 0x1ffff
#define FADE_STEP 0x400
#define HIDE_BIT 0x20000
#define REQ_RESET 1
#define REQ_FADE 2
#define SYS_HOLD 0x10
#define kShadowOpacity 15
#define APPEAR_SOUND 0x179
#define MIRROR_SX (-0x1000)

int g_mirror_luigi_unused_fade = FADE_FULL;
extern int g_mirror_luigi_unused_word;
extern int g_mirror_luigi_fade_dither;
extern int g_mirror_luigi_request;
extern int g_mirror_luigi_fade;
extern DaLuigiState s_mirror_state;

extern ModelFileRef g_luigi_model_file;
extern ModelFileRef g_luigi_head_cap_model_file;
extern AnimationFileRef g_l_wait_animation_file;
extern TexPatternFileRef g_l_tx_bodytrans_tex_seq_file;
extern TexPatternFileRef g_l_tx_headtrans_tex_seq_file;

extern unsigned char g_local_player_id;
extern daPly_c* g_players[];
extern dCamera_c* g_camera;

extern "C" {
unsigned int sound_play_bank3_2_d(unsigned int soundID);

void MTX_Scale43_Veneer(Mat4x3* m, int sx, int sy, int sz);
void MTX_Concat33(const int* a, const int* b, int* dst);
}

daLuigi_c* da_luigi_c_class_init()
{
    return new daLuigi_c();
}

int daLuigi_c::init_resources()
{
    FxVec3 t;

    m_anm_model.set_file(dExtSimpleModel_c::load_file(g_luigi_model_file), 1, -1);
    m_anm_model.clear_material_flags(MAT_CLEAR);
    m_anm_model.set_material_flags(MAT_SET);

    m_model.set_file(dExtSimpleModel_c::load_file(g_luigi_head_cap_model_file), 1, -1);
    m_model.clear_material_flags(MAT_CLEAR);
    m_model.set_material_flags(MAT_SET);

    dExtAnmTexPat_c::prepare(
            *(BMDFile*)g_luigi_model_file.file_ptr, *(BTPFile*)g_l_tx_bodytrans_tex_seq_file.file_ptr
    );
    m_texture_sequences[0].set_file(*(BTPFile*)g_l_tx_bodytrans_tex_seq_file.file_ptr, ANIM_LOOP, FX_ONE, 0);
    dExtAnmTexPat_c::prepare(
            *(BMDFile*)g_luigi_head_cap_model_file.file_ptr, *(BTPFile*)g_l_tx_headtrans_tex_seq_file.file_ptr
    );
    m_texture_sequences[1].set_file(*(BTPFile*)g_l_tx_headtrans_tex_seq_file.file_ptr, ANIM_LOOP, FX_ONE, 0);

    m_shadow_model.init_cylinder();

    m_anm_model.set_anim(dExtFrameCtrl_c::load_file(g_l_wait_animation_file), ANIM_LOOP, FX_ONE, 0);

    vec3_asr(&t, &m_pos, LUIGI_POS_SHIFT);
    matrix4_x3_from_translation(&g_scratch_mtx, t.x, t.y, t.z);
    matrix4_x3_apply_in_place_to_rotation_y(&g_scratch_mtx, m_angle.y);

    m_anm_model.mat4x3 = g_scratch_mtx;
    m_model.mat4x3 = g_scratch_mtx;

    set_state(&s_mirror_state, current_player());

    g_mirror_luigi_request = 0;
    g_mirror_luigi_unused_fade = FADE_FULL;
    g_mirror_luigi_fade = 0;
    return 1;
}

int daLuigi_c::behavior()
{
    int depth, radius;
    daPly_c* player;

    if (g_mirror_luigi_request & REQ_RESET) {
        g_mirror_luigi_fade = 0;
        g_mirror_luigi_unused_fade = FADE_FULL;
        g_mirror_luigi_unused_word = 0;
    } else if ((g_mirror_luigi_request & REQ_FADE) && !(g_save_block.file.flags1 & SYS_HOLD)) {
        approach_linear(g_mirror_luigi_fade, FADE_FULL, FADE_STEP);
        g_mirror_luigi_fade_dither
                = (g_mirror_luigi_fade_dither & ~HIDE_BIT) + (FADE_FULL - g_mirror_luigi_fade);
    }
    player = current_player();
    if (m_state->execute)
        (this->*m_state->execute)(player);
    matrix4_x3_from_translation(&m_shadow_matrix, m_pos.x >> 3, m_pos.y >> 3, m_pos.z >> 3);
    player->get_shadow_size(&depth, &radius);
    drop_shadow_rad_height(m_shadow_model, m_shadow_matrix, radius, depth, kShadowOpacity);
    g_camera->m_framed_actor = this;
    return 1;
}

int daLuigi_c::render()
{
    daPly_c* player;
    dExtSimpleModel_c* body;
    ModelParts* comps;
    BMDFile* file;
    Mat4x3* mat;
    unsigned int bone;
    MtxFx43Raw* dst;
    MtxFx43Raw* src;

    if (g_mirror_luigi_fade == 0)
        return 1;

    player = current_player();
    body = (dExtSimpleModel_c*)player->get_body_model();

    comps = &m_anm_model.data;
    file = comps->model_file;
    dst = (MtxFx43Raw*)comps->transforms;
    src = (MtxFx43Raw*)body->data.transforms;
    for (bone = 0; bone < file->num_bones; bone++) {
        *(MtxFx43Raw*)((long long)(int)dst) = *src;
        src++;
        dst++;
    }

    mat = &m_anm_model.mat4x3;
    *mat = body->mat4x3;
    mat->t.x = -mat->t.x;
    MTX_Scale43_Veneer(&g_scratch_mtx, MIRROR_SX, FX_ONE, FX_ONE);
    MTX_Concat33((const int*)mat, (const int*)&g_scratch_mtx, (int*)mat);
    m_model.mat4x3 = *mat;

    if (g_mirror_luigi_fade_dither & HIDE_BIT)
        return 1;

    m_anm_model.dExtSimpleModel_c::render(0);
    m_model.data.transforms[0] = m_anm_model.data.transforms[15];
    m_texture_sequences[0].refresh_frame(m_anm_model.data);
    m_texture_sequences[0].curr_frame = player->m_is_vanish << 12;
    m_texture_sequences[1].refresh_frame(m_model.data);
    m_texture_sequences[1].curr_frame = player->m_is_vanish << 12;
    m_model.render(0);
    return 1;
}

void daLuigi_c::on_pending_destroy()
{ }

int daLuigi_c::cleanup_resources()
{
    g_luigi_model_file.release();
    g_luigi_head_cap_model_file.release();
    g_l_wait_animation_file.release();
    return 1;
}

int daLuigi_c::set_state(DaLuigiState* state, daPly_c* player)
{
    m_state = state;
    if (m_state->enter == 0)
        return 1;
    return (this->*m_state->enter)(player);
}

int daLuigi_c::enter_mirror(daPly_c* player)
{
    return 1;
}

int daLuigi_c::execute_mirror(daPly_c* player)
{
    int* pos = &player->m_pos.x;
    int x = pos[0];
    int z = pos[2];
    int y = pos[1];

    m_pos.x = -x;
    m_pos.y = y;
    m_pos.z = z;
    m_angle.y = -player->m_angle.y;
    return 1;
}

void daLuigi_c::request_appear_fade()
{
    g_mirror_luigi_request = REQ_FADE;
    sound_play_bank3_2_d(APPEAR_SOUND);
}

DaLuigiState s_mirror_state = {
    &daLuigi_c::enter_mirror,
    &daLuigi_c::execute_mirror,
};
