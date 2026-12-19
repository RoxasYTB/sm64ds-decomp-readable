#include "game/game_mode.h"
#include "base_types.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "game/actor/spawn_params.h"
#include "game/game_decls.h"
#include "game/actor/game_actor.h"
#include "game/player/player_actor.h"
#include "game/camera/camera.h"
#include "game/game_common.h"
#include "engine/math/calc.h"
#include "engine/collision/hitbox.h"
#include "engine/collision/terrain_query_ray.h"
#include "engine/collision/terrain_query_ground.h"
#include "audio/sound_player.h"
#include "game/actors/enemy/piranha_fireball.h"
#include "game/actors/object/number_display.h"
#include "game/actors/item/coin.h"
#include "engine/model/model_simple.h"
#include "engine/file/shared_file_ref.h"
#include "engine/math/course_random.h"
#include "engine/collision/view_culling.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/math/matrix_stack.h"
#include "audio/sound_ids.h"
#include "game/stage/area_ids.h"
#include "engine/link/wireless_session.h"

#define COIN_SPREAD_MIN_PERCENT   100
#define COIN_SPREAD_RANGE_PERCENT 50
#define NUM_COIN_KINDS            3
#define LANDING_FLAGS_HEAVY       0x380
#define LANDING_FLAGS_LIGHT       0x40
#define STAR_MARKER_POWER_STAR    2
#define STAR_MARKER_COLLECTED     3
#define NUM_STAR_MARKERS          12
#define NUM_WDW_WATER_HEIGHTS     3
#define SECRET_JINGLE_FRAMES      75
#define SMALL_SECRET_JINGLE_FRAMES 25
#define STAR_JINGLE_FRAMES        105
#define OBJ_NUMBER_VALUE_MASK     0xf
#define OBJ_NUMBER_SHOWN_PARAM    0x10
#define EGG_AIM_DISTANCE          FX32_CONST(20)

#define ACTOR_DIST_MAX 0x7fffffff
#define ACTOR_DIST_MIN 0x80000000
#ifdef SM64DS_MOD_OPT
#include "msl/msl_core.h"

static inline s64 DistSq(const Vector3 &a, fx32 x, fx32 y, fx32 z) {
    s64 dx = (s64)(fx32)(a.x - x);
    s64 dy = (s64)(fx32)(a.y - y);
    s64 dz = (s64)(fx32)(a.z - z);
    return dx * dx + dy * dy + dz * dz;
}

static inline bool WithinDist(const Vector3 &a, const Vector3 &b, s32 maxDist) {
    s32 limit = maxDist << 12;
    return limit > 0 && DistSq(a, b.x, b.y, b.z) < (s64)limit * limit;
}
#endif

#define ACTOR_WORLD_LIMIT 0x7d00000

#define ACTOR_ID_STAR        0xb2
#define ACTOR_ID_PLAYER      0xbf
#define ACTOR_ID_FPAKUN_BALL 0xfe
#define ACTOR_ID_COIN        0x120
#define ACTOR_ID_OBJ_NUMBER  0x14a
#define ACTOR_ID_SOUND_OBJ   0x167

namespace cstd {
s16 atan2(s32, s32);
}

extern Vector3 *gSpawnPos;
extern const Vector3_16 *gSpawnRot;
extern "C" {
int LinkedList_PushBack(void *list, void *node);
int LinkedList_Remove(void *list, void *node);
s16 gSpawnDeathTableID = -1;
int gFarthestPlayerDist = (int)0x80000000;
int gClosestPlayerDist = 0x7fffffff;
}

extern void *gActorInfoTable;
extern unsigned char gGameMode;

struct ActorList {
    fLiNdBa_c *first;
    fLiNdBa_c *last;

    ActorList() : first(0), last(0) {}

    fLiNdBa_c *FindByUniqueID(unsigned int key);
    fLiNdBa_c *FindNextByActorID(unsigned int key, fLiNdBa_c *after);
};
ActorList sActorList;

static inline int IsGameMode(int mode) {
    return gGameMode == mode;
}

dActor_c::dActor_c() : mActorListNode(this) {
    LinkedList_PushBack(&sActorList, &mActorListNode);
    {
        Vector3 *spawnPos = gSpawnPos;
        if (spawnPos) {
            mPos.x = spawnPos->x;
            mPos.y = spawnPos->y;
            mPos.z = spawnPos->z;
        }
    }
    {
        const Vector3_16 *spawnRot = gSpawnRot;
        if (spawnRot) {
            mAngle.x = spawnRot->x;
            mAngle.y = spawnRot->y;
            mAngle.z = spawnRot->z;
            spawnRot = gSpawnRot;
            mPrevAngle.x = spawnRot->x;
            mPrevAngle.y = spawnRot->y;
            mPrevAngle.z = spawnRot->z;
        }
    }
    mAreaId = gSpawnAreaID;
    mDeathTableID = gSpawnDeathTableID;
    {
        void **table = (void **)gActorInfoTable;
        int actorID = this->actorID;
        SpawnInfo<void> *info = (SpawnInfo<void> *)table[actorID];
        mFlags = info->actorFlags;
        {
            int clipDistance;
            int farDistance = info->farDistance;
            if (IsGameMode(GAME_MODE_CASTLE_FALL))
                clipDistance = info->clipDistance + FX32_CONST(2000);
            else
                clipDistance = info->clipDistance;
            SetRanges(info->clipOffsetY, info->clipRadius, clipDistance, farDistance);
        }
    }
    if (0) {
        Vector3s tmp[2];
    }
}

