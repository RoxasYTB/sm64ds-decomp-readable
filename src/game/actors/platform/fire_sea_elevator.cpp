enum DAObjKm2AgaruAssetId {
    ASSET_KM2_AGARU_BMD = 0x065b,
    ASSET_KM2_AGARU_KCL = 0x065c
};

#include "game/actors/platform/fire_sea_elevator.h"
#include "engine/file/shared_file_ref.h"

#define OBJ_KM2_AGARU_CLSN_SCALE 0x199

#define STATE_WAIT_RIDER 0
#define STATE_RISE 1
#define STATE_LOWER 2

struct KCLFile;

extern CollisionFileRef g_km2_agaru_collision_file;
extern ModelFileRef g_km2_agaru_model_file;
extern CLPSBlock s_obj_km2_agaru_clps;

enum {
    kPlayerActorID = 0xbf,
    WAIT_FRAMES = 20,
    RIDE_SPEED = 0xa000,
    RIDE_HEIGHT = 0x5dc000,
};

daObjKm2_Agaru_c* da_obj_km2_agaru_c_class_init()
{
    return new daObjKm2_Agaru_c();
}

void daObjKm2_Agaru_c::on_stood_upon(dBgW* collider, dActor_c* self, dActor_c* other)
{
    static_cast<daObjKm2_Agaru_c*>(self)->on_stood_on(other);
}

void daObjKm2_Agaru_c::on_stood_on(dActor_c* other)
{
    int isPlayer = other->actor_id_value == kPlayerActorID;
    if (isPlayer)
        m_stood_on = true;
}

s32 daObjKm2_Agaru_c::init_resources()
{
    m_model.set_file(dExtSimpleModel_c::load_file(g_km2_agaru_model_file), 1, -1);
    update_model_pos_and_rot_y();
    update_clsn_pos_and_rot();

    KCLFile* kcl = dBgW_Kc::load_file(g_km2_agaru_collision_file);
    m_mesh_collider.set_file(kcl, m_clsn_mat, OBJ_KM2_AGARU_CLSN_SCALE, m_angle.y, s_obj_km2_agaru_clps);
    m_mesh_collider.set_before_clsn_callback(&dBgW::update_pos_with_transform);
    m_mesh_collider.set_stood_on_callback(&on_stood_upon);

    m_wait_timer = 0;
    m_state = STATE_WAIT_RIDER;
    m_rest_y = m_pos.y;
    return 1;
}

s32 daObjKm2_Agaru_c::behavior()
{
    switch (m_state) {
        case STATE_WAIT_RIDER:
            if (m_stood_on)
                m_state++;
            break;
        case STATE_RISE:
            if (m_wait_timer >= WAIT_FRAMES) {
                m_pos.y += RIDE_SPEED;
                int top = m_rest_y + RIDE_HEIGHT;
                if (m_pos.y >= top) {
                    m_pos.y = top;
                    m_state++;
                    m_wait_timer = 0;
                }
            } else {
                m_wait_timer++;
            }
            break;
        case STATE_LOWER:
            if (m_wait_timer >= WAIT_FRAMES) {
                m_pos.y -= RIDE_SPEED;
                int bottom = m_rest_y;
                if (m_pos.y <= bottom) {
                    m_pos.y = bottom;
                    m_state = STATE_WAIT_RIDER;
                    m_wait_timer = 0;
                }
            } else {
                m_wait_timer++;
            }
            break;
    }
    update_model_pos_and_rot_y();
    if (is_clsn_in_range(FX32_CONST(500), 0))
        update_clsn_pos_and_rot();
    m_stood_on = false;
    return 1;
}

s32 daObjKm2_Agaru_c::render()
{
    m_model.render(0);
    return 1;
}

s32 daObjKm2_Agaru_c::cleanup_resources()
{
    m_mesh_collider.disable();
    g_km2_agaru_model_file.release();
    g_km2_agaru_collision_file.release();
    return 1;
}

ModelFileRef g_km2_agaru_model_file(ASSET_KM2_AGARU_BMD);
CollisionFileRef g_km2_agaru_collision_file(ASSET_KM2_AGARU_KCL);
