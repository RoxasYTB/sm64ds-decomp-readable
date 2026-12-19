#pragma defer_codegen off

#include "game/actor/path_platform.h"
#include "base_types.h"
#include "engine/path/path_cursor_decls.h"
#include "game/game_decls.h"
#include "game/game_common.h"
#include "engine/math/approach_helpers.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_coprocessor.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/math/calc.h"
#include "engine/file/shared_file_ref.h"
#include "audio/sound_ids.h"

#define PATHLIFT_MODE_MASK 3
#define PATHLIFT_MODE_1    1
#define PATHLIFT_MODE_2    2

#define PATH_LIFT_STATE_WAIT  0
#define PATH_LIFT_STATE_PATH  1
#define PATH_LIFT_STATE_FALL  2
#define PATH_LIFT_NUM_STATES  3
#define PATH_LIFT_NUM_MODELS  3
#define PATH_LIFT_ACTOR_ID_PATH_LIFT 0x1f
#define PATH_LIFT_ACTOR_ID_RC_CARPET 0x82
#define PATH_LIFT_WAIT_TRIGGER_FRAMES       24
#define PATH_LIFT_RESET_FRAMES              300
#define PATH_LIFT_TURN_FRAMES               20
#define PATH_LIFT_FALL_FRAMES               250
#define PATH_LIFT_FALL_DELAY_FRAMES         60
#define PATH_LIFT_TILTED_FALL_DELAY_FRAMES  30
#define PATH_LIFT_BOUNCE_FRAMES             24

typedef void (dPathLiftActor_c::*PathLiftStateFn)();

struct PathLiftState {
    PathLiftStateFn init;
    PathLiftStateFn behavior;
    const char *name;
};

struct BMD_File;

extern ModelFile gKokutenModelFile;

extern "C" {
}
void PlayBank3SoundAtPosition(unsigned int id, const Vector3 *camSpacePos);
void OnPathLiftStoodOn(dBgW *collider, dActor_c *lift, dActor_c *rider);

extern PathLiftState sPathLiftStates[];

static inline int IsActorID(const dActor_c *actor, int id) {
    return actor->actorID == id;
}

void dPathLiftActor_c_EmitDeletingDestructor(dPathLiftActor_c *p)
{
    delete p;
}

void dPathLiftActor_c_EmitDestructor(dPathLiftActor_c *p)
{
    p->~dPathLiftActor_c();
}

void dPathLiftActor_c::StateWait()
{
}

void dPathLiftActor_c::StateWaitInit()
{
    mTriggerDelay = PATH_LIFT_WAIT_TRIGGER_FRAMES;
    mWaitTimer = PATH_LIFT_RESET_FRAMES;
}

void dPathLiftActor_c::StateFall()
{
    s16 raw;
    s16 v;

    if (Param08ModeIs2() != 0) {
        if (mAfterClsnRan == 0) {
            if (DecIfAbove0_Short(&mWaitTimer) == 0) {
                ResetPath();
                return;
            }
        } else {
            mWaitTimer = PATH_LIFT_RESET_FRAMES;
        }
    }
    if (DecIfAbove0_Byte(&mFallDelay) != 0)
        return;
    if (DecIfAbove0_Byte(&mFallBounceTimer) != 0) {
        raw = mFallAngle;
        v = FX_SinIdx((u16)raw >> 4);
        mPos.y = mFallStartY + (s32)(u32)((((long long)v << 15) + FX32_CONST(0.5)) >> 12);
        mFallAngle += DEG(67.5);
        return;
    }
    UpdatePos(0);
    if (HasNonzeroAngleZ() != 0)
        ApproachLinear(mAngle.x, DEG(67.5), DEG(1.40625));
    if (DecIfAbove0_Byte(&mTriggerDelay) != 0)
        return;
    if (IsUnk42cSet() != 0) {
        ResetPath();
        return;
    }
    MarkForDestruction();
}

