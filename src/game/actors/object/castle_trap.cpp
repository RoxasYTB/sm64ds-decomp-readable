enum DAObjC1TrapAssetId {
    ASSET_C1_TRAP_BMD = 0x05af,
    ASSET_C1_TRAP_KCL = 0x05b0
};

#include "game/actors/object/castle_trap.h"
#include "game/actor/spawn_params.h"
#include "game/player/player_actor.h"
#include "engine/file/shared_file_ref.h"
#include "audio/sound_player.h"
#include "nitro/fx/fx_types.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "nitro/fx/fx_trigonometry.h"
#include "audio/sound_ids.h"

#define C1_TRAP_KIND_PARAM_MASK 0xff
#define C1_TRAP_KIND_SPAWNER 0xff
#define C1_TRAP_KIND_FLIPPED 1
#define C1_TRAP_DOOR_OFFSET 349
#define C1_TRAP_HINGE_RADIUS 5
#define C1_TRAP_OPEN_SPEED_START DEG(5.625)
#define C1_TRAP_OPEN_DECEL DEG(1.40625)
#define C1_TRAP_OPEN_LIMIT 0x3d00
#define C1_TRAP_HELD_OPEN_ANGLE DEG(84.375)

enum DAObjC1TrapActorId {
    ACTOR_C1_TRAP = 36,
    ACTOR_PLAYER = 191,
};

typedef void (daObjC1_Trap_c::*trap_state)();

struct TrapStateRec {
    trap_state m_state0;
    trap_state state1_value;
    trap_state state2_value;
    trap_state state3_value;
    trap_state state4_value;
};

extern CLPSBlock s_obj_c1_trap_clps;
extern ModelFileRef g_c1_trap_model_file;
extern CollisionFileRef g_c1_trap_collision_file;
extern TrapStateRec s_c1_trap_states;

enum DaObjC1TrapCState {
    C1_TRAP_STATE_CLOSED = 0,
    C1_TRAP_STATE_OPENING = 1,
    C1_TRAP_STATE_OPEN = 2,
    C1_TRAP_STATE_CLOSING = 3,
    C1_TRAP_STATE_HELD_OPEN = 4,
};

daObjC1_Trap_c* da_obj_c1_trap_c_class_init()
{
    return new daObjC1_Trap_c();
}

extern "C" SpawnInfo<daObjC1_Trap_c> g_profile_c1_trap
        = { da_obj_c1_trap_c_class_init, 0x0024, 0x0143, 0, 0, 0x001f4000, 0, 0 };

void daObjC1_Trap_c::on_stood_upon(dBgW* collider, dActor_c* owner, dActor_c* other)
{
    static_cast<daObjC1_Trap_c*>(owner)->on_collision(*other);
}

void daObjC1_Trap_c::on_collision(dActor_c& other)
{
    daObjC1_Trap_c* spawner;
    u32 spawner_id;
    FxVec3 other_pos;
    FxVec3 spawner_pos;
    const FxVec3* other_position;
    const FxVec3* spawner_position;
    s16 angle;
    s16 relative_angle;
    s32 distance;
    s16 projection;
    s32 projected_distance;
    s32 isPlayer;

    if (m_state != C1_TRAP_STATE_CLOSED)
        return;
    if (m_angle.z < -DEG(67.5))
        return;
    spawner_id = m_spawner_id;
    if (spawner_id == 0)
        return;
    spawner = (daObjC1_Trap_c*)dActor_c::find_with_id(spawner_id);
    if (!spawner)
        return;
    isPlayer = (other.actor_id_value == ACTOR_PLAYER);
    if (!isPlayer)
        return;

    other_position = &other.m_pos;
    spawner_position = &spawner->m_pos;
    other_pos.x = other_position->x;
    other_pos.y = other_position->y;
    other_pos.z = other_position->z;
    spawner_pos.x = spawner_position->x;
    spawner_pos.y = spawner_position->y;
    spawner_pos.z = spawner_position->z;
    angle = vec3_horz_angle(&spawner_pos, &other_pos);
    relative_angle = (angle + spawner->m_angle.y);
    distance = vec3_horz_dist(&spawner_pos, &other_pos);
    projection = FX_SinIdx((u16)relative_angle >> 4);
    projected_distance = FX_MUL(distance, projection);
    if (projected_distance < FX32_CONST(270))
        spawner->m_trap_active = 1;
}

