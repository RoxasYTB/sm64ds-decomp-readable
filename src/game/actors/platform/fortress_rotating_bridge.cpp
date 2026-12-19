enum d_a_obj_bk_rotebar_AssetId { ASSET_BK_ROTEBAR_BMD = 0x059b, ASSET_BK_ROTEBAR_KCL = 0x059c };

#include "game/actors/platform/fortress_rotating_bridge.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_world.h"
#include "audio/sound_player.h"
#include "engine/math/calc.h"
#include "audio/sound_ids.h"

#define OBJ_BK_ROTEBAR_INIT_RESOURCES_PAUSE_TIMER_FRAMES 60
#define OBJ_BK_ROTEBAR_BEHAVIOR_PAUSE_TIMER_FRAMES 60

#define OBJ_BK_ROTEBAR_CLSN_SCALE 0x199
#define OBJ_BK_ROTEBAR_HALF_TURN_MASK 0x7fff

struct KCL_File;
struct CLPS_Block;

extern ClsnFile gBkRotebarCollisionFile;
extern ModelFile gBkRotebarModelFile;
extern struct CLPS_Block sObjBkRotebarClps;

daObjBk_Rotebar_c *daObjBk_Rotebar_c_classInit() {
    return new daObjBk_Rotebar_c();
}

s32 daObjBk_Rotebar_c::InitResources() {
    mModel.SetFile(dExtSimpleModel_c::LoadFile(gBkRotebarModelFile), 1, -1);
    UpdateModelPosAndRotY();
    UpdateClsnPosAndRot();

    KCL_File *kcl = dBgW_Kc::LoadFile(gBkRotebarCollisionFile);
    mMeshCollider.SetFile(kcl, mClsnMat, OBJ_BK_ROTEBAR_CLSN_SCALE, mAngle.y, sObjBkRotebarClps);

    mMeshCollider.SetBeforeClsnCallback(&dBgW::UpdatePosAndAngs);

    mPauseTimer = OBJ_BK_ROTEBAR_INIT_RESOURCES_PAUSE_TIMER_FRAMES;
    return 1;
}

s32 daObjBk_Rotebar_c::Behavior() {
    if (DecIfAbove0_Byte(&mPauseTimer) == 0) {
        mPrevAngle.y += DEG(1.40625);
        mAngle.y = mPrevAngle.y;
        mTurnSound = Sound::PlayLong(mTurnSound, NCS_SEQARC_SCENE, NCS_SE_SCL_CONVEYOR, mCamSpacePos, 0);
        if ((mPrevAngle.y & OBJ_BK_ROTEBAR_HALF_TURN_MASK) == 0)
            mPauseTimer = OBJ_BK_ROTEBAR_BEHAVIOR_PAUSE_TIMER_FRAMES;
    }

    UpdateModelPosAndRotY();
    mMeshCollider.SetClipRadius(FX32_CONST(800));
    if (IsClsnInRange(FX32_CONST(800), 0))
        UpdateClsnPosAndRot();

    return 1;
}

s32 daObjBk_Rotebar_c::Render() {
    mModel.Render(0);
    return 1;
}

s32 daObjBk_Rotebar_c::CleanupResources() {
    if (mMeshCollider.IsEnabled())
        mMeshCollider.Disable();

    gBkRotebarModelFile.Release();
    gBkRotebarCollisionFile.Release();
    return 1;
}

ModelFile gBkRotebarModelFile(ASSET_BK_ROTEBAR_BMD);
ClsnFile gBkRotebarCollisionFile(ASSET_BK_ROTEBAR_KCL);
