#ifndef DAOBJDORIFU_C_H
#define DAOBJDORIFU_C_H

#include "base_types.h"

#include "game/actor/terrain_actor.h"
#include "engine/model/model_simple.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_mesh_moving.h"

struct DaObjDorifuResources {
    SharedFilePtr *model_file;
    SharedFilePtr *clsn_file;
    CLPSBlock *clps;
};

struct daObjDorifu_c : dBgActor_c {
    dExtSimpleModel_c m_plank_models[5];
    dBgW_KcMbg m_plank_clsn[5];
    Matrix4x3 m_platform_mat;
    u8  m_active_plank;
    u8  m_step_timer;
    u8  m_state;
    u8  m_event_bit;

    virtual ~daObjDorifu_c() {}

    virtual s32 init_resources() = 0;
    virtual s32 cleanup_resources() = 0;

    s32 Behavior();

    s32 Render();

    s32 init_resources(DaObjDorifuResources *resources);
    s32 cleanup_resources(DaObjDorifuResources *resources);
};

typedef char DaObjDorifuCSizeMustBe0xdcc[sizeof(daObjDorifu_c) == 0xdcc ? 1 : -1];
typedef char DaObjDorifuResourceSizeMustBe0xc[
    sizeof(DaObjDorifuResources) == 0xc ? 1 : -1];

#endif
