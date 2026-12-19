enum daObjFl_Amilift_c_AssetId { ASSET_FL_AMILIFT_BMD = 0x05ef, ASSET_FL_AMILIFT_KCL = 0x05f0 };

#include "engine/collision/surface_params.h"
#include "game/actors/platform/metal_net_lift.h"
#include "game/game_common.h"
#include "engine/file/shared_file_ref.h"
#include "engine/math/approach_helpers.h"
#include "msl/msl_core.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/math/calc.h"

#define OBJ_FL_AMILIFT_CLSN_SCALE 0x199
#define OBJ_FL_AMILIFT_PATH_ID_PARAM_MASK 15
#define OBJ_FL_AMILIFT_TURN_BACK_NODES 2
#define OBJ_FL_AMILIFT_START_DELAY_FRAMES 20
#define OBJ_FL_AMILIFT_SINK_DEPTH FX32_CONST(40)
#define OBJ_FL_AMILIFT_BOB_PHASE_STEP DEG(14.0625)
#define OBJ_FL_AMILIFT_BOB_AMP 10

enum daObjFl_Amilift_c_ActorId {
    ACTOR_PLAYER = 191,
};

typedef void (daObjFl_Amilift_c::*LiftStateFn)();
struct LiftState {
    LiftStateFn pmf;
};

struct BMD_File;
struct KCL_File;

CLPS_Block sFlAmiliftClpsBlock = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x0002,
    {{CLPS_W0(17, 0, 12, CLPS_NO_VIEW, 0, CLPS_CAMERA_PASS_THROUGH), CLPS_NO_PATH}, {CLPS_W0(17, 0, 0, CLPS_NO_VIEW, 0, CLPS_CAMERA_PASS_THROUGH), CLPS_NO_PATH}, CLPS_UNUSED_ENTRY},
};

extern "C" {
}

extern LiftState sFlAmiliftStates[];
extern ModelFile gFlAmiliftModelFile;
extern ClsnFile gFlAmiliftCollisionFile;

#pragma defer_codegen off

daObjFl_Amilift_c::~daObjFl_Amilift_c() {}

void daObjFl_Amilift_c::FaceToward(Vector3 *a, Vector3 *b) {
    Vector3 v;
    Vec3_Sub(&v, a, b);
    mPrevAngle.y = cstd::atan2(v.x, v.z);
}

int daObjFl_Amilift_c::MoveAlongPath() {
    Vector3 a;
    Vector3 b;
    int r;
    UpdatePos(0);
    r = (Vec3_HorzDist(&mPos, &mTo) < FX32_CONST(105)) ? 0 : FX32_CONST(10);
    if (ApproachLinear(mHorzSpeed, r, FX32_CONST(0.5)) != 0 && r == 0) {
        mFrom.x = mTo.x;
        mFrom.y = mTo.y;
        mFrom.z = mTo.z;
        mPos.x = mFrom.x;
        mPos.y = mFrom.y;
        mPos.z = mFrom.z;
        r = 1;
        if (mState == daObjFl_Amilift_c::STATE_FORWARD) {
            ++mNodeIndex;
            if (mNodeIndex >= mNodeCount) {
                mNodeIndex = mNodeCount - OBJ_FL_AMILIFT_TURN_BACK_NODES;
                r = -1;
            }
        } else {
            --mNodeIndex;
            if (mNodeIndex < 0) {
                mNodeIndex = r;
                r = -1;
            }
        }
        mPathPtr.GetNode(mTo, mNodeIndex);
        a.x = mTo.x;
        a.y = mTo.y;
        a.z = mTo.z;
        b.x = mFrom.x;
        b.y = mFrom.y;
        b.z = mFrom.z;
        FaceToward(&a, &b);
        return r;
    }
    return 0;
}

void daObjFl_Amilift_c::StateBackward() {
    unsigned short v = mStateFrames;
    if (v < OBJ_FL_AMILIFT_START_DELAY_FRAMES)
        return;
    int r = MoveAlongPath();
    if (r != -1)
        return;
    unsigned char b = mAutoRun;
    if (b == 0) {
        mState = daObjFl_Amilift_c::STATE_WAIT;
    } else {
        mState = daObjFl_Amilift_c::STATE_FORWARD;
    }
}

int daObjFl_Amilift_c::StateForward() {
    unsigned char b = mAutoRun;
    if (b == 1) {
        unsigned short v = mStateFrames;
        if (v < OBJ_FL_AMILIFT_START_DELAY_FRAMES)
            return v;
    }
    int r = MoveAlongPath();
    if (r == -1) {
        r = daObjFl_Amilift_c::STATE_BACKWARD;
        mState = r;
    }
    return r;
}

