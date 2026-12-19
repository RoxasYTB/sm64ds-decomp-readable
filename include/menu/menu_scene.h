#ifndef DSCDSMT_C_H
#define DSCDSMT_C_H
#include "game/scene/scene_base.h"
#include "engine/display/fader_none.h"
#include "engine/render/graphics_callback.h"

struct dScDSMT_c : dScene_c {
    class graphCallback_c : public dGraph_c::callback_c {
    public:
        virtual int graph_callback0();
        virtual int graph_callback2();
    };

    graphCallback_c m_graph_callback;
    dFdDummy_c fader;  

    virtual ~dScDSMT_c() {}

    virtual s32  init_resources();
    virtual s32  cleanup_resources();
    virtual s32  Behavior();
    virtual s32  Render();
    virtual void on_pending_destroy();
};

typedef char DScDSMTCSizeMustBe0x64[sizeof(dScDSMT_c) == 0x64 ? 1 : -1];
typedef char GraphCallbackCSizeMustBe0x4[sizeof(dScDSMT_c::graphCallback_c) == 0x4 ? 1 : -1];

#endif
