enum DAObjWlPoleliftAssetId { ASSET_WL_POLE_LIFT_BMD = 0x06db };

#include "game/actor/spawn_params.h"
#include "game/game_common.h"
#include "game/actors/platform/dock_pole.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_query_ground.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/calc.h"
#include "engine/save/save_section.h"
#include "nitro/fx/fx_coprocessor.h"

#define OBJ_WL_POLELIFT_PARAM_PATH_ID_MASK 0xff

#define OBJ_WL_POLELIFT_SHADOW_ALPHA 15
#define OBJ_WL_POLELIFT_SAVE_FLAGS 0x204
#define OBJ_WL_POLELIFT_NODE_REACHED_DIST FX32_CONST(10)
#define OBJ_WL_POLELIFT_END_PAUSE_FRAMES 60

#define MFLAG_OFF_SCREEN 0x8

extern "C" {
extern ModelFile g_wl_pole_lift_model_file;
}

extern "C" int s_wl_polelift_collider_offset[3] = {0, 0x28000, 0};

daObjWlPolelift_c *da_obj_wl_polelift_c_class_init() {
    return new daObjWlPolelift_c();
}

s32 daObjWlPolelift_c::init_resources() {
    model.set_file(dExtSimpleModel_c::load_file(g_wl_pole_lift_model_file), 1, -1);
    if ((g_save_block.file.flags1 & OBJ_WL_POLELIFT_SAVE_FLAGS) == 0)
        return 0;

    shadow.init_cuboid();
    path.from_id(param1 & OBJ_WL_POLELIFT_PARAM_PATH_ID_MASK);
    numNodes = path.NumNodes();
    move_speed = 1;

    Vector3 offset;
    offset.x = s_wl_polelift_collider_offset[0];
    offset.y = s_wl_polelift_collider_offset[1];
    offset.z = s_wl_polelift_collider_offset[2];
    clsn.Init(this, offset, FX32_CONST(80), FX32_CONST(300), DCC_CHAR_PROJECTILE | DCC_CHAR_BODY | DCC_PLAYER_INTERACT, 0);
    update_model_transform();
    return 1;
}

s32 daObjWlPolelift_c::Behavior() {
    Vector3 node;
    Vector3 prev_node;
    Vector3 delta;
    Vector3 ray_pos;
    Vector3 step;
    Vector3 clsn_offset;
    int moved;
    int prev_node_idx;
    int speed;
    int current;
    int length;
    int scale;
    int skip_collision;

    if (dec_if_above0_short(&bounce_timer) == 0) {
        speed = move_speed;
        current = cur_node_idx;
        prev_node_idx = current - speed;
        moved = 0;
        if (speed > 0) {
            if (prev_node_idx < 0)
                prev_node_idx = numNodes - 1;
        } else if (prev_node_idx >= numNodes) {
            prev_node_idx = moved;
        }

        path.get_node(node, current);
        path.get_node(prev_node, prev_node_idx);
        vec3_sub(&delta, &m_pos, &node);
        length = VEC_Mag(&delta);
        if (length == 0 || length <= OBJ_WL_POLELIFT_NODE_REACHED_DIST) {
            m_pos.x = node.x;
            moved = 1;
            m_pos.y = node.y;
            m_pos.z = node.z;
        } else {
            scale = FX_Div(FX32_CONST(10), length);
            vec3_mul_scalar(&step, &delta, scale);
            VEC_Subtract(&m_pos, &step, &m_pos);
        }

        if (moved) {
            cur_node_idx += move_speed;
            if (cur_node_idx < 0) {
                if (path.Loops()) {
                    cur_node_idx = numNodes - 1;
                } else {
                    bounce_timer = OBJ_WL_POLELIFT_END_PAUSE_FRAMES;
                    move_speed = 1;
                    cur_node_idx += move_speed << 1;
                }
            }
            if (cur_node_idx >= numNodes) {
                if (path.Loops()) {
                    cur_node_idx = 0;
                } else {
                    bounce_timer = OBJ_WL_POLELIFT_END_PAUSE_FRAMES;
                    move_speed = -1;
                    cur_node_idx += move_speed << 1;
                }
            }
        }
    }

    clsn.clear();
    skip_collision = (m_flags & MFLAG_OFF_SCREEN) != 0;
    if (!skip_collision) {
        ray_pos = m_pos;
        ray_pos.y -= FX32_CONST(20);

        dBgCh_Gnd ray;
        ray.set_obj_and_pos(ray_pos, 0);
        ground_y = ray_pos.y;
        if (ray.detect_clsn())
            ground_y = ray.clsn_y;

        clsn_offset.x = s_wl_polelift_collider_offset[0];
        clsn_offset.y = s_wl_polelift_collider_offset[1];
        clsn_offset.z = s_wl_polelift_collider_offset[2];
        clsn.set_pos_relative_to_actor(clsn_offset);
        clsn.Update();
        update_model_transform();
        update_shadow();
    }
    return 1;
}

s32 daObjWlPolelift_c::Render() {
    model.Render(0);
    return 1;
}

s32 daObjWlPolelift_c::cleanup_resources() {
    g_wl_pole_lift_model_file.Release();
    return 1;
}

void daObjWlPolelift_c::update_model_transform() {
    matrix4_x3_from_rotation_y(&model.mat4x3, m_angle.y);
    model.mat4x3.t.x = m_pos.x >> 3;
    model.mat4x3.t.y = m_pos.y >> 3;
    model.mat4x3.t.z = m_pos.z >> 3;
}

void daObjWlPolelift_c::update_shadow() {
    drop_shadow_mtx = model.mat4x3;
    drop_shadow_mtx.t.y = ground_y >> 3;
    drop_shadow_scale_xyz(shadow, drop_shadow_mtx, FX32_CONST(100), FX32_CONST(200), FX32_CONST(100), OBJ_WL_POLELIFT_SHADOW_ALPHA);
}

ModelFile g_wl_pole_lift_model_file(ASSET_WL_POLE_LIFT_BMD);

extern "C" SpawnInfo<daObjWlPolelift_c> g_profile_wl_polelift = {da_obj_wl_polelift_c_class_init,
                                                                 89,
                                                                 250,
                                                                 0x00000000,
                                                                 0x00000000,
                                                                 0x00400000,
                                                                 0x01000000,
                                                                 0x01000000};
