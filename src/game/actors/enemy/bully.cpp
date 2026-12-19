enum daDonketu_c_AssetId {
    ASSET_DONKETU_BMD = 0x02df,
    ASSET_DONKETU_DEAD_BCA = 0x02e0,
    ASSET_DONKETU_HIT_BCA = 0x02e1,
    ASSET_DONKETU_TURN_BCA = 0x02e2,
    ASSET_DONKETU_WALK_BCA = 0x02e3
};

#include "game/actors/enemy/bully.h"
#include "game/game_common.h"
#include "game/actors/boss/big_bully.h"
#include "game/game_decls.h"
#include "engine/file/shared_file_ref.h"
#include "audio/sound_player.h"
#include "engine/math/course_random.h"
#include "engine/math/calc.h"
#include "audio/sound_ids.h"

#define ACTOR_COIN 288

#define DONKETU_KILL_MODE 3
#define DONKETU_KILL_WITH_COINS 2
#define DONKETU_ROT_JITTER_MASK 0x3ff
#define DONKETU_COIN_SPAWN_PARAM 2
#define DONKETU_TURN_FRAMES 10
#define DONKETU_TURN_STEP 0x700
#define DONKETU_RUN_FRAMES 44
#define DONKETU_STEP_FRAME_1 4
#define DONKETU_STEP_FRAME_2 7

extern BullyResourceConfig sDonketuFileTable;

daDonketu_c *daDonketu_c_classInit() {
    return new daDonketu_c();
}

int daDonketu_c::InitResources() {
    mBigBullyID = 0;
    mFileTable = &sDonketuFileTable;
    return InitResourcesCommon();
}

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

ModelFile gDonketuModelFile(ASSET_DONKETU_BMD);
AnimFile gDonketuDeadAnimationFile(ASSET_DONKETU_DEAD_BCA);
AnimFile gDonketuHitAnimationFile(ASSET_DONKETU_HIT_BCA);
AnimFile gDonketuTurnAnimationFile(ASSET_DONKETU_TURN_BCA);
AnimFile gDonketuWalkAnimationFile(ASSET_DONKETU_WALK_BCA);
