#include "game/actors/enemy/flame_chomp_fire.h"
#include "nitro/fx/fx_types.h"
#include "game/actor/spawn_params.h"
#include "engine/collision/terrain_query_ground.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "game/player/player_actor.h"
#include "engine/collision/surface_attributes.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/calc.h"
#include "nitro/fx/fx_coprocessor.h"

#define KP_FR_INIT_CHASE_STATE_TIMER_FRAMES 105

daKpFr_c *daKpFr_c_classInit(void) {
    return new daKpFr_c();
}

SpawnInfo<daKpFr_c> g_profile_KERONPA_FIRE = {
    daKpFr_c_classInit, 0x010f, 0x0082, 0x00000006, 0x0001e000, 0x0003c000, 0x01000000, 0x01000000};

#include "game/game_decls.h"
#include "engine/collision/terrain_query_actor.h"
#include "audio/sound_ids.h"

#define KP_FR_SHADOW_ALPHA 15

#define STATE_CHASE 0
#define STATE_EATEN 1

#define MFLAG_YOSHI_MOUTH_A 0x20000
#define MFLAG_YOSHI_MOUTH_B 0x40000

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
        ApproachLinear(mAngle.y, angleToPlayer, 0x180);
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

daKpFrState sKpFrStates[2] = {
    {&daKpFr_c::InitChase, &daKpFr_c::Chase},
    {&daKpFr_c::InitEaten, &daKpFr_c::Eaten},
};
