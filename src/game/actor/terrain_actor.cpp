#include "game/actor/terrain_actor.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "engine/collision/terrain_world.h"
#include "engine/collision/terrain_query_ray.h"
#include "engine/collision/terrain_query_actor.h"
#include "game/player/player_actor.h"
#include "audio/sound_player.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/calc.h"
#include "nitro/fx/fx_trigonometry.h"

extern "C" {
int d_bg_ch_actr_is_on_ceiling(dBgCh_Actr* clsn);
void* d_bg_ch_actr_get_under_result(void* clsn);
void mark_hit_level_object(daPly_c* player);
}

static inline int is_actor_id(const dActor_c* actor, int id)
{
    return actor->actor_id_value == id;
}

#include "engine/collision/terrain_event.h"
#include "audio/sound_ids.h"

#define MODEL_POS_SHIFT 3

#define BG_ACTOR_ID_PLAYER    0xbf
#define BG_ACTOR_ID_KI_HASIRA 0x3a
#define BG_ACTOR_ID_SLIDE_BOX 0x139
#define BG_CHAR_WARIO         2
#define BG_PUNCH_REACH        0x64
#define BG_KICK_REACH         0x96
#define BG_WARIO_REACH        0x82
#define ACTOR_FLAG_OFF_SCREEN 0x8
#define BG_MEGA_KNOCKBACK_FRAMES 30

int TerrainContactEvent::notify_floor_ground_pounded(dActor_c* other)
{
    dBgCh_Actr* clsn = (dBgCh_Actr*)this;
    if (clsn->is_on_ground()) {
        dBgPi* hit = clsn->get_floor_result();
        if (hit->get_clsn_id() != -1) {
            dActor_c* owner = dActor_c::find_with_id(hit->get_clsn_id());
            if (owner != 0) {
                owner->on_ground_pounded(*other);
                return 1;
            }
        }
    }
    return 0;
}

int TerrainContactEvent::notify_wall_attacked1(dActor_c* other)
{
    dBgCh_Actr* clsn = (dBgCh_Actr*)this;
    if (clsn->is_on_wall()) {
        dBgPi* hit = clsn->get_wall_result();
        if (hit->get_clsn_id() != -1) {
            dActor_c* owner = dActor_c::find_with_id(hit->get_clsn_id());
            if (owner != 0) {
                owner->on_attacked1(*other);
                return 1;
            }
        }
    }
    return 0;
}

int TerrainContactEvent::notify_front_attacked2(dActor_c* mover)
{
    FxVec3 start, end;

    dBgCh_Lin line;

    FxVec3* pos = &mover->m_pos;
    int x = pos->x;
    start.x = x;
    int y = pos->y;
    start.y = y;
    int z = pos->z;
    end.x = x;
    end.z = z;
    start.z = z;
    start.y = y + FX32_CONST(60);
    end.y = y + FX32_CONST(60);

    int reach = BG_PUNCH_REACH;
    if (mover->create_param == BG_CHAR_WARIO)
        reach = BG_WARIO_REACH;
    end.x += reach * FX_SinIdx((u16)mover->m_angle.y >> 4);
    end.z += reach * FX_CosIdx((u16)mover->m_angle.y >> 4);

    line.set_obj_and_line(start, end, mover);
    if (line.detect_clsn()) {
        if (is_actor_id(mover, BG_ACTOR_ID_PLAYER))
            ((daPly_c*)mover)->mark_hit_level_object();
        dBgPi hit(line);
        if (hit.get_clsn_id() != -1) {
            dActor_c* owner = dActor_c::find_with_id(hit.get_clsn_id());
            if (owner) {
                owner->on_attacked2(*mover);
                return 1;
            }
        }
    }
    return 0;
}

int TerrainContactEvent::notify_front_kicked(dActor_c* mover)
{
    FxVec3 start, end;

    dBgCh_Lin line;

    FxVec3* pos = &mover->m_pos;
    int x = pos->x;
    start.x = x;
    int y = pos->y;
    start.y = y;
    int z = pos->z;
    end.x = x;
    end.z = z;
    start.z = z;
    start.y = y + FX32_CONST(60);
    end.y = y + FX32_CONST(60);

    int reach = BG_KICK_REACH;
    if (mover->create_param == BG_CHAR_WARIO)
        reach = BG_WARIO_REACH;

    end.x += reach * FX_SinIdx((u16)mover->m_angle.y >> 4);
    end.z += reach * FX_CosIdx((u16)mover->m_angle.y >> 4);

    line.set_obj_and_line(start, end, mover);

    if (line.detect_clsn()) {
        if (is_actor_id(mover, BG_ACTOR_ID_PLAYER))
            ((daPly_c*)mover)->mark_hit_level_object();

        dBgPi hit(line);
        if (hit.get_clsn_id() != -1) {
            dActor_c* owner = dActor_c::find_with_id(hit.get_clsn_id());
            if (owner) {
                owner->on_kicked(*mover);
                return 1;
            }
        }
    }

    return 0;
}

