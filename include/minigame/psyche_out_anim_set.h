#ifndef DMG3DESPANIMSET_C_H
#define DMG3DESPANIMSET_C_H

#include "engine/model/model_material_anim.h"
#include "engine/model/model_animated.h"

struct dMg3DEspAnimSet_c {
    dMg3DEspAnimSet_c();
    ~dMg3DEspAnimSet_c();

    void Reset();
    void Behavior();
    void Render();
    void InitResources();

    void SetRepeats(s16 repeats);
    void SetPeriod(s16 period);
    void SetSpeed(s32 speed);

    dExtAnmModel_c mModels[3];
    dExtAnmMaterial_c mMaterialChangers[3];
    s32 mActive[3];
    s32 mSpeed;
    s16 mRepeats;
    s16 mPhase;
    s16 mPeriod;
    u8 pad_17e[0x02];
};

typedef char dMg3DEspAnimSet_c_size_must_be_0x180[
    sizeof(dMg3DEspAnimSet_c) == 0x180 ? 1 : -1];

#endif
