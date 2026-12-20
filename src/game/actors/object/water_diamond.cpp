enum DAObjWcObj03AssetId {
    ASSET_WC_OBJ03_BMD = 0x06d0
};

#include "game/actors/object/water_diamond.h"
#include "game/actors/object/wet_dry_water.h"
#include "engine/file/shared_file_ref.h"
#include "audio/sound_player.h"
#include "engine/math/matrix_stack.h"
#include "game/actor/spawn_params.h"
#include "audio/sound_ids.h"

enum DAObjWcObj03ActorId {
    ACTOR_WC_MIZU = 101,
    ACTOR_PLAYER = 191,
};

extern ModelFileRef g_wc_obj03_model_file;

static inline int is_player_actor(dActor_c* actor)
{
    return actor->actor_id_value == ACTOR_PLAYER;
}

daObjWc_Obj03_c* da_obj_wc_obj03_c_class_init()
{
    return new daObjWc_Obj03_c();
}

int daObjWc_Obj03_c::init_resources()
{
    m_model.set_file(dExtSimpleModel_c::load_file(g_wc_obj03_model_file), 1, -1);
    m_cylinder.init(this, FX32_CONST(50), FX32_CONST(100), DCC_CHAR_MOVEMENT | DCC_PLAYER_INTERACT, 0);
    m_water_id = 0;
    m_water_param = create_param & 1;
    m_active = 0;
    m_angle.y = 0;
    return 1;
}

int daObjWc_Obj03_c::behavior()
{
    set_water_id();
    if (m_water_id == 0)
        return 1;
    check_clsn_with_player();
    if (m_active != 0) {
        m_angle.y += DEG(5.625);
        daObjWc_Mizu_c* water = (daObjWc_Mizu_c*)dActor_c::find_with_id(m_water_id);
        if (water != 0) {
            if (m_pos.y == water->m_pos.y) {
                if (m_angle.y == 0)
                    m_active = 0;
            }
            if (m_pos.y != water->m_target_pos_y) {
                m_active = 0;
                m_angle.y = 0;
            }
        }
    }
    update_model_transform();
    m_cylinder.clear();
    m_cylinder.refresh_frame();
    return 1;
}

int daObjWc_Obj03_c::render()
{
    m_model.render(0);
    return 1;
}

int daObjWc_Obj03_c::cleanup_resources()
{
    g_wc_obj03_model_file.release();
    return 1;
}

void daObjWc_Obj03_c::update_model_transform()
{
    matrix4_x3_from_rotation_y(&m_model.mat4x3, m_angle.y);
    m_model.mat4x3.t.x = m_pos.x >> 3;
    m_model.mat4x3.t.y = m_pos.y >> 3;
    m_model.mat4x3.t.z = m_pos.z >> 3;
}

void daObjWc_Obj03_c::set_water_id()
{
    dActor_c* water;
    if (m_water_id != 0)
        return;
    water = 0;
    for (;;) {
        water = dActor_c::find_with_actor_id(ACTOR_WC_MIZU, water);
        if (water == 0)
            break;
        if (m_water_param == ((daObjWc_Mizu_c*)water)->m_use_spawn_pos_y) {
            m_water_id = water->unique_id;
            break;
        }
    }
    if (m_water_id != 0)
        return;
    mark_for_destruction();
}

void daObjWc_Obj03_c::check_clsn_with_player()
{
    if (m_active != 0)
        return;
    u32 id = m_cylinder.other_owner;
    if (id == 0)
        return;
    dActor_c* actor = dActor_c::find_with_id(id);
    if (actor == 0)
        return;
    if (!is_player_actor(actor))
        return;
    daObjWc_Mizu_c* water = (daObjWc_Mizu_c*)dActor_c::find_with_id(m_water_id);
    int target_pos_y = water->m_target_pos_y;
    if (target_pos_y != water->m_pos.y)
        return;
    if (target_pos_y == m_pos.y)
        return;
    m_active = 1;
    water->m_target_pos_y = m_pos.y;
    Audio::play_bank3(NCS_SE_SCT_WATERLEVEL_SWITCH, m_cam_space_pos);
}

ModelFileRef g_wc_obj03_model_file(ASSET_WC_OBJ03_BMD);

extern "C" SpawnInfo<daObjWc_Obj03_c> g_profile_wc_obj03 = {
    da_obj_wc_obj03_c_class_init, 97, 273, 0x00000002, 0x00000000, 0x00040000, 0x01000000, 0x00000000
};
