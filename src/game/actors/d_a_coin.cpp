//cpp
/* daCoin_c -- the coin actor: yellow, red (actor 0x121) and blue (0x122).
 *
 * One out-of-line destructor is the key function. Under defer_codegen off
 * it emits D1, D0, then a D2 the cartridge does not keep, and .text follows
 * source order.
 */
// leftovers:
// - The FL_COIN puzzle manager (actor 0x4f) has no header, so its live-coin
//   count at +0xd6 stays a raw offset.
// - GetClsnPos keeps the free (res, self) spelling: the real member returns
//   Vector3 by value. GetWallResult and GetFloorResult have no header member.
//   dBgCh_Lin and dBgPi C1/D1 run on raw char buffers.
// - SpawnHundredCoinStar stays a free extern "C": GiveCoins passes a daPly_c,
//   not a coin.
// - DiscreteNoLava_veneer keeps a local extern. Its definition drops the r0
//   it forwards.
// - Several bodies keep `(int)ptr + off` casts. PMF records
//   stay on the sinit side, not this TU's .data.

#pragma defer_codegen off

#include "common.h"
#include "GameMode.h"
#include "nitro/fx/fx.h"
#include "daCoin_c.h"
#include "SpawnInfo.h"
#include "SharedFilePtr.h"
#include "dExtSimpleModel_c.h"
#include "daPly_c.h"
#include "daStar_c.h"
#include "daStarBase_c.h"
#include "daObjBlockL_c.h"
#include "SurfaceInfo.h"
#include "dExtModel_c.h"
#include "dBgCh_Actr.h"
#include "Sound.h"
#include "cstd.h"
#include "Particle__System.h"
#include "ParticleIds.h"
#include "nitro/fx/fx_cp.h"
#include "math/CalcLib.h"
#include "daObjBC_Switch_c.h"
#include "daObjFl_Coin_c.h"
#include "math/MtxStack.h"
#include "sound_data.h"
#include "Sublevel.h"

/* dActor_c::mFlags bits, after the bit table in include/dActor_c.h. */
#define MFLAG_OFF_SCREEN 0x8
#define MFLAG_YOSHI_MOUTH_B 0x40000


/* Actor ids, from symbols/actor_debug_names.tsv. */
#define ACTOR_BC_SWITCH 10
#define ACTOR_BLOCK_L 15
#define ACTOR_FL_COIN 79
#define ACTOR_STAR 178
#define ACTOR_STARBASE 180
#define ACTOR_RED_COIN 289
#define ACTOR_BLUE_COIN 290

/* ACTOR ids of the platforms a coin rests on (PROFILE_RC_TIKUWA, PROFILE_RC_KAITEN,
   and 156, PROFILE_KM3_KAITENDAI or PROFILE_TT_FUTA). */
