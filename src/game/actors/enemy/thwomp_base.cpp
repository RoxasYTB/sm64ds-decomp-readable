#pragma defer_codegen off

#include "game/actors/enemy/thwomp_base.h"
#include "game/game_common.h"
#include "game/game_decls.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_world.h"
#include "engine/collision/terrain_query_ground.h"
#include "nitro/fx/fx_types.h"
#include "audio/sound_player.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "engine/math/course_random.h"
#include "engine/math/calc.h"
#include "audio/sound_ids.h"
#include "game/actors/enemy/thwomp_states.h"

enum {
    YOSHI_EGG_ACTOR_ID = 9,
    DOSUN_ACTOR_ID = 0xa1,
};

#define DSNBASE_RISE_TIME 40
#define DSNBASE_REST_RANGE 10
#define DSNBASE_REST_MIN 20
#define DSNBASE_REST_TIME 10
#define DSNBASE_HOVER_RANGE 30
#define DSNBASE_HOVER_MIN 10
#define DSNBASE_SHADOW_GROW 0x60
#define DSNBASE_SHADOW_ALPHA 0xf
#define DSNBASE_KCL_SCALE 0x199

void da_dsn_base_c_emit_deleting_destructor(daDsnBase_c* p)
{
    delete p;
}

void da_dsn_base_c_emit_destructor(daDsnBase_c* p)
{
    p->~daDsnBase_c();
}

int daDsnBase_c::wake_near_yoshi_egg()
{
    dActor_c* egg = closest_with_actor_id(YOSHI_EGG_ACTOR_ID);
    if (egg != 0) {
        FxVec3 aim_pos;
        aim_pos.x = m_pos.x;
        aim_pos.y = m_pos.y;
        aim_pos.z = m_pos.z;
        aim_pos.y = aim_pos.y + on_aimed_at_with_egg();
        if (vec3_dist(&m_pos, &egg->m_pos) < (m_clip_radius << 3)) {
            if (!m_mesh_collider.is_enabled()) {
                m_mesh_collider.enable_for(this);
                return 1;
            }
        }
    }
    return 0;
}

void daDsnBase_c::state_recover()
{
    int time_left = dec_if_above0_byte(&m_timer);
    if (time_left == 0) {
        m_state = DSN_STATE_RISE;
        m_timer = DSNBASE_RISE_TIME;
    }
}

void daDsnBase_c::state_rest()
{
    if (dec_if_above0_byte(&m_timer) != 0)
        return;
    m_state = DSN_STATE_RECOVER;
    unsigned int roll = random_int_internal(&g_actor_rng.value);
    unsigned int roll_high = roll >> 16;
    m_timer = (roll_high % DSNBASE_REST_RANGE + DSNBASE_REST_MIN);
}

static inline int is_actor_id(dActor_c* actor, int id)
{
    return actor->actor_id_value == id;
}

void daDsnBase_c::state_slam()
{
    FxVec3 dust_pos;
    FxVec3 quake_pos;
    m_speed.y = m_speed.y - FX32_CONST(4);
    m_pos.y = m_pos.y + m_speed.y;
    if (m_pos.y > m_ground_y)
        return;
    m_pos.y = m_ground_y;
    m_speed.y = 0;
    m_state = DSN_STATE_REST;
    m_timer = DSNBASE_REST_TIME;
    if (is_actor_id(this, DOSUN_ACTOR_ID)) {
        huge_landing_dust(true);
    } else {
        dust_pos.x = m_pos.x;
        dust_pos.y = m_pos.y;
        dust_pos.z = m_pos.z;
        dust_pos.y = dust_pos.y + FX32_CONST(60);
        ParticleFx::EffectSystem::new_simple(PTCL_GRINDEL_LANDING, dust_pos.x, dust_pos.y, dust_pos.z);
    }
    quake_pos.x = m_pos.x;
    quake_pos.y = m_pos.y;
    quake_pos.z = m_pos.z;
    earthquake(quake_pos, FX32_CONST(2000));
    play_bank3_sound_at(NCS_SE_SCT_DSN_FALL, &m_cam_space_pos);
}

void daDsnBase_c::state_hover()
{
    int time_left = dec_if_above0_byte(&m_timer);
    if (time_left == 0)
        m_state = DSN_STATE_SLAM;
}

void daDsnBase_c::state_rise()
{
    m_pos.y += FX32_CONST(10);
    if (m_pos.y < m_rise_y)
        return;
    m_pos.y = m_rise_y;
    m_state = DSN_STATE_HOVER;
    m_timer
            = (((unsigned int)random_int_internal(&g_actor_rng.value) >> 0x10) % DSNBASE_HOVER_RANGE
               + DSNBASE_HOVER_MIN);
}

