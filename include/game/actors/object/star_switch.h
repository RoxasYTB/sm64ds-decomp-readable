#ifndef DAOBJSWITCH_C_H
#define DAOBJSWITCH_C_H

#include "base_types.h"
#include "engine/collision/terrain_mesh_moving.h"

#include "game/actor/terrain_actor.h"

struct daObjSwitch_c : dBgActor_c {
    struct ResourceSet {
        SharedFileRef* model;
        SharedFileRef* collision;
        CLPSBlock* clps;
    };

    typedef void (daObjSwitch_c::*MachineState)();
    struct StateStep {
        MachineState m_init_slot;
        MachineState exec;
    };

    u8 pad_31e[0x2];
    FxVec3 m_draw_scale;
    s32 m_displacement_y;
    s32 m_tick_sound_handle;
    s32 m_music_volume;
    u16 m_timer;
    u16 m_time_limit;
    s32 m_switch_type;
    s32 m_state;
    u32 m_target_actor_id;
    struct dActor_c* m_target_actor;
    u8 m_resource_idx;
    u8 m_music_fade_done;
    u8 m_event_bit;
    u8 m_press_timer;
    u8 m_player_nearby;
    u8 mStarID;
    u8 pad_352[0x1];
    s8 m_home_area_id;

    virtual ~daObjSwitch_c()
    { }

    int behavior();
    int cleanup_resources();
    int init_resources();
    int render();
    void on_ground_pounded(dActor_c& other);

    static void on_stood_upon(dBgW*, dActor_c*, dActor_c*);
    void on_stood_on(dActor_c*);

    int find_target_star();
    void update_clsn_matrix();
    void scale_over_time(int mask, fx32 frames, fx32 base, fx32 target);
    void state_expired_main();
    void state_unpressed_main();
    void state_ticking_main();
    void state_ticking_init();
    void state_pressed_main();
    void state_idle_main();
    void state_idle_init();
    void reset_timers();
    void set_state(int next_state);
    void call_state_behavior();
};

typedef char StarSwitchSizeMustBe0x354[sizeof(daObjSwitch_c) == 0x354 ? 1 : -1];

#endif
