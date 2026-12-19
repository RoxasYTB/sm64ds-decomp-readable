#include "game/actors/trigger/camera_tag.h"
#include "game/actor/spawn_params.h"

daCamTag_c *daCamTag_c_classInit() {
    return new daCamTag_c();
}

extern "C" SpawnInfo<daCamTag_c> g_profile_CAMERA_TAG = {
    daCamTag_c_classInit,
    0x014d,
    0x0001,
    0,
    0,
    0,
    0,
    0,
};

int daCamTag_c::InitResources() {
    return 1;
}

int daCamTag_c::Behavior() {
    return 1;
}

int daCamTag_c::Render() {
    return 1;
}

void daCamTag_c::OnPendingDestroy() {}

int daCamTag_c::CleanupResources() {
    return 1;
}
