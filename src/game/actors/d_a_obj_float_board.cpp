//cpp
/* The planks that float on water and tip when you stand on them --
 * ov002/daObjFloatBoard_c. Abstract base of Jolly Roger Bay's raft and the
 * two Wet-Dry World boards; the leaves supply InitResources (slot 0 is pure)
 * and inherit CleanupResources, Behavior and Render from here.
 *
 * The board floats at mWaterY, sinks 0x28000 further while someone is standing
 * on it (mRider), bobs on top of that from a sine table walked by mBobPhase,
 * and tilts toward the rider. mRiderTimeout is what lets go of the rider a
 * few frames after they step off (the mesh callback reloads 5 on touch).
 *
 * Member names (UpdateWaterY, UpdateModelMatrix, InitResourcesFrom,
 * OnStoodOn, StoodOnCallback) are coined from the bodies; nothing in the ROM
 * names them.
 *
 * Clip bounds use the out-of-line dBgW::SetClipRadius member.
 * What stays: Behavior bumps mBobPhase through ctr, then reads it back as
 *   *(unsigned short *)&mBobPhase -- the reload the ROM does after the
 *   store.
 * What stays: the rider position goes through one Vector3 * (member loads
 *   cost an instruction and DIFF).
 * What stays: abstract class -- no factory, no g_profile row (S14).
 */

#pragma defer_codegen off

#include "daObjFloatBoard_c.h"
#include "common.h"
#include "dBgCh_Gnd.h"
#include "SharedFilePtr.h"
#include "math/Approach.h"
#include "math/CalcLib.h"
#include "cstd.h"
#include "math/MtxStack.h"
#include "nitro/fx/fx_trig.h"
#include "Sublevel.h"

/* Scale handed to the mesh collider's SetFile: 0x199 / 4096, a little under 0.1. */
#define OBJ_FLOAT_BOARD_CLSN_SCALE 0x199
#define OBJ_FLOAT_BOARD_BOB_PHASE_STEP DEG(14.0625) /* mBobPhase advance per frame while it settles */
#define OBJ_FLOAT_BOARD_BOB_AMP 10 /* bob amplitude, units per unit of the sine */
#define OBJ_FLOAT_BOARD_TILT_DIV_X 2200 /* the rider's distance times the cosine is divided by this for the x tilt */
#define OBJ_FLOAT_BOARD_TILT_DIV_Z 1500 /* the distance times the sine is divided by this for the z tilt */
#define OBJ_FLOAT_BOARD_TILT_STEP 0xc0 /* ApproachLinear step of the tilt per frame, angle units (about 1 degree) */
#define OBJ_FLOAT_BOARD_PLAYER_ACTOR 0xbf /* actorID that counts as a rider */
#define OBJ_FLOAT_BOARD_RIDER_FRAMES 5 /* mRiderTimeout after the player stands on it */

/* local extern: no shared header declares these. */
extern "C" {
extern s8 gCurrentSublevel; /* current stage id */
extern int gWaterHeight;    /* the stage water's global height (written by d_a_obj_wc_mizu) */

/* Stores into the mesh collider's two callback slots (+0x1c / +0x18 of the
   embedded dBgW; the +0x0c store is dBgW::SetClipRadius). */
}
int SurfaceInfo_TestFlag0x20(int *p);

/* No source here: both destructor variants come from the ONE
 * inline body in include/daObjFloatBoard_c.h, which the class's descendants need
 * visible to inline its vptr store.
 *
 * The two calls below are never executed. Under `#pragma defer_codegen off`
 * the compiler emits ordinary functions at parse time in source order, so the
 * delete-expression pulls the deleting variant out of line first and the
 * explicit destructor call pulls the complete-object variant out second --
 * the cartridge's D0-then-D1 order, which no deferred form reaches without a
 * D2 the image does not contain. A delete-expression for D0 because
 * dBgActor_c declares Kill, a key function reachable from this class. */

/* Not called. Forces the out-of-line copy of the deleting destructor. */
void daObjFloatBoard_c_EmitDeletingDestructor(daObjFloatBoard_c *p) {
    delete p;
}

