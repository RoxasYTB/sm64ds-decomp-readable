#include "game/actors/object/clock_painting_hand.h"
#include "game/actor/spawn_params.h"
#include "engine/file/shared_file_ref.h"
#include "engine/math/matrix_stack.h"

u8 IsAreaShowing(int areaId);

extern s8 gNextSublevel;
extern u8 gLevelEntryBand;
extern ModelFile gC2HariShortModelFile;
enum daObjClock_c_AssetId {
    ASSET_C2_HARI_LONG_BMD = 0x05b1,
    ASSET_C2_HARI_SHORT_BMD = 0x05b2
};

extern ModelFile gC2HariLongModelFile;

extern const s16 sClockHandSpeeds[2] = {0xfe80, 0xffe0};

extern SharedFilePtr *const sClockHandModelFiles[2] = {
    &gC2HariLongModelFile,
    &gC2HariShortModelFile,
};

enum { ACTOR_CLOCK_SHORT = 0x124, ACTOR_CLOCK_LONG = 0x125 };

enum {
    CLOCK_SETTING_SLOW = 0,
    CLOCK_SETTING_FAST = 1,
    CLOCK_SETTING_RANDOM = 2,
    CLOCK_SETTING_STOPPED = 3
};

daObjClock_c *daObjClock_c_classInit_CLOCK_LONG() {
    return new daObjClock_c();
}

daObjClock_c *daObjClock_c_classInit_CLOCK_SHORT() {
    return new daObjClock_c();
}

extern "C" SpawnInfo<daObjClock_c> g_profile_CLOCK_LONG = {
    daObjClock_c_classInit_CLOCK_LONG,
    ACTOR_CLOCK_LONG,
    0x00a3,
    0x00000006,
    0x00064000,
    0x000fa000,
    0x00c80000,
    0x00640000,
};

extern "C" SpawnInfo<daObjClock_c> g_profile_CLOCK_SHORT = {
    daObjClock_c_classInit_CLOCK_SHORT,
    ACTOR_CLOCK_SHORT,
    0x00a2,
    0x00000006,
    0x00064000,
    0x000fa000,
    0x00c80000,
    0x00640000,
};

int daObjClock_c::InitResources() {
    int isLongHand = actorID == ACTOR_CLOCK_LONG;
    if (isLongHand)
        mHandIndex = 0;
    else
        mHandIndex = 1;
    mModel.SetFile(dExtSimpleModel_c::LoadFile(*sClockHandModelFiles[mHandIndex]), 1, -1);
    UpdateModelTransform();
    return 1;
}

int daObjClock_c::Behavior() {
    if (gNextSublevel <= 0) {
        mAngle.z += sClockHandSpeeds[mHandIndex];
    } else if (IsAreaShowing(mAreaId) && mHandIndex == 0) {
        u16 angle = -mAngle.z;
        if (angle < DEG(45))
            gLevelEntryBand = CLOCK_SETTING_STOPPED;
        else if (angle < DEG(135) && angle >= DEG(45))
            gLevelEntryBand = CLOCK_SETTING_SLOW;
        else if (angle < DEG(225) && angle >= DEG(135))
            gLevelEntryBand = CLOCK_SETTING_RANDOM;
        else if (angle < DEG(315) && angle >= DEG(225))
            gLevelEntryBand = CLOCK_SETTING_FAST;
        else if (angle >= DEG(315))
            gLevelEntryBand = CLOCK_SETTING_STOPPED;
    }
    UpdateModelTransform();
    return 1;
}

int daObjClock_c::Render() {
    mModel.Render(0);
    return 1;
}

int daObjClock_c::CleanupResources() {
    sClockHandModelFiles[mHandIndex]->Release();
    return 1;
}

void daObjClock_c::UpdateModelTransform() {
    Matrix4x3_FromRotationZXYExt(&mModel.mat4x3, mAngle.x, mAngle.y, mAngle.z);
    mModel.mat4x3.t.x = mPos.x >> 3;
    mModel.mat4x3.t.y = mPos.y >> 3;
    mModel.mat4x3.t.z = mPos.z >> 3;
}

ModelFile gC2HariLongModelFile(ASSET_C2_HARI_LONG_BMD);
ModelFile gC2HariShortModelFile(ASSET_C2_HARI_SHORT_BMD);

extern "C" {
u32 sClockBssTail[1];
}
