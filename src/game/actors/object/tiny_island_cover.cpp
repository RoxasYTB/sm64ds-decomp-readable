enum daObjTtFuta_c_AssetId { ASSET_TT_OBJ_FUTA_BMD = 0x06c5, ASSET_TT_OBJ_FUTA_KCL = 0x06c6 };

#include "game/actors/object/tiny_island_cover.h"
#include "engine/file/shared_file_ref.h"
#include "audio/sound_player.h"
#include "game/stage/stage_events.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "audio/sound_ids.h"

#define OBJ_TT_FUTA_DRAIN_EVENT_BIT 0xe
#define OBJ_TT_FUTA_CLSN_SCALE 0x199

extern ModelFile gTtObjFutaModelFile;
extern ClsnFile gTtObjFutaCollisionFile;

extern CLPS_Block sObjTtFutaClps;

#pragma defer_codegen off

daObjTtFuta_c::~daObjTtFuta_c() {}

void daObjTtFuta_c::OnGroundPounded(dActor_c &other) {
    Vector3 *v = &other.mPos;
    Particle::System::NewSimple(kPtclDrainLidPounded, v->x, v->y, v->z);
    Sound::PlayBank3(NCS_SE_SCT_WALLCRASH, mCamSpacePos);
    Event::SetBit(OBJ_TT_FUTA_DRAIN_EVENT_BIT);
    MarkForDestruction();
}

s32 daObjTtFuta_c::CleanupResources() {
    if (mMeshCollider.IsEnabled()) {
        mMeshCollider.Disable();
    }
    gTtObjFutaModelFile.Release();
    gTtObjFutaCollisionFile.Release();
    return 1;
}

s32 daObjTtFuta_c::Render() {
    mModel.Render(0);
    return 1;
}

s32 daObjTtFuta_c::Behavior() {
    IsClsnInRange(0, 0);
    return 1;
}

s32 daObjTtFuta_c::InitResources() {
    BMD_File *f = dExtSimpleModel_c::LoadFile(gTtObjFutaModelFile);
    mModel.SetFile(f, 1, -1);
    UpdateModelPosAndRotY();
    UpdateClsnPosAndRot();
    KCL_File *k = dBgW_Kc::LoadFile(gTtObjFutaCollisionFile);
    mMeshCollider.SetFile(k, mClsnMat, OBJ_TT_FUTA_CLSN_SCALE, mAngle.y, sObjTtFutaClps);
    return Event::GetBit(OBJ_TT_FUTA_DRAIN_EVENT_BIT) == 0;
}

daObjTtFuta_c *daObjTtFuta_c_classInit() {
    return new daObjTtFuta_c();
}

ModelFile gTtObjFutaModelFile(ASSET_TT_OBJ_FUTA_BMD);
ClsnFile gTtObjFutaCollisionFile(ASSET_TT_OBJ_FUTA_KCL);
