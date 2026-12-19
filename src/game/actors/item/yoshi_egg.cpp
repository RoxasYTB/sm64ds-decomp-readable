#pragma defer_codegen off

#include "game/actors/item/yoshi_egg.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "base_types.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "game/game_common.h"
#include "engine/file/shared_file_ref.h"
#include "game/player/player_actor.h"
#include "engine/collision/terrain_query_ground.h"
#include "game/actor/game_actor.h"
#include "engine/collision/terrain_query_actor.h"
#include "engine/collision/hitbox.h"
#include "audio/sound_player.h"
#include "game/actors/item/power_star.h"
#include "game/actors/enemy/whomp.h"
#include "game/actors/enemy/thwomp.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/course_random.h"
#include "nitro/fx/fx_coprocessor.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/calc.h"
#include "nitro/fx/fx_matrix43.h"
#include "audio/sound_ids.h"

#define YEGG_NUM_TARGETS 5
#define YEGG_COIN_COUNT_SHIFT 2
#define YEGG_COIN_COUNT_MASK 0xf
#define YEGG_VARIANT_MASK 3
#define YEGG_TARGET_FLAG 0x10000000
#define YEGG_SHADOW_ALPHA 15
#define YEGG_ALPHA_FULL 0x1f
#define YEGG_FAINT_PLAYER_OPACITY 0xa
#define YEGG_STALL_FRAMES 15
#define YEGG_ROLL_PER_SPEED 0xe39
#define YEGG_MAX_ROLL_SPEED FX32_CONST(32)
#define YEGG_NO_PREV_ANGLE 0xff
#define YEGG_COIN_SPAWN_BEHAVIOR 2
#define YEGG_COIN_SPEED_BASE_PERCENT 100
#define YEGG_COIN_SPEED_SPREAD_PERCENT 50
#define YEGG_HOLD_MIN_STEP FX32_CONST(1000)
#define YEGG_HOLD_STEP 4
#define YEGG_ANGLE_EASE_DIVISOR 8
#define YEGG_TILT_DIVISOR 4
#define YEGG_ANIM_SPEED_MASK 0x3f
#define YEGG_CARRY_OFFSET_X 0x3f
#define YEGG_CARRY_OFFSET_Y 9
#define YEGG_CARRY_OFFSET_Z 0xb
#define YEGG_CARRY_ROT_Z 0xffffb60b
#define YEGG_CARRY_ROT_X 0xfffff3e9
#define YEGG_CARRY_ROT_Y 0xffffd6c1
#define YEGG_SILVER_STAR_PARAM 0x10
#define YEGG_PLAYER_ATTACK_MASK (DCC_GROUND_POUND | DCC_PUNCH | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK | DCC_DIVE | 0x800 | DCC_EGG | DCC_EXPLOSION | 0x20000)
#define YEGG_LARGE_VARIANT 2
#define MFLAG_OFF_SCREEN 0x8
#define MFLAG_YOSHI_MOUTH_B 0x40000

struct dBgPi;

enum {
    ACTOR_DOSUN       = 0xa1,
    ACTOR_BATAN       = 0xa4,
    ACTOR_BATANKING   = 0xa5,
    ACTOR_SILVER_STAR = 0xb3,
    ACTOR_BOMBKING    = 0xbd,
    ACTOR_HOLHEI      = 0xbe,
    ACTOR_PLAYER      = 0xbf,
    ACTOR_KURIKING    = 0xc6,
    ACTOR_KURIBO_L    = 0xca,
    ACTOR_WANWAN      = 0xdb,
    ACTOR_BLUE_COIN   = 0x122,
    ACTOR_WANWAN2     = 0x151
};

typedef void (daYegg_c::*PMF)();
struct Entry { PMF pmf[2]; };
extern Entry sYeggStates[];

extern "C" {
extern AnimFile gYEggRunAnimationFile;
extern AnimFile gYEggWaitAnimationFile;
extern const s16 sEggWobbleDirections[];

extern int dBgCh_Actr_IsOnCeiling(dBgCh_Actr *clsn);
extern ModelFile gYoshiEggModelFile;
extern ModelFile gYoshiCubeEggModelFile;
extern SharedFilePtr *const sEggModelFiles[2];
}

daYegg_c::~daYegg_c() {}

static inline int IsFlagSet(dActor_c *actor, u32 bit) {
    return (actor->mFlags & bit) != 0;
}

static inline int IsOffScreen(dActor_c *actor) {
    return (actor->mFlags & MFLAG_OFF_SCREEN) != 0;
}

static inline int IsInYoshiMouth(dActor_c *actor) {
    return (actor->mFlags & MFLAG_YOSHI_MOUTH_B) != 0;
}

int daYegg_c::HasStarPayout() {
    return ((mParamHigh >> 7) & 1) != 0;
}

