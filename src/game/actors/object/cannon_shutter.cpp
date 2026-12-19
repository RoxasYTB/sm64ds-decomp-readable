enum d_a_obj_cannon_shutter_AssetId {
    ASSET_CANNON_SHUTTER_BMD = 0x045f,
    ASSET_CANNON_SHUTTER_KCL = 0x0460
};

#include "game/actors/object/cannon_shutter.h"
#include "game/actor/spawn_params.h"
#include "game/player/player_actor.h"
#include "engine/file/shared_file_ref.h"
#include "game/game_decls.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/calc.h"
#include "audio/sound_ids.h"
#include "game/stage/area_ids.h"

#define OBJ_CANNON_SHUTTER_CLSN_SCALE 0x199

enum d_a_obj_cannon_shutter_ActorId {
    ACTOR_CANNON_SHUTTER = 14,
};

extern signed char gCurrentSublevel;
extern unsigned char gCurrentStarId;

extern CLPS_Block gCannonShutterClps;

extern ModelFile gCannonShutterModelFile;
extern ClsnFile gCannonShutterCollisionFile;

daObjCannonShutter_c *daObjCannonShutter_c_classInit() {
    return new daObjCannonShutter_c();
}

extern "C" SpawnInfo<daObjCannonShutter_c> g_profile_CANNON_SHUTTER = {
    daObjCannonShutter_c_classInit,
    0x000e,
    0x009e,
    0x00800002,
    0x00000000,
    0x00100000,
    0x01000000,
    0x00000000};

int daObjCannonShutter_c::InitResources() {
    mModel.SetFile(dExtSimpleModel_c::LoadFile(gCannonShutterModelFile), 1, -1);
    UpdateModelPosAndRotY();
    UpdateClsnPosAndRot();
    {
        KCL_File *kcl = dBgW_Kc::LoadFile(gCannonShutterCollisionFile);
        mMeshCollider.SetFile(kcl, mClsnMat, OBJ_CANNON_SHUTTER_CLSN_SCALE, mAngle.y, gCannonShutterClps);
    }
    mHomePos.x = mPos.x;
    mHomePos.y = mPos.y;
    mHomePos.z = mPos.z;
    if (IsCannonOpenInCurLevel() != 0) {
        mCannonOpen = 1;
    }
    return 1;
}

int daObjCannonShutter_c::Behavior() {
    if (mCannonOpen != 0) {
        if (ClosestPlayer()->mIsMega != 0) {
            mPos.x = mHomePos.x;
            mPos.y = mHomePos.y;
            mPos.z = mHomePos.z;
            if (IsClsnInRangeOnScreen(0, 0)) {
                UpdateModelPosAndRotY();
                UpdateClsnPosAndRot();
            }
        } else {
            if (mMeshCollider.IsEnabled()) {
                mMeshCollider.Disable();
            }
        }
        return 1;
    }
    if (mOpening != 0) {
        Vector3 slide;
        Vector3 rotated;
        slide.x = 0;
        slide.y = 0;
        slide.z = 0;
        rotated.x = 0;
        rotated.y = 0;
        rotated.z = 0;
        if (mOpenPhase != 0) {
            if (mOpenPhase == 1)
                slide.z = FX32_CONST(2);
        } else {
            slide.y = -FX32_ONE;
        }
        Matrix4x3_FromRotationY(&gScratchMtx, mAngle.y);
        MTX_MultVec43(&slide, &gScratchMtx, &rotated);
        VEC_Add(&mPos, &rotated, &mPos);
        if (Vec3_Dist(&mHomePos, &mPos) > FX32_CONST(10)) {
            mOpenPhase = 1;
        }
        if (Vec3_HorzDist(&mHomePos, &mPos) > FX32_CONST(200)) {
            daObjCannonShutter_c *other = (daObjCannonShutter_c *)dActor_c::FindWithActorID(ACTOR_CANNON_SHUTTER, 0);
            while (other != 0) {
                other->mCannonOpen = 1;
                other = (daObjCannonShutter_c *)dActor_c::FindWithActorID(ACTOR_CANNON_SHUTTER, other);
            }
        }
        UpdateModelPosAndRotY();
    }
    if (IsClsnInRangeOnScreen(0, 0)) {
        UpdateClsnPosAndRot();
    }
    return 1;
}

int daObjCannonShutter_c::Render() {
    if (gCurrentSublevel == SUBLEVEL_BOMBHEI_MAP && gCurrentStarId == 1 && (param1 & 0xff) == 1)
        return 1;
    if (mCannonOpen != 0)
        return 1;
    mModel.Render(0);
    return 1;
}

int daObjCannonShutter_c::CleanupResources() {
    if (mMeshCollider.IsEnabled()) {
        mMeshCollider.Disable();
    }
    gCannonShutterModelFile.Release();
    gCannonShutterCollisionFile.Release();
    return 1;
}

void daObjCannonShutter_c::StartOpening() {
    Sound_PlayBank3_2D(NCS_SE_SCT_TAIHOUCAP_OPEN);
    mOpening = 1;
}

ModelFile gCannonShutterModelFile(ASSET_CANNON_SHUTTER_BMD);
ClsnFile gCannonShutterCollisionFile(ASSET_CANNON_SHUTTER_KCL);
