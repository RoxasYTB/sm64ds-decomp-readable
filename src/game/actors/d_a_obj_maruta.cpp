//cpp
/* daObjMaruta_c -- the abstract base of the two rolling logs, and the shared
 * implementation both of them forward to.
 *
 * Licensed .text run:, the two destructor
 * variants and then eight methods.
 *
 * The file is in ROM order under `#pragma defer_codegen off`, with the two
 * destructor forcers first. include/daObjMaruta_c.h keeps the destructor in
 * the class body so that both descendants inline it; deferred codegen emits
 * that inline body as D1 then D0, and the cartridge has D0 below D1. Do not
 * reorder.
 *
 * ABSTRACT: no classInit in this TU. The leaves own the factories
 * (ov022 daObjFlMaruta_c, ov030 daObjHmMaruta_c).
 *
 * Notes:
 * - daObjFlMaruta_c (ov022) and daObjHmMaruta_c (ov030) forward
 *   InitResources, Behavior and CleanupResources into InitResourcesFrom,
 *   UpdateRolling and CleanupResourcesFrom.
 * - PlayBank3SoundAtPosition (sound 0x1e at mCamSpacePos), Matrix4x3_FromRotationXYZExt,
 *   Vec3_Sub and AngleDiff are arm9 C helpers no header declares yet.
 * - Abstract class: the leaves own classInit.
 */

#pragma defer_codegen off

#include "common.h"
#include "daObjMaruta_c.h"
#include "daPly_c.h"
#include "SharedFilePtr.h"
#include "Sound.h"
#include "dBgW.h"
#include "nitro/fx/fx.h"
#include "nitro/fx/fx_trig.h"
#include "math/CalcLib.h"

#include "ResourceDescriptor.h"
#include "math/MtxStack.h"
#include "sound_data.h"

/* Timer lengths and thresholds, named after the function and the timer member they belong to. */
#define OBJ_MARUTA_UPDATE_ROLLING_HIT_TIMER_FRAMES 10
#define OBJ_MARUTA_UPDATE_ROLLING_SOUND_TIMER_FRAMES 14
#define OBJ_MARUTA_HANDLE_PLAYER_CONTACT_HIT_TIMER_FRAMES 120

#define OBJ_MARUTA_MEGA_KILL_ANGLE -0x1500 /* angle argument of UpdateKillByMegaChar */
#define OBJ_MARUTA_ROLL_STEP 0x10 /* mRollAngVel change per frame while it speeds up or slows down */
#define OBJ_MARUTA_ROLL_IDLE 0x100 /* mRollAngVel it settles at when nothing pushes it */
#define OBJ_MARUTA_ROLL_MAX 0x200 /* mRollAngVel limit while the player pushes it */
#define OBJ_MARUTA_ROLL_PHASE_MASK 0x1fff /* mAngle.x modulo one eighth of a turn */
#define OBJ_MARUTA_ROLL_SOUND_PHASE 0x210 /* the roll sound plays while the phase is below this */
/* dActor_c::mFlags bits, after the bit table in include/dActor_c.h. */
#define MFLAG_OFF_SCREEN 0x8

/* Actor IDs, named after the ROM debug name of their profile. */
enum daObjMaruta_c_ActorId {
    ACTOR_HM_MARUTA = 102,
    ACTOR_PLAYER = 191,
};

void PlayBank3SoundAtPosition(unsigned int a, const Vector3 *b);
extern "C" int AngleDiff(int a, int b);


/* -------------------------------------------------------------------------- */
/* ROM daObjMaruta_c::~daObjMaruta_c (D0, size 0x58) and daObjMaruta_c::~daObjMaruta_c (D1, size 0x44) */
/* -------------------------------------------------------------------------- */
/* No source here: both destructor variants come from the ONE inline body in
 * include/daObjMaruta_c.h, which daObjFlMaruta_c and daObjHmMaruta_c need
 * visible to inline it.
 *
 * The two calls below are never executed. Under `#pragma defer_codegen off`
 * the compiler emits ordinary functions at parse time in source order, so the
 * delete-expression pulls the deleting variant out of line first and the
 * explicit destructor call pulls the complete-object variant out second --
 * the cartridge's D0-then-D1 order, with no D2. */

/* Not called. Forces the out-of-line copy of the deleting destructor. */
void daObjMaruta_c_EmitDeletingDestructor(daObjMaruta_c *p) {
    delete p;
}

/* Not called. Forces the out-of-line copy of the inline destructor. */
void daObjMaruta_c_EmitDestructor(daObjMaruta_c *p) {
    p->~daObjMaruta_c();
}

/* Vtable slot 27, and this class's KEY FUNCTION: the destructor is inline in
   the class body, so the first out-of-line virtual declared anchors
   _ZTV13daObjMaruta_c and the RTTI chain, and this TU is where it is defined.
   dBgActor_c::KillByMegaChar is non-virtual, so the unqualified call is the
   direct `bl` the ROM has. */
void daObjMaruta_c::OnHitByMegaChar(daPly_c &player) {
    player.IncMegaKillCount();
    PlayBank3SoundAtPosition(NCS_SE_SCT_HIT_LARGE, &mCamSpacePos);
    KillByMegaChar(player);
}

/* -------------------------------------------------------------------------- */
void daObjMaruta_c::UpdateModelTransform() {
    Matrix4x3_FromRotationXYZExt(&mModel.mat4x3, mAngle.x, mAngle.y, mAngle.z);
    mModel.mat4x3.t.x = mPos.x >> 3;
    mModel.mat4x3.t.y = mPos.y >> 3;
    mModel.mat4x3.t.z = mPos.z >> 3;
}

/* -------------------------------------------------------------------------- */
int daObjMaruta_c::CleanupResourcesFrom(ResourceDescriptor *arg) {
    if (mMeshCollider.IsEnabled())
        mMeshCollider.Disable();
    arg->model->Release();
    arg->collision->Release();
    return 1;
}

/* Dispatches through the dExtSimpleModel_c at 0xd4 (dBgActor_c's mModel, inherited) --
   dExtSimpleModel_c::Render(const VecFx32 *) with a null scale, matching the ROM's
   literal-0 argument. */
s32 daObjMaruta_c::Render() {
    mModel.Render(0);
    return 1;
}

static inline int IsActorID(dActor_c *actor, int id) {
    return actor->actorID == id;
}

/* -------------------------------------------------------------------------- */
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

/* -------------------------------------------------------------------------- */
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

/* -------------------------------------------------------------------------- */
/* If the other actor's actorID is PLAYER (0xbf), copy its mPos into mHitPos,
   arm mHitByPlayer / mHitTimer, and shove that actor along mAngle.y by half
   of mHorzSpeed. */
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

/* -------------------------------------------------------------------------- */
/* Arg-shifting tail-call veneer, handed to the dBgW at mMeshCollider by
   InitResourcesFrom above. Drops the first argument and forwards the next
   two; long_calls emits the pooled `ldr ip,[pc,#8]; bx ip` absolute
   tail-call. Bracketed closed immediately: long_calls is positional. */
#pragma long_calls on
void daObjMaruta_c::StoodOnCallback(dBgW *collider, dActor_c *log, dActor_c *other) {
    static_cast<daObjMaruta_c *>(log)->HandlePlayerContact(other);
}
#pragma long_calls off
