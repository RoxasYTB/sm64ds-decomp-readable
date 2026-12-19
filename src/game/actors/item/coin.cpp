#pragma defer_codegen off

#include "game/game_common.h"
#include "game/game_mode.h"
#include "nitro/fx/fx_types.h"
#include "game/actors/item/coin.h"
#include "game/actor/spawn_params.h"
#include "engine/file/shared_file_ref.h"
#include "engine/model/model_simple.h"
#include "game/player/player_actor.h"
#include "game/actors/item/power_star.h"
#include "game/actors/item/star_marker.h"
#include "game/actors/object/brick_block.h"
#include "engine/collision/surface_attributes.h"
#include "engine/model/model_base.h"
#include "engine/collision/terrain_query_actor.h"
#include "audio/sound_player.h"
#include "msl/msl_core.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "nitro/fx/fx_coprocessor.h"
#include "engine/math/calc.h"
#include "game/actors/object/blue_coin_switch.h"
#include "game/actors/object/lava_puzzle_manager.h"
#include "engine/math/matrix_stack.h"
#include "audio/sound_ids.h"
#include "game/stage/area_ids.h"

#define MFLAG_OFF_SCREEN 0x8
#define MFLAG_YOSHI_MOUTH_B 0x40000

#define ACTOR_BC_SWITCH 10
#define ACTOR_BLOCK_L 15
#define ACTOR_FL_COIN 79
#define ACTOR_STAR 178
#define ACTOR_STARBASE 180
#define ACTOR_RED_COIN 289
#define ACTOR_BLUE_COIN 290

#define ACTOR_RC_TIKUWA 126
#define ACTOR_RC_KAITEN 129
#define ACTOR_KAITENDAI 156
#define MFLAG_BEYOND_FAR 0x10
#define COIN_YOSHI_MOUTH_BITS 0xe0000
#define COIN_FLAG_LAUNCH_SOUND 2
#define COIN_BOUNCES_MASK 0x1c
#define COIN_FLOOR_STATE_MASK 0xe0
#define COIN_FLOOR_STATE_SHIFT 5
#define COIN_BOUNCE_LIMIT 3
#define COIN_HEAL_PER_COIN 0x100
#define COIN_BLUE_VALUE 5
#define COIN_RED_VALUE 2
#define COIN_NUM_RED_COINS 8
#define COIN_MAX_SPAWN_FILTER 7
#define COIN_NO_FILTER 0xff
#define COIN_SPAWN_FILTER_MASK 7
#define COIN_STAR_NO_MARKER_PARAM 0x40
#define COIN_STAR_100_PARAM 0x20
#define COIN_STAR_COUNT 100
#define COIN_EVENT_100_STAR 0x1f
#define COIN_NUM_STAR_MARKERS 12
#define COIN_MARKER_TYPE 4
#define COIN_BEHAVIOR_MASK 0xf
#define COIN_NUM_BEHAVIORS 9
#define COIN_BEHAVIOR_FIXED_FLOOR 7
#define COIN_BEHAVIOR_NO_SHADOW 8
#define COIN_BEHAVIOR_VS_ONLY 6
#define COIN_BEHAVIOR_FACING 5
#define COIN_PARAM_FLIP 8
#define COIN_PARAM_ANGLE_MASK 0x70
#define COIN_SHADOW_ALPHA 0xf
#define COIN_FOLLOW_FRAMES 65
#define COIN_LAUNCH_FRAMES 450
#define COIN_SLIDE_FRAMES 300
#define COIN_IDLE_FRAMES 250
#define COIN_DEFAULT_FRAMES 210
#define COIN_BLINK_FRAMES 45
#define COIN_TIMER_FOREVER 0xffff
#define COIN_TIMER_LONG 0xf000
#define COIN_BOUNCE_END_FRAMES 15
#define COIN_NO_CLSN_FRAMES 15

namespace Event { s32 GetBit(u32 bit); void SetBit(u32 bit); }

enum {
    COIN_YELLOW = 0,
    COIN_RED = 1,
    COIN_BLUE = 2
};

enum {
    BEHAVIOR_RESTING = 4
};

enum {
    FLOOR_DYNAMIC = 0,
    FLOOR_FIXED = 1,
    FLOOR_NO_SHADOW = 2,
    FLOOR_UNPROBED = 7
};

struct CoinFlagBits {
    u8 active : 1;
    u8 launchSoundPending : 1;
    u8 bounces : 3;
    u8 floorState : 3;
};

extern "C" int SublevelToLevel(int i);

extern void GiveCoins(int idx, int amount);
extern int GiveRedCoins(int i, int amt);
extern s8 NumRedCoins(void);
extern void PlayBank3SoundAtPosition(unsigned int id, const Vector3 *v);
extern int SurfaceInfo_TestFlag0x20(int *p);

extern unsigned char gGameMode;

static inline int IsVsMode(void) {
    return gGameMode == GAME_MODE_VS;
}

static inline int IsBlueCoin(dActor_c *actor) {
    return actor->actorID == ACTOR_BLUE_COIN;
}