dActor_c::~dActor_c() {
    LinkedList_Remove(&sActorList, &mActorListNode);
}

static inline int IsFlagSet(dActor_c *actor, u32 bit) {
    return (actor->mFlags & bit) != 0;
}

bool dActor_c::BeforeInitResources()
{
    if (!IsFlagSet(this, ACTOR_FLAG_SPAWN_IF_DEAD) && GetBitInDeathTable() != 0) {
        MarkForDestruction();
        return true;
    }
    if (!fBase_c::BeforeInitResources())
        return false;
    return true;
}

void dActor_c::AfterInitResources(u32 vfSuccess)
{
    dBase_c::AfterInitResources(vfSuccess);
    mFlags |= ACTOR_MFLAG_NOT_VISIBLE;
}

int dActor_c::BeforeCleanupResources()
{
    if (fBase_c::BeforeCleanupResources() != 0)
        return 1;
    return 0;
}

void dActor_c::AfterCleanupResources(u32 vfSuccess)
{
    fBase_c::AfterCleanupResources(vfSuccess);
}

u8 IsAreaShowing(int areaId);

extern int gSessionState;
extern Matrix4x3 gViewMtx;
extern dClipper gClipper;
extern u8 gInCannonView;
extern u8 gGamePaused;
extern u8 gLevelClearScreenActive;
extern u8 gVsExitScreenActive;
extern u32 gActorUpdateMask;
extern daPly_c *gClosestPlayerCache;
extern daPly_c *gFarthestPlayerCache;

int dActor_c::BeforeBehavior()
{
    if (!fBase_c::BeforeBehavior())
        return 0;

    gClosestPlayerCache = 0;

    signed char areaId = mAreaId;
    if (areaId >= 0 && !IsAreaShowing(areaId)) {
        mFlags |= ACTOR_MFLAG_NOT_VISIBLE;
        mCamSpacePos.x = ACTOR_DIST_MAX;
        mCamSpacePos.y = ACTOR_DIST_MAX;
        mCamSpacePos.z = ACTOR_DIST_MAX;
        if (gSessionState == SESSION_NONE || (mFlags & ACTOR_MFLAG_NO_FORCE_THINK))
            return 0;
    } else {
        if (mClipRadius != 0) {
            Vector3 scaledPos;
            scaledPos.x = mPos.x >> 3;
            scaledPos.y = (mPos.y + mClipOffsetY) >> 3;
            scaledPos.z = mPos.z >> 3;
            MTX_MultVec43(&scaledPos, &gViewMtx, &mCamSpacePos);
        }
        if (mFlags & (ACTOR_MFLAG_CLIP_BEHAVIOR | ACTOR_MFLAG_CLIP_RENDER | ACTOR_MFLAG_NO_FORCE_THINK)) {
            int r = gClipper.ClipSphere(mCamSpacePos, mClipRadius, &mClipResult);
            int thresh = mClipDistance;
            if (gInCannonView)
                thresh <<= 1;
            if (r > thresh) {
                mFlags |= (ACTOR_MFLAG_OFF_SCREEN | ACTOR_MFLAG_BEYOND_FAR);
                if (mFlags & ACTOR_MFLAG_NO_FORCE_THINK)
                    return 0;
            } else {
                mFlags &= ~ACTOR_MFLAG_NOT_VISIBLE;
                if (r > mFarDistance)
                    mFlags |= ACTOR_MFLAG_BEYOND_FAR;
            }
        } else {
            mFlags &= ~ACTOR_MFLAG_NOT_VISIBLE;
        }
    }

    if (((gGamePaused | gLevelClearScreenActive | gVsExitScreenActive) & 0xff) != 0 ||
        (((mFlags & (ACTOR_MFLAG_CLIP_BEHAVIOR | ACTOR_MFLAG_OFF_SCREEN)) == (ACTOR_MFLAG_CLIP_BEHAVIOR | ACTOR_MFLAG_OFF_SCREEN) || (gActorUpdateMask != 0 && (mFlags & gActorUpdateMask) == 0)) &&
         gSessionState == SESSION_NONE))
        return 0;

    mPrevPos.x = mPos.x;
    mPrevPos.y = mPos.y;
    mPrevPos.z = mPos.z;
    return 1;
}

void dActor_c::AfterBehavior(u32 vfSuccess)
{
    fBase_c::AfterBehavior(vfSuccess);
}

int dActor_c::BeforeRender()
{
    u32 flags;

    if (!fBase_c::BeforeRender())
        return 0;

    flags = mFlags;
    if ((flags & ACTOR_MFLAG_AREA_HIDDEN) || ((flags & ACTOR_MFLAG_OFF_SCREEN) && (flags & ACTOR_MFLAG_CLIP_RENDER)))
        return 0;
    return 1;
}

void dActor_c::AfterRender(u32 vfSuccess)
{
    fBase_c::AfterRender(vfSuccess);
}

dActor_c *dActor_c::FindWithID(u32 id)
{
    fLiNdBa_c *node = sActorList.FindByUniqueID(id);
    if (node)
        return static_cast<dActor_c *>(node->owner);
    return 0;
}

