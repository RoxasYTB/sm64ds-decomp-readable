#include "engine/collision/surface_params.h"
#include "game/stage/area_ids.h"
#include "game/game_decls.h"
#include "game/actors/enemy/bill_blaster.h"
#include "game/actors/enemy/bullet_bill.h"
#include "engine/file/shared_file_ref.h"
#include "audio/sound_player.h"
#include "game/player/player_actor.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "engine/save/save_section.h"
#include "engine/math/calc.h"
#include "audio/sound_ids.h"

#define OBJ_BK_KILLERDAI_CLSN_SCALE 0x199
#define OBJ_BK_KILLERDAI_SPAWN_HEIGHT FX32_CONST(150)
#define OBJ_BK_KILLERDAI_DORMANT_FLAGS 0x204

enum daObjBkKillerdai_c_ActorId {
    ACTOR_KILLER = 222,
};

enum daObjBkKillerdai_c_AssetId {
    ASSET_KILLER_BODY_BMD = 0x0352,
    ASSET_KILLER_FACE_BMD = 0x0353,
    ASSET_BK_KILLER_DAI_BMD = 0x0597,
    ASSET_BK_KILLER_DAI_KCL = 0x0598
};

ModelFile gKillerFaceModelFile(ASSET_KILLER_FACE_BMD);
ModelFile gKillerBodyModelFile(ASSET_KILLER_BODY_BMD);
ModelFile gBkKillerDaiModelFile(ASSET_BK_KILLER_DAI_BMD);
ClsnFile gBkKillerDaiCollisionFile(ASSET_BK_KILLER_DAI_KCL);

CLPS_Block sBkKillerDaiClpsBlock = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x0001,
    {{CLPS_W0(0, 0, 4, CLPS_NO_VIEW, 8, CLPS_CAMERA_PASS_THROUGH), CLPS_NO_PATH}, CLPS_UNUSED_ENTRY, CLPS_UNUSED_ENTRY},
};

struct BkKillerFiles {
    SharedFilePtr *model;
    SharedFilePtr *collision;
    CLPS_Block *clps;
};
BkKillerFiles sBkKillerDaiFiles = {
    &gBkKillerDaiModelFile,
    &gBkKillerDaiCollisionFile,
    &sBkKillerDaiClpsBlock,
};

extern s8 gCurrentSublevel;
extern u8 gCurrentStarId;

extern int IsStarCollectedInCurLevel(int starID);

#pragma defer_codegen off

daObjBkKillerdai_c::~daObjBkKillerdai_c() {}

void daObjBkKillerdai_c::Kill() {
    Vector3 pos;
    Vector3 dustPos;
    fx32 x = mPos.x;
    fx32 y = mPos.y + FX32_CONST(150);
    fx32 z = mPos.z;
    pos.x = x;
    pos.y = y;
    pos.z = z;
    Particle::System::NewSimple(kPtclKillerDaiBreak, pos.x, pos.y, pos.z);
    dustPos.x = pos.x;
    dustPos.y = pos.y;
    dustPos.z = pos.z;
    PoofDustAt(dustPos);
    Sound::PlayBank3(NCS_SE_SCT_WALLCRASH, mCamSpacePos);
    MarkForDestruction();
}

void daObjBkKillerdai_c::OnHitByMegaChar(daPly_c &player) {
    player.IncMegaKillCount();
    KillByMegaChar(player);
    mAngle.y = mPrevAngle.y;
}

s32 daObjBkKillerdai_c::CleanupResources() {
    if (mMeshCollider.IsEnabled())
        mMeshCollider.Disable();
    sBkKillerDaiFiles.model->Release();
    sBkKillerDaiFiles.collision->Release();
    gKillerBodyModelFile.Release();
    gKillerFaceModelFile.Release();
    return 1;
}

s32 daObjBkKillerdai_c::Render() {
    mModel.Render(0);
    return 1;
}

s32 daObjBkKillerdai_c::Behavior() {
    if (UpdateKillByMegaChar(DEG(45), 0, 0, FX32_CONST(200)))
        return 1;
    if (!dActor_c::FindWithID(mSpawnedUniqueID)) {
        daPly_c *player = ClosestPlayer();
        int dist = Vec3_HorzDist(&mPos, &player->mPos);
        s16 ang = Vec3_HorzAngle(&mPos, &player->mPos);
        if (AngleDiff(ang, mAngle.y) < DEG(45) && dist > FX32_CONST(800.0) && dist < FX32_CONST(1500)) {
            long long yll = mPos.y;
            int z = mPos.z;
            int x = mPos.x;
            int y = (int)yll + OBJ_BK_KILLERDAI_SPAWN_HEIGHT;
            Vector3 pos;
            pos.x = x;
            pos.z = z;
            pos.y = y;
            dActor_c *spawned = dActor_c::Spawn(ACTOR_KILLER, 0, pos, &mAngle, mAreaId, -1);
            mSpawnedUniqueID = spawned->uniqueID;
            static_cast<daKlr_c *>(spawned)->mLauncher = this;
        }
    }
    IsClsnInRange(0, 0);
    return 1;
}

s32 daObjBkKillerdai_c::InitResources() {
    void *file;
    s8 course;

    dExtSimpleModel_c::LoadFile(gKillerBodyModelFile);
    dExtSimpleModel_c::LoadFile(gKillerFaceModelFile);
    file = dExtSimpleModel_c::LoadFile(*sBkKillerDaiFiles.model);
    mModel.SetFile((BMD_File *)file, 1, -1);
    UpdateModelPosAndRotY();
    UpdateClsnPosAndRot();
    file = dBgW_Kc::LoadFile(*sBkKillerDaiFiles.collision);
    mMeshCollider.SetFile((KCL_File *)(file), mClsnMat, OBJ_BK_KILLERDAI_CLSN_SCALE, mAngle.y, *sBkKillerDaiFiles.clps);

    mSpawnedUniqueID = 0;

    course = gCurrentSublevel;
    if (course == SUBLEVEL_WATER_LAND) {
        if (gSaveBlock.file.flags1 & OBJ_BK_KILLERDAI_DORMANT_FLAGS)
            return 0;
    }
    if (course == SUBLEVEL_BATTAN_KING_MAP) {
        if (gCurrentStarId == 1 || IsStarCollectedInCurLevel(1) == 0) {
            if (mPos.y >= FX32_CONST(3500))
                return 0;
        }
    }
    return 1;
}

daObjBkKillerdai_c *daObjBkKillerdai_c_classInit() {
    return new daObjBkKillerdai_c();
}
