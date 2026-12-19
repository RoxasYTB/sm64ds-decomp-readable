//cpp
/* Notes: TurnTowardPlayer, UpdateDeathSink and
 * UpdateModelAndShadow are daOts_c members (d_a_ots.cpp). InitResources leaves spawnPos.y unset when
 * DetectClsn misses, as the ROM does.
 */

/* Runtime asset handles resolved through the overlay 0 file table. */
enum daBDonketu_c_AssetId {
    ASSET_BOSS_DONKETU_BMD = 0x02de,
    ASSET_DONKETU_DEAD_BCA = 0x02e0,
    ASSET_DONKETU_HIT_BCA = 0x02e1,
    ASSET_DONKETU_TURN_BCA = 0x02e2,
    ASSET_DONKETU_WALK_BCA = 0x02e3
};

#include "daBDonketu_c.h"
#include "daDonketu_c.h"
#include "types.h"
#include "decl_common.h"
#include "dBgCh_Gnd.h"
#include "Sound.h"
#include "SharedFilePtr.h"
#include "nitro/fx/fx_trig.h"

/* Actor ids, from symbols/actor_debug_names.tsv. */
#define ACTOR_DONKETU 215

#define BDONKETU_PARAM_MASK 0xf /* param1's low nibble: the star id */
#define BDONKETU_PARAM_BYTE1 0xff00
#define BDONKETU_BYTE_MASK 0xff
#define BDONKETU_STAR_MARKER 2 /* markerType */
#define BDONKETU_STAR_SPAWN_KIND 4 /* howToSpawnStar */
#define BDONKETU_STAR_PARAM_FLAG 0x40 /* or-ed into the star's spawnParam */
#define BDONKETU_PARAM_WITH_BULLIES 0x100 /* param1's second byte: spawn the three small bullies */
#define BDONKETU_RING_RADIUS 500 /* the bullies spawn this far from the boss, times sine and cosine */
#define BDONKETU_NUM_BULLIES 3
#define BDONKETU_ALL_BULLIES_DONE 0xff /* mNumBulliesKilled when no bullies were spawned */
#define BDONKETU_BOSS_PHASE 4 /* mNumBulliesKilled value from which the shared behavior runs */
#define BDONKETU_TURN_FRAMES 10
#define BDONKETU_TURN_STEP 0x700
#define BDONKETU_RUN_FRAMES 0x23

/* The Big Bully's resource block (daOts_c.h); overlay .data owns the bytes. */
extern BullyResourceConfig sBDonketuFileTable;

/* Factory for the BOSS_DONKETU profile. Written first so it emits last. */
daBDonketu_c *daBDonketu_c_classInit() {
    return new daBDonketu_c();
}

/* param1 bits 8..15 equal to 1 make this the boss with its three small
 * Bullies: they are spawned here, each told this actor's uniqueID, and
 * mNumBulliesKilled starts at 0. Any other setting starts it at 0xff, which
 * skips the small-Bully phase in Behavior. */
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

        /* Three DONKETU (actor 215), 0x5555 apart, at 500 times the sine
           and cosine of each angle. */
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

/* mNumBulliesKilled below 3: nothing to do. At 3 (all three small Bullies
 * dead) the boss drops in under gravity, and increments the count when it
 * lands. From 4 on, the shared daOts_c behavior runs. */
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
            /* Kept as the ROM-matching spelling: a pointer increment. */
            mNumBulliesKilled++;
        }
        UpdateModelAndShadow();
    }
    return 1;
}

/* Drawn once the small Bullies are dead. */
int daBDonketu_c::Render() {
    if (mNumBulliesKilled >= BDONKETU_NUM_BULLIES)
        mAnmModel.Render(0);
    return 1;
}

/* Once UpdateDeathSink reports nonzero: poof dust, and spawn the star
 * (0x40 | mStarID) 100 units above the actor. */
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

/* Charge timer, then run. Key function: the inline destructor emits no vtable. */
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

/* Retail construction order. mwcc emits __sinit_d_a_b_donketu.cpp. */
ModelFile gBossDonketuModelFile(ASSET_BOSS_DONKETU_BMD);
AnimFile gdaBDonketuDonketuDeadAnimationFile(ASSET_DONKETU_DEAD_BCA);
AnimFile gdaBDonketuDonketuHitAnimationFile(ASSET_DONKETU_HIT_BCA);
AnimFile gdaBDonketuDonketuTurnAnimationFile(ASSET_DONKETU_TURN_BCA);
AnimFile gdaBDonketuDonketuWalkAnimationFile(ASSET_DONKETU_WALK_BCA);
