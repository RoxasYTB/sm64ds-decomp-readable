#ifndef DAWATER_SUIKOMI_C_H
#define DAWATER_SUIKOMI_C_H

#include "types.h"

#include "dEnemyBase_c.h"
#include "dCcAcPos_c.h"
#include "dBgCh_Actr.h"

struct daWater_Suikomi_c : dEnemyBase_c {
    typedef int (daWater_Suikomi_c::*StateFn)();

    struct State {
        StateFn mInit;
        StateFn mMain;
    };

    dCcAcPos_c mdCcAcPos_c;
    dBgCh_Actr mWithMeshClsn;
    State *mState;
    u8 pad_310[0x4];
    s32 mUnusedParam;

    virtual ~daWater_Suikomi_c();

    int Behavior();
    int CleanupResources();
    int InitResources();
    void OnPendingDestroy();
    int Render();

    void CheckContact();
    int State0();
    int InitState0();
    int SetState(State *);
    void EmptySuikomiStep();
};

typedef char daWater_Suikomi_c_size_must_be_0x318[sizeof(daWater_Suikomi_c) == 0x318 ? 1 : -1];

#endif
