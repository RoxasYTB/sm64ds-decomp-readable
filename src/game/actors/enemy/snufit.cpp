#include "game/actors/enemy/snufit.h"
#include "base_types.h"
#include "game/game_common.h"
#include "game/game_decls.h"
#include "engine/file/shared_file_ref.h"
#include "game/player/player_actor.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/math/approach_helpers.h"
#include "game/actor/spawn_params.h"
#include "engine/math/course_random.h"
#include "engine/math/calc.h"

#include "engine/math/matrix_stack.h"
#include "audio/sound_ids.h"
#include "game/actor/enemy_defeat_ids.h"

#define YUREI_MUCHO_SHADOW_ALPHA 15
#define YUREI_MUCHO_HIT_MASK (DCC_MEGA_CHARACTER | DCC_GROUND_POUND | DCC_PUNCH | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK | DCC_DIVE | DCC_EGG | DCC_EXPLOSION | DCC_YOSHI_TONGUE | DCC_FIRE | 0x30800)
#define YUREI_MUCHO_KILL_MODE 3
#define YUREI_MUCHO_TURN_DIVISOR 0xa
#define YUREI_MUCHO_HEAD_BONE 4
#define YUREI_MUCHO_WANDER_RANDOM_MASK 0x1f
#define YUREI_MUCHO_IDLE_BASE_FRAMES 50
#define YUREI_MUCHO_WANDER_MIN_FRAMES 20
#define YUREI_MUCHO_SHOT_FRAME 0xf
#define YUREI_MUCHO_MAX_SHOTS 3
#define YUREI_MUCHO_SHOT_GAP_FRAMES 4
#define YUREI_MUCHO_CHASE_FRAMES 50
#define YUREI_MUCHO_BUMPED_FRAMES 10
#define YUREI_MUCHO_HURT_DAMAGE 2

#define MFLAG_YOSHI_MOUTH_B 0x40000

#define ACTOR_PLAYER 191
#define ACTOR_PROPELLER_HEYHO_FIRE 233

struct V3A { int w[3]; };

extern void PlayBank3SoundAtPosition(unsigned int id, const Vector3 *v);

enum daYurei_Mucho_c_AssetId {
    ASSET_YUREI_MUCHO_BMD = 0x042d,
    ASSET_YUREI_MUCHO_ATTACK_BCA = 0x042e,
    ASSET_YUREI_MUCHO_BALL_BMD = 0x042f,
    ASSET_YUREI_MUCHO_WAIT_BCA = 0x0430
};

ModelFile gYureiMuchoBallModelFile(ASSET_YUREI_MUCHO_BALL_BMD);
ModelFile gYureiMuchoModelFile(ASSET_YUREI_MUCHO_BMD);
AnimFile gYureiMuchoWaitAnimFile(ASSET_YUREI_MUCHO_WAIT_BCA);
AnimFile gYureiMuchoAttackAnimFile(ASSET_YUREI_MUCHO_ATTACK_BCA);

extern daYurei_Mucho_c::State sYureiMuchoIdleState;
extern daYurei_Mucho_c::State sYureiMuchoChaseState;
extern daYurei_Mucho_c::State sShootState;
extern daYurei_Mucho_c::State sBumpedState;

daYurei_Mucho_c *daYurei_Mucho_c_classInit(void) {
    return new daYurei_Mucho_c();
}

s32 daYurei_Mucho_c::OnYoshiTryEat()
{
    return YOSHI_EAT_SWALLOW;
}

void daYurei_Mucho_c::OnTurnIntoEgg(daPly_c &player) {
    GivePlayerCoins(player, (mExtraCoinCount + 1), 0);
    KillAndTrackInDeathTable();
}

s32 daYurei_Mucho_c::OnAimedAtWithEgg()
{
    return 0;
}

int daYurei_Mucho_c::InitResources()
{
    mAnmModel.SetFile(dExtSimpleModel_c::LoadFile(gYureiMuchoModelFile), 1, -1);
    dExtSimpleModel_c::LoadFile(gYureiMuchoBallModelFile);
    mShadowModel.InitCylinder();
    dExtFrameCtrl_c::LoadFile(gYureiMuchoWaitAnimFile);
    dExtFrameCtrl_c::LoadFile(gYureiMuchoAttackAnimFile);
    mTerminalVelocity = -FX32_CONST(30);
    mdCcAc_c.Init(this, FX32_CONST(56), FX32_CONST(126), DCC_ENEMY, YUREI_MUCHO_HIT_MASK);
    mAngle.y = mPrevAngle.y;
    mWithMeshClsn.Init(this, FX32_CONST(70), 0, 0, 0);
    mCoinType = ENEMY_COIN_PLAIN;
    mExtraCoinCount = 1;
    mHomePos.x = mPos.x;
    mHomePos.y = mPos.y;
    mHomePos.z = mPos.z;
    mAnmModel.speed = FX32_ONE;
    ChangeState(&sYureiMuchoIdleState);
    return 1;
}

