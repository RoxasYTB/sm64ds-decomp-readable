enum d_a_obj_ice_board_AssetId {
    ASSET_OBJ_ICE_BOARD_BMD = 0x0472,
    ASSET_OBJ_ICE_BOARD_KCL = 0x0473
};

#include "game/actors/platform/ice_sheet.h"
#include "game/player/player_actor.h"
#include "audio/sound_player.h"
#include "engine/file/shared_file_ref.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "audio/sound_ids.h"

#define OBJ_ICE_BOARD_CLSN_SCALE 0x199

extern ModelFile daObjIceBoard_c_ModelFile;
extern ClsnFile daObjIceBoard_c_ClsnFile;

extern CLPS_Block gIceBoardClps;

daObjIceBoard_c *daObjIceBoard_c_classInit() {
    return new daObjIceBoard_c();
}

int daObjIceBoard_c::InitResources() {
    BMD_File *modelFile = dExtSimpleModel_c::LoadFile(daObjIceBoard_c_ModelFile);
    mModel.SetFile(modelFile, 1, -1);
    UpdateModelPosAndRotY();
    UpdateClsnPosAndRot();

    KCL_File *clsnFile = dBgW_Kc::LoadFile(daObjIceBoard_c_ClsnFile);
    mMeshCollider.SetFile(clsnFile, mClsnMat, OBJ_ICE_BOARD_CLSN_SCALE, mAngle.y, gIceBoardClps);
    return 1;
}

int daObjIceBoard_c::Behavior() {
    if (!mMeshCollider.IsEnabled())
        mMeshCollider.Enable(this);
    return 1;
}

int daObjIceBoard_c::Render() {
    mModel.Render(0);
    return 1;
}

int daObjIceBoard_c::CleanupResources() {
    if (mMeshCollider.IsEnabled())
        mMeshCollider.Disable();

    daObjIceBoard_c_ModelFile.Release();
    daObjIceBoard_c_ClsnFile.Release();
    return 1;
}

void daObjIceBoard_c::OnGroundPounded(dActor_c &other) {
    if (&other == 0)
        return;
    if (other.param1 != PLAYER_CHAR_WARIO)
        return;
    Kill();
}

void daObjIceBoard_c::Kill() {
    Sound::PlayBank3(NCS_SE_SCT_BLOCK_BURST, mCamSpacePos);
    Particle::System::NewSimple(kPtclIceBreakA, mPos.x, mPos.y, mPos.z);
    Particle::System::NewSimple(kPtclIceBreakB, mPos.x, mPos.y, mPos.z);
    Particle::System::NewSimple(kPtclIceBreakC, mPos.x, mPos.y, mPos.z);
    MarkForDestruction();
}

void daObjIceBoard_c::OnHitByMegaChar(daPly_c &player) {
    player.IncMegaKillCount();
    Kill();
}

ModelFile daObjIceBoard_c_ModelFile(ASSET_OBJ_ICE_BOARD_BMD);
ClsnFile daObjIceBoard_c_ClsnFile(ASSET_OBJ_ICE_BOARD_KCL);
