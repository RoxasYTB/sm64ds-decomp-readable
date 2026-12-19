#include "game/game_common.h"
#include "game/game_mode.h"
#include "game/actors/enemy/bob_omb.h"
#include "game/actor/spawn_params.h"
#include "game/player/player_actor.h"
#include "audio/sound_player.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_query_ground.h"
#include "engine/collision/terrain_query_actor.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/calc.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "engine/math/matrix_stack.h"
#include "nitro/fx/fx_trigonometry.h"

extern ModelFile gBombheiModelFile;

enum daBmb_c_AssetId { ASSET_BOMBHEI_CARRY_BCA = 0x02b7, ASSET_BOMBHEI_WALK_BCA = 0x02b8 };

AnimFile gBmbWalkAnimFile(ASSET_BOMBHEI_WALK_BCA);
AnimFile gBmbCarryAnimFile(ASSET_BOMBHEI_CARRY_BCA);

Vector3 gBmbCarryOffsets[4] = {
    Vector3(0x1c000, -0x14000, 0x28000),
    Vector3(0x1c000, -0x14000, 0x3c000),
    Vector3(0x2b000, -0xa000, -0x14000),
    Vector3(0x30000, -0x1e000, 0x3c000),
};

extern "C" {
int AngleDiff(int, int);

int ApproachAsymptoticMinStep(int *out, int a1, int a2, int a3, int a4);

extern signed char gCurrentSublevel;
extern unsigned char gCurrentStarId;
extern unsigned char gGameMode;
}
void GiveCoins(int who, int count);
int SurfaceInfo_TestFlag0x20(int *si);
#include "engine/collision/terrain_event.h"
#include "audio/sound_ids.h"
#include "game/stage/area_ids.h"
#include "game/actor/enemy_defeat_ids.h"

#define STATE_WALK 0
#define STATE_TURN 1
#define STATE_NOTICE_HOP 2
#define STATE_CARRIED 3
#define STATE_THROWN 4
#define STATE_RESPAWN 5

#define BMB_VARIANT_STILL 1
#define BMB_VARIANT_INERT 2
#define BMB_VARIANT_ACTIVATED 3
#define BMB_VARIANT_NO_COIN 4
#define BMB_VARIANT_HOME_BOUND 5

#define MFLAG_CLIP_BEHAVIOR 0x1
#define MFLAG_OFF_SCREEN 0x8
#define MFLAG_YOSHI_MOUTH_B 0x40000

#define ACTOR_COIN 288

#define BMB_VARIANT_MASK 7
#define BMB_HIT_MASK 0xa6d380
#define BMB_HURT_DAMAGE 2
#define BMB_KILL_EXPLODE 2
#define BMB_WM_CLSN_MODE 2
#define BMB_WM_CLSN_MODE_FAST 3
#define BMB_FUSE_FRAMES 0x96
#define BMB_FUSE_EXPLODE_FRAMES 4
#define BMB_FUSE_HURT_FRAME 2
#define BMB_FUSE_CHAIN_FRAMES 2
#define BMB_FUSE_YOSHI_FRAMES 3
#define BMB_FUSE_HELD_FRAMES 0x50
#define BMB_ACTOR_BOMBKING 0xbd
#define BMB_STAR_FAST_WALK 3
#define BMB_CARRY_WARIO_ROWS 2
#define BMB_TURN_TIMER 0x200
#define BMB_MAX_THROW_INDEX 4
#define BMB_FLAGS_BASE 0x10000000
#define BMB_FLAGS_YOSHI_MOUTH 0xe0000
#define BMB_FLAGS_YOSHI_MOUTH_U 0xe0000u
#define BMB_CARRY_ANIM_FRAME 0xe
#define BMB_POS_SHIFT 3
#define BMB_EAT_HEAD_DIST 0x3c
#define BMB_EAT_HEAD_LIFT 0x1e
#define BMB_SHADOW_SCALE 0x50
#define BMB_SHADOW_ALPHA 0xf
#define BMB_RADIUS 0x3c
#define BMB_HEIGHT 0x50
#define BMB_HIT_EGG_THROWN 0x20000
#define BMB_MAX_HIT_STATE 2
#define BMB_STEP_FRAME 0x10
#define BMB_COIN_PARAM 2
#define BMB_HEAL_AMOUNT 0x100
#define BMB_SPIT_OUT_FRAMES 5
#define BMB_UNUSED_STATE_LANDED 3

daBmb_c *daBmb_c_classInit(void)
{
    return new daBmb_c();
}

extern "C" SpawnInfo<daBmb_c> g_profile_BOMBHEI = {
    daBmb_c_classInit,
    0x00ce,
    0x002d,
    0x10008083,
    0x00032000,
    0x00046000,
    0x01000000,
    0x01000000,
};