int daYurei_Mucho_c::Behavior()
{
    if (UpdateYoshiEat(mWithMeshClsn) != 0) {
        mdCcAc_c.Clear();
        if (mEatenByYoshi != 0) {
            if (mSpitOutTimer == 0) {
                mdCcAc_c.Update();
            }
        }
        UpdateModelTransform();
        mHomePos.x = mPos.x;
        mHomePos.y = mPos.y;
        mHomePos.z = mPos.z;
        ChangeState(&sYureiMuchoIdleState);
        return 1;
    }
    if (UpdateKillByInvincibleChar(mWithMeshClsn, mAnmModel, YUREI_MUCHO_KILL_MODE) != 0) {
        return 1;
    }
    if (mDeathState != ENEMY_DEATH_NONE) {
        ApproachAngle(&mAngle.x, -DEG(90), YUREI_MUCHO_TURN_DIVISOR, DEG(2.8125), DEG(1.40625));
        UpdateDeath(mWithMeshClsn);
        UpdateModelTransform();
        return 1;
    }
    DecIfAbove0_Short(&mStateTimer);
    {
        State *q = mCurrentState;
        if (q->mMain != 0) {
            (this->*(q->mMain))();
        }
    }
    {
        int fallSpeed = mSpeed.y + mVertAccel;
        int clamped = mTerminalVelocity;
        if (fallSpeed >= clamped) {
            clamped = fallSpeed;
        }
        int keep = mSpeed.z;
        mSpeed.y = clamped;
        mSpeed.z = keep;
    }
    if (mCurrentState != &sShootState) {
        int ang;
        fx16 sine;
        int result;
        mBobAngle += DEG(2.8125);
        ang = mBobAngle;

        sine = FX_SinIdx((unsigned short)(short)ang >> 4);
        result = FX_MUL(sine, FX32_CONST(70));
        ApproachLinear(mPos.y, mHomePos.y + (result + FX32_CONST(180)), FX32_CONST(3));
    }
    UpdatePosWithOnlySpeed(&mdCcAc_c);
    UpdateWMClsn(mWithMeshClsn, 0);
    UpdateModelTransform();
    if (mCurrentState != &sBumpedState) {
        mAngle.x = mPrevAngle.x;
        mAngle.y = mPrevAngle.y;
        mAngle.z = mPrevAngle.z;
        HandleCollision();
    }
    mdCcAc_c.Clear();
    {
        daPly_c *p = ClosestPlayer();
        if (p != 0 && p->mIsVanish == 0) {
            mdCcAc_c.Update();
        }
    }
    mAnmModel.Advance();
    return 1;
}

static inline int IsInYoshiMouth(dActor_c *actor) {
    return (actor->mFlags & MFLAG_YOSHI_MOUTH_B) != 0;
}

int daYurei_Mucho_c::Render()
{
    if (IsInYoshiMouth(this))
        return 1;
    mAnmModel.Render(0);
    return 1;
}

void daYurei_Mucho_c::OnPendingDestroy()
{
}

int daYurei_Mucho_c::CleanupResources()
{
    gYureiMuchoBallModelFile.Release();
    gYureiMuchoModelFile.Release();
    gYureiMuchoWaitAnimFile.Release();
    gYureiMuchoAttackAnimFile.Release();
    return 1;
}

