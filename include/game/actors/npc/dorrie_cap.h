#ifndef DADOSSYCAP_C_H
#define DADOSSYCAP_C_H

#include "menu/hud/cap_status_icon.h"
#include "engine/model/model_simple.h"
#include "engine/collision/hitbox_actor.h"
#include "game/actor/game_actor.h"

struct daDossy_c;

struct daDossyCap_c : dActor_c {
    dCapIcon_c         mCapIcon;
    dExtSimpleModel_c mModel;
    dCcAc_c mdCcAc_c;

    daDossy_c *mCarrier;
    u8                 pad_178[0xc];

    virtual ~daDossyCap_c() {}

    virtual s32 InitResources();
    virtual s32 Behavior();
    virtual s32 Render();
    virtual int OnYoshiTryEat();

    int ReleaseCapIfTouched();
    void UpdateModelMatrix();

    int IsRealCap();
};

typedef char daDossyCap_c_size_must_be_0x184[
    sizeof(daDossyCap_c) == 0x184 ? 1 : -1];

#endif
