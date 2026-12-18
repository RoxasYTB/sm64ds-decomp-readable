/* Every member the factory builds is typed: mPlayers (dMgJump3DMario_c[3],
 * named by the ROM's own RTTI), mHeyhos (Heyho[6]), mPopups (Jump2Popup[0x10])
 * and mModel, in the factory's construction order. The ROM destructor tears
 * them down in exact reverse -- mModel first, then mPopups, mHeyhos and
 * mPlayers -- so the compiler writes the whole teardown and the factory is
 * `return new dScMgJump2_c;`. sizeof(dExtSimpleModel_c) == 0x50 closes mModel
 * on mTextureOffsetT at 0x5a64.
 *
 * THE DESTRUCTOR IS DEFINED IN THE CLASS BODY, for the emission-order reason
 * spelled out at the definition below. No separate operator delete is needed:
 * dScMgD3DBase_c, the immediate base, provides one.
 */
#ifndef DSCMGJUMP2_C_H
#define DSCMGJUMP2_C_H
#include "dScMgD3DBase_c.h"
#include "dMgJump3DMario_c.h"
#include "dExtSimpleModel_c.h"
#include "Heyho.h"
#include "Jump2Popup.h"

struct dScMgJump2_c : dScMgD3DBase_c {
    virtual ~dScMgJump2_c() {}
    virtual void StartRound(int arg);  /* slot 18 */
    virtual int CanEndState(int mode); /* slot 19 */

    void (dScMgJump2_c::*mState)(); /* 0x5004 -- state callback */
    dMgJump3DMario_c mPlayers[3]; /* 0x500c -- RTTI-proven element type */
    Heyho mHeyhos[6];             /* 0x5234 -- 6 * 0xf0 */
    Jump2Popup mPopups[0x10];     /* 0x57d4 -- 0x10 * 0x24 */
    dExtSimpleModel_c mModel;     /* 0x5a14 -- see banner */
    s32 mTextureOffsetT;          /* 0x5a64 -- T texture-coordinate offset for material 0 */
    s32 mTextureScrollRate;       /* 0x5a68 -- texture scroll rate, applied >> 12 */
    u32 mParticleID;              /* 0x5a6c -- particle system unique ID */
    u8 pad_5a70[0x4];             /* 0x5a70 -- no matched access */
    s16 mStateTimer;              /* 0x5a74 -- the state functions' countdown */
    u16 pad_5a76;                 /* 0x5a76 */

    /* The state machine. Each `mState = &dScMgJump2_c::State_*` makes mwcc
       emit an eight-byte {fn, 0} member-pointer constant
       (pmf_dScMgJump2_c_* in symbols.txt), and Behavior dispatches
       through mState. The three Begin* members are the transitions that
       install a state. */
    void State_Idle();
    void State_Result();
    void State_End();
    void BeginEnd();
    void State_Play();
    void BeginPlay();
    void State_Intro();
    void BeginIntro();

    /* --- this class's own vtable overrides, defined out of line under their
       own mangled names. Each re-uses a slot fBase_c already holds rather
       than appending one, and none adds a field, so the size assert below is
       untouched. StartRound remains the key function; these declarations
       do not change ownership of _ZTV12dScMgJump2_c.
       Signatures are include/fBase_c.h's and include/dScMgBase_c.h's own,
       copied unchanged. --- */
    s32 InitResources();    /* slot 0 -- src/minigames/d_s_mg_jump2.cpp */
    s32 CleanupResources();
    s32 Behavior();
    s32 Render();
};

typedef char dScMgJump2_c_size_must_be_0x5a78[sizeof(dScMgJump2_c) == 0x5a78 ? 1 : -1];

#endif