int daYegg_c::HasBlueCoinPayout() {
    return ((mParamHigh >> 6) & 1) != 0;
}

unsigned char daYegg_c::GetCoinPayoutCount() {
    return (mParamHigh >> YEGG_COIN_COUNT_SHIFT) & YEGG_COIN_COUNT_MASK;
}

int daYegg_c::IsEvenParamVariant() {
    return (((mParamHigh & YEGG_VARIANT_MASK) - 1) & 1) != 0;
}

static inline int IsActorID(dActor_c *actor, int id) {
    return actor->actorID == id;
}

void daYegg_c::HandleWallHit(int arg) {
    struct dBgPi* cr;
    struct dActor_c* actor;

    cr = ((dBgCh_Actr *)arg)->GetSphereResult();
    if (cr->GetClsnID() == -1)
        return;

    actor = dActor_c::FindWithID(cr->GetClsnID());
    if (actor == 0) return;

    if (IsActorID(actor, ACTOR_DOSUN)) {
        ((daDsn_c *)actor)->mTriggered = 1;
        return;
    }
    if (!IsActorID(actor, ACTOR_BATAN) && !IsActorID(actor, ACTOR_BATANKING))
        return;
    ((daBtn_c *)actor)->OnHitByEgg(this);
}

void daYegg_c::PayOut() {
    unsigned int idx = mPayoutIdx;
    unsigned int n;
    struct Vector3 vec;
    if (idx >= YEGG_NUM_TARGETS) return;
    if (mPayoutDone[idx] != 0) return;
    n = GetCoinPayoutCount();
    {
        int tx = mPos.x;
        int tz = mPos.z;
        int ty = mPos.y + FX32_CONST(40);
        vec.x = tx;
        vec.y = ty;
        vec.z = tz;
    }
    if (n != 0) {
        struct Vector3 v2;
        v2.x = vec.x;
        v2.y = vec.y;
        v2.z = vec.z;
        SpawnCoins(v2, n, FX32_CONST(2), 0);
    }
    if (HasBlueCoinPayout()) {
        struct Vector3 v3;
        v3.x = vec.x;
        v3.y = vec.y;
        v3.z = vec.z;
        SpawnBlueCoins(&v3, 1, FX32_CONST(2), 0);
    }
    mPayoutDone[mPayoutIdx] = 1;
}

void daYegg_c::SpawnBlueCoins(const Vector3 *b, int count, int sl, short heading) {
    unsigned int r;
    int zero;
    dActor_c *coin;
    int rv;
    int prev;
    int i;
    prev = YEGG_NO_PREV_ANGLE;
    if (count > 1) {
        if (sl < FX32_CONST(4.0))
            sl = FX32_CONST(4.0);
    }
    i = 0;
    if (count <= 0)
        return;
    zero = i;
    do {
        coin = dActor_c::Spawn(ACTOR_BLUE_COIN, YEGG_COIN_SPAWN_BEHAVIOR, *b, 0, mAreaId, -1);
        if (coin != 0) {
            do {
                rv = (int)(((unsigned int)RandomIntInternal(&gActorRng.value) >> 16) << 27) >>
                     16;
            } while (rv == prev);
            r = RandomIntInternal(&gActorRng.value);
            r = r >> 16;
            coin->mPrevAngle.x = zero;
            sl = sl * ((r % YEGG_COIN_SPEED_SPREAD_PERCENT) + YEGG_COIN_SPEED_BASE_PERCENT) / YEGG_COIN_SPEED_BASE_PERCENT;
            prev = rv;
            coin->mPrevAngle.y = heading + rv;
            coin->mPrevAngle.z = zero;
            coin->mHorzSpeed = sl;
        }
        i++;
    } while (i < count);
}

void daYegg_c::ExecuteDrop() {
    UpdatePos(&mdCcAc_c);
    if (mWithMeshClsn.IsOnGround())
        this->BurstAndPayOut();
    dBgCh_Actr_UpdateContinuous_Veneer(&mWithMeshClsn);
    mdCcAc_c.Clear();
}