s32 daBmb_c::OnYoshiTryEat() {
    return mEatenByYoshi == 0;
}

int daBmb_c::InitResources()
{
    BMD_File* bmd;

    dExtFrameCtrl_c::LoadFile(gBmbWalkAnimFile);
    dExtFrameCtrl_c::LoadFile(gBmbCarryAnimFile);
    bmd = dExtSimpleModel_c::LoadFile(gBombheiModelFile);
    if (mAnmModel.SetFile(bmd, 1, -1) == 0)
        return 0;
    if (mShadowModel.InitCylinder() == 0)
        return 0;

    mVariant = (unsigned char)(param1 & BMB_VARIANT_MASK);
    mNoticeAngle = DEG(45);
    BeginWalk();
    mdCc_c.Init(this, FX32_CONST(60), FX32_CONST(80), DCC_CHAR_PROJECTILE | DCC_ENEMY, BMB_HIT_MASK);
    mTerminalVelocity = -FX32_CONST(55);

    if (mVariant == BMB_VARIANT_INERT) {
        mdCc_c.flags |= DCC_CHAR_MOVEMENT;
        mFlags &= ~MFLAG_CLIP_BEHAVIOR;
        mCoinType = ENEMY_COIN_NONE;
    } else if (mVariant == BMB_VARIANT_NO_COIN) {
        mCoinType = ENEMY_COIN_NONE;
    } else {
        mCoinType = ENEMY_COIN_PLAIN;
    }

    mHomePos.x = mPos.x;
    mHomePos.y = mPos.y;
    mHomePos.z = mPos.z;
    mMatrix = IDENTITY_MATRIX4X3;
    mTurnTimer = 0;
    mFuse = 0;
    mScale.x = FX32_ONE;
    mScale.y = FX32_ONE;
    mScale.z = FX32_ONE;
    mCarrier = 0;
    mTurnCount = 0;
    mWithMeshClsn.Init(this, FX32_CONST(50), FX32_CONST(50), 0, 0);
    mWithMeshClsn.StartDetectingWater();
    mShouldRender = 1;
    mCarryMatrix = 0;
    mHurtDamage = BMB_HURT_DAMAGE;
    mDetonate = 0;
    mHomeAngleY = mAngle.y;
    return 1;
}

int daBmb_c::Behavior()
{
    int flag;
    int killResult;
    void *other;

    if (mDetonate != 0) {
        Explode();
        return 1;
    }
    if (UpdateEatenByYoshi()) {
        return 1;
    }
    if (UpdateInertVariant()) {
        return 1;
    }

    killResult = UpdateKillByInvincibleChar(mWithMeshClsn, mAnmModel, 0);
    if (killResult != 0) {
        if (killResult == BMB_KILL_EXPLODE) {
            Explode();
        }
        return 1;
    }

    if (mDeathState != ENEMY_DEATH_NONE) {
        UpdateDeath(mWithMeshClsn);
        CheckInteractions();
        flag = mFlags & ACTOR_FLAG_HELD;
        flag = flag != 0;
        if (flag != false) {
            mDeathState = ENEMY_DEATH_NONE;
        } else if (mDeathState != ENEMY_DEATH_NONE) {
            UpdateAttachedPose();
            mdCc_c.Clear();
            mdCc_c.Update();
            return 1;
        }
    }

    UpdateState();
    if (mState != STATE_RESPAWN) {
        if (mVertAccel != 0) {
            if ((mdCc_c.hitFlags & DCC_MEGA_CHARACTER) != 0) {
                Vector3_16 spin;
                daPly_c *player = (daPly_c *)dActor_c::FindWithID(mdCc_c.otherOwner);
                spin.x = -DEG(45);
                spin.y = 0;
                spin.z = 0;
                KillByInvincibleChar(spin, *player, FX32_CONST(50));
                UpdatePos(&mdCc_c);
                UpdateWMClsn(mWithMeshClsn, 0);
                mdCc_c.Clear();
                return 1;
            }

            UpdatePos(&mdCc_c);
            if (gCurrentSublevel == SUBLEVEL_BOMBHEI_MAP && gCurrentStarId == BMB_STAR_FAST_WALK) {
                if (mHorzSpeed == FX32_CONST(5)) {
                    UpdateWMClsn(mWithMeshClsn, BMB_WM_CLSN_MODE_FAST);
                } else {
                    UpdateWMClsn(mWithMeshClsn, BMB_WM_CLSN_MODE);
                }
            } else {
                UpdateWMClsn(mWithMeshClsn, BMB_WM_CLSN_MODE);
            }

            if (mWithMeshClsn.IsOnGround()) {
                if (SurfaceInfo_TestFlag0x20((int *)&mWithMeshClsn.GetFloorResult()->surface)) {
                    Explode();
                    return 1;
                }
                if (mWithMeshClsn.IsOnWall() && mState == STATE_WALK) {
                    BeginTurn();
                }
            }
        }

        killResult = UpdateFuse();
        if (killResult == 0) {
            return 0;
        }

        if (mdCc_c.otherOwner != 0) {
            if ((mdCc_c.hitFlags & DCC_EXPLOSION) != 0) {
                LightFuse(BMB_FUSE_EXPLODE_FRAMES);
            }
            if (mState == STATE_THROWN) {
                unsigned char b = mVariant;
                if (b == BMB_VARIANT_INERT || b == BMB_VARIANT_ACTIVATED) {
                    other = dActor_c::FindWithID(mdCc_c.otherOwner);
                    if (other != 0) {
                        int flag2 = ((dActor_c *)other)->actorID;
                        flag2 = flag2 == BMB_ACTOR_BOMBKING;
                        if (flag2 != false) {
                            LightFuse(BMB_FUSE_CHAIN_FRAMES);
                            mdCc_c.flags |= DCC_EXPLOSION;
                        }
                    }
                }
            }
        }

        UpdateAttachedPose();
        mdCc_c.Clear();
        mdCc_c.Update();
        ExplodeWhenFallenBelowHome();
    }
    return 1;
}