void dPathLiftActor_c::StateFallInit() {
    if (IsActorID(this, PATH_LIFT_ACTOR_ID_RC_CARPET)) {
        mVertAccel = -FX32_CONST(1.0);
        mTerminalVelocity = -FX32_CONST(30);
    } else {
        mVertAccel = -FX32_CONST(2);
        mTerminalVelocity = -FX32_CONST(60);
    }
    mTriggerDelay = PATH_LIFT_FALL_FRAMES;
    mPrevAngle.x = mAngle.x;
    mPrevAngle.y = mAngle.y;
    mPrevAngle.z = mAngle.z;
    mSpeed.y = 0;
    if (HasNonzeroAngleZ() == 0) {
        mFallDelay = PATH_LIFT_FALL_DELAY_FRAMES;
        mFallBounceTimer = 0;
    } else {
        mFallDelay = PATH_LIFT_TILTED_FALL_DELAY_FRAMES;
        mFallBounceTimer = PATH_LIFT_BOUNCE_FRAMES;
        mFallAngle = 0;
        mFallStartY = mPos.y;
    }
    if (IsActorID(this, PATH_LIFT_ACTOR_ID_RC_CARPET))
        mHorzSpeed = Vec3_HorzDist(&mPos, &mPrevPos);
}

void dPathLiftActor_c::StatePath()
{
    Vector3 destNode, srcNode, fromDest, segment, stepA, stepB;
    int arrived;
    int pitchDiff;
    int yawDiff;
    int horzDist;
    int segFrames;
    int segLen;
    int srcIdx;
    short targetYaw;
    short targetPitch;
    short pitchStep;
    int destDist;

    if (Param08ModeIs2() != 0) {
        if (mAfterClsnRan == 0) {
            if (DecIfAbove0_Short(&mWaitTimer) == 0) {
                ResetPath();
                return;
            }
        } else {
            mWaitTimer = PATH_LIFT_RESET_FRAMES;
        }
    }

    srcIdx = mCurrPathNode - mPathDirection;
    arrived = 0;
    if (mPath.Loops()) {
        if (mPathDirection > 0) {
            if (srcIdx < 0) srcIdx = mPath.NumNodes() - 1;
        } else {
            if (srcIdx >= (int)mPath.NumNodes()) srcIdx = 0;
        }
        mPath.GetNode(srcNode, srcIdx);
    } else {
        if (srcIdx < 0 || srcIdx >= (int)mPath.NumNodes()) {
            srcNode.x = mPos.x;
            srcNode.y = mPos.y;
            srcNode.z = mPos.z;
        } else {
            mPath.GetNode(srcNode, srcIdx);
        }
    }
    mPath.GetNode(destNode, mCurrPathNode);

    Vec3_Sub(&fromDest, &mPos, &destNode);
    destDist = VEC_Mag(&fromDest);
    Vec3_Sub(&segment, &srcNode, &destNode);
    segLen = VEC_Mag(&segment);
    segFrames = FX_Div(segLen, mHorzSpeed) / 0x1000;

    horzDist = Vec3_HorzDist(&srcNode, &destNode);
    if (horzDist != 0) {
        if (mPathDirection > 0) {
            targetYaw = Vec3_HorzAngle(&srcNode, &destNode);
            targetPitch = Vec3_VertAngle(&srcNode, &destNode);
        } else {
            targetYaw = Vec3_HorzAngle(&destNode, &srcNode);
            targetPitch = Vec3_VertAngle(&destNode, &srcNode);
        }
    } else {
        targetYaw = mAngle.y;
        targetPitch = mAngle.x;
    }

    yawDiff = AngleDiff(mPrevPathAngle.y, targetYaw);
    pitchDiff = AngleDiff(mPrevPathAngle.x, targetPitch);
    pitchStep = (pitchDiff / segFrames);
    ApproachLinear(mAngle.y, targetYaw, (short)(yawDiff / segFrames));
    if (HasNonzeroAngleZ() != 0) {
        ApproachLinear(mAngle.x, targetPitch, pitchStep);
    }

    if (destDist == 0 || destDist <= mHorzSpeed) {
        Vec3_MulScalar(&stepA, &fromDest, FX_Div(mHorzSpeed, destDist));
        VEC_Subtract(&mPos, &stepA, &mPos);
        arrived = 1;
    } else {
        Vec3_MulScalar(&stepB, &fromDest, FX_Div(mHorzSpeed, destDist));
        VEC_Subtract(&mPos, &stepB, &mPos);
    }

    if (arrived == 0) return;

    mCurrPathNode += mPathDirection;
    if (mCurrPathNode < 0) {
        if (mPath.Loops()) {
            mCurrPathNode = mPath.NumNodes() - 1;
        } else {
            mTriggerDelay = PATH_LIFT_TURN_FRAMES;
            mPathDirection = 1;
            mCurrPathNode += mPathDirection * 2;
        }
    }
    if (mCurrPathNode >= (int)mPath.NumNodes()) {
        if (mPath.Loops()) {
            mCurrPathNode = 0;
        } else if (Param10ModeIs1() != 0) {
            SetState(PATH_LIFT_STATE_FALL);
        } else {
            mTriggerDelay = PATH_LIFT_TURN_FRAMES;
            mPathDirection = -1;
            mCurrPathNode += mPathDirection * 2;
        }
    }

    mPrevPathAngle.x = mAngle.x;
    mPrevPathAngle.y = mAngle.y;
    mPrevPathAngle.z = mAngle.z;
}