/* Not called. Forces the out-of-line copy of the inline destructor. */
void daObjFloatBoard_c_EmitDestructor(daObjFloatBoard_c *p) {
    p->~daObjFloatBoard_c();
}

/* writes the surface height to mWaterY: on stage 0x15 from the class's own
 * fallback level, otherwise from a downward water raycast. Reached only from
 * this TU's Behavior. */
int daObjFloatBoard_c::UpdateWaterY() {
    if (gCurrentSublevel == SUBLEVEL_WATER_CITY) {
        s32 fallback = mFallbackWaterY;
        mWaterY = fallback;
        s32 tide = gWaterHeight;
        if (tide > fallback) {
            mWaterY = tide;
            return 1;
        }
        return 0;
    }

    Vector3 vec;
    dBgCh_Gnd rg;
    /* Staged through locals: direct member stores schedule differently. */
    int vx = mPos.x;
    int vz = mPos.z;
    int vy = mPos.y + FX32_CONST(100);
    vec.x = vx;
    vec.y = vy;
    vec.z = vz;
    rg.StartDetectingWater();
    rg.SetObjAndPos(vec, this);
    if (rg.DetectClsn() != 0) {
        mWaterY = rg.clsnY;
        if (SurfaceInfo_TestFlag0x20((int *)&rg.surface) != 0) {
            return 1;
        }
    }
    return 0;
}

/* Euler angles and its translation row from the position >> 3. Also called
 * from InitResourcesFrom below. */
void daObjFloatBoard_c::UpdateModelMatrix() {
    Matrix4x3_FromRotationZXYExt(&mModel.mat4x3, mAngle.x, mAngle.y, mAngle.z);
    mModel.mat4x3.t.x = mPos.x >> 3;
    mModel.mat4x3.t.y = mPos.y >> 3;
    mModel.mat4x3.t.z = mPos.z >> 3;
}

/* first out-of-line virtual this class declares, so this TU emits the class's
 * _ZTV/_ZTI/_ZTS and both destructor variants.
 *
 * mFileTable is reloaded between the two Release() calls because the ROM
 * reloads it -- Release() can move it, so the second index must come from a
 * fresh read. */
int daObjFloatBoard_c::CleanupResources() {
    daObjFloatBoard_c_Resources *files;

    if (mMeshCollider.IsEnabled()) {
        mMeshCollider.Disable();
    }
    files = mFileTable;
    files->model->Release();
    files = mFileTable;
    files->collision->Release();
    return 1;
}

/* dBgActor_c's own mModel (0xd4), as every sibling in this series does. */
s32 daObjFloatBoard_c::Render() {
    mModel.Render(0);
    return 1;
}

/* Vtable slot 6.
 *
 * TWO SPELLINGS OF mBobPhase ON PURPOSE: the store goes through `ctr` and the
 * reload two lines later goes through a separate `char *` base. Collapsing
 * them to one member access lets mwcc reuse the loaded value instead of
 * reloading it, which the ROM does not. */
int daObjFloatBoard_c::Behavior() {
    Vector3 tpos;
    int dist;
    short atanRes;
    short angleDiff;
    short s, co;
    short val1, val2;

    mMeshCollider.SetClipRadius(FX32_CONST(768));

    if (UpdateWaterY() != 0) {
        if (ApproachLinear(mSinkOffset, mRider != 0 ? -FX32_CONST(40) : 0, FX32_CONST(5)) != 0) {
            mBobPhase += OBJ_FLOAT_BOARD_BOB_PHASE_STEP;
            mBobOffset = OBJ_FLOAT_BOARD_BOB_AMP * FX_SinIdx((unsigned short)mBobPhase >> 4);
        }

        if (mRider == 0) {
            val2 = 0;
            val1 = val2;
        } else {
            /* The rider's position as one address: spelling the three loads
               as rider->mPos.x/.y/.z instead of [riderPos+0/4/8] costs an
               instruction and DIFFs. */
            Vector3 *riderPos = &mRider->mPos;
            tpos.x = riderPos->x;
            tpos.y = riderPos->y;
            tpos.z = riderPos->z;
            dist = Vec3_HorzDist(&mPos, &tpos) >> 12;
            atanRes = cstd::atan2(mPos.x - tpos.x, mPos.z - tpos.z);
            angleDiff = atanRes - mAngle.y;
            s = FX_SinIdx((u16)angleDiff >> 4);
            co = FX_CosIdx((u16)angleDiff >> 4);
            val1 = (short)((-dist * co) / OBJ_FLOAT_BOARD_TILT_DIV_X);
            val2 = (short)((dist * s) / OBJ_FLOAT_BOARD_TILT_DIV_Z);
        }

        ApproachLinear(mAngle.x, val1, OBJ_FLOAT_BOARD_TILT_STEP);
        ApproachLinear(mAngle.z, val2, OBJ_FLOAT_BOARD_TILT_STEP);

        mPos.y = mWaterY + mSinkOffset + mBobOffset;
    } else {
        mPos.y = mWaterY;
        mAngle.z = 0;
        mAngle.x = mAngle.z;
    }

    UpdateModelMatrix();
    if (IsClsnInRangeOnScreen(0, 0) != 0)
        UpdateClsnPosAndRot();

    if (DecIfAbove0_Short(&mRiderTimeout) == 0)
        mRider = 0;

    return 1;
}

