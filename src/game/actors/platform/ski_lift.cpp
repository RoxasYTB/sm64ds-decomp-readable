enum daObjSm_Lift_c_AssetId { ASSET_SM_LIFT_BMD = 0x06b3, ASSET_SM_LIFT_KCL = 0x06b4 };

#include "game/actors/platform/ski_lift.h"
#include "game/player/player_actor.h"
#include "engine/file/shared_file_ref.h"
#include "engine/path/path_cursor.h"
#include "nitro/fx/fx_types.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "audio/sound_player.h"
#include "nitro/fx/fx_coprocessor.h"
#include "nitro/fx/fx_trigonometry.h"
#include "audio/sound_ids.h"

#define OBJ_SM_LIFT_BEHAVIOR_PAUSE_TIMER_FRAMES 60
#define OBJ_SM_LIFT_INIT_RESOURCES_PAUSE_TIMER_FRAMES 60

#define OBJ_SM_LIFT_PATH_ID_PARAM_MASK 0xff

#define OBJ_SM_LIFT_POS_SHIFT 3
#define OBJ_SM_LIFT_MEGA_KILL_ANGLE DEG(45)
#define OBJ_SM_LIFT_TILT_STEP 0xc0
#define OBJ_SM_LIFT_NO_PATH 0xff

enum daObjSm_Lift_c_ActorId {
    ACTOR_PLAYER = 191,
};

extern CLPS_Block sObjSmLiftClps;

extern "C" {
int AngleDiff(int, int);
}

extern ModelFile gSmLiftModelFile;
extern ClsnFile gSmLiftCollisionFile;

#pragma defer_codegen off

daObjSm_Lift_c::~daObjSm_Lift_c() {}

void daObjSm_Lift_c::OnHitByMegaChar(daPly_c &player) {
    player.IncMegaKillCount();
    KillByMegaChar(player);
    mAngle.y = mPrevAngle.y + DEG(90);
}

void daObjSm_Lift_c::UpdateModelTransform() {
    Vector3 t;
    Vec3_Asr(&t, &mPos, OBJ_SM_LIFT_POS_SHIFT);
    Matrix4x3_FromTranslation(&gScratchMtx, t.x, t.y, t.z);
    Matrix4x3_ApplyInPlaceToRotationY(&gScratchMtx, mAngle.y);
    Matrix4x3_ApplyInPlaceToRotationX(&gScratchMtx, mAngle.x);
    Matrix4x3_ApplyInPlaceToRotationY(&gScratchMtx, DEG(90));
    mModel.mat4x3 = gScratchMtx;
}

s32 daObjSm_Lift_c::CleanupResources() {
    if (mMeshCollider.IsEnabled()) {
        mMeshCollider.Disable();
    }
    gSmLiftModelFile.Release();
    gSmLiftCollisionFile.Release();
    return 1;
}

s32 daObjSm_Lift_c::Render() {
    mModel.Render(0);
    return 1;
}

