enum DAObjHmBsktAssetId {
    ASSET_HM_BASKET_BMD = 0x0618,
    ASSET_HM_BASKET_KCL = 0x0619
};

#include "engine/collision/surface_params.h"
#include "game/actors/object/ukiki_cage.h"
#include "engine/file/shared_file_ref.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"

#define OBJ_HM_BSKT_CLSN_SCALE 0x199
#define OBJ_HM_BSKT_STAR_ID_PARAM_MASK 15
#define OBJ_HM_BSKT_STAR_PARAM_HELD 0x50
#define OBJ_HM_BSKT_STAR_PARAM_RELEASED 0x20

#define MFLAG_CLIP_BEHAVIOR 0x1

enum DAObjHmBsktActorId {
    ACTOR_STAR = 178,
};

struct KCLFile;

extern CollisionFileRef g_hm_basket_collision_file;
extern ModelFileRef g_hm_basket_model_file;
extern CLPSBlock s_obj_hm_bskt_clps;

daObjHmBskt_c* da_obj_hm_bskt_c_class_init()
{
    return new daObjHmBskt_c();
}

s32 daObjHmBskt_c::init_resources()
{
    BMDFile* model_file = dExtSimpleModel_c::load_file(g_hm_basket_model_file);
    m_model.set_file(model_file, 1, -1);

    m_vert_accel = 0;
    m_terminal_velocity = 0;
    m_horz_speed = 0;
    m_scale.x = FX32_ONE;
    m_scale.y = FX32_ONE;
    m_scale.z = FX32_ONE;

    m_with_mesh_clsn.init(this, FX32_CONST(50), FX32_CONST(50), 0, 0);
    update_model_pos_and_rot_y();
    update_clsn_pos_and_rot();

    KCLFile* clsn_file = dBgW_Kc::load_file(g_hm_basket_collision_file);
    m_mesh_collider.set_file(clsn_file, m_clsn_mat, OBJ_HM_BSKT_CLSN_SCALE, m_angle.y, s_obj_hm_bskt_clps);

    FxVec3 star_pos;
    star_pos.x = m_pos.x;
    star_pos.y = m_pos.y;
    star_pos.z = m_pos.z;
    star_pos.y += FX32_CONST(60);
    m_star_actor = dActor_c::spawn(
            ACTOR_STAR,
            (u8)(create_param & OBJ_HM_BSKT_STAR_ID_PARAM_MASK) | OBJ_HM_BSKT_STAR_PARAM_HELD,
            star_pos,
            0,
            m_area_id,
            -1
    );

    return 1;
}

s32 daObjHmBskt_c::behavior()
{
    is_clsn_in_range_on_screen(0, 0);
    m_angle.y = m_angle.y + m_horz_speed;

    if (m_vert_accel != 0) {
        m_flags &= ~MFLAG_CLIP_BEHAVIOR;
        update_pos(0);
        check_landing(&m_with_mesh_clsn);

        FxVec3 pos = m_pos;
        pos.y += FX32_CONST(60);
        dActor_c* star = m_star_actor;
        star->m_pos.x = pos.x;
        star->m_pos.y = pos.y;
        star->m_pos.z = pos.z;
    }

    return 1;
}

s32 daObjHmBskt_c::render()
{
    update_model_pos_and_rot_y();
    update_clsn_pos_and_rot();
    m_model.render(0);
    return 1;
}

s32 daObjHmBskt_c::cleanup_resources()
{
    if (m_mesh_collider.is_enabled()) {
        m_mesh_collider.disable();
    }
    g_hm_basket_model_file.release();
    g_hm_basket_collision_file.release();
    return 1;
}

void daObjHmBskt_c::check_landing(dBgCh_Actr* clsn)
{
    d_bg_ch_actr_update_continuous_veneer(clsn);
    if (!clsn->is_on_ground())
        return;
    m_star_actor->mark_for_destruction();
    int px = m_pos.x;
    int pz = m_pos.z;
    int py = m_pos.y + FX32_CONST(150);
    FxVec3 p(px, py, pz);
    dActor_c::spawn(
            ACTOR_STAR,
            (unsigned char)(create_param & OBJ_HM_BSKT_STAR_ID_PARAM_MASK) | OBJ_HM_BSKT_STAR_PARAM_RELEASED,
            p,
            0,
            m_area_id,
            -1
    );
    ParticleFx::EffectSystem::new_simple(PTCL_BLOCK_BREAK_A, m_pos.x, m_pos.y, m_pos.z);
    ParticleFx::EffectSystem::new_simple(PTCL_BLOCK_BREAK_B, m_pos.x, m_pos.y, m_pos.z);
    mark_for_destruction();
}

ModelFileRef g_hm_basket_model_file(ASSET_HM_BASKET_BMD);
CollisionFileRef g_hm_basket_collision_file(ASSET_HM_BASKET_KCL);
