#ifndef DSCMGSINGLE3DBASE_C_H
#define DSCMGSINGLE3DBASE_C_H
#include "minigame/minigame_scene_base.h"

#include "minigame/minigame_camera.h"
#include "engine/particle/particle_effects.h"

namespace ParticleFx {
void render_all();
}

struct dScMgSingle3DBase_c : dScMgBase_c {
    virtual ~dScMgSingle3DBase_c()
    { }

    virtual void after_init_resources(u32 vf_success);
    virtual void after_cleanup_resources(u32 vf_success);
    virtual int before_behavior();
    virtual int before_render();
    virtual int get_display_mode();
    virtual void init_engines();

    MinigameCamera m_camera;
    dPa_c m_particle;
};

typedef char DScMgSingle3DBaseCSizeMustBe0x4f38[sizeof(dScMgSingle3DBase_c) == 0x4f38 ? 1 : -1];

#endif
