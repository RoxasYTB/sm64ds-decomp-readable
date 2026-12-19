enum daObjDlPyramid_c_AssetId { ASSET_DL_PYRAMID_BMD = 0x05dd, ASSET_DL_PYRAMID_KCL = 0x05de };

#include "engine/collision/surface_params.h"
#include "game/actors/object/pyramid_top.h"
#include "game/actors/object/pyramid_top_tag.h"
#include "game/game_common.h"
#include "audio/sound_player.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_world.h"
#include "menu/hud/minimap.h"
#include "game/stage/stage_events.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "engine/math/matrix_stack.h"
#include "nitro/fx/fx_trigonometry.h"
#include "audio/sound_ids.h"

#define OBJ_DL_PYRAMID_DESCEND_STATE_TIMER_FRAMES_LIMIT 60

#define OBJ_DL_PYRAMID_CLSN_SCALE 0x199
#define OBJ_DL_PYRAMID_EVENT_SUNK 0xe
#define OBJ_DL_PYRAMID_SWAY_AMP 0x28
#define OBJ_DL_PYRAMID_BOB_AMP 0xa

#define STATE_WAIT_TAGS 0
#define STATE_DESCEND 1
#define STATE_SETTLE 2

#define PYRAMID_TAG_COUNT 4

#define PYRAMID_DESCEND_FRAMES 150

enum daObjDlPyramid_c_ActorId {
    ACTOR_DL_PYRAMID = 85,
};

struct BMD_File;
struct KCL_File;

extern CLPS_Block sObjDlPyramidClps;

extern ModelFile gDlPyramidModelFile;
extern ClsnFile gDlPyramidCollisionFile;

#pragma defer_codegen off

daObjDlPyramid_c::~daObjDlPyramid_c() {}

daObjDlPyramidDummy_c::~daObjDlPyramidDummy_c() {}

void daObjDlPyramid_c::FinishDescent() {
    Vector3 v;
    v.x = mPos.x;
    v.y = mPos.y;
    v.z = mPos.z;
    v.y += FX32_CONST(250);
    Particle::System::NewSimple(kPtclPyramidTopSunkA, v.x, v.y, v.z);
    Particle::System::NewSimple(kPtclPyramidTopSunkB, v.x, v.y, v.z);
    Particle::System::NewSimple(kPtclPyramidTopSunkC, v.x, v.y, v.z);
    Particle::System::NewSimple(kPtclPyramidTopSunkD, v.x, v.y, v.z);
    MarkForDestruction();
    Event::SetBit(OBJ_DL_PYRAMID_EVENT_SUNK);
    dMap_c::UpdateLevelSpecific();
}

void daObjDlPyramid_c::Descend() {
    mPos.x = FX_SinIdx((u16)(s16)(mStateTimer << 14) >> 4) * OBJ_DL_PYRAMID_SWAY_AMP + mHomePos.x;
    if (mStateTimer < OBJ_DL_PYRAMID_DESCEND_STATE_TIMER_FRAMES_LIMIT) {
        int bob = FX_SinIdx((u16)(s16)(mStateTimer << 13) >> 4) * OBJ_DL_PYRAMID_BOB_AMP;
        if (bob < 0)
            bob = -bob;
        mPos.y = mHomePos.y + bob;
    } else {
        mAngVelY += DEG(1.40625);
        if (mAngVelY > FX32_CONST(1.5)) {
            mAngVelY = DEG(33.75);
            mSpeed.y = FX32_CONST(5);
        }
        mAngle.y += mAngVelY;
        mPos.y += mSpeed.y;
    }
    mSpinParticleID = Particle::System::New(mSpinParticleID, kPtclPyramidTopSinking, mPos.x, mPos.y,
                                            mPos.z, 0, 0);
    if (mStateTimer == PYRAMID_DESCEND_FRAMES)
        mState = STATE_SETTLE;
}

void daObjDlPyramid_c::UpdateClsnMatrix() {
    Matrix4x3_FromRotationY(&mClsnMat2, mAngle.y);
    mClsnMat2.t.x = mPos.x;
    mClsnMat2.t.y = mPos.y;
    mClsnMat2.t.z = mPos.z;
    mMeshCollider.Transform(mClsnMat2, mAngle.y);
}