dActor_c *dActor_c::FindWithActorID(u32 actorID, dActor_c *after) {
    fLiNdBa_c *node;
    if (after)
        node = sActorList.FindNextByActorID(actorID, &after->mActorListNode);
    else
        node = sActorList.FindNextByActorID(actorID, 0);
    if (node)
        return static_cast<dActor_c *>(node->owner);
    return 0;
}

dActor_c *dActor_c::Next(const dActor_c *after)
{
    fLiNdBa_c *node;
    if (after)
        node = after->mActorListNode.next;
    else
        node = sActorList.first;
    if (node)
        return static_cast<dActor_c *>(node->owner);
    return 0;
}

struct SpawnArg {
    void StageNextSpawn(const Vector3_16 *rot, s8 areaID, s16 deathTableID);
};

void SpawnArg::StageNextSpawn(const Vector3_16 *rot, s8 areaID, s16 deathTableID) {
    gSpawnPos = (Vector3 *)this;
    gSpawnRot = rot;
    gSpawnAreaID = areaID;
    gSpawnDeathTableID = deathTableID;
    gClosestPlayerCache = 0;
}

extern fBase_c *gCurrentScene;

dActor_c *dActor_c::Spawn(u32 actorID, u32 spawnParam, const Vector3 &pos,
                    const Vector3_16 *rot, s8 areaID, s16 deathTableID)
{
    ((SpawnArg *)&pos)->StageNextSpawn(rot, areaID, deathTableID);
    return (dActor_c *)dBase_c::Spawn(actorID, gCurrentScene, spawnParam, 2);
}

void dActor_c::SetRanges(fx32 clipOffsetY, fx32 clipRadius, fx32 clipDistance, fx32 farDistance) {
    mClipOffsetY = clipOffsetY;
    mClipRadius = clipRadius >> 3;
    mClipDistance = clipDistance >> 3;
    mFarDistance = farDistance >> 3;
}

void dActor_c::ClampPosToWorldBounds() {
    s32 v;
    v = mPos.x;
    if (v < -ACTOR_WORLD_LIMIT)
        mPos.x = -ACTOR_WORLD_LIMIT;
    else if (v > ACTOR_WORLD_LIMIT)
        mPos.x = ACTOR_WORLD_LIMIT;
    v = mPos.y;
    if (v < -ACTOR_WORLD_LIMIT)
        mPos.y = -ACTOR_WORLD_LIMIT;
    else if (v > ACTOR_WORLD_LIMIT)
        mPos.y = ACTOR_WORLD_LIMIT;
    v = mPos.z;
    if (v < -ACTOR_WORLD_LIMIT)
        mPos.z = -ACTOR_WORLD_LIMIT;
    else if (v > ACTOR_WORLD_LIMIT)
        mPos.z = ACTOR_WORLD_LIMIT;
}

void dActor_c::UpdatePosWithOnlySpeed(dCc_c *clsn) {
    VEC_Add(&mPos, &mSpeed, &mPos);
    if (clsn != 0) {
        mPos.x += clsn->pushback.x;
        mPos.z += clsn->pushback.z;
    }
    ClampPosToWorldBounds();
}

void dActor_c::UpdatePosWithHorzSpeedAndAng() {
    s32 horzSpeed = mHorzSpeed;
    if (horzSpeed == 0) {
        s32 vertSpeed = mSpeed.y + mVertAccel;
        s32 terminal = mTerminalVelocity;
        if (vertSpeed >= terminal)
            terminal = vertSpeed;
        mSpeed.x = 0;
        mSpeed.y = terminal;
        mSpeed.z = 0;
    } else {
        s32 vertSpeed;
        s32 accel;
        s32 terminal;
        s32 speedZ;
        s16 cosv;
        s32 next;
        s16 sinv;
        s32 speedX;
        cosv = FX_CosIdx((u16)mPrevAngle.y >> 4);
        vertSpeed = mSpeed.y;
        accel = mVertAccel;
        terminal = mTerminalVelocity;
        speedZ = FX_MUL(horzSpeed, cosv);
        next = vertSpeed + accel;
        if (next >= terminal)
            terminal = next;
        sinv = FX_SinIdx((u16)mPrevAngle.y >> 4);
        speedX = FX_MUL(horzSpeed, sinv);
        mSpeed.x = speedX;
        mSpeed.y = terminal;
        mSpeed.z = speedZ;
    }
}

void dActor_c::UpdatePos(dCc_c *clsn)
{
    UpdatePosWithHorzSpeedAndAng();
    UpdatePosWithOnlySpeed(clsn);
}

void dActor_c::DropShadowRadHeight(dExtShadowModel_c &shadow, Matrix4x3 &matrix, fx32 radius,
                                   fx32 depth, u8 opacity) {
    if (mFlags & 0x10)
        return;
    shadow.InitModel(&matrix, radius, depth, radius, opacity);
}

void dActor_c::DropShadowScaleXYZ(dExtShadowModel_c &shadow, Matrix4x3 &matrix, fx32 scaleX,
                                  fx32 scaleY, fx32 scaleZ, u8 opacity) {
    if (mFlags & ACTOR_MFLAG_BEYOND_FAR)
        return;
    shadow.InitModel(&matrix, scaleX, scaleY, scaleZ, opacity);
}

extern unsigned char gNumPlayers;
extern daPly_c *gPlayers[];

