#pragma defer_codegen off

#include "base_types.h"
#include "game/game_mode.h"
#include "msl/msl_core.h"
#include "game/game_common.h"
#include "game/actors/item/extra_life_mushroom.h"
#include "engine/collision/terrain_query_actor.h"
#include "engine/collision/terrain_query_ground.h"
#include "game/player/player_actor.h"
#include "audio/sound_player.h"
#include "engine/file/shared_file_ref.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/math/approach_helpers.h"
#include "engine/particle/particle_engine.h"
#include "nitro/fx/fx_coprocessor.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "game/stage/area_ids.h"

#define STATE_START 0
#define STATE_MOVE 1
#define STATE_STOPPED 2
#define STATE_POP_OUT 3

#define MFLAG_YOSHI_MOUTH_B 0x40000

#define ONEUP_PARAM_MASK 0xf
#define ONEUP_UNLOCK_SHIFT 4
#define ONEUP_POS_SHIFT 3
#define ONEUP_SLIDE_FACTOR 0xa
#define ONEUP_BOUNCE_DIV 10
#define ONEUP_FLIGHT_SPEED 0x1e
#define ONEUP_BLINK_FRAMES 0x28
#define ONEUP_LOGO_PARAM 8
#define ONEUP_SPAWNER_PARAM 0x25
#define ONEUP_LAUNCH_HOP_FRAMES 5
#define ONEUP_SHADOW_SHRINK 0x180
#define ONEUP_SHADOW_ALPHA 0xf
#define ONEUP_HEAL_AMOUNT 0x100
#define ONEUP_SHOW_RANGE 3000
#define ONEUP_WAKE_RANGE 1000
#define ONEUP_STOP_RANGE 5000
#define ONEUP_TIMER_WRAP 0xffff
#define ONEUP_TRAIL_START_FRAME 17
#define ONEUP_LAUNCH_FRAMES 37
#define ONEUP_EXPIRY_DELAY 0x1e
#define ONEUP_MOVE_FRAMES 300

enum {
    ACTOR_ONEUPKINOKO     = 276,
    ACTOR_SCALEUP_KINOKO  = 277,
    ACTOR_OBJ_1UPLOGO     = 331
};

enum {
    SND3_COIN            = 0x11,
    SND3_COIN_UNDERWATER = 0x12,
    SND3_LAUNCH          = 0x68,
    SND3_UNK_69          = 0x69,
    SND3_GIVE_LIFE       = 0x6e
};

enum {
    CC_FLAGS_DISABLED    = 0x1,
    CC_VULN_YOSHI_TONGUE = 0x8000,
    CC_HIT_PLAYER        = 0x400000,
    ACTOR_FLAG_CLIP_TEST = 0x1,
    ACTOR_FLAG_OFF_SCREEN = 0x8
};

enum {
    PTCL_SCALEUP_KINOKO_TRAIL =
        0x108,
    PTCL_TYPE_11_12_CLEANUP = 0xd2
};

void GiveCoins(int, int);

da1up_c::~da1up_c()
{
}

extern unsigned char gGameMode;

static inline int IsVsMode(void) {
    return gGameMode == GAME_MODE_VS;
}

static inline int IsActorID(dActor_c *actor, int id) {
    return actor->actorID == id;
}

static inline int IsOffScreen(dActor_c *actor) {
    return (actor->mFlags & ACTOR_FLAG_OFF_SCREEN) != 0;
}

void da1up_c::UpdateTrailEffect() {
    unsigned int effectID = 0;
    if (IsActorID(this, ACTOR_SCALEUP_KINOKO))
        effectID = PTCL_SCALEUP_KINOKO_TRAIL;

    if (IsOffScreen(this)) {
        if (!IsVsMode())
            return;
    }

    Vector3 pos = mPos;
    pos.y += FX32_CONST(30);
    mParticleID = Particle::System::New(mParticleID, effectID, pos.x, pos.y, pos.z, 0, 0);
}

void da1up_c::OpenToYoshiTongue() {
    mdCcAc_c.vulnFlags |= CC_VULN_YOSHI_TONGUE;
}

