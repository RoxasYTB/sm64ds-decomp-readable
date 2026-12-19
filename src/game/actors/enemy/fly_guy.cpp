enum d_a_propeller_heyho_AssetId {
    ASSET_PROPELLER_HEYHO_BMD = 0x0411,
    ASSET_PROPELLER_HEYHO_ATTACK01_BCA = 0x0412,
    ASSET_PROPELLER_HEYHO_ATTACK02_BCA = 0x0413,
    ASSET_PROPELLER_HEYHO_ATTACK03_BCA = 0x0414,
    ASSET_PROPELLER_HEYHO_ATTACK04_BCA = 0x0415,
    ASSET_PROPELLER_HEYHO_FIRE_ATTACK_BCA = 0x0416,
    ASSET_PROPELLER_HEYHO_WAIT_BCA = 0x0417
};

#include "game/actors/enemy/fly_guy.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "game/actor/spawn_params.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/course_random.h"
#include "engine/math/calc.h"

#define PROPELLER_HEYHO_HURT_DAMAGE 2

#define PROPELLER_HEYHO_ST_WANDER_MAIN_STATE_TIMER_FRAMES_LIMIT 20
#define PROPELLER_HEYHO_ST_WANDER_MAIN_STATE_TIMER_FRAMES 20
#define PROPELLER_HEYHO_ST_DIVE_INIT_STATE_TIMER_FRAMES 63
#define PROPELLER_HEYHO_ST_KNOCKED_INIT_STATE_TIMER_FRAMES 3

#define PROPELLER_HEYHO_CAN_SPIT_FIRE_PARAM_MASK 0xff
#define PROPELLER_HEYHO_NO_FIRE_PARAM 0xff
#define PROPELLER_HEYHO_TURN_DIVISOR 0xa
#define PROPELLER_HEYHO_WANDER_DIRECTION_MASK 0xf
#define PROPELLER_HEYHO_WANDER_TIMER_RANDOM_MASK 0x1f
#define PROPELLER_HEYHO_WANDER_TIMER_MIN 0x32

#define PROPELLER_HEYHO_POS_SHIFT 3

#define PROPELLER_HEYHO_VULN_FLAGS (DCC_MEGA_CHARACTER | DCC_GROUND_POUND | DCC_PUNCH | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK | DCC_DIVE | DCC_EGG | DCC_EXPLOSION | DCC_YOSHI_TONGUE | DCC_FIRE | 0x30800)

#define PROPELLER_HEYHO_SHADOW_ALPHA 15

#define MFLAG_YOSHI_MOUTH_B 0x40000

daPropeller_Heyho_c *daPropeller_Heyho_c_classInit(void);

SpawnInfo<daPropeller_Heyho_c> g_profile_PROPELLER_HEYHO = {daPropeller_Heyho_c_classInit,
                                                            0x00e8,
                                                            0x0057,
                                                            0x10000003,
                                                            0x00064000,
                                                            0x000c8000,
                                                            0x01000000,
                                                            0x01000000};

struct V3w {
    int w[3];
};

enum {
    kLevel0x16 = 0x16, 

    kPlayerActorId = 191,

    kHomeLiftEscape =
        0xc8000,
    kHomeLiftRecover =
        0x12c000,
    kAimAbovePlayer = 0xc8000,
    kAttackCooldown = 0x5a,

    kWanderTurnBackDist = 0x1f4000,
    kHomeLeashDist = 0x5dc000,
    kChaseTriggerDist = 0x3e8000,
    kArriveDist = 0x258000,
    kArriveDistLevel0x16 = 0x384000,

    kFireFrame = 0xd,
    kSndFireSpit = 0x105,
    kSndMegaKill = 0x1d,

    kHitMegaChar = 0x10,
    kHitSpinPound = 0x20,
    kHitFire = 0x40000,
    kHitAttackMask = 0x67c0 
};

static inline int IsInYoshiMouth(dActor_c *actor) {
    return (actor->mFlags & MFLAG_YOSHI_MOUTH_B) != 0;
}

static inline int IsPlayerActor(dActor_c *actor) {
    return actor->actorID == kPlayerActorId;
}

daPropeller_Heyho_c *daPropeller_Heyho_c_classInit(void) {
    return new daPropeller_Heyho_c();
}

s32 daPropeller_Heyho_c::OnYoshiTryEat() {
    return YOSHI_EAT_FIRE;
}