void dPathLiftActor_c::StatePathInit()
{
    mWaitTimer = PATH_LIFT_RESET_FRAMES;
}

void dPathLiftActor_c::SetState(int state) {
    mState = state;
    int next = mState;
    (this->*sPathLiftStates[next].init)();
}

void dPathLiftActor_c::BaseBehavior()
{
    PathLiftState &state = sPathLiftStates[mState];
    (this->*state.behavior)();
    mAfterClsnRan = 0;
}

void dPathLiftActor_c::BaseInitResources()
{
    for (int i = 0; i < PATH_LIFT_NUM_MODELS; i++)
        mModels[i].SetFile((BMD_File *)gKokutenModelFile.filePtr, 1, -1);

    mPath.FromID(param1 & 0xff);
    if (Param08ModeIs1Or2()) SetState(PATH_LIFT_STATE_WAIT);
    else SetState(PATH_LIFT_STATE_PATH);

    mPrevPathAngle.x = mAngle.x;
    mPrevPathAngle.y = mAngle.y;
    mPrevPathAngle.z = mAngle.z;
    mInitialPos.x = mPos.x;
    mInitialPos.y = mPos.y;
    mInitialPos.z = mPos.z;
    mInitialAngle.x = mAngle.x;
    mInitialAngle.y = mAngle.y;
    mInitialAngle.z = mAngle.z;
    mMeshCollider.SetStoodOnCallback(&OnPathLiftStoodOn);
}

void dPathLiftActor_c::ResetPath()
{
    mPos.x = mInitialPos.x;
    mPos.y = mInitialPos.y;
    mPos.z = mInitialPos.z;
    mAngle.x = mInitialAngle.x;
    mAngle.y = mInitialAngle.y;
    mAngle.z = mInitialAngle.z;
    mPrevAngle.x = mInitialAngle.x;
    mPrevAngle.y = mInitialAngle.y;
    mPrevAngle.z = mInitialAngle.z;
    mCurrPathNode = 0;
    mHorzSpeed = mPathSpeed;
    if (Param08ModeIs1Or2()) SetState(PATH_LIFT_STATE_WAIT);
    else SetState(PATH_LIFT_STATE_PATH);
}

void dPathLiftActor_c::RenderPathModels()
{
    if (Param12ModeIs1() == 0) return;
    if (mState == PATH_LIFT_STATE_FALL) return;
    for (int i = 0; i < PATH_LIFT_NUM_MODELS; i++) {
        VecFx32 local = sPathModelScale;
        mModels[i].Render(&local);
    }
}

