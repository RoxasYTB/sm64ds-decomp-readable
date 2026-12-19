#pragma defer_codegen off

#include "game/game_common.h"
#include "game/actors/platform/falling_block.h"
#include "audio/sound_player.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_query_ground.h"
#include "game/actors/item/power_star.h"
#include "engine/particle/particle_engine.h"
#include "nitro/fx/fx_types.h"

#define OBJ_FALL_BLOCK_RESET_MOTION_STATE_TIMER_FRAMES 4
#define OBJ_FALL_BLOCK_KILL_STATE_TIMER_FRAMES 30
#define OBJ_FALL_BLOCK_ON_HIT_BY_MEGA_CHAR_RESPAWN_DELAY_FRAMES 10
#define OBJ_FALL_BLOCK_ON_HIT_BY_MEGA_CHAR_STATE_TIMER_FRAMES 60
#define OBJ_FALL_BLOCK_INIT_RESOURCES_FROM_STATE_TIMER_FRAMES 4

#define OBJ_FALL_BLOCK_CLSN_SCALE 0x199
#define OBJ_FALL_BLOCK_STAR_ID_PARAM_MASK 0xf
#define OBJ_FALL_BLOCK_PTCL 0x48
#define OBJ_FALL_BLOCK_PTCL_KM2 0x49
#define OBJ_FALL_BLOCK_SHAKE_FRAMES 4
#define OBJ_FALL_BLOCK_FALL_FRAMES 90
#define OBJ_FALL_BLOCK_BOB_PHASE_STEP DEG(67.5)
#define OBJ_FALL_BLOCK_SHAKE_STEP 0x80

enum { ACTOR_FL_KUZURE = 0x53, ACTOR_KM2_KUZURE = 0x8b, ACTOR_STAR = 0xb2 };

#include "engine/file/resource_spec.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/calc.h"
#include "nitro/fx/fx_trigonometry.h"
#include "audio/sound_ids.h"
#include "game/stage/area_ids.h"

#define STATE_WAIT 0
#define STATE_SHAKE 1
#define STATE_FALL 2
#define STATE_GONE 3

#define MFLAG_OFF_SCREEN 0x8

extern "C" {
int AngleDiff(int a, int b);
}

extern signed char gCurrentSublevel;

void daObjFallBlock_c_EmitDeletingDestructor(daObjFallBlock_c *p) {
    delete p;
}

void daObjFallBlock_c_EmitDestructor(daObjFallBlock_c *p) {
    p->~daObjFallBlock_c();
}

static inline int IsActorID(dActor_c *actor, int id) {
    return actor->actorID == id;
}

static inline int IsOffScreen(dActor_c *actor) {
    return (actor->mFlags & MFLAG_OFF_SCREEN) != 0;
}

void daObjFallBlock_c::LinkGroup() {
    if (mGroupLinked != 0)
        return;
    dActor_c *r = dActor_c::FindWithActorID(actorID, 0);
    while (r) {
        if (r != this) {
            Vector3 *b = &r->mPos;
            Vector3 *a = &mPos;
            int ang = Vec3_HorzAngle(a, b);
            if (Vec3_Dist(a, b) < FX32_CONST(150)) {
                if (AngleDiff(ang, mAngle.y) < DEG(90))
                    mNextInGroup = (daObjFallBlock_c *)r;
                else
                    mPrevInGroup = (daObjFallBlock_c *)r;
            }
        }
        r = dActor_c::FindWithActorID(actorID, r);
    }
    mGroupLinked = 1;
}

void daObjFallBlock_c::PollLinkedStar() {
    dActor_c *a = dActor_c::FindWithID(mLinkedStarID);
    if (a == 0) {
        MarkForDestruction();
        return;
    }
    if (static_cast<daStar_c *>(a)->mState == daStar_c::STATE_IDLE)
        mSuppressed = 0;
}

void daObjFallBlock_c::FindLinkedStar() {
    dActor_c *star;
    star = dActor_c::FindWithActorID(ACTOR_STAR, 0);
    while (star) {
        if (static_cast<daStar_c *>(star)->mStarID == (param1 & OBJ_FALL_BLOCK_STAR_ID_PARAM_MASK)) {
            mLinkedStarID = star->uniqueID;
        }
        star = dActor_c::FindWithActorID(ACTOR_STAR, star);
    }
}

