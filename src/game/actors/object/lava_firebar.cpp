enum DaObjFlKomaUCAssetId {
    ASSET_FL_KOMA_U_BMD = 0x05f7,
    ASSET_FL_KOMA_U_KCL = 0x05f8
};

#include "engine/collision/surface_params.h"
#include "game/actors/object/lava_firebar.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_world.h"
#include "game/player/player_actor.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/calc.h"

#define OBJ_FL_KOMA_U_NUM_COLLIDERS 8

#define OBJ_FL_KOMA_U_CLSN_SCALE 0x199
#define OBJ_FL_KOMA_U_FLAMES_PER_SIDE 4
#define OBJ_FL_KOMA_U_FLAME_SPACING 0x96000L
#define OBJ_FL_KOMA_U_FLAME_INNER 0x64000L

#define MFLAG_OFF_SCREEN 0x8

enum DaObjFlKomaUCActorId {
    ACTOR_PLAYER = 191,
};

#pragma defer_codegen off

struct FileTable {
    SharedFileRef* model;
    SharedFileRef* collision;
    CLPSBlock* clps;
};

extern const FileTable s_fl_koma_u_files;

daObjFl_KomaU_c::~daObjFl_KomaU_c()
{ }

s32 daObjFl_KomaU_c::cleanup_resources()
{
    if (m_mesh_collider.is_enabled())
        m_mesh_collider.disable();
    s_fl_koma_u_files.model->release();
    s_fl_koma_u_files.collision->release();
    return 1;
}

s32 daObjFl_KomaU_c::render()
{
    m_model.render(0);
    return 1;
}

static inline int is_off_screen(dActor_c* actor)
{
    return (actor->m_flags & MFLAG_OFF_SCREEN) != 0;
}

static inline int is_player_actor(dActor_c* actor)
{
    return actor->actor_id_value == ACTOR_PLAYER;
}

s32 daObjFl_KomaU_c::behavior()
{
    m_angle.y -= DEG(1.40625);

    if (is_off_screen(this)) {
        if (m_mesh_collider.is_enabled())
            m_mesh_collider.disable();
        return 1;
    }

    update_model_pos_and_rot_y();
    matrix4_x3_from_rotation_y(&g_scratch_mtx, m_angle.y);

    for (int i = 0; i < OBJ_FL_KOMA_U_NUM_COLLIDERS; i++) {
        FxVec3 input;
        FxVec3 output;

        input.z = 0;
        output.x = 0;
        output.y = 0;
        output.z = 0;
        input.x = 0;
        input.y = 0;

        input.z = i < OBJ_FL_KOMA_U_FLAMES_PER_SIDE
                ? (i - OBJ_FL_KOMA_U_FLAMES_PER_SIDE) * OBJ_FL_KOMA_U_FLAME_SPACING
                        - OBJ_FL_KOMA_U_FLAME_INNER
                : (i - (OBJ_FL_KOMA_U_FLAMES_PER_SIDE - 1)) * OBJ_FL_KOMA_U_FLAME_SPACING
                        + OBJ_FL_KOMA_U_FLAME_INNER;

        MTX_MultVec43(&input, &g_scratch_mtx, &output);
        VEC_Add(&output, &m_pos, &output);

        m_colliders[i].pos = output;

        u32 id = m_colliders[i].other_owner;
        if (id != 0) {
            dActor_c* actor = dActor_c::find_with_id(id);
            if (actor != 0 && is_player_actor(actor))
                ((daPly_c*)actor)->burn();
        }

        output.y += FX32_CONST(100);
        mParticleID[0][i]
                = ParticleFx::EffectSystem::New(mParticleID[0][i], PTCL_FIRE_BAR_A, output.x, output.y, output.z, 0, 0);
        mParticleID[1][i]
                = ParticleFx::EffectSystem::New(mParticleID[1][i], PTCL_FIRE_BAR_B, output.x, output.y, output.z, 0, 0);

        m_colliders[i].clear();
        m_colliders[i].refresh_frame();
    }

    if (is_clsn_in_range(0, 0) != 0)
        update_clsn_pos_and_rot();
    return 1;
}

s32 daObjFl_KomaU_c::init_resources()
{
    int i;

    m_model.set_file(dExtSimpleModel_c::load_file(*s_fl_koma_u_files.model), 1, -1);
    for (i = 0; i < OBJ_FL_KOMA_U_NUM_COLLIDERS; i++)
        m_colliders[i].init(m_pos, FX32_CONST(75), FX32_CONST(150), DCC_CHAR_MOVEMENT | DCC_ENEMY, 0);
    update_model_pos_and_rot_y();
    update_clsn_pos_and_rot();
    m_mesh_collider.set_file(
            dBgW_Kc::load_file(*s_fl_koma_u_files.collision),
            m_clsn_mat,
            OBJ_FL_KOMA_U_CLSN_SCALE,
            m_angle.y,
            *s_fl_koma_u_files.clps
    );
    m_mesh_collider.set_before_clsn_callback(&dBgW::update_pos_and_angs);
    return 1;
}

daObjFl_KomaU_c* da_obj_fl_koma_u_c_class_init()
{
    return new daObjFl_KomaU_c();
}

ModelFileRef g_fl_koma_u_model_file(ASSET_FL_KOMA_U_BMD);
CollisionFileRef g_fl_koma_u_collision_file(ASSET_FL_KOMA_U_KCL);

CLPSBlock s_fl_koma_u_clps_block = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x0001,
    { { CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 0, 0), CLPS_NO_PATH }, CLPS_UNUSED_ENTRY, CLPS_UNUSED_ENTRY },
};

extern const FileTable s_fl_koma_u_files
        = { &g_fl_koma_u_model_file, &g_fl_koma_u_collision_file, &s_fl_koma_u_clps_block };
