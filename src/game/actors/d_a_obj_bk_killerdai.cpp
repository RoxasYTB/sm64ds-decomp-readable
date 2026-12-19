//cpp
/* Production translation unit for ov079/daObjBkKillerdai_c.
 * 9 function(s). The Bullet Bill launcher
 * (BK_KILLER_DAI).
 *
 * Behavior fires actor 0xde when none is already out and the player
 * is in front of the barrel. InitResources loads the launcher model
 * and mesh, and leaves the actor dormant on two courses.
 *
 * NAME: _ZTS18daObjBkKillerdai_c is "18daObjBkKillerdai_c" at ov079
 * _ZTS18daObjBkKillerdai_c; _ZTI reads [__si_class_type_info, that string,
 * _ZTI10dBgActor_c]. The tree previously called the class BillBlaster
 * (coined; vtable address only).
 *
 * The out-of-line destructor is the key function, so this TU emits _ZTV/_ZTI/
 * _ZTS. Under `#pragma defer_codegen off` it comes out D1, D0
 * then a D2 the cartridge has no home for (manifest: deadstrip);
 * the same pragma lays .text down in source order, so this file is
 * ROM-ascending, and the classInit factory appends after InitResources.
 *
 * daObjBkKillerdai_c_classInit (historical alias
 * BillBlaster_Spawn) hand-called fBase_c::operator new(804) + the inherited
 * dBgActor_c ctor + this class's vtable store. daObjBkKillerdai_c has no
 * user-declared constructor, so `new daObjBkKillerdai_c()` reproduces the
 * identical sequence.
 *
 * Notes:
 * - Kill stores pos and dustPos memberwise; a Vector3 assignment does not
 *   match. Behavior widens mPos.y through `long long` before the
 *   spawn-height add.
 * - Actor 0xde is the bill, daKlr_c (g_profile_KILLER's id half reads
 *   0xde); Behavior hands it this launcher through daKlr_c::mLauncher.
 * - gSaveBlock (per-level flags) keeps its linker name;
 *   IsStarCollectedInCurLevel
 *   is a shared coined helper, naming belongs at its definition.
 * - Vec3_HorzDist / Vec3_HorzAngle stay local externs: their header copies
 *   live in unrelated leaf headers, not a shared home.
 */

#include "CLPS.h"
#include "Sublevel.h"
#include "decl_common.h"
#include "daObjBkKillerdai_c.h"
#include "daKlr_c.h"
#include "SharedFilePtr.h"
#include "Sound.h"
#include "daPly_c.h"
#include "Particle__System.h"
#include "ParticleIds.h"
#include "SaveBlock.h"
#include "math/CalcLib.h"
#include "sound_data.h"

/* Scale handed to the mesh collider's SetFile: 0x199 / 4096, a little under 0.1. */
#define OBJ_BK_KILLERDAI_CLSN_SCALE 0x199
#define OBJ_BK_KILLERDAI_SPAWN_HEIGHT FX32_CONST(150) /* how far above itself the bullet is spawned */
#define OBJ_BK_KILLERDAI_DORMANT_FLAGS 0x204 /* SaveBlock flags1 bits (unnamed) that leave the launcher dormant in Dire, Dire Docks */

/* Actor IDs, named after the ROM debug name of their profile. */
enum daObjBkKillerdai_c_ActorId {
    ACTOR_KILLER = 222,
};

/* Runtime asset handles, distinct from the NitroFS file IDs. */
enum daObjBkKillerdai_c_AssetId {
    ASSET_KILLER_BODY_BMD = 0x0352,
    ASSET_KILLER_FACE_BMD = 0x0353,
    ASSET_BK_KILLER_DAI_BMD = 0x0597,
    ASSET_BK_KILLER_DAI_KCL = 0x0598
};

/* This TU's statics, in the order the retail initializer
 * builds them: the bill's face and body models (d_a_klr.cpp reads both
 * through externs), then the launcher model and mesh. */
ModelFile gKillerFaceModelFile(ASSET_KILLER_FACE_BMD);
ModelFile gKillerBodyModelFile(ASSET_KILLER_BODY_BMD);
ModelFile gBkKillerDaiModelFile(ASSET_BK_KILLER_DAI_BMD);
ClsnFile gBkKillerDaiCollisionFile(ASSET_BK_KILLER_DAI_KCL);

/* Collision properties: the 'CLPS' tag, the 8-byte stride header with one
 * entry, then the default entries. */
CLPS_Block sBkKillerDaiClpsBlock = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x0001,
    {{CLPS_W0(0, 0, 4, CLPS_NO_VIEW, 8, CLPS_CAMERA_PASS_THROUGH), CLPS_NO_PATH}, CLPS_UNUSED_ENTRY, CLPS_UNUSED_ENTRY},
};

/* Launcher model, mesh, and CLPS block: three pointers. */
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

/* arm9 C helpers with no shared header. */
extern int IsStarCollectedInCurLevel(int starID);

#pragma defer_codegen off

daObjBkKillerdai_c::~daObjBkKillerdai_c() {}

/* dustPos is stored memberwise; a Vector3 assignment does not match. */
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

/* mPos.y is widened through a long long before the spawn-height add; a
 * plain add misses. */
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
