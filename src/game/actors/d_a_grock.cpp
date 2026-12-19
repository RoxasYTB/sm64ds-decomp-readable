//cpp
/* daGrock_c -- Hazy Maze Cave rolling rock (GORO_ROCK 221), ov021.
 *
 * param1's low nibble is the kind. 0 and 1 are invisible spawners: a rock
 * is born only while the player is farther than 1500.0, faster inside
 * 6000.0 than beyond it. Kind 1's fifth rock is the star rock. 2 rolls,
 * 3 rolls with a star, 4 is placed still and uses a wider cylinder. The
 * next nibble is the star index. Spawned rocks are actor 0xdd, this class.
 * 0xbf is the player.
 *
 * The travel heading lives in mPrevAngle.y. Lateral velocity is mSpeed.x /
 * mSpeed.z around mSpeed.y.
 * The rolling sound handle (mRollSoundID) and the rolling dust handle
 * (mDustParticleID) are renewed every frame the rock rolls. A star rock
 * keeps its spawner's uniqueID in mSpawnerID and clears the spawner's
 * mStarRockOut when it falls. mTrackStarID is the signed TrackStar slot,
 * mStarID the star index (0xff when there is none).
 *
 * Notes (measured spellings that do not match):
 * - SpawnStar: one UntrackAndSpawnStar with a chosen mode size-DIFFs
 *   (999 words). The two call sites, mode 2 and mode 4, match.
 * - HandleMeshCollision: the wall angle is held in a short so
 *   GetSubtraction gets it without a re-extension.
 */

/* Runtime asset handles resolved through the overlay 0 file table. */
enum daGrock_c_AssetId { ASSET_CV_GORO_ROCK_BMD = 0x05d4 };

#pragma defer_codegen off

#include "SpawnInfo.h"
#include "decl_common.h"
#include "daGrock_c.h"
#include "daPly_c.h"
#include "Sound.h"
#include "dBgPi.h"
#include "dBgCh_Actr.h"
#include "SharedFilePtr.h"
#include "Particle__System.h"
#include "ParticleIds.h"
#include "math/CalcLib.h"
#include "math/MtxStack.h"
#include "cstd.h"
#include "nitro/fx/fx.h"
#include "nitro/fx/fx_trig.h"
#include "LevelRng.h"
#include "sound_data.h"
#include "enemy_death_ids.h"

/* Actor ids, from symbols/actor_debug_names.tsv. */
#define ACTOR_PLAYER 191
#define ACTOR_GORO_ROCK 221

#define GROCK_STAR_SPAWN_STILL 2 /* howToSpawnStar for a still rock */
#define GROCK_STAR_SPAWN_ROLLING 4 /* howToSpawnStar for the others */
#define GROCK_STAR_MARKER 2 /* markerType */
#define GROCK_POS_SHIFT 3
#define GROCK_SHADOW_ALPHA 0xf
#define GROCK_SINK_DEPTH 0x12c /* the surface normal times this offsets the particle position */
#define GROCK_SLOPE_PUSH 5
#define GROCK_MAX_SPEED 0x22 /* 34 units a frame, the cap above */
#define GROCK_LAUNCH_SPEED 0x1e /* 30 units a frame, mHorzSpeed's initial value */
#define GROCK_ROLL_PER_SPEED 0x43
#define GROCK_SPAWN_TIME_NEAR 112 /* frames between spawns when closer than 6000 units */
#define GROCK_SPAWN_TIME_FAR 224
#define GROCK_SPAWN_YAW_JITTER 0xc00
#define GROCK_STAR_SPAWN_COUNT 5
#define GROCK_PARAM_MASK 0xf /* param1 nibbles: kind (bits 0-3), star id (bits 8-11) */

/* Kind in param1's low nibble. */
enum {
    kGrockSpawner = 0,
    kGrockStarSpawner = 1,
    kGrockRolling = 2,
    kGrockStar = 3,
    kGrockStill = 4
};

/* arm9 C helper with no shared header. PlayBank3SoundAtPosition has the same body as
 * Sound::PlayBank3; the ROM calls this copy. */

extern void PlayBank3SoundAtPosition(unsigned int id, const Vector3 *pos);

/* The GORO_ROCK model handle, constructed with file ID 1492 by the
 * compiler's __sinit_d_a_grock.cpp at overlay load. */
extern ModelFile gCvGoroRockModelFile;

/* D1 stores this vtable, destroys the members in reverse declaration order,
 * then dEnemyBase_c::~dEnemyBase_c. D0 adds dEnemyBase_c's operator delete. */