#define ACTOR_RC_TIKUWA 126
#define ACTOR_RC_KAITEN 129
#define ACTOR_KAITENDAI 156
#define MFLAG_BEYOND_FAR 0x10 /* mFlags: beyond mFarDistance */
/* mFlags bits 0x20000 and 0x40000 (Yoshi's mouth) and 0x80000 (spat out). */
#define COIN_YOSHI_MOUTH_BITS 0xe0000
/* mCoinFlags (see CoinFlagBits). */
#define COIN_FLAG_LAUNCH_SOUND 2
#define COIN_BOUNCES_MASK 0x1c
#define COIN_FLOOR_STATE_MASK 0xe0
#define COIN_FLOOR_STATE_SHIFT 5
#define COIN_BOUNCE_LIMIT 3 /* bounces the damping is scaled over; later ones keep a third */
#define COIN_HEAL_PER_COIN 0x100 /* Heal amount per coin collected */
#define COIN_BLUE_VALUE 5
#define COIN_RED_VALUE 2
#define COIN_NUM_RED_COINS 8
#define COIN_MAX_SPAWN_FILTER 7 /* mSpawnFilter 1 to 7 numbers a red coin of a set; 0xff means none */
#define COIN_NO_FILTER 0xff
#define COIN_SPAWN_FILTER_MASK 7 /* param1 bits 4..6 */
#define COIN_STAR_NO_MARKER_PARAM 0x40 /* ORed into the param of the star the eighth red coin spawns */
#define COIN_STAR_100_PARAM 0x20 /* param of the star the 100th coin spawns */
#define COIN_STAR_COUNT 100
#define COIN_EVENT_100_STAR 0x1f /* Event bit set once the 100-coin star was spawned */
#define COIN_NUM_STAR_MARKERS 12 /* STAR_MARKERS has twelve slots */
#define COIN_MARKER_TYPE 4 /* SetStarMarker's last argument */
#define COIN_BEHAVIOR_MASK 0xf /* param1's low nibble */
#define COIN_NUM_BEHAVIORS 9
#define COIN_BEHAVIOR_FIXED_FLOOR 7 /* behaviors 1 and 7 probe the floor once */
#define COIN_BEHAVIOR_NO_SHADOW 8 /* no shadow, 45-frame life, collision off */
#define COIN_BEHAVIOR_VS_ONLY 6 /* outside VS mode: never disappears, collision off */
#define COIN_BEHAVIOR_FACING 5 /* behavior 5 takes its yaw from param1 */
#define COIN_PARAM_FLIP 8 /* param1 bit 3: yaw plus half a turn */
#define COIN_PARAM_ANGLE_MASK 0x70 /* param1 bits 4..6: yaw in eighths of a turn */
#define COIN_SHADOW_ALPHA 0xf
#define COIN_FOLLOW_FRAMES 65
#define COIN_LAUNCH_FRAMES 450
#define COIN_SLIDE_FRAMES 300
#define COIN_IDLE_FRAMES 250
#define COIN_DEFAULT_FRAMES 210
#define COIN_BLINK_FRAMES 45 /* it blinks in the last 45 frames */
#define COIN_TIMER_FOREVER 0xffff
#define COIN_TIMER_LONG 0xf000 /* a timer above this is cut to COIN_BOUNCE_END_FRAMES on a bounce */
#define COIN_BOUNCE_END_FRAMES 15
#define COIN_NO_CLSN_FRAMES 15

namespace Event { s32 GetBit(u32 bit); void SetBit(u32 bit); }

/* mCoinType. */
enum {
    COIN_YELLOW = 0,
    COIN_RED = 1,
    COIN_BLUE = 2
};

/* mBehaviorType picks the per-frame handler. The movement handlers switch a
 * coin to this state once it has stopped. */
enum {
    BEHAVIOR_RESTING = 4
};

/* CoinFlagBits::floorState. */
enum {
    FLOOR_DYNAMIC = 0,   /* the shadow is ray-cast down every frame */
    FLOOR_FIXED = 1,     /* mFloorPosY holds the floor height */
    FLOOR_NO_SHADOW = 2, /* set for behavior 8; no shadow is drawn */
    FLOOR_UNPROBED = 7   /* set for behaviors 1 and 7 until the floor is probed */
};

/* The byte at mCoinFlags (+0x3ae). */
struct CoinFlagBits {
    u8 active : 1;             /* Render draws nothing while it is clear */
    u8 launchSoundPending : 1; /* Behavior clears it and plays sound 0x30 */
    u8 bounces : 3;            /* bounces so far; scales the next one */
    u8 floorState : 3;         /* FLOOR_* */
};

/* ROM symbols. Mangled spellings live inside extern "C" so the C++ front end
 * does not mangle them a second time. */

extern "C" int SublevelToLevel(int i);

extern void GiveCoins(int idx, int amount);
extern int GiveRedCoins(int i, int amt);
extern s8 NumRedCoins(void);
extern void PlayBank3SoundAtPosition(unsigned int id, const Vector3 *v);
extern int SurfaceInfo_TestFlag0x20(int *p);

extern unsigned char gGameMode;

/* gGameMode is 1 in VS mode: PrepareVsMode stores it. Actor ID 0x122 is the
   blue coin. dActor_c::mFlags bit 0x08 is written by the framework while the
   actor is off screen. These int-returning predicates are what make the ROM
   materialize 0/1 before testing it. */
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

/* Red coin, first frame: looks for a BLOCK_L actor within 150 units. If there is
 * one the coin is marked as sitting in it (mInBrickBlock) and the block keeps a
 * pointer back to the coin. */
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

/* If this coin's death-table bit is set, lets its star marker react (see
 * FindStarMarker) and kills the coin. Returns 1 when it did. */
int daCoin_c::KillIfCollected() {
    daStarBase_c *marker;

    if (GetBitInDeathTable() == 0) return 0;
    marker = FindStarMarker();
    if (marker) marker->SpawnRedCoinStarIfNecessary();
    KillAndTrackInDeathTable();
    return 1;
}

