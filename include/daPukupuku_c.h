#ifndef DAPUKUPUKU_C_H
#define DAPUKUPUKU_C_H

#include "types.h"

#include "dEnemyBase_c.h"
#include "dExtAnmModel_c.h"
#include "dCcAcPos_c.h"
#include "dBgCh_Actr.h"

struct PukuStateC;
typedef int (PukuStateC::*PukuStatePMF)();

struct daPukupuku_c : dEnemyBase_c {
    dCcAcPos_c mdCcAcPos_c;
    dBgCh_Actr mWithMeshClsn;
    dExtAnmModel_c mAnmModel;

    PukuStatePMF *mState;
    Vector3 mHomePos;

    virtual ~daPukupuku_c() {}

    int Behavior();
    int CleanupResources();
    int InitResources();
    void OnPendingDestroy();
    int Render();
    void CheckPlayerHit();
    int StatePause();
    int InitStatePause();
    int StateSwim();
    int InitStateSwim();
    int SetState(PukuStatePMF *p);
    void UpdateModelMatrix();

    u8 pad_380[0x4];

    s16 mTargetAngleY;
    u8 pad_386[0x2];
};

typedef char daPukupuku_c_size_must_be_0x388[sizeof(daPukupuku_c) == 0x388 ? 1 : -1];

#endif