daPly_c *dActor_c::ClosestPlayer() {
    if (!gClosestPlayerCache) {
        gClosestPlayerDist = ACTOR_DIST_MAX;
        gFarthestPlayerDist = ACTOR_DIST_MIN;
        int i;
        for (i = 0; i < gNumPlayers; i++) {
            daPly_c *player = gPlayers[i];
            if (!player)
                continue;
            int dist = Vec3_Dist(&mPos, &player->mPos);
            if (dist < gClosestPlayerDist) {
                gClosestPlayerDist = dist;
                gClosestPlayerCache = player;
            }
            if (dist > gFarthestPlayerDist) {
                gFarthestPlayerDist = dist;
                gFarthestPlayerCache = player;
            }
        }
    }
    return gClosestPlayerCache;
}

daPly_c *dActor_c::ClosestNonVanishPlayer() {
    if (!gClosestPlayerCache) {
        gClosestPlayerDist = ACTOR_DIST_MAX;
        gFarthestPlayerDist = ACTOR_DIST_MIN;
        int i;
        for (i = 0; i < gNumPlayers; i++) {
            daPly_c *player = gPlayers[i];
            if (!player)
                continue;
            if (player->mIsVanish)
                continue;
            int dist = Vec3_Dist(&mPos, &player->mPos);
            if (dist < gClosestPlayerDist) {
                gClosestPlayerDist = dist;
                gClosestPlayerCache = player;
            }
            if (dist > gFarthestPlayerDist) {
                gFarthestPlayerDist = dist;
                gFarthestPlayerCache = player;
            }
        }
    }
    return gClosestPlayerCache;
}

s32 dActor_c::DistToCPlayer()
{
    ClosestPlayer();
    return gClosestPlayerDist;
}

s16 dActor_c::HorzAngleToCPlayer()
{
    ClosestPlayer();
    return Vec3_HorzAngle(&mPos, &gClosestPlayerCache->mPos);
}

s16 dActor_c::HorzAngleToCPlayerOrAng()
{
    dActor_c *player;

    ClosestPlayer();
    player = gClosestPlayerCache;
    if (player == 0)
        return mAngle.y;

    return Vec3_HorzAngle(&mPos, &player->mPos);
}

daPly_c *dActor_c::FarthestPlayer() {
    ClosestPlayer();
    return gFarthestPlayerCache;
}

s16 dActor_c::HorzAngleToFPlayer()
{
    ClosestPlayer();
    return Vec3_HorzAngle(&mPos, &gFarthestPlayerCache->mPos);
}

dActor_c *dActor_c::ClosestWithActorID(u32 actorID)
{
    dActor_c *actor = 0;
    dActor_c *closest = 0;
#ifdef SM64DS_MOD_OPT
    fx32 closestDist = ACTOR_DIST_MAX;
    s64 closestBound = (s64)closestDist * closestDist;

    for (;;) {
        actor = FindWithActorID(actorID, actor);
        if (!actor)
            break;

        if (actor != this) {
            s64 distSq = DistSq(mPos, actor->mPos.x, actor->mPos.y, actor->mPos.z);
            if (distSq < closestBound) {
                closestDist = cstd::sqrt((u64)distSq);
                closestBound = (s64)closestDist * closestDist;
                closest = actor;
            }
        }
    }
    return closest;
#else
    fx32 closestDist = ACTOR_DIST_MAX;

    for (;;) {
        actor = FindWithActorID(actorID, actor);
        if (!actor)
            break;

        if (actor != this) {
            fx32 dist = Vec3_Dist(&mPos, &actor->mPos);
            if (dist < closestDist) {
                closestDist = dist;
                closest = actor;
            }
        }
    }
    return closest;
#endif
}

s16 dActor_c::GetPitchAlongHeading(Vector3 *v, s16 angle) {
    s32 dir;
    s32 horzLen;

    dir = cstd::atan2(v->x, v->z);
    angle = (s16)(dir - angle);
    horzLen = Vec3_HorzLen(v);
    return cstd::atan2(FX_MUL(horzLen, FX_CosIdx((u16)angle >> 4)), v->y);
}

void dActor_c::SpawnCoins(const Vector3 &pos, s32 count, fx32 spread, s16 angle) {
    dActor_c *actor;
    s32 ang;
    s32 prev;
    s32 i;
    u32 r;
    s16 ang0;
    Vector3_16 *rot;
    s32 deathId;
    u32 id;
    u32 param;

    ang0 = angle;
    rot = 0;
    id = ACTOR_ID_COIN;
    param = 2;
    deathId = -1;
    prev = 0xff;

    if (count > 1) {
        if (spread < FX32_CONST(4))
            spread = FX32_CONST(4);
    }

    for (i = 0; i < count; i++) {
        actor = dActor_c::Spawn(id, param, pos, rot, mAreaId, deathId);

        if (actor != 0) {
            do {
                ang = (s32)(((u32)RandomIntInternal(&gActorRng.value) >> 16) << 27) >> 16;
            } while (ang == prev);

            r = RandomIntInternal(&gActorRng.value);
            r >>= 16;

            actor->mPrevAngle.x = 0;
            spread = ((u32)spread * ((r % COIN_SPREAD_RANGE_PERCENT) + COIN_SPREAD_MIN_PERCENT)) / COIN_SPREAD_MIN_PERCENT;
            prev = ang;
            actor->mPrevAngle.y = (s16)(ang0 + ang);
            actor->mPrevAngle.z = 0;
            actor->mHorzSpeed = spread;
        }
    }
}

