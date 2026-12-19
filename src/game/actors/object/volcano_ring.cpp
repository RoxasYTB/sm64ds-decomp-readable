enum daObjFl_Ring_c_AssetId { ASSET_FL_RING_BMD = 0x060e, ASSET_FL_RING_KCL = 0x060f };

#include "game/actor/spawn_params.h"
#include "game/actors/object/volcano_ring.h"
#include "engine/file/shared_file_ref.h"
#include "game/actors/object/volcano_fire.h"
#include "audio/sound_player.h"
#include "engine/math/calc.h"
#include "audio/sound_ids.h"

#define OBJ_FL_RING_BEHAVIOR_COOLDOWN_FRAMES 150

#define OBJ_FL_RING_CLSN_SCALE 0x199
#define OBJ_FL_RING_SPIN_DIV 0xf
#define OBJ_FL_RING_SPIN_MAX_STEP 0x30
#define OBJ_FL_RING_SPIN_MIN_STEP 2
#define OBJ_FL_RING_SPAWN_GUARD_FRAMES 2

#define MFLAG_OFF_SCREEN 0x8

enum daObjFl_Ring_c_ActorId {
    ACTOR_OBJ_VOLCANO_CANNON = 243,
};

struct daObjFl_Ring_c_Files {
    SharedFilePtr *mModelFile;
    SharedFilePtr *mClsnFile;
    CLPS_Block *mClps;
};

extern daObjFl_Ring_c_Files sFlRingFiles;
extern ModelFile gFlRingModelFile;
extern ClsnFile gFlRingCollisionFile;

extern "C" {
}

static inline int IsOffScreen(dActor_c *actor) {
    return (actor->mFlags & MFLAG_OFF_SCREEN) != 0;
}

daObjFl_Ring_c *daObjFl_Ring_c_classInit(void) {
    return new daObjFl_Ring_c;
}

#pragma push
#pragma long_calls on
void daObjFl_Ring_c::StoodOnCallback(dBgW *collider, daObjFl_Ring_c *self, dActor_c *other) {
    self->OnStoodOn(other);
}
#pragma pop

void daObjFl_Ring_c::OnStoodOn(dActor_c *other) {
    mTriggered = 1;
}

s32 daObjFl_Ring_c::InitResources() {
    BMD_File *f = dExtSimpleModel_c::LoadFile(*sFlRingFiles.mModelFile);
    mModel.SetFile(f, 1, -1);
    UpdateModelPosAndRotY();
    UpdateClsnPosAndRot();

    KCL_File *k = dBgW_Kc::LoadFile(*sFlRingFiles.mClsnFile);
    mMeshCollider.SetFile(k, mClsnMat, OBJ_FL_RING_CLSN_SCALE, mAngle.y, *sFlRingFiles.mClps);

    mMeshCollider.SetBeforeClsnCallback(&dBgW::UpdatePosAndAngs);
    mMeshCollider.SetStoodOnCallback((::StoodOnCallback)StoodOnCallback);

    mPrevAngle.z = -DEG(1.40625);
    if (mAngle.z != 0)
        mPrevAngle.z = mAngle.z;
    return 1;
}

s32 daObjFl_Ring_c::Behavior() {
    switch (mState) {
    case 0:

        if (DecIfAbove0_Short(&mCooldown) != 0)
            break;
        if (mTriggered == 0)
            break;
        if (ApproachAngle(&mPrevAngle.z, 0, OBJ_FL_RING_SPIN_DIV, OBJ_FL_RING_SPIN_MAX_STEP, OBJ_FL_RING_SPIN_MIN_STEP) != 0)
            break;
        mCooldown = OBJ_FL_RING_BEHAVIOR_COOLDOWN_FRAMES;
        mState = 1;
        Sound::PlayBank3(NCS_SE_SCT_VOLCANO, mCamSpacePos);
        break;

    case 1:
        if (DecIfAbove0_Short(&mCooldown) == 0) {
            if (ApproachAngle(&mPrevAngle.z, -DEG(1.40625), OBJ_FL_RING_SPIN_DIV, OBJ_FL_RING_SPIN_MAX_STEP, OBJ_FL_RING_SPIN_MIN_STEP) != 0)
                break;
            mCooldown = OBJ_FL_RING_BEHAVIOR_COOLDOWN_FRAMES;
            mState = 0;
            break;
        }
        if (IsOffScreen(this))
            break;
        if (DecIfAbove0_Byte(&mSpawnGuard) != 0)
            break;
        {
            int v[3];
            daObj_volcanoCannon_c *s;
            v[0] = mPos.x;
            v[1] = mPos.y;
            v[2] = mPos.z;
            v[1] = mPos.y + FX32_CONST(500);
            s = (daObj_volcanoCannon_c *)dActor_c::Spawn(ACTOR_OBJ_VOLCANO_CANNON, 0, *(Vector3 *)v, 0, mAreaId, -1);
            s->mSpawner = this;
            s->mKillPosY = mPos.y;
            mSpawnCount++;
            mSpawnGuard = OBJ_FL_RING_SPAWN_GUARD_FRAMES;
        }
        break;
    }

    mPrevAngle.y += mPrevAngle.z;
    mAngle.y = mPrevAngle.y;

    mMeshCollider.SetClipRadius(FX32_CONST(1920));
    mMeshCollider.SetClipOffsetY(FX32_ONE);
    UpdateModelPosAndRotY();
    if (IsClsnInRange(FX32_CONST(1920), FX32_ONE) != 0)
        UpdateClsnPosAndRot();

    mTriggered = 0;
    return 1;
}

s32 daObjFl_Ring_c::Render() {
    mModel.Render(0);
    return 1;
}

s32 daObjFl_Ring_c::CleanupResources() {
    if (mMeshCollider.IsEnabled())
        mMeshCollider.Disable();

    sFlRingFiles.mModelFile->Release();
    sFlRingFiles.mClsnFile->Release();
    return 1;
}

ModelFile gFlRingModelFile(ASSET_FL_RING_BMD);
ClsnFile gFlRingCollisionFile(ASSET_FL_RING_KCL);

extern "C" SpawnInfo<daObjFl_Ring_c> g_profile_FL_RING = {
    daObjFl_Ring_c_classInit, 71, 279, 0x00000002, 0x00000000, 0x00780000, 0x02000000, 0x00000000};

extern "C" u32 sFlRingClpsBlock[];

daObjFl_Ring_c_Files sFlRingFiles = {
    &gFlRingModelFile,
    &gFlRingCollisionFile,
    (CLPS_Block *)sFlRingClpsBlock,
};
