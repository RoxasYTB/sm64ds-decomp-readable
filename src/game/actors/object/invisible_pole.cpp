#include "game/actors/object/invisible_pole.h"
#include "game/actor/spawn_params.h"

#define BAR_PARAM_MASK 0xff

enum {
    kHeightParamBias = 10,
    kHeightMul = 10,
    kMinHeight = 0x1000,
    kClipPad = 0x640000,
    kCylinderRadius = 0x35555,
    kParamHurtBit = 0x100,
    kClsnFlags = 0x0080000c,
    kClsnHurtBit = 0x02000000,
    kClsnFlagsHurt = kClsnFlags | kClsnHurtBit
};

daBar_c *daBar_c_classInit() {
    return new daBar_c();
}

extern "C" SpawnInfo<daBar_c> g_profile_BAR = {
    daBar_c_classInit,
    0x011f,
    0x0099,
    0x00000003,
    0,
    0,
    0,
    0,
};

s32 daBar_c::InitResources() {
    s32 height = (((param1 & BAR_PARAM_MASK) - kHeightParamBias) * kHeightMul) << 12;
    if (height <= 0)
        height = kMinHeight;
    s32 halfHeight = height >> 1;

    SetRanges(halfHeight, halfHeight, halfHeight + kClipPad, 0);
    mClsn.Init(this, kCylinderRadius, height,
               (param1 & kParamHurtBit) ? kClsnFlagsHurt : kClsnFlags, 0);
    return 1;
}

s32 daBar_c::Behavior() {
    mClsn.Clear();
    mClsn.Update();
    return 1;
}

s32 daBar_c::Render() {
    return 1;
}

void daBar_c::OnPendingDestroy() {}

s32 daBar_c::CleanupResources() {
    return 1;
}