void dPathLiftActor_c::UpdatePathModels()
{
    int idx;
    int found;
    int i;
    int modelNode;
    Vector3 node;
    int one;

    if (Param12ModeIs1() == 0)
        return;

    found = 0;
    idx = mCurrPathNode;
    i = found;
    one = 1;

    for (; i < PATH_LIFT_NUM_MODELS; i++) {
        node.x = 0;
        node.y = 0;
        node.z = 0;

        if (i == 0) {
            if (idx < (int)mPath.NumNodes() && idx >= 0) {
                Vector3 diff;
                mPath.GetNode(node, idx);
                Vec3_Sub(&diff, &node, &mPos);
                if (VEC_Mag(&diff) < FX32_CONST(200)) {
                    if (found == 0) {
                        found = one;
                        idx += 1;
                    }
                }
            }
        }

        modelNode = i * mPathDirection + idx;
        if (mPath.Loops()) {
            if (modelNode >= (int)mPath.NumNodes()) {
                modelNode -= mPath.NumNodes();
            }
            if (modelNode < 0) {
                modelNode += mPath.NumNodes();
            }
        } else if (modelNode >= (int)mPath.NumNodes()) {
            continue;
        }
        if (modelNode < (int)mPath.NumNodes() && modelNode >= 0) {
            mPath.GetNode(node, modelNode);
            mModels[i].mat4x3.t.x = node.x >> 3;
            mModels[i].mat4x3.t.y = node.y >> 3;
            mModels[i].mat4x3.t.z = node.z >> 3;
        }
    }
}

int dPathLiftActor_c::HasNonzeroAngleZ() const {
    return mAngle.z != 0;
}

int dPathLiftActor_c::Param10ModeIs1() const {
    return (unsigned char)((param1 >> 0xa) & PATHLIFT_MODE_MASK) == 1;
}

int dPathLiftActor_c::Param12ModeIs1() const {
    return (unsigned char)((param1 >> 0xc) & PATHLIFT_MODE_MASK) == 1;
}

int dPathLiftActor_c::Param08ModeIs2() const {
    return (unsigned char)((param1 >> 8) & PATHLIFT_MODE_MASK) == PATHLIFT_MODE_2;
}

int dPathLiftActor_c::Param08ModeIs1Or2() const
{
    unsigned char v = (param1 >> 8) & PATHLIFT_MODE_MASK;
    int r = 1;
    if (v == 1) return r;
    if (v != PATHLIFT_MODE_2) r = 0;
    return r;
}

int dPathLiftActor_c::IsUnk42cSet() const {
    u8 respawn = mRespawnAfterFall;
    return respawn != 0;
}

void dPathLiftActor_c::AfterClsn(int)
{
    if (Param08ModeIs1Or2() != 0 &&
        mState == PATH_LIFT_STATE_WAIT &&
        DecIfAbove0_Byte(&mTriggerDelay) == 0) {
        if (IsActorID(this, PATH_LIFT_ACTOR_ID_PATH_LIFT))
            PlayBank3SoundAtPosition(NCS_SE_SCT_PATHLIFT_START, &mCamSpacePos);
        SetState(PATH_LIFT_STATE_PATH);
    }
    mAfterClsnRan = 1;
}

void OnPathLiftStoodOn(dBgW *collider, dActor_c *lift, dActor_c *rider) {
    static_cast<dPathLiftActor_c *>(lift)->AfterClsn((int)rider);
}

VecFx32 sPathModelScale = {0x2000, 0x2000, 0x2000};

static char s_waitName[8] = "WAIT";
static char s_pathName[8] = "PATH";
static char s_fallName[8] = "FALL";

PathLiftState sPathLiftStates[PATH_LIFT_NUM_STATES] = {
    { &dPathLiftActor_c::StateWaitInit, &dPathLiftActor_c::StateWait, s_waitName },
    { &dPathLiftActor_c::StatePathInit, &dPathLiftActor_c::StatePath, s_pathName },
    { &dPathLiftActor_c::StateFallInit, &dPathLiftActor_c::StateFall, s_fallName },
};
