//cpp
/* What stays:
 * - FX_SinCosTable_ is the sine table. gCurrentStarId is the star index.
 * - sKiFuneCollisionFiles, sKiFuneModelFiles and sKiFuneClpsBlocks are the file and CLPS
 *   tables, indexed by mModelIndex.
 * - UpdateModelMatrix is a coined name; the ROM records none.
 *
 * daObjKi_Fune_c, the Jolly Roger Bay ship (KI_FUNE / KI_FUNE_UP).
 * ov016. Actor 0x39 is the rocking hull;
 * the other index is the still hull, and the two never coexist.
 * D1 is daObjKi_Fune_c::~daObjKi_Fune_c and D0 is daObjKi_Fune_c::~daObjKi_Fune_c, both from the inline
 * destructor in daObjKi_Fune_c.h. InitResources is the key function.
 */
/* Runtime asset handles resolved through the overlay 0 file table. */
enum d_a_obj_ki_fune_AssetId {
    ASSET_KI_FUNE_DOWN_A_BMD = 0x0639,
    ASSET_KI_FUNE_DOWN_A_KCL = 0x063a,
    ASSET_KI_FUNE_UP_BMD = 0x063b,
    ASSET_KI_FUNE_UP_KCL = 0x063c
};

#include "daObjKi_Fune_c.h"
#include "decl_common.h"
#include "SharedFilePtr.h"
#include "Sound.h"
#include "dBgW.h"
#include "nitro/fx/fx_trig.h"
#include "sound_data.h"
#include "Sublevel.h"

#define OBJ_KI_FUNE_STAR_CHECKED 1 /* star index passed to IsStarCollected */
/* Actor IDs, named after the ROM debug name of their profile. */
enum d_a_obj_ki_fune_ActorId {
    ACTOR_KI_FUNE_UP = 57,
};

/* local extern: no shared header declares these. */
extern "C" {

extern unsigned char gCurrentStarId;
}
extern int IsStarCollected(int a, int b);
extern SharedFilePtr *const sKiFuneModelFiles[2];
extern SharedFilePtr *const sKiFuneCollisionFiles[2];

/* Actor 0x39 is the rocking hull, which uses model/collision index 0. */
static inline int IsRockingHull(daObjKi_Fune_c *ship) {
    return ship->actorID == ACTOR_KI_FUNE_UP;
}

daObjKi_Fune_c *daObjKi_Fune_c_classInit_KI_FUNE() {
    return new daObjKi_Fune_c();
}

daObjKi_Fune_c *daObjKi_Fune_c_classInit_KI_FUNE_UP() {
    return new daObjKi_Fune_c();
}

int daObjKi_Fune_c::InitResources() {
    void *clpsBlocks[2];
    unsigned int idx;
    clpsBlocks[0] = sKiFuneClpsBlocks[0];
    clpsBlocks[1] = sKiFuneClpsBlocks[1];
    if (IsRockingHull(this))
        mModelIndex = 0;
    else
        mModelIndex = 1;
    idx = mModelIndex;
    SharedFilePtr *modelFile = sKiFuneModelFiles[idx];
    BMD_File *model = dExtSimpleModel_c::LoadFile(*modelFile);
    mModel.SetFile(model, 1, -1);
    UpdateModelMatrix();
    UpdateClsnPosAndRot();
    idx = mModelIndex;
    SharedFilePtr *collisionFile = sKiFuneCollisionFiles[idx];
    KCL_File *collision = dBgW_Kc::LoadFile(*collisionFile);
    CLPS_Block *clps = (CLPS_Block *)clpsBlocks[idx];
    mMeshCollider.SetFile(collision, mClsnMat, FX32_CONST(1.0), mAngle.y, *clps);
    if (mModelIndex == 0) {
        mMeshCollider.SetBeforeClsnCallback(&dBgW::UpdatePosWithTransform);
    }
    mMeshCollider.Enable(this);
    mSoundHandle = 0;
    mUnusedTimer = 0;
    if (gCurrentStarId > 1 && IsStarCollected(SublevelToLevel(SUBLEVEL_KAIZOKU_IRIE), OBJ_KI_FUNE_STAR_CHECKED) != 0) {
        if (mModelIndex != 0)
            return 0;
    } else if (mModelIndex == 0) {
        return 0;
    }
    return 1;
}

int daObjKi_Fune_c::Behavior() {
    if (mMeshCollider.IsEnabled() == 0) {
        mMeshCollider.Enable(this);
    }
    mMeshCollider.SetClipRadius(FX32_CONST(8192));
    if (mModelIndex == 0) {
        mBobAngle += DEG(1.198);
        mAngle.x = (s16)((FX_SinIdx((u16)mBobAngle >> 4) << 10) >> 12);
        if (DistToCPlayer() < FX32_CONST(3000)) {
            mSoundHandle = Sound::PlayLong(mSoundHandle, NCS_SEQARC_SCENE, NCS_SE_SCL_BRIDGESLOPE, mCamSpacePos, 0);
        }
        UpdateModelMatrix();
        UpdateClsnPosAndRot();
    }
    return 1;
}

int daObjKi_Fune_c::Render() {
    mModel.Render(0);
    return 1;
}

int daObjKi_Fune_c::CleanupResources() {
    if (mMeshCollider.IsEnabled())
        mMeshCollider.Disable();
    sKiFuneModelFiles[mModelIndex]->Release();
    sKiFuneCollisionFiles[mModelIndex]->Release();
    return 1;
}

void daObjKi_Fune_c::UpdateModelMatrix() {
    Matrix4x3_FromRotationXYZExt(&mModel.mat4x3, mAngle.x, mAngle.y, mAngle.z);
    mModel.mat4x3.t.x = mPos.x >> 3;
    mModel.mat4x3.t.y = mPos.y >> 3;
    mModel.mat4x3.t.z = mPos.z >> 3;
}

/* Retail construction order. mwcc emits __sinit_d_a_obj_ki_fune.cpp. */
ModelFile gKiFuneUpModelFile(ASSET_KI_FUNE_UP_BMD);
ModelFile gKiFuneDownAModelFile(ASSET_KI_FUNE_DOWN_A_BMD);
ClsnFile gKiFuneUpCollisionFile(ASSET_KI_FUNE_UP_KCL);
ClsnFile gKiFuneDownACollisionFile(ASSET_KI_FUNE_DOWN_A_KCL);

/* Collision-property blocks, one per hull: the 'CLPS' tag, the 8-byte
 * stride header with one entry, then the default entries. */

extern struct CLPS_Block sObjKiFuneClps1;
extern struct CLPS_Block sObjKiFuneClps0;

void *sKiFuneClpsBlocks[2] = {
    &sObjKiFuneClps0,
    &sObjKiFuneClps1,
};
extern SharedFilePtr *const sKiFuneModelFiles[2] = {
    &gKiFuneUpModelFile,
    &gKiFuneDownAModelFile,
};
extern SharedFilePtr *const sKiFuneCollisionFiles[2] = {
    &gKiFuneUpCollisionFile,
    &gKiFuneDownACollisionFile,
};