int TerrainContactEvent::notify_wall_pushed(dActor_c* other)
{
    dBgCh_Actr* clsn = (dBgCh_Actr*)this;
    if (clsn->is_on_wall()) {
        dBgPi* hit = clsn->get_wall_result();
        if (hit->get_clsn_id() != -1) {
            dActor_c* owner = dActor_c::find_with_id(hit->get_clsn_id());
            if (owner != 0) {
                owner->on_pushed(*other);
                return 1;
            }
        }
    }
    return 0;
}

int TerrainContactEvent::notify_wall_hit_by_cannon_blasted_char(dActor_c* other)
{
    dBgCh_Actr* clsn = (dBgCh_Actr*)this;
    if (clsn->is_on_wall()) {
        dBgPi* hit = clsn->get_wall_result();
        if (hit->get_clsn_id() != -1) {
            dActor_c* owner = dActor_c::find_with_id(hit->get_clsn_id());
            if (owner != 0) {
                owner->on_hit_by_cannon_blasted_char(*other);
                return 1;
            }
        }
    }
    return 0;
}

int TerrainContactEvent::notify_hit_by_mega_char(daPly_c* player)
{
    dBgCh_Actr* clsn = (dBgCh_Actr*)this;
    dBgPi* hit;
    dActor_c* owner;
    if (clsn->is_on_wall() || clsn->is_on_ground() || d_bg_ch_actr_is_on_ceiling(clsn)) {
        hit = clsn->get_sphere_result();
        if (hit->get_clsn_id() != -1) {
            owner = dActor_c::find_with_id(hit->get_clsn_id());
            if (owner) {
                owner->on_hit_by_mega_char(*player);
                return 1;
            }
        }
    }
    return 0;
}

int TerrainContactEvent::notify_ceiling_hit_from_underneath(dActor_c* other)
{
    dBgCh_Actr* clsn = (dBgCh_Actr*)this;
    if (d_bg_ch_actr_is_on_ceiling(clsn)) {
        dBgPi* hit = clsn->get_sphere_result();
        if (hit->get_clsn_id() != -1) {
            dActor_c* owner = dActor_c::find_with_id(hit->get_clsn_id());
            if (owner != 0) {
                owner->on_hit_from_underneath(*other);
                return 1;
            }
        }
    }
    return 0;
}

int TerrainContactEvent::check_hazard_surfaces(dActor_c* player)
{
    dBgCh_Actr* clsn = (dBgCh_Actr*)this;
    dActor_c* owner;

    if (!is_actor_id(player, BG_ACTOR_ID_PLAYER))
        return 0;

    if (d_bg_ch_actr_is_on_ceiling(clsn)) {
        dBgPi hit(*(const dBgPi*)d_bg_ch_actr_get_under_result(clsn));
        if (hit.get_clsn_id() != -1) {
            owner = dActor_c::find_with_id(hit.get_clsn_id());
            if (owner != 0 && is_actor_id(owner, BG_ACTOR_ID_KI_HASIRA)) {
                FxVec3 hurt_from;
                {
                    FxVec3* from = &player->m_pos;
                    hurt_from.x = from->x;
                    hurt_from.y = from->y;
                    hurt_from.z = from->z;
                }
                ((daPly_c*)player)->hurt(hurt_from, 3, FX32_CONST(12), 1, 0, 1);
                return 1;
            }
        }
    }

    if (clsn->is_on_wall()) {
        dBgPi* wall_hit = clsn->get_wall_result();
        if (wall_hit->get_clsn_id() != -1) {
            owner = dActor_c::find_with_id(wall_hit->get_clsn_id());
            if (owner != 0 && is_actor_id(owner, BG_ACTOR_ID_SLIDE_BOX)) {
                FxVec3 hurt_from2;
                {
                    FxVec3* from = &owner->m_pos;
                    hurt_from2.x = from->x;
                    hurt_from2.y = from->y;
                    hurt_from2.z = from->z;
                }
                if (((daPly_c*)player)->hurt(hurt_from2, 1, FX32_CONST(12), 1, 0, 1) != 0)
                    Audio::play_bank0(NCS_SE_PT_ENEMY_HIT, owner->m_cam_space_pos);
                return 1;
            }
        }
    }
    return 0;
}

dBgActor_c::dBgActor_c()
{ }

int dBgActor_c::is_clsn_in_range_on_screen(fx32 radius, fx32 y_offset)
{
    int off_screen = (m_flags & ACTOR_FLAG_OFF_SCREEN) != 0;
    if (off_screen) {
        if (m_mesh_collider.is_enabled())
            m_mesh_collider.disable();
        return 0;
    }
    if (radius == 0) {
        if (!m_mesh_collider.is_enabled())
            m_mesh_collider.enable_for(this);
    } else {
        FxVec3 center;
        center.x = m_pos.x;
        center.y = m_pos.y;
        center.z = m_pos.z;
        if (y_offset == 0)
            center.y += m_clip_offset_y;
        else
            center.y += y_offset;
        daPly_c* player = closest_player();
        int dist = vec3_dist(&center, &player->m_pos);
        if (dist > radius) {
            if (m_mesh_collider.is_enabled())
                m_mesh_collider.disable();
            return 0;
        }
        if (!m_mesh_collider.is_enabled())
            m_mesh_collider.enable_for(this);
    }
    return 1;
}

