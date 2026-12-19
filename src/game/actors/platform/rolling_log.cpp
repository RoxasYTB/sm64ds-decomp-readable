#pragma defer_codegen off

#include "game/game_common.h"
#include "game/actors/platform/rolling_log.h"
#include "game/player/player_actor.h"
#include "engine/file/shared_file_ref.h"
#include "audio/sound_player.h"
#include "engine/collision/terrain_world.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/math/calc.h"

#include "engine/file/resource_spec.h"
#include "engine/math/matrix_stack.h"
#include "audio/sound_ids.h"

#define OBJ_MARUTA_UPDATE_ROLLING_HIT_TIMER_FRAMES 10
#define OBJ_MARUTA_UPDATE_ROLLING_SOUND_TIMER_FRAMES 14
#define OBJ_MARUTA_HANDLE_PLAYER_CONTACT_HIT_TIMER_FRAMES 120

#define OBJ_MARUTA_MEGA_KILL_ANGLE -0x1500
#define OBJ_MARUTA_ROLL_STEP 0x10
#define OBJ_MARUTA_ROLL_IDLE 0x100
#define OBJ_MARUTA_ROLL_MAX 0x200
#define OBJ_MARUTA_ROLL_PHASE_MASK 0x1fff
#define OBJ_MARUTA_ROLL_SOUND_PHASE 0x210
#define MFLAG_OFF_SCREEN 0x8

enum daObjMaruta_c_ActorId {
    ACTOR_HM_MARUTA = 102,
    ACTOR_PLAYER = 191,
};

void PlayBank3SoundAtPosition(unsigned int a, const Vector3 *b);
extern "C" int AngleDiff(int a, int b);

void daObjMaruta_c_EmitDeletingDestructor(daObjMaruta_c *p) {
    delete p;
}

void daObjMaruta_c_EmitDestructor(daObjMaruta_c *p) {
    p->~daObjMaruta_c();
}

void daObjMaruta_c::OnHitByMegaChar(daPly_c &player) {
    player.IncMegaKillCount();
    PlayBank3SoundAtPosition(NCS_SE_SCT_HIT_LARGE, &mCamSpacePos);
    KillByMegaChar(player);
}

void daObjMaruta_c::UpdateModelTransform() {
    Matrix4x3_FromRotationXYZExt(&mModel.mat4x3, mAngle.x, mAngle.y, mAngle.z);
    mModel.mat4x3.t.x = mPos.x >> 3;
    mModel.mat4x3.t.y = mPos.y >> 3;
    mModel.mat4x3.t.z = mPos.z >> 3;
}

int daObjMaruta_c::CleanupResourcesFrom(ResourceDescriptor *arg) {
    if (mMeshCollider.IsEnabled())
        mMeshCollider.Disable();
    arg->model->Release();
    arg->collision->Release();
    return 1;
}

s32 daObjMaruta_c::Render() {
    mModel.Render(0);
    return 1;
}

static inline int IsActorID(dActor_c *actor, int id) {
    return actor->actorID == id;
}

