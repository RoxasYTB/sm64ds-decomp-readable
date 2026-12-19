//cpp
/* daObjFl_Amilift_c: a platform that rides a path. ov064,
 * 14 functions. It walks between the nodes of a PathPtr, sinks a little while
 * the player stands on it and bobs on a sine table.
 *
 * ROM name from _ZTS17daObjFl_Amilift_c. Vtable _ZTV17daObjFl_Amilift_c
 * The run ends with the touch helper OnStoodOn, the
 * collision callback StoodOnCallback and the registry factory
 * daObjFl_Amilift_c_classInit.
 *
 * STATES: mState indexes a three-entry table of pointers-to-member at
 * sFlAmiliftStates, filled by ov064's __sinit from three member-pointer
 * constants (the ROM words are, in order, daObjFl_Amilift_c::StateWait,
 * daObjFl_Amilift_c::StateForward, daObjFl_Amilift_c::StateBackward):
 *
 *     0  StateWait      wait for the player, 20 frames, then walk forward
 *     1  StateForward   walk forward; at the last node switch to 2
 *     2  StateBackward  walk back after a 20-frame pause; at node 0 go
 *                       to 1 if auto-run, else back to 0
 *
 * #pragma defer_codegen off lays .text down in source order. One out-of-line
 * destructor emits D1 then D0.
 */

// Notes (each measured with mwccarm 2004/b56):
// - The collider callbacks registered in InitResources
//   (dBgW::UpdatePosWithTransform and StoodOnCallback) are passed as raw
//   addresses to dBgW::SetBeforeClsnCallback / dBgW::SetStoodOnCallback.
// - Behavior updates mStateFrames and mBobPhase through pointer locals and
//   re-reads mBobPhase as unsigned; plain member updates came out 8 bytes
//   short.

/* Runtime asset handles resolved through the overlay 0 file table. */
enum daObjFl_Amilift_c_AssetId { ASSET_FL_AMILIFT_BMD = 0x05ef, ASSET_FL_AMILIFT_KCL = 0x05f0 };

#include "CLPS.h"
#include "daObjFl_Amilift_c.h"
#include "common.h"
#include "SharedFilePtr.h"
#include "math/Approach.h"
#include "cstd.h"
#include "nitro/fx/fx_trig.h"
#include "math/CalcLib.h"

/* Scale handed to the mesh collider's SetFile: 0x199 / 4096, a little under 0.1. */
#define OBJ_FL_AMILIFT_CLSN_SCALE 0x199
#define OBJ_FL_AMILIFT_PATH_ID_PARAM_MASK 15 /* param1's low nibble is the path id */
#define OBJ_FL_AMILIFT_TURN_BACK_NODES 2 /* at the end it turns back to the second-to-last node: mNodeCount minus this */
#define OBJ_FL_AMILIFT_START_DELAY_FRAMES 20 /* frames mStateFrames must reach before the lift moves (and before a rider sets it off) */
#define OBJ_FL_AMILIFT_SINK_DEPTH FX32_CONST(40) /* how far it sinks under a rider */
#define OBJ_FL_AMILIFT_BOB_PHASE_STEP DEG(14.0625) /* mBobPhase advance per frame while it settles */
#define OBJ_FL_AMILIFT_BOB_AMP 10 /* bob amplitude, units per unit of the sine */

/* Actor IDs, named after the ROM debug name of their profile. */
enum daObjFl_Amilift_c_ActorId {
    ACTOR_PLAYER = 191,
};

/* Lets Behavior call the state table's entries as members of the lift. */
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
/* local extern: d_bg_w.cpp defines these and no header declares them. */
}

extern LiftState sFlAmiliftStates[];
extern ModelFile gFlAmiliftModelFile;
extern ClsnFile gFlAmiliftCollisionFile;

/* Emission order is ROM order. Do not reorder. */
#pragma defer_codegen off

daObjFl_Amilift_c::~daObjFl_Amilift_c() {}

/* Turn the lift to face from node b toward node a. */
void daObjFl_Amilift_c::FaceToward(Vector3 *a, Vector3 *b) {
    Vector3 v;
    Vec3_Sub(&v, a, b);
    mPrevAngle.y = cstd::atan2(v.x, v.z);
}

/* Advance along the path by one frame. Speeds up toward 0xa000 and slows to a
 * stop within 0x69000 of the next node; once stopped there it snaps onto the
 * node, steps mNodeIndex one way or the other (per mState) and turns toward
 * the following node. Returns -1 when it has just reached either end of the
 * path (the index is then pulled back inside the path), else 0 or 1. */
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

/* State 2, walking back: pause 20 frames, then walk. On reaching node 0 go to
 * the forward state if auto-run, else wait for the player. */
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

/* State 1, walking forward: an auto-run lift pauses 20 frames first. On
 * reaching the last node go to the backward state. */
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

/* State 0, waiting: while the player is on the lift, count frames (Behavior
 * does the counting); once more than 20 have counted, or at once if auto-run, turn toward
 * the next node and start walking forward. With nobody on it the counter
 * is held at 0. */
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

/* Run the state handler, count frames (restarting the count when the state
 * changed), then set the height: the spawn height plus the sink offset (eased
 * to -0x28000 while the player is on it) plus a sine bob, applied only for
 * the model and collider update and restored afterwards. */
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

/* The two file-scope resource handles, in retail initializer order: the
 * model file, then the collision file. */
ModelFile gFlAmiliftModelFile(ASSET_FL_AMILIFT_BMD);
ClsnFile gFlAmiliftCollisionFile(ASSET_FL_AMILIFT_KCL);

/* The three-entry state dispatch table: wait, forward, backward. mwcc cannot
 * link-time-initialize pointer-to-member records, so the initializer copies
 * the descriptor records in. */
LiftState sFlAmiliftStates[3] = {
    {&daObjFl_Amilift_c::StateWait},
    {(LiftStateFn)&daObjFl_Amilift_c::StateForward},
    {&daObjFl_Amilift_c::StateBackward},
};

/* The player (actor 0xbf) touched the lift: raise mRiderOn, which Behavior
 * reads to sink the lift and clears every frame. */
void daObjFl_Amilift_c::OnStoodOn(dActor_c *other) {
    u8 isPlayer = other->actorID == ACTOR_PLAYER;
    if (isPlayer)
        mRiderOn = 1;
}

/* The collision callback InitResources installs in mMeshCollider's slot. The
 * slot passes three arguments; the touch helper wants the last two.
 * long_calls keeps the pooled absolute tail call. */
#pragma push
#pragma long_calls on
void daObjFl_Amilift_c::StoodOnCallback(dBgW *collider, daObjFl_Amilift_c *self, dActor_c *other) {
    self->OnStoodOn(other);
}
#pragma pop

/* Reconstructed source-style name: SM64DS proves daObjFl_Amilift_c through
 * RTTI, allocation size, vtable identity, and the FL_AMILIFT registry profile;
 * later EAD lineage supplies classInit. Exact original spelling is not
 * preserved. Historical alias: MetalNetLift_Spawn.
 *
 * `new daObjFl_Amilift_c` is the whole sequence the loose factory spelled by
 * hand: fBase_c::operator new(0x368), dBgActor_c's base constructor, the vptr
 * store, then mPathPtr's constructor. */
daObjFl_Amilift_c *daObjFl_Amilift_c_classInit(void) {
    return new daObjFl_Amilift_c;
}
