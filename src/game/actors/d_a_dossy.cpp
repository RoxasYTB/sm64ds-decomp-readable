//cpp
/* The platform loops index mPlatforms[i] and compile under the default
 * optimisation: the 0x200-stride pointers the ROM walks are strength
 * reduction's, not the source's.
 */
// leftovers:
// - Every method name below is a reconstruction from this TU's own code: the
//   cartridge records none of them, and symbols/actor_renames.tsv carries the
//   evidence per address. The three daDossyCap_c helpers (ReleaseCapIfTouched,
//   UpdateModelMatrix, IsRealCap) are owned methods -- the ROM symbols are
//   mangled into the class -- but their spellings are ours, not EAD's.
// - UpdatePlatformMatrices reads each bone's angles z, y, x into a Vector3s
//   before storing them x, y, z: assigning rot.x/y/z straight from the bone
//   is 9 words off.
// - daDossyCap_c::Render tests the cap-icon flag as `(flags << 30) >> 31`.
//   `>> 1 & 1` selects asr/ands instead of lsl/lsrs.
// - data_ov065_* keep their address names, including the state table
//   sDossyStates.
// - HeadStoodOnCallback and BodyStoodOnCallback are veneers. The first
//   argument is not the actor: each veneer calls the method on its second
//   argument, passing the third.
// - The BOOL/TRUE/FALSE spelling in OnBodyStoodOn and OnHeadStoodOn stays.
//   `bool isPlayer = other->actorID == 0xbf` shrinks each function 0x28 to
//   0x1c: the ROM keeps the ternary 0/1 materialization plus the
//   `cmp r2, #0` re-test.

/* Runtime asset handles resolved through the overlay 0 file table. */
enum daDossy_c_AssetId {
    ASSET_DOSSY_BMD = 0x02e9,
    ASSET_DOSSY_ARM_L_KCL = 0x02ea,
    ASSET_DOSSY_ARM_R_KCL = 0x02eb,
    ASSET_DOSSY_BODY_KCL = 0x02ec,
    ASSET_DOSSY_HEAD_KCL = 0x02ed,
    ASSET_DOSSY_HEAD_DOWN_BCA = 0x02ee,
    ASSET_DOSSY_HEAD_UP_BCA = 0x02ef,
    ASSET_DOSSY_LEG_L_KCL = 0x02f0,
    ASSET_DOSSY_LEG_R_KCL = 0x02f1,
    ASSET_DOSSY_NECK_KCL = 0x02f2,
    ASSET_DOSSY_SWIM_BCA = 0x02f3
};

#include "CLPS.h"
#include "common.h"
#include "daDossy_c.h"
#include "daDossyCap_c.h"
#include "dBgW.h"
#include "SharedFilePtr.h"
#include "daPly_c.h"
#include "Vector3s.h"
#include "nitro/fx/fx.h"
#include "Sound.h"
#include "math/Approach.h"
#include "math/CalcLib.h"
#include "math/MtxStack.h"
#include "nitro/fx/fx_trig.h"
#include "sound_data.h"

/* daDossy_c::mStateState while the head is down. */
#define HEAD_DOWN_STEP_PUSH_DOWN 0
#define HEAD_DOWN_STEP_SPRING_BACK 1

/* daDossy_c::mStateState while the head comes up. */
#define HEAD_UP_STEP_RAISE 0
#define HEAD_UP_STEP_WAIT_RIDER 1

/* mClsnState: which collider the player stood on this frame. */
#define CLSN_STATE_NONE 0
#define CLSN_STATE_BODY 1
#define CLSN_STATE_HEAD 2

/* sDossyStates indices: the state mState holds. */
#define STATE_SWIM 0



/* dActor_c::mFlags bits, after the bit table in include/dActor_c.h. */
#define MFLAG_OFF_SCREEN 0x8
#define MFLAG_YOSHI_MOUTH_A 0x20000

/* Actor ids, from symbols/actor_debug_names.tsv. */
#define ACTOR_DOSSY_CAP 169
#define ACTOR_PLAYER 191
#define ACTOR_OBJ_MARIO_CAP 269

