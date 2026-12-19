#ifndef DAOBJSEESAW_C_H
#define DAOBJSEESAW_C_H

#include "base_types.h"
#include "engine/collision/terrain_mesh_moving.h"

#include "game/actor/terrain_actor.h"

struct daObjSeesaw_c : dBgActor_c {
    u8 m_variant;
    u8 pad_31f[0x1];
    s32 m_tilt_sound;
    s16 m_angle_x_speed;
    u8 m_pounded_this_frame;

    virtual int init_resources();
    virtual int cleanup_resources();
    virtual int Behavior();
    virtual int Render();
    virtual ~daObjSeesaw_c();
    virtual void on_ground_pounded(dActor_c &other);

    int get_actor_weight(dActor_c *);
    int spring_angle(short *, short *, int, short, short, short);
    void update_model_matrix();
    void on_stood_on(dActor_c *);
    static void StoodOnCallback(void *, daObjSeesaw_c *, dActor_c *);
};

typedef char DaObjSeesawCSizeMustBe0x328[sizeof(daObjSeesaw_c) == 0x328 ? 1 : -1];

#endif