void daYurei_Mucho_c::UpdateModelTransform() {
    Vector3 v;

    Vec3_Asr(&v, &mPos, 3);
    Matrix4x3_FromTranslation(&gScratchMtx, v.x, v.y, v.z);
    Matrix4x3_ApplyInPlaceToRotationXYZExt(&gScratchMtx, mAngle.x, mAngle.y, mAngle.z);

    mAnmModel.mat4x3 = gScratchMtx;
    mShotPos.x = 0;
    mShotPos.y = 0;
    mShotPos.z = 0;
    gScratchMtx = mAnmModel.mat4x3;

    MTX_Concat43(&mAnmModel.data.transforms[YUREI_MUCHO_HEAD_BONE], &gScratchMtx, &gScratchMtx);

    mShotPos.x = gScratchMtx.t.x;
    mShotPos.y = gScratchMtx.t.y;
    mShotPos.z = gScratchMtx.t.z;
    mShotPos.x <<= 3;
    mShotPos.y <<= 3;
    mShotPos.y -= FX32_CONST(10);
    mShotPos.z <<= 3;

    Matrix4x3_FromTranslation(&gScratchMtx, mPos.x >> 3, (mPos.y - FX32_CONST(24)) >> 3, mPos.z >> 3);

    mShadowMat = gScratchMtx;

    DropShadowRadHeight(mShadowModel, mShadowMat, FX32_CONST(100), FX32_CONST(600), YUREI_MUCHO_SHADOW_ALPHA);
}

int daYurei_Mucho_c::ChangeState(State *s) {
    mCurrentState = s;
    State *q = mCurrentState;
    if (q->mEnter == 0) {
        return 1;
    }
    return (this->*(q->mEnter))();
}

