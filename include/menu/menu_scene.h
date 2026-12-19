#ifndef DSCDSMT_C_H
#define DSCDSMT_C_H
#include "game/scene/scene_base.h"
#include "engine/display/fader_none.h"
#include "engine/render/graphics_callback.h"

struct dScDSMT_c : dScene_c {
    class graphCallback_c : public dGraph_c::callback_c {
    public:
        virtual int GraphCallback0();
        virtual int GraphCallback2();
    };

    graphCallback_c mGraphCallback;
    dFdDummy_c fader;  

    virtual ~dScDSMT_c() {}

    virtual s32  InitResources();
    virtual s32  CleanupResources();
    virtual s32  Behavior();
    virtual s32  Render();
    virtual void OnPendingDestroy();
};

typedef char dScDSMT_c_size_must_be_0x64[sizeof(dScDSMT_c) == 0x64 ? 1 : -1];
typedef char graphCallback_c_size_must_be_0x4[sizeof(dScDSMT_c::graphCallback_c) == 0x4 ? 1 : -1];

#endif
