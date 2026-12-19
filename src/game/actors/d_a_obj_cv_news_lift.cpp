//cpp
/* ov021/daObjCvNewsLift_c -- the four-platform lift (CV_NEWS_LIFT).
 *
 * A dBgActor_c. The main mesh carries four hanging platforms, each with
 * its own model and moving-mesh collider. Stepping on a platform lowers
 * it and drives the lift that way; standing on the main mesh tilts the
 * lift toward the player. A wall ahead bumps it, wobbles, then reverses
 * onto the opposite platform (0/1 and 2/3). Left alone it blinks and
 * snaps home.
 *
 * mwccarm emits .text in reverse source order, so the factory is written
 * first and the destructor last.
 *
 * Notes (each measured with mwccarm 2004/b56):
 * - InitResources: mMeshCollider.stoodOnCallback = &MainMeshCallback, and a cast
 *   store of UpdatePosWithTransform into beforeClsnCallback, are each
 *   0x254 against 0x258.
 * - InitResources: probePos.y = mPos.y - 0x14000 is 0x254 against 0x258.
 * - InitResources: dExtSimpleModel_c::LoadFile's return in place of filePtr differs
 *   by 20 words.
 * - OnMainMeshRide: copying mTargetRotation in a loop is 0x100 against
 *   0x104.
 * - Behavior: the reset assigns both quaternions from gIdentityQuaternion by
 *   value, and each struct copy reloads its four words. A const
 *   Quaternion source lets the second copy reuse the first one's loads:
 *   0x594 against 0x5a4. Dropping (u16)(s16) on mWobblePhase is 0x59c, and so
 *   is writing rayStart[1] and rayStart[2] by name. Dropping the zero
 *   fills of rayFrom and rayTo is 0x54c.
 * - UpdateClsnTransforms: mPlatformMats[i] = differs by 8 words;
 *   *platformMat = is 0x194 against 0x198; folding i = 0 into the
 *   for-init differs by 4 words. The this-cursor store stays.
 * - UpdateModelTransforms: an empty blink test is 0x18c against 0x1a8.
 *   The trailing return stays.
 * - MainMeshCallback and Platform0Callback: testing actorID == 0xbf
 *   inline is 0x34 against 0x40. The int temporary stays on all five
 *   callbacks.
 * - gIdentityQuaternion stays an address name.
 */

#include "daObjCvNewsLift_c.h"
#include "SharedFilePtr.h"
#include "SpawnInfo.h"
#include "dBgW.h"
#include "dBgCh_Lin.h"
#include "dBgCh_Gnd.h"
#include "Sound.h"
#include "nitro/fx/fx.h"
#include "math/MtxStack.h"
#include "nitro/fx/fx_trig.h"
#include "math/Quaternion.h"
#include "math/CalcLib.h"
#include "sound_data.h"

/* Loop bounds: the number of entries each loop walks, named after the array it indexes. */
#define OBJ_CV_NEWS_LIFT_NUM_PLATFORM_MODELS 4
#define OBJ_CV_NEWS_LIFT_NUM_PLATFORM_COLLIDERS 4
#define OBJ_CV_NEWS_LIFT_NUM_PLATFORM_YAWS 4

/* Timer lengths and thresholds, named after the function and the timer member they belong to. */
#define OBJ_CV_NEWS_LIFT_ON_MAIN_MESH_RIDE_RESET_TIMER_FRAMES 300
#define OBJ_CV_NEWS_LIFT_ON_MAIN_MESH_RIDE_TILT_HOLD_TIMER_FRAMES 10
#define OBJ_CV_NEWS_LIFT_ON_PLATFORM0_RIDE_RESET_TIMER_FRAMES 300
#define OBJ_CV_NEWS_LIFT_ON_PLATFORM1_RIDE_RESET_TIMER_FRAMES 300
#define OBJ_CV_NEWS_LIFT_ON_PLATFORM2_RIDE_RESET_TIMER_FRAMES 300
#define OBJ_CV_NEWS_LIFT_ON_PLATFORM3_RIDE_RESET_TIMER_FRAMES 300
#define OBJ_CV_NEWS_LIFT_BEHAVIOR_WOBBLE_TIMER_FRAMES 60
#define OBJ_CV_NEWS_LIFT_BEHAVIOR_RESET_TIMER_FRAMES 300
#define OBJ_CV_NEWS_LIFT_BEHAVIOR_RESET_TIMER_FRAMES_LIMIT 270
#define OBJ_CV_NEWS_LIFT_RENDER_RESET_TIMER_FRAMES_LIMIT 45
#define OBJ_CV_NEWS_LIFT_UPDATE_MODEL_TRANSFORMS_RESET_TIMER_FRAMES_LIMIT 45