void daDsnBase_c::update_drop_shadow()
{
    int shadow_drop = FX32_CONST(32);
    int height_above_ground = m_pos.y - m_ground_y;
    if (height_above_ground <= FX32_CONST(20)) {
        height_above_ground = FX32_CONST(20);
        shadow_drop = 0;
    }
    int radius = FX_MUL(height_above_ground, DSNBASE_SHADOW_GROW);
    ThwompFileTable* files = m_file_table;
    int scale_x = files->shadow_extent_x - radius;
    if (scale_x < FX32_CONST(10.0))
        scale_x = FX32_CONST(10.0);
    int scale_z = files->shadow_extent_z - radius;
    if (scale_z < FX32_CONST(10.0))
        scale_z = FX32_CONST(10.0);
    m_clip_radius = height_above_ground + FX32_CONST(140);
    {
        int clamped = m_clip_radius;
        if (clamped < FX32_CONST(512))
            clamped = FX32_CONST(512);
        m_clip_radius = clamped;
    }
    m_clip_radius >>= 3;
    m_shadow_mtx = m_model.mat4x3;
    m_shadow_mtx.t.x = m_pos.x >> 3;
    m_shadow_mtx.t.y = (m_pos.y - shadow_drop) >> 3;
    m_shadow_mtx.t.z = m_pos.z >> 3;
    drop_shadow_scale_xyz(
            m_shadow_model,
            m_shadow_mtx,
            scale_x,
            height_above_ground + FX32_CONST(40),
            scale_z,
            DSNBASE_SHADOW_ALPHA
    );
}

int daDsnBase_c::cleanup_resources()
{
    ThwompFileTable* files;
    if (m_mesh_collider.is_enabled())
        m_mesh_collider.disable();
    files = m_file_table;
    files->model->release();
    files = m_file_table;
    files->collision->release();
    files = m_file_table;
    if (files->texAnim != 0)
        files->texAnim->release();
    return 1;
}

int daDsnBase_c::render()
{
    ThwompFileTable* files = m_file_table;
    if (files->texAnim != 0)
        m_texture_sequence.refresh_frame(m_model.data);
    m_model.render(0);
    return 1;
}

s32 daDsnBase_c::init()
{
    FxVec3 probe_pos;
    BMDFile* bmd;
    KCLFile* kcl;
    ThwompFileTable* files;
    CLPSBlock* clps;
    SharedFileRef* texAnim;

    files = m_file_table;
    bmd = dExtSimpleModel_c::load_file(*files->model);
    m_model.set_file(bmd, 1, -1);
    update_model_pos_and_rot_y();
    update_clsn_pos_and_rot();

    files = m_file_table;
    kcl = dBgW_Kc::load_file(*files->collision);
    clps = files->clps;
    m_mesh_collider.set_file(kcl, m_clsn_mat, DSNBASE_KCL_SCALE, m_angle.y, *clps);
    m_mesh_collider.set_before_clsn_callback(&dBgW::update_pos_and_angs);
    m_mesh_collider.enable_for(this);

    texAnim = m_file_table->texAnim;
    if (texAnim != 0) {
        dExtAnmTexPat_c::load_file(*texAnim);
        files = m_file_table;
        dExtAnmTexPat_c::prepare(*(BMDFile*)files->model->file_ptr, *(BTPFile*)files->texAnim->file_ptr);
        files = m_file_table;
        texAnim = files->texAnim;
        m_texture_sequence.set_file(*(BTPFile*)texAnim->file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0);
    }

    if (!m_shadow_model.init_cuboid())
        return 0;

    probe_pos.x = m_pos.x;
    probe_pos.y = m_pos.y;
    probe_pos.z = m_pos.z;
    probe_pos.y = probe_pos.y + FX32_CONST(50);
    {
        dBgCh_Gnd ground;
        ground.set_obj_and_pos(probe_pos, 0);
        m_ground_y = probe_pos.y;
        if (ground.detect_clsn())
            m_ground_y = ground.clsn_y;

        m_rise_y = m_pos.y + FX32_CONST(400);
        m_pos.y = m_ground_y;
        m_timer = DSNBASE_RISE_TIME;
        m_vert_accel = -FX32_CONST(4);
        m_terminal_velocity = -FX32_CONST(60);
        m_horz_speed = FX32_CONST(12);
        m_land_count = 0;
    }
    return 1;
}