#define DOSSY_NUM_ANIMS 3
#define DOSSY_NUM_PLATFORMS 7 /* one collision platform per body part */
#define DOSSY_HEAD_PLATFORM 2 /* the platform with the head callback and the neck rotation */
#define DOSSY_CAP_SPAWN_PARAM 0x1210 /* spawnParam of the dropped cap */
#define DOSSY_NECK_REACH 0x190
#define DOSSY_POS_SHIFT 3
#define DOSSY_CAP_FORWARD_REACH 0x96
#define DOSSY_CAP_LIFT 0x1e
#define DOSSY_HOME_FORWARD_REACH 0x82
#define DOSSY_TURN_DIVISOR 100
#define DOSSY_TURN_STEP 5
#define DOSSY_WAIT_FRAMES 150
#define DOSSY_RIDE_COOLDOWN 30

namespace cstd {
s16 atan2(s32, s32);
}

typedef enum { FALSE = 0, TRUE = 1 } BOOL;

/* The collision-property block InitResources hands to dBgW_Kc::SetFile: the
   0x20-byte record whose header and entries dBgW_Kc reads. */

extern ModelFile gDossyModelFile;
extern AnimFile gDossyHeadDownAnimationFile;
extern AnimFile gDossyHeadUpAnimationFile;
extern AnimFile gDossySwimAnimationFile;
extern ClsnFile gDossyArmLCollisionFile;
extern ClsnFile gDossyArmRCollisionFile;
extern ClsnFile gDossyLegLCollisionFile;
extern ClsnFile gDossyLegRCollisionFile;
extern ClsnFile gDossyNeckCollisionFile;
extern ClsnFile gDossyBodyCollisionFile;
extern ClsnFile gDossyHeadCollisionFile;

extern "C" {
extern const u8 sPlatformBones[8] = {
    0, 3, 4, 1, 2, 6, 7, 0,
};
extern SharedFilePtr *const sDossyAnimFiles[3] = {
    &gDossyHeadDownAnimationFile,
    &gDossyHeadUpAnimationFile,
    &gDossySwimAnimationFile,
};
extern SharedFilePtr *const sDossyCollisionFiles[7] = {
    &gDossyBodyCollisionFile, &gDossyNeckCollisionFile, &gDossyHeadCollisionFile,
    &gDossyArmLCollisionFile, &gDossyArmRCollisionFile, &gDossyLegLCollisionFile,
    &gDossyLegRCollisionFile,
};
extern CLPS_Block *sDorriePlatformClps[7];
extern ModelFile gWarioCapModelFile;

int *Vec3_LslInPlace(Vector3 *v, s32 sh);
extern int AngleDiff(int a, int b);
}

typedef void (daDossy_c::*StateFunc)();
extern "C" StateFunc sDossyStates[];

DorriePlatform::DorriePlatform() {}

daDossy_c *daDossy_c_classInit(void) {
    return new daDossy_c();
}

daDossyCap_c *daDossyCap_c_classInit(void) {
    return new daDossyCap_c();
}

int daDossyCap_c::OnYoshiTryEat() {
    return YOSHI_EAT_SWALLOW;
}

#pragma long_calls on
void daDossy_c::BodyStoodOnCallback(dBgW *collider, dActor_c *owner, dActor_c *other) {
    static_cast<daDossy_c *>(owner)->OnBodyStoodOn(other);
}
#pragma long_calls off

#pragma long_calls on
void daDossy_c::HeadStoodOnCallback(dBgW *collider, dActor_c *owner, dActor_c *other) {
    static_cast<daDossy_c *>(owner)->OnHeadStoodOn(other);
}
#pragma long_calls off

void daDossy_c::OnBodyStoodOn(dActor_c *other) {
    BOOL isPlayer = (other->actorID == ACTOR_PLAYER) ? TRUE : FALSE;
    if (isPlayer) {
        mClsnState = CLSN_STATE_BODY;
        mClsnPlayer = other;
    }
}

void daDossy_c::OnHeadStoodOn(dActor_c *other) {
    BOOL isPlayer = (other->actorID == ACTOR_PLAYER) ? TRUE : FALSE;
    if (isPlayer) {
        mClsnState = CLSN_STATE_HEAD;
        mClsnPlayer = other;
    }
}

