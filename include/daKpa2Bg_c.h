#ifndef DAKPA2BG_C_H
#define DAKPA2BG_C_H
#include "types.h"
#include "dExtSimpleModel_c.h"
#include "dBgW_KcMbg.h"

#include "dBgActor_c.h"

struct daKpa2Bg_c : dBgActor_c {
    s16 mAngleXSpeed;
    s16 mAngleYSpeed;
    s16 mAngleZSpeed;
    dExtSimpleModel_c mModel2;
    dBgW_KcMbg mMovingMeshCollider2;
    u8 pad_53c[0x30];
    s32 mSoundHandle;

    virtual ~daKpa2Bg_c();

    virtual int Behavior();
    virtual int CleanupResources();
    virtual int InitResources();
    virtual int Render();

    void PlayTiltSound();
    void UpdateClsnMatrix();
    void UpdateModelMatrix();
};

typedef char daKpa2Bg_c_size_must_be_0x570[sizeof(daKpa2Bg_c) == 0x570 ? 1 : -1];

#endif
