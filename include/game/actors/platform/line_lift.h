#ifndef DALINELIFT2_C_H
#define DALINELIFT2_C_H

#include "base_types.h"
#include "game/actor/terrain_actor.h"
#include "engine/path/path_cursor.h"

struct daLinelift2_c : dBgActor_c {
    s32 m_state;
    s32 m_node_count;
    s32 m_node_index;
    Vector3 m_base_pos;
    Vector3 m_target_pos;
    PathPtr m_path_ptr;
    s32 m_sink_offset_y;
    s16 m_base_angle_y;
    u8 m_variant;
    u8 pad_353;
    u16 m_state_timer;
    u8 m_is_pressed;
    u8 pad_357;

    virtual ~daLinelift2_c()
    { }

    virtual int init_resources();
    virtual int cleanup_resources();
    virtual int Behavior();
    virtual int Render();

    void state_wait();
    void state_forward();
    void state_return();

    int step_along_path();
    void set_velocity_toward(const Vector3* to, const Vector3* from);

    static void StoodOnCallback(dBgW* collider, dActor_c* lift, dActor_c* rider);
    void on_stood_on(dActor_c* rider);
};

typedef char DaLinelift2CSizeMustBe0x358[sizeof(daLinelift2_c) == 0x358 ? 1 : -1];

#endif
