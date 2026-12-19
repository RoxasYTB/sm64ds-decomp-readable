#ifndef DAOBJFALLBLOCK_C_H
#define DAOBJFALLBLOCK_C_H

#include "base_types.h"

#include "game/actor/terrain_actor.h"

struct dBgW;
struct ResourceDescriptor;

struct daObjFallBlock_c : dBgActor_c {
    Vector3 m_rest_pos;
    s32 m_kill_y;
    s32 m_linked_star_id;
    s16 m_shake_x;
    s16 m_tilt_vel_z;
    s16 m_bob_phase;
    u16 m_state_timer;
    u8 m_state;
    u8 pad_33d[0x1];
    u8 m_shake_requested;
    u8 m_respawn_delay;
    u8 m_ready;

    u8 m_group_linked;
    u8 m_suppressed;
    u8 pad_343[0x1];
    daObjFallBlock_c *m_prev_in_group;
    daObjFallBlock_c *m_next_in_group;

    virtual ~daObjFallBlock_c() {}

    virtual void kill();

    s32 Behavior();
    s32 Render();
    virtual void on_hit_by_mega_char(daPly_c &player);

    virtual s32 init_resources() = 0;
    virtual s32 cleanup_resources() = 0;

    s32 init_resources_from(ResourceDescriptor *);
    s32 cleanup_resources_from(ResourceDescriptor *);

    void link_group();
    void poll_linked_star();
    void find_linked_star();
    void reset_motion();
    void apply_model_xyz();
    void request_shake(dActor_c *);
    static void StoodOnCallback(dBgW *, dActor_c *, dActor_c *);
};

typedef char DaObjFallBlockCSizeMustBe0x34c[sizeof(daObjFallBlock_c) == 0x34c ? 1 : -1];

#endif