/* Scale handed to the mesh collider's SetFile: 0x199 / 4096, a little under 0.1. */
#define OBJ_CV_NEWS_LIFT_CLSN_SCALE 0x199

/* Positions are shifted right by this to build a model or shadow matrix translation. */
#define OBJ_CV_NEWS_LIFT_POS_SHIFT 3
#define OBJ_CV_NEWS_LIFT_TILT_SCALE 48 /* the player's height in the lift's frame is multiplied by this before the target tilt is built */
#define OBJ_CV_NEWS_LIFT_PLATFORM_2 2 /* mLoweredPlatform values of the two platforms that tip about z: 2 one way, 3 the other */
#define OBJ_CV_NEWS_LIFT_PLATFORM_3 3
#define OBJ_CV_NEWS_LIFT_WOBBLE_PHASE_STEP 0x1f00 /* mWobblePhase advance per frame, angle units (about 44 degrees) */
#define OBJ_CV_NEWS_LIFT_WOBBLE_AMP 0x1a /* wobble amplitude per remaining frame of mWobbleTimer */
#define OBJ_CV_NEWS_LIFT_NUM_RAYS 3 /* probe lines cast ahead of the lift */
#define OBJ_CV_NEWS_LIFT_BUMP_SOUND NCS_SE_SCT_OPELIFT_STOP /* played when a probe line hits the wall */
#define OBJ_CV_NEWS_LIFT_TILT_SLERP 0x199 /* Quaternion_SLerp factor of the tilt toward its target (fx32, about 0.1) */

/* Actor IDs, named after the ROM debug name of their profile. */
enum daObjCvNewsLift_c_ActorId {
    ACTOR_PLAYER = 191,
};

/* Runtime asset handles, distinct from the NitroFS file IDs. */
enum daObjCvNewsLift_c_AssetId {
    ASSET_CV_LIFT_BTN_BMD = 0x05d5,
    ASSET_CV_LIFT_BTN_KCL = 0x05d6,
    ASSET_CV_NEWS_LIFT_BMD = 0x05d7,
    ASSET_CV_NEWS_LIFT_KCL = 0x05d8
};

/* This TU's file handles and platform offsets, in the order the retail
   initializer builds them. */
ModelFile gCvNewsLiftModelFile(ASSET_CV_NEWS_LIFT_BMD);
ClsnFile gCvNewsLiftCollisionFile(ASSET_CV_NEWS_LIFT_KCL);
ModelFile gCvLiftButtonModelFile(ASSET_CV_LIFT_BTN_BMD);
ClsnFile gCvLiftButtonCollisionFile(ASSET_CV_LIFT_BTN_KCL);

/* Where each platform hangs from the main mesh: +Z, -Z, +X and -X. */
Vector3 gNewsLiftPlatformOffsets[4] = {
    Vector3(0, 0x32000, 0xc8000),
    Vector3(0, 0x32000, -0xc8000),
    Vector3(0xc8000, 0x32000, 0),
    Vector3(-0xc8000, 0x32000, 0),
};

/* The two one-entry blocks the lift body and its button platform hand to
   SetFile. CLPS.h keeps CLPS_Block opaque: an eight-byte header whose
   halfword at +4 is the entry stride, then one eight-byte CLPS. */

extern struct CLPS_Block sObjCvNewsLiftClps0;
extern struct CLPS_Block sObjCvNewsLiftClps1;