extern const u16 sCoinActorIDs[4] = {0x120, 0x121, 0x122, 0};
extern const u32 sCoinValues[3] = {1, 2, 5};
void GiveCoins(s32 playerNo, s32 amount);

void dActor_c::GivePlayerCoins(daPly_c &player, u8 count, u32 coinKind) {
    if (&player == 0)
        return;
    if (count == 0)
        return;
    if (coinKind >= NUM_COIN_KINDS)
        return;

    if (player.mIsUnderwater)
        Sound::PlayBank3(NCS_SE_SCT_COIN_WATER, mCamSpacePos);
    else
        Sound::PlayBank3(NCS_SE_SCT_COIN_OUTDOOR, mCamSpacePos);

    s32 amount = count * sCoinValues[coinKind];
    GiveCoins(player.mPlayerNo, amount);
    player.Heal(amount << 8);

    const Vector3 *src = &player.mPos;
    Vector3 spawnPos;
    spawnPos.x = src->x;
    spawnPos.y = src->y;
    spawnPos.z = src->z;
    spawnPos.y = spawnPos.y + FX32_CONST(150);

    daCoin_c *coin =
        static_cast<daCoin_c *>(Spawn(sCoinActorIDs[coinKind], 8, spawnPos, 0, player.mAreaId, -1));
    if (coin != 0)
        coin->mFollowTarget = &player;
}

void dActor_c::PlayLandingSound(u32 flags) {
    if (flags & LANDING_FLAGS_HEAVY) {
        Sound::PlayBank0(NCS_SE_PT_HIT_H, mCamSpacePos);
        return;
    }
    if (flags & LANDING_FLAGS_LIGHT) {
        Sound::PlayBank0(NCS_SE_PT_HIT_S, mCamSpacePos);
        return;
    }
}

int dActor_c::JumpedOnByPlayer(dCc_c &clsn, daPly_c &player) {
    s32 vel = player.mSpeed.y;

    if (clsn.flags & (DCC_CHAR_MOVEMENT | DCC_CHAR_PROJECTILE)) {
        if (vel < 0 && player.mIsAirborne != 0 && mPos.y < player.mPos.y - FX32_CONST(10))
            return 1;
        return 0;
    } else {
        Vector3 pushback = clsn.pushback;
        if (vel < 0 && pushback.y < 0 && pushback.y > vel)
            return 1;
        return 0;
    }
}

int dActor_c::BumpedUnderneathByPlayer(daPly_c &player) {
    if (player.mIsAirborne != 0 && player.mSpeed.y > 0 && player.mPos.y < mPos.y)
        return 1;

    return 0;
}

bool dActor_c::IsPlayerInRange(s32 maxDist)
{
#ifdef SM64DS_MOD_OPT
    return WithinDist(mPos, ClosestPlayer()->mPos, maxDist);
#else
    daPly_c *closest = ClosestPlayer();

    return Vec3_Dist(&mPos, &closest->mPos) < (maxDist << 12);
#endif
}

bool dActor_c::IsPlayerInRange(fx32 posX, fx32 posY, fx32 posZ, s32 maxDist) {
#ifdef SM64DS_MOD_OPT
    const Vector3 &p = ClosestPlayer()->mPos;
    s32 limit = maxDist << 12;
    return limit > 0 && DistSq(p, posX, posY, posZ) < (s64)limit * limit;
#else
    Vector3 pos;
    pos.x = posX;
    pos.y = posY;
    pos.z = posZ;
    daPly_c *closest = ClosestPlayer();
    return Vec3_Dist(&pos, &closest->mPos) < (maxDist << 12);
#endif
}

bool dActor_c::IsPlayerInRange(const Vector3 &pos, s32 maxDist)
{
#ifdef SM64DS_MOD_OPT
    return WithinDist(pos, ClosestPlayer()->mPos, maxDist);
#else
    daPly_c *closest = ClosestPlayer();

    return Vec3_Dist(&pos, &closest->mPos) < (maxDist << 12);
#endif
}

s16 dActor_c::ReflectAngle(fx32 normalX, fx32 normalZ, s16 angToReflect) {
    s16 normalAngle = cstd::atan2(normalX, normalZ);
    s16 delta = (s16)((angToReflect + DEG(180)) - normalAngle);
    return (s16)(normalAngle - delta);
}

int dActor_c::GetSubtraction(short a, short b)
{
    int d = (short)(b - a);
    if (d == -0x8000)
        d = -0x7fff;
    if (d < 0)
        d = (short)(-d);
    return d;
}

dActor_c *dActor_c::FindEgg(dCc_c &clsn)
{
    u32 id = clsn.otherOwner;
    u32 flags;

    if (id != 0) {
        flags = clsn.hitFlags & DCC_EGG;
        if (flags != 0)
            return FindWithID(id);
    }
    return 0;
}

dActor_c *dActor_c::FindExplosionActor(dCc_c &clsn)
{
    u32 id = clsn.otherOwner;
    u32 flags;

    if (id != 0) {
        flags = clsn.hitFlags & DCC_EXPLOSION;
        if (flags != 0)
            return FindWithID(id);
    }
    return 0;
}

daPly_c *dActor_c::GetGrabbingPlayer(dCc_c *clsn) {
    u32 id = clsn->otherOwner;
    dActor_c *found;
    if (id != 0 && (found = dActor_c::FindWithID(id)) != 0 && (clsn->hitFlags & DCC_GRAB)) {
        int isPlayer = found->actorID == ACTOR_ID_PLAYER;
        if (isPlayer && ((daPly_c *)found)->TryGrab(*this))
            return (daPly_c *)found;
    }
    return 0;
}

