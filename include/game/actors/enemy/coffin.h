#ifndef DAOBJCASKET_C_H
#define DAOBJCASKET_C_H
#include "base_types.h"

#include "game/actor/terrain_actor.h"

struct daObjCasket_c : dBgActor_c {
    s32 mState;
    u16 mStateTimer;
    s16 mAngleStep;
    u16 mBehaviorTimer;

    virtual ~daObjCasket_c() {}

    int InitResources();
    int CleanupResources();
    int Behavior();
    int Render();

    void UpdateModelTransform();
    void St_StandUp_Main();
    void St_StandUp_Init();
    void St_Wait_Main();
    void St_Wait_Init();
    void SetState(int state);
    void RunState();
};

typedef char daObjCasket_c_size_must_be_0x32c[sizeof(struct daObjCasket_c) == 0x32c ? 1 : -1];

#endif
