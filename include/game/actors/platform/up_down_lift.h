#ifndef DAUDLIFT_C_H
#define DAUDLIFT_C_H
#include "base_types.h"
#include "game/actor/terrain_actor.h"

struct daUdlift_c : dBgActor_c {
    u8 pad_31e[0x2];
    daPly_c* m_rider;
    daPly_c* m_closest_player;
    s32 m_variant;
    s32 m_state;
    s32 m_player_pos_y;
    s32 m_top_y;
    s32 m_bottom_y;
    s32 m_middle_y;
    u32 m_sound_handle;
    u16 m_state_timer;
    u8 m_is_at_bottom;
    u8 m_is_armed;
    u8 m_is_ridden;
    u8 m_mode;

    virtual ~daUdlift_c()
    { }
    virtual int init_resources();
    virtual int cleanup_resources();
    virtual int behavior();
    virtual int render();

    void state_wait();
    void state_move_up();
    void state_move_down();
    void state_stop();
    void state_stop_at_bottom();

    static void on_mesh_clsn_touch(void*, daUdlift_c*, daPly_c*);
    void latch_rider(daPly_c*);
};

typedef char DaUdliftCSizeMustBe0x34c[sizeof(struct daUdlift_c) == 0x34c ? 1 : -1];

#endif
