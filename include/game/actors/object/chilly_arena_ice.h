#ifndef DAOBJEWBICE_C_H
#define DAOBJEWBICE_C_H
#include "base_types.h"
#include "engine/collision/terrain_mesh_moving.h"

#include "game/actor/terrain_actor.h"

struct daObjEwbIce_State;

struct daObjEwbIce_c : dBgActor_c {
    u8 pad_31e[0x2];
    daObjEwbIce_State *mState;
    u8 pad_324[0x4];
    s32 mWobbleAmp;
    u8 mVariant;
    u8 mSpawnIndex;
    u8 pad_32e[0x2];
    u16 mTimer;
    u16 mWobblePhase;
    s32 mBossID;
    s32 mUnusedWord;

    virtual ~daObjEwbIce_c();

    virtual void Kill();

    int Behavior();
    int CleanupResources();
    int InitResources();
    int Render();

    int StateSettled_Update();
    int StateSettled_Enter();
    int StateArena_Update();
    int StateArena_Enter();
    int StateSink_Update();
    int StateSink_Enter();
    int StateReport_Update();
    int StateReport_Enter();
    int SetState(daObjEwbIce_State *);
    void OnStoodOn(dActor_c *);
    static void StoodOnCallback(dBgW *, daObjEwbIce_c *, dActor_c *);
};

typedef char daObjEwbIce_c_size_must_be_0x33c[sizeof(daObjEwbIce_c) == 0x33c ? 1 : -1];

#endif
