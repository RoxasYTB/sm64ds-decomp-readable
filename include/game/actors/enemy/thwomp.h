#ifndef DADSN_C_H
#define DADSN_C_H

#include "base_types.h"

#ifdef __cplusplus

#include "game/actors/enemy/thwomp_base.h"

struct daDsn_c : daDsnBase_c {
    u16 mHoldTimer;
    u8 mTriggered;

    virtual ~daDsn_c() {}

    int Behavior();
    int InitResources();

    virtual void OnHitByMegaChar(daPly_c &player);
    virtual int OnAimedAtWithEgg();
};

typedef char daDsn_c_size_must_be_0x3a4[sizeof(daDsn_c) == 0x3a4 ? 1 : -1];

#endif

#endif