void daObjFallBlock_c::ResetMotion() {
    mState = STATE_WAIT;
    mAngle.x = 0;
    mAngle.z = 0;
    mShakeX = 0;
    mTiltVelZ = 0;
    mSpeed.x = 0;
    mSpeed.y = 0;
    mSpeed.z = 0;
    mStateTimer = OBJ_FALL_BLOCK_RESET_MOTION_STATE_TIMER_FRAMES;
}

void daObjFallBlock_c::Kill() {
    Vector3 pos;
    Vector3 dustPos;
    pos.x = mPos.x;
    pos.y = mPos.y;
    pos.z = mPos.z;
    pos.y += FX32_CONST(50);
    u32 id = OBJ_FALL_BLOCK_PTCL;
    if (IsActorID(this, ACTOR_KM2_KUZURE)) {
        id = OBJ_FALL_BLOCK_PTCL_KM2;
    }
    Particle::System::NewSimple(id, pos.x, pos.y, pos.z);
    dustPos.x = pos.x;
    dustPos.y = pos.y;
    dustPos.z = pos.z;
    PoofDustAt(dustPos);
    Sound::PlayBank3(NCS_SE_SCT_BLOCK_BURST, mCamSpacePos);
    mStateTimer = OBJ_FALL_BLOCK_KILL_STATE_TIMER_FRAMES;
    mPos.x = mRestPos.x;
    mPos.y = mRestPos.y;
    mPos.z = mRestPos.z;
    mReady = 0;
}

void daObjFallBlock_c::ApplyModelXyz() {
    Matrix4x3_FromRotationXYZExt(&mModel.mat4x3, mAngle.x, mAngle.y, mAngle.z);
    mModel.mat4x3.t.x = mPos.x >> 3;
    mModel.mat4x3.t.y = mPos.y >> 3;
    mModel.mat4x3.t.z = mPos.z >> 3;
}

void daObjFallBlock_c::OnHitByMegaChar(daPly_c &player) {
    if (mRespawnDelay != 0)
        return;
    Kill();
    mRespawnDelay = OBJ_FALL_BLOCK_ON_HIT_BY_MEGA_CHAR_RESPAWN_DELAY_FRAMES;
    mState = STATE_GONE;
    mStateTimer = OBJ_FALL_BLOCK_ON_HIT_BY_MEGA_CHAR_STATE_TIMER_FRAMES;
}

s32 daObjFallBlock_c::CleanupResourcesFrom(ResourceDescriptor *files) {
    if (mMeshCollider.IsEnabled())
        mMeshCollider.Disable();
    files->model->Release();
    files->collision->Release();
    return 1;
}

s32 daObjFallBlock_c::Render() {
    if (mSuppressed)
        return 1;
    if (mState == STATE_GONE)
        return 1;
    mModel.Render(0);
    return 1;
}

