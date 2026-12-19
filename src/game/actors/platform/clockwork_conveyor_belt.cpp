enum daObjCtMecha04_c_AssetId {
    ASSET_CT_MECHA_OBJ04L_BMD = 0x05be,
    ASSET_CT_MECHA_OBJ04L_KCL = 0x05bf,
    ASSET_CT_MECHA_OBJ04S_BMD = 0x05c0,
    ASSET_CT_MECHA_OBJ04S_KCL = 0x05c1
};

#include "game/game_common.h"
#include "game/actors/platform/clockwork_conveyor_belt.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_world.h"
#include "engine/collision/terrain_query_ground.h"
#include "nitro/fx/fx_types.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/course_random.h"
#include "nitro/fx/fx_trigonometry.h"
#include "audio/sound_player.h"
#include "audio/sound_ids.h"

#define OBJ_CT_MECHA04_CLSN_SCALE 0x199

#define OBJ_CT_MECHA04_SHADOW_ALPHA 15
#define OBJ_CT_MECHA04_BELT_ACCEL 0xcc
#define OBJ_CT_MECHA04_DIR_STEPS 7
#define OBJ_CT_MECHA04_DIR_STEP_FRAMES 20
#define OBJ_CT_MECHA04_DIR_MIN_FRAMES 10
#define OBJ_CT_MECHA04_RAND_HALF 0x7fff
#define OBJ_CT_MECHA04_SHADOW_Y FX32_CONST(1)

#define MFLAG_OFF_SCREEN 0x8

enum {
    ACTOR_CT_MECHA04L = 0x6f,
    ACTOR_CT_MECHA04S = 0x70,
    CLOCK_SETTING_RANDOM = 2,
    CLOCK_SETTING_STOPPED = 3
};

extern BTA_File sCtMecha04LTextureAnimation;
extern BTA_File sCtMecha04STextureAnimation;
BTA_File *sCtMecha04TextureAnimationFiles[2] = {
    &sCtMecha04LTextureAnimation,
    &sCtMecha04STextureAnimation,
};
extern SharedFilePtr *sCtMecha04ModelColumn[][3];
extern SharedFilePtr *sCtMecha04CollisionColumn[][3];
extern CLPS_Block *sCtMecha04ClpsColumn[][3];
extern u8 gLevelEntryBand;
extern const int sCtMecha04BeltSpeeds[4] = {
    0x1000,
    0x2000,
    0x0,
    0x0,
};

static inline int IsOffScreen(dActor_c *actor) {
    return (actor->mFlags & MFLAG_OFF_SCREEN) != 0;
}

static inline int IsLargeBelt(dActor_c *actor) {
    return actor->actorID == ACTOR_CT_MECHA04L;
}

daObjCtMecha04_c *daObjCtMecha04_c_classInit_CT_MECHA04S() {
    return new daObjCtMecha04_c();
}

daObjCtMecha04_c *daObjCtMecha04_c_classInit_CT_MECHA04L() {
    return new daObjCtMecha04_c();
}

void daObjCtMecha04_c::AfterClsnCallback(dBgW *collider, dActor_c *owner, dActor_c *other) {
    ((daObjCtMecha04_c *)owner)->MoveActorOnBelt(*other);
}

void daObjCtMecha04_c::MoveActorOnBelt(dActor_c &actor) {
    u16 angleForX = mAngle.y;
    int beltStepForX = mBeltSpeed << 2;
    int sinY = FX_SinIdx(angleForX >> 4);
    int deltaX = FX_MUL(beltStepForX, sinY);
    s32 *actorPosX = &actor.mPos.x;
    int oldX = *actorPosX;
    *actorPosX = oldX + deltaX;

    u16 angleForZ = mAngle.y;
    int beltStepForZ = mBeltSpeed << 2;
    s32 *actorPosZ = actorPosX + 2;
    int cosY = FX_CosIdx(angleForZ >> 4);
    int oldZ = *actorPosZ;
    int deltaZ = FX_MUL(beltStepForZ, cosY);
    *actorPosZ = oldZ + deltaZ;
}