/* The identity quaternion. */
extern Quaternion gIdentityQuaternion;
/* Yaw for the +Z, -Z, +X and -X platforms, in the transform loops' order. */
u16 sNewsLiftPlatformYaws[4] = {0, 0x8000, 0x4000, 0xc000};

/* CV_NEWS_LIFT factory. classInit is the EAD shape; the cartridge's RTTI
 * names the class, not this function. */
daObjCvNewsLift_c *daObjCvNewsLift_c_classInit() {
    return new daObjCvNewsLift_c();
}

/* One callback per collider. Only the player (actor 0xbf) is handled.
 * The comparison stays in an int; see the notes above. */
void daObjCvNewsLift_c::MainMeshCallback(dBgW *clsn, dActor_c *owner, dActor_c *other) {
    int isPlayer = other->actorID == ACTOR_PLAYER;
    if (isPlayer)
        static_cast<daObjCvNewsLift_c *>(owner)->OnMainMeshRide(other);
}

/* The player is on the main mesh: hold the lift and, unless it is bumped,
 * tilt the target pose toward the player's position in the lift's frame. */
void daObjCvNewsLift_c::OnMainMeshRide(dActor_c *player) {
    mPlayerOnMesh = 1;
    mResetTimer = OBJ_CV_NEWS_LIFT_ON_MAIN_MESH_RIDE_RESET_TIMER_FRAMES;
    if (mBumped) {
        mTargetRotation = gIdentityQuaternion;
    } else {
        gScratchMtx = mClsnMat;
        MTX_Inverse43(&gScratchMtx, &gScratchMtx);
        Vector3 inFrame;
        MTX_MultVec43(&player->mPos, &gScratchMtx, &inFrame);
        inFrame.y *= OBJ_CV_NEWS_LIFT_TILT_SCALE;
        Vector3 axis;
        axis.x = 0;
        axis.y = FX32_ONE;
        axis.z = 0;
        Quaternion_FromVector3(&mTargetRotation, &axis, &inFrame);
        Quaternion_Normalize((int *)&mTargetRotation);
        mTiltHoldTimer = OBJ_CV_NEWS_LIFT_ON_MAIN_MESH_RIDE_TILT_HOLD_TIMER_FRAMES;
    }
}

void daObjCvNewsLift_c::Platform0Callback(dBgW *clsn, dActor_c *owner, dActor_c *other) {
    int isPlayer = other->actorID == ACTOR_PLAYER;
    if (isPlayer)
        static_cast<daObjCvNewsLift_c *>(owner)->OnPlatform0Ride(other);
}

void daObjCvNewsLift_c::OnPlatform0Ride(dActor_c *player) {
    mResetTimer = OBJ_CV_NEWS_LIFT_ON_PLATFORM0_RIDE_RESET_TIMER_FRAMES;
    mLoweredPlatform = 0;
}

void daObjCvNewsLift_c::Platform1Callback(dBgW *clsn, dActor_c *owner, dActor_c *other) {
    int isPlayer = other->actorID == ACTOR_PLAYER;
    if (isPlayer)
        static_cast<daObjCvNewsLift_c *>(owner)->OnPlatform1Ride(other);
}

void daObjCvNewsLift_c::OnPlatform1Ride(dActor_c *player) {
    mResetTimer = OBJ_CV_NEWS_LIFT_ON_PLATFORM1_RIDE_RESET_TIMER_FRAMES;
    mLoweredPlatform = 1;
}

void daObjCvNewsLift_c::Platform2Callback(dBgW *clsn, dActor_c *owner, dActor_c *other) {
    int isPlayer = other->actorID == ACTOR_PLAYER;
    if (isPlayer)
        static_cast<daObjCvNewsLift_c *>(owner)->OnPlatform2Ride(other);
}

void daObjCvNewsLift_c::OnPlatform2Ride(dActor_c *player) {
    mResetTimer = OBJ_CV_NEWS_LIFT_ON_PLATFORM2_RIDE_RESET_TIMER_FRAMES;
    mLoweredPlatform = OBJ_CV_NEWS_LIFT_PLATFORM_2;
}

