enum daObjCtKaitendai_c_AssetId {
    ASSET_CT_MECHA_OBJ06_BMD = 0x05c4,
    ASSET_CT_MECHA_OBJ06_KCL = 0x05c5,
    ASSET_CT_MECHA_OBJ07_BMD = 0x05c6,
    ASSET_CT_MECHA_OBJ07_KCL = 0x05c7
};

#include "game/game_common.h"
#include "game/actors/platform/clockwork_turntable.h"
#include "engine/collision/terrain_query_ground.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_world.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/course_random.h"
#include "engine/math/calc.h"

#define OBJ_CT_KAITENDAI_SHADOW_ALPHA 15
#define OBJ_CT_KAITENDAI_CLSN_SCALE 0x199
#define OBJ_CT_KAITENDAI_TURN_STEP 0x32
#define OBJ_CT_KAITENDAI_RAND_STEPS 7
#define OBJ_CT_KAITENDAI_RAND_STEP_SIZE 0xc8
#define OBJ_CT_KAITENDAI_SHADOW_Y FX32_CONST(50)

#define CLOCK_SETTING_SLOW 0
#define CLOCK_SETTING_FAST 1
#define CLOCK_SETTING_RANDOM 2
#define CLOCK_SETTING_STOPPED 3

enum daObjCtKaitendai_c_ActorId {
    ACTOR_CT_MECHA06 = 114,
    ACTOR_CT_MECHA07 = 115,
};

struct CLPS_Block;

struct KaitendaiResources {
    SharedFilePtr *model;
    SharedFilePtr *collision;
    CLPS_Block *clps;
};

typedef char KaitendaiResources_size_must_be_0x0c[sizeof(KaitendaiResources) == 0x0c ? 1 : -1];

extern u8 gLevelEntryBand;
s16 sTTCCogNormalSpeeds[2] = {
    200,
    400,
};
extern KaitendaiResources sCtKaitendaiResources[];

daObjCtKaitendai_c *daObjCtKaitendai_c_classInit_CT_MECHA06() {
    return new daObjCtKaitendai_c();
}

daObjCtKaitendai_c *daObjCtKaitendai_c_classInit_CT_MECHA07() {
    return new daObjCtKaitendai_c();
}

int daObjCtKaitendai_c::InitResources() {
    Vector3 pos;

    if (actorID != ACTOR_CT_MECHA06) {
        if (actorID == ACTOR_CT_MECHA07)
            mVariant = 1;
    } else {
        mVariant = 0;
    }

    mModel.SetFile(dExtSimpleModel_c::LoadFile(*sCtKaitendaiResources[mVariant].model), 1, -1);

    mShadowModel.InitCylinder();
    UpdateModelPosAndRotY();
    UpdateClsnPosAndRot();

    mMeshCollider.SetFile(dBgW_Kc::LoadFile(*sCtKaitendaiResources[mVariant].collision), mClsnMat,
                          OBJ_CT_KAITENDAI_CLSN_SCALE, mAngle.y, *sCtKaitendaiResources[mVariant].clps);

    mMeshCollider.SetBeforeClsnCallback(&dBgW::UpdatePosAndAngs);

    pos.x = mPos.x;
    pos.y = mPos.y;
    pos.z = mPos.z;
    pos.y = pos.y - FX32_CONST(10);

    {
        dBgCh_Gnd ground;

        ground.SetObjAndPos(pos, 0);
        mGroundY = pos.y;
        if (ground.DetectClsn() != 0)
            mGroundY = ground.clsnY;
    }

    return 1;
}

int daObjCtKaitendai_c::Behavior() {
    switch (gLevelEntryBand) {
    case CLOCK_SETTING_SLOW:
    case CLOCK_SETTING_FAST:
        mPrevAngle.z = sTTCCogNormalSpeeds[gLevelEntryBand];
        break;

    case CLOCK_SETTING_RANDOM:
        if (ApproachLinear(mPrevAngle.z, mPrevAngle.x, OBJ_CT_KAITENDAI_TURN_STEP) != 0) {
            u16 roll = ((u32)RandomIntInternal(&gActorRng.value) >> 16);

            mPrevAngle.x = ((roll % OBJ_CT_KAITENDAI_RAND_STEPS) * OBJ_CT_KAITENDAI_RAND_STEP_SIZE);
            if (roll >= DEG(179.995)) {
                mPrevAngle.x *= -1;
            }
        }
        break;

    case CLOCK_SETTING_STOPPED:
        mPrevAngle.z = 0;
        break;
    }

    mPrevAngle.y += mPrevAngle.z;
    mAngle.y = mPrevAngle.y;

    UpdateModelPosAndRotY();
    UpdateShadow();

    if (IsClsnInRange(0, 0) != 0)
        UpdateClsnPosAndRot();

    return 1;
}

int daObjCtKaitendai_c::Render() {
    mModel.Render(0);
    return 1;
}

int daObjCtKaitendai_c::CleanupResources() {
    if (mMeshCollider.IsEnabled())
        mMeshCollider.Disable();
    sCtKaitendaiResources[mVariant].model->Release();
    sCtKaitendaiResources[mVariant].collision->Release();
    return 1;
}

void daObjCtKaitendai_c::UpdateShadow() {
    mShadowMat = mModel.mat4x3;
    mShadowMat.t.y = (mGroundY + OBJ_CT_KAITENDAI_SHADOW_Y) >> 3;
    DropShadowRadHeight(mShadowModel, mShadowMat, FX32_CONST(600), FX32_CONST(200), OBJ_CT_KAITENDAI_SHADOW_ALPHA);
}

ModelFile gCtMechaObj06ModelFile(ASSET_CT_MECHA_OBJ06_BMD);
ModelFile gCtMechaObj07ModelFile(ASSET_CT_MECHA_OBJ07_BMD);
ClsnFile gCtMechaObj06CollisionFile(ASSET_CT_MECHA_OBJ06_KCL);
ClsnFile gCtMechaObj07CollisionFile(ASSET_CT_MECHA_OBJ07_KCL);
