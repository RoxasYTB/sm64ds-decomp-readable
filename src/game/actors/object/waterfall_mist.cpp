#include "game/actors/object/waterfall_mist.h"
#include "game/actor/spawn_params.h"
#include "engine/particle/particle_engine.h"

extern s8 gCurrentSublevel;

enum {
    kCourse16 = 0x16,
    kCourse21 = 0x21,
    kWaterfallMistDefault = 0x24,
    kWaterfallMistCourse16 = 0x71,
    kWaterfallMistCourse21 = 0xeb
};

daObjWaterfall_c *daObjWaterfall_c_classInit() {
    return new daObjWaterfall_c();
}

extern "C" SpawnInfo<daObjWaterfall_c> g_profile_WATERFALL = {
    daObjWaterfall_c_classInit,
    0x00c5,
    0x0015,
    0x00800003,
    0x00060000,
    0x00300000,
    0x02000000,
    0};

s32 daObjWaterfall_c::InitResources() {
    mParticleID = kWaterfallMistDefault;
    switch (gCurrentSublevel) {
    case kCourse16:
        mParticleID = kWaterfallMistCourse16;
        break;
    case kCourse21:
        mParticleID = kWaterfallMistCourse21;
        break;
    }
    return 1;
}

s32 daObjWaterfall_c::Behavior() {
    mParticleHandle =
        Particle::System::New(mParticleHandle, mParticleID, mPos.x, mPos.y, mPos.z, 0, 0);
    return 1;
}
