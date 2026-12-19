#include "game/actors/trigger/ice_slide_manager.h"
#include "audio/sound_player.h"
#include "engine/math/calc.h"
#include "audio/sound_ids.h"

#define SLD_MNG_INIT_RESOURCES_KILL_TIMER_FRAMES 120

struct SldMngVec3 : Vector3 {
    SldMngVec3(fx32 a, fx32 b, fx32 c)
    {
        x = a;
        y = b;
        z = c;
    }
    ~SldMngVec3();
};

SldMngVec3 s_sld_mng_pos(-0x12a0000, 0x700000, -0x200000);

daSldMng_c* da_sld_mng_c_class_init()
{
    return new daSldMng_c();
}

int daSldMng_c::init_resources()
{
    m_pos.x = s_sld_mng_pos.x;
    m_pos.y = s_sld_mng_pos.y;
    m_pos.z = s_sld_mng_pos.z;
    m_kill_timer = SLD_MNG_INIT_RESOURCES_KILL_TIMER_FRAMES;
    return 1;
}

int daSldMng_c::Behavior()
{
    switch (m_state) {
        case 0:
            if (dist_to_c_player() < FX32_CONST(384)) {
                Sound::play_sub(NCS_BGM_NAZO, SOUND_VOLUME_DUCKED, SOUND_VOLUME_MAX, FX32_CONST(21.4), false);
                ++m_state;
            }
            break;
        case 1:
            if (dec_if_above0_short(&m_kill_timer) == 0) {
                Sound::play_sub(NCS_BGM_NAZO, SOUND_VOLUME_MAX, 0, FX32_CONST(21.4), false);
                kill_and_track_in_death_table();
            }
            break;
    }
    return 1;
}
