#include "game/actors/object/waterfall_mist.h"
#include "game/actor/spawn_params.h"
#include "engine/particle/particle_engine.h"

extern s8 g_current_sublevel;

enum {
    COURSE16 = 0x16,
    COURSE21 = 0x21,
    WATERFALL_MIST_DEFAULT = 0x24,
    WATERFALL_MIST_COURSE16 = 0x71,
    WATERFALL_MIST_COURSE21 = 0xeb
};

daObjWaterfall_c* da_obj_waterfall_c_class_init()
{
    return new daObjWaterfall_c();
}

extern "C" SpawnInfo<daObjWaterfall_c> g_profile_waterfall = {
    da_obj_waterfall_c_class_init, 0x00c5, 0x0015, 0x00800003, 0x00060000, 0x00300000, 0x02000000, 0
};

s32 daObjWaterfall_c::init_resources()
{
    mParticleID = WATERFALL_MIST_DEFAULT;
    switch (g_current_sublevel) {
        case COURSE16:
            mParticleID = WATERFALL_MIST_COURSE16;
            break;
        case COURSE21:
            mParticleID = WATERFALL_MIST_COURSE21;
            break;
    }
    return 1;
}

s32 daObjWaterfall_c::behavior()
{
    m_particle_handle
            = ParticleFx::EffectSystem::New(m_particle_handle, mParticleID, m_pos.x, m_pos.y, m_pos.z, 0, 0);
    return 1;
}
