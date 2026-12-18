#ifndef DAGMCH_C_H
#define DAGMCH_C_H

#include "types.h"
#include "dActor_c.h"
#include "dExtAnmModel_c.h"
#include "dExtSimpleModel_c.h"
#include "dExtShadowModel_c.h"
#include "dCcAc_c.h"
#include "dBgCh_Actr.h"

/* Moneybag. ROM name daGmch_c (_ZTS8daGmch_c). The factory
   daGmch_c_classInit allocates 0x3f4 and stores _ZTV8daGmch_c.
   The destructor is the key function: D1, D0,
   and the D2 mwccarm also emits is deadstripped. Only the vtable slots
   declared below differ from dActor_c. */

struct daGmch_c : dActor_c {
    dExtAnmModel_c mAnmModel;                /* 0x0d4 */
    dExtSimpleModel_c mModel;                /* 0x138 */
    dExtShadowModel_c mShadowModel;                /* 0x188 */
    dCcAc_c mdCcAc_c;  /* 0x1b0 */
    dBgCh_Actr mWithMeshClsn;              /* 0x1e4 */
    /* InitResources assigns IDENTITY_MATRIX4X3 into it whole, and
       UpdateDrawMatrices writes the position, scaled by 8, into its
       translation row before handing it to DropShadowRadHeight.  The
       Matrix4x3 type reaches this header through dExtSimpleModel_c.h.
       [InitResources, UpdateDrawMatrices] */
    Matrix4x3 mMatrix;      /* 0x3a0 */
    /* Copy of mPos.x/.y/.z taken once in InitResources.
       [_ZN8daGmch_c13InitResourcesEv, now in src/game/actors/d_a_gmch.cpp] */
    Vector3 mSpawnPos; /* 0x3d0 */
    /* The current state's 16-byte pointer-to-member-function pair: SetState
       stores &mStateTable[n] here and the two invokers read it back.
       [SetState, CallStateEnter, CallStateUpdate] */
    void *mStatePmfPair;       /* 0x3dc */
    /* The state index itself, 0..8: every EnterStateN writes its own number
       here as its last act, and three members branch on the value.
       [EnterState0..EnterState8, ChooseNextState, CheckPlayerContact] */
    s32 mStateIndex;           /* 0x3e0 */
    /* The state ChooseNextState picked; the two animation-driven states pass it
       to SetState when their animation finishes.
       [ChooseNextState, UpdateState2, UpdateState4] */
    s32 mNextState;            /* 0x3e4 */
    u8  pad_3e8[0x4];
    /* The Y rotation UpdateDrawMatrices applies to mModel's matrix (the
       drawn-below-0x20 model, not the animated one); UpdateState0 advances it
       by 0xc00 every frame.
       [UpdateDrawMatrices, UpdateState0] */
    s16 mSpinAngleY;           /* 0x3ec */
    /* The heading UpdateState1 turns mAngle.y toward, 0x2bc a frame; EnterState1
       draws it at random.
       [EnterState1, UpdateState1] */
    s16 mTargetAngleY;         /* 0x3ee */
    /* Set to 1 by InitResources. Render draws the animated model when this
       is above 1 and the static model when it is at or below 0x1f, so both
       draw for 2..0x1f and only the animated model draws above 0x1f.
       [_ZN8daGmch_c13InitResourcesEv, _ZN8daGmch_c6RenderEv, now in src/game/actors/d_a_gmch.cpp] */
    /* UpdateState0 fades it with the byte stepper ApproachLinear2.
       [UpdateState0, Render, InitResources] */
    u8  mState;            /* 0x3f0 */
    /* The phase within a state: the two multi-phase states switch on it and
       reset it to 0 on entry.
       [UpdateState0, UpdateState3, EnterState0, EnterState3] */
    u8  mPhase;            /* 0x3f1 */
    /* A frame countdown: two states set it and then end when
       DecIfAbove0_Byte drives it to zero.
       [EnterState1, EnterState8, UpdateState1, UpdateState8] */
    u8  mTimer;            /* 0x3f2 */
    u8  pad_3f3[0x1];

    virtual ~daGmch_c();            /* slots 16 (D1), 17 (D0) */

    virtual int   OnYoshiTryEat();               /* slot 18 */
    virtual void OnTurnIntoEgg(daPly_c &player); /* slot 19 */
    virtual int   OnAimedAtWithEgg();            /* slot 29 */


    /* ---------------------------------------------------------------------
     * The 26 members below have reconstructed names.  Ten other members already
     * had reconstructed mangled names in the tree; these 26 replace the former
     * `func_ov081_<address>` names in config/arm9/overlays/ov081/symbols.txt.
     * The ROM preserves the RTTI class name, not these function spellings.
     * Each name is bounded by what the bytes prove and
     * nothing further -- for the state machine that is the state INDEX (the
     * literal each member writes to mStateIndex, or the literal SetState is
     * called with) and which HALF of the state's pointer-to-member pair the
     * member occupies, both of which are read straight off the 16-byte records
     * at 0x02128b38..0x02128bc8.  What each state MEANS is not proven and is
     * deliberately not asserted.
     * ------------------------------------------------------------------- */

    /* State machine: slot 0 of state N's pair is the enter half, slot 1 the
       update half.  Enter halves end by writing N to mStateIndex; update halves
       run one frame and return 1. */
    int  EnterState0();
    int  UpdateState0();
    void EnterState1();
    int  UpdateState1();
    int  EnterState2();
    int  UpdateState2();
    int  EnterState3();
    int  UpdateState3();
    int  EnterState4();
    int  UpdateState4();
    int  EnterState5();
    int  UpdateState5();
    int  EnterState6();
    int  UpdateState6();
    int  EnterState7();
    int  UpdateState7();
    int  EnterState8();
    int  UpdateState8();

    /* The three state-machine primitives, all proven by the bytes: SetState
       stores &table[n] in mStatePmfPair and tail-calls the enter half;
       CallStateEnter invokes pair slot 0 and CallStateUpdate pair slot 1. */
    /* int (Ei) is a reconstruction choice; the original state-index parameter
       type is not recovered from the shift/add and table store. */
    void SetState(int n);
    void CallStateEnter();
    void CallStateUpdate();

    /* Five file-local helpers.  ChooseNextState is proven by what it writes and
       tail-calls; the other four are named for the callees they are built out
       of, which is weaker -- see the notes on each definition. */
    void ChooseNextState();
    void SpawnCoinsAndDie();
    void CheckPlayerContact();
    /* void* (EPv) is a reconstruction choice; the original parameter type
       and pointer/reference spelling are not recovered from the body. */
    void ApplySlopeToVertSpeed(dBgCh_Actr *clsn);
    void UpdateDrawMatrices();

    int Behavior();
    int CleanupResources();                  /* slot  3 */
    int InitResources();
    void OnPendingDestroy();                 /* slot 12 -- empty body in the ROM */
    int Render();
};

typedef char daGmch_c_size_must_be_0x3f4[sizeof(daGmch_c) == 0x3f4 ? 1 : -1];

/* This class's vtable, for the factory's vptr store.  The declaration belongs
   here rather than in daGmch_c_classInit's body: before this promotion the
   shard d_a_gmch.c (written bare: this promotion deletes it) reached the same
   symbol through decl_common.h and carried no `extern` of its own, so a header
   is the declaration site this class already had.  A file-local `extern` would also be the one thing in
   this TU that langmode_audit counts as an unmodelled class. */

#endif /* DAGMCH_C_H */