void da1up_c::UpdatePhysics() {
    UpdatePosWithHorzSpeedAndAng();
    if (mWithMeshClsn.IsOnGround()) {
        mSpeed.x += mFloorNormal.x * ONEUP_SLIDE_FACTOR;
        mSpeed.z += mFloorNormal.z * ONEUP_SLIDE_FACTOR;
        if (mWithMeshClsn.JustHitGround()) {
            mSpeed.y = -(mSpeed.y << 2) / ONEUP_BOUNCE_DIV;
        } else {
            mSpeed.y = 0;
        }
        if (Vec3_HorzLen(&mSpeed) > mHorzSpeed) {
            mHorzSpeed = Vec3_HorzLen(&mSpeed);
            if (mHorzSpeed >= FX32_CONST(15)) mHorzSpeed = FX32_CONST(15);
        }
    }
    UpdatePosWithOnlySpeed(&mdCcAc_c);
    UpdateWMClsn(mWithMeshClsn, 0);
    if (!mWithMeshClsn.IsOnWall()) return;
    mPrevAngle.y = ReflectAngle(mWallNormal.x, mWallNormal.z, mPrevAngle.y);
}

void da1up_c::SteerTowardPlayer() {
    daPly_c *p = ClosestPlayer();
    if(p != 0){
        Vector3 diff;
        Vector3 ppos;
        const Vector3 *s = &p->mPos;
        ppos.x = s->x;
        ppos.y = s->y;
        ppos.z = s->z;
        diff.x = ppos.x - mPos.x;
        if (p->IsHangingFromLedge() != 0)
            diff.y = ppos.y - mPos.y - FX32_CONST(80);
        else
            diff.y = ppos.y - mPos.y + FX32_CONST(120);
        diff.z = ppos.z - mPos.z;
        int len = Vec3_HorzLen(&diff);
        short pitch = cstd::atan2(len, diff.y);
        short yaw = Vec3_HorzAngle(&mPos, &ppos);
        ApproachLinear(mPrevAngle.y, yaw, DEG(22.5));
        ApproachLinear(mPrevAngle.x, pitch, DEG(22.5));
        mSpeed.y = FX_CosIdx((u16)mPrevAngle.x >> 4) * ONEUP_FLIGHT_SPEED;
        mHorzSpeed = FX_SinIdx((u16)mPrevAngle.x >> 4) * ONEUP_FLIGHT_SPEED;
    }
    CollectOnTouch();
}

daPly_c *da1up_c::GetTouchingPlayer() {
    daPly_c *r = 0;
    unsigned int id = mdCcAc_c.otherOwner;
    if (id && (r = (daPly_c *)dActor_c::FindWithID(id)) && (mdCcAc_c.hitFlags & CC_HIT_PLAYER))
        return r;
    return 0;
}

void da1up_c::UpdateShown(int range) {
    mShown = IsPlayerInRange(range);
    if (mShown == 0)
        return;
    OpenToYoshiTongue();
}

int da1up_c::UpdateExpiryCountdown(int n) {
    int v = mStateFrames;
    if (v < n)
        return 0;
    if (v < n + ONEUP_BLINK_FRAMES) {
        mBlinkOn = (v & 1) != 0;
    } else {
        KillAndTrackInDeathTable();
        return 1;
    }
    return 0;
}

extern "C" {
void GiveLives(int count);
}

void da1up_c::OnTurnIntoEgg(daPly_c &player) {
    if (mMushroomType == MUSHROOM_SPIN_TRIGGER_FOR_5) {
        return UnlockTargetAndRemove(MUSHROOM_HIDDEN_FLEE, &player);
    }
    if (mMushroomType == MUSHROOM_SPIN_TRIGGER_FOR_7) {
        return UnlockTargetAndRemove(MUSHROOM_HIDDEN_CHASE, &player);
    }
    unsigned isMatch = (actorID == ACTOR_ONEUPKINOKO);
    if (isMatch) {
        Vector3 vec;
        Sound::PlayBank3(SND3_GIVE_LIFE, mCamSpacePos);
        GiveLives(1);
        vec.x = mPos.x;
        vec.y = mPos.y;
        vec.z = mPos.z;
        vec.y += FX32_CONST(180);
        Spawn(ACTOR_OBJ_1UPLOGO, ONEUP_LOGO_PARAM, vec, 0, mAreaId, -1);
        KillAndTrackInDeathTable();
    } else {
        player.InitMega();
        KillAndTrackInDeathTable();
    }
}

s32 da1up_c::OnYoshiTryEat()
{
    return YOSHI_EAT_SWALLOW;
}

