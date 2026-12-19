#ifndef DSCMB_C_H
#define DSCMB_C_H

#include "game/scene/scene_base.h"
#include "engine/display/fader_color.h"
#include "engine/render/graphics_callback.h"

struct dScMB_c : dScene_c {
    class graphCallback_c;
    dFdColor_c fader;
    s32 m_step;
    s32 m_timeout;

    virtual ~dScMB_c();

    virtual s32 init_resources();
    virtual s32 cleanup_resources();
    virtual s32 behavior();
    virtual s32 render();

    void update_fader();
};

class dScMB_c::graphCallback_c : public dGraph_c::callback_c {
public:
    void* m_owner;
    s32 m_spin_angle;

    u8 m_still_timer;
    u8 m_enabled;
    u8 m_advancing;
    u8 m_unused_flag;

    void init(void* owner);

    graphCallback_c()
        : m_owner(0)
    { }

    virtual int graph_callback0();
    virtual int graph_callback2();
    virtual int graph_callback3();
};

typedef char DScMBCSizeMustBe0x68[sizeof(dScMB_c) == 0x68 ? 1 : -1];

#endif