int daDossyCap_c::InitResources() {
    mModel.SetFile((BMD_File *)gWarioCapModelFile.filePtr, 1, -1);
    mCapIcon.Link(this, 2, 2, 0); /* arguments of CapIcon::Link */
    mdCcAc_c.Init(this, FX32_CONST(150), FX32_CONST(150), DCC_CHAR_MOVEMENT | DCC_COLLECTABLE, DCC_YOSHI_TONGUE);
    mCarrier = 0;
    return 1;
}

int daDossy_c::InitResources() {
    int i;
    int j;
    BMD_File *f = dExtSimpleModel_c::LoadFile(gDossyModelFile);
    mAnmModel.SetFile(f, 1, -1);
    dExtSimpleModel_c::LoadFile(gWarioCapModelFile);
    for (i = 0; i < DOSSY_NUM_ANIMS; i++)
        dExtFrameCtrl_c::LoadFile(*sDossyAnimFiles[i]);
    mAnmModel.SetAnim((BCA_File *)gDossySwimAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    UpdateModelMatrix();
    UpdatePlatformMatrices();

    for (j = 0; j < DOSSY_NUM_PLATFORMS; j++) {
        KCL_File *kcl = dBgW_Kc::LoadFile(*sDossyCollisionFiles[j]);
        mPlatforms[j].mClsn.dBgW_KcMbg::SetFile(kcl, mPlatforms[j].mClsnNextMat, FX32_CONST(1.0), mAngle.y,
                                                *sDorriePlatformClps[j]);
        if ((unsigned)j <= DOSSY_HEAD_PLATFORM) {
            mPlatforms[j].mClsn.SetBeforeClsnCallback(&dBgW::UpdatePosAndAngs);
            if (j == DOSSY_HEAD_PLATFORM)
                mPlatforms[j].mClsn.SetStoodOnCallback(daDossy_c::HeadStoodOnCallback);
            else
                mPlatforms[j].mClsn.SetStoodOnCallback(daDossy_c::BodyStoodOnCallback);
        }
        mPlatforms[j].mClsn.Enable(this);
    }

    mSpawnPos = mPos;
    mPos.x += FX32_CONST(2000);
    mWithMeshClsn.Init(this, FX32_CONST(480), FX32_CONST(160), 0, 0);
    mCylClsn1.Init(this, FX32_CONST(220), FX32_CONST(250), DCC_CHAR_MOVEMENT, DCC_GROUND_POUND);
    Vector3 offset;
    offset.x = 0;
    offset.y = FX32_CONST(80);
    offset.z = FX32_CONST(336);
    mCylClsn2.Init(this, offset, FX32_CONST(96), FX32_CONST(432), DCC_CHAR_MOVEMENT, DCC_PLAYER);
    mHomePos = mPos;
    mStateTimer = 0;
    mClsnState = CLSN_STATE_NONE;
    mClsnPlayer = 0;
    mRider = 0;
    mPushDownHeight = mSinkHeight = 0;
    if ((param1 & 0xff) == 1) /* param1's low byte: 1 = the cap starts on her */
        mHasCap = 1;
    else
        mHasCap = 0;
    mCap = 0;
    if (mHasCap != 0) {
        mCapPos.x = 0;
        mCapPos.y = 0;
        mCapPos.z = 0;
        UpdatePlatformMatrices();
        daDossyCap_c *cap = (daDossyCap_c *)dActor_c::Spawn(ACTOR_DOSSY_CAP, 0, mPos, &mAngle, mAreaId, -1);
        if (cap != 0) {
            mCap = cap;
            cap->mCarrier = this;
        } else {
            mHasCap = 0;
        }
    }
    return 1;
}

int daDossyCap_c::IsRealCap() {
    u32 flags = this->mCapIcon.mFlags << 30;
    return (flags >> 31) != 0;
}

int daDossyCap_c::Behavior() {
    daDossy_c *carrier = mCarrier;
    if (carrier == 0)
        return 1;
    int eaten = (mFlags & MFLAG_YOSHI_MOUTH_A) != 0;
    if (eaten != 0) {
        dActor_c *spit = dActor_c::Spawn(ACTOR_OBJ_MARIO_CAP, DOSSY_CAP_SPAWN_PARAM, mPos, &mAngle, mAreaId, -1);
        if (spit != 0) {
            spit->mEatingPlayer = mEatingPlayer;
            mEatingPlayer->mObjInMouth = spit;
            spit->mFlags |= MFLAG_YOSHI_MOUTH_A;
            mFlags &= ~MFLAG_YOSHI_MOUTH_A;
            mEatingPlayer = 0;
            mCapIcon.Unlink();
            mCapIcon.Link(this, 2, 0, 0); /* arguments of CapIcon::Link */
        }
        return 1;
    }
    Vector3 *capPos = &carrier->mCapPos;
    mPos = *capPos;
    mAngle.x = mCarrier->mHeadRotX;
    mAngle.y = mCarrier->mAngle.y;
    unsigned int flags = mCapIcon.mFlags;
    if ((flags << 30) >> 31) {
        this->UpdateModelMatrix();
        if (this->ReleaseCapIfTouched() != 0) {
            mdCcAc_c.Clear();
            return 1;
        }
        mdCcAc_c.Clear();
        mdCcAc_c.Update();
    }
    return 1;
}

int daDossy_c::Behavior() {
    s16 offCenter;
    int outer;
    int inner;
    int neck;
    int neckReach;

    if (mClsnState != CLSN_STATE_NONE)
        ApproachLinear(mSinkHeight, FX32_CONST(10), FX32_ONE);
    else
        ApproachLinear(mSinkHeight, 0, FX32_ONE);

    (this->*sDossyStates[mState])();

    mDistToCenter = Vec3_HorzDist(&mPos, &mSpawnPos);
    mAngToCenter = Vec3_HorzAngle(&mPos, &mSpawnPos);

    offCenter = AngleDiff(mAngToCenter, mAngle.y);

    /* Her neck's horizontal reach pushes out the inner edge of the ring
       she swims in, or the outer edge once offCenter is 0x4000 or more. */
    neck = FX_CosIdx((u16)offCenter >> 4) * DOSSY_NECK_REACH;
    neckReach = FX_MUL(neck, FX_SinIdx((u16)mPlatforms[1].mRot.x >> 4));
    if (offCenter < DEG(90)) {
        inner = neckReach + FX32_CONST(1528);
        outer = FX32_CONST(2428);
    } else {
        inner = FX32_CONST(1528);
        outer = neckReach + FX32_CONST(2428);
    }

    if (mDistToCenter >= outer) {
        mPos.x = mSpawnPos.x - FX_MUL(outer, FX_SinIdx((u16)mAngToCenter >> 4));
        mPos.z = mSpawnPos.z - FX_MUL(outer, FX_CosIdx((u16)mAngToCenter >> 4));
    } else if (mDistToCenter <= inner) {
        mPos.x = mSpawnPos.x - FX_MUL(inner, FX_SinIdx((u16)mAngToCenter >> 4));
        mPos.z = mSpawnPos.z - FX_MUL(inner, FX_CosIdx((u16)mAngToCenter >> 4));
    }

    UpdatePos(0);
    dBgCh_Actr_UpdateContinuous_Veneer(&mWithMeshClsn);
    mPos.y = mSpawnPos.y - mSinkHeight - mPushDownHeight;
    mAnmModel.Advance();
    UpdateModelMatrix();
    UpdatePlatformMatrices();
    UpdatePlatformClsn();
    mClsnState = CLSN_STATE_NONE;
    mClsnPlayer = 0;
    return 1;
}

int daDossyCap_c::Render() {
    unsigned int flags = mCapIcon.mFlags;
    if ((flags << 30) >> 31) {
        Vector3 scale;
        scale.x = FX32_CONST(2.75);
        scale.y = FX32_CONST(2.75);
        scale.z = FX32_CONST(2.75);
        mModel.Render(&scale);
    }
    return 1;
}

int daDossy_c::Render() {
    mAnmModel.Render(0);
    return 1;
}

int daDossy_c::CleanupResources() {
    int i;
    gWarioCapModelFile.Release();
    for (i = 0; i < DOSSY_NUM_PLATFORMS; i++) {
        mPlatforms[i].mClsn.Disable();
        sDossyCollisionFiles[i]->Release();
    }
    for (i = 0; i < DOSSY_NUM_ANIMS; i++)
        sDossyAnimFiles[i]->Release();
    gDossyModelFile.Release();
    return 1;
}

void daDossy_c::UpdateModelMatrix() {
    Matrix4x3_FromRotationY(&mAnmModel.mat4x3, mAngle.y);
    mAnmModel.mat4x3.t.x = mPos.x >> 3;
    mAnmModel.mat4x3.t.y = mPos.y >> 3;
    mAnmModel.mat4x3.t.z = mPos.z >> 3;
}

void daDossyCap_c::UpdateModelMatrix() {
    Vector3 pos;
    Vec3_Asr(&pos, &this->mPos, DOSSY_POS_SHIFT);
    Matrix4x3_FromTranslation(&gScratchMtx, pos.x, pos.y, pos.z);
    Matrix4x3_ApplyInPlaceToRotationY(&gScratchMtx, this->mAngle.y);
    Matrix4x3_ApplyInPlaceToRotationX(&gScratchMtx, this->mAngle.x);
    this->mModel.mat4x3 = gScratchMtx;
}

void daDossy_c::UpdatePlatformMatrices() {
    Vector3s rot;
    Vector3 v;
    Matrix4x3 base;
    s32 i;

    Matrix4x3_FromTranslation(&gScratchMtx, mPos.x, mPos.y, mPos.z);
    Matrix4x3_ApplyInPlaceToRotationY(&gScratchMtx, mAngle.y);
    base = gScratchMtx;
    for (i = 0; i < DOSSY_NUM_PLATFORMS; i++) {
        ModelBone *bone = &mAnmModel.data.bones[sPlatformBones[i]];
        {
            u16 tz = bone->rotZ;
            u16 ty = bone->rotY;
            u16 tx = bone->rotX;
            rot.x = tx;
            rot.y = ty;
            rot.z = tz;
        }
        mPlatforms[i].mRot = rot;
        if (i == DOSSY_HEAD_PLATFORM) {
            mPlatforms[i].mRot.x += mPlatforms[1].mRot.x;
            mPlatforms[i].mRot.y += mPlatforms[1].mRot.y;
            mPlatforms[i].mRot.z += mPlatforms[1].mRot.z;
        }
        v.x = 0;
        v.y = 0;
        v.z = 0;
        gScratchMtx = base;
        MTX_Concat43(&mAnmModel.data.transforms[sPlatformBones[i]], &gScratchMtx,
                     &gScratchMtx);
        v.x = gScratchMtx.t.x;
        v.y = gScratchMtx.t.y;
        v.z = gScratchMtx.t.z;
        VEC_Subtract(&v, &mPos, &v);
        Vec3_LslInPlace(&v, DOSSY_POS_SHIFT);
        VEC_Add(&v, &mPos, &v);
        if (i == DOSSY_HEAD_PLATFORM) {
            s32 scaled;
            mHeadRotX = mPlatforms[2].mRot.x;
            mHomePos = v;
            scaled = FX_SinIdx((u16)mHeadRotX >> 4) * DOSSY_CAP_FORWARD_REACH;
            mCapPos = mHomePos;
            mCapPos.x += FX_MUL(scaled, FX_SinIdx((u16)mAngle.y >> 4));
            mCapPos.y += FX32_CONST(140) - FX_SinIdx((u16)mHeadRotX >> 4) * DOSSY_CAP_LIFT;
            mCapPos.z += FX_MUL(scaled, FX_CosIdx((u16)mAngle.y >> 4));
            mHomePos.x += FX_SinIdx((u16)mAngle.y >> 4) * DOSSY_HOME_FORWARD_REACH;
            mHomePos.y += FX32_CONST(80);
            mHomePos.z += FX_CosIdx((u16)mAngle.y >> 4) * DOSSY_HOME_FORWARD_REACH;
        }
        Matrix4x3_FromTranslation(&gScratchMtx, v.x, v.y, v.z);
        Matrix4x3_ApplyInPlaceToRotationY(&gScratchMtx, mAngle.y + mPlatforms[i].mRot.y);
        Matrix4x3_ApplyInPlaceToRotationX(&gScratchMtx, mPlatforms[i].mRot.x);
        Matrix4x3_ApplyInPlaceToRotationZ(&gScratchMtx, mPlatforms[i].mRot.z);
        mPlatforms[i].mClsnNextMat = gScratchMtx;
        mPlatforms[i].mClsn.Transform(mPlatforms[i].mClsnNextMat, mAngle.y);
    }
}

void daDossy_c::UpdateSwim() {
    int landed = 0;

    if (mCylClsn2.otherOwner != 0) {
        daPly_c *player = (daPly_c *)dActor_c::FindWithID(mCylClsn2.otherOwner);
        if (player != 0 && player->mIsAirborne == 0)
            landed = 1;
    }

    if (mCylClsn1.otherOwner != 0 || landed != 0) {
        mState++;
        mHorzSpeed = 0;
        mAngVelY = 0;
        mAnmModel.SetAnim((BCA_File *)gDossyHeadDownAnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
        mCylClsn1.Clear();
        mCylClsn2.Clear();
        mStateTimer = 0;
        mPushDownHeight = mStateState = 0;
        PlayBank3SoundAt(NCS_SE_SCT_DSY_VOICE, &mCamSpacePos);
    } else {
        s16 target;
        int speed;
        dActor_c *player = mClsnPlayer;
        if (player != 0) {
            target = player->mAngle.y;
            speed = FX32_CONST(7);
        } else {
            s16 a = cstd::atan2(FX32_CONST(2000), mDistToCenter - FX32_CONST(2000.0));
            if ((s16)(mAngle.y - mAngToCenter) < 0)
                a = -a;
            target = mAngToCenter + a;
            speed = FX32_CONST(3.5);
        }
        ApproachLinear(mHorzSpeed, speed, FX32_CONST(0.25));

        ApproachLinear(mAngVelY, (s16)(target - mAngle.y) / DOSSY_TURN_DIVISOR, DOSSY_TURN_STEP);

        mAngle.y += mAngVelY;
        mPrevAngle.y = mAngle.y;

        mCylClsn1.Clear();
        mCylClsn2.Clear();
        mCylClsn1.Update();
        Vector3 offset;
        offset.x = 0;
        offset.y = FX32_CONST(80);
        offset.z = FX32_CONST(336);
        mCylClsn2.SetPosRelativeToActor(offset);
        mCylClsn2.Update();
    }
}

void daDossy_c::UpdateHeadDown() {
    Vector3 playerPos;

    if (mStateState == HEAD_DOWN_STEP_PUSH_DOWN) {
        mPushDownHeight += FX32_CONST(10);
        if (mPushDownHeight >= FX32_CONST(100)) {
            mPushDownHeight = FX32_CONST(100);
            mStateState++;
        }
    } else if (mStateState == HEAD_DOWN_STEP_SPRING_BACK) {
        mPushDownHeight -= FX32_CONST(5);
        if (mPushDownHeight <= 0) {
            mPushDownHeight = 0;
            mStateState++;
        }
    }

    if (mAnmModel.Finished() == 0)
        return;

    mStateTimer++;
    DecIfAbove0_Short(&mRideCooldown);

    if (mClsnPlayer != 0) {
        if (mClsnState == CLSN_STATE_HEAD && mRideCooldown == 0) {
            if (mCap == 0 || mCap->IsRealCap() == 0) {
                playerPos = mClsnPlayer->mPos;
                if (playerPos.y >= mHomePos.y && Vec3_HorzDist(&playerPos, &mHomePos) < FX32_CONST(136) &&
                    ((daPly_c *)mClsnPlayer)->SetNoControlState(PLAYER_NOCTRL_WATCH_EVENT, -1, 0) != 0) {
                    mState++;
                    mStateState = HEAD_UP_STEP_RAISE;
                    mAnmModel.SetAnim((BCA_File *)gDossyHeadUpAnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE,
                                      0);
                    mRider = mClsnPlayer;
                }
            }
        }
        if (Vec3_HorzDist(&mPos, &mClsnPlayer->mPos) < FX32_CONST(500))
            mStateTimer = 0;
    } else {
        if (mStateTimer > DOSSY_WAIT_FRAMES) {
            mState++;
            mStateState = HEAD_UP_STEP_RAISE;
            mAnmModel.SetAnim((BCA_File *)gDossyHeadUpAnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
        }
        mStateTimer++;
    }
}

void daDossy_c::UpdateHeadUp() {
    switch (mStateState) {
    case HEAD_UP_STEP_RAISE:
        if (mAnmModel.Finished() == 0)
            return;
        mStateState = HEAD_UP_STEP_WAIT_RIDER;
        mAnmModel.SetAnim((BCA_File *)gDossySwimAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
        if (mRider == 0)
            return;
        ((daPly_c *)mRider)->EndWatchEvent(5 /* argument of EndWatchEvent */);
        return;
    case HEAD_UP_STEP_WAIT_RIDER:
        if (mRider != 0) {
            if (((daPly_c *)mRider)->IsInNoControlKind(PLAYER_NOCTRL_WATCH_EVENT) != 0)
                return;
        }
        mState = STATE_SWIM;
        mStateState = 0;
        mRider = 0;
        return;
    }
}

static inline int IsOffScreen(dActor_c *actor) {
    return (actor->mFlags & MFLAG_OFF_SCREEN) != 0;
}

int daDossy_c::UpdatePlatformClsn() {
    int i;

    if (IsOffScreen(this)) {
        for (i = 0; i < DOSSY_NUM_PLATFORMS; i++) {
            if (mPlatforms[i].mClsn.IsEnabled())
                mPlatforms[i].mClsn.Disable();
        }
        return 1;
    }
    for (i = 0; i < DOSSY_NUM_PLATFORMS; i++) {
        if (!mPlatforms[i].mClsn.IsEnabled())
            mPlatforms[i].mClsn.Enable(this);
    }
    return 0;
}

static inline int IsPlayerActor(dActor_c *actor) {
    return actor->actorID == ACTOR_PLAYER;
}

int daDossyCap_c::ReleaseCapIfTouched() {
    daPly_c *player;
    u32 id;

    /* Single exit for the failure path: an early return per check is
       56 bytes longer. */
    id = this->mdCcAc_c.otherOwner;
    if (id != 0 && (this->mdCcAc_c.hitFlags & DCC_PLAYER)) {
        player = (daPly_c *)dActor_c::FindWithID(id);
        if (player != 0) {
            if (IsPlayerActor(player) && player->mIsAirborne == 0 && player->IsInNoControlKind(PLAYER_NOCTRL_WATCH_EVENT) == 0) {
                Vector3 *playerPos = &player->mPos;
                Vector3 pos = *playerPos;
                int idx = (u16)player->mAngle.y >> 4;
                int speed = player->mHorzSpeed;

                pos.y += FX32_CONST(80);
                pos.x += FX_MUL(speed, FX_SinIdx(idx));
                pos.z += FX_MUL(speed, FX_CosIdx(idx));
                if (dActor_c::Spawn(ACTOR_OBJ_MARIO_CAP, DOSSY_CAP_SPAWN_PARAM, pos, &this->mAngle, this->mAreaId, -1) != 0) {
                    this->mCapIcon.Unlink();
                    this->mCapIcon.Link(this, 2, 0, 0); /* arguments of CapIcon::Link */
                    this->mCarrier->mRideCooldown = DOSSY_RIDE_COOLDOWN;
                }
                return 1;
            }
        }
    }
    return 0;
}

DorriePlatform::~DorriePlatform() {}

/* The eleven file-scope resource handles, in retail initializer order: the
   model file, three animation files, then seven collision files. */
ModelFile gDossyModelFile(ASSET_DOSSY_BMD);
AnimFile gDossyHeadDownAnimationFile(ASSET_DOSSY_HEAD_DOWN_BCA);
AnimFile gDossyHeadUpAnimationFile(ASSET_DOSSY_HEAD_UP_BCA);
AnimFile gDossySwimAnimationFile(ASSET_DOSSY_SWIM_BCA);
ClsnFile gDossyArmLCollisionFile(ASSET_DOSSY_ARM_L_KCL);
ClsnFile gDossyArmRCollisionFile(ASSET_DOSSY_ARM_R_KCL);
ClsnFile gDossyLegLCollisionFile(ASSET_DOSSY_LEG_L_KCL);
ClsnFile gDossyLegRCollisionFile(ASSET_DOSSY_LEG_R_KCL);
ClsnFile gDossyNeckCollisionFile(ASSET_DOSSY_NECK_KCL);
ClsnFile gDossyBodyCollisionFile(ASSET_DOSSY_BODY_KCL);
ClsnFile gDossyHeadCollisionFile(ASSET_DOSSY_HEAD_KCL);

/* The state table Behavior dispatches through: three pointer-to-member
   records. Retail stores the records as compiler temporaries in .data
 and the live table in .bss.

   Each handler is named for the animation the previous one installs before
   advancing mState, which makes the ring closed: InitResources and
   UpdateHeadUp both set ASSET_DOSSY_SWIM_BCA for slot 0, UpdateSwim sets
   ASSET_DOSSY_HEAD_DOWN_BCA for slot 1, and UpdateHeadDown sets
   ASSET_DOSSY_HEAD_UP_BCA for slot 2. */
extern "C" StateFunc sDossyStates[3] = {
    &daDossy_c::UpdateSwim,
    &daDossy_c::UpdateHeadDown,
    &daDossy_c::UpdateHeadUp,
};

/* The seven collision-property blocks InitResources gives the platforms, and
   the table that picks one per platform. Platforms 0..2 select blocks 5..3,
   whose third word is 0x00041fc0 (a different wall property); the others
   select the 0x00000fc0 blocks. */
CLPS_Block sDorriePlatformClpsBlocks[7] = {
    {
        CLPS_TAG,
        CLPS_ENTRY_STRIDE,
        0x0001,
        {{CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 0, 0), CLPS_NO_PATH}, CLPS_UNUSED_ENTRY, CLPS_UNUSED_ENTRY},
    },
    {
        CLPS_TAG,
        CLPS_ENTRY_STRIDE,
        0x0001,
        {{CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 0, 0), CLPS_NO_PATH}, CLPS_UNUSED_ENTRY, CLPS_UNUSED_ENTRY},
    },
    {
        CLPS_TAG,
        CLPS_ENTRY_STRIDE,
        0x0001,
        {{CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 0, 0), CLPS_NO_PATH}, CLPS_UNUSED_ENTRY, CLPS_UNUSED_ENTRY},
    },
    {
        CLPS_TAG,
        CLPS_ENTRY_STRIDE,
        0x0001,
        {{CLPS_W0(0, 1, 0, CLPS_NO_VIEW, 8, 0), CLPS_NO_PATH}, CLPS_UNUSED_ENTRY, CLPS_UNUSED_ENTRY},
    },
    {
        CLPS_TAG,
        CLPS_ENTRY_STRIDE,
        0x0001,
        {{CLPS_W0(0, 1, 0, CLPS_NO_VIEW, 8, 0), CLPS_NO_PATH}, CLPS_UNUSED_ENTRY, CLPS_UNUSED_ENTRY},
    },
    {
        CLPS_TAG,
        CLPS_ENTRY_STRIDE,
        0x0001,
        {{CLPS_W0(0, 1, 0, CLPS_NO_VIEW, 8, 0), CLPS_NO_PATH}, CLPS_UNUSED_ENTRY, CLPS_UNUSED_ENTRY},
    },
    {CLPS_TAG,
     CLPS_ENTRY_STRIDE,
     0x0001,
     {{CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 0, 0), CLPS_NO_PATH}, CLPS_UNUSED_ENTRY, CLPS_UNUSED_ENTRY}}};

CLPS_Block *sDorriePlatformClps[7] = {
    &sDorriePlatformClpsBlocks[5], &sDorriePlatformClpsBlocks[4], &sDorriePlatformClpsBlocks[3],
    &sDorriePlatformClpsBlocks[2], &sDorriePlatformClpsBlocks[1], &sDorriePlatformClpsBlocks[0],
    &sDorriePlatformClpsBlocks[6],
};