int daBmb_c::Render()
{
    if (mShouldRender != 0) {
        int inYoshiMouth = (mFlags & MFLAG_YOSHI_MOUTH_B) != 0;
        if (!inYoshiMouth) {
            mAnmModel.Render(&mScale);
        }
    }
    return 1;
}

int daBmb_c::CleanupResources()
{
    gBombheiModelFile.Release();
    gBmbWalkAnimFile.Release();
    gBmbCarryAnimFile.Release();
    return 1;
}

void daBmb_c::BeginWalk() {
    mState = STATE_WALK;
    if (mVariant == BMB_VARIANT_STILL)
        mHorzSpeed = 0;
    else
        mHorzSpeed = FX32_CONST(5);
    mAnmModel.SetAnim((BCA_File *)gBmbWalkAnimFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    mTurnTimer = BMB_TURN_TIMER;
    mVertAccel = -FX32_CONST(2);
    mCarrier = 0;
}

static inline int IsGrabbed(daPly_c *player) {
    return player->mGrabbedByActor != 0;
}

void daBmb_c::State0() {
    DecIfAbove0_Short(&mTurnTimer);
    if (mVariant != BMB_VARIANT_STILL) {
        if (mChasePlayer == 0) {
            ApproachLinear(mHorzSpeed, FX32_CONST(5), FX32_CONST(0.1665));
            NoticePlayer();
            if (mChasePlayer != 0) {
                mHorzSpeed = 0;
                mSpeed.y = FX32_CONST(20);
                mState = STATE_NOTICE_HOP;
            } else {
                if (mVariant == BMB_VARIANT_HOME_BOUND) {
                    s16 ang = Vec3_HorzAngle(&mPos, &mHomePos);
                    ApproachLinear(mPrevAngle.y, ang, DEG(2.812));
                    mAngle.y = mPrevAngle.y;
                } else {
                    if (mTurnTimer == 0 || Vec3_Dist(&mPos, &mHomePos) >= FX32_CONST(1280)) {
                        mHorzSpeed = FX32_CONST(5);
                        BeginTurn();
                    }
                }
            }
        } else {
            ApproachLinear(mHorzSpeed, FX32_CONST(16), FX32_ONE);
            s16 target = Vec3_HorzAngle(&mPos, &mChasePlayer->mPos);
            if (mVariant == BMB_VARIANT_ACTIVATED) {
                if (IsGrabbed(mChasePlayer))
                    target = mPrevAngle.y;
            }
            ApproachLinear(mPrevAngle.y, target, DEG(11.25));
            mAngle.y = mPrevAngle.y;
        }
        mAnmModel.speed = mHorzSpeed >> 3;
    }
    mAnmModel.dExtFrameCtrl_c::Advance();
}

extern "C" {
void daBmb_c::BeginTurn() {
    extern int gActorRng;

    mState = STATE_TURN;
    mTurnCount += 1;
    daPly_c *o = mChasePlayer;
    if (o == 0) {
        mTargetAngY = Vec3_HorzAngle(&mPos, &mHomePos);
        if (Vec3_Dist(&mPos, &mHomePos) >= FX32_CONST(1280))
            return;
        unsigned int r = RandomIntInternal(&gActorRng);
        mTargetAngY += (short)(r >> 0x10);
        return;
    }
    mTargetAngY = Vec3_HorzAngle(&mPos, &o->mPos);
}
}

void daBmb_c::State1() {
    if (mChasePlayer == 0) {
        mAnmModel.speed = FX32_CONST(0.5);
        ApproachLinear(mPrevAngle.y, mTargetAngY, DEG(5.625));
    } else {
        mAnmModel.speed = FX32_ONE;
        ApproachLinear(mPrevAngle.y, mTargetAngY, DEG(11.25));
    }
    mAngle.y = mPrevAngle.y;
    mAnmModel.dExtFrameCtrl_c::Advance();
    if (mState == STATE_NOTICE_HOP) return;
    if (mPrevAngle.y != mTargetAngY)
        return;
    BeginWalk();
}

void daBmb_c::State2() {
    if (mWithMeshClsn.JustHitGround()) {
        struct Vector3 v;
        v.x = mPos.x;
        v.y = mPos.y;
        v.z = mPos.z;
        SpawnGroundPuff(&v, 1);
    }
    if (mWithMeshClsn.IsOnGround()) {
        if (mChasePlayer == 0) {
            mHorzSpeed = FX32_CONST(5);
        }
        BeginTurn();
    } else {
        State1();
    }
}

void daBmb_c::BeginCarried() {
    mState = STATE_CARRIED;
    mVertAccel = 0;
    mHorzSpeed = 0;
    mAnmModel.SetAnim((BCA_File *)gBmbCarryAnimFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    LightFuse(BMB_FUSE_FRAMES);
    mdCc_c.flags |= DCC_CHAR_MOVEMENT;
    mdCc_c.flags &= ~DCC_CHAR_PROJECTILE;
}

static inline int IsFlagSet(dActor_c *actor, u32 bit) {
    return (actor->mFlags & bit) != 0;
}

void daBmb_c::State3()
{
    if (IsFlagSet(this, ACTOR_FLAG_THROWN)) {
        Throw();
    } else if (IsFlagSet(this, ACTOR_FLAG_HELD)) {
    } else {
        BeginWalk();
    }
    mAnmModel.dExtFrameCtrl_c::Advance();
}

extern "C" {
typedef struct { int v[4]; } Quad;

extern "C" Quad sThrowHorzSpeeds = {{0x28000, 0x28000, 0x50000, 0x28000}};
extern "C" Quad sThrowVertSpeeds = {{0xa000, 0xa000, 0x1a000, 0xa000}};
}

void daBmb_c::BeginThrown() {
    Quad a1 = sThrowHorzSpeeds;
    Quad a2 = sThrowVertSpeeds;
    daPly_c *p = mCarrier;
    u32 idx = 0;
    if (p != 0) {
        idx = p->param1;
        if (idx > BMB_MAX_THROW_INDEX)
            idx = BMB_MAX_THROW_INDEX;
    }
    mHorzSpeed = a1.v[idx];
    mSpeed.y = a2.v[idx];
    mState = STATE_THROWN;
    mAnmModel.SetAnim((BCA_File *)gBmbWalkAnimFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    mVertAccel = -FX32_CONST(2);
}

int daBmb_c::State4() {
    if (mWithMeshClsn.IsOnGround() == 0) {
        int r = mWithMeshClsn.IsOnWall();
        if (r == 0) return r;
    }
    LightFuse(BMB_FUSE_EXPLODE_FRAMES);
    mHorzSpeed = 0;
    return 0;
}

void daBmb_c::BeginRespawn() {
    u8 variant;

    mFlags &= ~BMB_FLAGS_BASE;
    variant = mVariant;
    if (!(variant < BMB_VARIANT_INERT || variant == BMB_VARIANT_HOME_BOUND)) {
        KillAndTrackInDeathTable();
        return;
    }

    mState = STATE_RESPAWN;
    mHorzSpeed = 0;
    mdCc_c.Clear();

    mFlags &= ~(BMB_FLAGS_YOSHI_MOUTH | MFLAG_CLIP_BEHAVIOR);
    mPos.x = mHomePos.x;
    mPos.y = mHomePos.y;
    mPos.z = mHomePos.z;
    mShouldRender = 0;
    mChasePlayer = 0;
    mCarrier = 0;
    mFuse = 0;
    mScale.x = FX32_ONE;
    mScale.y = FX32_ONE;
    mScale.z = FX32_ONE;
    mAngle.x = 0;
    mAngle.y = 0;
    mAngle.z = 0;
    mPrevAngle.x = 0;
    mPrevAngle.y = 0;
    mPrevAngle.z = 0;

    {
        s16 angle = mHomeAngleY;
        mAngle.y = angle;
        s16 copy = mAngle.y;
        mPrevAngle.y = copy;
    }

    mdCc_c.flags &= ~(DCC_CHAR_MOVEMENT | DCC_EXPLOSION);
    mdCc_c.flags |= DCC_CHAR_PROJECTILE;
    mdCc_c.radius = FX32_CONST(60);
    mdCc_c.height = FX32_CONST(80);

    mWithMeshClsn.SetRadius(FX32_CONST(50));
    mWithMeshClsn.SetHeight(FX32_CONST(50));
    param1 = 0;
}

static inline int IsVsMode(void) {
    return gGameMode == GAME_MODE_VS;
}

void daBmb_c::State5()
{
    if (DistToCPlayer() < FX32_CONST(2000))
        return;
    if ((mFlags & MFLAG_OFF_SCREEN) == 0) {
        if (!IsVsMode())
            return;
    }
    BeginWalk();
    mFlags |= BMB_FLAGS_BASE | MFLAG_CLIP_BEHAVIOR;
    mShouldRender = 1;
}

void daBmb_c::NoticePlayer() {
    daPly_c *pl;
    struct Vector3 v;

    mChasePlayer = 0;
    pl = ClosestPlayer();
    if (!pl) return;
    if (Vec3_Dist(&mPos, &pl->mPos) > FX32_CONST(400))
        return;
    {
        const Vector3 &p = pl->mPos;
        v = p;
    }
    if (AngleDiff(Vec3_HorzAngle(&mPos, &v), mAngle.y) >= mNoticeAngle)
        return;
    mChasePlayer = pl;
    LightFuse(BMB_FUSE_FRAMES);
}

static inline int IsInYoshiMouth(dActor_c *actor) {
    return (actor->mFlags & MFLAG_YOSHI_MOUTH_B) != 0;
}

void daBmb_c::UpdateAttachedPose() {
    extern Matrix4x3 gScratchMtx;

    Vector3 p;
    Vector3 eaterPos;
    Vector3 d;
    Matrix4x3 *src;

    if ((mVariant == BMB_VARIANT_INERT) && ((src = mCarryMatrix) != 0)) {
        mAnmModel.mat4x3 = *src;
    } else {
        daPly_c *player0;
        if ((IsFlagSet(this, ACTOR_FLAG_CARRIED) && ((player0 = mCarrier) != 0)) &&
            (player0->mCarryMatrix != 0)) {
            dExtAnmModel_c *ret = (dExtAnmModel_c *)player0->GetBodyModel();
            u8 idx = 0;
            if (mCarrier->IsFrontSliding() != 0) {
                idx = 1;
            }
            if ((mCarrier->LostGrabbedObject() != 0) &&
                ((((u32)(ret->currFrame << 4)) >> 0x10) < BMB_CARRY_ANIM_FRAME)) {
                idx = 1;
            }
            if (mCarrier->param1 == PLAYER_CHAR_WARIO) {
                idx = (idx + BMB_CARRY_WARIO_ROWS);
            }
            ApproachAsymptoticMinStep(mCarryOff, gBmbCarryOffsets[idx].x, FX32_CONST(0.5), FX32_CONST(1000), FX32_CONST(0.0010));
            ApproachAsymptoticMinStep(&mCarryOff[1], gBmbCarryOffsets[idx].y, FX32_CONST(0.5), FX32_CONST(1000), FX32_CONST(0.0010));
            ApproachAsymptoticMinStep(&mCarryOff[2], gBmbCarryOffsets[idx].z, FX32_CONST(0.5), FX32_CONST(1000), FX32_CONST(0.0010));
            Matrix4x3 *rmtx = UpdateCarry(*mCarrier, *(Vector3 *)mCarryOff);
            mAnmModel.mat4x3 = *rmtx;
        } else {
            mCarryOff[0] = 0;
            mCarryOff[1] = 0;
            mCarryOff[2] = 0;
            Matrix4x3_FromRotationY(&mAnmModel.mat4x3, mAngle.y);
            mAnmModel.mat4x3.t.x = mPos.x >> 3;
            mAnmModel.mat4x3.t.y = mPos.y >> 3;
            mAnmModel.mat4x3.t.z = mPos.z >> 3;
        }
    }
    if (IsFlagSet(this, ACTOR_FLAG_CARRIED) || (mFuse != 0)) {
        p.x = 0;
        p.y = 0;
        p.z = 0;
        gScratchMtx = mAnmModel.mat4x3;
        MTX_Concat43(&mAnmModel.data.transforms[2], &gScratchMtx, &gScratchMtx);
        p.x = gScratchMtx.t.x;
        p.y = gScratchMtx.t.y;
        p.z = gScratchMtx.t.z;
        Vec3_Lsl(&d, &p, BMB_POS_SHIFT);
        p = d;
        if (IsFlagSet(this, ACTOR_FLAG_CARRIED)) {
            mCarryParticle =
                Particle::System::New(mCarryParticle, kPtclBobOmbCarried, p.x, p.y, p.z, 0, 0);
        }
        if (mFuse != 0) {
            if (IsInYoshiMouth(this)) {
                if (mEatingPlayer != 0) {
                    eaterPos = mEatingPlayer->mPos;
                    gScratchMtx = mEatingPlayer->mHeadMatrix;
                    p.x = gScratchMtx.t.x;
                    p.y = gScratchMtx.t.y;
                    p.z = gScratchMtx.t.z;
                    Vec3_LslInPlace(&p, BMB_POS_SHIFT);
                    daPly_c *eater = mEatingPlayer;
                    Vector3_16 rot = eater->mAngle;
                    Vector3_16 head = (const Vector3_16 &)eater->mHeadBoneRot;
                    rot.y = rot.y + DEG(33.75) - head.y;
                    p.x += FX_SinIdx((u16)rot.y >> 4) * BMB_EAT_HEAD_DIST;
                    p.y += FX32_CONST(20);
                    p.y += FX_SinIdx((u16)head.y >> 4) * BMB_EAT_HEAD_LIFT;
                    p.z += FX_CosIdx((u16)rot.y >> 4) * BMB_EAT_HEAD_DIST;
                }
            }
            mFuseParticle =
                Particle::System::New(mFuseParticle, kPtclBobOmbFuse, p.x, p.y, p.z, 0, 0);
        }
    }
    UpdateShadow();
}

void daBmb_c::UpdateShadow() {
    int v;
    int b = (mFlags & MFLAG_YOSHI_MOUTH_B) != 0;
    if (b)
        return;

    v = mPos.y;
    if (mWithMeshClsn.IsOnGround() == 0) {
        dBgCh_Gnd rg;
        rg.SetObjAndPos(mPos, (dActor_c *)0);
        if (rg.DetectClsn() != 0)
            v = rg.clsnY;
    }

    {
        int b2 = (mFlags & ACTOR_FLAG_CARRIED) != 0;
        if (b2) {
            daPly_c *p = mCarrier;
            if (p != 0) {
                if (p->mCarryMatrix != 0)
                    v = p->mPos.y;
            }
        }
    }

    mMatrix.t.x = mPos.x >> 3;
    mMatrix.t.y = v >> 3;
    mMatrix.t.z = mPos.z >> 3;

    DropShadowRadHeight(mShadowModel, mMatrix, mScale.x * BMB_SHADOW_SCALE, FX32_CONST(30), BMB_SHADOW_ALPHA);
}

extern "C" {
void daBmb_c::PickUp(int a1) {
    if (mState == STATE_CARRIED || mState == STATE_THROWN)
        return;
    if (mFuse > BMB_FUSE_EXPLODE_FRAMES || mFuse == 0) {
        mCarrier = (daPly_c *)a1;
        BeginCarried();
    }
}
}

extern "C" {
void daBmb_c::Throw() {
    if (mState != STATE_CARRIED)
        return;
    BeginThrown();
    mPrevAngle.y = mCarrier->mAngle.y;
    mCarrier = 0;
}
}

void daBmb_c::LightFuse(unsigned int count) {
    unsigned int cur = mFuse;
    if (cur == 0 || cur > count) {
        mFuse = (unsigned short)count;
    }
    mFlags &= ~MFLAG_CLIP_BEHAVIOR;
}

int daBmb_c::UpdateFuse() {
    if (DecIfAbove0_Short(&mFuse)) {
        mFuseSound = Sound::PlayLong(mFuseSound, NCS_SEQARC_SCENE, NCS_SE_SCL_BMH_STEAM, mCamSpacePos, 0);
    }

    {
        unsigned short st = mFuse;
        if (st != 0 && st <= BMB_FUSE_EXPLODE_FRAMES) {
            mdCc_c.flags &= ~DCC_YOSHI_TONGUE;
            if (mFuse == 1) {
                Explode();
                return 0;
            }
            {
                int v = ((BMB_FUSE_EXPLODE_FRAMES + 1 - mFuse) << 12) / BMB_FUSE_EXPLODE_FRAMES + FX32_ONE;
                mScale.z = v;
                mScale.y = mScale.z;
                mScale.x = mScale.y;
                mdCc_c.radius = v * BMB_RADIUS;
                mdCc_c.height = v * BMB_HEIGHT;
                mWithMeshClsn.SetRadius(v * BMB_RADIUS);
                mWithMeshClsn.SetHeight(v * BMB_RADIUS);
                ((BgChEvt *)&mWithMeshClsn)->NotifyWallAttacked1(this);
            }
            {
                mdCc_c.flags &= ~DCC_CHAR_PROJECTILE;
                if (mFuse == BMB_FUSE_HURT_FRAME) {
                    mdCc_c.flags |= DCC_EXPLOSION;
                }
            }
        } else {
            CheckInteractions();
        }
    }
    return 1;
}

void daBmb_c::CheckInteractions() {
    int t;
    if (FindEgg(mdCc_c) || (mdCc_c.hitFlags & BMB_HIT_EGG_THROWN)) {
        mFuse = BMB_FUSE_EXPLODE_FRAMES;
        mFlags &= ~MFLAG_CLIP_BEHAVIOR;
        mHorzSpeed = 0;
        return;
    }
    t = (int)GetGrabbingPlayer(&mdCc_c);
    if (t) {
        PickUp(t);
        return;
    }
    t = mdCc_c.hitFlags;
    if (t & DCC_FIRE) {
        LightFuse(BMB_FUSE_EXPLODE_FRAMES);
        return;
    }
    if (!(t & (DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK))) return;
    t = mState;
    if (t < 0) return;
    if (t > BMB_MAX_HIT_STATE) return;
    {
        dActor_c *hitter = dActor_c::FindWithID(mdCc_c.otherOwner);
        if (!hitter) return;
        BeginThrown();
        mPrevAngle.y = hitter->mAngle.y;
        UpdatePos(&mdCc_c);
        mWithMeshClsn.ClearGroundFlag();
    }
}

void daBmb_c::UpdateState() {
    if (mState < STATE_NOTICE_HOP && mAnmModel.file == (BCA_File *)gBmbWalkAnimFile.filePtr) {
        if (mAnmModel.WillHitFrame(0) != 0 || mAnmModel.WillHitFrame(BMB_STEP_FRAME) != 0) {
            PlayBank3SoundAt(NCS_SE_SCT_BMH_WALK, &mCamSpacePos);
        }
    }
    switch (mState) {
    case STATE_WALK:
        State0();
        return;
    case STATE_TURN:
        State1();
        return;
    case STATE_NOTICE_HOP:
        State2();
        return;
    case STATE_CARRIED:
        State3();
        return;
    case STATE_THROWN:
        State4();
        return;
    case STATE_RESPAWN:
        State5();
        return;
    }
}

void daBmb_c::Explode() {
    Vector3 v;
    int y, z, w;
    mdCc_c.flags &= ~DCC_YOSHI_TONGUE;
    y = mPos.y;
    z = mPos.z;
    w = y + FX32_CONST(120);
    v.x = mPos.x;
    v.y = w;
    v.z = z;
    if (mCoinType) {
        dActor_c::Spawn(ACTOR_COIN, BMB_COIN_PARAM, v, 0, mAreaId, -1);
        mCoinType = ENEMY_COIN_NONE;
    }
    PlayBank3SoundAt(NCS_SE_SCT_BMH_EXPLOSION, &mCamSpacePos);
    v.y = mPos.y + FX32_CONST(100);
    Particle::System::NewSimple(kPtclBobOmbExplodeA, v.x, v.y, v.z);
    Particle::System::NewSimple(kPtclBobOmbExplodeB, v.x, v.y, v.z);
    Particle::System::NewSimple(kPtclBobOmbExplodeC, v.x, v.y, v.z);
    Particle::System::NewSimple(kPtclBobOmbExplodeD, v.x, v.y, v.z);
    Particle::System::NewSimple(kPtclBobOmbExplodeE, v.x, v.y, v.z);
    ((BgChEvt *)&mWithMeshClsn)->NotifyWallAttacked1(this);
    if (mCarrier) {
        Vector3 w;
        mCarrier->DropActor();
        w.x = mPos.x;
        w.y = mPos.y;
        w.z = mPos.z;
        mCarrier->Hurt(w, 2, FX32_CONST(12), 1, 0, 1);
        mCarrier = 0;
    } else if (mdCc_c.otherOwner) {
        dActor_c *a = dActor_c::FindWithID(mdCc_c.otherOwner);
        if (a) {
            if (mdCc_c.hitFlags & DCC_PLAYER) {
                Vector3 w;
                w.x = mPos.x;
                w.y = mPos.y;
                w.z = mPos.z;
                ((daPly_c *)a)->Hurt(w, mHurtDamage, FX32_CONST(12), 1, 0, 1);
            }
        }
    }
    if (mEatingPlayer) {
        Vector3 w;
        w.x = mPos.x;
        w.y = mPos.y;
        w.z = mPos.z;
        mEatingPlayer->Hurt(w, mHurtDamage, FX32_CONST(12), 1, 0, 1);
        mEatingPlayer->ClearMouthObject();
        mEatingPlayer = 0;
    }
    BeginRespawn();
}

void daBmb_c::OnTurnIntoEgg(daPly_c &player) {
    if (mCoinType == ENEMY_COIN_PLAIN) {
        Sound::PlayBank3(NCS_SE_SCT_COIN_OUTDOOR, mCamSpacePos);
        GiveCoins(player.mPlayerNo, 1);
        player.Heal(BMB_HEAL_AMOUNT);
    }
    BeginRespawn();
}

void daBmb_c::ExplodeWhenFallenBelowHome() {
    if ((unsigned char)(mVariant + (0x100 - BMB_VARIANT_INERT)) > 1)
        return;
    if (mPos.y >= mHomePos.y - FX32_CONST(300))
        return;
    {
        unsigned short v = mFuse;
        if (v > BMB_FUSE_EXPLODE_FRAMES)
            ;
        else if (v != 0)
            return;
    }
    LightFuse(BMB_FUSE_EXPLODE_FRAMES);
    mVariant = BMB_VARIANT_ACTIVATED;
    mdCc_c.flags &= ~DCC_CHAR_MOVEMENT;
    BeginWalk();
}

void daBmb_c::ChaseClosestPlayer() {
    LightFuse(BMB_FUSE_FRAMES);
    mChasePlayer = ClosestPlayer();
    BeginWalk();
}

int daBmb_c::UpdateEatenByYoshi() {
    daPly_c *player;

    int eatState = UpdateYoshiEat(mWithMeshClsn);
    if (eatState != 0) {
        mFlags &= ~BMB_FLAGS_BASE;

        player = mEatingPlayer;
        if (player != 0) {
            if (player->IsInsideOfCannon() == 0 && player->IsBeingShotOutOfCannon() == 0) {
                if (UpdateFuse() == 0) {
                    mFlags &= ~BMB_FLAGS_YOSHI_MOUTH_U;
                    mEatenByYoshi = 0;
                    return 1;
                }
            } else {
                LightFuse(BMB_FUSE_YOSHI_FRAMES);
            }
        }

        if (mVariant == BMB_VARIANT_INERT) {
            mVariant = BMB_VARIANT_ACTIVATED;
            mState = STATE_WALK;
            mAnmModel.SetAnim((BCA_File *)gBmbWalkAnimFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
            mTurnTimer = BMB_TURN_TIMER;
            mVertAccel = -FX32_CONST(2);
            mdCc_c.flags &= ~DCC_CHAR_MOVEMENT;
        }

        if (eatState == YOSHI_EAT_STATE_HELD) {
            LightFuse(BMB_FUSE_HELD_FRAMES);
        }

        if (eatState == YOSHI_EAT_STATE_SPAT_OUT) {
            if (mWithMeshClsn.IsOnGround() != 0) {
                mUnusedState = BMB_UNUSED_STATE_LANDED;
            }
        }

        if (mEatenByYoshi != 0) {
            if (mSpitOutTimer == BMB_SPIT_OUT_FRAMES) {
                mdCc_c.flags &= ~DCC_YOSHI_TONGUE;
            }
        }

        if (SpawnParticlesIfHitOtherObj(mdCc_c) != 0 ||
            (eatState == YOSHI_EAT_STATE_SPAT_OUT && mWithMeshClsn.IsOnGround() != 0)) {
            LightFuse(BMB_FUSE_EXPLODE_FRAMES);
            mEatenByYoshi = 0;
            return 1;
        }

        mdCc_c.Clear();
        if (mEatenByYoshi != 0) {
            if (mSpitOutTimer == 0) {
                mdCc_c.dCc_c::Update();
            }
        }
        UpdateAttachedPose();
        return 1;
    }
    return 0;
}

int daBmb_c::UpdateInertVariant() {
    if (mVariant == BMB_VARIANT_INERT) {
        if (mCarryMatrix != 0) {
            UpdateAttachedPose();
            return 1;
        }
        UpdatePos(&mdCc_c);
        UpdateWMClsn(mWithMeshClsn, 0);
        UpdateAttachedPose();
        ExplodeWhenFallenBelowHome();
        mdCc_c.Clear();
        mdCc_c.dCc_c::Update();
        if (mWithMeshClsn.JustHitGround()) {
            Vector3 v;
            v.x = mPos.x;
            v.y = mPos.y;
            v.z = mPos.z;
            SpawnGroundPuff(&v, 1);
        }
        if (mWithMeshClsn.IsOnGround() == 0)
            return 1;
        mdCc_c.flags &= ~DCC_CHAR_MOVEMENT;
        mVariant = BMB_VARIANT_ACTIVATED;
        BeginWalk();
        return 1;
    }
    return 0;
}

s32 daBmb_c::OnAimedAtWithEgg() {
    return FX32_CONST(50);
}
