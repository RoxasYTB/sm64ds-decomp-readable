#ifndef DAOBJFL_COIN_C_H
#define DAOBJFL_COIN_C_H

#include "base_types.h"
#include "game/actor/game_actor.h"

enum {
    FLCOIN_FLAG_PLAYER_TOUCHED = 1,
    FLCOIN_FLAG_SCRIPT_WRAPPED = 2
};

struct daObjFl_Coin_c : dActor_c {
    u8 m_piece_flags;

    u8 m_phase;

    u8 m_live_coin_count;
    u8 pad_0d7;

    virtual ~daObjFl_Coin_c()
    { }

    virtual s32 init_resources();
    virtual s32 behavior();
};

typedef char DaObjFlCoinCSizeMustBe0xd8[sizeof(daObjFl_Coin_c) == 0xd8 ? 1 : -1];

#endif