/* Floor probe for a coin whose floorState is FLOOR_UNPROBED. In levels 0x1c and
 * 0x27 it first looks for an RC_TIKUWA, RC_KAITEN or KM3_KAITENDAI actor (0x7e,
 * 0x81, 0x9c) just below the coin and takes its top as the floor. Failing that
 * it casts a ray 500 units down: a hit on a surface owned by an actor sets
 * FLOOR_DYNAMIC, any other hit records the hit height and sets FLOOR_FIXED. */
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

/* Yoshi-mouth check: returns 1 if any of the mFlags bits 0x20000, 0x40000 or
 * 0x80000 is set. Otherwise it zeroes mEatingPlayer, clears those bits (already
 * clear on this path) and returns 0. */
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

/* Finds the STARBASE actor (0xb4, a daStarBase_c) whose star id equals this
 * coin's mSpawnFilter and whose state is 0. Null if there is none. */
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

/* Bounce off a wall: turns the heading (mPrevAngle.y) around the wall normal. */
void daCoin_c::BounceOffWall() {
    if (mWithMeshClsn.IsOnWall() == 0) return;
    Vector3 normal;
    dBgPi *wall = mWithMeshClsn.GetWallResult();
    wall->surface.CopyNormalTo(normal);
    mPrevAngle.y = ReflectAngle(normal.x, normal.z, mPrevAngle.y);
}

/* Shared per-frame tail of the movement handlers. Counts down the no-collision
 * timer and the disappear timer (the coin is killed when the latter reaches 1),
 * moves the coin, and runs the mesh collision -- the continuous variant when
 * the speed vector (mSpeed) is longer than the collision
 * radius. Landing on a floor with surface flag 0x20 while falling makes a big
 * splash and leaves the coin sinking slowly (gravity -0x800, terminal velocity
 * -0x5000). */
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

/* Refreshes the model matrices (rotation from mAngle.y, translation as position
 * >> 3) and the shadow, once per frame. The shadow is skipped while the
 * 0x40000 yoshi-mouth state bit is set, for an inactive coin, and for a red
 * coin sitting in a block.
 * FLOOR_DYNAMIC drops it 500 units with a fixed radius; FLOOR_FIXED sizes it
 * from the distance down to mFloorPosY. */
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

/* Blue coin picked up: 5 coins and 0x500 health for the player. */
void daCoin_c::CollectBlueCoin(daPly_c *player) {
    mDisappearTimer = 0;
    KillAndTrackInDeathTable();
    PlayBank3SoundAtPosition(NCS_SE_SCT_BLUE_COIN, &mCamSpacePos);
    GiveCoins(player->mPlayerNo, COIN_BLUE_VALUE);
    player->Heal(COIN_BLUE_VALUE * COIN_HEAL_PER_COIN);
}

/* Red coin picked up: plays bank-3 sound 0x11 (0x12 for a swimming player),
 * gives 2 coins and 0x200 health. For a coin with a spawn filter of 1..7 it
 * also counts the red coin, puts up the running total as a score popup and plays
 * sound 0x2f + total. When the eighth is collected it spawns a STAR (0xb2) 120
 * units above the coin's STARBASE and hands that marker over to the star. */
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

/* Yellow coin picked up: same sound choice as the red coin, 1 coin and 0x100
 * health. */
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

/* Hundred-coin star. Takes the daPly_c (GiveCoins calls it with the player
 * number's entry already counted): unless event bit 0x1f is set, the level is
 * below 0xf and the player's coin total has reached 100, spawns a STAR (0xb2,
 * param 0x20) 300 units above the player, sets the event bit and gives the
 * star a marker. */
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

/* Collection by the player: if the coin was hit by a player (hitFlags 0x400000)
 * it stops its disappear timer and hands out the reward for its coin type
 * (blue: CollectBlueCoin, red: CollectRedCoin, else
 * CollectYellowCoin). Returns 1 when it did. */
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

/* Follows mFollowTarget: copies its position (raised by 0xc8000), and marks
 * the coin for destruction once the disappear timer, counted up here, passes
 * 0x40. */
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

/* Handler that launches the coin when the player comes near: with no bounces
 * yet, and the closest player within 1200 units (600 in level 0xb), it takes
 * the player's horizontal speed (clamped to 20..40 units, doubled in level
 * 0xb) as its own, gets an upward speed of 20 units, counts one bounce, enables
 * limited movement and sets the disappear timer to 0x1c2. On any landing on a
 * floor without surface flag 0x20 it plays sound 0x52 and hops (0x19000). */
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