static inline int IsOffScreen(dActor_c *actor) {
    return (actor->mFlags & MFLAG_OFF_SCREEN) != 0;
}

daCoin_c::~daCoin_c()
{
}

void daCoin_c::LinkToBlock() {
    dActor_c *block;

    if (mBlockScanned) return;
    if (mCoinType != COIN_RED) return;
    block = dActor_c::FindWithActorID(ACTOR_BLOCK_L, 0);
    while (block) {
        if (Vec3_Dist(&mPos, &block->mPos) < FX32_CONST(150)) {
            mInBrickBlock = 1;
            ((daObjBlockL_c *)block)->mLinkedActor = this;
            break;
        }
        block = dActor_c::FindWithActorID(ACTOR_BLOCK_L, block);
    }
    mBlockScanned = 1;
}

int daCoin_c::KillIfCollected() {
    daStarBase_c *marker;

    if (GetBitInDeathTable() == 0) return 0;
    marker = FindStarMarker();
    if (marker) marker->SpawnRedCoinStarIfNecessary();
    KillAndTrackInDeathTable();
    return 1;
}

void daCoin_c::ProbeFloor() {
    extern signed char gCurrentSublevel;

    int offScreen;
    dActor_c* platform;

    offScreen = ((mFlags & MFLAG_OFF_SCREEN) != 0);
    if (offScreen) return;

    if (((CoinFlagBits*)&mCoinFlags)->floorState != FLOOR_UNPROBED) return;

    if (gCurrentSublevel == SUBLEVEL_RAINBOW_CRUISE || gCurrentSublevel == SUBLEVEL_KOOPA3_MAP) {
        platform = dActor_c::Next(0);
        if (platform) {
            do {
                u16 type = platform->actorID;
                if (type == ACTOR_RC_TIKUWA || type == ACTOR_RC_KAITEN || type == ACTOR_KAITENDAI) {
                    int dy = mPos.y - platform->mPos.y;
                    int radius = platform->mClipRadius;
                    int dist = Vec3_HorzDist(&mPos, &platform->mPos);
                    if (dist < (radius << 3) && dy <= FX32_CONST(500) && dy >= 0) {
                        mFloorPosY = platform->mPos.y + FX32_CONST(50);
                        ((CoinFlagBits *)&mCoinFlags)->floorState = FLOOR_FIXED;
                        return;
                    }
                }
                platform = dActor_c::Next(platform);
            } while (platform);
        }
    }

    {
        dBgCh_Lin ray;
        dBgPi hit;
        Vector3 rayTop, rayBottom;
        rayBottom.x = mPos.x;
        rayBottom.y = mPos.y;
        rayBottom.z = mPos.z;
        rayTop.x = rayBottom.x;
        rayTop.y = rayBottom.y;
        rayTop.z = rayBottom.z;
        rayTop.y += FX32_CONST(20);
        rayBottom.y -= FX32_CONST(500);
        ray.SetObjAndLine(rayTop, rayBottom, this);
        if (ray.DetectClsn()) {
            ray.CopyTo(hit);
            if (hit.GetClsnID() != (u32)-1 && dActor_c::FindWithID(hit.GetClsnID()) != 0) {
                ((CoinFlagBits *)&mCoinFlags)->floorState = FLOOR_DYNAMIC;
            } else {
                Vector3 pos = ray.GetClsnPos();
                mFloorPosY = pos.y;
                ((CoinFlagBits *)&mCoinFlags)->floorState = FLOOR_FIXED;
            }
        }
    }
}

int daCoin_c::CheckInYoshiMouth() {
    unsigned int flagBits;
    unsigned int inMouth;
    unsigned int zero;
    u32 *flagsPtr;
    unsigned int flagsNow;

    flagBits = mFlags;
    if ((flagBits & COIN_YOSHI_MOUTH_BITS) != 0) {
        inMouth = 1;
    } else {
        inMouth = 0;
    }
    if (inMouth != 0) {
        return 1;
    }
    zero = 0;
    mEatingPlayer = (daPly_c *)zero;
    flagsPtr = &mFlags;
    flagsNow = *flagsPtr;
    flagsNow &= ~COIN_YOSHI_MOUTH_BITS;
    *flagsPtr = flagsNow;
    return zero;
}

daStarBase_c *daCoin_c::FindStarMarker() {
    daStarBase_c *marker = 0;
    while (1) {
        marker = (daStarBase_c *)dActor_c::FindWithActorID(ACTOR_STARBASE, marker);
        if (!marker) break;
        if (mSpawnFilter == marker->mStarID)
            if (marker->mState == 0)
                return marker;
    }
    return 0;
}

void daCoin_c::BounceOffWall() {
    if (mWithMeshClsn.IsOnWall() == 0) return;
    Vector3 normal;
    dBgPi *wall = mWithMeshClsn.GetWallResult();
    wall->surface.CopyNormalTo(normal);
    mPrevAngle.y = ReflectAngle(normal.x, normal.z, mPrevAngle.y);
}

