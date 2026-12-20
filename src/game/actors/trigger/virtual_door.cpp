#include "game/actors/trigger/virtual_door.h"
#include "game/player/player_actor.h"
#include "game/actor/spawn_params.h"
#include "engine/math/calc.h"

extern "C" {
void change_area(int);
}

extern u8 g_local_player_id;
extern daPly_c* g_players[];
extern FxVec3 g_zero_vector3;

daChRoom_c* da_ch_room_c_class_init()
{
    return new daChRoom_c();
}

extern "C" SpawnInfo<daChRoom_c> g_profile_ch_room
        = { da_ch_room_c_class_init, 0x015c, 0x015c, 0, 0, 0, 0, 0 };

int daChRoom_c::init_resources()
{
    m_scale.x = (((create_param & 15) + 1) * FX32_CONST(100)) >> 1;
    m_scale.y = (((create_param >> 4 & 15) + 1) * FX32_CONST(100));
    m_angle.y = -m_angle.y;
    return 1;
}

int daChRoom_c::behavior()
{
    dActor_c* player;
    FxVec3 delta;
    FxVec3 local;
    int dist_x;

    player = g_players[g_local_player_id];
    vec3_sub(&delta, &player->m_pos, &m_pos);
    vec3_rotate_y_and_translate(&local, &g_zero_vector3, m_angle.y, &delta);

    dist_x = local.x;
    if (dist_x < 0)
        dist_x = -dist_x;
    if (dist_x < m_scale.x) {
        if (local.y > -FX32_CONST(150)) {
            if (local.y < m_scale.y) {
                int z = local.z;
                int dist_z = (z < 0) ? -z : z;
                if (dist_z > FX32_CONST(100) && dist_z < FX32_CONST(400)) {
                    s8 area = (z < 0) ? m_angle.x : m_angle.z;
                    player->m_area_id = area;
                    change_area(area);
                }
            }
        }
    }
    return 1;
}

int daChRoom_c::render()
{
    return 1;
}

void daChRoom_c::on_pending_destroy()
{ }

int daChRoom_c::cleanup_resources()
{
    return 1;
}
