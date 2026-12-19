#include "game/actors/trigger/camera_tag.h"
#include "game/actor/spawn_params.h"

daCamTag_c *da_cam_tag_c_class_init() {
    return new daCamTag_c();
}

extern "C" SpawnInfo<daCamTag_c> g_profile_camera_tag = {
    da_cam_tag_c_class_init,
    0x014d,
    0x0001,
    0,
    0,
    0,
    0,
    0,
};

int daCamTag_c::init_resources() {
    return 1;
}

int daCamTag_c::Behavior() {
    return 1;
}

int daCamTag_c::Render() {
    return 1;
}

void daCamTag_c::on_pending_destroy() {}

int daCamTag_c::cleanup_resources() {
    return 1;
}
