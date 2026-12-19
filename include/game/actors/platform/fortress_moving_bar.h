#ifndef DAOBJBK_DOSSUNBAR_C_H
#define DAOBJBK_DOSSUNBAR_C_H

#include "base_types.h"
#include "game/actor/terrain_actor.h"

struct daPly_c;

struct daObjBk_Dossunbar_c : dBgActor_c {
    u8 pad_31e[0x2];
    Vector3 mHomePos;
    s32 mVariant;
    u32 mState;
    s32 mStateTimer;

    virtual s32 InitResources();
    virtual s32 CleanupResources();
    virtual s32 Behavior();
    virtual s32 Render();
    virtual void OnHitByMegaChar(daPly_c &player);
    virtual void Kill();

    void ChangeState(int idx);
    void EnterWaitOut();
    void ExecuteWaitOut();
    void EnterEaseToMid();
    void ExecuteEaseToMid();
    void EnterWaitMid();
    void ExecuteWaitMid();
    void EnterEaseHome();
    void ExecuteEaseHome();
    void EnterCoastHome();
    void ExecuteCoastHome();
    void EnterWaitHome();
    void ExecuteWaitHome();
    void EnterTravelOut();
    void ExecuteTravelOut();

    virtual ~daObjBk_Dossunbar_c() {}
};

typedef char daObjBk_Dossunbar_c_size_must_be_0x338[sizeof(daObjBk_Dossunbar_c) == 0x338 ? 1 : -1];

#endif
