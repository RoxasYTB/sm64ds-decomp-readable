#ifndef DAOBJHATENASWITCH_C_H
#define DAOBJHATENASWITCH_C_H

#include "engine/model/model_animated.h"
#include "game/actor/terrain_actor.h"
#include "engine/collision/terrain_mesh_moving.h"

struct daPly_c;

struct daObjHatenaSwitch_c : dBgActor_c {
    dBgW_KcMbg *m_active_mesh_collider;
    dBgW_KcMbg m_static_mesh_collider;
    dBgW_KcMbg m_moving_mesh_collider;
    dExtAnmModel_c m_anm_model;
    u8 m_press_timer;
    u8 pad_719[0x1];
    u8 m_pressed_this_frame;
    u8 m_talking;
    u16 m_sound_delay;
    daPly_c *m_talking_player;

    virtual ~daObjHatenaSwitch_c() {}

    virtual s32 init_resources();
    virtual s32 cleanup_resources();
    virtual s32 Behavior();
    virtual s32 Render();
    virtual void on_ground_pounded(dActor_c &other);

private:

    s32 update_clsn_state();
    void update_clsn_transform();
    void update_model_transform();
    void handle_clsn(dActor_c &other);
    static void after_clsn_callback(
        dBgW *collider, dActor_c *owner, dActor_c *other);
};

typedef char DaObjHatenaSwitchCSizeMustBe0x724[
    sizeof(daObjHatenaSwitch_c) == 0x724 ? 1 : -1];

#endif
