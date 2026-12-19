#ifndef DADOSSYCAP_C_H
#define DADOSSYCAP_C_H

#include "menu/hud/cap_status_icon.h"
#include "engine/model/model_simple.h"
#include "engine/collision/hitbox_actor.h"
#include "game/actor/game_actor.h"

struct daDossy_c;

struct daDossyCap_c : dActor_c {
    dCapIcon_c         m_cap_icon;
    dExtSimpleModel_c m_model;
    dCcAc_c md_cc_ac_c;

    daDossy_c *m_carrier;
    u8                 pad_178[0xc];

    virtual ~daDossyCap_c() {}

    virtual s32 init_resources();
    virtual s32 Behavior();
    virtual s32 Render();
    virtual int on_yoshi_try_eat();

    int release_cap_if_touched();
    void update_model_matrix();

    int is_real_cap();
};

typedef char DaDossyCapCSizeMustBe0x184[
    sizeof(daDossyCap_c) == 0x184 ? 1 : -1];

#endif
