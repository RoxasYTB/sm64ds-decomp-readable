#ifndef DAOBJCTMECHA04_C_H
#define DAOBJCTMECHA04_C_H
#include "base_types.h"

#ifdef __cplusplus
#include "game/actor/terrain_actor.h"
#include "engine/model/model_shadow.h"
#include "engine/model/model_texture_srt.h"

struct daObjCtMecha04_c : dBgActor_c {
    dExtAnmTexSRT_c m_texture_transformer;
    dExtShadowModel_c m_shadow_model;

    Matrix4x3 m_shadow_mat;
    s32 m_belt_speed;
    s32 m_target_belt_speed;
    s32 m_ground_y;
    s32 m_sound_handle;
    u16 m_direction_timer;
    u8  m_variant;

    int Behavior();
    int cleanup_resources();
    int init_resources();
    int Render();

    void update_shadow();

    void move_actor_on_belt(dActor_c &actor);

    static void after_clsn_callback(dBgW *collider, dActor_c *owner,
                                  dActor_c *other);

    virtual ~daObjCtMecha04_c() {}
};

typedef char DaObjCtMecha04CSizeMustBe0x3a0[
    sizeof(daObjCtMecha04_c) == 0x3a0 ? 1 : -1];

#endif

#endif
