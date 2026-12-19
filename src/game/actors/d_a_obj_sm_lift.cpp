//cpp
/* Production translation unit for ov018/daObjSm_Lift_c.
 * 11 function(s). Cool, Cool Mountain's ski lift
 * (SM_LIFT): it follows a path and turns when a mega mushroom hits it.
 *
 * NAME: _ZTS14daObjSm_Lift_c is "14daObjSm_Lift_c"; _ZTI
 * reads [__si_class_type_info, that string, _ZTI10dBgActor_c].
 * The tree previously called the class SkiLift (coined; vtable address only).
 *
 * The out-of-line destructor is the key function, so this TU emits _ZTV/_ZTI/
 * _ZTS. Under `#pragma defer_codegen off` it comes out D1, D0
 * then a D2 the cartridge has no home for (manifest: deadstrip);
 * the same pragma lays .text down in source order, so this file is ROM-ascending.
 *
 * Notes:
 * - InitResources keeps the param1 mask as an offset read, and the yaw
 *   adjust and node-index add as writes through a pointer to the member.
 *   Plain member arithmetic changed the function size.
 * - AngleDiff, Vec3_Sub, Vec3_MulScalar and ApproachAsymptoticMinStep are arm9 C helpers no header declares yet.
 * The file ends with the mesh-collider hook HandlePlayerContact, the
 * veneer StoodOnCallback that InitResources installs, and the registry
 * factory daObjSm_Lift_c_classInit.
 */

/* Runtime asset handles resolved through the overlay 0 file table. */
enum daObjSm_Lift_c_AssetId { ASSET_SM_LIFT_BMD = 0x06b3, ASSET_SM_LIFT_KCL = 0x06b4 };

#include "daObjSm_Lift_c.h"
#include "daPly_c.h"
#include "SharedFilePtr.h"
#include "PathPtr.h"
#include "nitro/fx/fx.h"
#include "math/Approach.h"
#include "math/CalcLib.h"
#include "math/MtxStack.h"
#include "Sound.h"
#include "nitro/fx/fx_cp.h"
#include "nitro/fx/fx_trig.h"
#include "sound_data.h"

/* Timer lengths and thresholds, named after the function and the timer member they belong to. */
#define OBJ_SM_LIFT_BEHAVIOR_PAUSE_TIMER_FRAMES 60
#define OBJ_SM_LIFT_INIT_RESOURCES_PAUSE_TIMER_FRAMES 60

/* Fields of the spawn parameters (param1 etc.), named after the member each one fills. */
#define OBJ_SM_LIFT_PATH_ID_PARAM_MASK 0xff

/* Positions are shifted right by this to build a model or shadow matrix translation. */
#define OBJ_SM_LIFT_POS_SHIFT 3
#define OBJ_SM_LIFT_MEGA_KILL_ANGLE DEG(45) /* UpdateKillByMegaChar's angle */
#define OBJ_SM_LIFT_TILT_STEP 0xc0 /* per-frame step of the lift's tilt toward its target (about 1.1 degrees) */
#define OBJ_SM_LIFT_NO_PATH 0xff /* path id meaning "no path": the lift does not load */

/* Actor IDs, named after the ROM debug name of their profile. */
enum daObjSm_Lift_c_ActorId {
    ACTOR_PLAYER = 191,
};

/* CLPS block the lift hands to its collider; the stage-map TU owns it. */
extern CLPS_Block sObjSmLiftClps;

extern "C" {
int AngleDiff(int, int);
int ApproachAsymptoticMinStep(void *p, int a, int b, int c, int d);
}

extern ModelFile gSmLiftModelFile;
extern ClsnFile gSmLiftCollisionFile;

/* Emission order is ROM order. The destructor pair must stay first. */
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

/* Remembers the player while the player touches the lift (actor ID 0xbf);
   Behavior clears mTouchingPlayer again at the end of every frame. The
   comparison is materialised into an int before the test, as the ROM does. */
void daObjSm_Lift_c::HandlePlayerContact(dActor_c *other) {
    int isPlayer = other->actorID == ACTOR_PLAYER;
    if (isPlayer)
        mTouchingPlayer = other;
}

/* dBgW callback veneer, armed by dBgW::SetStoodOnCallback in InitResources. Drops the
   collider and forwards the touching actor to HandlePlayerContact. */
void daObjSm_Lift_c::StoodOnCallback(dBgW *collider, dActor_c *self, dActor_c *other) {
    static_cast<daObjSm_Lift_c *>(self)->HandlePlayerContact(other);
}

/* Reconstructed source-style name: SM64DS proves daObjSm_Lift_c through RTTI,
 * allocation size, vtable identity, and the SM_LIFT registry profile; later
 * EAD lineage supplies classInit. Exact original spelling is not preserved.
 * Historical alias: SkiLift_Spawn.
 *
 * `new daObjSm_Lift_c` is the whole sequence the loose factory spelled by
 * hand: fBase_c::operator new(0x354), dBgActor_c's base constructor and the
 * vptr store (the class adds no member with a constructor). */
daObjSm_Lift_c *daObjSm_Lift_c_classInit(void) {
    return new daObjSm_Lift_c;
}

/* The ski lift's shared file handles: the model, then the collision map. Their
 * constructors and the destructor registrations make mwcc emit this TU's
 * __sinit. */
ModelFile gSmLiftModelFile(ASSET_SM_LIFT_BMD);
ClsnFile gSmLiftCollisionFile(ASSET_SM_LIFT_KCL);