int dBgActor_c::is_clsn_in_range(fx32 radius, fx32 y_offset)
{
    FxVec3 center;
    center.x = m_pos.x;
    center.y = m_pos.y;
    center.z = m_pos.z;
    if (radius == 0)
        radius = m_clip_radius << 3;
    if (y_offset == 0)
        center.y += m_clip_offset_y;
    else
        center.y += y_offset;
    daPly_c* player = closest_player();
    int dist = vec3_dist(&center, &player->m_pos);
    if (dist > radius) {
        if (m_mesh_collider.is_enabled())
            m_mesh_collider.disable();
        return 0;
    }
    if (!m_mesh_collider.is_enabled())
        m_mesh_collider.enable_for(this);
    return 1;
}

void dBgActor_c::update_model_pos_and_rot_y()
{
    matrix4_x3_from_rotation_y(&m_model.mat4x3, m_angle.y);
    m_model.mat4x3.t.x = m_pos.x >> 3;
    m_model.mat4x3.t.y = m_pos.y >> 3;
    m_model.mat4x3.t.z = m_pos.z >> 3;
}

void dBgActor_c::update_clsn_pos_and_rot()
{
    m_clsn_mat = m_model.mat4x3;
    m_clsn_mat.t.x = m_pos.x;
    m_clsn_mat.t.y = m_pos.y;
    m_clsn_mat.t.z = m_pos.z;
    m_mesh_collider.transform(m_clsn_mat, m_angle.y);
}

int dBgActor_c::update_kill_by_mega_char(s16 ang_step_x, s16 ang_step_y, s16 ang_step_z, fx32 pivot_y)
{
    FxVec3 probe;
    FxVec3 ray_end;
    FxVec3 sum;

    if (m_mega_knockback == 0)
        return 0;

    probe.x = 0;
    probe.y = 0;
    probe.z = FX32_CONST(200);
    ray_end.x = 0;
    ray_end.y = 0;
    ray_end.z = 0;
    matrix4_x3_from_rotation_y(&g_scratch_mtx, m_prev_angle.y);
    MTX_MultVec43(&probe, &g_scratch_mtx, &ray_end);
    vec3_add(&sum, &m_pos, &ray_end);
    ray_end = sum;

    dBgCh_Lin ray;
    ray.set_obj_and_line(m_pos, ray_end, this);
    if (ray.detect_clsn())
        m_prev_angle.y += DEG(180);
    m_angle.x += ang_step_x;
    m_angle.y += ang_step_y;
    m_angle.z += ang_step_z;
    update_pos(0);
    if (dec_if_above0_byte(&m_mega_knockback_timer) == 0)
        kill();
    update_model_matrix_about_pivot(pivot_y);
    return 1;
}

void dBgActor_c::update_model_matrix_about_pivot(int pivot_y)
{
    FxVec3 model_pos;
    vec3_asr(&model_pos, &m_pos, MODEL_POS_SHIFT);
    matrix4_x3_from_translation(&g_scratch_mtx, model_pos.x, model_pos.y, model_pos.z);
    matrix4_x3_apply_in_place_to_translation(&g_scratch_mtx, 0, pivot_y >> 3, 0);
    matrix4_x3_apply_in_place_to_rotation_zxy_ext(&g_scratch_mtx, m_angle.x, m_angle.y, m_angle.z);
    matrix4_x3_apply_in_place_to_translation(&g_scratch_mtx, 0, -pivot_y >> 3, 0);
    m_model.mat4x3 = g_scratch_mtx;
}

void dBgActor_c::kill()
{
    FxVec3 pos;
    FxVec3 dust_pos;
    fx32 x = m_pos.x;
    fx32 y = m_pos.y + FX32_CONST(100);
    fx32 z = m_pos.z;
    pos.x = x;
    pos.y = y;
    pos.z = z;
    ParticleFx::EffectSystem::new_simple(PTCL_BG_ACTOR_BREAK, pos.x, pos.y, pos.z);
    dust_pos.x = pos.x;
    dust_pos.y = pos.y;
    dust_pos.z = pos.z;
    poof_dust_at(dust_pos);
    Audio::play_bank3(NCS_SE_SCT_BLOCK_BURST, m_cam_space_pos);
    mark_for_destruction();
}

void dBgActor_c::kill_by_mega_char(daPly_c& player)
{
    FxVec3 v;
    v.x = m_pos.x;
    v.y = m_pos.y;
    v.z = m_pos.z;
    earthquake(v, FX32_CONST(1500));
    m_mega_knockback = 1;
    m_vert_accel = -FX32_CONST(2);
    m_terminal_velocity = -FX32_CONST(60);
    m_horz_speed = FX32_CONST(20);
    m_speed.y = FX32_CONST(30);
    m_prev_angle.y = vec3_horz_angle(&player.m_pos, &m_pos);
    m_mega_knockback_timer = BG_MEGA_KNOCKBACK_FRAMES;
    if (m_mesh_collider.is_enabled())
        m_mesh_collider.disable();
}