dActor_c *dActor_c::SpawnFireball(const Vector3 &pos, const Vector3_16 *rot, fx32 horzSpeed,
                                  fx32 targetSpeed, u32 param1) {
    dActor_c *ball = dActor_c::Spawn(ACTOR_ID_FPAKUN_BALL, param1, pos, rot, mAreaId, -1);
    if (ball != 0) {
        ball->mHorzSpeed = horzSpeed;
        static_cast<daFPknBall_c *>(ball)->mTargetSpeed = targetSpeed;
    }
    return ball;
}

Matrix4x3 *dActor_c::UpdateCarry(daPly_c &player, const Vector3 &vec) {
    Vector3 t;
    t.x = 0;
    t.y = 0;
    t.z = 0;
    dExtSimpleModel_c *body = (dExtSimpleModel_c *)player.GetBodyModel();
    Matrix4x3 *bones = body->data.transforms;
    gScratchMtx = body->mat4x3;
    MTX_Concat43(&bones[14], &gScratchMtx, &gScratchMtx);
    t.x = gScratchMtx.t.x;
    t.y = gScratchMtx.t.y;
    t.z = gScratchMtx.t.z;
    mPrevAngle.y = player.mAngle.y;
    mAngle.y = mPrevAngle.y;
    Matrix4x3_FromTranslation(&gScratchMtx, t.x, t.y, t.z);
    Matrix4x3_ApplyInPlaceToRotationXYZExt(&gScratchMtx, mAngle.x, mAngle.y, mAngle.z);
    Vector3 asr;
    Vec3_Asr(&asr, const_cast<Vector3 *>(&vec), 3);
    Matrix4x3_ApplyInPlaceToTranslation(&gScratchMtx, asr.x, asr.y, asr.z);
    mPos.x = gScratchMtx.t.x;
    mPos.y = gScratchMtx.t.y;
    mPos.z = gScratchMtx.t.z;
    Vector3 lsl;
    Vec3_Lsl(&lsl, &mPos, 3);
    mPos.x = lsl.x;
    mPos.y = lsl.y;
    mPos.z = lsl.z;
    return &gScratchMtx;
}

extern dCamera_c *gCamera;

void dActor_c::Earthquake(const Vector3 &pos, fx32 magnitude) {
    gCamera->ShakeFromPoint(&pos, magnitude);
}

int dActor_c::OnYoshiTryEat()
{
    return 0;
}

void dActor_c::OnTurnIntoEgg(daPly_c &player) {
    KillAndTrackInDeathTable();
}

int dActor_c::Virtual50()
{
    return 1;
}

void dActor_c::OnGroundPounded(dActor_c &pounder)
{
}

void dActor_c::OnAttacked1(dActor_c &attacker) {}

void dActor_c::OnAttacked2(dActor_c &attacker) {}

void dActor_c::OnKicked(dActor_c &kicker)
{
}

void dActor_c::OnPushed(dActor_c &pusher) {}

void dActor_c::OnHitByCannonBlastedChar(dActor_c &attacker) {}

void dActor_c::OnHitByMegaChar(daPly_c &player) {}

void dActor_c::OnHitFromUnderneath(dActor_c &attacker) {}

int dActor_c::OnAimedAtWithEgg()
{
    return EGG_AIM_DISTANCE;
}

Vector3 dActor_c::OnAimedAtWithEggReturnVec()
{
    Vector3 result;
    result.x = mPos.x;
    result.y = mPos.y;
    result.z = mPos.z;
    result.y += OnAimedAtWithEgg();
    return result;
}

dActor_c *dActor_c::SpawnNumber(const Vector3 &pos, u32 value, bool packLowNibble, u16 delay,
                                dActor_c *owner) {
    daObjNumber_c *number;

    if (packLowNibble)
        number =
            static_cast<daObjNumber_c *>(Spawn(ACTOR_ID_OBJ_NUMBER, (value & OBJ_NUMBER_VALUE_MASK) | OBJ_NUMBER_SHOWN_PARAM, pos, 0, mAreaId, -1));
    else
        number = static_cast<daObjNumber_c *>(Spawn(ACTOR_ID_OBJ_NUMBER, value, pos, 0, mAreaId, -1));

    if (number == 0)
        return number;

    number->mDelay = delay;
    return number->SetOwner(owner);
}

extern u8 gCurrentStarId;
extern s8 gCurrentSublevel;
extern dActor_c *STAR_MARKERS[12];
void SetStarMarker(s32 slot, dActor_c *actor, s32 markerType);
int IsStarCollectedInCurLevel(s32 starIdx);

s32 dActor_c::TrackStar(u32 starIdx, u32 markerType)
{
    s32 type = markerType;

    if (markerType == STAR_MARKER_POWER_STAR) {
        if (starIdx != gCurrentStarId) {
            if (SublevelToLevel(gCurrentSublevel) <= COURSE_RAINBOW_CRUISE)
                return -1;
        }
        if (IsStarCollectedInCurLevel(starIdx))
            type = STAR_MARKER_COLLECTED;
    }

    s8 slot;
    for (slot = 0; slot < NUM_STAR_MARKERS; slot++) {
        if (STAR_MARKERS[slot] == 0) {
            SetStarMarker(slot, this, type);
            return slot;
        }
    }
    return -1;
}

