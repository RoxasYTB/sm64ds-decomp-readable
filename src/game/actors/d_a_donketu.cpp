//cpp
// Notes (measured spellings that do not match):
// - Behavior and UpdateDeathState each build the coin position in separate
//   locals. `pos.y = mPos.y + 0x136000` costs 9 words of Behavior.
// - The four Play*Sound methods call Sound.h's PlayBank3SoundAt, the
//   position-relative sound veneer, with mCamSpacePos.
// - TurnTowardPlayer and UpdateDeathSink are daOts_c's shared steppers
//   and keep their labels with that class. g_profile_DONKETU is not in this
//   TU.

/* Runtime asset handles resolved through the overlay 0 file table. */
enum daDonketu_c_AssetId {
    ASSET_DONKETU_BMD = 0x02df,
    ASSET_DONKETU_DEAD_BCA = 0x02e0,
    ASSET_DONKETU_HIT_BCA = 0x02e1,
    ASSET_DONKETU_TURN_BCA = 0x02e2,
    ASSET_DONKETU_WALK_BCA = 0x02e3
};

#include "daDonketu_c.h"
#include "common.h"
#include "daBDonketu_c.h"
#include "decl_common.h"
#include "SharedFilePtr.h"
#include "Sound.h"
#include "LevelRng.h"
#include "math/CalcLib.h"
#include "sound_data.h"

/* Actor ids, from symbols/actor_debug_names.tsv. */
#define ACTOR_COIN 288

#define DONKETU_KILL_MODE 3 /* last argument of UpdateKillByInvincibleChar */
#define DONKETU_KILL_WITH_COINS 2 /* its result that makes it drop a coin */
#define DONKETU_ROT_JITTER_MASK 0x3ff
#define DONKETU_COIN_SPAWN_PARAM 2 /* spawnParam */
#define DONKETU_TURN_FRAMES 10
#define DONKETU_TURN_STEP 0x700
#define DONKETU_RUN_FRAMES 44
#define DONKETU_STEP_FRAME_1 4 /* animation frames that play the step sound */
#define DONKETU_STEP_FRAME_2 7

/* The Bully's resource block (daOts_c.h); overlay .data owns the bytes. */
extern BullyResourceConfig sDonketuFileTable;

/* DONKETU factory. Written first so it emits last. */
daDonketu_c *daDonketu_c_classInit() {
    return new daDonketu_c();
}

int daDonketu_c::InitResources() {
    mBigBullyID = 0;
    mFileTable = &sDonketuFileTable;
    return InitResourcesCommon();
}

/* 0 runs the shared worker, 1 is already handled, 2 drops a coin (actor
 * 0x120, subtype 2) and bumps the Big Bully's kill count. The same drop is
 * written again in UpdateDeathState. The coin faces mPrevAngle.y + 0x8000
 * plus a 10-bit roll, and launches upward.
 */
int daDonketu_c::Behavior() {
    int outcome = UpdateKillByInvincibleChar(mWithMeshClsn, mAnmModel, DONKETU_KILL_MODE);
    if (outcome != 0) {
        if (outcome == DONKETU_KILL_WITH_COINS) {
            Vector3 pos(mPos.x, mPos.y + FX32_CONST(310), mPos.z);
            u32 roll = RandomIntInternal(&gActorRng.value);
            int yrot = mPrevAngle.y + DEG(180) + ((roll >> 8) & DONKETU_ROT_JITTER_MASK);
            Vector3_16 rot;
            rot.x = 0;
            rot.z = 0;
            rot.y = yrot;

            dActor_c *coin = dActor_c::Spawn(ACTOR_COIN, DONKETU_COIN_SPAWN_PARAM, pos, &rot, mAreaId, -1);
            if (coin) {
                coin->mHorzSpeed = FX32_CONST(10);
                coin->mSpeed.x = 0;
                coin->mSpeed.y = FX32_CONST(80);
                coin->mSpeed.z = 0;
            }
            daBDonketu_c *bigBully = (daBDonketu_c *)dActor_c::FindWithID(mBigBullyID);
            if (bigBully)
                bigBully->mNumBulliesKilled++;
        }
        return 1;
    }
    return BehaviorCommon();
}

