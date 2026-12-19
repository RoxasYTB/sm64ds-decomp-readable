enum daBakubaku_c_AssetId {
    ASSET_BAKUBAKU_BMD = 0x0295,
    ASSET_BAKUBAKU_ATTACK_BCA = 0x0296,
    ASSET_BAKUBAKU_SWIM_BCA = 0x0297
};

#include "game/game_common.h"
#include "game/actors/enemy/bubba.h"
#include "game/actor/spawn_params.h"
#include "game/player/player_actor.h"
#include "engine/file/shared_file_ref.h"
#include "engine/math/course_random.h"
#include "engine/math/approach_helpers.h"
#include "nitro/fx/fx_types.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "audio/sound_ids.h"

#define MFLAG_CLIP_BEHAVIOR 0x1
#define MFLAG_CLIP_RENDER 0x2
#define MFLAG_YOSHI_MOUTH_B 0x40000

enum {
    kCcCharMove = 0x2,
    kCcCharProjectile = 0x4,
    kCcMega = 0x10,
    kCcEnemy = 0x200000
};

enum { kPlayerActorId = 0xbf };

#define BAKU_KILL_MODE 3
#define BAKU_POS_SHIFT 3
#define BAKU_SHADOW_ALPHA 0xf
#define BAKU_ANG_STEP_SHIFT 0xc
#define BAKU_WANDER_TIME_MIN 50
#define BAKU_PAUSE_TIME_MIN 20
#define BAKU_RETURN_TIME 40
#define BAKU_TURN_STEP 0x100
#define BAKU_CHASE_TURN_STEP 0x200
#define BAKU_CHASE_TIME 300
#define BAKU_CHASE_COOLDOWN 100
#define BAKU_LUNGE_END 5
#define BAKU_LUNGE_SPLASH 4
#define BAKU_MOUTH_OPEN_FROM 0x14
#define BAKU_MOUTH_OPEN_TO 0x3c

extern ModelFile gBakubakuModelFile;
extern AnimFile gBakubakuSwimAnimationFile;
extern AnimFile gBakubakuAttackAnimationFile;
extern daBakubaku_c::State sWanderState;
extern daBakubaku_c::State sBakubakuPauseState;
extern daBakubaku_c::State sChaseState;
extern daBakubaku_c::State sSurfaceState;
extern daBakubaku_c::State sDiveState;
extern s32 gWaterHeight;

extern VecFx32 sBakubakuBodyOffset;
extern VecFx32 sBakubakuHeadOffset;

extern "C" int AngleDiff(int a, int b);

void PlayBank3SoundAtPosition(unsigned int a, const Vector3 *p);

static inline int IsPlayerActor(dActor_c *actor) {
    return actor->actorID == kPlayerActorId;
}

static inline int IsInYoshiMouth(dActor_c *actor) {
    return (actor->mFlags & MFLAG_YOSHI_MOUTH_B) != 0;
}

daBakubaku_c *daBakubaku_c_classInit() {
    return new daBakubaku_c();
}

SpawnInfo<daBakubaku_c> g_profile_BAKUBAKU = {
    daBakubaku_c_classInit,
    0x00e4,
    0x0052,
    3,
    0,
    0x003e8000,
    0x01000000,
    0x01000000,
};

int daBakubaku_c::OnAimedAtWithEgg()
{
    return 0xa0000;
}