void daObjCvNewsLift_c::Platform3Callback(dBgW *clsn, dActor_c *owner, dActor_c *other) {
    int isPlayer = other->actorID == ACTOR_PLAYER;
    if (isPlayer)
        static_cast<daObjCvNewsLift_c *>(owner)->OnPlatform3Ride(other);
}

void daObjCvNewsLift_c::OnPlatform3Ride(dActor_c *player) {
    mResetTimer = OBJ_CV_NEWS_LIFT_ON_PLATFORM3_RIDE_RESET_TIMER_FRAMES;
    mLoweredPlatform = OBJ_CV_NEWS_LIFT_PLATFORM_3;
}

s32 daObjCvNewsLift_c::InitResources() {
    dExtSimpleModel_c::LoadFile(gCvNewsLiftModelFile);
    dBgW_Kc::LoadFile(gCvNewsLiftCollisionFile);
    dExtSimpleModel_c::LoadFile(gCvLiftButtonModelFile);
    dBgW_Kc::LoadFile(gCvLiftButtonCollisionFile);

    mModel.SetFile((BMD_File *)gCvNewsLiftModelFile.filePtr, 1, -1);
    for (int i = 0; i < OBJ_CV_NEWS_LIFT_NUM_PLATFORM_MODELS; i++)
        mPlatformModels[i].SetFile((BMD_File *)gCvLiftButtonModelFile.filePtr, 1, -1);

    mLoweredPlatform = -1;
    UpdateModelTransforms();
    UpdateClsnTransforms();

    mMeshCollider.SetFile((KCL_File *)gCvNewsLiftCollisionFile.filePtr, mClsnMat, OBJ_CV_NEWS_LIFT_CLSN_SCALE, mAngle.y,
                          sObjCvNewsLiftClps0);
    mMeshCollider.SetBeforeClsnCallback(&dBgW::UpdatePosWithTransform);
    mMeshCollider.SetStoodOnCallback(&MainMeshCallback);
    mMeshCollider.Enable(this);

    for (int i = 0; i < OBJ_CV_NEWS_LIFT_NUM_PLATFORM_COLLIDERS; i++) {
        mPlatformColliders[i].SetFile((KCL_File *)gCvLiftButtonCollisionFile.filePtr,
                                      mPlatformMats[i], OBJ_CV_NEWS_LIFT_CLSN_SCALE, mAngle.y, sObjCvNewsLiftClps1);
        mPlatformColliders[i].SetBeforeClsnCallback(&dBgW::UpdatePosWithTransform);
    }

    mPlatformColliders[0].SetStoodOnCallback(&Platform0Callback);
    mPlatformColliders[1].SetStoodOnCallback(&Platform1Callback);
    mPlatformColliders[2].SetStoodOnCallback(&Platform2Callback);
    mPlatformColliders[3].SetStoodOnCallback(&Platform3Callback);

    for (int i = 0; i < OBJ_CV_NEWS_LIFT_NUM_PLATFORM_COLLIDERS; i++)
        mPlatformColliders[i].Enable(this);

    mHomePos = mPos;

    Vector3 probePos;
    probePos.x = mPos.x;
    probePos.y = mPos.y;
    probePos.z = mPos.z;
    probePos.y -= FX32_CONST(20);

    dBgCh_Gnd ground;
    ground.SetObjAndPos(probePos, 0);
    mGroundY = probePos.y;
    if (ground.DetectClsn())
        mGroundY = ground.clsnY;
    return 1;
}

/* While the player stands on a platform the lift drives along that
 * platform's facing and casts three lines ahead; a hit within 0x1f000 bumps
 * it. A bump wobbles the lift from the sine table, then reverses the
 * direction (0 and 1, 2 and 3 are opposite platforms). The shared tail slerps
 * the tilt toward its target, snaps home when mResetTimer runs out and
 * rebuilds both sets of matrices. The wobble cast, the volatile rest-pose
 * reads and the ray-element pointer writes are load-bearing; see the notes. */
