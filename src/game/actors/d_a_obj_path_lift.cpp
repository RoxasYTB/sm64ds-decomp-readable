//cpp
/* ov100/daObjPathLift_c -- PATH_LIFT (31).
 *
 * SM64DS proves daObjPathLift_c through RTTI (_ZTI/_ZTS at ov100
 * ), the PATH_LIFT registry profile, and the factory's
 * allocation/vptr shape. ov100 is mixed; this is the path lift, not STAR_DOOR
 * / daStarGate_c. Historical project alias: PathLift.
 *
 * mwccarm emits ordinary function sections in reverse source order.
 * classInit is this TU's highest ROM address, so it comes
 * first, ahead of InitResources. The inline destructor declared in
 * daObjPathLift_c emits the retail D1/D0 pair itself and emits no leaf D2
 * body.
 *
 * classInit is `return new daObjPathLift_c()`. dPathLiftActor_c's implicit
 *   constructor inlines into it (dBgActor_c C2, the base vptr, mModels,
 *   mPath), then the leaf vptr and mShadowModel, which is the ROM's
 *   sequence. The emitted dBgActor_c and dPathLiftActor_c D2 helpers have
 *   no ROM home and are deadstripped in the manifest.
 * UpdateModelMatrix and UpdateShadow are coined names; the ROM records none.
 *
 * What stays: gCurrentSublevel == SUBLEVEL_CAVE is a level-ID check (the current
 *   level); gGameMode == 1 is the mode-1 check used tree-wide.
 */

#include "daObjPathLift_c.h"
#include "GameMode.h"
#include "Sublevel.h"
#include "SpawnInfo.h"
#include "dBgCh_Gnd.h"
#include "SharedFilePtr.h"
#include "nitro/fx/fx.h"
#include "Sound.h"
#include "math/CalcLib.h"
#include "math/MtxStack.h"
#include "nitro/fx/fx_trig.h"
#include "sound_data.h"

#define OBJ_PATH_LIFT_BLINK_FRAMES 0x5a /* while mWaitTimer is below this the lift is drawn every other frame */
/* Timer lengths and thresholds, named after the function and the timer member they belong to. */
#define OBJ_PATH_LIFT_INIT_RESOURCES_TIMER_FRAMES 180

/* Opacity (0..31) of the drop shadow. */
#define OBJ_PATH_LIFT_SHADOW_ALPHA 15

extern CLPS_Block gPathLiftClps;
extern signed char gCurrentSublevel;
extern unsigned char gGameMode;

extern ModelFile gKokutenModelFile;

/* Runtime asset handles: below 0x8000 resolved through the overlay 0 file table,
 * from 0x8000 file n of ARCHIVE/arc0.narc, from 0x9c00 file n of ARCHIVE/ar1.narc. */
enum daObjPathLift_c_AssetId {
    ASSET_OBJ_PATHLIFT_BMD = 0x9c0d,
    ASSET_OBJ_PATHLIFT_KCL = 0x9c0e
};

extern ModelFile gObjPathliftModelFile;
extern ClsnFile gObjPathliftCollisionFile;

daObjPathLift_c *daObjPathLift_c_classInit() {
    return new daObjPathLift_c();
}

extern "C" SpawnInfo<daObjPathLift_c> g_profile_PATH_LIFT = {
    daObjPathLift_c_classInit, 0x001f, 0x012b, 0x00000002, 0, 0x00300000, 0x01000000, 0x01000000,
};

int daObjPathLift_c::InitResources() {
    Vector3 pos;
    dExtSimpleModel_c::LoadFile(gKokutenModelFile);
    mModel.SetFile(dExtSimpleModel_c::LoadFile(gObjPathliftModelFile), 1, -1);
    mShadowModel.InitCuboid();
    UpdateModelMatrix();
    UpdateClsnPosAndRot();
    mMeshCollider.SetFile(dBgW_Kc::LoadFile(gObjPathliftCollisionFile), mClsnMat, FX32_CONST(1.0), mAngle.y,
                          gPathLiftClps);
    mMeshCollider.SetBeforeClsnCallback(&dBgW::UpdatePosAndAngs);
    mPathSpeed = FX32_CONST(10);
    mHorzSpeed = mPathSpeed;
    BaseInitResources();
    mPathDirection = 1;
    pos.x = mPos.x;
    pos.y = mPos.y;
    pos.z = mPos.z;
    pos.y -= FX32_CONST(20);
    {
        dBgCh_Gnd rg;
        int b;
        rg.SetObjAndPos(pos, 0);
        mGroundY = pos.y;
        if (rg.DetectClsn() != 0)
            mGroundY = rg.clsnY;
        mRespawnAfterFall = 1;
        b = (gGameMode == GAME_MODE_VS);
        if (b)
            mTimer = OBJ_PATH_LIFT_INIT_RESOURCES_TIMER_FRAMES;
    }
    return 1;
}