int daObjCtMecha04_c::InitResources() {
    BTA_File *animationFiles[2];
    Vector3 position;
    unsigned char variant;
    void *modelFile;
    void *collisionFile;

    animationFiles[0] = sCtMecha04TextureAnimationFiles[0];
    animationFiles[1] = sCtMecha04TextureAnimationFiles[1];

    if (actorID != ACTOR_CT_MECHA04L) {
        if (actorID == ACTOR_CT_MECHA04S)
            mVariant = 1;
    } else {
        mVariant = 0;
    }

    variant = mVariant;
    modelFile = dExtSimpleModel_c::LoadFile(*sCtMecha04ModelColumn[variant][0]);
    mModel.SetFile((BMD_File *)modelFile, 1, -1);

    mShadowModel.InitCuboid();

    variant = mVariant;
    dExtAnmTexSRT_c::Prepare(*(BMD_File *)sCtMecha04ModelColumn[variant][0]->filePtr,
                             *animationFiles[variant]);

    mTextureTransformer.SetFile(*animationFiles[mVariant], ANIM_LOOP, FX32_ONE, 0);

    UpdateModelPosAndRotY();
    UpdateClsnPosAndRot();

    variant = mVariant;
    collisionFile = dBgW_Kc::LoadFile(*sCtMecha04CollisionColumn[variant][0]);
    mMeshCollider.SetFile((KCL_File *)collisionFile, mClsnMat, OBJ_CT_MECHA04_CLSN_SCALE, mAngle.y,
                          *sCtMecha04ClpsColumn[variant][0]);

    mMeshCollider.SetStoodOnCallback(&daObjCtMecha04_c::AfterClsnCallback);

    mTargetBeltSpeed = sCtMecha04BeltSpeeds[gLevelEntryBand];
    mBeltSpeed = mTargetBeltSpeed;
    mTextureTransformer.speed = mBeltSpeed;

    position.x = mPos.x;
    position.y = mPos.y;
    position.z = mPos.z;
    position.y -= FX32_CONST(10);

    {
        dBgCh_Gnd ground;

        ground.SetObjAndPos(position, 0);
        mGroundY = position.y;

        if (ground.DetectClsn())
            mGroundY = ground.clsnY;
    }

    return 1;
}

int daObjCtMecha04_c::Behavior() {
    if (gLevelEntryBand == CLOCK_SETTING_STOPPED) {
        mMeshCollider.SetStoodOnCallback(0);
        IsClsnInRange(0, 0);
    } else {
        if (!IsOffScreen(this)) {
            if (!mMeshCollider.GetStoodOnCallback()) {
                mMeshCollider.SetStoodOnCallback(&daObjCtMecha04_c::AfterClsnCallback);
            }

            if (gLevelEntryBand == CLOCK_SETTING_RANDOM) {
                if (ApproachLinear(mBeltSpeed, mTargetBeltSpeed, OBJ_CT_MECHA04_BELT_ACCEL) != 0 &&
                    DecIfAbove0_Short(&mDirectionTimer) == 0) {
                    unsigned int randomValue =
                        (u16)((unsigned int)RandomIntInternal(&gActorRng.value) >> 16);
                    mDirectionTimer = (s16)(((int)randomValue % OBJ_CT_MECHA04_DIR_STEPS) * OBJ_CT_MECHA04_DIR_STEP_FRAMES + OBJ_CT_MECHA04_DIR_MIN_FRAMES);
                    if (randomValue >= OBJ_CT_MECHA04_RAND_HALF) {
                        mTargetBeltSpeed = FX32_CONST(1.0);
                    } else {
                        mTargetBeltSpeed = -FX32_CONST(1.0);
                    }
                }
            } else {
                mBeltSpeed = sCtMecha04BeltSpeeds[gLevelEntryBand];
            }

            mTextureTransformer.speed = mBeltSpeed;
            mTextureTransformer.Advance();
            if (mBeltSpeed != 0) {
                mSoundHandle = Sound::PlayLong(mSoundHandle, NCS_SEQARC_SCENE, NCS_SE_SCL_CONVEYOR, mCamSpacePos, 0);
            }
        }

        IsClsnInRange(0, 0);
    }

    UpdateShadow();
    return 1;
}

int daObjCtMecha04_c::Render() {
    mTextureTransformer.Update(mModel.data);
    mModel.Render(0);
    return 1;
}

int daObjCtMecha04_c::CleanupResources() {
    if (mMeshCollider.IsEnabled())
        mMeshCollider.Disable();
    sCtMecha04ModelColumn[mVariant][0]->Release();
    sCtMecha04CollisionColumn[mVariant][0]->Release();
    return 1;
}

void daObjCtMecha04_c::UpdateShadow() {
    int heightDiff = mPos.y - mGroundY;
    int absHeightDiff = heightDiff < 0 ? -heightDiff : heightDiff;
    if (absHeightDiff > FX32_CONST(2000))
        return;

    Matrix4x3_FromRotationY(&mShadowMat, mAngle.y);
    mShadowMat.t.x = mPos.x >> 3;
    mShadowMat.t.y = (mGroundY + OBJ_CT_MECHA04_SHADOW_Y) >> 3;
    mShadowMat.t.z = mPos.z >> 3;

    if (IsLargeBelt(this)) {
        DropShadowScaleXYZ(mShadowModel, mShadowMat, FX32_CONST(500), FX32_CONST(50), FX32_CONST(1000), OBJ_CT_MECHA04_SHADOW_ALPHA);
        return;
    }

    DropShadowScaleXYZ(mShadowModel, mShadowMat, FX32_CONST(500), FX32_CONST(50), FX32_CONST(800), OBJ_CT_MECHA04_SHADOW_ALPHA);
}

ModelFile gCtMechaObj04sModelFile(ASSET_CT_MECHA_OBJ04S_BMD);
ModelFile gCtMechaObj04lModelFile(ASSET_CT_MECHA_OBJ04L_BMD);
ClsnFile gCtMechaObj04sCollisionFile(ASSET_CT_MECHA_OBJ04S_KCL);
ClsnFile gCtMechaObj04lCollisionFile(ASSET_CT_MECHA_OBJ04L_KCL);
