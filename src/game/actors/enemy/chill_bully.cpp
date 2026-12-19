enum d_a_i_donketu_AssetId {
    ASSET_ICE_DONKETU_BMD = 0x02e4,
    ASSET_ICE_DONKETU_DEAD_BCA = 0x02e5,
    ASSET_ICE_DONKETU_HIT_BCA = 0x02e6,
    ASSET_ICE_DONKETU_TURN_BCA = 0x02e7,
    ASSET_ICE_DONKETU_WALK_BCA = 0x02e8
};

#include "game/actors/enemy/chill_bully.h"
#include "engine/file/shared_file_ref.h"

#define I_DONKETU_STAR_MARKER_TYPE 2
#define I_DONKETU_KILL_MODE 0
#define I_DONKETU_KILL_POOFS 2
#define I_DONKETU_STAR_PARAM_FLAG 0x40
#define I_DONKETU_BYTE_MASK 0xff
#define I_DONKETU_STAR_SPAWN_HOW 4
#define I_DONKETU_WINDUP_FRAMES 10
#define I_DONKETU_WINDUP_TURN_STEP 0x700
#define I_DONKETU_RUN_FRAMES 36

#define I_DONKETU_STAR_IDX_PARAM_MASK 0xf

extern BullyResourceConfig sIDonketuFileTable;

daIDonketu_c *daIDonketu_c_classInit(void) {
    return new daIDonketu_c();
}

int daIDonketu_c::InitResources() {
    mFileTable = &sIDonketuFileTable;
    int r = InitResourcesCommon();
    mStarIdx = param1 & I_DONKETU_STAR_IDX_PARAM_MASK;
    mStarSlot = TrackStar(mStarIdx, I_DONKETU_STAR_MARKER_TYPE);
    return r;
}

int daIDonketu_c::Behavior() {
    int r = UpdateKillByInvincibleChar(mWithMeshClsn, mAnmModel, I_DONKETU_KILL_MODE);
    if (r != 0) {
        if (r == I_DONKETU_KILL_POOFS) {
            Vector3 v;
            TriplePoofDust();
            v.x = mPos.x;
            v.y = mPos.y;
            v.z = mPos.z;
            v.y = v.y + FX32_CONST(100);
            UntrackAndSpawnStar(mStarSlot, (mStarIdx | I_DONKETU_STAR_PARAM_FLAG) & I_DONKETU_BYTE_MASK, v, I_DONKETU_STAR_SPAWN_HOW);
            MarkForDestruction();
        }
        return 1;
    }
    return BehaviorCommon();
}

void daIDonketu_c::UpdateDeathState() {
    int result = UpdateDeathSink();
    if (result == 0)
        return;
    TriplePoofDust();
    Vector3 pos;
    pos.x = mPos.x;
    pos.y = mPos.y;
    pos.z = mPos.z;
    pos.y += FX32_CONST(100);
    UntrackAndSpawnStar(mStarSlot, (mStarIdx | I_DONKETU_STAR_PARAM_FLAG) & I_DONKETU_BYTE_MASK, pos, I_DONKETU_STAR_SPAWN_HOW);
}

void daIDonketu_c::UpdateRunState() {
    if (mStateTimer < I_DONKETU_WINDUP_FRAMES) {
        mHorzSpeed = 0;
        if (TurnTowardPlayer(I_DONKETU_WINDUP_TURN_STEP))
            return;
        if (mStateTimer == I_DONKETU_WINDUP_FRAMES - 1)
            mStateTimer = 0;
    } else {
        mHorzSpeed = FX32_CONST(20);
        if (mStateTimer > I_DONKETU_RUN_FRAMES - 1)
            mStateTimer = 0;
    }
}

ModelFile gIceDonketuModelFile(ASSET_ICE_DONKETU_BMD);
AnimFile gIceDonketuDeadAnimationFile(ASSET_ICE_DONKETU_DEAD_BCA);
AnimFile gIceDonketuHitAnimationFile(ASSET_ICE_DONKETU_HIT_BCA);
AnimFile gIceDonketuTurnAnimationFile(ASSET_ICE_DONKETU_TURN_BCA);
AnimFile gIceDonketuWalkAnimationFile(ASSET_ICE_DONKETU_WALK_BCA);

BullyResourceConfig sIDonketuFileTable = {
    {&gIceDonketuModelFile, &gIceDonketuDeadAnimationFile, &gIceDonketuHitAnimationFile,
     &gIceDonketuTurnAnimationFile, &gIceDonketuWalkAnimationFile},
    0x5a000,
    0xaa000,
    0x2800,
    0,
    0x78000,
    0xa0000,
    0x5000,
    121,
};