s32 daObjCvNewsLift_c::Behavior() {
    Vector3 rayStart[3];
    Vector3 rayFrom[3];
    Vector3 rayTo[3];
    Vector3 ahead;
    s32 i;

    if (mBumped) {
        if (DecIfAbove0_Short(&mWobbleTimer)) {
            mWobblePhase += OBJ_CV_NEWS_LIFT_WOBBLE_PHASE_STEP;
            {
                s16 sine = FX_SinIdx((u16)(s16)mWobblePhase >> 4);
                s32 amp = mWobbleTimer * OBJ_CV_NEWS_LIFT_WOBBLE_AMP;
                s8 which = mLoweredPlatform;
                s16 wobble = (s16)FX_MUL(amp, sine);
                switch (which) {
                case 0:
                    mAngle.x = -wobble;
                    break;
                case 1:
                    mAngle.x = wobble;
                    break;
                case OBJ_CV_NEWS_LIFT_PLATFORM_2:
                    mAngle.z = wobble;
                    break;
                case OBJ_CV_NEWS_LIFT_PLATFORM_3:
                    mAngle.z = -wobble;
                    break;
                }
            }
        } else {
            s8 which = mLoweredPlatform;
            if (which == 0 || which == OBJ_CV_NEWS_LIFT_PLATFORM_2)
                mLoweredPlatform++;
            else
                mLoweredPlatform--;
            mBumped = 0;
            mPrevAngle.y = sNewsLiftPlatformYaws[mLoweredPlatform];
            mAngle.x = 0;
            mAngle.z = 0;
            mPos.y = mHomePos.y;
        }
        if (mPrevLoweredPlatform != mLoweredPlatform) {
            mBumped = 0;
            mPrevAngle.y = sNewsLiftPlatformYaws[mLoweredPlatform];
            mAngle.x = 0;
            mAngle.z = 0;
            mPos.y = mHomePos.y;
        }
    } else {
        if (mLoweredPlatform != -1) {
            mMotorSound = Sound::PlayLong(mMotorSound, NCS_SEQARC_SCENE, NCS_SE_SCL_CONVEYOR, mCamSpacePos, 0);
            mPrevAngle.y = sNewsLiftPlatformYaws[mLoweredPlatform];
            mHorzSpeed = FX32_CONST(5);
            rayStart[0].x = 0;
            rayStart[0].y = -FX32_CONST(10);
            rayStart[0].z = FX32_CONST(270);
            {
                Vector3 *ray = &rayStart[1];
                ray->x = FX32_CONST(300);
                ray->y = -FX32_CONST(10);
                ray->z = FX32_CONST(270);
                ray = &rayStart[2];
                ray->x = -FX32_CONST(300);
                ray->y = -FX32_CONST(10);
                ray->z = FX32_CONST(270);
            }
            rayFrom[0].x = 0;
            rayFrom[0].y = 0;
            rayFrom[0].z = 0;
            {
                Vector3 *ray = &rayFrom[1];
                ray->x = 0;
                ray->y = 0;
                ray->z = 0;
                ray = &rayFrom[2];
                ray->x = 0;
                ray->y = 0;
                ray->z = 0;
            }
            rayTo[0].x = 0;
            rayTo[0].y = 0;
            rayTo[0].z = 0;
            {
                Vector3 *ray = &rayTo[1];
                ray->x = 0;
                ray->y = 0;
                ray->z = 0;
                ray = &rayTo[2];
                ray->x = 0;
                ray->y = 0;
                ray->z = 0;
            }
            Matrix4x3_FromRotationY(&gScratchMtx, mPrevAngle.y);
            {
                Vector3 *start = rayStart;
                Vector3 *from = rayFrom;
                Vector3 *to = rayTo;
                for (i = 0; i < OBJ_CV_NEWS_LIFT_NUM_RAYS; i++) {
                    ahead = *start;
                    ahead.z += FX32_CONST(40);
                    MTX_MultVec43(start, &gScratchMtx, from);
                    MTX_MultVec43(&ahead, &gScratchMtx, to);
                    VEC_Add(from, &mPos, from);
                    VEC_Add(to, &mPos, to);
                    start++;
                    from++;
                    to++;
                }
            }
            {
                dBgCh_Lin l0;
                dBgCh_Lin l1;
                dBgCh_Lin l2;
                {
                    s32 j = 0;
                    Vector3 *to = rayTo;
                    Vector3 *from = rayFrom;
                    dBgCh_Lin *line = &l0;
                    u32 hitSound = OBJ_CV_NEWS_LIFT_BUMP_SOUND;
                    for (; j < OBJ_CV_NEWS_LIFT_NUM_RAYS; j++) {
                        line->SetObjAndLine(*from, *to, this);
                        if (line->DetectClsn() && line->clsnDist <= FX32_CONST(31)) {
                            mHorzSpeed = 0;
                            mBumped = 1;
                            mWobbleTimer = OBJ_CV_NEWS_LIFT_BEHAVIOR_WOBBLE_TIMER_FRAMES;
                            Sound::PlayBank3(hitSound, mCamSpacePos);
                        }
                        to++;
                        from++;
                        line++;
                    }
                }
                UpdatePos(0);
            }
        }
        if (!DecIfAbove0_Byte(&mTiltHoldTimer)) {
            mTargetRotation = gIdentityQuaternion;
        }
    }
    Quaternion_SLerp((int *)&mRotation, (int *)&mTargetRotation, OBJ_CV_NEWS_LIFT_TILT_SLERP, (int *)&mRotation);
    if (Vec3_Equal(&mPos, &mHomePos))
        mResetTimer = OBJ_CV_NEWS_LIFT_BEHAVIOR_RESET_TIMER_FRAMES;
    if (!DecIfAbove0_Short(&mResetTimer)) {
        mPos = mHomePos;
        mRotation = gIdentityQuaternion;
        mTargetRotation = gIdentityQuaternion;
        mLoweredPlatform = -1;
        mWobblePhase = 0;
        mBumped = 0;
        mWobbleTimer = 0;
        mAngle.x = 0;
        mAngle.z = 0;
        mHorzSpeed = 0;
    }
    if (!mBumped && mResetTimer < OBJ_CV_NEWS_LIFT_BEHAVIOR_RESET_TIMER_FRAMES_LIMIT) {
        mLoweredPlatform = -1;
        mHorzSpeed = 0;
    }
    UpdateModelTransforms();
    UpdateClsnTransforms();
    mPlayerOnMesh = 0;
    mHorzSpeed = 0;
    if (mPrevLoweredPlatform != mLoweredPlatform)
        Sound::PlayBank3(NCS_SE_SCT_RAFTSWITCH, mCamSpacePos);
    mPrevLoweredPlatform = mLoweredPlatform;
    return 1;
}