static inline int IsVsMode(void) {
    return gGameMode == GAME_MODE_VS;
}

int daObjPathLift_c::Behavior() {
    UpdatePathModels();
    BaseBehavior();
    if (Vec3_Dist(&mPos, &mPrevPos) != 0) {
        if (DecIfAbove0_Byte(&mTimer) == 0) {
            mSoundHandle = Sound::PlayLong(mSoundHandle, NCS_SEQARC_SCENE, NCS_SE_SCL_MOVE, mCamSpacePos, 0);
        }
    }
    UpdateModelMatrix();
    UpdateClsnPosAndRot();
    UpdateShadow();
    mMeshCollider.SetClipRadius(FX32_CONST(336));
    mMeshCollider.SetClipOffsetY(FX32_ONE);
    if (IsVsMode()) {
        if (mMeshCollider.IsEnabled() == 0) {
            mMeshCollider.Enable(this);
        }
    } else {
        IsClsnInRange(0, 0);
    }
    return 1;
}

int daObjPathLift_c::Render() {
    unsigned short h = mWaitTimer;
    if (h < OBJ_PATH_LIFT_BLINK_FRAMES) {
        if (h & 1)
            return 1;
    }
    RenderPathModels();
    mModel.Render(0);
    return 1;
}

int daObjPathLift_c::CleanupResources() {
    if (mMeshCollider.IsEnabled()) {
        mMeshCollider.Disable();
    }
    gKokutenModelFile.Release();
    gObjPathliftModelFile.Release();
    gObjPathliftCollisionFile.Release();
    return 1;
}

int daObjPathLift_c::UpdateModelMatrix() {
    Matrix4x3_FromRotationXYZExt(&mModel.mat4x3, mAngle.x, mAngle.y, 0);
    mModel.mat4x3.t.x = mPos.x >> 3;
    mModel.mat4x3.t.y = mPos.y >> 3;
    int z = mPos.z >> 3;
    mModel.mat4x3.t.z = z;
    return z;
}

void daObjPathLift_c::UpdateShadow() {
    int scaleZ;
    int yOff;
    int groundDepth;
    int sinVal;
    int cosVal;
    int t;

    if (gCurrentSublevel == SUBLEVEL_CAVE)
        return;
    if (mGroundY > mPos.y)
        return;

    groundDepth = (mPos.y - mGroundY) + FX32_CONST(100);

    sinVal = FX_SinIdx((u16)mAngle.x >> 4);
    yOff = FX_MUL(sinVal, FX32_CONST(380));
    if (yOff < 0)
        yOff = -yOff;
    cosVal = FX_CosIdx((u16)mAngle.x >> 4);
    scaleZ = FX_MUL(cosVal, FX32_CONST(380));
    if (scaleZ < 0)
        scaleZ = -scaleZ;

    Matrix4x3_FromRotationY(&mShadowMat, mAngle.y);
    mShadowMat.t.x = mPos.x >> 3;
    mShadowMat.t.y = (mPos.y - yOff) >> 3;
    mShadowMat.t.z = mPos.z >> 3;

    t = gGameMode == GAME_MODE_VS;
    if (t != false) {
        DropShadowScaleXYZ(mShadowModel, mShadowMat, FX32_CONST(280), FX32_CONST(2000), scaleZ, OBJ_PATH_LIFT_SHADOW_ALPHA);
    } else {
        DropShadowScaleXYZ(mShadowModel, mShadowMat, FX32_CONST(280), groundDepth, scaleZ, OBJ_PATH_LIFT_SHADOW_ALPHA);
    }
}
/* -------------------------------------------------------------------------- */
/* ROM ordinals 0 and 1 -- the destructor group.                              */
/* Both come from the `~daObjPathLift_c() {}` in the header: the compiler     */
/* writes the group, and only the INLINE form writes it in the cartridge's    */
/* order. An out-of-line definition here emits D2, D0, D1 instead, which is   */
/* why this class's destructor is declared with a body and defined nowhere    */
/* in this file. mwcc still emits _ZTV15daObjPathLift_c for it, so the        */
/* vtable and the RTTI records stay comparable to the cartridge -- see this   */
/* TU's compiler_only_output rows, which check every one of them and then     */
/* discard the copy dsd already delinks.                                     */
/* -------------------------------------------------------------------------- */

/* Static-init globals (was the handwritten __sinit_ov100_02147d7c shard).
 * Definition order is the retail initializer's construction order: the
 * model handle (file 0x9c0d), then the collision handle (file 0x9c0e). */
ModelFile gObjPathliftModelFile(ASSET_OBJ_PATHLIFT_BMD);
ClsnFile gObjPathliftCollisionFile(ASSET_OBJ_PATHLIFT_KCL);
