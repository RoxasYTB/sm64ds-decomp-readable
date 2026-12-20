enum DAObjIceBlockAssetId {
    ASSET_ICE_BLOCK_LL_BMD = 0x045a,
    ASSET_ICE_BLOCK_LL_KCL = 0x045b
};

#include "game/actors/object/ice_block.h"
#include "game/player/player_actor.h"
#include "game/actors/item/power_star.h"
#include "audio/sound_player.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_world.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "nitro/fx/fx_types.h"
#include "engine/math/calc.h"
#include "nitro/fx/fx_coprocessor.h"
#include "audio/sound_ids.h"

#define OBJ_ICE_BLOCK_ICE_BLOCK_LL_POLYGON_ID 0x17
#define OBJ_ICE_BLOCK_PTCL_A 0x77
#define OBJ_ICE_BLOCK_PTCL_B 0x78
#define OBJ_ICE_BLOCK_EMIT_RADIUS 15
#define OBJ_ICE_BLOCK_STAR_ID_PARAM_MASK 15
#define OBJ_ICE_BLOCK_STAR_PARAM_FLAG 0x20

struct KCLFile;
struct CLPSBlock;

extern CollisionFileRef g_ice_block_ll_collision_file;
extern ModelFileRef g_ice_block_ll_model_file;
extern CLPSBlock g_ice_block_clps;

extern "C" { }
void play_bank3_sound_at_position(u32 soundID, const FxVec3* pos);

enum {
    kStarActorID = 0xb2,
    STAR_BASE_ACTOR_ID = 0xb4,
    MELT_FRAMES = 30,
    SHARD_HEIGHT = 0x96000,
};

daObjIceBlock_c* da_obj_ice_block_c_class_init()
{
    return new daObjIceBlock_c();
}

s32 daObjIceBlock_c::init_resources()
{
    m_model.set_file(
            dExtSimpleModel_c::load_file(g_ice_block_ll_model_file), 1, OBJ_ICE_BLOCK_ICE_BLOCK_LL_POLYGON_ID
    );
    m_collider.init(
            this,
            FX32_CONST(200),
            FX32_CONST(300),
            DCC_CHAR_MOVEMENT | DCC_PLAYER_INTERACT,
            DCC_EXPLOSION | DCC_FIRE
    );
    update_model_pos_and_rot_y();
    update_clsn_pos_and_rot();

    KCLFile* kcl = dBgW_Kc::load_file(g_ice_block_ll_collision_file);
    m_mesh_collider.set_file(kcl, m_clsn_mat, FX32_CONST(1.0), m_angle.y, g_ice_block_clps);
    m_scale = FX32_CONST(1.0);
    return 1;
}

s32 daObjIceBlock_c::behavior()
{
    is_clsn_in_range_on_screen(0, 0);

    if (m_melt_timer != 0) {
        m_scale = FX_Div(m_melt_timer << 12, MELT_FRAMES << 12);

        if (dec_if_above0_byte(&m_melt_timer) == 0) {
            dActor_c* star = m_contained_actor;
            if (star != 0 && star->actor_id_value == kStarActorID)
                ((daStar_c*)star)->m_in_ice_block = 0;
            mark_for_destruction();
        } else {
            FxVec3 pos;
            pos.x = m_pos.x;
            pos.y = m_pos.y;
            pos.z = m_pos.z;
            pos.y += FX_MUL(m_scale, SHARD_HEIGHT);

            m_particle_handle1 = ParticleFx::EffectSystem::New(
                    m_particle_handle1, OBJ_ICE_BLOCK_PTCL_A, pos.x, pos.y, pos.z, 0, 0
            );
            m_particle_handle2 = ParticleFx::EffectSystem::New(
                    m_particle_handle2, OBJ_ICE_BLOCK_PTCL_B, pos.x, pos.y, pos.z, 0, 0
            );

            u32 handle = m_particle_handle1;
            if (handle != 0) {
                ParticleFx::EffectSystem* sys = ParticleFx::EffectSystem::from_unique_id(handle);
                if (sys != 0)
                    sys->emit_radius = m_scale * OBJ_ICE_BLOCK_EMIT_RADIUS;
            }
            handle = m_particle_handle2;
            if (handle != 0) {
                ParticleFx::EffectSystem* sys = ParticleFx::EffectSystem::from_unique_id(handle);
                if (sys != 0)
                    sys->emit_radius = m_scale * OBJ_ICE_BLOCK_EMIT_RADIUS;
            }
        }
        return 1;
    }

    if (m_collider.other_owner != 0) {
        if (m_collider.hit_flags & DCC_FIRE) {
            m_melt_timer = MELT_FRAMES;
            play_bank3_sound_at_position(NCS_SE_ICEBLOCK_MELT, &m_cam_space_pos);
            release_star();
        }
        if (m_collider.hit_flags & DCC_EXPLOSION)
            kill();
    }

    m_collider.clear();
    m_collider.refresh_frame();
    return 1;
}