void daCoin_c::Step() {
    DecIfAbove0_Byte(&mNoClsnTimer);
    if (DecIfAbove0_Short(&mDisappearTimer) == 1) {
        KillAndTrackInDeathTable();
        return;
    }
    UpdatePos(&mdCc_c);
    if (VEC_Mag(&mSpeed) > mWithMeshClsn.mRadius)
        dBgCh_Actr_UpdateContinuous_Veneer(&mWithMeshClsn);
    else
        dBgCh_Actr_UpdateDiscreteNoLava_veneer(&mWithMeshClsn);
    if (!mWithMeshClsn.IsOnGround()) return;
    if (SurfaceInfo_TestFlag0x20((int *)&mWithMeshClsn.GetFloorResult()->surface) == 0)
        return;
    if (mSpeed.y > 0)
        return;
    PlayBank3SoundAtPosition(NCS_SE_SCT_DIVE, &mCamSpacePos);
    Particle::System::NewBigSplash(mPos.x, mPos.y, mPos.z);
    mHorzSpeed = 0;
    mVertAccel = -FX32_CONST(0.5);
    mTerminalVelocity = -FX32_CONST(5);
    mWithMeshClsn.StopDetectingWater();
}

void daCoin_c::UpdateModelMatrix() {
    int inYoshiMouth;
    int floorState;

    Matrix4x3_FromRotationY(&mCommonModel1.mat4x3, mAngle.y);
    mCommonModel1.mat4x3.t.x = mPos.x >> 3;
    mCommonModel1.mat4x3.t.y = mPos.y >> 3;
    mCommonModel1.mat4x3.t.z = mPos.z >> 3;
    mCommonModel2.mat4x3 = mCommonModel1.mat4x3;
    mShadowMat = IDENTITY_MATRIX4X3;
    mShadowMat.t.x = mPos.x >> 3;
    mShadowMat.t.y = mPos.y >> 3;
    mShadowMat.t.z = mPos.z >> 3;

    inYoshiMouth = mFlags & MFLAG_YOSHI_MOUTH_B;
    inYoshiMouth = inYoshiMouth != 0;
    if (inYoshiMouth) return;

    if (((CoinFlagBits*)&mCoinFlags)->active == 0) return;

    if (mCoinType == COIN_RED) {
        if (mInBrickBlock != 0) return;
    }

    floorState = ((CoinFlagBits*)&mCoinFlags)->floorState;
    if (floorState == FLOOR_DYNAMIC) {
        DropShadowRadHeight(mShadowModel, mShadowMat, FX32_CONST(80), FX32_CONST(500), COIN_SHADOW_ALPHA);
        mClipRadius = FX32_CONST(62.5);
        return;
    }
    if (floorState != FLOOR_FIXED) return;

    {
        int depth = mPos.y - mFloorPosY;
        mClipRadius = (depth + FX32_CONST(80)) >> 3;
        DropShadowRadHeight(mShadowModel, mShadowMat, FX32_CONST(80), depth + FX32_CONST(40), COIN_SHADOW_ALPHA);
    }
}

void daCoin_c::CollectBlueCoin(daPly_c *player) {
    mDisappearTimer = 0;
    KillAndTrackInDeathTable();
    PlayBank3SoundAtPosition(NCS_SE_SCT_BLUE_COIN, &mCamSpacePos);
    GiveCoins(player->mPlayerNo, COIN_BLUE_VALUE);
    player->Heal(COIN_BLUE_VALUE * COIN_HEAL_PER_COIN);
}

void daCoin_c::CollectRedCoin(daPly_c *player) {
    Vector3 pos;
    Vector3 starPos;
    Vector3 popupPos;
    daStarBase_c *marker;
    daStar_c *star;
    Vector3 *markerPos;
    u8 filter;

    mDisappearTimer = 0;
    KillAndTrackInDeathTable();
    if (player->mIsUnderwater != 0)
        Sound::PlayBank3(NCS_SE_SCT_COIN_WATER, mCamSpacePos);
    else
        Sound::PlayBank3(NCS_SE_SCT_COIN_OUTDOOR, mCamSpacePos);

    filter = mSpawnFilter;
    if (filter != 0 && filter <= COIN_MAX_SPAWN_FILTER) {
        GiveRedCoins(player->mPlayerNo, 1);
        pos = mPos;
        pos.y += FX32_CONST(100);
        popupPos = pos;
        SpawnNumber(popupPos, NumRedCoins(), 0, 0, 0);
        Sound_PlayBank2_2D(NumRedCoins() + NCS_SE_SYS_REDCOIN);
    }

    GiveCoins(player->mPlayerNo, COIN_RED_VALUE);
    player->Heal(COIN_RED_VALUE * COIN_HEAL_PER_COIN);
    if (NumRedCoins() != COIN_NUM_RED_COINS) return;
    marker = FindStarMarker();
    if (marker == 0) return;
    markerPos = &marker->mPos;
    starPos = *markerPos;
    starPos.y += FX32_CONST(120);
    star = (daStar_c *)dActor_c::Spawn(
        ACTOR_STAR, mSpawnFilter | COIN_STAR_NO_MARKER_PARAM, starPos, 0, marker->mAreaId, -1);
    if (star == 0) return;
    if (mAreaId != star->mAreaId)
        star->mAreaId = -1;
    star->AddStarMarker();
    star->mStarFlags |= daStar_c::FLAG_COIN_REWARD;
    star->mMarkerID = marker->uniqueID;
    marker->mBits.spawned = 1;
}

