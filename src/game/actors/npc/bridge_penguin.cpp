enum daPgDfdr_c_AssetId {
    ASSET_PENGUIN_BMD = 0x03fb,
    ASSET_PENGUIN_KCL = 0x03fc,
    ASSET_PENGUIN_BACK_BCA = 0x03fe,
    ASSET_PENGUIN_WAIT1_BCA = 0x0406,
    ASSET_PENGUIN_WAIT1_BTP = 0x0407,
    ASSET_PENGUIN_WALK2_BCA = 0x0409
};

#include "engine/collision/surface_params.h"
#include "audio/sound_ids.h"
#include "game/game_common.h"
#include "game/actors/npc/bridge_penguin.h"
#include "game/player/player_actor.h"
#include "game/game_decls.h"
#include "engine/file/shared_file_ref.h"
#include "engine/model/model_texture_pattern.h"
#include "engine/collision/terrain_query_ground.h"
#include "nitro/fx/fx_types.h"
#include "audio/sound_player.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"

#define PG_DFDR_NUM_ANIMATION_FILES 3

#define PG_DFDR_INIT_STATE_TURN_TIMER_FRAMES 20

#define PG_DFDR_CLSN_SCALE 0x199
#define PG_DFDR_START_ANGLE_Y 0xdd30
#define PG_DFDR_START_POS_Z 0x182bb8
#define PG_DFDR_TURN_STEP 0x514
#define PG_DFDR_WALK2_STEP_FRAME_A 10
#define PG_DFDR_WALK2_STEP_FRAME_B 22
#define PG_DFDR_BACK_STEP_FRAME_A 9
#define PG_DFDR_BACK_STEP_FRAME_B 22

struct BMD_File;
struct BTP_File;

extern CLPS_Block sPgDfdrClps;

enum {
    kStateTurn = 0,
    kStateWalk = 1,
    kStepCount = 9,
    kSkipRender = 2
};

typedef daPgDfdr_c::StateFunc DfdrStateFunc;
typedef daPgDfdr_c::State DfdrStateTable;

extern ClsnFile gPenguinCollisionFile;
extern ModelFile gPenguinModelFile;
extern TexSeqFile gPgDfdrPenguinWait1TextureSequenceFile;
extern AnimFile gPgDfdrPenguinWait1AnimationFile;
extern AnimFile gPenguinWalk2AnimationFile;
extern AnimFile gPenguinBackAnimationFile;

extern SharedFilePtr *const sPgDfdrAnimationFiles[3] = {
    &gPgDfdrPenguinWait1AnimationFile,
    &gPenguinWalk2AnimationFile,
    &gPenguinBackAnimationFile,
};
extern DfdrStateTable sPgDfdrStates[2];
struct PatrolStep {
    s32 distance;
    s32 speed;
    s16 startHeading;
    s16 endHeading;
};
extern PatrolStep sPgDfdrPatrolSteps[];

daPgDfdr_c *daPgDfdr_c_classInit() {
    return new daPgDfdr_c();
}

