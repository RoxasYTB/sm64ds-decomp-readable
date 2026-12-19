enum d_a_obj_ice_block_AssetId { ASSET_ICE_BLOCK_LL_BMD = 0x045a, ASSET_ICE_BLOCK_LL_KCL = 0x045b };

#include "game/actors/object/ice_block.h"
#include "game/player/player_actor.h"
#include "game/actors/item/power_star.h"
#include "audio/sound_player.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_world.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "nitro/fx/fx_types.h"
#include "engine/math/calc.h"
#include "nitro/fx/fx_coprocessor.h"
#include "audio/sound_ids.h"

#define OBJ_ICE_BLOCK_ICE_BLOCK_LL_POLYGON_ID 0x17
#define OBJ_ICE_BLOCK_PTCL_A 0x77
#define OBJ_ICE_BLOCK_PTCL_B 0x78
#define OBJ_ICE_BLOCK_EMIT_RADIUS 15
#define OBJ_ICE_BLOCK_STAR_ID_PARAM_MASK 15
#define OBJ_ICE_BLOCK_STAR_PARAM_FLAG 0x20

struct KCL_File;
struct CLPS_Block;

extern ClsnFile gIceBlockLlCollisionFile;
extern ModelFile gIceBlockLlModelFile;
extern CLPS_Block gIceBlockClps;

extern "C" {
}
void PlayBank3SoundAtPosition(u32 soundID, const Vector3 *pos);

enum {
    kStarActorID = 0xb2,
    kStarBaseActorID = 0xb4,
    kMeltFrames = 30,
    kShardHeight = 0x96000,
};

daObjIceBlock_c *daObjIceBlock_c_classInit() {
    return new daObjIceBlock_c();
}

s32 daObjIceBlock_c::InitResources() {
    mModel.SetFile(dExtSimpleModel_c::LoadFile(gIceBlockLlModelFile), 1, OBJ_ICE_BLOCK_ICE_BLOCK_LL_POLYGON_ID);
    mCollider.Init(this, FX32_CONST(200), FX32_CONST(300), DCC_CHAR_MOVEMENT | DCC_PLAYER_INTERACT, DCC_EXPLOSION | DCC_FIRE);
    UpdateModelPosAndRotY();
    UpdateClsnPosAndRot();

    KCL_File *kcl = dBgW_Kc::LoadFile(gIceBlockLlCollisionFile);
    mMeshCollider.SetFile(kcl, mClsnMat, FX32_CONST(1.0), mAngle.y, gIceBlockClps);
    mScale = FX32_CONST(1.0);
    return 1;
}

s32 daObjIceBlock_c::Behavior() {
    IsClsnInRangeOnScreen(0, 0);

    if (mMeltTimer != 0) {
        mScale = FX_Div(mMeltTimer << 12, kMeltFrames << 12);

        if (DecIfAbove0_Byte(&mMeltTimer) == 0) {
            dActor_c *star = mContainedActor;
            if (star != 0 && star->actorID == kStarActorID)
                ((daStar_c *)star)->mInIceBlock = 0;
            MarkForDestruction();
        } else {
            Vector3 pos;
            pos.x = mPos.x;
            pos.y = mPos.y;
            pos.z = mPos.z;
            pos.y += FX_MUL(mScale, kShardHeight);

            mParticleHandle1 =
                Particle::System::New(mParticleHandle1, OBJ_ICE_BLOCK_PTCL_A, pos.x, pos.y, pos.z, 0, 0);
            mParticleHandle2 =
                Particle::System::New(mParticleHandle2, OBJ_ICE_BLOCK_PTCL_B, pos.x, pos.y, pos.z, 0, 0);

            u32 handle = mParticleHandle1;
            if (handle != 0) {
                Particle::System *sys = Particle::System::FromUniqueID(handle);
                if (sys != 0)
                    sys->emitRadius = mScale * OBJ_ICE_BLOCK_EMIT_RADIUS;
            }
            handle = mParticleHandle2;
            if (handle != 0) {
                Particle::System *sys = Particle::System::FromUniqueID(handle);
                if (sys != 0)
                    sys->emitRadius = mScale * OBJ_ICE_BLOCK_EMIT_RADIUS;
            }
        }
        return 1;
    }

    if (mCollider.otherOwner != 0) {
        if (mCollider.hitFlags & DCC_FIRE) {
            mMeltTimer = kMeltFrames;
            PlayBank3SoundAtPosition(NCS_SE_ICEBLOCK_MELT, &mCamSpacePos);
            ReleaseStar();
        }
        if (mCollider.hitFlags & DCC_EXPLOSION)
            Kill();
    }

    mCollider.Clear();
    mCollider.Update();
    return 1;
}

s32 daObjIceBlock_c::Render() {
    Vector3 scale;
    scale.x = mScale;
    scale.y = mScale;
    scale.z = mScale;
    mModel.Render(&scale);
    return 1;
}

s32 daObjIceBlock_c::CleanupResources() {
    if (mMeshCollider.IsEnabled())
        mMeshCollider.Disable();
    gIceBlockLlModelFile.Release();
    gIceBlockLlCollisionFile.Release();
    return 1;
}

void daObjIceBlock_c::Kill() {
    Vector3 pos;
    Vector3 dustPos;
    Sound::PlayBank3(NCS_SE_SCT_BLOCK_BURST, mCamSpacePos);
    int x = mPos.x;
    int y = mPos.y + kShardHeight;
    int z = mPos.z;
    pos.x = x;
    pos.y = y;
    pos.z = z;
    Particle::System::NewSimple(kPtclIceBreakA, pos.x, pos.y, pos.z);
    Particle::System::NewSimple(kPtclIceBreakB, pos.x, pos.y, pos.z);
    Particle::System::NewSimple(kPtclIceBreakC, pos.x, pos.y, pos.z);
    dustPos.x = pos.x;
    dustPos.y = pos.y;
    dustPos.z = pos.z;
    PoofDustAt(dustPos);
    ReleaseStar();
    MarkForDestruction();
}

void daObjIceBlock_c::OnHitByMegaChar(daPly_c &player) {
    player.IncMegaKillCount();
    Kill();
}

void daObjIceBlock_c::ReleaseStar() {
    dActor_c *star = mContainedActor;
    if (star == 0)
        return;
    if (star->actorID != kStarActorID)
        return;

    Vector3 pos;
    Vector3 *starPos = &star->mPos;
    u32 param1 = star->param1;
    pos.x = starPos->x;
    pos.y = starPos->y;
    pos.z = starPos->z;

    Vector3_16 rot = mContainedActor->mAngle;

    mContainedActor->MarkForDestruction();

    u32 spawnParam = (u8)(param1 & OBJ_ICE_BLOCK_STAR_ID_PARAM_MASK) | OBJ_ICE_BLOCK_STAR_PARAM_FLAG;
    dActor_c::Spawn(kStarBaseActorID, spawnParam, pos, &rot, mAreaId, -1);
    mContainedActor = dActor_c::Spawn(kStarActorID, spawnParam, pos, &rot, mAreaId, -1);
    mFlags |= ACTOR_UPDATE_MASK_STAR_CUTSCENE;
}

ModelFile gIceBlockLlModelFile(ASSET_ICE_BLOCK_LL_BMD);
ClsnFile gIceBlockLlCollisionFile(ASSET_ICE_BLOCK_LL_KCL);

u32 sIceBlockBssTail[2];
