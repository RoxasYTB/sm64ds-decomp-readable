#ifndef DASTARGATE_C_H
#define DASTARGATE_C_H

#include "engine/model/model_common.h"
#include "game/actor/game_actor.h"

struct daPly_c;

struct DaStarGateInfo {
    s8 numStars;
    s8 save_flag;
    s16 not_enough_stars_msg_id;
    s16 not_mario_msg_id;
};

struct daStarGate_c : dActor_c {
    struct MachineState {
        typedef bool (daStarGate_c::*state_func)(daPly_c* player);

        state_func m_init_slot;
        state_func main;
    };

    dExtCommonModel_c m_model;
    MachineState* m_state;
    u8 m_close_door_timer;
    u8 pad_115[0x3];

    virtual ~daStarGate_c()
    { }

    virtual s32 init_resources();
    virtual s32 cleanup_resources();
    virtual s32 behavior();
    virtual s32 render();
    virtual void on_pending_destroy();

    u32 get_param1() const;

    bool change_state(MachineState* next_state, daPly_c* player);
    daPly_c* calculate_relative_player_pos();
    bool is_in_front_of_player(daPly_c* player);
    void try_open_door(daPly_c* player);

    bool st_open_close_init(daPly_c* player);
    bool st_open_close_main(daPly_c* player);
    bool st_stay_closed_main(daPly_c* player);
    bool st_wait_main(daPly_c* player);
    bool st_talking_to_player_init(daPly_c* player);
    bool st_talking_to_player_main(daPly_c* player);
    bool st_unlocking_init(daPly_c* player);
    bool st_unlocking_main(daPly_c* player);

    static MachineState s_state_open_close;
    static MachineState s_state_stay_closed;
    static MachineState s_state_wait;
    static MachineState s_state_talking_to_player;
    static MachineState s_state_unlocking;
};

typedef char DaStarGateCStateSizeMustBe0x10[sizeof(daStarGate_c::MachineState) == 0x10 ? 1 : -1];
typedef char DaStarGateCSizeMustBe0x118[sizeof(daStarGate_c) == 0x118 ? 1 : -1];
typedef char DaStarGateInfoSizeMustBe0x6[sizeof(DaStarGateInfo) == 0x6 ? 1 : -1];

#endif
