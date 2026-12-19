enum daBDonketu_c_AssetId {
    ASSET_BOSS_DONKETU_BMD = 0x02de,
    ASSET_DONKETU_DEAD_BCA = 0x02e0,
    ASSET_DONKETU_HIT_BCA = 0x02e1,
    ASSET_DONKETU_TURN_BCA = 0x02e2,
    ASSET_DONKETU_WALK_BCA = 0x02e3
};

#include "game/actors/boss/big_bully.h"
#include "game/actors/enemy/bully.h"
#include "base_types.h"
#include "game/game_decls.h"
#include "engine/collision/terrain_query_ground.h"
#include "audio/sound_player.h"
#include "engine/file/shared_file_ref.h"
#include "nitro/fx/fx_trigonometry.h"

#define ACTOR_DONKETU 215

#define BDONKETU_PARAM_MASK 0xf
#define BDONKETU_PARAM_BYTE1 0xff00
#define BDONKETU_BYTE_MASK 0xff
#define BDONKETU_STAR_MARKER 2
#define BDONKETU_STAR_SPAWN_KIND 4
#define BDONKETU_STAR_PARAM_FLAG 0x40
#define BDONKETU_PARAM_WITH_BULLIES 0x100
#define BDONKETU_RING_RADIUS 500
#define BDONKETU_NUM_BULLIES 3
#define BDONKETU_ALL_BULLIES_DONE 0xff
#define BDONKETU_BOSS_PHASE 4
#define BDONKETU_TURN_FRAMES 10
#define BDONKETU_TURN_STEP 0x700
#define BDONKETU_RUN_FRAMES 0x23

extern BullyResourceConfig sBDonketuFileTable;

daBDonketu_c *daBDonketu_c_classInit() {
    return new daBDonketu_c();
}

int daBDonketu_c::InitResources() {
    int result;

    mFileTable = &sBDonketuFileTable;
    result = InitResourcesCommon();
    mStarID = param1 & BDONKETU_PARAM_MASK;
    mTrackStarID = (s8)TrackStar(mStarID, BDONKETU_STAR_MARKER);
    mSecretSoundCounter = 0;

    if ((param1 & BDONKETU_PARAM_BYTE1) == BDONKETU_PARAM_WITH_BULLIES) {
        mNumBulliesKilled = 0;

        dBgCh_Gnd ground;
        Vector3 spawnPos;
        Vector3 probe;
        int i;
        int ang;

        {
            int tz = mPos.z;
            int ty = mPos.y + FX32_CONST(50);
            int tx = mPos.x;
            probe.x = tx;
            probe.y = ty;
            probe.z = tz;
        }
        ground.SetObjAndPos(probe, this);

        if (ground.DetectClsn() != 0) {
            spawnPos.y = ground.clsnY;
        }

        i = 0;
        ang = 0;
        do {
            int idx = (u16)(s16)ang >> 4;
            dActor_c *spawned;

            spawnPos.x = mPos.x + FX_SinIdx(idx) * BDONKETU_RING_RADIUS - FX32_CONST(100);
            spawnPos.z = mPos.z - FX_CosIdx(idx) * BDONKETU_RING_RADIUS;

            spawned = dActor_c::Spawn(ACTOR_DONKETU, -1, spawnPos, (Vector3_16 *)0, mAreaId, -1);
            if (spawned != 0) {
                ((daDonketu_c *)spawned)->mBigBullyID = uniqueID;
            } else {
                return 0;
            }

            i++;
            ang += DEG(120);
        } while (i < BDONKETU_NUM_BULLIES);
    } else {
        mNumBulliesKilled = BDONKETU_ALL_BULLIES_DONE;
    }
    return result;
}

int daBDonketu_c::Behavior() {
    u8 killed = mNumBulliesKilled;
    if (killed >= BDONKETU_BOSS_PHASE) {
        if (mSecretSoundCounter != 0) {
            if (Sound::PlaySecretSound(this, &mSecretSoundCounter) != 0)
                mSecretSoundCounter = 0;
        }
        return BehaviorCommon();
    }
    if (killed == BDONKETU_NUM_BULLIES) {
        int speed;
        int limit;
        if (Sound::PlaySecretSound(this, &mSecretSoundCounter) != 0)
            mSecretSoundCounter = 0;
        speed = mSpeed.y + mVertAccel;
        limit = mTerminalVelocity;
        if (speed >= limit)
            limit = speed;
        mSpeed.y = limit;
        mPos.y = mPos.y + mSpeed.y;
        UpdateWMClsn(mWithMeshClsn, 0);
        if (mWithMeshClsn.IsOnGround() != 0) {
            SpawnBossLandingDustHere(0);
            mNumBulliesKilled++;
        }
        UpdateModelAndShadow();
    }
    return 1;
}

int daBDonketu_c::Render() {
    if (mNumBulliesKilled >= BDONKETU_NUM_BULLIES)
        mAnmModel.Render(0);
    return 1;
}

void daBDonketu_c::UpdateDeathState() {
    int result = UpdateDeathSink();
    if (result == 0)
        return;
    TriplePoofDust();
    Vector3 pos;
    pos.x = mPos.x;
    pos.y = mPos.y;
    pos.z = mPos.z;
    pos.y += FX32_CONST(100);
    UntrackAndSpawnStar(mTrackStarID, (mStarID | BDONKETU_STAR_PARAM_FLAG) & BDONKETU_BYTE_MASK, pos, BDONKETU_STAR_SPAWN_KIND);
}

void daBDonketu_c::UpdateRunState() {
    if (mStateTimer < BDONKETU_TURN_FRAMES) {
        mHorzSpeed = 0;
        if (TurnTowardPlayer(BDONKETU_TURN_STEP))
            return;
        if (mStateTimer == BDONKETU_TURN_FRAMES - 1)
            mStateTimer = 0;
    } else {
        mHorzSpeed = FX32_CONST(20);
        if (mStateTimer > BDONKETU_RUN_FRAMES)
            mStateTimer = 0;
    }
}

ModelFile gBossDonketuModelFile(ASSET_BOSS_DONKETU_BMD);
AnimFile gdaBDonketuDonketuDeadAnimationFile(ASSET_DONKETU_DEAD_BCA);
AnimFile gdaBDonketuDonketuHitAnimationFile(ASSET_DONKETU_HIT_BCA);
AnimFile gdaBDonketuDonketuTurnAnimationFile(ASSET_DONKETU_TURN_BCA);
AnimFile gdaBDonketuDonketuWalkAnimationFile(ASSET_DONKETU_WALK_BCA);