void da1up_c::CollectOnTouch() {
    daPly_c *r = GetTouchingPlayer();
    if (r == 0)
        return;

    unsigned short h = actorID;
    unsigned is115 = (h == ACTOR_SCALEUP_KINOKO);
    if (is115) {
        r->InitMega();
    } else {
        unsigned is114 = (h == ACTOR_ONEUPKINOKO);
        if (is114) {
            struct Vector3 vec;
            Sound::PlayBank3(SND3_GIVE_LIFE, mCamSpacePos);
            GiveLives(1);
            vec.x = mPos.x;
            vec.y = mPos.y;
            vec.z = mPos.z;
            vec.y += FX32_CONST(180);
            dActor_c::Spawn(
                ACTOR_OBJ_1UPLOGO, ONEUP_LOGO_PARAM, vec, 0, mAreaId, -1);
        }
    }
    KillAndTrackInDeathTable();
}

void da1up_c::UpdateLaunchArc() {
    if (mStateTimer < ONEUP_LAUNCH_HOP_FRAMES) {
        mSpeed.y = FX32_CONST(40);
        return;
    }

    mPrevAngle.x -= DEG(22.5);

    mSpeed.y = FX_CosIdx((u16)mPrevAngle.x >> 4) * ONEUP_FLIGHT_SPEED + FX32_CONST(2);
    mHorzSpeed = FX_SinIdx((u16)mPrevAngle.x >> 4) * -ONEUP_FLIGHT_SPEED;
}

void da1up_c::UpdateModelAndShadow() {
    int depth;
    int radius;
    struct Vector3 v2;
    struct Vector3 v1;

    if ((unsigned)(mMushroomType - MUSHROOM_SPIN_TRIGGER_FOR_5) <= 1) {
        Matrix4x3_FromRotationY(&mModel.mat4x3, mAngle.y);
        mModel.mat4x3.t.x = mPos.x >> 3;
        mModel.mat4x3.t.y = mPos.y >> 3;
        mModel.mat4x3.t.z = mPos.z >> 3;
    } else {
        Vec3_Asr(&v1, &mPos, ONEUP_POS_SHIFT);
        Matrix4x3_FromTranslation(&mModel.mat4x3, v1.x, v1.y, v1.z);
    }

    if (mShown == 0) return;

    if ((unsigned)(mMushroomType - MUSHROOM_SPIN_TRIGGER_FOR_5) <= 1) {
        radius = FX32_CONST(80);
        depth = FX32_CONST(80);
    } else if (!mWithMeshClsn.IsOnGround()) {
        int y = mPos.y;
        int z = mPos.z;
        int adjustedY;
        int x = mPos.x;
        adjustedY = y + FX32_CONST(40);
        v2.x = x;
        v2.y = adjustedY;
        v2.z = z;
        dBgCh_Gnd rg;
        rg.SetObjAndPos(v2, 0);
        depth = v2.y;
        if (rg.DetectClsn()) {
            depth = rg.clsnY;
        }
        depth = mPos.y - depth;
        if (depth <= FX32_ONE) depth = FX32_ONE;
        radius = (mdCcAc_c.radius - FX32_CONST(10)) * 2 - FX_MUL(depth, ONEUP_SHADOW_SHRINK);
        if (radius < FX32_CONST(10)) radius = FX32_CONST(10);
        depth += FX32_CONST(60);
    } else {
        depth = FX32_CONST(60);
        radius = (mdCcAc_c.radius - FX32_CONST(10)) * 2;
    }

    DropShadowRadHeight(mShadowModel, mModel.mat4x3, radius, depth, ONEUP_SHADOW_ALPHA);
}

void da1up_c::UnlockTargetAndRemove(int target, daPly_c *player) {
    daPly_c *p = player;
    dActor_c* found = 0;
    for (;;) {
        found = dActor_c::FindWithActorID(actorID, found);
        if (found == 0)
            break;
        if (target == ((da1up_c*)found)->mMushroomType) {
            ((da1up_c*)found)->mUnlockCount--;
            break;
        }
    }
    if ((unsigned int)(mMushroomType - MUSHROOM_SPIN_TRIGGER_FOR_5) <= 1) {
        GiveCoins(p->mPlayerNo, 1);
        p->Heal(ONEUP_HEAL_AMOUNT);
        if (p->mIsUnderwater)
            Sound::PlayBank3(SND3_COIN_UNDERWATER, mCamSpacePos);
        else
            Sound::PlayBank3(SND3_COIN, mCamSpacePos);
    }
    KillAndTrackInDeathTable();
}