s32 daPgDfdr_c::InitResources() {
    int i;
    void *file;
    Vector3 pos;

    file = dExtSimpleModel_c::LoadFile(gPenguinModelFile);
    mAnmModel.SetFile((BMD_File *)file, 1, -1);

    for (i = 0; i < PG_DFDR_NUM_ANIMATION_FILES; i++) {
        SharedFilePtr *anim = sPgDfdrAnimationFiles[i];
        dExtFrameCtrl_c::LoadFile(*anim);
    }

    dExtAnmTexPat_c::LoadFile(gPgDfdrPenguinWait1TextureSequenceFile);
    dExtAnmTexPat_c::Prepare(*(BMD_File *)gPenguinModelFile.filePtr,
                             *(BTP_File *)gPgDfdrPenguinWait1TextureSequenceFile.filePtr);
    mTextureSequence.SetFile(*(BTP_File *)gPgDfdrPenguinWait1TextureSequenceFile.filePtr, ANIM_LOOP, FX32_ONE, 0);

    mAngle.y = PG_DFDR_START_ANGLE_Y;
    mPrevAngle.y = mAngle.y;
    mPos.x = FX32_CONST(1732);
    mPos.y = FX32_CONST(3250);
    mPos.z = PG_DFDR_START_POS_Z;
    UpdateModelMatrix();

    file = dBgW_Kc::LoadFile(gPenguinCollisionFile);
    mMeshCollider.SetFile((KCL_File *)file, mClsnMat, PG_DFDR_CLSN_SCALE, mAngle.y, sPgDfdrClps);
    mMeshCollider.SetBeforeClsnCallback(&dBgW::UpdatePosAndAngs);

    mVertAccel = 0;
    mTerminalVelocity = 0;
    mdCcAc_c.Init(this, FX32_CONST(130), FX32_CONST(200), DCC_CHAR_PROJECTILE | DCC_PLAYER_INTERACT, 0);
    SetState(kStateWalk);

    pos.x = mPos.x;
    pos.y = mPos.y;
    pos.z = mPos.z;
    pos.y += FX32_CONST(20);
    dBgCh_Gnd ground;
    ground.SetObjAndPos(pos, 0);
    if (ground.DetectClsn())
        mPos.y = ground.clsnY;
    else
        mPos.y = pos.y;
    mScale.x = FX32_ONE;
    mScale.y = FX32_ONE;
    mScale.z = FX32_ONE;
    return 1;
}

s32 daPgDfdr_c::Behavior() {
    IsClsnInRangeOnScreen(0, 0);
    CallStateBehavior();
    if (ClosestPlayer()->IsInsideOfCannon()) {
        mFlags &= ~kSkipRender;
    } else {
        mFlags |= kSkipRender;
    }
    mAnmModel.Advance();
    mTextureSequence.Advance();
    mdCcAc_c.Clear();
    mdCcAc_c.Update();
    UpdateModelMatrix();
    return 1;
}

s32 daPgDfdr_c::Render() {
    mTextureSequence.Update(mAnmModel.data);
    mAnmModel.Render(0);
    return 1;
}

void daPgDfdr_c::OnPendingDestroy() {}

s32 daPgDfdr_c::CleanupResources() {
    int i;
    gPenguinModelFile.Release();
    for (i = 0; i < PG_DFDR_NUM_ANIMATION_FILES; i++) {
        sPgDfdrAnimationFiles[i]->Release();
    }
    gPgDfdrPenguinWait1TextureSequenceFile.Release();
    if (mMeshCollider.IsEnabled()) {
        mMeshCollider.Disable();
    }
    gPenguinCollisionFile.Release();
    return 1;
}

void daPgDfdr_c::SetState(int idx) {
    mStateTable = &sPgDfdrStates[idx];
    CallStateInit();
}

void daPgDfdr_c::CallStateInit() {
    DfdrStateFunc *fn = &mStateTable->init;
    (this->**fn)();
}

void daPgDfdr_c::CallStateBehavior() {
    DfdrStateFunc *fn = &mStateTable->behavior;
    (this->**fn)();
}

