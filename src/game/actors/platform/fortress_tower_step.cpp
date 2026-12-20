enum DaObjBkLiftCAssetId {
    ASSET_BK_LIFT01_BMD = 0x0599,
    ASSET_BK_LIFT01_KCL = 0x059a
};

#include "game/game_common.h"

#include "game/actors/platform/fortress_tower_step.h"
#include "game/player/player_actor.h"
#include "audio/sound_player.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_world.h"
#include "engine/collision/terrain_query_ground.h"
#include "nitro/fx/fx_types.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/math/calc.h"
#include "audio/sound_ids.h"
#include "game/stage/area_ids.h"

#define OBJ_BK_LIFT_INIT_RESOURCES_MOVE_TIMER_FRAMES 135

#define OBJ_BK_LIFT_KIND_PARAM_MASK 0xff
#define OBJ_BK_LIFT_KIND_RISING 2
#define OBJ_BK_LIFT_TURN_FRAMES 135
#define OBJ_BK_LIFT_PAUSE_FRAMES 90

#define OBJ_BK_LIFT_CLSN_SCALE 0x199

#define OBJ_BK_LIFT_SHADOW_ALPHA 15

extern CollisionFileRef g_bk_lift01_collision_file;
extern ModelFileRef g_bk_lift01_model_file;
extern struct CLPSBlock s_obj_bk_lift_clps;

extern s8 g_current_sublevel;
extern u8 g_current_star_id;

int is_star_collected_in_cur_level(int star_id);

daObjBk_Lift_c* da_obj_bk_lift_c_class_init()
{
    return new daObjBk_Lift_c();
}

#pragma long_calls on
void daObjBk_Lift_c::on_stood_upon(dBgW* collider, dActor_c* lift, dActor_c* rider)
{
    static_cast<daObjBk_Lift_c*>(lift)->on_stood_on(rider);
}
#pragma long_calls off

void daObjBk_Lift_c::on_stood_on(dActor_c* rider)
{
    m_just_stepped_on = 1;
    m_move = 1;
}

int daObjBk_Lift_c::init_resources()
{
    m_model.set_file(dExtSimpleModel_c::load_file(g_bk_lift01_model_file), 1, -1);
    m_shadow_model.init_cuboid();
    update_model_pos_and_rot_y();
    update_clsn_pos_and_rot();

    m_mesh_collider.set_file(
            dBgW_Kc::load_file(g_bk_lift01_collision_file),
            m_clsn_mat,
            OBJ_BK_LIFT_CLSN_SCALE,
            m_angle.y,
            s_obj_bk_lift_clps
    );
    m_mesh_collider.set_before_clsn_callback(&dBgW::update_pos_with_velocity);
    m_mesh_collider.set_stood_on_callback(&on_stood_upon);

    FxVec3 probe_pos;
    probe_pos.x = m_pos.x;
    probe_pos.y = m_pos.y;
    probe_pos.z = m_pos.z;
    probe_pos.y -= FX32_CONST(20);

    dBgCh_Gnd ground;
    ground.set_obj_and_pos(probe_pos, 0);
    m_floor_pos_y = probe_pos.y;
    if (ground.detect_clsn())
        m_floor_pos_y = ground.clsn_y;

    u16 angle = m_angle.y;
    int sine = FX_SinIdx(angle >> 4);
    m_shadow_offset_x = FX_MUL(sine, FX32_CONST(200));
    angle = m_angle.y;
    int cosine = FX_CosIdx(angle >> 4);
    m_shadow_offset_y = FX_MUL(cosine, FX32_CONST(200));

    update_shadow();

    m_prev_angle.y = m_angle.y + DEG(180);
    m_move_timer = OBJ_BK_LIFT_INIT_RESOURCES_MOVE_TIMER_FRAMES;

    int kind = create_param & OBJ_BK_LIFT_KIND_PARAM_MASK;
    if (kind != OBJ_BK_LIFT_KIND_RISING) {
        m_horz_speed = FX32_CONST(3);
    } else {
        m_min_pos_y = m_pos.y;
        m_max_pos_y = m_min_pos_y + FX32_CONST(500);
        m_terminal_velocity = -FX32_CONST(60);
        m_speed.y = FX32_CONST(10);
    }

    if (g_current_sublevel == SUBLEVEL_BATTAN_KING_MAP
        && (g_current_star_id == 1 || is_star_collected_in_cur_level(1) == 0) && m_pos.y >= FX32_CONST(3500))
        return 0;

    return 1;
}