/* Blinks on odd frames while the reset countdown is under 45. */
s32 daObjCvNewsLift_c::Render() {
    if (mResetTimer < OBJ_CV_NEWS_LIFT_RENDER_RESET_TIMER_FRAMES_LIMIT && (mResetTimer & 1))
        return 1;
    mModel.Render(0);
    for (int i = 0; i < OBJ_CV_NEWS_LIFT_NUM_PLATFORM_MODELS; i++)
        mPlatformModels[i].Render(0);
    return 1;
}

s32 daObjCvNewsLift_c::CleanupResources() {
    mMeshCollider.Disable();
    for (int i = 0; i < OBJ_CV_NEWS_LIFT_NUM_PLATFORM_COLLIDERS; i++)
        mPlatformColliders[i].Disable();
    gCvLiftButtonModelFile.Release();
    gCvLiftButtonCollisionFile.Release();
    gCvNewsLiftModelFile.Release();
    gCvNewsLiftCollisionFile.Release();
    return 1;
}

/* The render-side twin of UpdateClsnTransforms: the same pose, built at model
 * scale (positions shifted down by 3), written into the models' matrices. */
void daObjCvNewsLift_c::UpdateModelTransforms() {
    Matrix4x3 tilt;
    int i;
    Matrix4x3 *mainMat;
    const Vector3 *offset;
    Vector3 hang;
    Vector3 pos;
    Vector3 scaled;

    Matrix4x3_FromQuaternion(&mRotation, &tilt);
    Vec3_Asr(&pos, &mPos, OBJ_CV_NEWS_LIFT_POS_SHIFT);
    Matrix4x3_FromTranslation(&gScratchMtx, pos.x, pos.y, pos.z);
    MtxStack::concat(tilt);
    Matrix4x3_ApplyInPlaceToRotationX(&gScratchMtx, mAngle.x);
    Matrix4x3_ApplyInPlaceToRotationZ(&gScratchMtx, mAngle.z);
    Matrix4x3_ApplyInPlaceToRotationY(&gScratchMtx, mAngle.y);
    mModel.mat4x3 = gScratchMtx;
    mainMat = &mModel.mat4x3;
    offset = gNewsLiftPlatformOffsets;
    for (i = 0; i < OBJ_CV_NEWS_LIFT_NUM_PLATFORM_YAWS; i++) {
        hang = *offset;
        if (mLoweredPlatform == i && !mBumped)
            hang.y -= FX32_CONST(30.0);
        gScratchMtx = *mainMat;
        Vec3_Asr(&scaled, &hang, OBJ_CV_NEWS_LIFT_POS_SHIFT);
        Matrix4x3_ApplyInPlaceToTranslation(&gScratchMtx, scaled.x, scaled.y, scaled.z);
        Matrix4x3_ApplyInPlaceToRotationY(&gScratchMtx, sNewsLiftPlatformYaws[i]);
        mPlatformModels[i].mat4x3 = gScratchMtx;
        offset++;
    }

    /* Same test as Render, and then nothing. An empty if drops it. */
    if (mResetTimer < OBJ_CV_NEWS_LIFT_UPDATE_MODEL_TRANSFORMS_RESET_TIMER_FRAMES_LIMIT && (mResetTimer & 1))
        return;
}