int daPgDfdr_c::InitStateTurn() {
    mAnmModel.SetAnim((BCA_File *)gPgDfdrPenguinWait1AnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    mAnmModel.speed = FX32_ONE;
    mTimer = PG_DFDR_INIT_STATE_TURN_TIMER_FRAMES;
    mIsWalking = 0;
    return 1;
}

int daPgDfdr_c::StateTurn() {
    if (DecIfAbove0_Byte(&mTimer) == 0) {
        unsigned char step = mStepIndex;
        short endHeading = sPgDfdrPatrolSteps[step].endHeading;
        if (ApproachLinear(mAngle.y, endHeading, PG_DFDR_TURN_STEP) != 0) {
            SetState(kStateWalk);
        }
    }
    return 1;
}

void daPgDfdr_c::InitStateWalk() {
    mDistanceLeft = sPgDfdrPatrolSteps[mStepIndex].distance;
    mHorzSpeed = sPgDfdrPatrolSteps[mStepIndex].speed;
    mPrevAngle.y = sPgDfdrPatrolSteps[mStepIndex].startHeading;
    if (sPgDfdrPatrolSteps[mStepIndex].startHeading !=
        sPgDfdrPatrolSteps[mStepIndex].endHeading) {
        mAnmModel.SetAnim((BCA_File *)gPenguinBackAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
        mAnmModel.speed = FX32_ONE;
    } else {
        mAnmModel.SetAnim((BCA_File *)gPenguinWalk2AnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
        mAnmModel.speed = FX_MUL(sPgDfdrPatrolSteps[mStepIndex].speed, FX32_CONST(5));
    }
    mIsWalking = 1;
}

int daPgDfdr_c::StateWalk() {
    int distLeft = mDistanceLeft;
    if (distLeft == 0) {
        mStepIndex++;
        if (mStepIndex >= kStepCount)
            mStepIndex = 0;
        SetState(kStateTurn);
        return 1;
    }
    {
        int speed = mHorzSpeed;
        if (distLeft < speed) {
            mHorzSpeed = distLeft;
            mDistanceLeft = 0;
        } else {
            mDistanceLeft -= speed;
        }
    }
    UpdatePos(&mdCcAc_c);
    {
        unsigned short frame = (unsigned short)(mAnmModel.currFrame >> 12);
        if (mAnmModel.file == (BCA_File *)gPenguinWalk2AnimationFile.filePtr) {
            if (frame == PG_DFDR_WALK2_STEP_FRAME_A || frame == PG_DFDR_WALK2_STEP_FRAME_B) {
                PlayBank3SoundAt(NCS_SE_SCT_SPN_WALK, &mCamSpacePos);
            }
        } else if (mAnmModel.file == (BCA_File *)gPenguinBackAnimationFile.filePtr) {
            if (frame == PG_DFDR_BACK_STEP_FRAME_A || frame == PG_DFDR_BACK_STEP_FRAME_B) {
                PlayBank3SoundAt(NCS_SE_SCT_SPN_WALK, &mCamSpacePos);
            }
        }
    }
    return 1;
}

void daPgDfdr_c::UpdateModelMatrix() {
    Matrix4x3_FromRotationY(&mAnmModel.mat4x3, mAngle.y);
    mAnmModel.mat4x3.t.x = mPos.x >> 3;
    mAnmModel.mat4x3.t.y = mPos.y >> 3;
    mAnmModel.mat4x3.t.z = mPos.z >> 3;
    mClsnMat = mAnmModel.mat4x3;
    mClsnMat.t.x = mPos.x;
    mClsnMat.t.y = mPos.y;
    mClsnMat.t.z = mPos.z;
    mMeshCollider.Transform(mClsnMat, mAngle.y);
}

ModelFile gPenguinModelFile(ASSET_PENGUIN_BMD);
AnimFile gPgDfdrPenguinWait1AnimationFile(ASSET_PENGUIN_WAIT1_BCA);
AnimFile gPenguinWalk2AnimationFile(ASSET_PENGUIN_WALK2_BCA);
AnimFile gPenguinBackAnimationFile(ASSET_PENGUIN_BACK_BCA);
TexSeqFile gPgDfdrPenguinWait1TextureSequenceFile(ASSET_PENGUIN_WAIT1_BTP);
ClsnFile gPenguinCollisionFile(ASSET_PENGUIN_KCL);
DfdrStateTable sPgDfdrStates[2] = {
    (DfdrStateFunc)&daPgDfdr_c::InitStateTurn, (DfdrStateFunc)&daPgDfdr_c::StateTurn,
    (DfdrStateFunc)&daPgDfdr_c::InitStateWalk, (DfdrStateFunc)&daPgDfdr_c::StateWalk};
