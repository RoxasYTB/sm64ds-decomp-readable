#ifndef DSCMGJUMP_C_H
#define DSCMGJUMP_C_H
#include "minigame/dual_screen_3d_base.h"
#include "minigame/bounce_mario_model.h"
#include "engine/model/model_simple.h"
#include "minigame/shy_guy_host.h"

struct dScMgJump_c : dScMgD3DBase_c {
    virtual ~dScMgJump_c()
    { }

    s32 init_resources();
    virtual void start_round(int arg);
    virtual int can_end_state(int mode);
    s32 cleanup_resources();
    s32 behavior();
    s32 render();

    void step_idle();
    void state_final();
    void begin_final();
    void step_result();
    void state_end();
    void begin_end();
    void step_play();
    void begin_play();
    void step_intro();
    void begin_intro();

    void (dScMgJump_c::*m_state)();
    s32 m_accum;
    s32 m_accum_step;
    s16 m_state_timer;
    u8 pad_5016[0x6];
    dExtSimpleModel_c m_model;
    dMgJump3DMario_c m_players[3];
    HostShyGuy m_heyhos[6];
};

typedef char DScMgJumpCSizeMustBe0x5834[sizeof(dScMgJump_c) == 0x5834 ? 1 : -1];

#endif
