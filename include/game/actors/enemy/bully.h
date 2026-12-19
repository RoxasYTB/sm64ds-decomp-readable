#ifndef DADONKETU_C_H
#define DADONKETU_C_H

#include "base_types.h"
#include "game/actors/enemy/bully_base.h"

struct daDonketu_c : daOts_c {
    u8 pad_398[0x64];

    s32 mBigBullyID;

    virtual ~daDonketu_c() {}

    int Behavior();
    int CleanupResources();
    int Render();
    int InitResources();
    virtual void UpdateRunState();
    virtual void UpdateDeathState();
    virtual void PlayStepSound();
    virtual void PlayHitSound();
    virtual void PlayShellHitSound();
    virtual void PlayDeathSound();
};

typedef char daDonketu_c_size_must_be_0x400[sizeof(daDonketu_c) == 0x400 ? 1 : -1];

#endif