#include "game/player/player_actor.h"

void daPropeller_Heyho_c::OnTurnIntoEgg(daPly_c &player) {
    GivePlayerCoins(player, (u8)(mExtraCoinCount + 1), 0);
    KillAndTrackInDeathTable();
}

s32 daPropeller_Heyho_c::OnAimedAtWithEgg() {
    return 0x2b000;
}

#include "engine/file/shared_file_ref.h"
#include "game/actor/enemy_defeat_ids.h"

extern ModelFile gPropellerHeyhoModelFile;
extern AnimFile gPropellerHeyhoWaitAnimationFile;
extern AnimFile gPropellerHeyhoAttack01AnimationFile;
extern AnimFile gPropellerHeyhoAttack02AnimationFile;
extern AnimFile gPropellerHeyhoAttack03AnimationFile;
extern AnimFile gPropellerHeyhoAttack04AnimationFile;
extern AnimFile gPropellerHeyhoFireAttackAnimationFile;

extern daPropeller_Heyho_c::State sPropellerHeyhoWanderState;

extern int (daPropeller_Heyho_c::*sWanderInitPmf)();
extern void (daPropeller_Heyho_c::*sWanderMainPmf)();
extern int (daPropeller_Heyho_c::*sChaseInitPmf)();
extern void (daPropeller_Heyho_c::*sChaseMainPmf)();
extern int (daPropeller_Heyho_c::*sDiveInitPmf)();
extern void (daPropeller_Heyho_c::*sDiveMainPmf)();
extern int (daPropeller_Heyho_c::*sSettleInitPmf)();
extern void (daPropeller_Heyho_c::*sSettleMainPmf)();
extern int (daPropeller_Heyho_c::*sFireInitPmf)();
extern void (daPropeller_Heyho_c::*sFireMainPmf)();
extern int (daPropeller_Heyho_c::*sKnockedInitPmf)();
extern void (daPropeller_Heyho_c::*sKnockedMainPmf)();

int FlyGuy_ChangeState(daPropeller_Heyho_c *c, daPropeller_Heyho_c::State *p);

int daPropeller_Heyho_c::InitResources()
{
    mAnmModel.SetFile(dExtSimpleModel_c::LoadFile(gPropellerHeyhoModelFile), 1, -1);
    mShadowModel.InitCylinder();
    dExtFrameCtrl_c::LoadFile(gPropellerHeyhoWaitAnimationFile);
    dExtFrameCtrl_c::LoadFile(gPropellerHeyhoAttack01AnimationFile);
    dExtFrameCtrl_c::LoadFile(gPropellerHeyhoAttack02AnimationFile);
    dExtFrameCtrl_c::LoadFile(gPropellerHeyhoAttack03AnimationFile);
    dExtFrameCtrl_c::LoadFile(gPropellerHeyhoAttack04AnimationFile);
    dExtFrameCtrl_c::LoadFile(gPropellerHeyhoFireAttackAnimationFile);
    mCanSpitFire = param1 & PROPELLER_HEYHO_CAN_SPIT_FIRE_PARAM_MASK;
    if (mCanSpitFire == PROPELLER_HEYHO_NO_FIRE_PARAM) mCanSpitFire = 0;
    mTerminalVelocity = -FX32_CONST(30);
    mdCcAc_c.Init(this, FX32_CONST(60), FX32_CONST(50), DCC_ENEMY, PROPELLER_HEYHO_VULN_FLAGS);
    mWithMeshClsn.Init(this, FX32_CONST(80), FX32_CONST(60), 0, 0);
    mCoinType = ENEMY_COIN_PLAIN;
    mExtraCoinCount = 1;
    mHomePosX = mPos.x;
    mHomePosY = mPos.y;
    mHomePosZ = mPos.z;
    FlyGuy_ChangeState(this, &sPropellerHeyhoWanderState);
    return 1;
}

extern daPropeller_Heyho_c::State sPropellerHeyhoDiveState;
extern daPropeller_Heyho_c::State sKnockedState;