void daCoin_c::CollectYellowCoin(daPly_c *player) {
    mDisappearTimer = 0;
    KillAndTrackInDeathTable();
    if (player->mIsUnderwater)
        Sound::PlayBank3(NCS_SE_SCT_COIN_WATER, mCamSpacePos);
    else
        Sound::PlayBank3(NCS_SE_SCT_COIN_OUTDOOR, mCamSpacePos);
    GiveCoins(player->mPlayerNo, 1);
    player->Heal(COIN_HEAL_PER_COIN);
}

void SpawnHundredCoinStar(char *raw) {
    extern signed char gCurrentSublevel;
    extern short gNumCoins[];

    daPly_c *player = (daPly_c *)raw;
    daStar_c* star;
    struct Vector3 spawnPos;
    struct Vector3* playerPos;
    int y;
    if (Event::GetBit(COIN_EVENT_100_STAR)) return;
    if (SublevelToLevel(gCurrentSublevel) >= COURSE_KOOPA1)
        return;
    if (player == 0) return;
    if (gNumCoins[player->mPlayerNo] < COIN_STAR_COUNT)
        return;
    playerPos = &player->mPos;
    spawnPos.x = playerPos->x;
    y = playerPos->y;
    spawnPos.y = y;
    spawnPos.z = playerPos->z;
    spawnPos.y = y + FX32_CONST(300);
    star = (daStar_c*)dActor_c::Spawn(ACTOR_STAR, COIN_STAR_100_PARAM, spawnPos, 0, player->mAreaId, -1);
    if (star == 0) return;
    Event::SetBit(COIN_EVENT_100_STAR);
    star->AddStarMarker();
}

int daCoin_c::CheckPlayerHit() {
    unsigned int playerID = mdCc_c.otherOwner;
    if (playerID != 0) {
        daPly_c *player = (daPly_c *)dActor_c::FindWithID(playerID);
        if (player != 0) {
            if (mdCc_c.hitFlags & DCC_PLAYER) {
                mDisappearTimer = 0;
                if (mCoinType == COIN_RED)
                    CollectRedCoin(player);
                else if (mCoinType == COIN_BLUE)
                    CollectBlueCoin(player);
                else
                    CollectYellowCoin(player);
                return 1;
            }
        }
    }
    return 0;
}

void daCoin_c::StateFollowTarget() {
    mDisappearTimer += 1;
    {
        int *targetPos = &mFollowTarget->mPos.x;
        mPos.x = targetPos[0];
        mPos.y = targetPos[1];
        mPos.z = targetPos[2];
    }
    mPos.y += FX32_CONST(200);
    if (mDisappearTimer < COIN_FOLLOW_FRAMES)
        return;
    MarkForDestruction();
    mDisappearTimer = 0;
}

void daCoin_c::StateLaunchNearPlayer() {
    extern signed char gCurrentSublevel;

    daPly_c *player;
    int range;
    int speed;

    if (((CoinFlagBits *)&mCoinFlags)->bounces == 0) {
        player = ClosestPlayer();
        if (player == 0) return;
        range = (gCurrentSublevel == SUBLEVEL_SNOW_SLIDER) ? FX32_CONST(600) : FX32_CONST(1200);
        if (Vec3_Dist(&mPos, &player->mPos) > range)
            return;
        speed = player->mHorzSpeed;
        if (speed < FX32_CONST(20)) speed = FX32_CONST(20);
        else if (speed > FX32_CONST(40)) speed = FX32_CONST(40);
        if (gCurrentSublevel == SUBLEVEL_SNOW_SLIDER)
            speed <<= 1;
        mHorzSpeed = speed;
        mSpeed.y = FX32_CONST(20);
        ((CoinFlagBits *)&mCoinFlags)->bounces++;
        mWithMeshClsn.SetLimMovFlag();
        mDisappearTimer = COIN_LAUNCH_FRAMES;
    }
    if (mWithMeshClsn.JustHitGround()) {
        if (SurfaceInfo_TestFlag0x20((int *)&mWithMeshClsn.GetFloorResult()->surface) == 0) {
            Sound::PlayBank3(NCS_SE_SCT_COIN_BOUND, mCamSpacePos);
            mSpeed.y = FX32_CONST(25);
        }
    }
    Step();
    BounceOffWall();
}