void da1up_c::UpdateFallThenWait() {
    UpdatePhysics();
    switch (mState) {
    case STATE_START:
        Sound::PlayBank3(SND3_UNK_69, mCamSpacePos);
        mState += 1;
        break;
    case STATE_MOVE:
        if (mWithMeshClsn.IsOnGround() != 0) {
            mdCcAc_c.flags &= ~CC_FLAGS_DISABLED;
            mState += 1;
        }
        break;
    case STATE_STOPPED:
        CollectOnTouch();
        break;
    }
    UpdateShown(ONEUP_SHOW_RANGE);
    UpdateTrailEffect();
}

void da1up_c::UpdateRiseThenPopOut() {
    mShown = 1;
    if (mPos.y >= mSpawnPos.y + FX32_CONST(100))
        return;
    mPos.y += FX32_CONST(5);
    if (mPos.y < mSpawnPos.y + FX32_CONST(100))
        return;
    mPos.y = mSpawnPos.y + FX32_CONST(100);
    mMushroomType = MUSHROOM_POP_OUT_DRIFT;
    mState = STATE_START;
    mStateTimer = ONEUP_TIMER_WRAP;
    mStateFrames = ONEUP_TIMER_WRAP;
}

void da1up_c::UpdateSpawner() {
    struct Vector3 vec;

    vec.x = mSpawnPos.x;
    vec.y = mSpawnPos.y;
    vec.z = mSpawnPos.z;
    vec.y = mSpawnPos.y + FX32_CONST(50);
    dActor_c::Spawn(
        actorID, ONEUP_SPAWNER_PARAM, vec, 0, mAreaId, -1);

    vec.y = mSpawnPos.y;
    vec.x = mSpawnPos.x - FX32_CONST(500);
    dActor_c::Spawn(
        actorID, MUSHROOM_SPIN_TRIGGER_FOR_5, vec, 0, mAreaId, -1);

    vec.x = mSpawnPos.x + FX32_CONST(500);
    dActor_c::Spawn(
        actorID, MUSHROOM_SPIN_TRIGGER_FOR_5, vec, 0, mAreaId, -1);

    KillAndTrackInDeathTable();
}

void da1up_c::UpdateSpinTriggerFor7() {
    mAngle.y += DEG(16.875);
    UpdateTriggerFor7();
}

void da1up_c::UpdateTriggerFor7() {
    daPly_c *r = GetTouchingPlayer();
    if (!r)
        return;
    UnlockTargetAndRemove(MUSHROOM_HIDDEN_CHASE, r);
}

void da1up_c::UpdateHiddenChase() {
    switch (mState) {
    case STATE_START:
      mShown = 0;
      if (mUnlockCount != 0)
        return;

      mSpeed.y = FX32_CONST(40);
      mState = STATE_POP_OUT;
      mShown = 1;
      OpenToYoshiTongue();
      Sound::PlayBank3(SND3_LAUNCH, mCamSpacePos);
      mFlags &= ~ACTOR_FLAG_CLIP_TEST;
      return;

    case STATE_MOVE:
        SteerTowardPlayer();
        UpdatePhysics();
        return;

    case STATE_POP_OUT:
        UpdatePhysics();
        if (mStateTimer > ONEUP_TRAIL_START_FRAME)
            UpdateTrailEffect();
        UpdateLaunchArc();
        if (mStateTimer != ONEUP_LAUNCH_FRAMES)
            return;

        mdCcAc_c.flags &= ~CC_FLAGS_DISABLED;
        mState = STATE_MOVE;
        mVertAccel = 0;
        mHorzSpeed = FX32_CONST(10);
        return;
  }
}

void da1up_c::UpdateSpinTriggerFor5() {
    mAngle.y += DEG(16.875);
    UpdateTriggerFor5();
}

void da1up_c::UpdateTriggerFor5() {
    daPly_c *r = GetTouchingPlayer();
    if (!r)
        return;
    UnlockTargetAndRemove(MUSHROOM_HIDDEN_FLEE, r);
}