daGrock_c::~daGrock_c() {}

s32 daGrock_c::OnAimedAtWithEgg() {
    return 0;
}

/* Retire the marker and spawn the star. Still rocks pass spawn mode 2;
 * rolling rocks pass 4. No star (index 0xff) does nothing. */
void daGrock_c::SpawnStar() {
    if (mStarID == STAR_ID_NONE)
        return;
    if (mType == kGrockStill) {
        UntrackAndSpawnStar(mTrackStarID, mStarID, mPos, GROCK_STAR_SPAWN_STILL);
    } else {
        UntrackAndSpawnStar(mTrackStarID, mStarID, mPos, GROCK_STAR_SPAWN_ROLLING);
    }
}

/* Shift the position down 3, build the scratch matrix, keep the unrotated
 * copy in mShadowMtx for the shadow, then rotate it into the model. */
void daGrock_c::UpdateModelTransform() {
    Vector3 shifted;

    Vec3_Asr(&shifted, &mPos, GROCK_POS_SHIFT);
    Matrix4x3_FromTranslation(&gScratchMtx, shifted.x, shifted.y, shifted.z);
    mShadowMtx = gScratchMtx;
    Matrix4x3_ApplyInPlaceToRotationXYZExt(&gScratchMtx, mAngle.x, mAngle.y, mAngle.z);
    mModel.mat4x3 = gScratchMtx;
    DropShadowRadHeight(mShadowModel, mShadowMtx, FX32_CONST(500), FX32_CONST(500), GROCK_SHADOW_ALPHA);
}

/* Cylinder hit. Mega always breaks the rock. Punch/kick/breakdance/slide
 * (0x3c0) breaks it only for character 2 (Wario; SaveData's unlock bit 2)
 * and otherwise just plays the bonk. A still rock never hurts the player. */
void daGrock_c::HandleCylinderHit() {
    dActor_c *other;
    u32 hit;
    int isPlayer;

    if (mdCcAcPos_c.otherOwner == 0)
        return;
    other = dActor_c::FindWithID(mdCcAcPos_c.otherOwner);
    if (other == 0)
        return;

    hit = mdCcAcPos_c.hitFlags;
    if ((hit & DCC_MEGA_CHARACTER) != 0) {
        PlayBank3SoundAtPosition(NCS_SE_SCT_ROCK_BURST, &mCamSpacePos);
        ((daPly_c *)other)->IncMegaKillCount();
        TriplePoofDust();
        Particle::System::NewSimple(kPtclBigSteelieBreak, mPos.x, mPos.y, mPos.z);
        SpawnStar();
        MarkForDestruction();
        return;
    }

    isPlayer = (other->actorID == ACTOR_PLAYER);
    if (isPlayer == 0)
        return;
    if (((daPly_c *)other)->mIsVanish != 0)
        return;

    if ((hit & (DCC_PUNCH | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK)) != 0) {
        if (other->param1 == PLAYER_CHAR_WARIO) {
            PlayBank3SoundAtPosition(NCS_SE_SCT_ROCK_BURST, &mCamSpacePos);
            MarkForDestruction();
            TriplePoofDust();
            Particle::System::NewSimple(kPtclBigSteelieBreak, mPos.x, mPos.y, mPos.z);
            SpawnStar();
            return;
        }
        Sound::PlayBank0(NCS_SE_PT_ENEMY_HIT, mCamSpacePos);
        return;
    }

    if (mType == kGrockStill)
        return;
    {
        Vector3 pos;
        pos.x = mPos.x;
        pos.y = mPos.y;
        pos.z = mPos.z;
        ((daPly_c *)other)->Hurt(pos, 3, FX32_CONST(12), 1, 0, 1); /* second argument: hurt strength, above 1 plays the damage voice */
    }
}

/* Floor: bounce, dust, and steer the lateral velocity along the normal,
 * then cap it. Wall: reflect the heading when the approach is steep. */
