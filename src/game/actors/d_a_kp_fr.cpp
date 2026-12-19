//cpp
/* daKpFr_c -- the chasing flame (KERONPA_FIRE).
 *
 * It runs at 10.0 toward the closest visible player, turning 0x180 a frame,
 * and goes out (PutOut) after 105 frames or against a wall. It will not run
 * off a ledge: a step that finds no ground within 50.0 below is undone
 * (UndoLedgeStep). A player it touches is burnt (daPly_c::Burn) unless he is
 * vanished; while Yoshi eats it, it enters state 1 (InitEaten / Eaten).
 *
 * Matching notes:
 *   mwcc emits one .text section per ordinary definition in reverse source
 *   order; the inline destructor group comes out D1 then D0, no D2.
 *   fx32[3] locals instead of Vector3, which declares its own destructor.
 *   FX_MUL's 64-bit product (one smull) in FollowGround is the matching
 *   form, and FollowGround calls dBgCh_Actr_UpdateContinuous_Veneer, as the
 *   ROM does, not UpdateContinuous.
 */

#include "daKpFr_c.h"
#include "nitro/fx/fx.h"
#include "SpawnInfo.h"
#include "dBgCh_Gnd.h"
#include "Particle__System.h"
#include "ParticleIds.h"
#include "daPly_c.h"
#include "SurfaceInfo.h"
#include "math/Approach.h"
#include "math/CalcLib.h"
#include "nitro/fx/fx_cp.h"

/* Timer lengths and thresholds, named after the function and the timer member they belong to. */
#define KP_FR_INIT_CHASE_STATE_TIMER_FRAMES 105

/* The registry factory behind the KERONPA_FIRE profile. */
daKpFr_c *daKpFr_c_classInit(void) {
    return new daKpFr_c();
}

/* The actor profile. */
SpawnInfo<daKpFr_c> g_profile_KERONPA_FIRE = {
    daKpFr_c_classInit, 0x010f, 0x0082, 0x00000006, 0x0001e000, 0x0003c000, 0x01000000, 0x01000000};

#include "decl_common.h"
#include "dBgCh_Actr.h"
#include "sound_data.h"

/* Opacity (0..31) of the drop shadow. */
#define KP_FR_SHADOW_ALPHA 15

/* sKpFrStates indices: the state SetState installs. */
#define STATE_CHASE 0
#define STATE_EATEN 1


/* dActor_c::mFlags bits, after the bit table in include/dActor_c.h. */
#define MFLAG_YOSHI_MOUTH_A 0x20000
#define MFLAG_YOSHI_MOUTH_B 0x40000

/* Actor ids, from symbols/actor_debug_names.tsv. */
#define ACTOR_PLAYER 191

int daKpFr_c::InitResources()
{
    if (mShadowModel.InitCylinder() == 0)
        return 0;
    mdCcAc_c.Init(this, FX32_CONST(55), FX32_CONST(120), DCC_CHAR_MOVEMENT | DCC_ENEMY, DCC_YOSHI_TONGUE);
    mWithMeshClsn.Init(this, FX32_CONST(50), FX32_CONST(50), 0, 0);
    mVertAccel = -FX32_CONST(0.25);
    mTerminalVelocity = -FX32_CONST(5);
    mScale.x = FX32_ONE;
    mScale.y = FX32_ONE;
    mScale.z = FX32_ONE;
    SetState(STATE_CHASE);
    mMatrix = IDENTITY_MATRIX4X3;
    return 1;
}

int daKpFr_c::Behavior()
{
    CallStateBehavior();
    UpdateShadow();
    return 1;
}

/* Particle__System.h owns Vector3_16f but does not yet declare this member;
 * retain its typed, exact-spelling ABI import rather than widening that
 * shared header in a class-source lane. */
int daKpFr_c::Render()
{
  int hidden = (mFlags & MFLAG_YOSHI_MOUTH_B) != 0;
  if (hidden) return 1;
  mParticle1 = Particle::System::NewCleanParticle(mParticle1, kPtclKeronpaFireA, mPos.x,
                                                  mPos.y + FX32_CONST(75), mPos.z, 0);
  mParticle2 = Particle::System::NewCleanParticle(mParticle2, kPtclKeronpaFireB, mPos.x,
                                                  mPos.y + FX32_CONST(75), mPos.z, 0);
  return 1;
}


void daKpFr_c::OnPendingDestroy()
{
}


int daKpFr_c::CleanupResources()
{
    return 1;
}

extern daKpFrState sKpFrStates[];
/* The ROM PMF constants the state table copies from (unlicensed .data):
 * the init/behavior halves of the two states, in retail copy order. */

void daKpFr_c::SetState(int idx) {
    mStateMethods = &sKpFrStates[idx];
    CallStateInit();
}

void daKpFr_c::CallStateInit() {
    daKpFrStateMethod *method = &mStateMethods->init;
    (this->**method)();
}

void daKpFr_c::CallStateBehavior() {
    daKpFrStateMethod *method = &mStateMethods->behavior;
    (this->**method)();
}

int daKpFr_c::InitChase()
{
    mHorzSpeed = FX32_CONST(10);
    mStateTimer = KP_FR_INIT_CHASE_STATE_TIMER_FRAMES;
    mStateResult = 0;
    return 1;
}