void daObjFl_Amilift_c::StateWait() {
    if (mRiderOn != 0) {
        if (mAutoRun != 1) {
            if (mStateFrames <= OBJ_FL_AMILIFT_START_DELAY_FRAMES)
                return;
        }
        mState = daObjFl_Amilift_c::STATE_FORWARD;
        Vector3 v0, v1;
        v0.x = mTo.x;
        v0.y = mTo.y;
        v0.z = mTo.z;
        v1.x = mFrom.x;
        v1.y = mFrom.y;
        v1.z = mFrom.z;
        FaceToward(&v0, &v1);
        return;
    }
    mStateFrames = 0;
}

s32 daObjFl_Amilift_c::CleanupResources() {
    mMeshCollider.Disable();
    gFlAmiliftModelFile.Release();
    gFlAmiliftCollisionFile.Release();
    return 1;
}

s32 daObjFl_Amilift_c::Render() {
    mModel.Render(0);
    return 1;
}

s32 daObjFl_Amilift_c::Behavior() {
    int idx = mState;
    (this->*sFlAmiliftStates[idx].pmf)();
    mStateFrames++;
    if (idx != mState) {
        mStateFrames = 0;
    }
    int target = mRiderOn ? -OBJ_FL_AMILIFT_SINK_DEPTH : 0;
    if (ApproachLinear(mSinkOffset, target, FX32_CONST(5))) {
        mBobPhase += OBJ_FL_AMILIFT_BOB_PHASE_STEP;
        mBobOffset = FX_SinIdx((u16)mBobPhase >> 4) * OBJ_FL_AMILIFT_BOB_AMP;
    }
    int saved = mPos.y;
    mPos.y = mHome.y + mSinkOffset + mBobOffset;
    UpdateModelPosAndRotY();
    if (IsClsnInRange(0, 0))
        UpdateClsnPosAndRot();
    mPos.y = saved;
    mRiderOn = 0;
    return 1;
}

s32 daObjFl_Amilift_c::InitResources() {
    BMD_File *bmd;
    KCL_File *kcl;
    Vector3 nodeA;
    Vector3 nodeB;
    unsigned char b;

    bmd = dExtSimpleModel_c::LoadFile(gFlAmiliftModelFile);
    mModel.SetFile(bmd, 1, -1);

    b = (param1 >> 8) & 1;
    mAutoRun = b;
    b = mAutoRun;
    if (b == 0)
        mState = STATE_WAIT;
    else
        mState = STATE_FORWARD;

    UpdateModelPosAndRotY();
    UpdateClsnPosAndRot();

    kcl = dBgW_Kc::LoadFile(gFlAmiliftCollisionFile);
    mMeshCollider.SetFile(kcl, mClsnMat, OBJ_FL_AMILIFT_CLSN_SCALE, mAngle.y, sFlAmiliftClpsBlock);

    mMeshCollider.SetBeforeClsnCallback(&dBgW::UpdatePosWithTransform);
    mMeshCollider.SetStoodOnCallback((::StoodOnCallback)&StoodOnCallback);

    mPathPtr.FromID(param1 & OBJ_FL_AMILIFT_PATH_ID_PARAM_MASK);
    mNodeCount = mPathPtr.NumNodes();
    mNodeIndex = 1;

    mFrom.x = mPos.x;
    mFrom.y = mPos.y;
    mFrom.z = mPos.z;

    mPathPtr.GetNode(mTo, mNodeIndex);

    nodeA.x = mTo.x;
    nodeA.y = mTo.y;
    nodeA.z = mTo.z;
    nodeB.x = mFrom.x;
    nodeB.y = mFrom.y;
    nodeB.z = mFrom.z;

    FaceToward(&nodeA, &nodeB);

    mHome.x = mPos.x;
    mHome.y = mPos.y;
    mHome.z = mPos.z;

    return 1;
}

ModelFile gFlAmiliftModelFile(ASSET_FL_AMILIFT_BMD);
ClsnFile gFlAmiliftCollisionFile(ASSET_FL_AMILIFT_KCL);

LiftState sFlAmiliftStates[3] = {
    {&daObjFl_Amilift_c::StateWait},
    {(LiftStateFn)&daObjFl_Amilift_c::StateForward},
    {&daObjFl_Amilift_c::StateBackward},
};

void daObjFl_Amilift_c::OnStoodOn(dActor_c *other) {
    u8 isPlayer = other->actorID == ACTOR_PLAYER;
    if (isPlayer)
        mRiderOn = 1;
}

#pragma push
#pragma long_calls on
void daObjFl_Amilift_c::StoodOnCallback(dBgW *collider, daObjFl_Amilift_c *self, dActor_c *other) {
    self->OnStoodOn(other);
}
#pragma pop

daObjFl_Amilift_c *daObjFl_Amilift_c_classInit(void) {
    return new daObjFl_Amilift_c;
}