void daGrock_c::HandleMeshCollision() {
    Vector3 normal;
    Vector3 pos;
    Vector3 wallNormal;
    dBgPi *hit;

    dBgCh_Actr_UpdateContinuous_Veneer(&mWithMeshClsn);
    if (mWithMeshClsn.IsOnGround() != 0) {
        hit = mWithMeshClsn.GetFloorResult();
        hit->surface.CopyNormalTo(normal);

        pos = mPos;
        pos.x -= normal.x * GROCK_SINK_DEPTH;
        pos.y -= normal.y * GROCK_SINK_DEPTH;
        pos.z -= normal.z * GROCK_SINK_DEPTH;

        if (mWithMeshClsn.JustHitGround() != 0) {
            if (mSpeed.y < (mVertAccel << 1) && normal.y >= FX32_CONST(0.75))
                mSpeed.y = -mSpeed.y * 6 / 10 /* keeps 60 percent of the fall speed */;
            pos.y += FX32_CONST(60);
            Particle::System::NewSimple(kPtclBigSteelieBounce, pos.x, pos.y, pos.z);
            PlayBank3SoundAt(NCS_SE_SCT_ROCKBOUND, &mCamSpacePos);
        } else {
            mDustParticleID = Particle::System::New(mDustParticleID, kPtclBigSteelieRollDust, pos.x,
                                                    pos.y, pos.z, 0, 0);
            mRollSoundID = Sound::PlayLong(mRollSoundID, NCS_SEQARC_SCENE, NCS_SE_SCL_ROCKROLL, mCamSpacePos, 0);
        }
        mSpeed.x += normal.x * GROCK_SLOPE_PUSH;
        mSpeed.z += normal.z * GROCK_SLOPE_PUSH;
        mHorzSpeed = Vec3_HorzLen(&mSpeed);
        mPrevAngle.y = cstd::atan2(mSpeed.x, mSpeed.z);
        if (mHorzSpeed >= FX32_CONST(34)) {
            mHorzSpeed = FX32_CONST(34);
            mSpeed.x = FX_SinIdx((u16)mPrevAngle.y >> 4) * GROCK_MAX_SPEED;
            mSpeed.z = FX_CosIdx((u16)mPrevAngle.y >> 4) * GROCK_MAX_SPEED;
        }
    }

    if (mWithMeshClsn.IsOnWall() == 0)
        return;

    hit = mWithMeshClsn.GetWallResult();
    hit->surface.CopyNormalTo(wallNormal);
    {
        short wallAngle = cstd::atan2(wallNormal.x, wallNormal.z);
        if (GetSubtraction(mPrevAngle.y, wallAngle) <= DEG(22.5))
            return;
        mPrevAngle.y = ReflectAngle(wallNormal.x, wallNormal.z, mPrevAngle.y);
        UpdatePosWithHorzSpeedAndAng();
    }
}

/* Gravity, clamped at the terminal velocity, then step by the velocity. */
void daGrock_c::ApplyGravityAndMove() {
    int sum = mSpeed.y + mVertAccel;
    int clamped = mTerminalVelocity;

    if (sum >= clamped)
        clamped = sum;
    mSpeed.y = clamped;
    VEC_Add(&mPos, &mSpeed, &mPos);
}

int daGrock_c::CleanupResources() {
    gCvGoroRockModelFile.Release();
    return 1;
}

int daGrock_c::Render() {
    if (mType >= kGrockRolling)
        mModel.Render(0);
    return 1;
}

int daGrock_c::Behavior() {
    if (mType >= kGrockRolling) {
        MakeVanishLuigiWorkByPtr(&mdCcAcPos_c);
        HandleCylinderHit();
        if (mDeathState == ENEMY_DEATH_INVINCIBLE_CHAR)
            return 1;

        if (mType != kGrockStill) {
            s16 *roll;

            ApplyGravityAndMove();
            roll = &mAngle.x;
            *roll = (s16)(*roll + (mHorzSpeed >> 12) * GROCK_ROLL_PER_SPEED);
            mAngle.y = mPrevAngle.y;
            HandleMeshCollision();
        }
        UpdateModelTransform();
        mdCcAcPos_c.Clear();

        if (mPos.z >= -FX32_CONST(6100)) {
            Vector3 offset;
            offset.x = 0;
            offset.y = -FX32_CONST(325);
            offset.z = 0;
            mdCcAcPos_c.SetPosRelativeToActor(offset);
        } else {
            Vector3 offset;
            offset.x = 0;
            offset.y = -FX32_CONST(225);
            offset.z = 0;
            mdCcAcPos_c.SetPosRelativeToActor(offset);
        }
        mdCcAcPos_c.dCc_c::Update();

        if (mType != kGrockStill) {
            if (mPos.y < -FX32_CONST(1000)) {
                daGrock_c *spawner;

                MarkForDestruction();
                if (mSpawnerID != 0) {
                    spawner = (daGrock_c *)dActor_c::FindWithID(mSpawnerID);
                    if (spawner)
                        spawner->mStarRockOut = 0;
                }
                UntrackStar(mTrackStarID);
                TriplePoofDust();
                Particle::System::NewSimple(kPtclBigSteelieBreak, mPos.x, mPos.y, mPos.z);
                PlayBank3SoundAtPosition(NCS_SE_SCT_ROCK_BURST, &mCamSpacePos);
            }
        }
    } else {
        int dist = DistToCPlayer();
        if (dist > FX32_CONST(1500)) {
            u32 threshold = (dist < FX32_CONST(6000)) ? GROCK_SPAWN_TIME_NEAR : GROCK_SPAWN_TIME_FAR;
            if (mStateTimer >= threshold) {
                u32 rnd;

                mSpawnCount++;
                mStateTimer = 0;
                Vector3_16 rot = mPrevAngle;
                rnd = RandomIntInternal(&gActorRng.value);
                rot.y = rot.y + (rnd >> 16) % GROCK_SPAWN_YAW_JITTER;
                if (mType == kGrockStarSpawner && mSpawnCount >= GROCK_STAR_SPAWN_COUNT && mStarRockOut == 0) {
                    daGrock_c *child;

                    mStarRockOut = 1;
                    child = (daGrock_c *)dActor_c::Spawn(ACTOR_GORO_ROCK, (mStarID << 8) | kGrockStar, mPos,
                                                         &rot, mAreaId, -1);
                    mSpawnCount = 0;
                    if (child)
                        child->mSpawnerID = uniqueID;
                } else {
                    dActor_c::Spawn(ACTOR_GORO_ROCK, kGrockRolling, mPos, &rot, mAreaId, -1);
                }
            }
        }
        mStateTimer++;
    }
    return 1;
}

