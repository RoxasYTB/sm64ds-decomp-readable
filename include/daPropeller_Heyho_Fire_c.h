#ifndef DAPROPELLER_HEYHO_FIRE_C_H
#define DAPROPELLER_HEYHO_FIRE_C_H

#include "types.h"

#include "dEnemyBase_c.h"
#include "dExtSimpleModel_c.h"
#include "dExtAnmModel_c.h"
#include "dCcAc_c.h"
#include "dCcAcPos_c.h"
#include "dExtShadowModel_c.h"
#include "dExtAnmTexSRT_c.h"
#include "dBgCh_Actr.h"

struct daPropeller_Heyho_Fire_c : dEnemyBase_c {
    struct State {
        int (daPropeller_Heyho_Fire_c::*mInit)();
        int (daPropeller_Heyho_Fire_c::*mMain)();
    };

    dCcAc_c mdCcAc_c;
    dBgCh_Actr mWithMeshClsn;
    dExtSimpleModel_c mModel;
    State *mCurrentState;
    s32 mDeflected;
    s32 mFireVariant;

    virtual ~daPropeller_Heyho_Fire_c();

    int Behavior();
    int CleanupResources();
    int InitResources();
    void OnPendingDestroy();
    int Render();
    void CheckPlayerHit();
    int State0();
    int InitState0();
    int SetState(State *);
    void UpdateModelMatrix();
};

typedef char
    daPropeller_Heyho_Fire_c_size_must_be_0x35c[sizeof(daPropeller_Heyho_Fire_c) == 0x35c ? 1 : -1];

#endif
