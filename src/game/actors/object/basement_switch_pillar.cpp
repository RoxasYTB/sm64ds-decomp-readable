enum d_a_obj_c0_switch_AssetId { ASSET_C0_SWITCH_BMD = 0x05a9, ASSET_C0_SWITCH_KCL = 0x05aa };

#include "engine/collision/surface_params.h"
#include "game/actors/object/basement_switch_pillar.h"
#include "engine/file/shared_file_ref.h"
#include "engine/save/save_section.h"

#define OBJ_C0_SWITCH_CLSN_SCALE 0x199

enum d_a_obj_c0_switch_ActorId {
    ACTOR_C0_SWITCH = 34,
};

extern ModelFile gC0SwitchModelFile;
extern ClsnFile gC0SwitchCollisionFile;

extern CLPS_Block sObjC0SwitchClps;

daObjC0_Switch_c *daObjC0_Switch_c_classInit() {
    return new daObjC0_Switch_c();
}

int daObjC0_Switch_c::InitResources() {
    BMD_File *mdl = dExtSimpleModel_c::LoadFile(gC0SwitchModelFile);
    mModel.SetFile(mdl, 1, -1);
    if (gSaveBlock.file.flags2 & FILE_FLAGS2_BASEMENT_WATER_DRAINED) {
        mPos.y -= FX32_CONST(100);
        mPressed = 1;
    }
    UpdateModelPosAndRotY();
    UpdateClsnPosAndRot();
    KCL_File *kcl = dBgW_Kc::LoadFile(gC0SwitchCollisionFile);
    mMeshCollider.SetFile(kcl, mClsnMat, OBJ_C0_SWITCH_CLSN_SCALE, mAngle.y, sObjC0SwitchClps);
    return 1;
}

s32 daObjC0_Switch_c::Behavior() {
    IsClsnInRange(0, 0);
    return 1;
}

s32 daObjC0_Switch_c::Render() {
    mModel.Render(0);
    return 1;
}

s32 daObjC0_Switch_c::CleanupResources() {
    mMeshCollider.Disable();
    gC0SwitchModelFile.Release();
    gC0SwitchCollisionFile.Release();
    return 1;
}

void daObjC0_Switch_c::OnGroundPounded(dActor_c &other) {
    if (mPressed)
        return;
    mPos.y -= FX32_CONST(100);
    UpdateModelPosAndRotY();
    UpdateClsnPosAndRot();
    mPressed = 1;
    for (dActor_c *p = dActor_c::FindWithActorID(ACTOR_C0_SWITCH, 0); p != 0;
         p = dActor_c::FindWithActorID(ACTOR_C0_SWITCH, p)) {
        if (p != this) {
            if (((daObjC0_Switch_c *)p)->mPressed) {
                gSaveBlock.file.flags2 |= FILE_FLAGS2_BASEMENT_WATER_DRAINED;
            }
            return;
        }
    }
}

ModelFile gC0SwitchModelFile(ASSET_C0_SWITCH_BMD);
ClsnFile gC0SwitchCollisionFile(ASSET_C0_SWITCH_KCL);