void dActor_c::UntrackStar(s8 &starID)
{
    s8 slot = starID;
    if (slot < 0)
        return;

    SetStarMarker(slot, 0, STAR_MARKER_POWER_STAR);
    starID = -1;
}

dActor_c *dActor_c::UntrackAndSpawnStar(s8 &trackStarID, u32 starID,
                                  const Vector3 &spawnPos, u8 howToSpawnStar)
{
    UntrackStar(trackStarID);

    return Spawn(ACTOR_ID_STAR, starID | (howToSpawnStar << 4), spawnPos, 0,
                 mAreaId, -1);
}

extern unsigned char gLevelEntryBand;
extern const int sWdwWaterHeights[3] = {
    0x2d000,
    0x3e8000,
    0xabe000,
};

s32 dActor_c::GetWaterHeightWDW()
{
    s32 height = mPos.y;
    if (gCurrentSublevel == SUBLEVEL_WATER_CITY && mAreaId == 0) {
        unsigned int level = gLevelEntryBand;
        if (level >= NUM_WDW_WATER_HEIGHTS)
            level = NUM_WDW_WATER_HEIGHTS - 1;
        height = sWdwWaterHeights[level];
    }
    return height;
}

extern ModelFile gCoinBluePoly4ModelFile;
extern ModelFile gCoinBluePoly32ModelFile;

void dActor_c::LoadBlueCoinModel() {
    dExtSimpleModel_c::LoadFile(gCoinBluePoly4ModelFile);
    dExtSimpleModel_c::LoadFile(gCoinBluePoly32ModelFile);
}

void dActor_c::UnloadBlueCoinModel() {
    gCoinBluePoly4ModelFile.Release();
    gCoinBluePoly32ModelFile.Release();
}

void dActor_c::PoofDust()
{
    Vector3 pos;
    pos.x = mPos.x;
    pos.y = mPos.y;
    pos.z = mPos.z;
    PoofDustAt(pos);
}

void dActor_c::PoofDustAt(const Vector3 &pos)
{
    Particle::System::NewSimple(kPtclPoofDustA, pos.x, pos.y, pos.z);
    Particle::System::NewSimple(kPtclPoofDustB, pos.x, pos.y, pos.z);
}

void dActor_c::TriplePoofDust()
{
    Vector3 pos;
    pos.x = mPos.x;
    pos.y = mPos.y;
    pos.z = mPos.z;
    TriplePoofDustAt(pos);
}

void dActor_c::TriplePoofDustAt(const Vector3 &pos)
{
    Particle::System::NewSimple(kPtclTriplePoofA, pos.x, pos.y, pos.z);
    Particle::System::NewSimple(kPtclTriplePoofB, pos.x, pos.y, pos.z);
    Particle::System::NewSimple(kPtclTriplePoofC, pos.x, pos.y, pos.z);
}

void dActor_c::SmallPoofDust()
{
    Vector3 pos;
    pos.x = mPos.x;
    pos.y = mPos.y;
    pos.z = mPos.z;
    DisappearPoofDustAt(pos);
}

void dActor_c::DisappearPoofDustAt(const Vector3 &pos)
{
    Particle::System::NewSimple(kPtclDisappearPoofA, pos.x, pos.y, pos.z);
    Particle::System::NewSimple(kPtclDisappearPoofB, pos.x, pos.y, pos.z);
}

int dActor_c::SpawnGroundPuffHere(int doRaycast) {
    Vector3 pos;
    pos.x = mPos.x;
    pos.y = mPos.y;
    pos.z = mPos.z;
    return SpawnGroundPuff(&pos, doRaycast);
}

int dActor_c::SpawnGroundPuff(Vector3 *pos, int doRaycast) {
    if (doRaycast) {
        dBgCh_Gnd rc;
        pos->y += FX32_CONST(50);
        rc.SetObjAndPos(*pos, 0);
        if (rc.DetectClsn())
            pos->y = rc.clsnY;
    }
    pos->y += FX32_CONST(25);
    return (int)Particle::System::NewSimple(kPtclGroundPuff, pos->x, pos->y, pos->z);
}

void dActor_c::LandingDust(bool doRaycast)
{
    Vector3 pos;
    pos.x = mPos.x;
    pos.y = mPos.y;
    pos.z = mPos.z;
    HugeLandingDustAt(pos, doRaycast);
}

void dActor_c::HugeLandingDustAt(Vector3 &pos, bool doRaycast) {
    if (doRaycast) {
        dBgCh_Gnd rc;
        pos.y += FX32_CONST(50);
        rc.SetObjAndPos(pos, 0);
        if (rc.DetectClsn())
            pos.y = rc.clsnY;
    }
    pos.y += FX32_CONST(40);
    Particle::System::NewSimple(kPtclLandingDust, pos.x, pos.y, pos.z);
}

void dActor_c::HugeLandingDust(bool doRaycast)
{
    Vector3 pos;
    pos.x = mPos.x;
    pos.y = mPos.y;
    pos.z = mPos.z;
    LandingDustAt(pos, doRaycast);
}

