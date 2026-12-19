enum d_a_obj_hm_bskt_AssetId { ASSET_HM_BASKET_BMD = 0x0618, ASSET_HM_BASKET_KCL = 0x0619 };

#include "engine/collision/surface_params.h"
#include "game/actors/object/ukiki_cage.h"
#include "engine/file/shared_file_ref.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"

#define OBJ_HM_BSKT_CLSN_SCALE 0x199
#define OBJ_HM_BSKT_STAR_ID_PARAM_MASK 15
#define OBJ_HM_BSKT_STAR_PARAM_HELD 0x50
#define OBJ_HM_BSKT_STAR_PARAM_RELEASED 0x20

#define MFLAG_CLIP_BEHAVIOR 0x1

enum d_a_obj_hm_bskt_ActorId {
    ACTOR_STAR = 178,
};

struct KCL_File;

extern ClsnFile gHmBasketCollisionFile;
extern ModelFile gHmBasketModelFile;
extern CLPS_Block sObjHmBsktClps;

daObjHmBskt_c *daObjHmBskt_c_classInit() {
    return new daObjHmBskt_c();
}

s32 daObjHmBskt_c::InitResources() {
    BMD_File *modelFile = dExtSimpleModel_c::LoadFile(gHmBasketModelFile);
    mModel.SetFile(modelFile, 1, -1);

    mVertAccel = 0;
    mTerminalVelocity = 0;
    mHorzSpeed = 0;
    mScale.x = FX32_ONE;
    mScale.y = FX32_ONE;
    mScale.z = FX32_ONE;

    mWithMeshClsn.Init(this, FX32_CONST(50), FX32_CONST(50), 0, 0);
    UpdateModelPosAndRotY();
    UpdateClsnPosAndRot();

    KCL_File *clsnFile = dBgW_Kc::LoadFile(gHmBasketCollisionFile);
    mMeshCollider.SetFile(clsnFile, mClsnMat, OBJ_HM_BSKT_CLSN_SCALE, mAngle.y, sObjHmBsktClps);

    Vector3 starPos;
    starPos.x = mPos.x;
    starPos.y = mPos.y;
    starPos.z = mPos.z;
    starPos.y += FX32_CONST(60);
    mStarActor = dActor_c::Spawn(ACTOR_STAR, (u8)(param1 & OBJ_HM_BSKT_STAR_ID_PARAM_MASK) | OBJ_HM_BSKT_STAR_PARAM_HELD, starPos, 0, mAreaId, -1);

    return 1;
}

s32 daObjHmBskt_c::Behavior() {
    IsClsnInRangeOnScreen(0, 0);
    mAngle.y = mAngle.y + mHorzSpeed;

    if (mVertAccel != 0) {
        mFlags &= ~MFLAG_CLIP_BEHAVIOR;
        UpdatePos(0);
        CheckLanding(&mWithMeshClsn);

        Vector3 pos = mPos;
        pos.y += FX32_CONST(60);
        dActor_c *star = mStarActor;
        star->mPos.x = pos.x;
        star->mPos.y = pos.y;
        star->mPos.z = pos.z;
    }

    return 1;
}

s32 daObjHmBskt_c::Render() {
    UpdateModelPosAndRotY();
    UpdateClsnPosAndRot();
    mModel.Render(0);
    return 1;
}

s32 daObjHmBskt_c::CleanupResources() {
    if (mMeshCollider.IsEnabled()) {
        mMeshCollider.Disable();
    }
    gHmBasketModelFile.Release();
    gHmBasketCollisionFile.Release();
    return 1;
}

void daObjHmBskt_c::CheckLanding(dBgCh_Actr *clsn) {
    dBgCh_Actr_UpdateContinuous_Veneer(clsn);
    if (!clsn->IsOnGround())
        return;
    mStarActor->MarkForDestruction();
    int px = mPos.x;
    int pz = mPos.z;
    int py = mPos.y + FX32_CONST(150);
    Vector3 p(px, py, pz);
    dActor_c::Spawn(ACTOR_STAR, (unsigned char)(param1 & OBJ_HM_BSKT_STAR_ID_PARAM_MASK) | OBJ_HM_BSKT_STAR_PARAM_RELEASED, p, 0, mAreaId, -1);
    Particle::System::NewSimple(kPtclBlockBreakA, mPos.x, mPos.y, mPos.z);
    Particle::System::NewSimple(kPtclBlockBreakB, mPos.x, mPos.y, mPos.z);
    MarkForDestruction();
}

ModelFile gHmBasketModelFile(ASSET_HM_BASKET_BMD);
ClsnFile gHmBasketCollisionFile(ASSET_HM_BASKET_KCL);