/* InitResources calls it with that overlay's model/collision/CLPS table.
 * Loads the model, wires the mesh collider (StoodOnCallback below plus the
 * stock dBgW position updater), and seeds the rest pose, water level and
 * rider state. */
int daObjFloatBoard_c::InitResourcesFrom(daObjFloatBoard_c_Resources *fp) {
    Vector3 v;
    BMD_File *bmd;
    KCL_File *kcl;
    int vy, vz, vx;

    bmd = dExtSimpleModel_c::LoadFile(*fp->model);
    mModel.SetFile(bmd, 1, -1);
    mFileTable = fp;
    UpdateModelMatrix();
    UpdateClsnPosAndRot();
    kcl = dBgW_Kc::LoadFile(*fp->collision);
    mMeshCollider.SetFile(kcl, mClsnMat, OBJ_FLOAT_BOARD_CLSN_SCALE, mAngle.y, *fp->clps);
    mMeshCollider.SetStoodOnCallback(&StoodOnCallback);
    mMeshCollider.SetBeforeClsnCallback(&dBgW::UpdatePosAndAngs);

    mSinkOffset = 0;
    mBobOffset = 0;
    mBobPhase = 0;
    mRestPosX = mPos.x;
    mWaterY = mPos.y;
    mRestPosZ = mPos.z;
    mRider = 0;
    pad_340[0] = 0;
    mFallbackWaterY = mPos.y;

    if (gCurrentSublevel == SUBLEVEL_WATER_CITY) {
        dBgCh_Gnd rg;
        vy = mPos.y;
        vz = mPos.z;
        vx = mPos.x;
        {
            int t = vy + FX32_CONST(80);
            v.x = vx;
            v.y = t;
            v.z = vz;
        }
        rg.SetObjAndPos(v, this);
        if (rg.DetectClsn()) {
            mFallbackWaterY = rg.clsnY + FX32_CONST(62);
        }
    }
    return 1;
}

/* touching actor is the daPly_c (actorID 0xbf) it becomes mRider and the
 * timeout reloads to 5. The `eq` staging is load-bearing: `if (actorID ==
 * 0xbf)` folds to a 0x1c body; the ROM's 0x28 keeps the widened bool. */
void daObjFloatBoard_c::OnStoodOn(dActor_c *rider) {
    enum Bool { FALSE, TRUE };
    unsigned short t = rider->actorID;
    enum Bool eq = (enum Bool)(t == OBJ_FLOAT_BOARD_PLAYER_ACTOR);
    if (eq) {
        mRider = rider;
        mRiderTimeout = OBJ_FLOAT_BOARD_RIDER_FRAMES;
    }
}

/* stores on the mesh collider: the callback ABI hands it an extra leading
 * argument, which the real callback does not take. A static member: its
 * address is stored as a raw callback word, which a static member's address
 * is. */
void daObjFloatBoard_c::StoodOnCallback(dBgW *collider, dActor_c *board, dActor_c *other) {
    static_cast<daObjFloatBoard_c *>(board)->OnStoodOn(other);
}
