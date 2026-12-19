enum daSlide_Box_c_AssetId { ASSET_KI_SLIDE_BOX_BMD = 0x0645, ASSET_KI_SLIDE_BOX_KCL = 0x0646 };

#include "game/actors/object/sliding_box.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/surface_attributes.h"
#include "audio/sound_player.h"
#include "engine/collision/surface_hit.h"
#include "engine/collision/terrain_query_actor.h"
#include "nitro/fx/fx_trigonometry.h"
#include "nitro/fx/fx_coprocessor.h"
#include "engine/math/matrix_stack.h"

extern "C" ModelFile gKiSlideBoxModelFile;
extern "C" ClsnFile gKiSlideBoxCollisionFile;

extern struct CLPS_Block sSlideBoxClps;

extern "C" {
extern void hold_d_a_slide_box(void *thiz, void *kcl, void *mtx, int scale, short angleY,
                               void *clps);
}

enum { kClsnRadius = 0x14000 };

enum { kMeshScale = 0x199 };

enum { kSlideScale = 140, kHorzPosMax = 0x4ff000, kHorzPosMin = -0x32000, kFixRound = 0x800 };

enum { kSoundRange = 0x7d0000, kSoundSpeed = 0x3000, kRollSound = 0x9f, kSoundPlayer = 3 };

enum { kDeckSink = 0x8000 };

enum { kGravity = -0x2000, kTerminalVelocity = -0x14000 };

enum { kShipActorId = 0x39 };

enum { kStateSeekShip = 0, kStateFall = 1, kStateRide = 2 };

#define FixMul(a, b) ((int)(((long long)(a) * (b) + kFixRound) >> 12))

#pragma defer_codegen off

daSlide_Box_c::~daSlide_Box_c() {}

void daSlide_Box_c::UpdateModel() {
    Matrix4x3_FromRotationXYZExt(&mModel.mat4x3, mAngle.x, mAngle.y, mAngle.z);
    mModel.mat4x3.t.x = mPos.x >> 3;
    mModel.mat4x3.t.y = mPos.y >> 3;
    mModel.mat4x3.t.z = mPos.z >> 3;
}

int daSlide_Box_c::CleanupResources() {
    if (mMeshCollider.IsEnabled()) {
        mMeshCollider.Disable();
    }
    gKiSlideBoxModelFile.Release();
    gKiSlideBoxCollisionFile.Release();
    return 1;
}

int daSlide_Box_c::Render() {
    mModel.Render(0);
    return 1;
}

int daSlide_Box_c::Behavior() {
    Vector3 normal;

    switch (mState) {
    case kStateSeekShip:
        mShip = dActor_c::FindWithActorID(kShipActorId, 0);
        if (mShip == 0) {
            MarkForDestruction();
            break;
        }
        mState++;
    case kStateFall:
        UpdatePos(0);
        dBgCh_Actr_UpdateContinuous_Veneer(&mWithMeshClsn);
        if (mWithMeshClsn.IsOnGround()) {
            mState++;
            mBasePos.x = mPos.x;
            mBasePos.y = mPos.y;
            mBasePos.z = mPos.z;
        }
        break;
    case kStateRide: {
        s16 *shipAngles = &mShip->mAngle.x;
        int spd;
        mAngle.x = shipAngles[0];
        mAngle.y = shipAngles[1];
        mAngle.z = shipAngles[2];
        mPrevAngle.y = mAngle.y;
        mHorzSpeed = FX_SinIdx((u16)mAngle.x >> 4) * kSlideScale;
        mHorzPos += mHorzSpeed;
        spd = mHorzPos;
        if (spd >= kHorzPosMax)
            mHorzPos = kHorzPosMax;
        else if (spd < kHorzPosMin)
            mHorzPos = kHorzPosMin;
        mPos.x = mBasePos.x + FixMul(mHorzPos, FX_SinIdx((u16)mAngle.y >> 4));
        mPos.z = mBasePos.z + FixMul(mHorzPos, FX_CosIdx((u16)mAngle.y >> 4));
        mHorzSpeed = 0;
        UpdatePos(0);
        dBgCh_Actr_UpdateContinuous_Veneer(&mWithMeshClsn);
        if (mWithMeshClsn.IsOnGround()) {
            dBgPi *floor = mWithMeshClsn.GetFloorResult();
            floor->surface.CopyNormalTo(normal);
            if (normal.y != 0) {
                mSpeed.y =
                    -(FX_Div(FixMul(normal.x, mSpeed.x) + FixMul(normal.z, mSpeed.z), normal.y) +
                      kDeckSink);
            }
        }
        if (DistToCPlayer() < kSoundRange) {
            int vel = mHorzSpeed;
            if (vel < 0)
                vel = -vel;
            if (vel > kSoundSpeed) {
                mSoundID = Sound::PlayLong(mSoundID, kSoundPlayer, kRollSound, mCamSpacePos, 0);
            }
        }
        break;
    }
    }

    UpdateModel();
    if (IsClsnInRange(0, 0)) {
        UpdateClsnPosAndRot();
    }
    return 1;
}

int daSlide_Box_c::InitResources() {
    BMD_File *modelFile = dExtSimpleModel_c::LoadFile(gKiSlideBoxModelFile);
    mModel.SetFile(modelFile, 1, -1);
    UpdateModel();
    UpdateClsnPosAndRot();
    KCL_File *clsnFile = dBgW_Kc::LoadFile(gKiSlideBoxCollisionFile);
    mMeshCollider.SetFile((clsnFile), mClsnMat, kMeshScale, mAngle.y, sSlideBoxClps);
    mMeshCollider.SetBeforeClsnCallback(&dBgW::UpdatePosWithTransform);
    mWithMeshClsn.Init(this, kClsnRadius, kClsnRadius, 0, 0);
    mVertAccel = kGravity;
    mTerminalVelocity = kTerminalVelocity;
    mShip = 0;
    mState = kStateSeekShip;
    mSoundID = 0;
    return 1;
}

daSlide_Box_c *daSlide_Box_c_classInit() {
    return new daSlide_Box_c();
}

ModelFile gKiSlideBoxModelFile(ASSET_KI_SLIDE_BOX_BMD);
ClsnFile gKiSlideBoxCollisionFile(ASSET_KI_SLIDE_BOX_KCL);

extern "C" {
u32 sSlideBoxBssTail[3];
}
