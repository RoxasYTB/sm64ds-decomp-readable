//cpp
/**
 * Ice block (profile ICE_BLOCK_LL), with a Power Star frozen inside.
 *
 * Fire melts it: the block shrinks over 30 frames under a pair of recycled
 * particle systems and is gone. An explosion or a mega character shatters it
 * instead (Kill). Either way the star is let go through
 * ReleaseStar, which destroys the frozen daStar_c (actor 0xb2) and
 * respawns it free-standing, with a daStarBase_c (actor 0xb4) beside it.
 *
 * daObjIceBlock_c_classInit is reconstructed (RTTI daObjIceBlock_c,
 * ICE_BLOCK_LL registry). Retail does not store that spelling.
 * Historical alias: IceBlock_Spawn.
 *
 * The ROM carries _ZTS15daObjIceBlock_c, _ZTI15daObjIceBlock_c and
 * _ZTV15daObjIceBlock_c. InitResources is the key function (the
 * first non-inline virtual), and the destructors come out D1 then D0.
 *
 * FUNCTION ORDER IS THE REVERSE OF THE ROM'S -- mwccarm emits one .text
 * section per function in the reverse of source order.
 *
 * Notes:
 * - gIceBlockClps is the CLPS block, in ov002 data this TU does not
 *   own.
 * - daStar_c's mInIceBlock (written when the star is let go) lives on another
 *   class's header, which has not named it yet.
 */

/* Runtime asset handles resolved through the overlay 0 file table. */
enum d_a_obj_ice_block_AssetId { ASSET_ICE_BLOCK_LL_BMD = 0x045a, ASSET_ICE_BLOCK_LL_KCL = 0x045b };

#include "daObjIceBlock_c.h"
#include "daPly_c.h"
#include "daStar_c.h"
#include "Sound.h"
#include "SharedFilePtr.h"
#include "dBgW.h"
#include "Particle__System.h"
#include "ParticleIds.h"
#include "nitro/fx/fx.h"
#include "math/CalcLib.h"
#include "nitro/fx/fx_cp.h"
#include "sound_data.h"

/* The last argument of each model's SetFile. */
#define OBJ_ICE_BLOCK_ICE_BLOCK_LL_POLYGON_ID 0x17 /* SetFile: the model's polygon ID */
#define OBJ_ICE_BLOCK_PTCL_A 0x77 /* looping effect pair kept at the block */
#define OBJ_ICE_BLOCK_PTCL_B 0x78
#define OBJ_ICE_BLOCK_EMIT_RADIUS 15 /* emitRadius, units per unit of mScale */
#define OBJ_ICE_BLOCK_STAR_ID_PARAM_MASK 15 /* param1's low nibble: the star inside */
#define OBJ_ICE_BLOCK_STAR_PARAM_FLAG 0x20 /* or-ed into the spawnParam of the freed star and its marker */

struct KCL_File;
struct CLPS_Block;

/* Defined at the end of this file so the constructors do not enter .text. */
extern ClsnFile gIceBlockLlCollisionFile;  /* the KCL */
extern ModelFile gIceBlockLlModelFile; /* the BMD */
extern CLPS_Block gIceBlockClps;

extern "C" {
/* local extern: arm9 sound helper, no header declares it. */
}
void PlayBank3SoundAtPosition(u32 soundID, const Vector3 *pos);

enum {
    kStarActorID = 0xb2,
    kStarBaseActorID = 0xb4,
    kMeltFrames = 30,
    kShardHeight = 0x96000, /* 150.0 */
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
        if (mCollider.hitFlags & DCC_FIRE) { /* fire: start melting */
            mMeltTimer = kMeltFrames;
            PlayBank3SoundAtPosition(NCS_SE_ICEBLOCK_MELT, &mCamSpacePos);
            ReleaseStar();
        }
        if (mCollider.hitFlags & DCC_EXPLOSION) /* explosion: shatter */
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

/* vtable slot 31, dBgActor_c's own Kill overridden. Unlike the rest of the
 * family this one plays its sound FIRST, and it throws three shatter
 * particles -- 0x74, 0x75, 0x76 -- at one point 150.0 above itself.
 *
 * The second Vector3 is memberwise on purpose: Vector3 declares a destructor
 * (types.h), so a whole-object assignment compiles to an ldm/stm pair, four
 * instructions where the ROM has six. */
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

/* Let the frozen star go: destroy it and respawn it free-standing at the
 * same place and angle, with its star base beside it.
 *
 * The position is read through a Vector3 pointer (the ROM forms star + 0x5c
 * once and loads off it), and the angle is one Vector3_16 struct copy -- three
 * ldrh/strh pairs, where member-by-member s16 reads come out as ldrsh. */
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

/* NOT WRITTEN HERE ON PURPOSE. The inline destructor in the header
   emits D1 then D0 -- the cartridge's order -- and no D2. */

/* Source order is construction order: model file 1114, collision file 1115.
 * __sinit_d_a_obj_ice_block.cpp emits both constructions and registers the
 * destructors; the registration nodes are compiler temporaries. */
ModelFile gIceBlockLlModelFile(ASSET_ICE_BLOCK_LL_BMD);
ClsnFile gIceBlockLlCollisionFile(ASSET_ICE_BLOCK_LL_KCL);

/* Two words of section-tail storage no function reads; the ROM keeps them
 * inside this TU's .bss run. */
u32 sIceBlockBssTail[2];