void daYegg_c::EnterDrop() {
    mAnmModel.SetAnim((BCA_File *)gYEggWaitAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    mHorzSpeed = 0;
    mVertAccel = -FX32_CONST(2);
}

void daYegg_c::ExecuteWobble() {
    if (mWobbling != 0) {
        ApproachLinear2(mAngle.x, 0, DEG(5.625));
        ApproachLinear2(mAngle.z, 0, DEG(5.625));
        if (mAngle.x == 0) {
            if (mAngle.y == 0)
                mWobbling = 0;
        }
    } else {
        unsigned char a, b;
        if (mPlayer->GetEggWobble(&a, &b)) {
            unsigned char ip;
            a = a * 2;
            ip = a;
            mAngle.x = b * sEggWobbleDirections[ip];
            mAngle.z = b * sEggWobbleDirections[ip + 1];
            mWobbling = 1;
        }
    }
    if (!mPlayer->IsInsideEgg())
        MarkForDestruction();
    mdCcAc_c.Clear();
    mdCcAc_c.Update();
    if (!mWithMeshClsn.IsOnGround())
        UpdatePos(&mdCcAc_c);
    dBgCh_Actr_UpdateContinuous_Veneer(&mWithMeshClsn);
}

void daYegg_c::EnterWobble() {
    mHorzSpeed = 0;
    mAnmModel.SetAnim((BCA_File *)gYEggWaitAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
}

void daYegg_c::SeekStraight() {
    dActor_c *o;
    u32 id;
    s32 flag;
    s32 b;
    u32 fb0;
    s32 onwall;
    Vector3_16f rot;

    id = mTargetId;
    o = 0;
    if (id != 0)
        o = dActor_c::FindWithID(id);
    if (o != 0) {
        b = ((o->mFlags & YEGG_TARGET_FLAG) != 0);
        if (b == 0) {
            PayOut();
            this->ChangeYeggState(daYegg_STATE_SEEK);
            return;
        }
    }
    fb0 = mFlags;
    flag = 0;
    b = ((fb0 & daYegg_FLAG_ATTACHED) != 0);
    if (b == 0) {
        b = ((fb0 & daYegg_FLAG_DROPPED) != 0);
        if (b != 0) {
            this->ChangeYeggState(daYegg_STATE_DROP);
        } else {
            b = ((fb0 & daYegg_FLAG_FLYING) != 0);
            if (b != 0) {
                Vector3 pos(mPos.x, mPos.y + FX32_CONST(40), mPos.z);
                rot.x = FX_SinIdx((u16)mAngle.y >> 4);
                rot.y = 0;
                rot.z = FX_CosIdx((u16)mAngle.y >> 4);
                mParticleHandle = Particle::System::New(mParticleHandle, kPtclYoshiEggTrail, pos.x,
                                                        pos.y, pos.z, &rot, 0);
                mSoundHandle = Sound::PlayLong(mSoundHandle, NCS_SEQARC_SCENE, NCS_SE_SCL_BOXSLIDE_S, mCamSpacePos, 0);
                flag = 1;
                UpdateTilt();
                if (HandleCylinderHit() != 0)
                    return;
                onwall = mWithMeshClsn.IsOnWall();
                if ((onwall | dBgCh_Actr_IsOnCeiling(&mWithMeshClsn)) != 0) {
                    this->BurstAndPayOut();
                    return;
                }
            }
        }
    }
    if (IsStalled() != 0) {
        this->BurstAndPayOut();
        return;
    }
    mdCcAc_c.Clear();
    if (flag == 1)
        mdCcAc_c.Update();
    UpdatePos(&mdCcAc_c);
    dBgCh_Actr_UpdateContinuous_Veneer(&mWithMeshClsn);
}

void daYegg_c::SeekHoming() {
    dActor_c *o;
    s32 flag;
    s32 b;
    u32 fb0;

    o = 0;
    if (mTargetId != 0)
        o = dActor_c::FindWithID(mTargetId);
    if (o != 0) {
        b = ((o->mFlags & YEGG_TARGET_FLAG) != 0);
        if (b == 0) {
            this->ChangeYeggState(daYegg_STATE_SEEK);
            return;
        }
    }
    if (mTargetId != 0 && o == 0) {
        this->ChangeYeggState(daYegg_STATE_SEEK);
        return;
    }
    fb0 = mFlags;
    flag = 0;
    b = ((fb0 & daYegg_FLAG_ATTACHED) != 0);
    if (b == 0) {
        b = ((fb0 & daYegg_FLAG_DROPPED) != 0);
        if (b != 0) {
            this->ChangeYeggState(daYegg_STATE_DROP);
        } else {
            b = ((fb0 & daYegg_FLAG_FLYING) != 0);
            if (b != 0) {
                if (mWithMeshClsn.GetResultFlag1() != 0) {
                    HandleWallHit((int)&mWithMeshClsn);
                    this->BurstAndPayOut();
                    return;
                }
                if (o != 0) {
                    Vector3 aimPos = o->OnAimedAtWithEggReturnVec();
                    if (ApproachLinear(mPos, aimPos, mHorzSpeed) != 0) {
                        switch (o->actorID) {
                        case ACTOR_BOMBKING:
                        case ACTOR_HOLHEI:
                        case ACTOR_KURIKING:
                        case ACTOR_KURIBO_L:
                        case ACTOR_WANWAN:
                        case ACTOR_WANWAN2:
                            this->BurstAndPayOut();
                            return;
                        default:
                            PayOut();
                            this->ChangeYeggState(daYegg_STATE_SEEK);
                            return;
                        }
                    }
                    mAngle.y = Vec3_HorzAngle(&mPos, &aimPos);
                }
                Particle::RunningSlidingDustAt(mPos.x, mPos.y, mPos.z);
                flag = 1;
                if (HandleCylinderHit() != 0)
                    return;
            }
        }
    }
    if (IsStalled() != 0) {
        this->BurstAndPayOut();
        return;
    }
    mdCcAc_c.Clear();
    if (flag == 1)
        mdCcAc_c.Update();
    if (o == 0)
        UpdatePos(&mdCcAc_c);
    dBgCh_Actr_UpdateContinuous_Veneer(&mWithMeshClsn);
}

void daYegg_c::ExecuteSeek() {
    if (IsEvenParamVariant())
        SeekStraight();
    else
        SeekHoming();
}

void daYegg_c::EnterSeek() {
    dActor_c *r5;
    mTargetId = 0;
    mAnmModel.SetAnim((BCA_File *)gYEggRunAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    mHorzSpeed = FX32_CONST(100);
    if (!IsEvenParamVariant()) {
        mVertAccel = 0;
        r5 = (dActor_c *)FindTarget(0, 0x7d0000);
        mWithMeshClsn.SetRadius(FX32_CONST(42));
    } else {
        mVertAccel = -FX32_CONST(10);
        r5 = (dActor_c *)FindTarget(0, 0xfa0000);
    }
    if (r5) {
        mAngle.y = Vec3_HorzAngle(&mPos, &r5->mPos);
    } else {
        if (mTargetedCount) {
            if (!IsEvenParamVariant())
                this->BurstAndPayOut();
        }
    }
    mdCcAc_c.Init(this, FX32_CONST(100), FX32_CONST(200), DCC_EGG | DCC_ENEMY, 0);
    mPrevAngle.y = mAngle.y;
}

void daYegg_c::ExecuteFollowPlayer() {
    Vector3 in, out;
    daPly_c *com;
    const Vector3 *p;
    Vector3 t1, t2;
    Vector3 v1, v2;
    Vector3 sumA, sumB, sumC;

    com = mPlayer;
    mHoldOffsetZ = -FX32_CONST(104);
    p = &com->mSpeed;
    mSpeed.x = p->x;
    mSpeed.y = p->y;
    mSpeed.z = p->z;
    mHorzSpeed = com->mHorzSpeed;

    if (DecIfAbove0_Byte(&mHoldFreezeTimer) == 0) {
        in.x = 0; in.y = 0; in.z = 0;
        out.x = 0; out.y = 0; out.z = 0;
        in.z = mHoldOffsetZ;

        Matrix4x3_FromRotationZXYExt(&gScratchMtx, mEasedAngleX, mEasedAngleY, mEasedAngleZ);
        MTX_MultVec43(&in, &gScratchMtx, &out);

        if (mPlayer->mClimbClsn != 0 || (mPlayer)->IsHangingFromCeiling() != 0 ||
            mPlayer->IsHangingFromLedge() != 0) {
            if (mWithMeshClsn.IsOnGround() != 0) {
                mGoalAngleX = mPlayer->mAngle.x;
                mGoalAngleZ = mPlayer->mAngle.z;
                {
                    const Vector3 &a = com->mPrevPos;
                    const Vector3 &b = com->mPos;
                    t1 = a;
                    t2 = b;
                }
                Vec3_Add(&sumA, &com->mPos, &out);
                mHoldTarget.x = sumA.x;
                mHoldTarget.y = sumA.y;
                mHoldTarget.z = sumA.z;
            } else {
                mGoalAngleX = -DEG(90);
                mGoalAngleZ = 0;
                Vec3_Add(&sumB, &com->mPos, &out);
                mHoldTarget.x = sumB.x;
                mHoldTarget.y = sumB.y;
                mHoldTarget.z = sumB.z;
            }
        } else {
            mGoalAngleX = com->mAngle.x;
            mGoalAngleZ = com->mAngle.z;
            {
                const Vector3 &a = com->mPrevPos;
                const Vector3 &b = com->mPos;
                v1 = a;
                v2 = b;
            }
            if (Vec3_HorzDist(&v1, &v2) >= FX32_CONST(5)) {
                mGoalAngleY = Vec3_HorzAngle(&v1, &v2);
            }
            Vec3_Add(&sumC, &com->mPos, &out);
            mHoldTarget.x = sumC.x;
            mHoldTarget.y = sumC.y;
            mHoldTarget.z = sumC.z;
        }
        mHoldFreezeTimer = 0;
    }

    {
        int fd = FX_Div(FX32_ONE, FX32_CONST(3));
        ApproachAsymptoticMinStep(&mPos.x, mHoldTarget.x, fd, YEGG_HOLD_MIN_STEP, YEGG_HOLD_STEP);
        ApproachAsymptoticMinStep(&mPos.y, mHoldTarget.y, fd, YEGG_HOLD_MIN_STEP, YEGG_HOLD_STEP);
        ApproachAsymptoticMinStep(&mPos.z, mHoldTarget.z, fd, YEGG_HOLD_MIN_STEP, YEGG_HOLD_STEP);
    }

    ApproachAngle(&mEasedAngleX, mGoalAngleX, YEGG_ANGLE_EASE_DIVISOR, DEG(90), DEG(1.40625));
    ApproachAngle(&mEasedAngleY, mGoalAngleY, YEGG_ANGLE_EASE_DIVISOR, DEG(90), DEG(1.40625));
    ApproachAngle(&mEasedAngleZ, mGoalAngleZ, YEGG_ANGLE_EASE_DIVISOR, DEG(90), DEG(1.40625));

    mAngle.y = mEasedAngleY;

    {
        int v98 = mHorzSpeed;
        int t = v98 >> 5;
        if (t > FX32_ONE) t = FX32_ONE;
        if (t < 0) t = 0;
        t = (t + FX32_ONE) >> 8;
        unsigned char byteVal = t;
        int idx = byteVal & YEGG_ANIM_SPEED_MASK;
        int speed = idx << 8;
        if (mPlayer->mIsAirborne != 0) speed = 0;
        if (v98 != 0) {
            mAnmModel.SetAnim((BCA_File *)gYEggRunAnimationFile.filePtr, ANIM_LOOP, speed, 0);
        } else {
            mAnmModel.SetAnim((BCA_File *)gYEggWaitAnimationFile.filePtr, ANIM_LOOP, speed, 0);
        }
    }

    if (IsEvenParamVariant() == 0) {
        int a4 = mSpeed.x;
        if (a4 < 0) a4 = -a4;
        mSpeed.x = a4;
        int ac = mSpeed.z;
        if (ac < 0) ac = -ac;
        mSpeed.z = ac;
        a4 = mSpeed.x;
        if (a4 > YEGG_MAX_ROLL_SPEED) {
            a4 = YEGG_MAX_ROLL_SPEED;
            mSpeed.x = a4;
        }
        a4 = mSpeed.x;
        {
            int fd1 = FX_Div(a4, FX32_CONST(32));
            int r1 = FX_MUL(fd1, YEGG_ROLL_PER_SPEED);
            short a4ang = (-r1);
            ac = mSpeed.z;
            if (ac > YEGG_MAX_ROLL_SPEED) {
                ac = YEGG_MAX_ROLL_SPEED;
                mSpeed.z = ac;
            }
            ac = mSpeed.z;
            {
                int fd2 = FX_Div(ac, FX32_CONST(32));
                int r2 = FX_MUL(fd2, YEGG_ROLL_PER_SPEED);
                mAngle.x = a4ang;
                mAngle.z = r2;
            }
        }
    } else {
        UpdateTilt();
    }

    mdCcAc_c.Clear();
    {
        int dist = Vec3_Dist(&mPos, &com->mPos);
        if (mPlayer->mIsNoControl != 0) return;
        if (dist >= FX32_CONST(400)) return;
        dBgCh_Actr_UpdateDiscreteNoLava_veneer(&mWithMeshClsn);
    }
}

void daYegg_c::EnterFollowPlayer() {
    daPly_c *src;
    int* sp;
    short* m;
    src = mPlayer;
    sp = &src->mPos.x;
    mPos.x = sp[0];
    mPos.y = sp[1];
    mPos.z = sp[2];
    src = mPlayer;
    mAngle.y = src->mAngle.y;
    mHoldTarget.x = mPos.x;
    mHoldTarget.y = mPos.y;
    mHoldTarget.z = mPos.z;
    src = mPlayer;
    m = &src->mAngle.x;
    mGoalAngleX = m[0];
    mGoalAngleY = m[1];
    mGoalAngleZ = m[2];
    src = mPlayer;
    m = &src->mAngle.x;
    mEasedAngleX = m[0];
    mEasedAngleY = m[1];
    mEasedAngleZ = m[2];
}

void daYegg_c::ChangeYeggState(int i) {
    mState = i;
    int j = mState;
    (this->*sYeggStates[j].pmf[0])();
}

void daYegg_c::RunState() {
    int j = mState;
    (this->*sYeggStates[j].pmf[1])();
}

int daYegg_c::IsStalled() {
    fx32 d = Vec3_HorzDist(&mLastPos, &mPos);
    mLastPos.x = mPos.x;
    mLastPos.y = mPos.y;
    mLastPos.z = mPos.z;
    if (d < FX32_CONST(50)) {
        if (DecIfAbove0_Byte(&mStallTimer) == 0)
            return 1;
    } else {
        mStallTimer = YEGG_STALL_FRAMES;
    }
    return 0;
}

void daYegg_c::UpdateTilt() {
    short e4 = 0;
    short e6 = 0;
    if (mWithMeshClsn.IsOnGround()) {
        struct Vector3 n;
        dBgPi *fr = mWithMeshClsn.GetFloorResult();
        fr->surface.CopyNormalTo(n);
        e4 = GetPitchAlongHeading(&n, mAngle.y);
        e6 = GetPitchAlongHeading(&n, (mAngle.y - DEG(90)));
    } else {
        if (mState == 0) {
            daPly_c *p = mPlayer;
            if (p != 0) {
                e4 = p->mAngle.x;
                e6 = p->mAngle.z;
            }
        }
    }
    UpdateAngle(mAngle.x, e4, YEGG_TILT_DIVISOR, DEG(22.5));
    UpdateAngle(mAngle.z, e6, YEGG_TILT_DIVISOR, DEG(22.5));
}

void daYegg_c::UpdateShadow() {
    Vector3 v;
    int r5;
    int r4;

    if (mPlayer->mOpacity < 1)
        return;

    v.x = mPos.x;
    v.y = mPos.y;
    v.z = mPos.z;
    v.y += FX32_CONST(40);
    dBgCh_Gnd rg;
    rg.SetObjAndPos(v, 0);
    r4 = v.y;
    if (rg.DetectClsn())
        r4 = rg.clsnY;
    r5 = mPos.y - r4;
    if (r5 <= FX32_CONST(1)) r5 = FX32_CONST(1);
    r4 = FX32_CONST(80) - FX_MUL(r5, FX32_CONST(0.09375));
    if (r4 < FX32_CONST(10)) r4 = FX32_CONST(10);
    Matrix4x3_FromRotationY(&mShadowMtx, mAngle.y);
    mShadowMtx.t.x = mPos.x >> 3;
    mShadowMtx.t.y = mPos.y >> 3;
    mShadowMtx.t.z = mPos.z >> 3;
    if (!IsInYoshiMouth(this) && mPlayer->mClimbClsn == 0 && !(mPlayer)->IsHangingFromCeiling() &&
        !mPlayer->IsHangingFromLedge()) {
        if (IsEvenParamVariant() == 0) {
            DropShadowRadHeight(mShadowModel, mShadowMtx, r4, r5 + FX32_CONST(40), YEGG_SHADOW_ALPHA);
        } else {
            DropShadowScaleXYZ(mShadowModel, mShadowMtx, r4, r5 + FX32_CONST(40), r4, YEGG_SHADOW_ALPHA);
        }
    }
}

void daYegg_c::UpdateModelMatrix() {
    int on = (mFlags & daYegg_FLAG_ATTACHED) != 0;
    if (on && mPlayer) {
        Vector3 v(0, 0, 0);
        gScratchMtx = *mPlayer->mCarryMatrix;
        Matrix4x3_ApplyInPlaceToTranslation(&gScratchMtx, YEGG_CARRY_OFFSET_X, YEGG_CARRY_OFFSET_Y, YEGG_CARRY_OFFSET_Z);
        Matrix4x3_ApplyInPlaceToRotationZXYExt(&gScratchMtx, YEGG_CARRY_ROT_Z, YEGG_CARRY_ROT_X, YEGG_CARRY_ROT_Y);
        v.x = gScratchMtx.t.x;
        v.y = gScratchMtx.t.y;
        v.z = gScratchMtx.t.z;
        mPos.x = v.x << 3;
        mPos.y = v.y << 3;
        mPos.z = v.z << 3;
        return;
    }
    Matrix4x3_FromTranslation(&gScratchMtx, FX_MUL(mPos.x, FX32_CONST(0.125)),
                              FX_MUL(mPos.y + FX32_CONST(20), FX32_CONST(0.125)),
                              FX_MUL(mPos.z, FX32_CONST(0.125)));
    Matrix4x3_ApplyInPlaceToRotationXYZExt(&gScratchMtx, mAngle.x, mAngle.y, mAngle.z);
    mAnmModel.mat4x3 = gScratchMtx;
}

int daYegg_c::FindTarget(int a1, int best) {
    dActor_c *found;
    dActor_c *actor;
    int matched;

    struct P { int a, b, c, d; };

    volatile struct P _p;
    struct P *_q = const_cast<struct P *>(&_p);

    if (mTargetedCount >= YEGG_NUM_TARGETS) {
        if (IsEvenParamVariant() == 0) {
            this->BurstAndPayOut();
        }
        return 0;
    }

    found = 0;
    for (actor = dActor_c::Next(0); actor != 0; actor = dActor_c::Next(actor)) {
        if (actor == this)
            continue;
        if (actor == (dActor_c *)mPlayer)
            continue;
        if (!IsFlagSet(actor, YEGG_TARGET_FLAG))
            continue;
        if (IsOffScreen(actor))
            continue;
        matched = 0;
        for (int i = 0; i < YEGG_NUM_TARGETS; i++) {
            int bv = mTargetedIds[i];
            if (bv == actor->uniqueID)
                matched = 1;
        }
        if (matched != 0)
            continue;
        if (IsEvenParamVariant() != 0) {
            if (actor->Virtual50() == 0)
                continue;
        }
        {
            int d = Vec3_Dist(&mPos, &actor->mPos);
            if (d < best) {
                best = d;
                found = actor;
            }
        }
    }
    if (found != 0) {
        int idx = mTargetedCount;
        mTargetedIds[idx] = found->uniqueID;
        mTargetId = found->uniqueID;
        mTargetedCount += 1;
    }
    return (int)found;
}

void daYegg_c::BurstAndPayOut() {
    struct Vector3 pos;
    char* spawned;
    int xv, zv, yv, sy;

    if (mBurstDone != 0)
        return;

    PayOut();

    yv = mPos.y;
    zv = mPos.z;
    sy = yv + FX32_CONST(40);
    xv = mPos.x;
    pos.x = xv;
    pos.y = sy;
    pos.z = zv;
    if (HasStarPayout() != 0) {
        UntrackStar(mStarSlot);

        spawned = (char *)dActor_c::Spawn(ACTOR_SILVER_STAR, YEGG_SILVER_STAR_PARAM, pos, 0, mPlayer->mAreaId, -1);
        if (spawned != 0) {
            ((daStar_c *)spawned)->SeekNewMarker(mPlayer, 1);
        }
    }

    Particle::System::NewSimple(kPtclYoshiEggBreakA, mPos.x, mPos.y, mPos.z);
    Particle::System::NewSimple(kPtclYoshiEggBreakB, mPos.x, mPos.y, mPos.z);
    Particle::System::NewSimple(kPtclYoshiEggBreakC, mPos.x, mPos.y, mPos.z);
    Particle::System::NewSimple(kPtclYoshiEggBreakD, mPos.x, mPos.y, mPos.z);
    MarkForDestruction();
    Sound::PlayCharVoice(0, NCS_SE_PT_YOSSY_EGG_BURST, mCamSpacePos);

    mBurstDone = 1;
}

static inline int IsPlayerActor(dActor_c *actor) {
    return actor->actorID == ACTOR_PLAYER;
}

int daYegg_c::HandleCylinderHit() {
    daPly_c *actor;
    struct dActor_c* other;
    u32 id;
    u32 flags;
    u16 type;

    id = mdCcAc_c.otherOwner;
    if (id != 0) {
        actor = static_cast<daPly_c *>(dActor_c::FindWithID(id));
        if (actor != 0 && actor != (struct dActor_c *)mPlayer) {
            {
                if (IsPlayerActor(actor)) {
                    flags = mdCcAc_c.hitFlags;
                    if (flags & DCC_YOSHI_TONGUE) {
                        this->ChangeYeggState(daYegg_STATE_DROP);
                        return 1;
                    }
                    if (!(flags & YEGG_PLAYER_ATTACK_MASK)) {
                        struct Vector3 pos;
                        pos.x = mPos.x;
                        pos.y = mPos.y;
                        pos.z = mPos.z;
                        actor->Hurt(pos, 1, FX32_CONST(12), 1, 0, 1);
                    }
                }
            }

            type = actor->actorID;
            switch (type) {
            case ACTOR_BOMBKING:
            case ACTOR_HOLHEI:
            case ACTOR_KURIKING:
            case ACTOR_KURIBO_L:
            case ACTOR_WANWAN:
            case ACTOR_WANWAN2:
                this->BurstAndPayOut();
                return 1;
            }

            other = 0;
            id = mTargetId;
            if (id != 0) {
                other = dActor_c::FindWithID(id);
            }
            if (other == actor) {
                PayOut();
                this->ChangeYeggState(daYegg_STATE_SEEK);
                return 1;
            }
        }
    }
    return 0;
}

int daYegg_c::CleanupResources()
{
    gYEggRunAnimationFile.Release();
    gYEggWaitAnimationFile.Release();
    if (HasBlueCoinPayout() != 0)
        UnloadBlueCoinModel();
    return 1;
}

int daYegg_c::Render()
{
    if (IsInYoshiMouth(this))
        return 1;

    if (mPlayer->IsInsideOfCannon())
        return 1;
    if (mPlayer->mOpacity < 1)
        return 1;
    mAnmModel.Render(0);
    return 1;
}

int daYegg_c::Behavior()
{
    Vector3 vin;
    Vector3 vmid;
    Vector3 vout;
    RunState();
    mAnmModel.Advance();
    if (mState != daYegg_STATE_SEEK) {
        if (mPlayer->mOpacity < YEGG_FAINT_PLAYER_OPACITY) {
            s16 *ang;
            vin.z = 0;
            vin.z = -FX32_CONST(104);
            vin.x = 0;
            vin.y = 0;
            vmid.x = 0;
            vmid.y = 0;
            vmid.z = 0;
            ang = &mPlayer->mAngle.x;
            Matrix4x3_FromRotationZXYExt(&gScratchMtx, ang[0], ang[1], ang[2]);
            MTX_MultVec43(&vin, &gScratchMtx, &vmid);
            Vec3_Add(&vout, &mPlayer->mPos, &vmid);
            mPos.x = vout.x;
            mPos.y = vout.y;
            mPos.z = vout.z;
        }
        mAnmModel.ApplyOpacity(mPlayer->mOpacity, 0);
    } else {
        mAnmModel.ApplyOpacity(YEGG_ALPHA_FULL, 0);
    }
    UpdateModelMatrix();
    UpdateShadow();
    if (mPayoutDone[mPayoutIdx] != 0)
        mPayoutIdx++;
    if (mPayoutIdx >= YEGG_NUM_TARGETS) {
        this->BurstAndPayOut();
    }
    return 1;
}

int daYegg_c::InitResources()
{
    int idx;
    int i;

    mParamHigh = (param1 >> 4);

    idx = 0;
    if (IsEvenParamVariant() != 0)
        idx = 1;

    dExtFrameCtrl_c::LoadFile(gYEggRunAnimationFile);
    dExtFrameCtrl_c::LoadFile(gYEggWaitAnimationFile);
    if (mAnmModel.SetFile((BMD_File *)sEggModelFiles[idx]->filePtr, 1, -1) == 0)
        return 0;

    if (IsEvenParamVariant() == 0) {
        if (mShadowModel.InitCylinder() == 0)
            return 0;
    } else {
        if (mShadowModel.InitCuboid() == 0)
            return 0;
    }

    mAnmModel.SetAnim((BCA_File *)gYEggWaitAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);

    mAreaId = -1;
    mSpawnPos.x = mPos.x;
    mSpawnPos.y = mPos.y;
    mSpawnPos.z = mPos.z;
    mVertAccel = -FX32_CONST(2);
    mTerminalVelocity = -FX32_CONST(60);
    mState = param1 & YEGG_VARIANT_MASK;

    switch (mState) {
    case 0:
    case 1:
        mScale.x = FX32_ONE;
        mScale.y = FX32_ONE;
        mScale.z = FX32_ONE;
        mdCcAc_c.Init(this, FX32_CONST(70), FX32_CONST(140), DCC_CHAR_MOVEMENT | DCC_ENEMY, DCC_YOSHI_TONGUE | DCC_ENEMY | DCC_PLAYER_INTERACT);
        mWithMeshClsn.Init(this, FX32_CONST(40), FX32_CONST(40), 0, 0);
        break;
    case YEGG_LARGE_VARIANT:
        mScale.x = FX32_CONST(2);
        mScale.y = FX32_CONST(2);
        mScale.z = FX32_CONST(2);
        mdCcAc_c.Init(this, FX32_CONST(120), FX32_CONST(160), DCC_CHAR_MOVEMENT | DCC_ENEMY, DCC_YOSHI_TONGUE | DCC_ENEMY | DCC_PLAYER_INTERACT);
        mWithMeshClsn.Init(this, FX32_CONST(100), FX32_CONST(100), 0, 0);
        break;
    default:
        break;
    }

    for (i = 0; i < YEGG_NUM_TARGETS; i++)
        mTargetedIds[i] = 0;

    mEasedAngleX = mAngle.x;
    mEasedAngleY = mAngle.y;
    mEasedAngleZ = mAngle.z;
    mGoalAngleX = mAngle.x;
    mGoalAngleY = mAngle.y;
    mGoalAngleZ = mAngle.z;
    mStallTimer = YEGG_STALL_FRAMES;

    if (HasBlueCoinPayout() != 0)
        LoadBlueCoinModel();
    if (HasStarPayout() != 0)
        mStarSlot = TrackStar(0, 1);
    return 1;
}

daYegg_c *daYegg_c_classInit(void) {
    return new daYegg_c;
}

Entry sYeggStates[4] = {
    {&daYegg_c::EnterFollowPlayer, &daYegg_c::ExecuteFollowPlayer},
    {&daYegg_c::EnterSeek, &daYegg_c::ExecuteSeek},
    {&daYegg_c::EnterWobble, &daYegg_c::ExecuteWobble},
    {&daYegg_c::EnterDrop, &daYegg_c::ExecuteDrop},
};

SharedFilePtr *const sEggModelFiles[2] = {
    &gYoshiEggModelFile,
    &gYoshiCubeEggModelFile,
};

const short sEggWobbleDirections[8] = {0x800, 0x0, -0x800, 0x0, 0x0, 0x800, 0x0, -0x800};
