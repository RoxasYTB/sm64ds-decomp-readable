enum daObjBk_Kabe_c_AssetId {
    ASSET_BK_KABE00_BMD = 0x0593,
    ASSET_BK_KABE00_KCL = 0x0594,
    ASSET_BK_KABE01_BMD = 0x0595,
    ASSET_BK_KABE01_KCL = 0x0596
};

#include "game/actors/object/fortress_wall.h"
#include "audio/sound_player.h"
#include "engine/file/shared_file_ref.h"
#include "engine/particle/particle_engine.h"

struct KabeFiles {
    SharedFilePtr *model;
    SharedFilePtr *kcl;
    CLPS_Block *clps;
};

extern ModelFile gBkKabe00ModelFile;
extern ClsnFile gBkKabe00CollisionFile;
extern ModelFile gBkKabe01ModelFile;
extern ClsnFile gBkKabe01CollisionFile;
extern char sBkKabe00ClpsBlock;
extern char sBkKabe01ClpsBlock;
KabeFiles sBkKabeFiles[2] = {
    {&gBkKabe00ModelFile, &gBkKabe00CollisionFile, (CLPS_Block *)&sBkKabe00ClpsBlock},
    {&gBkKabe01ModelFile, &gBkKabe01CollisionFile, (CLPS_Block *)&sBkKabe01ClpsBlock},
};

enum {
    kBreakableActor = 0x30,
    kStarActor = 0xb2,
    kStarSpawnFlags = 0x40,
    kStarPopY = 0xc8000,
    kBreakParticle = 0x121,
    kBreakSound = 0xf,
    kClsnRange = 0x240000,
    kMeshScale = 0x199
};

#pragma defer_codegen off

daObjBk_Kabe_c::~daObjBk_Kabe_c() {}

static inline int IsActorID(dActor_c *actor, int id) {
    return actor->actorID == id;
}

void daObjBk_Kabe_c::Kill() {
    Sound::PlayBank3(kBreakSound, mCamSpacePos);
    Particle::System::NewSimple(kBreakParticle, mPos.x, mPos.y, mPos.z);
    if (IsActorID(this, kBreakableActor)) {
        mBroken = 1;
        return;
    }
    MarkForDestruction();
}

void daObjBk_Kabe_c::OnHitByCannonBlastedChar(dActor_c &other) {
    Kill();
}

int daObjBk_Kabe_c::CleanupResources() {
    if (mMeshCollider.IsEnabled())
        mMeshCollider.Disable();
    sBkKabeFiles[mVariant].model->Release();
    sBkKabeFiles[mVariant].kcl->Release();
    return 1;
}

int daObjBk_Kabe_c::Render() {
    if (mBroken)
        return 1;
    mModel.Render(0);
    return 1;
}

int daObjBk_Kabe_c::Behavior() {
    if (IsActorID(this, kBreakableActor) && mBroken) {
        if (mMeshCollider.IsEnabled())
            mMeshCollider.Disable();
        if (Sound::PlaySecretSound(this, &mBreakSoundState)) {
            Vector3 pos;
            pos.x = mPos.x;
            pos.y = mPos.y;
            pos.z = mPos.z;
            pos.y += kStarPopY;
            dActor_c::Spawn(kStarActor, mStarId | kStarSpawnFlags, pos, 0, mAreaId, -1);
            MarkForDestruction();
        }
        return 1;
    }
    mMeshCollider.SetClipRadius(kClsnRange);
    IsClsnInRange(kClsnRange, 0);
    return 1;
}

int daObjBk_Kabe_c::InitResources() {
    int isBreakable = actorID == kBreakableActor;
    if (isBreakable) {
        mVariant = 0;
        mStarId = param1;
        if (mStarId == STAR_ID_NONE)
            mStarId = 0;
    } else {
        mVariant = 1;
    }
    int idx = mVariant;
    BMD_File *mdl = dExtSimpleModel_c::LoadFile(*sBkKabeFiles[idx].model);
    mModel.SetFile(mdl, 1, -1);
    UpdateModelPosAndRotY();
    UpdateClsnPosAndRot();
    int idx2 = mVariant;
    KCL_File *kcl = dBgW_Kc::LoadFile(*sBkKabeFiles[idx2].kcl);
    mMeshCollider.SetFile(kcl, mClsnMat, kMeshScale, mAngle.y, *(sBkKabeFiles[idx2].clps));
    return 1;
}

daObjBk_Kabe_c *daObjBk_Kabe_c_classInit_BK_KABE01() {
    return new daObjBk_Kabe_c();
}

daObjBk_Kabe_c *daObjBk_Kabe_c_classInit_BK_KABE00() {
    return new daObjBk_Kabe_c();
}

ModelFile gBkKabe00ModelFile(ASSET_BK_KABE00_BMD);
ClsnFile gBkKabe00CollisionFile(ASSET_BK_KABE00_KCL);
ModelFile gBkKabe01ModelFile(ASSET_BK_KABE01_BMD);
ClsnFile gBkKabe01CollisionFile(ASSET_BK_KABE01_KCL);

u8 sBkKabeBssTail[0x10];