s32 daObjIceBlock_c::render()
{
    FxVec3 scale;
    scale.x = m_scale;
    scale.y = m_scale;
    scale.z = m_scale;
    m_model.render(&scale);
    return 1;
}

s32 daObjIceBlock_c::cleanup_resources()
{
    if (m_mesh_collider.is_enabled())
        m_mesh_collider.disable();
    g_ice_block_ll_model_file.release();
    g_ice_block_ll_collision_file.release();
    return 1;
}

void daObjIceBlock_c::kill()
{
    FxVec3 pos;
    FxVec3 dust_pos;
    Audio::play_bank3(NCS_SE_SCT_BLOCK_BURST, m_cam_space_pos);
    int x = m_pos.x;
    int y = m_pos.y + SHARD_HEIGHT;
    int z = m_pos.z;
    pos.x = x;
    pos.y = y;
    pos.z = z;
    ParticleFx::EffectSystem::new_simple(PTCL_ICE_BREAK_A, pos.x, pos.y, pos.z);
    ParticleFx::EffectSystem::new_simple(PTCL_ICE_BREAK_B, pos.x, pos.y, pos.z);
    ParticleFx::EffectSystem::new_simple(PTCL_ICE_BREAK_C, pos.x, pos.y, pos.z);
    dust_pos.x = pos.x;
    dust_pos.y = pos.y;
    dust_pos.z = pos.z;
    poof_dust_at(dust_pos);
    release_star();
    mark_for_destruction();
}

void daObjIceBlock_c::on_hit_by_mega_char(daPly_c& player)
{
    player.inc_mega_kill_count();
    kill();
}

void daObjIceBlock_c::release_star()
{
    dActor_c* star = m_contained_actor;
    if (star == 0)
        return;
    if (star->actor_id_value != kStarActorID)
        return;

    FxVec3 pos;
    FxVec3* star_pos = &star->m_pos;
    u32 create_param = star->create_param;
    pos.x = star_pos->x;
    pos.y = star_pos->y;
    pos.z = star_pos->z;

    Vector316 rot = m_contained_actor->m_angle;

    m_contained_actor->mark_for_destruction();

    u32 spawn_param = (u8)(create_param & OBJ_ICE_BLOCK_STAR_ID_PARAM_MASK) | OBJ_ICE_BLOCK_STAR_PARAM_FLAG;
    dActor_c::spawn(STAR_BASE_ACTOR_ID, spawn_param, pos, &rot, m_area_id, -1);
    m_contained_actor = dActor_c::spawn(kStarActorID, spawn_param, pos, &rot, m_area_id, -1);
    m_flags |= ACTOR_UPDATE_MASK_STAR_CUTSCENE;
}

ModelFileRef g_ice_block_ll_model_file(ASSET_ICE_BLOCK_LL_BMD);
CollisionFileRef g_ice_block_ll_collision_file(ASSET_ICE_BLOCK_LL_KCL);

u32 s_ice_block_bss_tail[2];
