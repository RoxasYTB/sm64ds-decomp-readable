#ifndef DSCMGSINGLE3DBASE_C_H
#define DSCMGSINGLE3DBASE_C_H
#include "minigame/minigame_scene_base.h"

#include "minigame/minigame_camera.h"
#include "engine/particle/particle_effects.h"

namespace Particle {
void RenderAll();
}

struct dScMgSingle3DBase_c : dScMgBase_c {
    virtual ~dScMgSingle3DBase_c() {}

    virtual void AfterInitResources(u32 vfSuccess);
    virtual void AfterCleanupResources(u32 vfSuccess);
    virtual int  BeforeBehavior();
    virtual int  BeforeRender();
    virtual int  GetDisplayMode();
    virtual void InitEngines();

    MgCamera mCamera;
    dPa_c mParticle;
};

typedef char dScMgSingle3DBase_c_size_must_be_0x4f38[sizeof(dScMgSingle3DBase_c) == 0x4f38 ? 1 : -1];

#endif