void daCoin_c::StateSlideAwayFromMario() {
    Step();
    BounceOffWall();
    if (!mWithMeshClsn.JustHitGround()) return;
    if (SurfaceInfo_TestFlag0x20((int *)&mWithMeshClsn.GetFloorResult()->surface) != 0)
        return;
    Sound::PlayBank3(NCS_SE_SCT_COIN_BOUND, mCamSpacePos);
    if (mHorzSpeed == 0) {
        mHorzSpeed = FX32_CONST(19);
        mDisappearTimer = COIN_SLIDE_FRAMES;
    } else {
        if (mHorzSpeed > FX32_CONST(19)) mHorzSpeed = FX32_CONST(19);
    }
    mSpeed.y = FX32_CONST(35);
    if (DistToCPlayer() < FX32_CONST(1200)) {
        mPrevAngle.y = HorzAngleToCPlayer() + DEG(180);
    } else {
        mPrevAngle.y = HorzAngleToFPlayer();
    }
}

void daCoin_c::StateBounce() {
    extern const int sSlopeAccelByFloorClass[];

    Vector3 normal;
    dBgPi *floor;
    int floorClass;
    int isFlCoin;
    int bounces;
    int damping;
    CoinFlagBits *bits;
    dActor_c *flCoin;

    Step();
    BounceOffWall();
    flCoin = dActor_c::FindWithID(mPuzzleManagerID);
    if (flCoin != 0) {
        isFlCoin = flCoin->actorID;
        isFlCoin = isFlCoin == ACTOR_FL_COIN;
        if (isFlCoin != 0) {
            if (mPos.y <= flCoin->mPos.y) {
                mPos.y = flCoin->mPos.y;
                Sound::PlayBank3(NCS_SE_SCT_COIN_BOUND, mCamSpacePos);
                bits = (CoinFlagBits *)&mCoinFlags;
                bits->bounces++;
                bounces = ((CoinFlagBits *)&mCoinFlags)->bounces;
                if (bounces < (unsigned)COIN_BOUNCE_LIMIT)
                    damping = ((COIN_BOUNCE_LIMIT - bounces) << 12) / COIN_BOUNCE_LIMIT;
                else
                    damping = FX32_CONST(0.3333);
                mSpeed.y = -mSpeed.y * damping / 0x1000;
                mHorzSpeed >>= 1;
                if (mSpeed.y >= -mVertAccel)
                    return;
                mSpeed.y = 0;
                mHorzSpeed = 0;
                mVertAccel = 0;
                mBehaviorType = BEHAVIOR_RESTING;
                return;
            }
        }
    }

    if (mWithMeshClsn.IsOnGround() == 0)
        return;

    floor = mWithMeshClsn.GetFloorResult();
    floorClass = floor->surface.clps.GetFloorClass();
    floor->surface.CopyNormalTo(normal);

    if (mWithMeshClsn.JustHitGround() != 0) {
        if (SurfaceInfo_TestFlag0x20((int *)&mWithMeshClsn.GetFloorResult()->surface) == 0) {
            if (mDisappearTimer > COIN_TIMER_LONG)
                mDisappearTimer = COIN_BOUNCE_END_FRAMES;
            Sound::PlayBank3(NCS_SE_SCT_COIN_BOUND, mCamSpacePos);
            bits = (CoinFlagBits *)&mCoinFlags;
            bits->bounces++;
            bounces = ((CoinFlagBits *)&mCoinFlags)->bounces;
            if (bounces < (unsigned)COIN_BOUNCE_LIMIT)
                damping = ((COIN_BOUNCE_LIMIT - bounces) << 12) / COIN_BOUNCE_LIMIT;
            else
                damping = FX32_CONST(0.3333);
            mSpeed.y = -mSpeed.y * damping / 0x1000;
            mHorzSpeed >>= 1;
        }
    }

    if (normal.x != 0 || normal.z != 0) {
        int slide = sSlopeAccelByFloorClass[floorClass];
        mSpeed.x += normal.x * slide;
        mSpeed.z += normal.z * slide;
        mHorzSpeed = Vec3_HorzLen(&mSpeed);
        if (mHorzSpeed > FX32_CONST(28)) {
            mHorzSpeed = FX32_CONST(28);
            UpdatePosWithHorzSpeedAndAng();
        }
        mPrevAngle.y = cstd::atan2(mSpeed.x, mSpeed.z);
    }

    if (mWithMeshClsn.JustHitGround() != 0)
        return;
    if (SurfaceInfo_TestFlag0x20((int *)&mWithMeshClsn.GetFloorResult()->surface) != 0)
        return;

    if (normal.y != 0) {
        int dotX = FX_MUL(normal.x, mSpeed.x);
        int dotZ = FX_MUL(normal.z, mSpeed.z);
        mSpeed.y = -(FX_Div(dotX + dotZ, normal.y) + FX32_CONST(8));
    }

    if ((unsigned)(floorClass - 1) <= 1) {
        mHorzSpeed = 0;
    } else {
        mHorzSpeed = mHorzSpeed * FX32_CONST(0.75) / 0x1000;
    }

    if (mHorzSpeed >= FX32_CONST(1.0))
        return;
    mSpeed.y = 0;
    mHorzSpeed = 0;
    mVertAccel = 0;
    mBehaviorType = BEHAVIOR_RESTING;
}