int daKpFr_c::Chase() {
    daPly_c *player;
    if (DecIfAbove0_Byte(&mStateTimer) == 0)
        PutOut();
    player = ClosestNonVanishPlayer();
    if (player) {
        short angleToPlayer = Vec3_HorzAngle(&mPos, &player->mPos);
        ApproachLinear(mAngle.y, angleToPlayer, 0x180); /* turn step per frame, angle units (about 2.1 degrees) */
        mPrevAngle.y = mAngle.y;
    }
  UpdatePos(&mdCcAc_c);
  UndoLedgeStep();
  FollowGround(&mWithMeshClsn);
  BurnTouchedPlayer();
  mdCcAc_c.Clear();
  mdCcAc_c.Update();
  return 1;
}

int daKpFr_c::InitEaten()
{
    mdCcAc_c.Clear();
    mStateResult = 1;
    return 1;
}

static inline int IsBeingEaten(dActor_c *actor) {
    return (actor->mFlags & MFLAG_YOSHI_MOUTH_A) != 0;
}

static inline int IsInYoshiMouth(dActor_c *actor) {
    return (actor->mFlags & MFLAG_YOSHI_MOUTH_B) != 0;
}

int daKpFr_c::Eaten() {
    if (!IsBeingEaten(this) && !IsInYoshiMouth(this))
        PutOut();
    return 1;
}

void daKpFr_c::UpdateShadow() {
    int shadowDepth;
    mMatrix.t.x = mPos.x >> 3;
    mMatrix.t.y = mPos.y >> 3;
    mMatrix.t.z = mPos.z >> 3;
    dBgCh_Gnd ground;
    ground.SetObjAndPos(mPos, this);
    if (ground.DetectClsn() != 0)
        shadowDepth = (mPos.y - ground.clsnY) + FX32_CONST(30);
    else
        shadowDepth = FX32_CONST(300);
    DropShadowRadHeight(mShadowModel, mMatrix, FX32_CONST(100), shadowDepth, KP_FR_SHADOW_ALPHA);
}

/* GetFloorResult is not declared in the shared header yet; keep only that
 * proven typed ABI seam. ROM calls the UpdateContinuous veneer, not the
 * method. FX_MUL's 64-bit product is the smull the ROM uses. */

void daKpFr_c::FollowGround(dBgCh_Actr *clsn) {
    Vector3 normal;
    dBgCh_Actr_UpdateContinuous_Veneer(clsn);
    if (clsn->IsOnGround()) {
        clsn->GetFloorResult()->surface.CopyNormalTo(normal);
        if (normal.y != 0) {
            int a = FX_MUL(normal.x, mSpeed.x);
            int b = FX_MUL(normal.z, mSpeed.z);
            mSpeed.y = -(FX_Div(a + b, normal.y) + FX32_CONST(8));
        }
    }
    if (clsn->IsOnWall())
        PutOut();
}

void PlayBank3SoundAtPosition(unsigned int id, const Vector3 *pos);

void daKpFr_c::BurnTouchedPlayer(){
  dActor_c* found;
  daPly_c *player;
  int b;
  unsigned int id = mdCcAc_c.otherOwner;
  if (id == 0) return;
  found = dActor_c::FindWithID(id);
  if (found == 0) return;
  b = (found->actorID == ACTOR_PLAYER);
  if (b == 0) return;
  player = (daPly_c *)found;
  b = ((mFlags & MFLAG_YOSHI_MOUTH_A) != 0);
  if (b != 0) {
      SetState(STATE_EATEN);
      return;
  }
  if (player->mIsVanish != 0) return;
  player->Burn();
  PutOut();
}

void daKpFr_c::PutOut()
{
    PlayBank3SoundAtPosition(NCS_SE_SCT_DISAPPEAR, &mCamSpacePos);
    SmallPoofDust();
    MarkForDestruction();
}

void daKpFr_c::UndoLedgeStep()
{
    Vector3 pos;

    if (!mWithMeshClsn.IsOnGround()) return;

    dBgCh_Gnd ground;
    {
        fx32 z = mPos.z;
        fx32 y = mPos.y + FX32_CONST(30);
        fx32 x = mPos.x;
        pos.x = x;
        pos.y = y;
        pos.z = z;
    }
    ground.SetObjAndPos(pos, this);
    if (ground.DetectClsn() == 0 || ground.clsnY < mPos.y - FX32_CONST(50)) {
        mPos.x = mPrevPos.x;
        mPos.y = mPrevPos.y;
        mPos.z = mPrevPos.z;
    }
}


int daKpFr_c::OnYoshiTryEat()
{
    return YOSHI_EAT_FIRE;
}


/* No separate body: the inline class destructor plus vtable instantiation
 * makes mwcc emit the retail deleting variant after D1. */


/* No separate body: the inline class destructor emits this complete variant
 * first, through the class vtable instantiated in this TU. */

/* Static-init globals (was the handwritten __sinit_ov070_02123030 shard).
 * The two-entry state table plain-copied from the ROM PMF constants, in
 * retail copy order: state 0's init/behavior halves, then state 1's. */
daKpFrState sKpFrStates[2] = {
    {&daKpFr_c::InitChase, &daKpFr_c::Chase},
    {&daKpFr_c::InitEaten, &daKpFr_c::Eaten},
};
