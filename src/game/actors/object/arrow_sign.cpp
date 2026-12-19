#include "game/actors/object/arrow_sign.h"
#define OBJ_YAJIRUSI_PTCL_BREAK 0xe
#include "engine/particle/particle_engine.h"
#include "audio/sound_player.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_world.h"
#include "game/player/player_actor.h"
#include "game/actor/actor_base_decls.h"
#include "game/actor/platform_decls.h"
#include "engine/model/model_shadow_decls.h"
#include "audio/sound_ids.h"

#define OBJ_YAJIRUSI_CLSN_SCALE 0x199

#define OBJ_YAJIRUSI_SHADOW_ALPHA 15

enum daObjYajirusi_c_ActorId {
    ACTOR_BOMBHEI = 206,
    ACTOR_YAJIRUSI_L = 0x12b,
    ACTOR_YAJIRUSI_R = 0x12c,
};

struct ArrowSignAssets {
    SharedFilePtr *modelFile;
    SharedFilePtr *clsnFile;
    CLPS_Block *clps;
};

extern "C" void Matrix4x3_FromRotationY(void *mtx, int angle);
void PlayBank3SoundAtPosition(unsigned int id, const Vector3 *pos);

extern "C" ArrowSignAssets sYajirusiAssets[];
extern CLPS_Block gYajirusiLClps;
extern CLPS_Block gYajirusiRClps;

int *daObjYajirusi_c_classInit_YAJIRUSI_L(void) {
    return (int *)new daObjYajirusi_c;
}

int *daObjYajirusi_c_classInit_YAJIRUSI_R(void) {
    return (int *)new daObjYajirusi_c;
}

int daObjYajirusi_c::InitResources() {
    u16 id = actorID;
    if (id != ACTOR_YAJIRUSI_L) {
        if (id == ACTOR_YAJIRUSI_R)
            mVariant = 1;
    } else {
        mVariant = 0;
    }

    u32 modelIndex = mVariant;
    BMD_File *model = dExtSimpleModel_c::LoadFile(*sYajirusiAssets[modelIndex].modelFile);
    mModel.dExtModel_c::SetFile(model, 1, -1);
    mShadowModel.InitCuboid();
    UpdateModelPosAndRotY();
    UpdateClsnPosAndRot();
    UpdateShadowMatrix();

    u32 collisionIndex = mVariant;
    KCL_File *kcl = dBgW_Kc::LoadFile(*sYajirusiAssets[collisionIndex].clsnFile);
    mMeshCollider.SetFile(kcl, mClsnMat, OBJ_YAJIRUSI_CLSN_SCALE, mAngle.y,
                          *sYajirusiAssets[collisionIndex].clps);
    return 1;
}

int daObjYajirusi_c::Behavior() {
    if (UpdateKillByMegaChar(-DEG(45), 0, 0, FX32_CONST(150)))
        return 1;
    mMeshCollider.SetClipOffsetY(FX32_CONST(192));
    mMeshCollider.SetClipRadius(FX32_CONST(224));
    DropShadowScaleXYZ(mShadowModel, mShadowMat, FX32_CONST(270), FX32_CONST(100), FX32_CONST(70), OBJ_YAJIRUSI_SHADOW_ALPHA);
    IsClsnInRangeOnScreen(FX32_CONST(1536), 0);
    return 1;
}

int daObjYajirusi_c::Render() {
    mModel.Render(0);
    return 1;
}

int daObjYajirusi_c::CleanupResources() {
    if (mMeshCollider.IsEnabled())
        mMeshCollider.Disable();
    sYajirusiAssets[mVariant].modelFile->Release();
    sYajirusiAssets[mVariant].clsnFile->Release();
    return 1;
}

void daObjYajirusi_c::OnHitByMegaChar(daPly_c &player) {
    player.IncMegaKillCount();
    PlayBank3SoundAtPosition(NCS_SE_SCT_HIT_LARGE, &mCamSpacePos);
    KillByMegaChar(player);
}

void daObjYajirusi_c::OnAttacked1(dActor_c &other) {
    unsigned r = (other.actorID == ACTOR_BOMBHEI) ? 1u : 0u;
    if (r == 0)
        return;
    Kill();
}

void daObjYajirusi_c::Kill() {
    Vector3 pos;
    Vector3 dustPos;
    fx32 x = mPos.x;
    fx32 y = mPos.y + FX32_CONST(40);
    fx32 z = mPos.z;
    pos.x = x;
    pos.y = y;
    pos.z = z;
    Particle::System::NewSimple(OBJ_YAJIRUSI_PTCL_BREAK, pos.x, pos.y, pos.z);
    dustPos.x = pos.x;
    dustPos.y = pos.y;
    dustPos.z = pos.z;
    DisappearPoofDustAt(dustPos);
    Sound::PlayBank3(NCS_SE_SCT_BLOCK_BURST, mCamSpacePos);
    MarkForDestruction();
}

void daObjYajirusi_c::UpdateShadowMatrix() {
    Matrix4x3_FromRotationY(&mShadowMat, mAngle.y);
    mShadowMat.t.x = mPos.x >> 3;
    mShadowMat.t.y = mPos.y >> 3;
    mShadowMat.t.z = mPos.z >> 3;
}

enum daObjYajirusi_c_AssetId {
    ASSET_YAJIRUSI_L_BMD = 0x0497,
    ASSET_YAJIRUSI_L_KCL = 0x0498,
    ASSET_YAJIRUSI_R_BMD = 0x0499,
    ASSET_YAJIRUSI_R_KCL = 0x049a
};

ModelFile gYajirusiLModelFile(ASSET_YAJIRUSI_L_BMD);
ModelFile gYajirusiRModelFile(ASSET_YAJIRUSI_R_BMD);
ClsnFile gYajirusiLCollisionFile(ASSET_YAJIRUSI_L_KCL);
ClsnFile gYajirusiRCollisionFile(ASSET_YAJIRUSI_R_KCL);
ArrowSignAssets sYajirusiAssets[2] = {
    {&gYajirusiLModelFile, &gYajirusiLCollisionFile, &gYajirusiLClps},
    {&gYajirusiRModelFile, &gYajirusiRCollisionFile, &gYajirusiRClps},
};
