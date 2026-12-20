enum DAObjKumoAssetId {
    ASSET_OBJ_KUMO_BMD = 0x0475
};

#include "game/actors/object/cloud.h"
#include "engine/file/shared_file_ref.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"

#define OBJ_KUMO_MODEL_ARG_B 2
#define OBJ_KUMO_POLY_ID_BASE 2
#define OBJ_KUMO_POLY_ID_MASK 0xff
enum DAObjKumoActorId {
    ACTOR_OBJ_KUMO = 314,
};

extern ModelFileRef g_ov039_obj_kumo_model_file;
extern int s_kumo_load_count;

daObjKumo_c* da_obj_kumo_c_class_init(void)
{
    return new daObjKumo_c();
}

int daObjKumo_c::init_resources()
{
    BMDFile* f = dExtSimpleModel_c::load_file(g_ov039_obj_kumo_model_file);
    m_model.set_file(f, 1, OBJ_KUMO_MODEL_ARG_B);
    update_model_matrix();
    s_kumo_load_count++;
    return 1;
}

int daObjKumo_c::behavior()
{
    int dist_to_camera = vec3_dist(&m_cam_space_pos, &m_pos);
    int rank = 1;
    int poly_id = OBJ_KUMO_POLY_ID_BASE;
    dActor_c* actor = find_with_actor_id(ACTOR_OBJ_KUMO, 0);
    while (actor) {
        if (actor != this) {
            int other_dist = vec3_dist(&m_cam_space_pos, &actor->m_pos);
            if (dist_to_camera > other_dist)
                rank++;
        }
        actor = find_with_actor_id(ACTOR_OBJ_KUMO, actor);
    }
    poly_id += rank;
    m_model.set_polygon_id(poly_id & OBJ_KUMO_POLY_ID_MASK);
    return 1;
}

int daObjKumo_c::render()
{
    m_model.render(0);
    return 1;
}

int daObjKumo_c::cleanup_resources()
{
    g_ov039_obj_kumo_model_file.release();
    return 1;
}

void daObjKumo_c::update_model_matrix()
{
    matrix4_x3_from_rotation_y(&m_model.mat4x3, m_angle.y);
    m_model.mat4x3.t.x = m_pos.x >> 3;
    m_model.mat4x3.t.y = m_pos.y >> 3;
    m_model.mat4x3.t.z = m_pos.z >> 3;
}

int s_kumo_load_count;
ModelFileRef g_ov039_obj_kumo_model_file(ASSET_OBJ_KUMO_BMD);

int s_kumo_bss_tail[2];