int daObjSm_Lift_c::Behavior() {
    Vector3 nodeA, nodeB, diff, scaled;
    s16 target;
    dActor_c *other;

    if (UpdateKillByMegaChar(OBJ_SM_LIFT_MEGA_KILL_ANGLE, 0, 0, 0) != 0)
        return 1;

    if (DecIfAbove0_Byte(&mPauseTimer) == 0)
        mMoving = 1;

    other = mTouchingPlayer;
    if (other != 0) {
        Vector3 *otherPos = &other->mPos;
        int dist = Vec3_HorzDist(&mPos, otherPos);
        target =
            (s16)(FX_MUL(dist,
                         FX_CosIdx((u16)(s16)AngleDiff(Vec3_HorzAngle(&mPos, otherPos), mAngle.y) >> 4)) /
                  256);
    } else {
        if (mNodeStep > 0 && mNodeIndex == 1) {
            if (Vec3_HorzDist(&mPos, &mBasePos) < FX32_CONST(16)) {
                mMoving = 0;
                mPauseTimer = OBJ_SM_LIFT_BEHAVIOR_PAUSE_TIMER_FRAMES;
            }
        }
        target = 0;
    }
    ApproachLinear(mAngle.x, target, OBJ_SM_LIFT_TILT_STEP);

    if (mMoving != 0) {
        int idx2;
        int reached;

        mSoundID = Sound::PlayLong(mSoundID, NCS_SEQARC_SCENE, NCS_SE_SCL_LIFTROLLER, mCamSpacePos, 0);

        PathPtr path;
        path.FromID(mPathId);

        {
            int step = mNodeStep;
            int curIdx = mNodeIndex;
            idx2 = curIdx - step;
            reached = 0;
            if (step > 0) {
                if (idx2 < 0)
                    idx2 = mNodeCount - 1;
            } else {
                if (idx2 >= mNodeCount)
                    idx2 = 0;
            }
            path.GetNode(nodeA, curIdx);
        }
        path.GetNode(nodeB, idx2);

        ApproachAsymptoticMinStep(&mHorzSpeed, FX32_CONST(10), FX32_CONST(0.125), FX32_CONST(2), FX32_CONST(0.125));

        Vec3_Sub(&diff, &mPos, &nodeA);
        {
            int len = VEC_Mag(&diff);
            if (len == 0 || len <= mHorzSpeed) {
                mPos.x = nodeA.x;
                reached = 1;
                mPos.y = nodeA.y;
                mPos.z = nodeA.z;
            } else {
                int scale = FX_Div(mHorzSpeed, len);
                Vec3_MulScalar(&scaled, &diff, scale);
                VEC_Subtract(&mPos, &scaled, &mPos);
            }
        }

        if (reached) {
            mNodeIndex += mNodeStep;
            if (mNodeIndex < 0) {
                if (path.Loops() != 0) {
                    mNodeIndex = mNodeCount - 1;
                } else {
                    mPauseTimer = OBJ_SM_LIFT_BEHAVIOR_PAUSE_TIMER_FRAMES;
                    mMoving = 0;
                    mNodeStep = 1;
                    mNodeIndex += mNodeStep * 2;
                }
            }
            if (mNodeIndex >= mNodeCount) {
                if (path.Loops() != 0) {
                    mNodeIndex = 0;
                } else {
                    mPauseTimer = OBJ_SM_LIFT_BEHAVIOR_PAUSE_TIMER_FRAMES;
                    mMoving = 0;
                    mNodeStep = -1;
                    mNodeIndex += mNodeStep * 2;
                }
            }
        }
    } else {
        mHorzSpeed = 0;
    }

    UpdateModelTransform();

    if (IsClsnInRange(0, 0) != 0) {
        UpdateClsnPosAndRot();
    }
    mTouchingPlayer = 0;
    return 1;
}

s32 daObjSm_Lift_c::InitResources() {
    mPathId = param1 & OBJ_SM_LIFT_PATH_ID_PARAM_MASK;
    if (mPathId == OBJ_SM_LIFT_NO_PATH)
        return 0;
    BMD_File *f = dExtSimpleModel_c::LoadFile(gSmLiftModelFile);
    mModel.SetFile(f, 1, -1);
    UpdateModelTransform();
    UpdateClsnPosAndRot();
    KCL_File *kf = dBgW_Kc::LoadFile(gSmLiftCollisionFile);
    mMeshCollider.SetFile(kf, mClsnMat, FX32_CONST(1.0), mAngle.y, *(CLPS_Block *)&sObjSmLiftClps);
    mMeshCollider.SetBeforeClsnCallback(&dBgW::UpdatePosWithTransform);
    mMeshCollider.SetStoodOnCallback(&StoodOnCallback);
    mPauseTimer = OBJ_SM_LIFT_INIT_RESOURCES_PAUSE_TIMER_FRAMES;
    mBasePos.x = mPos.x;
    mBasePos.y = mPos.y;
    mBasePos.z = mPos.z;
    mAngle.y -= DEG(90);
    PathPtr p;
    p.FromID(mPathId);
    mNodeCount = p.NumNodes();
    mNodeStep = 1;
    mNodeIndex += mNodeStep;
    mTouchingPlayer = 0;
    return 1;
}

void daObjSm_Lift_c::HandlePlayerContact(dActor_c *other) {
    int isPlayer = other->actorID == ACTOR_PLAYER;
    if (isPlayer)
        mTouchingPlayer = other;
}

void daObjSm_Lift_c::StoodOnCallback(dBgW *collider, dActor_c *self, dActor_c *other) {
    static_cast<daObjSm_Lift_c *>(self)->HandlePlayerContact(other);
}

daObjSm_Lift_c *daObjSm_Lift_c_classInit(void) {
    return new daObjSm_Lift_c;
}

ModelFile gSmLiftModelFile(ASSET_SM_LIFT_BMD);
ClsnFile gSmLiftCollisionFile(ASSET_SM_LIFT_KCL);
