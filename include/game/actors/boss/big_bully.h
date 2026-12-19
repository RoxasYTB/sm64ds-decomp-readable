#ifndef DABDONKETU_C_H
#define DABDONKETU_C_H

#include "base_types.h"
#include "game/actors/enemy/bully_base.h"

struct daBDonketu_c : daOts_c {
    u8 pad_398[0x62];
    u16 mSecretSoundCounter;
    u8 mStarID;
    s8 mTrackStarID;
    u8 mNumBulliesKilled;
    u8 pad_3ff[0x1];

    virtual ~daBDonketu_c() {}

    int Behavior();
    int InitResources();
    int Render();
    virtual void UpdateRunState();
    virtual void UpdateDeathState();
};

typedef char daBDonketu_c_size_must_be_0x400[sizeof(daBDonketu_c) == 0x400 ? 1 : -1];

#endif