void daObjDlPyramid_c::UpdateModelMatrix() {
    Matrix4x3_FromRotationY(&mTopModel.mat4x3, mAngle.y);
    mTopModel.mat4x3.t.x = mPos.x >> 3;
    mTopModel.mat4x3.t.y = mPos.y >> 3;
    mTopModel.mat4x3.t.z = mPos.z >> 3;
}

int daObjDlPyramid_c::CleanupResources() {
    mMeshCollider.Disable();
    gDlPyramidModelFile.Release();
    gDlPyramidCollisionFile.Release();
    return 1;
}

int daObjDlPyramid_c::Render() {
    mTopModel.Render(0);
    return 1;
}

int daObjDlPyramid_c::Behavior() {
    u8 state = mState;
    switch (state) {
    case STATE_WAIT_TAGS:
        if (mNumTagsTriggered == PYRAMID_TAG_COUNT)
            mState++;
        break;
    case STATE_DESCEND:
        Sound::PlaySecretSound(this, &mSoundTimer);
        if (mStateTimer == 0)
            Sound::PlayBank3(NCS_SE_SCT_PYRAMID_SHAKE, mCamSpacePos);
        Descend();
        break;
    case STATE_SETTLE:
        if (Sound::PlaySecretSound(this, &mSoundTimer)) {
            Sound::PlayBank3(NCS_SE_SCT_PYRAMID_EXPLODE, mCamSpacePos);
            FinishDescent();
        } else {
            Descend();
        }
        break;
    }
    mStateTimer++;
    if (state != mState)
        mStateTimer = 0;
    UpdateModelMatrix();
    UpdateClsnMatrix();
    return 1;
}

s32 daObjDlPyramidDummy_c::Behavior() {
    if (mCylinder.otherOwner != 0) {
        if (mPyramidTopID == 0) {
            MarkForDestruction();
            return 1;
        }

        daObjDlPyramid_c *top = (daObjDlPyramid_c *)dActor_c::FindWithID(mPyramidTopID);
        if (top != 0)
            ++top->mNumTagsTriggered;

        MarkForDestruction();
        return 1;
    }

    mCylinder.Clear();
    mCylinder.Update();
    return 1;
}

int daObjDlPyramid_c::InitResources() {
    BMD_File *bmd = dExtSimpleModel_c::LoadFile(gDlPyramidModelFile);
    mTopModel.SetFile(bmd, 1, -1);
    UpdateModelMatrix();
    UpdateClsnMatrix();
    KCL_File *kcl = dBgW_Kc::LoadFile(gDlPyramidCollisionFile);
    mMeshCollider.SetFile(kcl, mClsnMat2, OBJ_DL_PYRAMID_CLSN_SCALE, mAngle.y, sObjDlPyramidClps);
    mMeshCollider.SetBeforeClsnCallback(&dBgW::UpdatePosAndAngs);
    mMeshCollider.Enable(this);
    mHomePos.x = mPos.x;
    mHomePos.y = mPos.y;
    mHomePos.z = mPos.z;
    mAngVelY = 0;
    mNumTagsTriggered = 0;
    mState = STATE_WAIT_TAGS;
    mSpinParticleID = 0;
    mSoundTimer = 0;
    Event::ClearBit(OBJ_DL_PYRAMID_EVENT_SUNK);
    return 1;
}

s32 daObjDlPyramidDummy_c::InitResources() {
    dActor_c *top = dActor_c::FindWithActorID(ACTOR_DL_PYRAMID, 0);
    if (top == 0) {
        MarkForDestruction();
        return 1;
    }

    mPyramidTopID = top->uniqueID;
    mCylinder.Init(this, FX32_CONST(125), FX32_CONST(40), DCC_CHAR_MOVEMENT, DCC_PLAYER);
    return 1;
}

daObjDlPyramidDummy_c *daObjDlPyramidDummy_c_classInit() {
    return new daObjDlPyramidDummy_c;
}

daObjDlPyramid_c *daObjDlPyramid_c_classInit() {
    return new daObjDlPyramid_c;
}

ModelFile gDlPyramidModelFile(ASSET_DL_PYRAMID_BMD);
ClsnFile gDlPyramidCollisionFile(ASSET_DL_PYRAMID_KCL);