s32 daObjFallBlock_c::Behavior() {
    int all;
    daObjFallBlock_c *p;
    daObjFallBlock_c *q;
    s16 yaw;
    int dist;
    int thresh;
    s16 sinv;
    void *pl;

    if (IsActorID(this, ACTOR_FL_KUZURE)) {
        if (mSuppressed != 0) {
            if (mLinkedStarID == 0)
                FindLinkedStar();
            else
                PollLinkedStar();
            return 1;
        }
    }

    LinkGroup();
    if (mRespawnDelay != 0) {
        if (DecIfAbove0_Byte(&mRespawnDelay) == 0) {
            if (mMeshCollider.IsEnabled() != 0)
                mMeshCollider.Disable();
        }
        return 1;
    }

    if (!IsActorID(this, ACTOR_FL_KUZURE)) {
        if (mPrevInGroup == 0) {
            p = this;
            all = 1;
            while (1) {
                if (p->mReady == 0) {
                    all = 0;
                    break;
                }
                p = p->mNextInGroup;
                if (p == 0)
                    break;
            }
            if (all != 0) {
                q = this;
                while (1) {
                    if (q == 0)
                        break;
                    q->ResetMotion();
                    q = q->mNextInGroup;
                }
            }
        }
    }

    switch (mState) {
    case STATE_WAIT:
        if (mShakeRequested != 0) {
            mReady = 0;
            mStateTimer = OBJ_FALL_BLOCK_SHAKE_FRAMES;
            mState++;
        }
        break;

    case STATE_SHAKE:
        if (DecIfAbove0_Short(&mStateTimer) == 0) {
            mState++;
            Sound::PlayBank3(NCS_SE_SCT_BRIDGEFALL, mCamSpacePos);
            mStateTimer = OBJ_FALL_BLOCK_FALL_FRAMES;
        } else {
            sinv = FX_SinIdx((u16)mBobPhase >> 4);

            mPos.y = mRestPos.y + FX_MUL(sinv, FX32_CONST(25));
            mBobPhase += OBJ_FALL_BLOCK_BOB_PHASE_STEP;
        }
        break;

    case STATE_FALL:
        if (mAngle.x < DEG(5.625)) {
            mShakeX += OBJ_FALL_BLOCK_SHAKE_STEP;
        } else {
            if (mMeshCollider.IsEnabled() != 0)
                mMeshCollider.Disable();
        }
        yaw = mAngle.z;
        if (yaw > -DEG(5.625)) {
            if (yaw < DEG(5.625)) {
                mTiltVelZ += DEG(0.3515625);
            }
        }
        mAngle.x += mShakeX;
        mAngle.z += mTiltVelZ;
        UpdatePos(0);
        if (DecIfAbove0_Short(&mStateTimer) == 0) {
            mPos.x = mRestPos.x;
            mPos.y = mRestPos.y;
            mPos.z = mRestPos.z;
            mState++;
        } else {
            if (mPos.y < mKillY) {
                Kill();
                mPos.x = mRestPos.x;
                mPos.y = mRestPos.y;
                mPos.z = mRestPos.z;
                mState++;
            }
        }
        break;

    case STATE_GONE:
        mPos.x = mRestPos.x;
        mPos.y = mRestPos.y;
        mPos.z = mRestPos.z;
        if (!IsActorID(this, ACTOR_FL_KUZURE)) {
            pl = ClosestPlayer();
            dist = Vec3_HorzDist(&mRestPos, &((dActor_c *)pl)->mPos);
            thresh = FX32_CONST(650);
            if (gCurrentSublevel == SUBLEVEL_EX_L_MAP)
                thresh = FX32_CONST(10);
            if (IsOffScreen(this) && dist > thresh)
                mReady = 1;
            else
                mReady = 0;
        }
        break;

    default:
        break;
    }

    ApplyModelXyz();
    if (mState <= STATE_SHAKE) {
        if (IsClsnInRange(0, 0) != 0)
            UpdateClsnPosAndRot();
    }
    mShakeRequested = 0;
    return 1;
}

s32 daObjFallBlock_c::InitResourcesFrom(ResourceDescriptor *fp) {
    Vector3 v;
    int on;
    int y;

    mModel.SetFile(dExtSimpleModel_c::LoadFile(*fp->model), 1, -1);
    UpdateModelPosAndRotY();
    UpdateClsnPosAndRot();
    mMeshCollider.SetFile(dBgW_Kc::LoadFile(*fp->collision), mClsnMat, OBJ_FALL_BLOCK_CLSN_SCALE, mAngle.y, *fp->clps);
    mMeshCollider.SetStoodOnCallback(&StoodOnCallback);
    v.x = mPos.x;
    y = mPos.y;
    v.y = y;
    v.z = mPos.z;
    v.y = y - FX32_CONST(100);
    {
        dBgCh_Gnd rc;
        rc.SetObjAndPos(v, 0);
        mKillY = v.y;
        if (rc.DetectClsn())
            mKillY = rc.clsnY;
        mVertAccel = -FX32_CONST(4);
        mTerminalVelocity = -FX32_CONST(200);
        on = 1;
        mStateTimer = OBJ_FALL_BLOCK_INIT_RESOURCES_FROM_STATE_TIMER_FRAMES;
        mReady = on;
        mRestPos.x = mPos.x;
        mRestPos.y = mPos.y;
        mRestPos.z = mPos.z;
        mLinkedStarID = 0;
        if (actorID != ACTOR_FL_KUZURE)
            on = 0;
        if (on != 0)
            mSuppressed = 1;
    }
    return 1;
}

void daObjFallBlock_c::RequestShake(dActor_c *other) {
    mShakeRequested = 1;
}

#pragma long_calls on
void daObjFallBlock_c::StoodOnCallback(dBgW *collider, dActor_c *block, dActor_c *other) {
    static_cast<daObjFallBlock_c *>(block)->RequestShake(other);
}
#pragma long_calls off
