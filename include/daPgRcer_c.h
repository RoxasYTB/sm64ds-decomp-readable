#ifndef DAPGRCER_C_H
#define DAPGRCER_C_H

#include "types.h"
#include "dExtAnmModel_c.h"
#include "dExtAnmTexPat_c.h"
#include "dExtShadowModel_c.h"
#include "dCcAc_c.h"
#include "dBgCh_Actr.h"
#include "PathPtr.h"
#include "dActor_c.h"

struct daPly_c;

/* Cool Cool Mountain racing penguin. RTTI ov019 names daPgRcer_c;
 * overlay_actors maps ov019 RACING_PENGUIN (259). Direct base is dActor_c
 * (_ZTI word). SIZE 0x398 is daPgRcer_c_classInit's allocation.
 *
 * Factory is `return new daPgRcer_c()`; fBase_c::operator new(unsigned long)
 * is inherited. daPgRcer_c_classInit is reconstructed (RTTI + PENGUIN_RACER
 * registry). Retail does not store that spelling.
 *
 * Tail fields are named from this TU's own writes: InitResources seeds the
 * path and TrackStar slot; the state table at 0x370 is the PMF pair
 * SetState installs; the race helpers write the checkpoint /
 * finish / cheat bytes.
 */

struct daPgRcer_c;
typedef int (daPgRcer_c::*daPgRcerStateMethod)();

struct daPgRcerState {
    daPgRcerStateMethod init;
    daPgRcerStateMethod behavior;
};

typedef char daPgRcerState_size_must_be_0x10[
    sizeof(daPgRcerState) == 0x10 ? 1 : -1];

struct daPgRcer_c : dActor_c {
    dExtAnmModel_c mAnmModel;         /* 0x0d4 */
    dExtAnmTexPat_c mTextureSequence; /* 0x138 */
    dExtShadowModel_c mShadowModel;         /* 0x14c */
    dCcAc_c mdCcAc_c;                 /* 0x174 */
    dBgCh_Actr mWithMeshClsn;         /* 0x1a8 */
    PathPtr mPath;                    /* 0x364 */
    s32 mPathNodeIndex;               /* 0x36c */
    daPgRcerState *mStateDesc;        /* 0x370 -- SetState */
    s32 mAction;                      /* 0x374 -- state index 0..5 */
    daPly_c *mTalkPlayer;             /* 0x378 */
    s32 mFallAccum;                   /* 0x37c -- |player vertSpeed| while airborne */
    s32 mPathDist;                    /* 0x380 -- remaining dist to current node */
    u32 mSlideSound;                  /* 0x384 -- Sound::PlayLong handle */
    u32 mDustParticle;                /* 0x388 -- Particle::System::New handle */
    s16 mTargetAngY;                  /* 0x38c */
    u8 mTalkWaitTimer;                /* 0x38e -- DecIfAbove0_Byte */
    u8 mActionStep;                   /* 0x38f */
    u8 mPenguinCheckpoints;           /* 0x390 */
    u8 mPlayerCheckpoints;            /* 0x391 */
    u8 mPenguinFinished;              /* 0x392 */
    u8 mPlayerFinished;               /* 0x393 */
    u8 mPlayerCheated;                /* 0x394 -- long fall or cheat volume */
    u8 mPenguinWon;                   /* 0x395 */
    s8 mStarSlot;                     /* 0x396 -- TrackStar result */
    u8 pad_397;                       /* 0x397 -- closes on 0x398 */

    /* Inline so mwcc emits retail D1 then D0 and no D2. Slots 16/17. */
    virtual ~daPgRcer_c() {}
    virtual int InitResources();      /* slot 0 */
    virtual int CleanupResources();   /* slot 3 */
    virtual int Behavior();           /* slot 6 */
    virtual int Render();             /* slot 9 */
    virtual void OnPendingDestroy();  /* slot 12 */

    int GetTargetSpeed(int playerLead);
    int IsNearPathNode(Vector3 *pos, unsigned int nodeIndex);
    void CheckFallCheat();
    int FollowPath();
    void AdvancePathNode();
    void UpdateFloorAndWalls(dBgCh_Actr *clsn);
    void UpdateModelMatrix();

    /* The six states, after N64 racing_penguin_act_*; InitStateX runs once
       from SetState, StateX every frame from CallStateBehavior. */
    int StateShowFinalText();
    int InitStateShowFinalText();
    int StateFinishRace();
    int InitStateFinishRace();
    int StateRace();
    int InitStateRace();
    int StatePrepareForRace();
    int InitStatePrepareForRace();
    int StateShowInitText();
    int InitStateShowInitText();
    int StateWaitForMario();
    int InitStateWaitForMario();
    void CallStateBehavior();
    void CallStateInit();
    void SetState(int state);
};

typedef char daPgRcer_c_size_must_be_0x398[
    sizeof(daPgRcer_c) == 0x398 ? 1 : -1];

#endif