void daCoin_c::StateRest() {
    DecIfAbove0_Short(&mDisappearTimer);
    DecIfAbove0_Byte(&mNoClsnTimer);
    if (mDisappearTimer == 1)
        KillAndTrackInDeathTable();
}

void daCoin_c::StateIdle() {
    dActor_c *found;

    LinkToBlock();
    if (((CoinFlagBits *)&mCoinFlags)->active) return;
    if (Event::GetBit(mSpawnFilter) == 0) return;
    ((CoinFlagBits *)&mCoinFlags)->active = 1;
    mBehaviorType = BEHAVIOR_RESTING;
    mdCc_c.flags &= ~DCC_DISABLED;
    found = dActor_c::FindWithActorID(ACTOR_BC_SWITCH, 0);
    if (found) {
        mDisappearTimer = ((daObjBC_Switch_c *)found)->mCoinTimerSeed;
    } else {
        mDisappearTimer = COIN_IDLE_FRAMES;
    }
}

void daCoin_c::StateDrop() {
    Step();
    if (mWithMeshClsn.IsOnWall()) mHorzSpeed = 0;
    if (mWithMeshClsn.IsOnGround()) {
        mSpeed.y = 0;
        mVertAccel = 0;
        mBehaviorType = BEHAVIOR_RESTING;
    }
}

static inline int IsActorID(dActor_c *actor, int id) {
    return actor->actorID == id;
}

s32 daCoin_c::CleanupResources()
{
    extern ModelFile gNumberModelFile;
    extern SharedFilePtr *const sCoinPoly32ModelFiles[];
    extern SharedFilePtr *const sCoinPoly4ModelFiles[];

    dActor_c *manager;
    if (IsActorID(this, ACTOR_RED_COIN))
        gNumberModelFile.Release();
    if (mCoinType == COIN_BLUE) {
        sCoinPoly32ModelFiles[mCoinType]->Release();
        sCoinPoly4ModelFiles[mCoinType]->Release();
    }
    UntrackStar(mTrackStarID);
    manager = dActor_c::FindWithID(mPuzzleManagerID);
    if (manager != 0) {
        if (IsActorID(manager, ACTOR_FL_COIN)) {
            if (((daObjFl_Coin_c *)manager)->mLiveCoinCount != 0) {
                ((daObjFl_Coin_c *)manager)->mLiveCoinCount--;
            }
        }
    }
    if (mDisappearTimer != 0) return 1;
    Particle::System::NewSimple(kPtclItemVanish, mPos.x, mPos.y + FX32_CONST(40), mPos.z);
    return 1;
}

int daCoin_c::Render()
{
    int flags;
    int inYoshiMouth;

    if (!((CoinFlagBits *)&mCoinFlags)->active) return 1;
    flags = mFlags;
    inYoshiMouth = (flags & MFLAG_YOSHI_MOUTH_B) != 0;
    if (inYoshiMouth) return 1;
    {
        unsigned short timer = mDisappearTimer;
        if (timer < COIN_BLINK_FRAMES && (timer & 1))
            return 1;
    }
    if (!(flags & MFLAG_BEYOND_FAR))
        mCommonModel1.Render(0);
    else
        mCommonModel2.Render(0);
    return 1;
}

int daCoin_c::Behavior()
{
    typedef void (daCoin_c::*Handler)();
    extern Handler sCoinStates[];

    if ((unsigned int)(mCoinFlags << 0x1e) >> 0x1f) {
        mCoinFlags &= ~COIN_FLAG_LAUNCH_SOUND;
        Sound::PlayBank3(NCS_SE_SCT_COINFLY, mCamSpacePos);
    }
    if (IsBlueCoin(this)) {
        if ((unsigned int)(mCoinFlags << 0x1f) >> 0x1f)
            mAreaId = -1;
    }
    if (KillIfCollected() != 0)
        return 1;
    mAngle.y += DEG(16.875);
    if (CheckInYoshiMouth() != 0) {
        UpdateModelMatrix();
        mdCc_c.Clear();
        return 1;
    }
    ProbeFloor();
    mEatingPlayer = 0;
    if (CheckPlayerHit() != 0)
        return 1;
    (this->*sCoinStates[mBehaviorType])();
    if (!IsVsMode() && IsOffScreen(this)) {
        mdCc_c.Clear();
        if (mNoClsnTimer == 0 && VEC_Mag(&mCamSpacePos) < FX32_CONST(100)) {
            if (mCoinType != COIN_RED || mInBrickBlock == 0)
                mdCc_c.Update();
        }
    } else {
        UpdateModelMatrix();
        mdCc_c.Clear();
        if (mNoClsnTimer == 0) {
            if (mCoinType != COIN_RED || mInBrickBlock == 0)
                mdCc_c.Update();
        }
    }
    return 1;
}

extern void SetStarMarker(int i, dActor_c *actor, int v2);

