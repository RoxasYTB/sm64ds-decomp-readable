#ifndef DAOBJFL_COIN_C_H
#define DAOBJFL_COIN_C_H

#include "base_types.h"
#include "game/actor/game_actor.h"

enum {
    FLCOIN_FLAG_PLAYER_TOUCHED = 1,
    FLCOIN_FLAG_SCRIPT_WRAPPED = 2
};

struct daObjFl_Coin_c : dActor_c {
    u8 mPieceFlags;

    u8 mPhase;

    u8 mLiveCoinCount;
    u8 pad_0d7;

    virtual ~daObjFl_Coin_c() {}

    virtual s32 InitResources();
    virtual s32 Behavior();
};

typedef char daObjFl_Coin_c_size_must_be_0xd8[sizeof(daObjFl_Coin_c) == 0xd8 ? 1 : -1];

#endif
