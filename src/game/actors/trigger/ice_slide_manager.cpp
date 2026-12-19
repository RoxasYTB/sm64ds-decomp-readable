#include "game/actors/trigger/ice_slide_manager.h"
#include "audio/sound_player.h"
#include "engine/math/calc.h"
#include "audio/sound_ids.h"

#define SLD_MNG_INIT_RESOURCES_KILL_TIMER_FRAMES 120

struct SldMngVec3 : Vector3 {
    SldMngVec3(fx32 a, fx32 b, fx32 c) {
        x = a;
        y = b;
        z = c;
    }
    ~SldMngVec3();
};

SldMngVec3 sSldMngPos(-0x12a0000, 0x700000, -0x200000);

daSldMng_c *daSldMng_c_classInit() {
    return new daSldMng_c();
}

int daSldMng_c::InitResources() {
    mPos.x = sSldMngPos.x;
    mPos.y = sSldMngPos.y;
    mPos.z = sSldMngPos.z;
    mKillTimer = SLD_MNG_INIT_RESOURCES_KILL_TIMER_FRAMES;
    return 1;
}

int daSldMng_c::Behavior() {
    switch (mState) {
    case 0:
        if (DistToCPlayer() < FX32_CONST(384)) {
            Sound::PlaySub(NCS_BGM_NAZO, SOUND_VOLUME_DUCKED, SOUND_VOLUME_MAX, FX32_CONST(21.4), false);
            ++mState;
        }
        break;
    case 1:
        if (DecIfAbove0_Short(&mKillTimer) == 0) {
            Sound::PlaySub(NCS_BGM_NAZO, SOUND_VOLUME_MAX, 0, FX32_CONST(21.4), false);
            KillAndTrackInDeathTable();
        }
        break;
    }
    return 1;
}