/* The state-4 half of the same drop Behavior does for the invincible-char kill.
 * UpdateDeathSink is the shared daOts_c death-animation step: it returns 0
 * while the bully is still falling apart, and the coin goes out on the frame it
 * finally returns non-zero. */
void daDonketu_c::UpdateDeathState() {
    if (UpdateDeathSink() == 0)
        return;
    int pz = mPos.z;
    int py = mPos.y + FX32_CONST(310);
    int px = mPos.x;
    Vector3 pos;
    pos.x = px;
    pos.y = py;
    pos.z = pz;
    u32 roll = RandomIntInternal(&gActorRng.value);
    Vector3_16 rot;
    s16 ang = (mPrevAngle.y + DEG(180) + ((roll >> 8) & DONKETU_ROT_JITTER_MASK));
    rot.x = 0;
    rot.z = 0;
    rot.y = ang;
    dActor_c *coin = dActor_c::Spawn(ACTOR_COIN, DONKETU_COIN_SPAWN_PARAM, pos, &rot, mAreaId, -1);
    if (coin) {
        coin->mHorzSpeed = FX32_CONST(10);
        coin->mSpeed.x = 0;
        coin->mSpeed.y = FX32_CONST(80);
        coin->mSpeed.z = 0;
    }
    dActor_c *spawner = dActor_c::FindWithID(mBigBullyID);
    if (spawner) {
        daBDonketu_c *bigBully = (daBDonketu_c *)spawner;
        bigBully->mNumBulliesKilled++;
    }
}

/* Below ten ticks the bully stands still and plays the wind-up through the
 * shared daOts_c stepper; from ten on it charges at 0xf000 and the cycle timer
 * wraps at 0x2c. The Big Bully's override is the same shape with a faster charge
 * and a shorter cycle. The ROM uses r0 as a scratch register in both arms, which
 * mwcc only does when nothing is returned, so the slot is void. */
void daDonketu_c::UpdateRunState() {
    if (mStateTimer < DONKETU_TURN_FRAMES) {
        mHorzSpeed = 0;
        if (TurnTowardPlayer(DONKETU_TURN_STEP))
            return;
        if (mStateTimer == DONKETU_TURN_FRAMES - 1)
            mStateTimer = 0;
    } else {
        mHorzSpeed = FX32_CONST(15);
        if (mStateTimer > DONKETU_RUN_FRAMES)
            mStateTimer = 0;
    }
}

/* Frames 4 and 7 of the walk cycle are the two footfalls. */
void daDonketu_c::PlayStepSound() {
    if (mAnmModel.WillHitFrame(DONKETU_STEP_FRAME_1) == 0) {
        if (mAnmModel.WillHitFrame(DONKETU_STEP_FRAME_2) == 0)
            return;
    }
    PlayBank3SoundAt(NCS_SE_SCT_DON_WALK, &mCamSpacePos);
}

void daDonketu_c::PlayHitSound() {
    PlayBank3SoundAt(NCS_SE_SCT_DON_HIT, &mCamSpacePos);
}

void daDonketu_c::PlayShellHitSound() {
    PlayBank3SoundAt(NCS_SE_SCT_DON_ATTACK, &mCamSpacePos);
}

void daDonketu_c::PlayDeathSound() {
    PlayBank3SoundAt(NCS_SE_SCT_DON_FALL, &mCamSpacePos);
}

/* The small Bully's model and animation handles, in the sinit call order the
 * sDonketuFileTable file table repeats. */
ModelFile gDonketuModelFile(ASSET_DONKETU_BMD);
AnimFile gDonketuDeadAnimationFile(ASSET_DONKETU_DEAD_BCA);
AnimFile gDonketuHitAnimationFile(ASSET_DONKETU_HIT_BCA);
AnimFile gDonketuTurnAnimationFile(ASSET_DONKETU_TURN_BCA);
AnimFile gDonketuWalkAnimationFile(ASSET_DONKETU_WALK_BCA);
