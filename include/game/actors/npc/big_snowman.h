#ifndef DABGSNWMN_C_H
#define DABGSNWMN_C_H
#include "game/actor/game_actor.h"
#include "engine/model/model_simple.h"
#include "engine/model/model_texture_pattern.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/hitbox_actor_position.h"

struct daBgSnwmn_c : dActor_c {
    dExtSimpleModel_c m_model1;
    dExtSimpleModel_c m_model2;
    dExtAnmTexPat_c m_tex_seq;
    dExtShadowModel_c m_shadow;
    dCcAcPos_c m_cyl_clsn;

    virtual s32 init_resources();
    virtual s32 cleanup_resources();
    virtual s32 Behavior();
    virtual s32 Render();
    virtual void on_pending_destroy();

    void update_model_transform();

    virtual ~daBgSnwmn_c()
    { }
};

typedef char DaBgSnwmnCSizeMustBe0x1f0[sizeof(daBgSnwmn_c) == 0x1f0 ? 1 : -1];

#endif