int daPropeller_Heyho_c::Behavior()
{
    if (UpdateYoshiEat(mWithMeshClsn) != 0) {
        mdCcAc_c.Clear();
        if (mEatenByYoshi != 0) {
            if (mSpitOutTimer == 0) {
                mdCcAc_c.Update();
            }
        }
        UpdateModelAndShadow();
        return 1;
    }

    if (mDeathState != ENEMY_DEATH_NONE) {
        UpdateDeath(mWithMeshClsn);
        UpdateModelAndShadow();
        return 1;
    }

    if (mCurrentState != &sPropellerHeyhoDiveState) {
        DecIfAbove0_Short(&mStateTimer);
    }
    DecIfAbove0_Short(&mCooldown);

    {
        State *q = mCurrentState;
        if (q->mMain != 0) {
            (this->*(q->mMain))();
        }
    }

    {
        int v = mSpeed.y + mVertAccel;
        int hi = mTerminalVelocity;
        if (v >= hi) {
            hi = v;
        }
        int speedZ = mSpeed.z;
        mSpeed.y = hi;
        mSpeed.z = speedZ;
    }

    UpdatePosWithOnlySpeed(&mdCcAc_c);
    UpdateWMClsn(mWithMeshClsn, 0);

    if (mCurrentState != &sKnockedState) {
        mAngle.y = mPrevAngle.y;
        mAngle.z = mPrevAngle.z;
    }

    UpdateModelAndShadow();

    if (mCurrentState != &sKnockedState) {
        this->HandleContact();
    }

    mdCcAc_c.Clear();
    {
        daPly_c *p = ClosestPlayer();
        if (p != 0 && p->mIsVanish == 0) {
            mdCcAc_c.Update();
        }
    }

    mAnmModel.speed = FX32_ONE;
    mAnmModel.Advance();
    return 1;
}

int daPropeller_Heyho_c::Render()
{
    if (IsInYoshiMouth(this))
        return 1;
    mAnmModel.Render(0);
    return 1;
}

void daPropeller_Heyho_c::OnPendingDestroy()
{
}

int daPropeller_Heyho_c::CleanupResources()
{
    gPropellerHeyhoModelFile.Release();
    gPropellerHeyhoWaitAnimationFile.Release();
    gPropellerHeyhoAttack01AnimationFile.Release();
    gPropellerHeyhoAttack02AnimationFile.Release();
    gPropellerHeyhoAttack03AnimationFile.Release();
    gPropellerHeyhoAttack04AnimationFile.Release();
    gPropellerHeyhoFireAttackAnimationFile.Release();
    return 1;
}

#include "game/game_common.h"
#include "engine/math/matrix_stack.h"

void daPropeller_Heyho_c::UpdateModelAndShadow() {
    Vector3 v;
    Vec3_Asr(&v, &mPos, PROPELLER_HEYHO_POS_SHIFT);
    Matrix4x3_FromTranslation(&gScratchMtx, v.x, v.y, v.z);
    Matrix4x3_ApplyInPlaceToRotationXYZExt(&gScratchMtx, mAngle.x, mAngle.y, mAngle.z);
    mAnmModel.mat4x3 = gScratchMtx;
    Matrix4x3_FromTranslation(&gScratchMtx, mPos.x >> 3, (mPos.y - FX32_CONST(10)) >> 3, mPos.z >> 3);
    mShadowMatrix = gScratchMtx;
    DropShadowRadHeight(mShadowModel, mShadowMatrix, FX32_CONST(118), FX32_CONST(800), PROPELLER_HEYHO_SHADOW_ALPHA);
}

int FlyGuy_ChangeState(daPropeller_Heyho_c *c, daPropeller_Heyho_c::State *p) {
    c->mCurrentState = p;
    daPropeller_Heyho_c::State *q = c->mCurrentState;
    if (q->mInit == 0)
        return 1;
    return (c->*(q->mInit))();
}

