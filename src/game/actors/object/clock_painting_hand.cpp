#include "game/actors/object/clock_painting_hand.h"
#include "game/actor/spawn_params.h"
#include "engine/file/shared_file_ref.h"
#include "engine/math/matrix_stack.h"

u8 is_area_showing(int areaId);

extern s8 g_next_sublevel;
extern u8 g_level_entry_band;
extern ModelFileRef g_c2_hari_short_model_file;
enum DaObjClockCAssetId {
    ASSET_C2_HARI_LONG_BMD = 0x05b1,
    ASSET_C2_HARI_SHORT_BMD = 0x05b2
};

extern ModelFileRef g_c2_hari_long_model_file;

extern const s16 s_clock_hand_speeds[2] = { 0xfe80, 0xffe0 };

extern SharedFileRef* const s_clock_hand_model_files[2] = {
    &g_c2_hari_long_model_file,
    &g_c2_hari_short_model_file,
};

enum {
    ACTOR_CLOCK_SHORT = 0x124,
    ACTOR_CLOCK_LONG = 0x125
};

enum {
    CLOCK_SETTING_SLOW = 0,
    CLOCK_SETTING_FAST = 1,
    CLOCK_SETTING_RANDOM = 2,
    CLOCK_SETTING_STOPPED = 3
};

daObjClock_c* da_obj_clock_c_class_init_clock_long()
{
    return new daObjClock_c();
}

daObjClock_c* da_obj_clock_c_class_init_clock_short()
{
    return new daObjClock_c();
}

extern "C" SpawnInfo<daObjClock_c> g_profile_clock_long = {
    da_obj_clock_c_class_init_clock_long,
    ACTOR_CLOCK_LONG,
    0x00a3,
    0x00000006,
    0x00064000,
    0x000fa000,
    0x00c80000,
    0x00640000,
};

extern "C" SpawnInfo<daObjClock_c> g_profile_clock_short = {
    da_obj_clock_c_class_init_clock_short,
    ACTOR_CLOCK_SHORT,
    0x00a2,
    0x00000006,
    0x00064000,
    0x000fa000,
    0x00c80000,
    0x00640000,
};

int daObjClock_c::init_resources()
{
    int is_long_hand = actor_id_value == ACTOR_CLOCK_LONG;
    if (is_long_hand)
        m_hand_index = 0;
    else
        m_hand_index = 1;
    m_model.set_file(dExtSimpleModel_c::load_file(*s_clock_hand_model_files[m_hand_index]), 1, -1);
    update_model_transform();
    return 1;
}

int daObjClock_c::behavior()
{
    if (g_next_sublevel <= 0) {
        m_angle.z += s_clock_hand_speeds[m_hand_index];
    } else if (is_area_showing(m_area_id) && m_hand_index == 0) {
        u16 angle = -m_angle.z;
        if (angle < DEG(45))
            g_level_entry_band = CLOCK_SETTING_STOPPED;
        else if (angle < DEG(135) && angle >= DEG(45))
            g_level_entry_band = CLOCK_SETTING_SLOW;
        else if (angle < DEG(225) && angle >= DEG(135))
            g_level_entry_band = CLOCK_SETTING_RANDOM;
        else if (angle < DEG(315) && angle >= DEG(225))
            g_level_entry_band = CLOCK_SETTING_FAST;
        else if (angle >= DEG(315))
            g_level_entry_band = CLOCK_SETTING_STOPPED;
    }
    update_model_transform();
    return 1;
}

int daObjClock_c::render()
{
    m_model.render(0);
    return 1;
}

int daObjClock_c::cleanup_resources()
{
    s_clock_hand_model_files[m_hand_index]->release();
    return 1;
}

void daObjClock_c::update_model_transform()
{
    matrix4_x3_from_rotation_zxy_ext(&m_model.mat4x3, m_angle.x, m_angle.y, m_angle.z);
    m_model.mat4x3.t.x = m_pos.x >> 3;
    m_model.mat4x3.t.y = m_pos.y >> 3;
    m_model.mat4x3.t.z = m_pos.z >> 3;
}

ModelFileRef g_c2_hari_long_model_file(ASSET_C2_HARI_LONG_BMD);
ModelFileRef g_c2_hari_short_model_file(ASSET_C2_HARI_SHORT_BMD);

extern "C" {
u32 s_clock_bss_tail[1];
}
