#ifndef DAKPA3BG_C_H
#define DAKPA3BG_C_H
#include "base_types.h"

#include "game/actor/terrain_actor.h"

struct daKpa3Bg_c : dBgActor_c {
    s32 m_koopa_unique_id;
    u16 m_timer;
    u16 m_phase;
    u8  m_state;
    u8  m_variant;
    u8  m_active;
    u8  m_touched_koopa;

    virtual ~daKpa3Bg_c();

    virtual s32 init_resources();
    virtual s32 cleanup_resources();
    virtual s32 Behavior();
    virtual s32 Render();

    void state_start();
    void state_check();
    void state_fall();

    void on_stood_on(dActor_c *);
    static void StoodOnCallback(dBgW *, dActor_c *, dActor_c *);
};

typedef char DaKpa3BgCSizeMustBe0x32c[sizeof(daKpa3Bg_c) == 0x32c ? 1 : -1];

#endif
