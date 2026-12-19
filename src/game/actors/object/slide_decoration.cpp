enum DAObjHsBillboardAssetId {
    ASSET_HS_B_STAR_BMD = 0x061c,
    ASSET_HS_MOON_BMD = 0x061d,
    ASSET_HS_STAR_BMD = 0x061e,
    ASSET_HS_Y_STAR_BMD = 0x0621
};

#include "game/actors/object/slide_decoration.h"
#include "engine/file/shared_file_ref.h"
#include "engine/model/model_file.h"
#include "engine/math/matrix_stack.h"

enum DAObjHsBillboardActorId {
    ACTOR_HS_MOON = 302,
    ACTOR_HS_STAR = 303,
    ACTOR_HS_Y_STAR = 304,
    ACTOR_HS_B_STAR = 305,
};

#define HS_BILLBOARD_MOON 0
#define HS_BILLBOARD_STAR 1
#define HS_BILLBOARD_Y_STAR 2
#define HS_BILLBOARD_B_STAR 3

extern SharedFileRef* const s_hs_billboard_model_files[4];

daObjHsBillboard_c* da_obj_hs_billboard_c_class_init_hs_moon()
{
    return new daObjHsBillboard_c();
}

daObjHsBillboard_c* da_obj_hs_billboard_c_class_init_hs_star()
{
    return new daObjHsBillboard_c();
}

daObjHsBillboard_c* da_obj_hs_billboard_c_class_init_hs_y_star()
{
    return new daObjHsBillboard_c();
}

daObjHsBillboard_c* da_obj_hs_billboard_c_class_init_hs_b_star()
{
    return new daObjHsBillboard_c();
}

int daObjHsBillboard_c::init_resources()
{
    switch (actor_id_value) {
        case ACTOR_HS_MOON:
            m_variant = HS_BILLBOARD_MOON;
            break;
        case ACTOR_HS_STAR:
            m_variant = HS_BILLBOARD_STAR;
            break;
        case ACTOR_HS_Y_STAR:
            m_variant = HS_BILLBOARD_Y_STAR;
            break;
        case ACTOR_HS_B_STAR:
            m_variant = HS_BILLBOARD_B_STAR;
            break;
    }

    BMDFile* file = dExtSimpleModel_c::load_file(*s_hs_billboard_model_files[m_variant]);
    m_model.set_file(file, 1, -1);
    update_model_transform();
    return 1;
}

int daObjHsBillboard_c::render()
{
    m_model.render(0);
    return 1;
}

int daObjHsBillboard_c::cleanup_resources()
{
    s_hs_billboard_model_files[m_variant]->release();
    return 1;
}

void daObjHsBillboard_c::update_model_transform()
{
    matrix4_x3_from_rotation_y(&m_model.mat4x3, m_angle.y);
    m_model.mat4x3.t.x = m_pos.x >> 3;
    m_model.mat4x3.t.y = m_pos.y >> 3;
    m_model.mat4x3.t.z = m_pos.z >> 3;
}

ModelFileRef g_hs_moon_model_file(ASSET_HS_MOON_BMD);
ModelFileRef g_hs_star_model_file(ASSET_HS_STAR_BMD);
ModelFileRef g_hs_y_star_model_file(ASSET_HS_Y_STAR_BMD);
ModelFileRef g_hs_b_star_model_file(ASSET_HS_B_STAR_BMD);

extern SharedFileRef* const s_hs_billboard_model_files[4] = {
    &g_hs_moon_model_file,
    &g_hs_star_model_file,
    &g_hs_y_star_model_file,
    &g_hs_b_star_model_file,
};