int daYurei_Mucho_c::EnterIdle() {
    mTargetAngle = (((u32)RandomIntInternal(&gActorRng.value) >> 8) << 0xc);
    mStateTimer = ((((u32)RandomIntInternal(&gActorRng.value) >> 8) & YUREI_MUCHO_WANDER_RANDOM_MASK) + YUREI_MUCHO_IDLE_BASE_FRAMES);
    mAnmModel.SetAnim((BCA_File *)gYureiMuchoWaitAnimFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    return 1;
}

int daYurei_Mucho_c::UpdateIdle() {
    Vector3 in;
    Vector3 dp;
    daPly_c *pl;
    int *pos;

    in.x = 0;
    in.y = 0;
    in.z = 0;

    if (Vec3_Dist(&mPos, &mHomePos) > FX32_CONST(500) || mWithMeshClsn.IsOnWall() != 0) {
        mTargetAngle = Vec3_HorzAngle(&mPos, &mHomePos);
        if (mStateTimer < YUREI_MUCHO_WANDER_MIN_FRAMES)
            mStateTimer = YUREI_MUCHO_WANDER_MIN_FRAMES;
    }

    ApproachAngle(&mPrevAngle.y, mTargetAngle, YUREI_MUCHO_TURN_DIVISOR, DEG(2.8125), DEG(1.40625));
    ApproachAngle(&mPrevAngle.x, 0, 1, DEG(7.03125), DEG(7.03125));

    in.z = FX32_CONST(10);
    Matrix4x3_FromRotationY(&gScratchMtx, mAngle.y);
    MTX_MultVec43(&in, &gScratchMtx, &mSpeed);

    if (mStateTimer == 0) {
        ChangeState(&sYureiMuchoIdleState);
        return 1;
    }

    pl = ClosestNonVanishPlayer();
    if (pl != 0) {
        pos = &pl->mPos.x;
        dp.x = pos[0];
        dp.y = pos[1];
        dp.z = pos[2];

        if (Vec3_Dist(&mPos, &dp) < FX32_CONST(1000)) {
            mStateTimer = YUREI_MUCHO_WANDER_MIN_FRAMES;
            ChangeState(&sYureiMuchoChaseState);
        }
    }

    return 1;
}

int daYurei_Mucho_c::EnterChase() {
    mSpeed.x = 0;
    mSpeed.y = 0;
    mSpeed.z = 0;
    return 1;
}

int daYurei_Mucho_c::UpdateChase() {
    short pitch = 0;
    daPly_c *p = ClosestNonVanishPlayer();
    if (p != 0) {
        VecFx32 playerPos = p->mPos;
        Vector3 v;
        Vector3 a;
        a.x = playerPos.x;
        a.y = playerPos.y;
        a.z = playerPos.z;
        mTargetAngle = Vec3_HorzAngle(&mPos, &a);
        Vector3 b;
        b.x = playerPos.x;
        b.y = playerPos.y;
        b.z = playerPos.z;
        pitch = Vec3_VertAngle(&mPos, &b);
        if (Vec3_Dist(&mPos, &playerPos) >= FX32_CONST(500)) {
            mSpeed.x = 0;
            mSpeed.y = 0;
            mSpeed.z = 0;
        } else {
            v.z = 0;
            v.z = -FX32_ONE;
            v.x = 0;
            v.y = 0;
            Matrix4x3_FromRotationY(&gScratchMtx, mAngle.y);
            MTX_MultVec43(&v, &gScratchMtx, &mSpeed);
        }
    } else {
        mStateTimer = pitch;
    }
    ApproachAngle(&mPrevAngle.y, mTargetAngle, 1, DEG(7.03125), DEG(7.03125));
    ApproachAngle(&mPrevAngle.x, pitch, 1, DEG(7.03125), DEG(7.03125));
    if (mStateTimer == 0)
        ChangeState(&sShootState);
    return 1;
}

short daYurei_Mucho_c::EnterShoot() {
    mShotCount = 0;
    mAnmModel.SetAnim((BCA_File *)gYureiMuchoAttackAnimFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
    mStateTimer = 0;
    return 1;
}

int daYurei_Mucho_c::UpdateShoot() {
    Vector3 playerPos, shotSpeed, shotVel, shotPos, target;
    daPly_c *pl = ClosestNonVanishPlayer();
    if (pl != 0) {
        *(V3A *)(&playerPos) = *(V3A *)(&pl->mPos.x);
        target = playerPos;
        mTargetAngle = Vec3_HorzAngle(&mPos, &target);
        ApproachAngle(&mPrevAngle.y, mTargetAngle, 1, DEG(7.03125), DEG(7.03125));

        if ((((u32)mAnmModel.currFrame << 4) >> 16) >= YUREI_MUCHO_SHOT_FRAME && mStateTimer == 0 && mShotCount < YUREI_MUCHO_MAX_SHOTS) {
            void *spawned = dActor_c::Spawn(ACTOR_PROPELLER_HEYHO_FIRE, 1, mShotPos, 0, mAreaId, -1);
            if (spawned != 0) {
                dActor_c *shot = (dActor_c *)spawned;
                PlayBank3SoundAtPosition(NCS_SE_SCT_MCH_SHOT, &mCamSpacePos);
                shotSpeed.x = 0;
                shotSpeed.y = 0;
                shotSpeed.z = FX32_CONST(30);
                shotVel.x = 0;
                shotVel.y = 0;
                shotVel.z = 0;
                Matrix4x3_FromRotationY(&gScratchMtx, mAngle.y);
                Matrix4x3_ApplyInPlaceToRotationX(&gScratchMtx, mAngle.x);
                MTX_MultVec43(&shotSpeed, &gScratchMtx, &shotVel);
                shot->mSpeed.x = shotVel.x;
                shot->mSpeed.y = shotVel.y;
                shot->mSpeed.z = shotVel.z;
                mShotCount += 1;
                mStateTimer = YUREI_MUCHO_SHOT_GAP_FRAMES;
            }
        }
    }

    if (mAnmModel.Finished() != 0) {
        if (pl != 0) {
            Vector3 *dsrc = &pl->mPos;
            shotPos.x = dsrc->x;
            shotPos.y = dsrc->y;
            shotPos.z = dsrc->z;
            if (Vec3_Dist(&mPos, &shotPos) > FX32_CONST(1000)) {
                mStateTimer = 0;
                ChangeState(&sYureiMuchoIdleState);
            } else {
                mStateTimer = YUREI_MUCHO_CHASE_FRAMES;
                mAnmModel.SetAnim((BCA_File *)gYureiMuchoWaitAnimFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
                ChangeState(&sYureiMuchoChaseState);
            }
        } else {
            mStateTimer = 0;
            ChangeState(&sYureiMuchoIdleState);
        }
    }
    return 1;
}

int daYurei_Mucho_c::EnterBumped() {
    mSpeed.x = 0;
    mSpeed.y = 0;
    mSpeed.z = 0;
    mSpeed.y = FX32_CONST(50);
    mVertAccel = -FX32_CONST(5);
    mStateTimer = YUREI_MUCHO_BUMPED_FRAMES;
    mFlags = 0;
    return 1;
}

int daYurei_Mucho_c::UpdateBumped() {
    ApproachAngle(&mAngle.x, -DEG(90), YUREI_MUCHO_TURN_DIVISOR, DEG(2.8125), DEG(1.40625));
    ApproachLinear(mAngle.x, -DEG(90), DEG(2.8125));
    if (mStateTimer == 0)
        KillWithCoins();
    return 1;
}

static inline int IsPlayerActor(dActor_c *actor) {
    return actor->actorID == ACTOR_PLAYER;
}

void daYurei_Mucho_c::HandleCollision() {
    Vector3_16 v;
    Vector3 hv;
    daPly_c *p;
    int flags;
    unsigned int id;

    id = mdCcAc_c.otherOwner;
    if (id == 0) return;
    p = (daPly_c *)dActor_c::FindWithID(id);
    if (p == 0) return;
    flags = mdCcAc_c.hitFlags;

    if (flags & DCC_FIRE) {
        mDeathState = ENEMY_DEATH_FIRE;
        KillByAttack(p, 0);
        PlayBank3SoundAtPosition(NCS_SE_SCT_HNA_DOWN, &mCamSpacePos);
        return;
    }
    if (flags & (DCC_DIVE | DCC_EGG)) {
        mDeathState = ENEMY_DEATH_PUNCH;
        KillByAttack(p, 0);
        PlayBank3SoundAtPosition(NCS_SE_SCT_HNA_DOWN, &mCamSpacePos);
        return;
    }
    if (flags & (DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK | DCC_EXPLOSION)) {
        mDeathState = ENEMY_DEATH_KICK;
        KillByAttack(p, 0);
        PlayBank3SoundAtPosition(NCS_SE_SCT_HNA_DOWN, &mCamSpacePos);
        return;
    }
    if (BumpedUnderneathByPlayer(*p) == 1) {
        PlayBank3SoundAtPosition(NCS_SE_SCT_HNA_DOWN, &mCamSpacePos);
        ChangeState(&sBumpedState);
        return;
    }
    if (flags & DCC_MEGA_CHARACTER) {
        v.x = -FX32_CONST(2);
        v.y = 0;
        v.z = 0;
        KillByInvincibleChar(v, *p, 0);
        PlayBank3SoundAtPosition(NCS_SE_SCT_HNA_DOWN, &mCamSpacePos);
        return;
    }
    if (flags & DCC_PUNCH) {
        mDeathState = ENEMY_DEATH_PUNCH;
        KillByAttack(p, 0);
        PlayBank3SoundAtPosition(NCS_SE_SCT_HNA_DOWN, &mCamSpacePos);
        return;
    }
    if (flags & DCC_GROUND_POUND) {
        mDeathState = ENEMY_DEATH_STOMP;
        KillByAttack(p, 0);
        PlayBank3SoundAtPosition(NCS_SE_SCT_HNA_DOWN, &mCamSpacePos);
        return;
    }
    {
        if (!IsPlayerActor(p))
            return;
    }
    if (p->mIsMetal == 1 || p->IsOnShell() == 1) {
        KillWithCoins();
        return;
    }
    if (JumpedOnByPlayer(mdCcAc_c, *p)) {
        p->Bounce(FX32_CONST(40));
        mDeathState = ENEMY_DEATH_STOMP;
        KillByAttack(p, 0);
        PlayBank3SoundAtPosition(NCS_SE_SCT_HNA_DOWN, &mCamSpacePos);
        return;
    }
    hv.x = mPos.x;
    hv.y = mPos.y;
    hv.z = mPos.z;
    p->Hurt(hv, YUREI_MUCHO_HURT_DAMAGE, FX32_CONST(12), 1, 0, 1);
}

void daYurei_Mucho_c::KillWithCoins() {
    Vector3 v;
    SmallPoofDust();
    v.x = mPos.x;
    v.y = mPos.y;
    v.z = mPos.z;
    SpawnCoins(v, mExtraCoinCount + 1, FX32_CONST(10), 0);
    KillAndTrackInDeathTable();
    PlayBank3SoundAtPosition(NCS_SE_SCT_HNA_DOWN, &mCamSpacePos);
}

typedef int (daYurei_Mucho_c::*YureiMuchoStateFn)();

daYurei_Mucho_c::State sYureiMuchoIdleState = {&daYurei_Mucho_c::EnterIdle,
                                              &daYurei_Mucho_c::UpdateIdle};
daYurei_Mucho_c::State sYureiMuchoChaseState = {&daYurei_Mucho_c::EnterChase,
                                              &daYurei_Mucho_c::UpdateChase};
daYurei_Mucho_c::State sShootState = {(YureiMuchoStateFn)&daYurei_Mucho_c::EnterShoot,
                                              &daYurei_Mucho_c::UpdateShoot};
daYurei_Mucho_c::State sBumpedState = {&daYurei_Mucho_c::EnterBumped,
                                              &daYurei_Mucho_c::UpdateBumped};

SpawnInfo<daYurei_Mucho_c> g_profile_YUREI_MUCHO = {
    daYurei_Mucho_c_classInit,
    0x00ec,
    0x005b,
    0x10000003,
    0x64000,
    0xc8000,
    0x01000000,
    0x01000000
};