void dActor_c::LandingDustAt(Vector3 &pos, bool doRaycast) {
    if (doRaycast) {
        dBgCh_Gnd rc;
        pos.y += FX32_CONST(50);
        rc.SetObjAndPos(pos, 0);
        if (rc.DetectClsn())
            pos.y = rc.clsnY;
    }
    pos.y += FX32_CONST(90);
    Particle::System::NewSimple(kPtclHugeLandingDust, pos.x, pos.y, pos.z);
}

void dActor_c::SpawnBossLandingDustHere(int doRaycast) {
    Vector3 pos;
    pos.x = mPos.x;
    pos.y = mPos.y;
    pos.z = mPos.z;
    SpawnBossLandingDust(&pos, doRaycast);
}

void *dActor_c::SpawnBossLandingDust(Vector3 *pos, int doRaycast) {
    if (doRaycast) {
        dBgCh_Gnd rc;
        pos->y += FX32_CONST(50);
        rc.SetObjAndPos(*pos, 0);
        if (rc.DetectClsn())
            pos->y = rc.clsnY;
    }
    pos->y += FX32_CONST(120);
    return Particle::System::NewSimple(kPtclBossLandingDust, pos->x, pos->y, pos->z);
}

unsigned int DeathTable_GetBit(int id);

int dActor_c::GetBitInDeathTable()
{
    return DeathTable_GetBit(mDeathTableID);
}

void DeathTable_SetBit(int id);

void dActor_c::TrackInDeathTable()
{
    DeathTable_SetBit(mDeathTableID);
}

extern "C" void DeathTable_ClearBit(int id);

void dActor_c::UntrackInDeathTable()
{
    DeathTable_ClearBit(mDeathTableID);
}

void dActor_c::KillAndTrackInDeathTable()
{
    TrackInDeathTable();
    MarkForDestruction();
}

dActor_c *dActor_c::SpawnSoundObj(u32 soundObjParam) {
    return Spawn(ACTOR_ID_SOUND_OBJ, soundObjParam, mPos, 0, mAreaId, -1);
}

static const int kPoolDist = 0x8777;
namespace Sound {
int PlaySecretSound(dActor_c *actor, u16 *counter) {
    if (*counter < SECRET_JINGLE_FRAMES) {
        Sound::PlaySub(NCS_BGM_NAZO, SOUND_VOLUME_DUCKED, SOUND_VOLUME_MAX, FX32_CONST(107), 0);
        *counter += 1;
    } else if (Sound::PlaySub(NCS_BGM_NAZO, SOUND_VOLUME_MAX, 0, kPoolDist, 0)) {
        return 1;
    }
    return 0;
}
}

namespace Sound {
int PlaySmallSecretSound(dActor_c *actor, u16 *counter) {
    if (*counter < SMALL_SECRET_JINGLE_FRAMES) {
        Sound::PlaySub(NCS_BGM_HAPPY, SOUND_VOLUME_DUCKED, SOUND_VOLUME_MAX, FX32_CONST(107), 0);
        *counter += 1;
    } else if (Sound::PlaySub(NCS_BGM_HAPPY, SOUND_VOLUME_MAX, 0, kPoolDist, 0)) {
        return 1;
    }
    return 0;
}
}

int PlayStarSound(dActor_c *actor, u16 *counter) {
    if (*counter < STAR_JINGLE_FRAMES) {
        Sound::PlaySub(NCS_BGM_STAR, SOUND_VOLUME_DUCKED, SOUND_VOLUME_MAX, FX32_CONST(107), 0);
        *counter += 1;
    } else if (Sound::PlaySub(NCS_BGM_STAR, SOUND_VOLUME_MAX, 0, kPoolDist, 0)) {
        return 1;
    }
    return 0;
}

void dActor_c::MakeVanishLuigiWork(dCc_c &clsn)
{
    daPly_c *player;

    clsn.flags &= ~DCC_CHAR_MOVEMENT;

    player = ClosestPlayer();
    if (player == 0)
        return;

    if (player->mIsVanish)
        clsn.flags |= DCC_CHAR_MOVEMENT;
}

void dActor_c::MakeVanishLuigiWorkByPtr(dCc_c *clsn) {
    daPly_c *player;

    clsn->flags &= ~DCC_CHAR_MOVEMENT;
    player = ClosestPlayer();
    if (player == 0)
        return;
    if (player->mIsVanish)
        clsn->flags |= DCC_CHAR_MOVEMENT;
}

int dActor_c::IsTooFarAwayFromPlayer(fx32 threshold) {
    if (gSessionState == SESSION_NONE) {
        int offScreen = (mFlags & ACTOR_MFLAG_OFF_SCREEN) != 0;
        if (offScreen != 0) {
            if (DistToCPlayer() >= threshold)
                return 1;
        }
    }
    return 0;
}

int SurfaceInfo_GetNormal(int surface);

bool dActor_c::DetectRaycastClsn(Vector3 &start, Vector3 &end, bool storeHitPos)
{
    dBgCh_Lin ray;
    ray.SetObjAndLine(start, end, 0);
    if (ray.DetectClsn()) {
        if (storeHitPos) {
            Vector3 *hitPos = &ray.lineEnd;
            Vector3 *normal = (Vector3 *)SurfaceInfo_GetNormal((int)&ray.surface);
            int x = hitPos->x + normal->x;
            int z = hitPos->z + normal->z;
            int y = hitPos->y + normal->y;
            end.x = x;
            end.y = y;
            end.z = z;
        }
        return true;
    }
    return false;
}

u8 gVsCourseIndex[0x184];

