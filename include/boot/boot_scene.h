#ifndef DSCBOOT_C_H
#define DSCBOOT_C_H

#include "game/scene/scene_base.h"

struct dScBoot_c : dScene_c {
    u16 mFadeTimer;
    u8 mState;
    u8 mSelectedButton;
    u8 mButtonFlashTimer;
    u8 mInputLockTimer;
    u8 mEraseEffectTimer;
    u8 pad_057[0x1];

    virtual ~dScBoot_c();

    virtual s32 InitResources();
    virtual s32 Behavior();

    void UpdateButtonPalettes();
};

typedef char dScBoot_c_size_must_be_0x58[sizeof(dScBoot_c) == 0x58 ? 1 : -1];

#endif