void da1up_c::UpdateHiddenFlee() {
    switch (mState) {
    case STATE_START:
        mShown = 0;
        if (mUnlockCount != 0)
            return;
        mSpeed.y = FX32_CONST(40);
        mState = STATE_POP_OUT;
        mShown = 1;
        OpenToYoshiTongue();
        Sound::PlayBank3(SND3_LAUNCH, mCamSpacePos);
        mFlags &= ~ACTOR_FLAG_CLIP_TEST;
        return;
    case STATE_MOVE:
        UpdatePhysics();
        WalkAwayFromPlayer();
        UpdateTrailEffect();
        return;
    case STATE_STOPPED:
        UpdatePhysics();
        CollectOnTouch();
        UpdateExpiryCountdown(ONEUP_EXPIRY_DELAY);
        return;
    case STATE_POP_OUT:
        UpdatePhysics();
        if (mStateTimer > ONEUP_TRAIL_START_FRAME) {
            UpdateTrailEffect();
        }
        UpdateLaunchArc();
        if (mStateTimer != ONEUP_LAUNCH_FRAMES)
            return;
        mdCcAc_c.flags &= ~CC_FLAGS_DISABLED;
        mState = STATE_MOVE;
        mHorzSpeed = FX32_CONST(8);
        return;
    }
}

void da1up_c::UpdateWaitThenFaceAway() {
    switch (mState) {
    case STATE_START:
        if (IsPlayerInRange(ONEUP_WAKE_RANGE)) {
            mSpeed.y = FX32_CONST(40);
            mState = STATE_MOVE;
        }
        break;
    case STATE_MOVE:
        UpdatePhysics();
        WalkAwayFromPlayer();
        UpdateTrailEffect();
        break;
    case STATE_STOPPED:
        UpdatePhysics();
        CollectOnTouch();
        UpdateExpiryCountdown(ONEUP_EXPIRY_DELAY);
        break;
    }
    UpdateShown(ONEUP_SHOW_RANGE);
}

void da1up_c::UpdateStationary() {
    CollectOnTouch();
    UpdateShown(ONEUP_SHOW_RANGE);
}

void da1up_c::AccelerateOnGround() {
    if (mWithMeshClsn.IsOnGround() != 0) {
        mHorzSpeed += FX32_CONST(25);
        mSpeed.y = 0;
    } else {
        int t = FX_MUL(mHorzSpeed, FX32_CONST(0.98));
        mHorzSpeed = FX_Div(t, FX32_ONE);
    }
    if (mHorzSpeed > FX32_CONST(40)) {
        mHorzSpeed = FX32_CONST(40);
    }
    if (IsPlayerInRange(ONEUP_STOP_RANGE) == 0) {
        mState = STATE_STOPPED;
    }
}

void da1up_c::UpdateWaitThenAccelerate() {
    if (mState != STATE_START) {
        Vector3 speed;
        speed.x = mSpeed.x;
        speed.y = mSpeed.y;
        speed.z = mSpeed.z;
        UpdatePhysics();
        mSpeed.x = speed.x;
        mSpeed.z = speed.z;
    }

    switch (mState) {
    case STATE_START:
        UpdateShown(ONEUP_SHOW_RANGE);
        if (IsPlayerInRange(ONEUP_WAKE_RANGE)) {
            mVertAccel = -FX32_CONST(4);
            mState = STATE_MOVE;
        }
        break;
    case STATE_MOVE:
        AccelerateOnGround();
        break;
    case STATE_STOPPED:
        UpdateExpiryCountdown(ONEUP_EXPIRY_DELAY);
        break;
    }

    CollectOnTouch();
    UpdateTrailEffect();
}

void da1up_c::WalkAwayFromPlayer() {
    daPly_c *p = ClosestPlayer();
    if (p) {
        mPrevAngle.y = Vec3_HorzAngle(&mPos, &p->mPos) + DEG(180);
    }
    CollectOnTouch();
    if (mWithMeshClsn.IsOnWall())
        mState = STATE_STOPPED;
    if (IsPlayerInRange(ONEUP_SHOW_RANGE) == 0)
        mState = STATE_STOPPED;
}

void da1up_c::UpdatePopOutFlee() {
    UpdatePhysics();
    switch (mState) {
    case STATE_START:
        if (mStateTimer == 0) {
            Sound::PlayBank3(SND3_LAUNCH, mCamSpacePos);
        }
        UpdateLaunchArc();
        if (mStateTimer == ONEUP_LAUNCH_FRAMES) {
            mdCcAc_c.flags &= ~CC_FLAGS_DISABLED;
            mState = STATE_MOVE;
            mHorzSpeed = FX32_CONST(8);
        }
        break;
    case STATE_MOVE:
        WalkAwayFromPlayer();
        break;
    case STATE_STOPPED:
        UpdateExpiryCountdown(ONEUP_EXPIRY_DELAY);
        CollectOnTouch();
        break;
    }
    UpdateShown(ONEUP_SHOW_RANGE);
    UpdateTrailEffect();
}

