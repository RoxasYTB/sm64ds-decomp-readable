#ifndef DAOBJFL_AMILIFT_C_H
#define DAOBJFL_AMILIFT_C_H

#include "base_types.h"
#include "game/actor/terrain_actor.h"
#include "engine/path/path_cursor.h"

struct daObjFl_Amilift_c : dBgActor_c {
    s32 m_sink_offset;
    s32 m_bob_offset;
    s16 m_bob_phase;
    u8 pad_32a[2];
    Vector3 m_home;
    u16 m_state_frames;
    u8 m_rider_on;
    u8 m_state;
    u8 m_auto_run;
    u8 pad_33d[3];
    s32 m_node_count;
    s32 m_node_index;
    Vector3 m_from;
    Vector3 m_to;
    PathPtr m_path_ptr;

    virtual ~daObjFl_Amilift_c();

    virtual s32 init_resources();
    virtual s32 cleanup_resources();
    virtual s32 Behavior();
    virtual s32 Render();

    void face_toward(Vector3 *, Vector3 *);
    int move_along_path();
    void state_backward();
    int state_forward();
    void state_wait();
    void on_stood_on(dActor_c *);
    static void StoodOnCallback(dBgW *, daObjFl_Amilift_c *, dActor_c *);

    enum {
        STATE_WAIT = 0,
        STATE_FORWARD = 1,
        STATE_BACKWARD = 2
    };
};

typedef char DaObjFlAmiliftCSizeMustBe0x368[sizeof(daObjFl_Amilift_c) == 0x368 ? 1 : -1];

#endif