int daObjC1_Trap_c::init_resources()
{
    m_trap_active = 0;
    m_spawner_id = 0;

    if ((create_param & C1_TRAP_KIND_PARAM_MASK) == C1_TRAP_KIND_SPAWNER) {
        FxVec3 position;
        int sinAngle;
        int cosAngle;
        int x;
        int y;
        int z;
        daObjC1_Trap_c* spawned;

        m_is_spawner = 1;
        m_player_dist = 0;

        cosAngle = FX_CosIdx((u16)m_angle.y >> 4);
        sinAngle = FX_SinIdx((u16)m_angle.y >> 4);
        z = m_pos.z + sinAngle * C1_TRAP_DOOR_OFFSET;
        x = m_pos.x - cosAngle * C1_TRAP_DOOR_OFFSET;
        y = m_pos.y;
        position.x = x;
        position.y = y;
        position.z = z;
        spawned = (daObjC1_Trap_c*)dActor_c::spawn(ACTOR_C1_TRAP, 0, position, &m_angle, m_area_id, -1);
        spawned->m_spawner_id = unique_id;

        sinAngle = FX_SinIdx((u16)m_angle.y >> 4);
        cosAngle = FX_CosIdx((u16)m_angle.y >> 4);
        z = m_pos.z - sinAngle * C1_TRAP_DOOR_OFFSET;
        x = cosAngle * C1_TRAP_DOOR_OFFSET + m_pos.x;
        y = m_pos.y;
        position.x = x;
        position.y = y;
        position.z = z;
        spawned = (daObjC1_Trap_c*)dActor_c::spawn(ACTOR_C1_TRAP, 1, position, &m_angle, m_area_id, -1);
        spawned->m_spawner_id = unique_id;
        return 1;
    }

    m_is_spawner = 0;
    m_door_model.set_file(dExtSimpleModel_c::load_file(g_c1_trap_model_file), 1, -1);
    update_model_transform();
    update_collision_transform();
    m_mesh_collider.set_file(
            dBgW_Kc::load_file(g_c1_trap_collision_file),
            m_door_mat,
            FX32_CONST(1.0),
            m_angle.y,
            s_obj_c1_trap_clps
    );
    m_mesh_collider.set_stood_on_callback(daObjC1_Trap_c::on_stood_upon);
    m_mesh_collider.enable_for(this);
    m_open_speed = 0;
    m_state = C1_TRAP_STATE_CLOSED;

    if ((create_param & C1_TRAP_KIND_PARAM_MASK) == C1_TRAP_KIND_FLIPPED) {
        m_angle.y += DEG(180);
    }
    return 1;
}

int daObjC1_Trap_c::behavior()
{
    if (m_is_spawner) {
        m_player_dist = dist_to_c_player();
        return 1;
    }

    trap_state* states = &s_c1_trap_states.m_state0;
    (this->*states[m_state])();
    update_model_transform();
    update_collision_transform();
    return 1;
}

int daObjC1_Trap_c::render()
{
    if (!m_is_spawner)
        m_door_model.render(0);
    return 1;
}

int daObjC1_Trap_c::cleanup_resources()
{
    if (m_mesh_collider.is_enabled())
        m_mesh_collider.disable();
    if ((create_param & C1_TRAP_KIND_PARAM_MASK) != C1_TRAP_KIND_SPAWNER) {
        g_c1_trap_model_file.release();
        g_c1_trap_collision_file.release();
    }
    return 1;
}