void da1up_c::UpdatePopOutDrift() {
    UpdatePhysics();
    switch (mState) {
    case STATE_START:
        if (mStateTimer == 0)
            Sound::PlayBank3(SND3_LAUNCH, mCamSpacePos);
        UpdateLaunchArc();
        if (mStateTimer != ONEUP_LAUNCH_FRAMES)
            break;
        mdCcAc_c.flags &= ~CC_FLAGS_DISABLED;
        mState = STATE_MOVE;
        mHorzSpeed = FX32_CONST(2);
        break;
    case STATE_MOVE:
        if (mStateTimer > ONEUP_MOVE_FRAMES)
            mState = STATE_STOPPED;
        CollectOnTouch();
        break;
    case STATE_STOPPED:
        UpdateExpiryCountdown(ONEUP_EXPIRY_DELAY);
        CollectOnTouch();
        break;
    }
    UpdateShown(ONEUP_SHOW_RANGE);
    UpdateTrailEffect();
}

int IsStarCollectedInCurLevel(int a);

typedef void (da1up_c::*PMF)();

extern PMF s1upStates[14];

int da1up_c::CleanupResources() {
    extern ModelFile gOneUpMushroomModelFile;
    extern ModelFile gScaleUpKinokoModelFile;

    int s = mMushroomType;
    if (s != MUSHROOM_SPIN_TRIGGER_FOR_5 && s != MUSHROOM_SPIN_TRIGGER_FOR_7) {
        if (IsActorID(this, ACTOR_ONEUPKINOKO))
            gOneUpMushroomModelFile.Release();
        else
            gScaleUpKinokoModelFile.Release();
    }
    if ((unsigned int)(mMushroomType - MUSHROOM_SPIN_TRIGGER_FOR_5) <= 1)
        Particle::System::NewSimple(PTCL_TYPE_11_12_CLEANUP, mPos.x, mPos.y + FX32_CONST(40), mPos.z);
    return 1;
}

void da1up_c::OnPendingDestroy()
{
}

static inline int IsInYoshiMouth(dActor_c *actor) {
    return (actor->mFlags & MFLAG_YOSHI_MOUTH_B) != 0;
}

int da1up_c::Render()
{
    if (mShown == 0 || mBlinkOn == 0)
        return 1;
    if (IsInYoshiMouth(this))
        return 1;
    mModel.Render(0);
    return 1;
}

int da1up_c::Behavior()
{
  if(UpdateYoshiEat(mWithMeshClsn) != 0){
      UpdateModelAndShadow();
      mdCcAc_c.Clear();
      return 1;
  }
  mEatingPlayer = 0;
  {
    int old = mState;
    (this->*s1upStates[mMushroomType])();

    ++mStateTimer;
    ++mStateFrames;
    if(old != mState){
        mStateTimer = 0;
        mStateFrames = 0;
    }
  }
  mdCcAc_c.Clear();
  mdCcAc_c.Update();
  UpdateModelAndShadow();
  return 1;
}

extern const unsigned char sCollisionEnabledByType[16] = {0, 0, 1, 1, 1, 0, 1, 0,
                                                      1, 0, 0, 1, 1, 0, 0, 0};
extern const unsigned char sClipTestByType[16] = {0, 0, 0, 1, 0, 0, 1, 0,
                                                      1, 0, 0, 0, 0, 0, 0, 0};