int daObjBk_Lift_c::behavior()
{
    int kind = create_param & OBJ_BK_LIFT_KIND_PARAM_MASK;

    if (kind == 1) {
        if (dec_if_above0_byte(&m_move_timer) == 0) {
            m_prev_angle.y += DEG(180);
            m_move_timer = OBJ_BK_LIFT_TURN_FRAMES;
        }
        update_pos(0);
        update_model_pos_and_rot_y();
        if (is_clsn_in_range(FX32_CONST(336), FX32_ONE) != 0)
            update_clsn_pos_and_rot();
    } else if (kind == OBJ_BK_LIFT_KIND_RISING) {
        if (dec_if_above0_byte(&m_move_timer) == 0) {
            if (m_move != 0) {
                int flag;
                int bound;
                int y;

                update_pos(0);
                bound = m_min_pos_y;
                y = m_pos.y;
                flag = (y >= bound);
                if (flag == 0) {
                    m_pos.y = (y < bound) ? bound : y;
                    m_speed.y = FX32_CONST(10);
                    if (m_just_stepped_on == 0)
                        m_move = 0;
                } else {
                    bound = m_max_pos_y;
                    flag = (y <= bound);
                    if (flag == 0) {
                        m_pos.y = (y > bound) ? bound : y;
                        m_speed.y = -FX32_CONST(10);
                        m_move_timer = OBJ_BK_LIFT_PAUSE_FRAMES;
                    }
                }
            }
        }
        update_model_pos_and_rot_y();
        if (is_clsn_in_range(FX32_CONST(336), FX32_ONE) != 0)
            update_clsn_pos_and_rot();
        if (vec3_dist(&m_pos, &m_prev_pos) != 0) {
            m_sound_id = Audio::play_long(m_sound_id, NCS_SEQARC_SCENE, NCS_SE_SCL_MOVE, m_cam_space_pos, 0);
        }
        m_just_stepped_on = 0;
    } else {
        is_clsn_in_range(FX32_CONST(336), FX32_ONE);
    }

    m_mesh_collider.set_clip_radius(FX32_CONST(336));
    m_mesh_collider.set_clip_offset_y(FX32_ONE);
    update_shadow();
    return 1;
}

int daObjBk_Lift_c::render()
{
    m_model.render(0);
    return 1;
}

int daObjBk_Lift_c::cleanup_resources()
{
    if (m_mesh_collider.is_enabled())
        m_mesh_collider.disable();

    g_bk_lift01_model_file.release();
    g_bk_lift01_collision_file.release();
    return 1;
}

void daObjBk_Lift_c::update_shadow()
{
    m_shadow_mat = m_model.mat4x3;
    m_shadow_mat.t.x = (m_pos.x - m_shadow_offset_x) >> 3;
    m_shadow_mat.t.y = m_floor_pos_y >> 3;
    m_shadow_mat.t.z = (m_pos.z - m_shadow_offset_y) >> 3;
    drop_shadow_scale_xyz(
            m_shadow_model,
            m_shadow_mat,
            FX32_CONST(400),
            FX32_CONST(40),
            FX32_CONST(600),
            OBJ_BK_LIFT_SHADOW_ALPHA
    );
}

void daObjBk_Lift_c::on_hit_by_mega_char(daPly_c& player)
{
    player.inc_mega_kill_count();
    kill();
}

void daObjBk_Lift_c::kill()
{
    FxVec3 dust_pos;
    ParticleFx::EffectSystem::new_simple(PTCL_STONE_BLOCK_BREAK, m_pos.x, m_pos.y, m_pos.z);
    dust_pos.x = m_pos.x;
    dust_pos.y = m_pos.y;
    dust_pos.z = m_pos.z;
    poof_dust_at(dust_pos);
    Audio::play_bank3(NCS_SE_SCT_BLOCK_BURST, m_cam_space_pos);
    mark_for_destruction();
}

ModelFileRef g_bk_lift01_model_file(ASSET_BK_LIFT01_BMD);
CollisionFileRef g_bk_lift01_collision_file(ASSET_BK_LIFT01_KCL);
