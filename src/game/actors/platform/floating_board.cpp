#pragma defer_codegen off

#include "game/actors/platform/floating_board.h"
#include "game/game_common.h"
#include "engine/collision/terrain_query_ground.h"
#include "engine/file/shared_file_ref.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/calc.h"
#include "msl/msl_core.h"
#include "engine/math/matrix_stack.h"
#include "nitro/fx/fx_trigonometry.h"
#include "game/stage/area_ids.h"

#define OBJ_FLOAT_BOARD_CLSN_SCALE 0x199
#define OBJ_FLOAT_BOARD_BOB_PHASE_STEP DEG(14.0625)
#define OBJ_FLOAT_BOARD_BOB_AMP 10
#define OBJ_FLOAT_BOARD_TILT_DIV_X 2200
#define OBJ_FLOAT_BOARD_TILT_DIV_Z 1500
#define OBJ_FLOAT_BOARD_TILT_STEP 0xc0
#define OBJ_FLOAT_BOARD_PLAYER_ACTOR 0xbf
#define OBJ_FLOAT_BOARD_RIDER_FRAMES 5

extern "C" {
extern s8 gCurrentSublevel;
extern int gWaterHeight;
}
int SurfaceInfo_TestFlag0x20(int *p);

void daObjFloatBoard_c_EmitDeletingDestructor(daObjFloatBoard_c *p) {
    delete p;
}

void daObjFloatBoard_c_EmitDestructor(daObjFloatBoard_c *p) {
    p->~daObjFloatBoard_c();
}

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

void daObjFloatBoard_c::UpdateModelMatrix() {
    Matrix4x3_FromRotationZXYExt(&mModel.mat4x3, mAngle.x, mAngle.y, mAngle.z);
    mModel.mat4x3.t.x = mPos.x >> 3;
    mModel.mat4x3.t.y = mPos.y >> 3;
    mModel.mat4x3.t.z = mPos.z >> 3;
}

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

s32 daObjFloatBoard_c::Render() {
    mModel.Render(0);
    return 1;
}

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

void daObjFloatBoard_c::OnStoodOn(dActor_c *rider) {
    enum Bool { FALSE, TRUE };
    unsigned short t = rider->actorID;
    enum Bool eq = (enum Bool)(t == OBJ_FLOAT_BOARD_PLAYER_ACTOR);
    if (eq) {
        mRider = rider;
        mRiderTimeout = OBJ_FLOAT_BOARD_RIDER_FRAMES;
    }
}

void daObjFloatBoard_c::StoodOnCallback(dBgW *collider, dActor_c *board, dActor_c *other) {
    static_cast<daObjFloatBoard_c *>(board)->OnStoodOn(other);
}
