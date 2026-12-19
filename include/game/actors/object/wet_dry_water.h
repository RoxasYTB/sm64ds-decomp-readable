#ifndef DAOBJWC_MIZU_C_H
#define DAOBJWC_MIZU_C_H

#include "base_types.h"
#include "engine/collision/terrain_mesh_moving.h"

#ifdef __cplusplus

#include "game/actor/terrain_actor.h"
#include "engine/model/model_texture_srt.h"

struct daObjWc_Mizu_c : dBgActor_c {
    u8 pad_31e[0x2];
    dExtAnmTexSRT_c m_texture_transformer;
    s32 m_target_pos_y;
    u8 m_use_spawn_pos_y;
    u8 pad_339[0x3];
    s32 m_sound_id;
    s8 m_true_area_id;
    u8 pad_341;

    s16 m_phase_angle;
    s32 m_water_height;

    virtual ~daObjWc_Mizu_c()
    { }

    virtual int init_resources();
    virtual int cleanup_resources();
    virtual int Behavior();
    virtual int Render();

    void update_clsn_transform();
    void update_model_transform();
};

typedef char DaObjWcMizuCSizeMustBe0x348[sizeof(daObjWc_Mizu_c) == 0x348 ? 1 : -1];

#endif

#endif
