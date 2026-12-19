#ifndef DSCMGJUMP2_C_H
#define DSCMGJUMP2_C_H
#include "minigame/dual_screen_3d_base.h"
#include "minigame/bounce_mario_model.h"
#include "engine/model/model_simple.h"
#include "minigame/shy_guy_host.h"
#include "minigame/bounce_score_popup.h"

struct dScMgJump2_c : dScMgD3DBase_c {
    virtual ~dScMgJump2_c()
    { }
    virtual void start_round(int arg);
    virtual int can_end_state(int mode);

    void (dScMgJump2_c::*m_state)();
    dMgJump3DMario_c m_players[3];
    HostShyGuy m_heyhos[6];
    BounceScorePopup m_popups[0x10];
    dExtSimpleModel_c m_model;
    s32 m_texture_offset_t;
    s32 m_texture_scroll_rate;
    u32 mParticleID;
    u8 pad_5a70[0x4];
    s16 m_state_timer;
    u16 pad_5a76;

    void step_idle();
    void step_result();
    void state_end();
    void begin_end();
    void step_play();
    void begin_play();
    void step_intro();
    void begin_intro();

    s32 init_resources();
    s32 cleanup_resources();
    s32 behavior();
    s32 render();
};

typedef char DScMgJump2CSizeMustBe0x5a78[sizeof(dScMgJump2_c) == 0x5a78 ? 1 : -1];

#endif