int daPropeller_Heyho_c::St_Wander_Init() {
    this->mTargetAngY =
        (short)((((unsigned int)RandomIntInternal(&gActorRng.value) >> 8) & PROPELLER_HEYHO_WANDER_DIRECTION_MASK) << 0xc);
    this->mStateTimer =
        (short)((((unsigned int)RandomIntInternal(&gActorRng.value) >> 8) & PROPELLER_HEYHO_WANDER_TIMER_RANDOM_MASK) + PROPELLER_HEYHO_WANDER_TIMER_MIN);
    this->mAnmModel.SetAnim((BCA_File *)gPropellerHeyhoWaitAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    return 1;
}

typedef short s16;
int FlyGuy_ChangeState(daPropeller_Heyho_c *c, daPropeller_Heyho_c::State *p);

extern daPropeller_Heyho_c::State sPropellerHeyhoWanderState;
extern daPropeller_Heyho_c::State sPropellerHeyhoChaseState;

int daPropeller_Heyho_c::St_Wander_Main() {
    Vector3 in;
    Vector3 out;
    Vector3 t;
    daPly_c *p;

    in.x = 0;
    in.y = 0;
    in.z = 0;
    out.x = 0;
    out.y = 0;
    out.z = 0;

    if (Vec3_Dist(&this->mPos, &this->mHomePos) > kWanderTurnBackDist ||
        this->mWithMeshClsn.IsOnWall()) {
        this->mTargetAngY = Vec3_HorzAngle(&this->mPos, &this->mHomePos);
        if (this->mStateTimer < PROPELLER_HEYHO_ST_WANDER_MAIN_STATE_TIMER_FRAMES_LIMIT)
            this->mStateTimer = PROPELLER_HEYHO_ST_WANDER_MAIN_STATE_TIMER_FRAMES;
    }
    ApproachAngle(&this->mPrevAngle.y, this->mTargetAngY, PROPELLER_HEYHO_TURN_DIVISOR, DEG(2.8125), DEG(1.40625));

    ApproachLinear(this->mPrevAngle.x, Vec3_VertAngle(&this->mPos, &this->mHomePos), DEG(1.40625));

    ApproachAngle(&this->mPrevAngle.z, (this->mPrevAngle.y - this->mTargetAngY) / 2, PROPELLER_HEYHO_TURN_DIVISOR, DEG(1.40625),
                  DEG(0.44));

    in.z = FX32_CONST(10);
    Matrix4x3_FromRotationY(&gScratchMtx, this->mAngle.y);
    Matrix4x3_ApplyInPlaceToRotationX(&gScratchMtx, this->mPrevAngle.x);
    MTX_MultVec43(&in, &gScratchMtx, &out);

    ApproachLinear(this->mSpeed.x, out.x, FX32_ONE);
    ApproachLinear(this->mSpeed.y, out.y, FX32_CONST(0.5));
    ApproachLinear(this->mSpeed.z, out.z, FX32_ONE);

    if (this->mStateTimer == 0) {
        FlyGuy_ChangeState(this, &sPropellerHeyhoWanderState);
        return 1;
    }
    if (this->mCooldown != 0)
        return 1;
    if (Vec3_Dist(&this->mPos, &this->mHomePos) < kHomeLeashDist) {
        p = this->ClosestNonVanishPlayer();
        if (p) {
            int *pos =
                &p->mPos
                     .x;
            t.x = pos[0];
            t.y = pos[1];
            t.z = pos[2];
            if (Vec3_Dist(&this->mPos, &t) < kChaseTriggerDist)
                FlyGuy_ChangeState(this, &sPropellerHeyhoChaseState);
        }
    }
    return 1;
}

int daPropeller_Heyho_c::St_Chase_Init() {
    this->mAnmModel.SetAnim((BCA_File *)gPropellerHeyhoWaitAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    return 1;
}

int FlyGuy_ChangeState(daPropeller_Heyho_c *c, daPropeller_Heyho_c::State *p);

extern signed char gCurrentSublevel;
extern daPropeller_Heyho_c::State sSettleState;
extern daPropeller_Heyho_c::State sPropellerHeyhoWanderState;
extern daPropeller_Heyho_c::State sPropellerHeyhoDiveState;
extern daPropeller_Heyho_c::State sFireState;

int daPropeller_Heyho_c::St_Chase_Main() {
    daPly_c *player;
    Vector3 vin;
    Vector3 vb;
    Vector3 vc;
    Vector3 vd;

    player = this->ClosestNonVanishPlayer();
    if (player == 0) {
        if (gCurrentSublevel != kLevel0x16) {
            this->mHomePosX = this->mPos.x;
            this->mHomePosY = this->mPos.y;
            this->mHomePosZ = this->mPos.z;
            this->mHomePosY += kHomeLiftEscape;
        }
        this->mPos.x = this->mPrevPos.x;
        this->mPos.y = this->mPrevPos.y;
        this->mPos.z = this->mPrevPos.z;
        this->mPrevAngle.x = 0;
        this->mStateTimer = 0;
        this->mSpeed.y = 0;
        FlyGuy_ChangeState(this, &sSettleState);
        return 1;
    }

    vin.x = 0;
    vin.y = 0;
    vin.z = 0;

    {
        int *q =
            &player->mPos
                 .x;
        vb.x = q[0];
        vb.y = q[1];
        vb.z = q[2];
    }
    vb.y += kAimAbovePlayer;
    vc.x = vb.x;
    vc.y = vb.y;
    vc.z = vb.z;

    this->mTargetAngY = Vec3_HorzAngle(&this->mPos, &vc);
    ApproachAngle(&this->mPrevAngle.y, this->mTargetAngY, 1, DEG(7.03125), DEG(7.03125));

    vd.x = vb.x;
    vd.y = vb.y;
    vd.z = vb.z;
    ApproachAngle(&this->mPrevAngle.x, Vec3_VertAngle(&this->mPos, &vd), 1, DEG(7.03125), DEG(7.03125));

    ApproachAngle(&this->mPrevAngle.z, (this->mPrevAngle.y - this->mTargetAngY) / 2, PROPELLER_HEYHO_TURN_DIVISOR, DEG(1.40625),
                  DEG(0.44));

    vin.z = FX32_CONST(15);
    Matrix4x3_FromRotationY(&gScratchMtx, this->mAngle.y);
    Matrix4x3_ApplyInPlaceToRotationX(&gScratchMtx, this->mPrevAngle.x);
    MTX_MultVec43(&vin, &gScratchMtx, &this->mSpeed);

    if (Vec3_Dist(&this->mPos, &this->mHomePos) > kHomeLeashDist) {
        FlyGuy_ChangeState(this, &sPropellerHeyhoWanderState);
        return 1;
    }

    {
        int dist = Vec3_Dist(&this->mPos, &vb);
        int thresh = kArriveDist;
        if (gCurrentSublevel == kLevel0x16)
            thresh = kArriveDistLevel0x16;
        if (dist < thresh) {
            this->mSpeed.x = 0;
            this->mSpeed.y = 0;
            this->mSpeed.z = 0;
            if (this->mCanSpitFire == 0 ||
                (((unsigned int)RandomIntInternal(&gActorRng.value) >> 8) & 1) == 0) {
                FlyGuy_ChangeState(this, &sPropellerHeyhoDiveState);
            } else {
                FlyGuy_ChangeState(this, &sFireState);
            }
        }
    }

    return 1;
}

int daPropeller_Heyho_c::St_Dive_Init() {
    this->mHitDuringAttack = 0;
    this->mStateTimer = PROPELLER_HEYHO_ST_DIVE_INIT_STATE_TIMER_FRAMES;
    this->mStateStep = 0;
    this->mTargetAngY = this->HorzAngleToCPlayerOrAng();
    this->mAnmModel.SetAnim((BCA_File *)gPropellerHeyhoAttack01AnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
    return 1;
}

typedef int s32;
typedef short s16;
typedef unsigned int u32;
typedef unsigned short u16;
typedef unsigned char u8;
typedef signed char s8;

extern s8 gCurrentSublevel;
extern daPropeller_Heyho_c::State sPropellerHeyhoWanderState;
extern daPropeller_Heyho_c::State sSettleState;
extern s32 gWaterHeight;
int FlyGuy_ChangeState(daPropeller_Heyho_c *c, daPropeller_Heyho_c::State *p);

int daPropeller_Heyho_c::St_Dive_Main() {
    daPly_c *player;
    Vector3 abovePlayer;
    Vector3 v;
    Vector3 aim;
    s16 vAngle;
    s16 half;
    s32 z;

    ApproachAngle(&mPrevAngle.y, mTargetAngY, DEG(1.40625), DEG(22.5), DEG(22.5));
    ApproachAngle(&mPrevAngle.z, 0, DEG(1.40625), DEG(22.5), DEG(22.5));

    if (mAnmModel.dExtFrameCtrl_c::Finished()) {
        if (mStateStep == 0) {
            mAnmModel.SetAnim((BCA_File *)gPropellerHeyhoAttack02AnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
            mStateStep = 1;
        }
        if (mHitDuringAttack == 1) {
            if (gCurrentSublevel != kLevel0x16)
                mHomePosY += kHomeLiftRecover;
            mStateStep = 0;
            mCooldown = kAttackCooldown;
            FlyGuy_ChangeState(this, &sPropellerHeyhoWanderState);
            return 1;
        }
    }

    if (mStateTimer == 0 || mWithMeshClsn.IsOnWall()) {
        if (gCurrentSublevel != kLevel0x16) {
            mHomePosX = mPos.x;
            mHomePosY = mPos.y;
            mHomePosZ = mPos.z;
        }
        mPrevAngle.x = 0;
        FlyGuy_ChangeState(this, &sSettleState);
        return 1;
    }

    player = ClosestNonVanishPlayer();
    if (player == 0) {
        if (gCurrentSublevel != kLevel0x16) {
            mHomePosX = mPos.x;
            mHomePosY = mPos.y;
            mHomePosZ = mPos.z;
        }
        mPrevAngle.x = 0;
        FlyGuy_ChangeState(this, &sSettleState);
        return 1;
    }

    if (player->mIsUnderwater != 0 && gWaterHeight > mPos.y) {
        if (gCurrentSublevel != kLevel0x16) {
            mHomePosX = mPos.x;
            mHomePosY = mPos.y;
            mHomePosZ = mPos.z;
            mHomePosY += kHomeLiftEscape;
        }
        mPos.x = mPrevPos.x;
        mPos.y = mPrevPos.y;
        mPos.z = mPrevPos.z;
        mPrevAngle.x = 0;
        mStateTimer = 0;
        mSpeed.y = 0;
        FlyGuy_ChangeState(this, &sSettleState);
        return 1;
    }

    *(V3w *)&abovePlayer =
        *(V3w *)&player->mPos.x;
    z = 0;
    v.x = z;
    v.y = z;
    v.z = z;
    abovePlayer.y = player->mGroundY;
    if (gCurrentSublevel == kLevel0x16)
        abovePlayer.y += FX32_CONST(50);
    else
        abovePlayer.y += FX32_CONST(71);
    {
        int tx = abovePlayer.x;
        int ty = abovePlayer.y;
        int tz = abovePlayer.z;
        aim.x = tx;
        aim.y = ty;
        aim.z = tz;
    }
    vAngle = Vec3_VertAngle(&mPos, &aim);
    ApproachAngle(&mPrevAngle.x, vAngle, PROPELLER_HEYHO_TURN_DIVISOR, DEG(2.8125), DEG(1.40625));

    v.z = FX32_CONST(17);
    if (mPos.y <= abovePlayer.y + FX32_CONST(5) || mPos.y <= player->mPos.y + FX32_CONST(5) ||
        Vec3_Dist(&mPos, &mHomePos) > kHomeLeashDist) {
        DecIfAbove0_Short(&mStateTimer);
        v.z = FX32_CONST(9);
    }

    half = (mPrevAngle.y - mTargetAngY) / 2;
    ApproachAngle(&mPrevAngle.z, half, PROPELLER_HEYHO_TURN_DIVISOR, DEG(1.40625), DEG(0.44));

    Matrix4x3_FromRotationY(&gScratchMtx, mAngle.y);
    Matrix4x3_ApplyInPlaceToRotationX(&gScratchMtx, mPrevAngle.x);
    MTX_MultVec43(&v, &gScratchMtx, &mSpeed);

    return 1;
}

int daPropeller_Heyho_c::St_Settle_Init() {
    this->mStateStep = 0;
    if (this->mHitDuringAttack == 0) {
        this->mAnmModel.SetAnim((BCA_File *)gPropellerHeyhoAttack04AnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
    }
    return 1;
}

extern signed char gCurrentSublevel;
int FlyGuy_ChangeState(daPropeller_Heyho_c *c, daPropeller_Heyho_c::State *p);
extern daPropeller_Heyho_c::State sPropellerHeyhoWanderState;

int daPropeller_Heyho_c::St_Settle_Main() {
    if (mAnmModel.dExtFrameCtrl_c::Finished() != 0) {
        if (gCurrentSublevel != kLevel0x16)
            mHomePosY += kHomeLiftRecover;
        mStateStep = 0;
        mCooldown = kAttackCooldown;
        FlyGuy_ChangeState(this, &sPropellerHeyhoWanderState);
    }
    return 1;
}

struct BCA_File;

int daPropeller_Heyho_c::St_Fire_Init() {
    unsigned int flags = 0;
    BCA_File *file = (BCA_File *)gPropellerHeyhoFireAttackAnimationFile.filePtr;
    this->mAnmModel.SetAnim(file, ANIM_PLAY_ONCE, FX32_ONE, flags);
    return 1;
}

void PlayBank3SoundAtPosition(unsigned int a, const Vector3 *p);
int FlyGuy_ChangeState(daPropeller_Heyho_c* c, daPropeller_Heyho_c::State* p);
extern daPropeller_Heyho_c::State sPropellerHeyhoWanderState;

int daPropeller_Heyho_c::St_Fire_Main() {
    daPly_c *pl;
    struct Vector3 posbuf;
    struct Vector3 fp;
    struct Vector3 target;

    pl = ClosestPlayer();
    if ((unsigned)(mAnmModel.currFrame << 4) >> 0x10 < kFireFrame) {
        if (pl != 0) {
            *(V3w *)&posbuf = *(V3w *)&pl->mPos.x;
            target.x = posbuf.x;
            target.y = posbuf.y;
            target.z = posbuf.z;
            mTargetAngY = Vec3_HorzAngle(&mPos, &target);
        }
        ApproachAngle(&mPrevAngle.y, mTargetAngY, PROPELLER_HEYHO_TURN_DIVISOR, DEG(5.625), DEG(2.8125));
    }

    if (mAnmModel.dExtFrameCtrl_c::WillHitFrame(kFireFrame) != 0) {
        Vector3_16 vel = mAngle;
        if (pl != 0) {
            Vector3 *base = &pl->mPos;
            fp.x = base->x;
            fp.y = base->y;
            fp.z = base->z;
            vel.x = Vec3_VertAngle(&mPos, &fp);
        }
        SpawnFireball(mPos, &vel, FX32_CONST(30), FX32_CONST(10), 1);
        PlayBank3SoundAtPosition(kSndFireSpit, &mCamSpacePos);
    }
    if (mAnmModel.dExtFrameCtrl_c::Finished() != 0) {
        mAnmModel.currFrame = 0;
        mCooldown = kAttackCooldown;
        FlyGuy_ChangeState(this, &sPropellerHeyhoWanderState);
    }
    return 1;
}

short daPropeller_Heyho_c::St_Knocked_Init() {
    this->mSpeed.x = 0;
    this->mSpeed.y = 0;
    this->mSpeed.z = 0;
    this->mSpeed.y = FX32_CONST(50);
    this->mVertAccel = -FX32_CONST(5);
    this->mStateTimer = PROPELLER_HEYHO_ST_KNOCKED_INIT_STATE_TIMER_FRAMES;
    this->mFlags = 0;
    return 1;
}

int daPropeller_Heyho_c::St_Knocked_Main() {
    if (this->mStateStep != 0) {
        Vector3 v;
        int x, y, z;
        x = this->mPos.x;
        z = this->mPos.z;
        y = this->mPos.y + FX32_CONST(80);
        v.x = x;
        v.y = y;
        v.z = z;
        this->mParticle0 =
            Particle::System::New(this->mParticle0, kPtclDeathA, v.x, v.y, v.z, 0, 0);
        this->mParticle1 =
            Particle::System::NewCleanParticle(this->mParticle1, kPtclDeathB, v.x, v.y, v.z, 0);
    }
    ApproachAngle(&this->mAngle.x, -DEG(90), PROPELLER_HEYHO_TURN_DIVISOR, DEG(2.8125), DEG(1.40625));
    ApproachLinear(this->mAngle.x, -DEG(90), DEG(2.8125));
    if (this->mStateTimer == 0)
        this->DefeatIntoCoins();
    return 1;
}

typedef int s32;
typedef short s16;
typedef unsigned int u32;
typedef unsigned short u16;
typedef unsigned char u8;

struct BCA_File;

extern daPropeller_Heyho_c::State sKnockedState;
extern daPropeller_Heyho_c::State sPropellerHeyhoDiveState;

int FlyGuy_ChangeState(daPropeller_Heyho_c *c, daPropeller_Heyho_c::State *p);
extern void PlayBank3SoundAtPosition(unsigned int a, const Vector3 *b);

void daPropeller_Heyho_c::HandleContact() {
    daPly_c *hitPlayer;
    s32 hitFlags;

    if (this->mdCcAc_c.otherOwner == 0)
        return;
    hitPlayer = (daPly_c *)dActor_c::FindWithID(this->mdCcAc_c.otherOwner);
    if (!hitPlayer)
        return;

    hitFlags = this->mdCcAc_c.hitFlags;
    if (hitFlags & kHitFire) {
        this->mStateStep = 1;
        FlyGuy_ChangeState(this, &sKnockedState);
        return;
    }
    if (hitFlags & kHitSpinPound) {
        this->mDeathState = ENEMY_DEATH_STOMP;
        this->KillByAttack(hitPlayer, 0);
        return;
    }
    if (hitFlags & kHitAttackMask) {
        this->mStateStep = 0;
        FlyGuy_ChangeState(this, &sKnockedState);
        return;
    }

    if (!IsPlayerActor(hitPlayer))
        return;
    if (hitPlayer->mIsVanish != 0)
        return;

    if (this->JumpedOnByPlayer(this->mdCcAc_c, *hitPlayer)) {
        hitPlayer->SpinBounce(FX32_CONST(40));
        this->mDeathState = ENEMY_DEATH_STOMP;
        this->KillByAttack(hitPlayer, 0);
        return;
    }

    if (hitFlags & kHitMegaChar) {
        this->SpawnMegaCharParticles(*hitPlayer, (char *)0);
        hitPlayer->IncMegaKillCount();
        PlayBank3SoundAtPosition(kSndMegaKill, &this->mCamSpacePos);
        FlyGuy_ChangeState(this, &sKnockedState);
        return;
    }

    if (hitPlayer->mIsMetal == 1 || hitPlayer->IsOnShell() == 1) {
        this->mStateStep = 0;
        FlyGuy_ChangeState(this, &sKnockedState);
        return;
    }

    {
        Vector3 v;
        v.x = this->mPos.x;
        v.y = this->mPos.y;
        v.z = this->mPos.z;
        hitPlayer->Hurt(v, PROPELLER_HEYHO_HURT_DAMAGE, FX32_CONST(12), 1, 0, 1);
    }
    if (this->mHitDuringAttack != 0)
        return;
    if (this->mCurrentState != &sPropellerHeyhoDiveState)
        return;

    this->mAnmModel.SetAnim((BCA_File *)gPropellerHeyhoAttack03AnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
    this->mStateStep = 1;
    this->mHitDuringAttack = 1;
}

void daPropeller_Heyho_c::DefeatIntoCoins() {
    this->SmallPoofDust();
    Vector3 pos;
    pos.x = this->mPos.x;
    pos.y = this->mPos.y;
    pos.z = this->mPos.z;
    unsigned int coins = this->mExtraCoinCount + 1;
    this->SpawnCoins(pos, coins, FX32_CONST(10), 0);
    this->KillAndTrackInDeathTable();
}

ModelFile gPropellerHeyhoModelFile(ASSET_PROPELLER_HEYHO_BMD);
AnimFile gPropellerHeyhoWaitAnimationFile(ASSET_PROPELLER_HEYHO_WAIT_BCA);
AnimFile gPropellerHeyhoAttack01AnimationFile(ASSET_PROPELLER_HEYHO_ATTACK01_BCA);
AnimFile gPropellerHeyhoAttack02AnimationFile(ASSET_PROPELLER_HEYHO_ATTACK02_BCA);
AnimFile gPropellerHeyhoAttack03AnimationFile(ASSET_PROPELLER_HEYHO_ATTACK03_BCA);
AnimFile gPropellerHeyhoAttack04AnimationFile(ASSET_PROPELLER_HEYHO_ATTACK04_BCA);
AnimFile gPropellerHeyhoFireAttackAnimationFile(ASSET_PROPELLER_HEYHO_FIRE_ATTACK_BCA);
daPropeller_Heyho_c::State sPropellerHeyhoWanderState = {sWanderInitPmf, sWanderMainPmf};
daPropeller_Heyho_c::State sPropellerHeyhoChaseState = {sChaseInitPmf, sChaseMainPmf};
daPropeller_Heyho_c::State sPropellerHeyhoDiveState = {sDiveInitPmf, sDiveMainPmf};
daPropeller_Heyho_c::State sSettleState = {sSettleInitPmf, sSettleMainPmf};
daPropeller_Heyho_c::State sFireState = {sFireInitPmf, sFireMainPmf};
daPropeller_Heyho_c::State sKnockedState = {sKnockedInitPmf, sKnockedMainPmf};
