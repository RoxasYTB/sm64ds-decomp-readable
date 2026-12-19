#ifndef DSCMB_C_H
#define DSCMB_C_H

#include "game/scene/scene_base.h"
#include "engine/display/fader_color.h"
#include "engine/render/graphics_callback.h"

struct dScMB_c : dScene_c {
    class graphCallback_c;
    dFdColor_c fader; 
    s32 mStep;
    s32 mTimeout;

    virtual ~dScMB_c();

    virtual s32 InitResources();
    virtual s32 CleanupResources();
    virtual s32 Behavior();
    virtual s32 Render();

    void UpdateFader();
};

class dScMB_c::graphCallback_c : public dGraph_c::callback_c {
public:
    void *mOwner;
    s32 mSpinAngle; 

    u8 mStillTimer; 
    u8 mEnabled;
    u8 mAdvancing;
    u8 mUnusedFlag; 

    void Init(void *owner);

    graphCallback_c() : mOwner(0) {}

    virtual int GraphCallback0();
    virtual int GraphCallback2();
    virtual int GraphCallback3();
};

typedef char dScMB_c_size_must_be_0x68[sizeof(dScMB_c) == 0x68 ? 1 : -1];

#endif