int daGrock_c::InitResources() {

    mType = (u8)(param1 & GROCK_PARAM_MASK);
    mStarID = STAR_ID_NONE;
    mTrackStarID = -1;
    mSpawnCount = 0;

    dExtSimpleModel_c::LoadFile(gCvGoroRockModelFile);

    if (mType >= kGrockRolling) {
        if (mModel.SetFile((BMD_File *)gCvGoroRockModelFile.filePtr, 1, 1) == 0)
            return 0;
        if (mShadowModel.InitCylinder() == 0)
            return 0;

        mWithMeshClsn.Init(this, FX32_CONST(300), 0, 0, 0);
        mWithMeshClsn.SetLimMovFlag();
        mRollSoundID = 0;

        if (mType == kGrockStill) {
            Vector3 offset;
            mStarID = (u8)((param1 >> 8) & GROCK_PARAM_MASK);
            offset.x = 0;
            offset.y = 0;
            offset.z = 0;
            mdCcAcPos_c.Init(this, offset, FX32_CONST(270), FX32_CONST(550), DCC_CHAR_PROJECTILE | DCC_ENEMY, DCC_PUNCH | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK);
        } else {
            Vector3 offset;
            offset.x = 0;
            offset.y = 0;
            offset.z = 0;
            mdCcAcPos_c.Init(this, offset, FX32_CONST(243), FX32_CONST(550), DCC_CHAR_PROJECTILE | DCC_ENEMY, DCC_PUNCH | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK);

            if (mType == kGrockStar)
                mStarID = (u8)((param1 >> 8) & GROCK_PARAM_MASK);
            mVertAccel = -FX32_CONST(4);
            mTerminalVelocity = -FX32_CONST(40);
            mHorzSpeed = FX32_CONST(30);
            mSpeed.x = FX_SinIdx((u16)mPrevAngle.y >> 4) * GROCK_LAUNCH_SPEED;
            mSpeed.z = FX_CosIdx((u16)mPrevAngle.y >> 4) * GROCK_LAUNCH_SPEED;
        }
    } else if (mType == kGrockStarSpawner) {
        mStarID = (u8)((param1 >> 8) & GROCK_PARAM_MASK);
    }

    if (mType != kGrockStarSpawner && mStarID != STAR_ID_NONE)
        mTrackStarID = TrackStar(mStarID, GROCK_STAR_MARKER);
    mDustParticleID = 0;
    mDeathState = ENEMY_DEATH_NONE;
    mSpawnerID = 0;
    mStarRockOut = 0;
    return 1;
}

daGrock_c *daGrock_c_classInit() {
    return new daGrock_c();
}

/* File-scope model handle. __sinit_d_a_grock.cpp emits the construction
 * and registers the destructor; the registration node is a compiler
 * temporary. */
ModelFile gCvGoroRockModelFile(ASSET_CV_GORO_ROCK_BMD);

extern "C" SpawnInfo<daGrock_c> g_profile_GORO_ROCK = {
    daGrock_c_classInit, 221, 70, 0x00000002, 0x00000000, 0x0012c000, 0x017d0000, 0x017d0000};