void daObjC1_Trap_c::update_model_transform()
{
    int sinZ = FX_SinIdx((u16)m_angle.z >> 4);
    int cosY = FX_CosIdx((u16)m_angle.y >> 4);
    int sinY = FX_SinIdx((u16)m_angle.y >> 4);
    int radius = sinZ * C1_TRAP_HINGE_RADIUS;
    int offset_x = FX_MUL(radius, cosY);
    int offset_z = FX_MUL(radius, sinY);
    int x = (m_pos.x - offset_x) >> 3;
    int y = m_pos.y >> 3;
    int z = (m_pos.z + offset_z) >> 3;

    matrix4_x3_from_translation(&g_scratch_mtx, x, y, z);
    matrix4_x3_apply_in_place_to_rotation_y(&g_scratch_mtx, m_angle.y);
    matrix4_x3_apply_in_place_to_rotation_z(&g_scratch_mtx, m_angle.z);
    m_door_model.mat4x3 = g_scratch_mtx;
}

void daObjC1_Trap_c::update_collision_transform()
{
    matrix4_x3_from_translation(&g_scratch_mtx, m_pos.x, m_pos.y, m_pos.z);
    matrix4_x3_apply_in_place_to_rotation_y(&g_scratch_mtx, m_angle.y);
    matrix4_x3_apply_in_place_to_rotation_z(&g_scratch_mtx, m_angle.z);
    m_door_mat = g_scratch_mtx;
    m_mesh_collider.transform(m_door_mat, m_angle.y);
}

daObjC1_Trap_c* daObjC1_Trap_c::get_spawner()
{
    if (m_spawner_id == 0) {
        mark_for_destruction();
        return 0;
    }

    daObjC1_Trap_c* spawner = (daObjC1_Trap_c*)dActor_c::find_with_id(m_spawner_id);
    if (!spawner)
        mark_for_destruction();
    return spawner;
}

void daObjC1_Trap_c::state_closed()
{
    daPly_c* player = closest_player();
    if (!player)
        return;
    if (player->is_entering_level()) {
        m_state = C1_TRAP_STATE_HELD_OPEN;
        return;
    }

    m_open_speed = C1_TRAP_OPEN_SPEED_START;
    daObjC1_Trap_c* spawner = get_spawner();
    if (!spawner || !spawner->m_trap_active)
        return;
    m_state = C1_TRAP_STATE_OPENING;
    Audio::play_bank3(NCS_SE_SCT_OTOSHIANA, m_cam_space_pos);
}

void daObjC1_Trap_c::state_opening()
{
    daObjC1_Trap_c* spawner = get_spawner();
    if (!spawner)
        return;

    spawner->m_trap_active = 0;
    m_open_speed -= C1_TRAP_OPEN_DECEL;
    m_angle.z += m_open_speed;
    if (m_angle.z < -C1_TRAP_OPEN_LIMIT) {
        m_angle.z = -C1_TRAP_OPEN_LIMIT;
        m_state = C1_TRAP_STATE_OPEN;
    }
}

void daObjC1_Trap_c::state_open()
{
    daObjC1_Trap_c* spawner = get_spawner();
    if (spawner && !spawner->m_trap_active)
        m_state = C1_TRAP_STATE_CLOSING;
}

void daObjC1_Trap_c::state_closing()
{
    m_angle.z += DEG(5.625);
    if (m_angle.z > 0) {
        m_angle.z = 0;
        m_state = C1_TRAP_STATE_CLOSED;
    }
}

void daObjC1_Trap_c::state_held_open()
{
    m_angle.z = -C1_TRAP_HELD_OPEN_ANGLE;
}

ModelFileRef g_c1_trap_model_file(ASSET_C1_TRAP_BMD);
CollisionFileRef g_c1_trap_collision_file(ASSET_C1_TRAP_KCL);
TrapStateRec s_c1_trap_states = {
    &daObjC1_Trap_c::state_closed,  &daObjC1_Trap_c::state_opening,   &daObjC1_Trap_c::state_open,
    &daObjC1_Trap_c::state_closing, &daObjC1_Trap_c::state_held_open,
};