s32 daCoin_c::InitResources()
{
    extern s8 gCurrentSublevel;
    extern u8 gCurrentStarId;
    extern dActor_c *STAR_MARKERS[COIN_NUM_STAR_MARKERS];
    extern u8 gGameMode;
    extern SharedFilePtr *const sCoinPoly32ModelFiles[];
    extern SharedFilePtr *const sCoinPoly4ModelFiles[];
    extern ModelFile gNumberModelFile;

    s32 ccRadius;
    s32 ccHeight;
    s32 behavior;
    s8 slot;
    s32 type;

    mCoinFlags = 0;
    ccRadius = FX32_CONST(100);
    behavior = param1 & COIN_BEHAVIOR_MASK;
    mBehaviorType = behavior;
    ccHeight = FX32_CONST(64);
    behavior = mBehaviorType;
    if (behavior >= COIN_NUM_BEHAVIORS) {
        behavior = 1;
        mBehaviorType = behavior;
    }
    behavior = mBehaviorType;
    if (behavior == COIN_BEHAVIOR_NO_SHADOW) {
        mSpeed.y = FX32_CONST(20);
        mVertAccel = -FX32_CONST(4);
        mTerminalVelocity = -FX32_CONST(55);
        *(u8 *)((int)&mCoinFlags) = (*(u8 *)((int)&mCoinFlags) & ~COIN_FLOOR_STATE_MASK) | (FLOOR_NO_SHADOW << COIN_FLOOR_STATE_SHIFT);
    } else if (behavior != 1 && behavior != COIN_BEHAVIOR_FIXED_FLOOR) {
        if (behavior != COIN_BEHAVIOR_FACING) {
            mSpeed.y = FX32_CONST(36);
            mCoinFlags |= COIN_FLAG_LAUNCH_SOUND;
        } else {
            u32 flags = param1;
            if (flags & COIN_PARAM_FLIP) {
                mPrevAngle.y = (s16)(((flags & COIN_PARAM_ANGLE_MASK) << 8) + DEG(180));
            } else {
                mPrevAngle.y = (s16)((flags & COIN_PARAM_ANGLE_MASK) << 8);
            }
        }
        mVertAccel = -FX32_CONST(4);
        mTerminalVelocity = -FX32_CONST(55);
        mCoinFlags &= ~COIN_FLOOR_STATE_MASK;
    } else {
        *(u8 *)((int)&mCoinFlags) = (*(u8 *)((int)&mCoinFlags) & ~COIN_FLOOR_STATE_MASK) | (FLOOR_UNPROBED << COIN_FLOOR_STATE_SHIFT);
        mFloorPosY = mPos.y - FX32_CONST(500);
        if (mBehaviorType == COIN_BEHAVIOR_FIXED_FLOOR) {
            ccRadius = FX32_CONST(50);
            ccHeight = FX32_CONST(40);
        }
    }

    mShadowMat = IDENTITY_MATRIX4X3;

    mTrackStarID = -1;
    mSpawnFilter = COIN_NO_FILTER;

    {
        u16 id;
        int isRed;
        id = actorID;
        isRed = id;
        isRed = (isRed == ACTOR_RED_COIN);
        if (isRed) {
            mSpawnFilter = ((param1 >> 4) & COIN_SPAWN_FILTER_MASK);
            dExtSimpleModel_c::LoadFile(gNumberModelFile);
            mCoinType = COIN_RED;
            if (SublevelToLevel(gCurrentSublevel) == COURSE_EX_LUIGI || mSpawnFilter == gCurrentStarId) {
                if (GetBitInDeathTable() == 0) {
                    for (slot = 0; slot < COIN_NUM_STAR_MARKERS; slot = (slot + 1)) {
                        if (STAR_MARKERS[slot] == 0) {
                            SetStarMarker(slot, this, COIN_MARKER_TYPE);
                            mTrackStarID = slot;
                            break;
                        }
                    }
                }
            }
        } else {
            int isBlue;
            isBlue = id;
            isBlue = (isBlue == ACTOR_BLUE_COIN);
            if (isBlue) {
                mSpawnFilter = ((param1 >> 4) & COIN_SPAWN_FILTER_MASK);
                mCoinType = COIN_BLUE;
            } else {
                mCoinType = COIN_YELLOW;
            }
        }
    }

    type = mCoinType;
    if (type < COIN_BLUE) {
        if (mCommonModel1.SetFile((BMD_File *)sCoinPoly32ModelFiles[type]->filePtr, 1, 1) == 0) {
            return 0;
        }
        if (mCommonModel2.SetFile((BMD_File *)sCoinPoly4ModelFiles[mCoinType]->filePtr, 1, 1) ==
            0) {
            return 0;
        }
    } else {
        dExtSimpleModel_c::LoadFile(*sCoinPoly32ModelFiles[type]);
        dExtSimpleModel_c::LoadFile(*sCoinPoly4ModelFiles[mCoinType]);
        if (mCommonModel1.SetFile((BMD_File *)sCoinPoly32ModelFiles[mCoinType]->filePtr, 1, 1) ==
            0) {
            return 0;
        }
        if (mCommonModel2.SetFile((BMD_File *)sCoinPoly4ModelFiles[mCoinType]->filePtr, 1, 1) ==
            0) {
            return 0;
        }
    }

    if (mShadowModel.InitCylinder() == 0) {
        return 0;
    }

    mdCc_c.Init(this, ccRadius, ccHeight, DCC_CHAR_MOVEMENT | DCC_COLLECTABLE, DCC_YOSHI_TONGUE);
    mWithMeshClsn.Init(this, FX32_CONST(60), FX32_CONST(60), 0, 0);
    mWithMeshClsn.SetLimMovFlag();
    mWithMeshClsn.StartDetectingWater();

    behavior = mBehaviorType;
    if (behavior == COIN_BEHAVIOR_NO_SHADOW) {
        mDisappearTimer = COIN_BLINK_FRAMES;
        mdCc_c.flags |= DCC_DISABLED;
    } else if (behavior == COIN_BEHAVIOR_VS_ONLY && !IsVsMode()) {
        mDisappearTimer = COIN_TIMER_FOREVER;
        mdCc_c.flags |= DCC_DISABLED;
    } else {
        mDisappearTimer = COIN_DEFAULT_FRAMES;
    }

    *(u8 *)((int)&mCoinFlags) = (*(u8 *)((int)&mCoinFlags) & ~1) | 1;

    behavior = mBehaviorType;
    if (behavior != 1 && behavior != COIN_BEHAVIOR_FIXED_FLOOR) {
        if (behavior == COIN_BEHAVIOR_FACING) {
            mNoClsnTimer = 0;
        } else {
            mNoClsnTimer = COIN_NO_CLSN_FRAMES;
        }
    } else {
        mNoClsnTimer = 0;
        if (mCoinType == COIN_BLUE && (u32)mSpawnFilter < COIN_MAX_SPAWN_FILTER + 1) {
            mCoinFlags &= ~1;
            mdCc_c.flags |= DCC_DISABLED;
        }
    }

    mCoinFlags &= ~COIN_BOUNCES_MASK;
    mPuzzleManagerID = 0;
    return 1;
}

