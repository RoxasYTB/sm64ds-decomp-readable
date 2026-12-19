enum DaObjC1PeachCAssetId {
    ASSET_C1_PEACH_BMD = 0x05ae
};

#include "game/actor/spawn_params.h"
#include "game/actors/object/peach_painting.h"
#include "engine/file/shared_file_ref.h"
#include "nitro/fx/fx_types.h"
#include "engine/math/matrix_stack.h"
#include "nitro/fx/fx_coprocessor.h"

#define OBJ_C1_PEACH_OPACITY_FULL 0xff

extern "C" {
extern ModelFileRef g_c1_peach_model_file;
}

daObjC1Peach_c* da_obj_c1_peach_c_class_init()
{
    return new daObjC1Peach_c();
}

int daObjC1Peach_c::init_resources()
{
    m_model.set_file(dExtSimpleModel_c::load_file(g_c1_peach_model_file), 1, -1);
    m_opacity = OBJ_C1_PEACH_OPACITY_FULL;
    update_model_transform();
    return 1;
}

int daObjC1Peach_c::behavior()
{
    int distance = dist_to_c_player();
    if (distance >= FX32_CONST(3600)) {
        m_opacity = OBJ_C1_PEACH_OPACITY_FULL;
    } else if (distance <= FX32_CONST(3060)) {
        m_opacity = 0;
    } else {
        int fraction = FX_Div(distance - FX32_CONST(3060), FX32_CONST(540));
        int opacity = FX_MUL(fraction, OBJ_C1_PEACH_OPACITY_FULL);
        m_opacity = (u8)(opacity >> 3);
    }

    m_model.apply_opacity(m_opacity, 1);
    return 1;
}

int daObjC1Peach_c::render()
{
    if (m_opacity == 0)
        return 1;

    m_model.render(0);
    return 1;
}

int daObjC1Peach_c::cleanup_resources()
{
    g_c1_peach_model_file.release();
    return 1;
}

void daObjC1Peach_c::update_model_transform()
{
    matrix4_x3_from_rotation_y(&m_model.mat4x3, m_angle.y);
    m_model.mat4x3.t.x = m_pos.x >> 3;
    m_model.mat4x3.t.y = m_pos.y >> 3;
    m_model.mat4x3.t.z = m_pos.z >> 3;
}

ModelFileRef g_c1_peach_model_file(ASSET_C1_PEACH_BMD);

extern "C" SpawnInfo<daObjC1Peach_c> g_profile_c1_peach = {
    da_obj_c1_peach_c_class_init, 38, 325, 0x00000000, 0x00000000, 0x00001000, 0x00000000, 0x00000000
};

extern "C" {
u32 s_c1_peach_bss_tail[2];
}

#pragma explicit_zero_data on
extern "C" u32 s_c1_peach_zero_data[7] = { 0, 0, 0, 0, 0, 0, 0 };
#pragma explicit_zero_data off