/* Movement handler: runs the shared tail and wall bounce, and on a landing on a
 * floor without surface flag 0x20 plays sound 0x52 and hops. A coin with no
 * horizontal speed is given 0x13000 and a disappear timer of 0x12c; the hop
 * then heads back toward the closest player if one is within 1200 units, else
 * toward the farthest one. */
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

/* Tumbling handler for the coins that bounce and slide: bounces off an FL_COIN
 * (0x4f) puzzle manager found through mPuzzleManagerID once the coin has fallen
 * to its height, and otherwise off the floor. Each bounce bumps the bounce
 * count and scales the vertical speed by an fx32 factor that shrinks with it
 * (2/3, 1/3, then 0x555/0x1000) and halves the horizontal speed. On a sloped
 * floor it accelerates along the surface normal by sSlopeAccelByFloorClass for the
 * floor's class, caps the speed at 0x1c000 and steers toward the slope. The
 * coin settles (BEHAVIOR_RESTING) once its vertical speed is spent. */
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

/* Timer-only handler: counts down the disappear and no-collision timers and
 * kills the coin when the disappear timer reaches 1. */
void daCoin_c::StateRest() {
    DecIfAbove0_Short(&mDisappearTimer);
    DecIfAbove0_Byte(&mNoClsnTimer);
    if (mDisappearTimer == 1)
        KillAndTrackInDeathTable();
}

/* Waiting handler for a coin that starts inactive (the blue coins whose spawn
 * filter is under 8). Once event bit mSpawnFilter is set it becomes active,
 * re-enables its collider, rests, and takes its disappear timer from the
 * BC_SWITCH actor (0xa) if there is one, else 0xfa. */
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

/* Movement handler that stops the coin dead on contact: shared tail, zero
 * horizontal speed on a wall, and on the ground zero vertical speed and
 * gravity, then BEHAVIOR_RESTING. */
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
    /* Vtable slot 3. Releases the files this coin's own type loaded, gives up its
     * star-tracking slot, decrements the live-coin count on the FL_COIN puzzle
     * manager that spawned it and, unless it is disappearing on a timer, puts up
     * the collection sparkle a little above itself. */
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
        /* blinks while the disappear timer is below 0x2d */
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
    /* Plays the launch sound once, un-binds a blue coin from its area when it
     * appears, handles collection and Yoshi's mouth, then runs the handler
     * selected by mBehaviorType and refreshes the collider. */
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
    /* Vtable slot 0. mBehaviorType is the low nibble of param1 (9..15 become 1)
     * and selects the physics (launch speed, gravity, terminal velocity), the
     * floor state and the flag bits in mCoinFlags. The actor ID picks the coin
     * type (0x121 red, 0x122 blue, else yellow), which decides the models
     * loaded and whether a red coin claims a star-tracking slot. The rest builds
     * the two models, the shadow cylinder, the actor collider and the mesh
     * collider, then sets the disappear and no-collision timers.
     *
     * Launders kept: the three `mCoinFlags = (mCoinFlags & ~m) | v` stores
     * go through `*(u8 *)((int)&mCoinFlags)`. Spelled as the plain member,
     * each one changes the code (measured per site); the plain `&=`/`|=`
     * sites take the member as is. */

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
    /* Vtable slot 19. Each path hands the payout to a helper. */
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

/* Blue, red and yellow coin factories, in ROM order. */
daCoin_c *daCoin_c_classInit_BLUE_COIN() {
    return new daCoin_c();
}

daCoin_c *daCoin_c_classInit_RED_COIN() {
    return new daCoin_c();
}

daCoin_c *daCoin_c_classInit_COIN() {
    return new daCoin_c();
}

/* The three coin actor profiles. */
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

/* Per-behavior handler table (indexed by mBehaviorType). */
typedef void (daCoin_c::*CoinHandler)();

CoinHandler sCoinStates[9] = {
    &daCoin_c::StateDrop,        &daCoin_c::StateIdle,
    &daCoin_c::StateBounce,      &daCoin_c::StateSlideAwayFromMario,
    &daCoin_c::StateRest,        &daCoin_c::StateLaunchNearPlayer,
    &daCoin_c::StateBounce,      &daCoin_c::StateIdle,
    &daCoin_c::StateFollowTarget};

/* Initialized data this file is the only complete referrer for. */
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