/* Rebuild the collision matrices: the main mesh from position, tilt and
 * facing, then each platform hung at its offset (lowered by 0x1e000 while
 * the player stands on it and the lift is not bumped). */
void daObjCvNewsLift_c::UpdateClsnTransforms() {
    Matrix4x3 tilt;
    int i;
    const Vector3 *offset;
    daObjCvNewsLift_c *cursor;
    Matrix4x3 *platformMat;
    dBgW_KcMbg *platformCollider;
    Vector3 hang;

    Matrix4x3_FromQuaternion(&mRotation, &tilt);
    Matrix4x3_FromTranslation(&gScratchMtx, mPos.x, mPos.y, mPos.z);
    MtxStack::concat(tilt);
    Matrix4x3_ApplyInPlaceToRotationX(&gScratchMtx, mAngle.x);
    Matrix4x3_ApplyInPlaceToRotationZ(&gScratchMtx, mAngle.z);
    Matrix4x3_ApplyInPlaceToRotationY(&gScratchMtx, mAngle.y);
    mClsnMat = gScratchMtx;
    mMeshCollider.Transform(mClsnMat, mAngle.y);

    offset = gNewsLiftPlatformOffsets;
    i = 0;
    cursor = this;
    platformMat = mPlatformMats;
    platformCollider = mPlatformColliders;
    for (; i < OBJ_CV_NEWS_LIFT_NUM_PLATFORM_MODELS; i++) {
        hang = *offset;
        if (mLoweredPlatform == i && !mBumped)
            hang.y -= FX32_CONST(30.0);
        gScratchMtx = mClsnMat;
        Matrix4x3_ApplyInPlaceToTranslation(&gScratchMtx, hang.x, hang.y, hang.z);
        Matrix4x3_ApplyInPlaceToRotationY(&gScratchMtx, sNewsLiftPlatformYaws[i]);
        /* this stepped one matrix at a time. An index or *platformMat misses. */
        cursor->mPlatformMats[0] = gScratchMtx;
        platformCollider->Transform(*platformMat, mAngle.y);
        offset++;
        cursor = (daObjCvNewsLift_c *)((Matrix4x3 *)cursor + 1);
        platformMat++;
        platformCollider++;
    }
}

/* Typed registry descriptor; priorities, flags and clip ranges match retail. */
extern "C" SpawnInfo<daObjCvNewsLift_c> g_profile_CV_NEWS_LIFT = {
    daObjCvNewsLift_c_classInit, 0x44, 0x8b, 6, 0, 0x2a8000, 0x1900000, 0x1900000};