int da1up_c::InitResources() {
    extern ModelFile gCoinYellowPoly32ModelFile;
    extern ModelFile gOneUpMushroomModelFile;
    extern ModelFile gScaleUpKinokoModelFile;
    extern signed char gCurrentSublevel;
    extern unsigned char gCurrentStarId;

    BMD_File* f;
    int isOneUp, isMega;

    mMushroomType = param1 & ONEUP_PARAM_MASK;

    isOneUp = (actorID == ACTOR_ONEUPKINOKO);
    if (isOneUp) {
        if ((unsigned int)(mMushroomType - MUSHROOM_SPIN_TRIGGER_FOR_5) <= 1) {
            if (mModel.SetFile((BMD_File *)gCoinYellowPoly32ModelFile.filePtr, 1, 1) == 0)
                return 0;
        } else {
            f = dExtSimpleModel_c::LoadFile(gOneUpMushroomModelFile);
            if (mModel.SetFile(f, 1, 1) == 0)
                return 0;
        }
    } else {
        if ((unsigned int)(mMushroomType - MUSHROOM_SPIN_TRIGGER_FOR_5) <= 1) {
            if (mModel.SetFile((BMD_File *)gCoinYellowPoly32ModelFile.filePtr, 1, 1) == 0)
                return 0;
        } else {
            f = dExtSimpleModel_c::LoadFile(gScaleUpKinokoModelFile);
            if (mModel.SetFile(f, 1, 1) == 0)
                return 0;
        }
    }

    if (mShadowModel.InitCylinder() == 0)
        return 0;

    if (mMushroomType == MUSHROOM_TRIGGER_FOR_5 || mMushroomType == MUSHROOM_TRIGGER_FOR_7 || (unsigned int)(mMushroomType - MUSHROOM_SPIN_TRIGGER_FOR_5) <= 1) {
        mdCcAc_c.Init(this, FX32_CONST(100), FX32_CONST(64), DCC_CHAR_MOVEMENT | DCC_COLLECTABLE, 0);
        if ((unsigned int)(mMushroomType - MUSHROOM_SPIN_TRIGGER_FOR_5) <= 1) {
            mdCcAc_c.vulnFlags |= CC_VULN_YOSHI_TONGUE;
        }
    } else {
        isMega = (actorID == ACTOR_SCALEUP_KINOKO);
        if (isMega) {
            mdCcAc_c.Init(this, FX32_CONST(65), FX32_CONST(65), DCC_CHAR_MOVEMENT | DCC_COLLECTABLE, 0);
        } else {
            mdCcAc_c.Init(this, FX32_CONST(50), FX32_CONST(50), DCC_CHAR_MOVEMENT | DCC_COLLECTABLE, 0);
        }
    }

    mState = STATE_START;
    if (sCollisionEnabledByType[mMushroomType] == 0) {
        mdCcAc_c.flags |= CC_FLAGS_DISABLED;
    }
    if (sClipTestByType[mMushroomType] == 0) {
        mFlags &= ~ACTOR_FLAG_CLIP_TEST;
    }
    if ((unsigned int)(mMushroomType - MUSHROOM_SPIN_TRIGGER_FOR_5) <= 1) {
        mShown = 1;
    } else {
        mShown = 0;
    }
    mBlinkOn = 1;
    mUnlockCount = (param1 >> ONEUP_UNLOCK_SHIFT) & ONEUP_PARAM_MASK;
    mSpawnPos.x = mPos.x;
    mSpawnPos.y = mPos.y;
    mSpawnPos.z = mPos.z;
    mVertAccel = -FX32_CONST(2);
    mTerminalVelocity = -FX32_CONST(50);
    mWithMeshClsn.Init(this, FX32_CONST(50), FX32_CONST(50), 0, 0);
    mWithMeshClsn.SetLimMovFlag();
    mParticleID = 0;

    if (gCurrentSublevel == SUBLEVEL_BATTAN_KING_MAP && mPos.y == FX32_CONST(3500) && mPos.z == 0 &&
        (gCurrentStarId == 1 || IsStarCollectedInCurLevel(1) == 0)) {
        MarkForDestruction();
        return 0;
    }

    return 1;
}

da1up_c *da1up_c_classInit_SCALEUP_KINOKO() {
    return new da1up_c();
}

da1up_c *da1up_c_classInit_ONEUPKINOKO() {
    return new da1up_c();
}

PMF s1upStates[14] = {
    &da1up_c::UpdatePopOutDrift,
    &da1up_c::UpdatePopOutFlee,
    &da1up_c::UpdateWaitThenAccelerate,
    &da1up_c::UpdateStationary,
    &da1up_c::UpdateWaitThenFaceAway,
    &da1up_c::UpdateHiddenFlee,
    &da1up_c::UpdateTriggerFor5,
    &da1up_c::UpdateHiddenChase,
    &da1up_c::UpdateTriggerFor7,
    &da1up_c::UpdateSpawner,
    &da1up_c::UpdateRiseThenPopOut,
    &da1up_c::UpdateSpinTriggerFor5,
    &da1up_c::UpdateSpinTriggerFor7,
    &da1up_c::UpdateFallThenWait,
};
