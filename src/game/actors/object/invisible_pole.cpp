#include "game/actors/object/invisible_pole.h"
#include "game/actor/spawn_params.h"

#define BAR_PARAM_MASK 0xff

enum {
    HEIGHT_PARAM_BIAS = 10,
    HEIGHT_MUL = 10,
    MIN_HEIGHT = 0x1000,
    CLIP_PAD = 0x640000,
    CYLINDER_RADIUS = 0x35555,
    PARAM_HURT_BIT = 0x100,
    CLSN_FLAGS = 0x0080000c,
    CLSN_HURT_BIT = 0x02000000,
    CLSN_FLAGS_HURT = CLSN_FLAGS | CLSN_HURT_BIT
};

daBar_c *da_bar_c_class_init() {
    return new daBar_c();
}

extern "C" SpawnInfo<daBar_c> g_profile_bar = {
    da_bar_c_class_init,
    0x011f,
    0x0099,
    0x00000003,
    0,
    0,
    0,
    0,
};

s32 daBar_c::init_resources() {
    s32 height = (((param1 & BAR_PARAM_MASK) - HEIGHT_PARAM_BIAS) * HEIGHT_MUL) << 12;
    if (height <= 0)
        height = MIN_HEIGHT;
    s32 half_height = height >> 1;

    set_ranges(half_height, half_height, half_height + CLIP_PAD, 0);
    m_clsn.Init(this, CYLINDER_RADIUS, height,
               (param1 & PARAM_HURT_BIT) ? CLSN_FLAGS_HURT : CLSN_FLAGS, 0);
    return 1;
}

s32 daBar_c::Behavior() {
    m_clsn.clear();
    m_clsn.Update();
    return 1;
}

s32 daBar_c::Render() {
    return 1;
}

void daBar_c::on_pending_destroy() {}

s32 daBar_c::cleanup_resources() {
    return 1;
}