int daObjMaruta_c::UpdateRolling(const int *maxDist) {
    Vector3 offset;
    int len;
    int ang;
    s16 v;
    int horz;

    if (UpdateKillByMegaChar(OBJ_MARUTA_MEGA_KILL_ANGLE, 0, 0, 0) != 0)
        return 1;
    if ((int)((mFlags & MFLAG_OFF_SCREEN) != 0) != 0)
        return 1;

    if (mHitByPlayer == 0) {
        if (DecIfAbove0_Byte(&mHitTimer)) {
            if (mRollAngVel > 0) {
                mRollAngVel -= OBJ_MARUTA_ROLL_STEP;
            } else {
                mRollAngVel += OBJ_MARUTA_ROLL_STEP;
            }
            v = mRollAngVel;
            if (v <= OBJ_MARUTA_ROLL_STEP && v >= -OBJ_MARUTA_ROLL_STEP)
                mRollAngVel = 0;
        } else {
            v = mRollAngVel;
            if (v != OBJ_MARUTA_ROLL_IDLE) {
                if (v > OBJ_MARUTA_ROLL_IDLE) {
                    mRollAngVel -= OBJ_MARUTA_ROLL_STEP;
                } else {
                    mRollAngVel += OBJ_MARUTA_ROLL_STEP;
                }
                v = mRollAngVel;
                if (v < OBJ_MARUTA_ROLL_IDLE + OBJ_MARUTA_ROLL_STEP && v > OBJ_MARUTA_ROLL_IDLE - OBJ_MARUTA_ROLL_STEP)
                    mRollAngVel = DEG(1.40625);
            }
        }
        if (Vec3_Dist(&mPos, &mRestPos) < FX32_CONST(2))
            mRollAngVel = 0;
    } else {
        horz = Vec3_HorzAngle(&mPos, &mHitPos);
        AngleDiff(horz, mAngle.y);
        ang = AngleDiff(horz, mAngle.y);
        if (ang > DEG(90)) {
            mRollAngVel -= OBJ_MARUTA_ROLL_STEP;
        } else {
            mRollAngVel += OBJ_MARUTA_ROLL_STEP;
        }
        v = mRollAngVel;
        if (v < -OBJ_MARUTA_ROLL_MAX)
            v = -OBJ_MARUTA_ROLL_MAX;
        else if (v > OBJ_MARUTA_ROLL_MAX)
            v = OBJ_MARUTA_ROLL_MAX;
        mRollAngVel = v;
    }

    {
        int d = mRollAngVel;
        mHorzSpeed = (d / 64) << 12;
    }
    UpdatePos(0);
    Vec3_Sub(&offset, &mPos, &mRestPos);
    len = VEC_Mag(&offset);
    ang = Vec3_HorzAngle(&mPos, &mRestPos);
    ang = AngleDiff(ang, mAngle.y);
    if (ang >= DEG(178.59375))
        ang = DEG(180);
    if (ang <= DEG(1.40625))
        ang = 0;
    if (len > *maxDist) {
        mPos.x = mPrevPos.x;
        mPos.y = mPrevPos.y;
        mPos.z = mPrevPos.z;
    }
    if (ang == mPathAngDiff || ang == DEG(180)) {
        mPos.x = mPrevPos.x;
        mPos.y = mPrevPos.y;
        mPos.z = mPrevPos.z;
        mHitTimer = OBJ_MARUTA_UPDATE_ROLLING_HIT_TIMER_FRAMES;
    }
    mAngle.x += mRollAngVel;
    if ((mAngle.x & OBJ_MARUTA_ROLL_PHASE_MASK) < OBJ_MARUTA_ROLL_SOUND_PHASE && mRollAngVel != 0) {
        if (mSoundTimer == 0) {
            Sound::PlayBank3(NCS_SE_SCT_LOGROLL, mCamSpacePos);
            mSoundTimer = OBJ_MARUTA_UPDATE_ROLLING_SOUND_TIMER_FRAMES;
        }
    } else {
        DecIfAbove0_Short(&mSoundTimer);
    }
    UpdateModelTransform();
    {
        if (IsActorID(this, ACTOR_HM_MARUTA)) {
            if (IsClsnInRangeOnScreen(0, 0) != 0)
                UpdateClsnPosAndRot();
        } else {
            if (IsClsnInRange(0, 0) != 0)
                UpdateClsnPosAndRot();
        }
    }
    mHitByPlayer = 0;
    return 1;
}

int daObjMaruta_c::InitResourcesFrom(ResourceDescriptor *arg) {
    struct Vector3 d;
    mModel.SetFile(dExtSimpleModel_c::LoadFile(*arg->model), 1, -1);
    UpdateModelTransform();
    UpdateClsnPosAndRot();
    mMeshCollider.SetFile(dBgW_Kc::LoadFile(*arg->collision), mClsnMat, FX32_CONST(1.0), mAngle.y,
                          *(arg->clps));
    mMeshCollider.SetBeforeClsnCallback(&dBgW::UpdatePosWithVelocity);
    mMeshCollider.SetStoodOnCallback(&daObjMaruta_c::StoodOnCallback);
    mRestPos.x = mPos.x;
    mRestPos.y = mPos.y;
    mRestPos.z = mPos.z;
    Vec3_Sub(&d, &mPos, &mRestPos);
    VEC_Mag(&d);
    mPathAngDiff = AngleDiff(Vec3_HorzAngle(&mPos, &mRestPos), mAngle.y);
    return 1;
}

static inline int IsPlayerActor(dActor_c *actor) {
    return actor->actorID == ACTOR_PLAYER;
}

void daObjMaruta_c::HandlePlayerContact(dActor_c *other) {
    int half;

    if (IsPlayerActor(other)) {
        Vector3 *position = &other->mPos;
        mHitPos = *position;
        mHitByPlayer = 1;
        mHitTimer = OBJ_MARUTA_HANDLE_PLAYER_CONTACT_HIT_TIMER_FRAMES;

        half = mHorzSpeed >> 1;
        position->x += FX_MUL(half, FX_SinIdx((u16)mAngle.y >> 4));
        position->z += FX_MUL(half, FX_CosIdx((u16)mAngle.y >> 4));
    }
}

#pragma long_calls on
void daObjMaruta_c::StoodOnCallback(dBgW *collider, dActor_c *log, dActor_c *other) {
    static_cast<daObjMaruta_c *>(log)->HandlePlayerContact(other);
}
#pragma long_calls off