void daCoin_c::OnTurnIntoEgg(daPly_c &player) {
    int coinType = mCoinType;

    if (coinType == COIN_RED) {
        mPos.y += FX32_CONST(80);
        CollectRedCoin(&player);
    } else if (coinType == COIN_BLUE) {
        CollectBlueCoin(&player);
    } else {
        CollectYellowCoin(&player);
    }
}

s32 daCoin_c::OnYoshiTryEat()
{
    return YOSHI_EAT_SWALLOW;
}

daCoin_c *daCoin_c_classInit_BLUE_COIN() {
    return new daCoin_c();
}

daCoin_c *daCoin_c_classInit_RED_COIN() {
    return new daCoin_c();
}

daCoin_c *daCoin_c_classInit_COIN() {
    return new daCoin_c();
}

extern "C" SpawnInfo<daCoin_c> g_profile_COIN = {
    daCoin_c_classInit_COIN,
    0x0120,
    0x009a,
    0x20000002,
    0x00028000,
    0x00028000,
    0x01000000,
    0x00bb8000,
};

extern "C" SpawnInfo<daCoin_c> g_profile_RED_COIN = {
    daCoin_c_classInit_RED_COIN,
    0x0121,
    0x009b,
    ACTOR_FLAG_SPAWN_IF_DEAD | 0x00000002,
    0x00028000,
    0x00028000,
    0x01800000,
    0x00bb8000,
};

extern "C" SpawnInfo<daCoin_c> g_profile_BLUE_COIN = {
    daCoin_c_classInit_BLUE_COIN,
    0x0122,
    0x009c,
    0x00000002,
    0x00028000,
    0x00028000,
    0x01000000,
    0x00bb8000,
};

typedef void (daCoin_c::*CoinHandler)();

CoinHandler sCoinStates[9] = {
    &daCoin_c::StateDrop,        &daCoin_c::StateIdle,
    &daCoin_c::StateBounce,      &daCoin_c::StateSlideAwayFromMario,
    &daCoin_c::StateRest,        &daCoin_c::StateLaunchNearPlayer,
    &daCoin_c::StateBounce,      &daCoin_c::StateIdle,
    &daCoin_c::StateFollowTarget};

extern ModelFile gCoinYellowPoly4ModelFile;
extern ModelFile gCoinRedPoly4ModelFile;
extern ModelFile gCoinBluePoly4ModelFile;
extern ModelFile gCoinYellowPoly32ModelFile;
extern ModelFile gCoinRedPoly32ModelFile;
extern ModelFile gCoinBluePoly32ModelFile;
extern SharedFilePtr *const sCoinPoly4ModelFiles[3] = {
    &gCoinYellowPoly4ModelFile,
    &gCoinRedPoly4ModelFile,
    &gCoinBluePoly4ModelFile,
};
extern SharedFilePtr *const sCoinPoly32ModelFiles[3] = {
    &gCoinYellowPoly32ModelFile,
    &gCoinRedPoly32ModelFile,
    &gCoinBluePoly32ModelFile,
};
extern const int sSlopeAccelByFloorClass[6] = {5, 0, 0, 10, 15, 20};
