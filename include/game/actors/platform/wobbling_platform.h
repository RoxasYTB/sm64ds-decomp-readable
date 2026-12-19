#ifndef DAOBJGURAGURA_C_H
#define DAOBJGURAGURA_C_H

#include "base_types.h"

#include "game/actor/terrain_actor.h"

struct ResourceDescriptor;

struct daObjGuragura_c : dBgActor_c {
    s32 m_tilt[4];
    s32 m_tilt_target[4];
    u8 pad_340[0xc];
    u8 m_bumped;
    u8 m_settle_delay;

    virtual ~daObjGuragura_c()
    { }

    s32 render();
    s32 behavior();

    virtual s32 init_resources() = 0;
    virtual s32 cleanup_resources() = 0;

    s32 init_resources_from(ResourceDescriptor* descriptor);
    s32 cleanup_resources_from(ResourceDescriptor* descriptor);
    void update_model_matrix();
    void tilt_toward(unsigned char* rider);
    static void StoodOnCallback(void* collider, daObjGuragura_c* self, unsigned char* rider);
};

typedef char DaObjGuraguraCSizeMustBe0x350[sizeof(daObjGuragura_c) == 0x350 ? 1 : -1];

#endif