s32 daBakubaku_c::InitResources()
{
    Vector3 bodyOffset;
    Vector3 headOffset;
    void *f;

    f = dExtSimpleModel_c::LoadFile(gBakubakuModelFile);
    mAnmModel.SetFile((BMD_File *)f, 1, -1);
    mShadowModel.InitCylinder();
    dExtFrameCtrl_c::LoadFile(gBakubakuSwimAnimationFile);
    dExtFrameCtrl_c::LoadFile(gBakubakuAttackAnimationFile);

    bodyOffset.x = sBakubakuBodyOffset.x;
    bodyOffset.y = sBakubakuBodyOffset.y;
    bodyOffset.z = sBakubakuBodyOffset.z;
    mBodyClsn.Init(this, bodyOffset, FX32_CONST(100), FX32_CONST(100), kCcEnemy | kCcCharProjectile, kCcMega);

    headOffset.x = sBakubakuHeadOffset.x;
    headOffset.y = sBakubakuHeadOffset.y;
    headOffset.z = sBakubakuHeadOffset.z;
    mHeadClsn.Init(this, headOffset, FX32_CONST(100), FX32_CONST(140), kCcEnemy | kCcCharProjectile, 0);

    mSpawnPos.x = mPos.x;
    mSpawnPos.y = mPos.y;
    mSpawnPos.z = mPos.z;

    mWithMeshClsn.Init(this, FX32_CONST(100), 0, 0, 0);

    mTerminalVelocity = -FX32_CONST(30);
    mAnmModel.SetAnim((BCA_File *)gBakubakuSwimAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    mAnmModel.speed = FX32_ONE;

    SetState(&sWanderState);
    return 1;
}

s32 daBakubaku_c::Behavior()
{
    if (UpdateKillByInvincibleChar(mWithMeshClsn, mAnmModel, BAKU_KILL_MODE) != 0)
        return 1;

    DecIfAbove0_Short(&mStateTimer);
    DecIfAbove0_Short(&mChaseCooldown);

    State *state = mState;
    if (state->main != 0)
        (this->*(state->main))();

    mAngle.x = mPrevAngle.x;
    mAngle.y = mPrevAngle.y;
    mAngle.z = mPrevAngle.z;
    UpdatePos(&mBodyClsn);
    UpdateWMClsn(mWithMeshClsn, 0);
    UpdateModelMatrix();

    if (mState != &sChaseState) {
        mAnmModel.speed = FX32_ONE;
    } else {
        mAnmModel.speed = FX32_CONST(2);
    }

    mAnmModel.Advance();
    HandleCylinderHit();
    mBodyClsn.Clear();
    mHeadClsn.Clear();

    daPly_c *p = ClosestPlayer();
    if (p != 0 && p->mIsVanish == 0) {
        mBodyClsn.Update();
        mHeadClsn.Update();
    }

    return 1;
}

s32 daBakubaku_c::Render()
{
    if (IsInYoshiMouth(this))
        return 1;
    mAnmModel.Render(0);
    return 1;
}

void daBakubaku_c::OnPendingDestroy()
{
}

s32 daBakubaku_c::CleanupResources()
{
    gBakubakuModelFile.Release();
    gBakubakuSwimAnimationFile.Release();
    gBakubakuAttackAnimationFile.Release();
    return 1;
}

void daBakubaku_c::UpdateModelMatrix() {
    Vector3 v;
    Vec3_Asr(&v, &mPos, BAKU_POS_SHIFT);
    Matrix4x3_FromTranslation(&gScratchMtx, v.x, v.y, v.z);
    Matrix4x3_ApplyInPlaceToRotationXYZExt(&gScratchMtx, mAngle.x, mAngle.y, mAngle.z);
    mAnmModel.mat4x3 = gScratchMtx;
    Matrix4x3_FromTranslation(&gScratchMtx, mPos.x >> 3, (mPos.y - FX32_CONST(90)) >> 3, mPos.z >> 3);
    mShadowMat = gScratchMtx;
    DropShadowRadHeight(mShadowModel, mShadowMat, FX32_CONST(250), FX32_CONST(600), BAKU_SHADOW_ALPHA);
}

int daBakubaku_c::SetState(void *pv) {
    State *p = (State *)pv;
    mState = p;
    StateFn *q = (StateFn *)mState;
    if (*q == 0) return 1;
    return (this->*(*q))();
}

int daBakubaku_c::EnterWander() {
    unsigned int r = RandomIntInternal(&gActorRng.value);
    mAngTarget = ((r >> 8) & 0xf) << BAKU_ANG_STEP_SHIFT;
    r = RandomIntInternal(&gActorRng.value);
    mStateTimer = ((r >> 8) & 0x3f) + BAKU_WANDER_TIME_MIN;
    mAnmModel.speed = FX32_ONE;
    return 1;
}

int daBakubaku_c::ExecuteWander() {
    Vector3 in;
    Vector3 out;
    short ang;

    ApproachLinear(mHorzSpeed, FX32_CONST(5), FX32_CONST(0.2));
    if (ShouldReturnHome() == 1) {
        mStateTimer = BAKU_RETURN_TIME;
        mChaseCooldown = BAKU_RETURN_TIME;
        ang = Vec3_HorzAngle(&mPos, &mSpawnPos);
        mAngTarget = ang;
    }
    ApproachLinear(mPrevAngle.y, mAngTarget, BAKU_TURN_STEP);
    ang = Vec3_VertAngle(&mPos, &mSpawnPos);
    ApproachLinear(mPrevAngle.x, ang, BAKU_TURN_STEP);
    in.z = 0;
    in.z = FX32_CONST(5);
    in.x = 0;
    in.y = 0;
    out.x = 0;
    out.y = 0;
    out.z = 0;
    Matrix4x3_FromRotationY(&gScratchMtx, mAngle.y);
    Matrix4x3_ApplyInPlaceToRotationX(&gScratchMtx, mAngle.x);
    MTX_MultVec43(&in, &gScratchMtx, &out);
    mSpeed.y = out.y;
    if (FindChaseTarget() == 1) {
        SetState(&sChaseState);
        return 1;
    }
    if (mStateTimer == 0) {
        unsigned int r = RandomIntInternal(&gActorRng.value);
        if (((r >> 8) & 3) == 0 ) {
            SetState(&sBakubakuPauseState);
        } else {
            SetState(&sWanderState);
        }
    }
    return 1;
}

int daBakubaku_c::EnterPause() {
    unsigned int r = RandomIntInternal(&gActorRng.value);
    mStateTimer = ((r >> 8) & 0x1f) + BAKU_PAUSE_TIME_MIN;
    mAnmModel.speed = FX32_ONE;
    mSpeed.x = 0;
    mSpeed.y = 0;
    mSpeed.z = 0;
    return 1;
}

int daBakubaku_c::ExecutePause() {
    if (FindChaseTarget() == 1) {
        SetState(&sChaseState);
        return 1;
    }
    if (mStateTimer == 0)
        SetState(&sWanderState);
    return 1;
}

int daBakubaku_c::EnterChase() {
    mStateTimer = BAKU_CHASE_TIME;
    mAnmModel.speed = FX32_CONST(2);
    mHorzSpeed = FX32_CONST(10);
    return 1;
}

int daBakubaku_c::ExecuteChase() {
    if (mStateTimer == 0 || ShouldReturnHome() == 1 || FindChaseTarget() == 0) {
        mAnmModel.SetAnim((BCA_File *)gBakubakuSwimAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
        mChaseCooldown = BAKU_CHASE_COOLDOWN;
        SetState(&sWanderState);
        return 1;
    }

    mAngTarget = Vec3_HorzAngle(&mPos, &mTargetPos);
    unsigned int r = RandomIntInternal(&gActorRng.value);
    int s5 = (int)(((r >> 8) & 3) << 0x1c) >> 0x10;
    ApproachLinear(mPrevAngle.y, mAngTarget, BAKU_CHASE_TURN_STEP);
    if (Vec3_HorzDist(&mPos, &mTargetPos) < FX32_CONST(600)) {
        int d = AngleDiff(mAngle.y, mAngTarget);
        if (d < (short)(s5 + BAKU_CHASE_TURN_STEP)) {
            mAngTarget = Vec3_VertAngle(&mPos, &mTargetPos);
            mFlags = 0;
            mAnmModel.speed = FX32_ONE;
            mDiveStartY = mPos.y;
            mStateTimer = 0;
            mHorzSpeed = FX32_CONST(20);
            mUnusedFlag = 0;
            mAnmModel.SetAnim((BCA_File *)gBakubakuAttackAnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
            if (mAngTarget > 0)
                SetState(&sSurfaceState);
            else
                SetState(&sDiveState);
            return 1;
        }
    }
    return 1;
}

int daBakubaku_c::EnterDive() {
    mAngTarget = DEG(-90);
    mBodyClsn.flags |= kCcCharMove;
    mHeadClsn.flags |= kCcCharMove;
    mMouthOpen = 0;
    mHorzSpeed = FX32_CONST(10);
    mLungePhase = 0;
    return 1;
}

int daBakubaku_c::ExecuteDive() {
    s16 speed;
    speed = DEG(67.5);
    if (gWaterHeight - FX32_CONST(100) > mPos.y)
        speed = 0;
    if (mLungePhase == 0) {
        if (gWaterHeight > mPos.y) {
            if (mAngTarget > 0)
                mLungePhase = 1;
        }
    }
    if (mLungePhase > 0 && mLungePhase < BAKU_LUNGE_END) {
        mLungePhase++;
        if (mLungePhase == BAKU_LUNGE_SPLASH) {
            Vector3 splashPosition;
            Vector3 forwardOffset;
            Vector3 rotatedOffset;
            splashPosition.x = mPos.x;
            splashPosition.y = mPos.y;
            splashPosition.z = mPos.z;
            forwardOffset.z = 0;
            forwardOffset.x = 0;
            forwardOffset.y = 0;
            rotatedOffset.x = 0;
            rotatedOffset.y = 0;
            rotatedOffset.z = 0;
            forwardOffset.z = FX32_CONST(160);
            Matrix4x3_FromRotationY(&gScratchMtx, mAngle.y);
            MTX_MultVec43(&forwardOffset, &gScratchMtx, &rotatedOffset);
            splashPosition.x += rotatedOffset.x;
            splashPosition.z += rotatedOffset.z;
            Particle::System::NewFitWaterRaised(0, kPtclMegaWaterEntrySurface, splashPosition.x,
                                                splashPosition.y, splashPosition.z, 0);
            mSplashParticle = Particle::System::NewCheckWaterRipple(
                mSplashParticle, kPtclMegaSplash, splashPosition.x, gWaterHeight, splashPosition.z,
                0);
            splashPosition.y += FX32_CONST(75);
            Particle::System::NewFitWaterRaised(0, kPtclMegaWaterEntryRaised, splashPosition.x,
                                                splashPosition.y, splashPosition.z, 0);
        }
    }

    if (ShouldReturnHome() == 1 || FindChaseTarget() == 0) {
        speed = 0;
        mHorzSpeed = 0;
        mSpeed.x = 0;
        mSpeed.y = 0;
        mSpeed.z = 0;
    } else {
        Vector3 in2;
        Vector3 out2;
        in2.z = 0;
        in2.z = FX32_CONST(20);
        in2.x = 0;
        in2.y = 0;
        out2.x = 0;
        out2.y = 0;
        out2.z = 0;
        Matrix4x3_FromRotationY(&gScratchMtx, mAngle.y);
        Matrix4x3_ApplyInPlaceToRotationX(&gScratchMtx, mAngle.x);
        MTX_MultVec43(&in2, &gScratchMtx, &out2);
        mSpeed.y = out2.y;
    }
    ApproachLinear(mAngTarget, speed, BAKU_CHASE_TURN_STEP);
    ApproachLinear(mPrevAngle.x, mAngTarget, BAKU_CHASE_TURN_STEP);
    if (mAnmModel.Finished() != 0) {
        mMouthOpen = 0;
        if (speed == 0) {
            s16 a = mPrevAngle.x;
            if (a < 0) a = -a;
            if (a < BAKU_TURN_STEP) {
                mChaseCooldown = BAKU_CHASE_COOLDOWN;
                mAngTarget = mAngle.y;
                mFlags = MFLAG_CLIP_BEHAVIOR | MFLAG_CLIP_RENDER;
                mBodyClsn.flags &= ~kCcCharMove;
                mHeadClsn.flags &= ~kCcCharMove;
                mAnmModel.SetAnim((BCA_File *)gBakubakuSwimAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
                SetState(&sWanderState);
                return 1;
            }
        }
    } else {
        unsigned int t = (unsigned int)(mAnmModel.currFrame << 4) >> 0x10;
        if (t > BAKU_MOUTH_OPEN_FROM && t < BAKU_MOUTH_OPEN_TO)
            mMouthOpen = 1;
        else
            mMouthOpen = 0;
    }
    return 1;
}

int daBakubaku_c::EnterSurface() {
    mLungePhase = 0;
    mMouthOpen = 0;
    mHorzSpeed = FX32_CONST(10);
    return 1;
}

int daBakubaku_c::ExecuteSurface() {
    daPly_c *r5 = ClosestPlayer();
    if (r5 == 0)
        return 1;

    if (ShouldReturnHome() == 1 || FindChaseTarget() == 0) {
        mHorzSpeed = 0;
        mSpeed.x = 0;
        mSpeed.y = 0;
        mSpeed.z = 0;
    } else {
        Vector3 in;
        Vector3 out;
        in.z = 0;
        in.z = FX32_CONST(20);
        in.x = 0;
        in.y = 0;
        out.x = 0;
        out.y = 0;
        out.z = 0;
        Matrix4x3_FromRotationY(&gScratchMtx, mAngle.y);
        Matrix4x3_ApplyInPlaceToRotationX(&gScratchMtx, mAngle.x);
        MTX_MultVec43(&in, &gScratchMtx, &out);
        mSpeed.y = out.y;
    }

    if (mLungePhase != 0 || mAnmModel.Finished() != 0) {
        ApproachLinear(mPrevAngle.x, 0, BAKU_CHASE_TURN_STEP);
        mLungePhase = 1;
        mMouthOpen = 0;
        if (AngleDiff(mPrevAngle.x, 0) < DEG(2.8125)) {
            mPrevAngle.x = 0;
            mChaseCooldown = BAKU_CHASE_COOLDOWN;
            mAngTarget = mAngle.y;
            mFlags = MFLAG_CLIP_BEHAVIOR | MFLAG_CLIP_RENDER;
            mAnmModel.SetAnim((BCA_File *)gBakubakuSwimAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
            SetState(&sWanderState);
        }
    } else {
        Vector3 vec;
        unsigned int n;
        const s32 *playerPos = &r5->mPos.x;
        vec.x = playerPos[0];
        vec.y = playerPos[1];
        vec.z = playerPos[2];
        if (gWaterHeight > mPos.y) {
            ApproachLinear(mPrevAngle.x, 0, BAKU_CHASE_TURN_STEP);
        } else {
            ApproachLinear(mPrevAngle.x, Vec3_VertAngle(&mPos, &vec), BAKU_CHASE_TURN_STEP);
        }
        n = (unsigned int)(mAnmModel.currFrame << 4) >> 0x10;
        if (n > BAKU_MOUTH_OPEN_FROM && n < BAKU_MOUTH_OPEN_TO)
            mMouthOpen = 1;
        else
            mMouthOpen = 0;
    }
    return 1;
}

void daBakubaku_c::HandleCylinderHit() {
    Vector3 v1;
    v1.x = sBakubakuBodyOffset.x;
    v1.y = sBakubakuBodyOffset.y;
    v1.z = sBakubakuBodyOffset.z;
    mBodyClsn.SetPosRelativeToActor(v1);

    u32 id1 = mBodyClsn.otherOwner;
    if (id1 != 0) {
        dActor_c *actor = dActor_c::FindWithID(id1);
        if (IsPlayerActor(actor)) {
            daPly_c *f = static_cast<daPly_c *>(actor);
            if (f->mIsVanish != 0) return;
            if (mBodyClsn.hitFlags & kCcMega) {
                SpawnMegaCharParticles(*f, 0);
                PoofDust();
                f->IncMegaKillCount();
                PlayBank3SoundAtPosition(NCS_SE_SCT_HIT_LARGE, &mCamSpacePos);
                KillAndTrackInDeathTable();
                return;
            }
            if (mMouthOpen != 0) {
                if (f->EatenByBubba(this) == 1) {
                    PlayBank3SoundAtPosition(NCS_SE_SCT_PAK_BITE, &mCamSpacePos);
                    return;
                }
            }
        }
    }

    Vector3 v2;
    v2.x = sBakubakuHeadOffset.x;
    v2.y = sBakubakuHeadOffset.y;
    v2.z = sBakubakuHeadOffset.z;
    mHeadClsn.SetPosRelativeToActor(v2);

    u32 id2 = mHeadClsn.otherOwner;
    if (id2 == 0) return;
    dActor_c *actor2 = dActor_c::FindWithID(id2);
    if (!IsPlayerActor(actor2))
        return;
    daPly_c *f2 = static_cast<daPly_c *>(actor2);

    if (mHeadClsn.hitFlags & kCcMega) {
        SpawnMegaCharParticles(*f2, 0);
        PoofDust();
        f2->IncMegaKillCount();
        KillAndTrackInDeathTable();
        return;
    }

    if (mState == &sDiveState) return;
    if (mState == &sSurfaceState) return;

    Vector3 hv;
    hv.x = mPos.x;
    hv.y = mPos.y;
    hv.z = mPos.z;
    f2->Hurt(hv, 2, FX32_CONST(12), 1, 0, 1);
}

int daBakubaku_c::ShouldReturnHome() {
    if (ClosestPlayer() == 0) return 1;
    if (mWithMeshClsn.IsOnWall() != 0
        || mWithMeshClsn.IsOnGround() != 0)
        return 1;
    if (Vec3_HorzDist(&mSpawnPos, &mPos) > FX32_CONST(1200))
        return 1;
    if (mState != &sDiveState) {
        if (gWaterHeight < mPos.y)
            return 1;
    }
    return 0;
}

int daBakubaku_c::FindChaseTarget() {
    daPly_c *pl = ClosestPlayer();
    const Vector3 *s;
    void *t;
    int d;
    if (pl == 0 || mChaseCooldown != 0)
        return 0;
    s = &pl->mPos;
    mTargetPos.x = s->x;
    mTargetPos.y = s->y;
    mTargetPos.z = s->z;
    t = mState;
    if (t != &sDiveState && t != &sSurfaceState) {
        if (pl->mIsUnderwater == 0)
            return 0;
    }
    d = pl->mGroundY - gWaterHeight;
    if (d < 0) d = -d;
    if (d < FX32_CONST(180))
        return 0;
    if (t != &sDiveState && t != &sSurfaceState) {
        if (Vec3_HorzDist(&mSpawnPos, &mTargetPos) > FX32_CONST(1200))
            return 0;
    }
    return 1;
}

ModelFile gBakubakuModelFile(ASSET_BAKUBAKU_BMD);
AnimFile gBakubakuSwimAnimationFile(ASSET_BAKUBAKU_SWIM_BCA);
AnimFile gBakubakuAttackAnimationFile(ASSET_BAKUBAKU_ATTACK_BCA);
daBakubaku_c::State sWanderState = {&daBakubaku_c::EnterWander,
                                           &daBakubaku_c::ExecuteWander};
daBakubaku_c::State sBakubakuPauseState = {&daBakubaku_c::EnterPause, &daBakubaku_c::ExecutePause};
daBakubaku_c::State sChaseState = {&daBakubaku_c::EnterChase, &daBakubaku_c::ExecuteChase};
daBakubaku_c::State sDiveState = {&daBakubaku_c::EnterDive, &daBakubaku_c::ExecuteDive};
daBakubaku_c::State sSurfaceState = {&daBakubaku_c::EnterSurface,
                                           &daBakubaku_c::ExecuteSurface};
VecFx32 sBakubakuBodyOffset = {0, -0x28000, 0x58000};
VecFx32 sBakubakuHeadOffset = {0, -0x30000, -0x20000};
