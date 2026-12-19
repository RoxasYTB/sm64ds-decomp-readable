enum d_a_obj_wanwan_shutter_AssetId {
    ASSET_B_WAN_SHUTTER_BMD = 0x05a7,
    ASSET_B_WAN_SHUTTER_KCL = 0x05a8
};

#include "game/actors/object/chain_chomp_fence.h"
#include "audio/sound_player.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "engine/file/shared_file_ref.h"
#include "audio/sound_ids.h"

extern ModelFile gBWanShutterModelFile;
extern ClsnFile gBWanShutterCollisionFile;
extern CLPS_Block sWanwanShutterClpsBlock;

daObjWanwanShutter_c *daObjWanwanShutter_c_classInit(void) {
    return new daObjWanwanShutter_c();
}

int daObjWanwanShutter_c::InitResources() {
    mModel.SetFile(dExtSimpleModel_c::LoadFile(gBWanShutterModelFile), 1, -1);
    UpdateModelPosAndRotY();
    UpdateClsnPosAndRot();
    {
        KCL_File *kcl = dBgW_Kc::LoadFile(gBWanShutterCollisionFile);
        mMeshCollider.SetFile(kcl, mClsnMat, FX32_CONST(1.0), mAngle.y, sWanwanShutterClpsBlock);
    }
    return 1;
}

int daObjWanwanShutter_c::Behavior() {
    if (mDisabled != 0)
        return 1;
    IsClsnInRange(0, 0);
    return 1;
}

int daObjWanwanShutter_c::Render() {
    if (mDisabled != 0)
        return 1;
    mModel.Render(0);
    return 1;
}

int daObjWanwanShutter_c::CleanupResources() {
    if (mMeshCollider.IsEnabled())
        mMeshCollider.Disable();
    gBWanShutterModelFile.Release();
    gBWanShutterCollisionFile.Release();
    return 1;
}

void daObjWanwanShutter_c::Break() {
    Vector3 v[2];
    Sound::PlayBank3(NCS_SE_SCT_WALLCRASH, mCamSpacePos);
    {
        int ty = mPos.y;
        int tz = mPos.z;
        int tx = mPos.x;
        v[0].x = tx;
        v[0].y = ty + FX32_CONST(300);
        v[0].z = tz;
    }
    Particle::System::NewSimple(kPtclChompGateBreak, v[0].x, v[0].y, v[0].z);
    v[1].x = v[0].x;
    v[1].y = v[0].y;
    v[1].z = v[0].z;
    PoofDustAt(v[1]);
    mDisabled = 1;
    if (mMeshCollider.IsEnabled())
        mMeshCollider.Disable();
}

ModelFile gBWanShutterModelFile(ASSET_B_WAN_SHUTTER_BMD);
ClsnFile gBWanShutterCollisionFile(ASSET_B_WAN_SHUTTER_KCL);
