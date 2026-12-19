#include "game/actors/object/jet_stream.h"
#include "engine/file/shared_file_ref.h"
#include "game/player/player_actor.h"
#include "game/actors/object/water_ring.h"
#include "engine/model/model_simple.h"
#include "audio/sound_player.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "nitro/fx/fx_types.h"
#include "audio/sound_ids.h"
#include "game/stage/area_ids.h"

#pragma defer_codegen off

#define ACTOR_STAR 178
#define ACTOR_WATER_RING 244
#define WATER_HAKIDASI_RINGS_NEEDED 5
#define WATER_HAKIDASI_RINGS_DONE 0xa
#define WATER_HAKIDASI_RING_SPAWN_INTERVAL 80
#define WATER_HAKIDASI_REWARD_DELAY 30
#define WATER_HAKIDASI_STAR_NO_MARKER 0x40
#define WATER_HAKIDASI_RING_PARAM 2
#define WATER_HAKIDASI_RING_TILT 0x4000
#define WATER_HAKIDASI_STAR_ID_MASK 0xf
#define WATER_HAKIDASI_KIND_MASK 0xf
#define WATER_HAKIDASI_PUSH_DIVISOR 30

extern daWater_Hakidasi_c::State sHakidasiState;

extern "C" {
extern int SublevelToLevel(int);
}
extern int IsStarCollected(int r0, int r1);

extern ModelFile gWRingModelFile;
extern ModelFile gNumberModelFile;
extern signed char gCurrentSublevel;
extern unsigned char gCurrentStarId;

daWater_Hakidasi_c::~daWater_Hakidasi_c() {}

int daWater_Hakidasi_c::State0() {
    Vector3 vec;
    Vector3 delta;
    Vector3 rewardPos;
    Vector3 hitPos1;
    Vector3 hitPos2;
    daPly_c *player;
    int dist;
    daWater_Ring_c *ring;
    int i;
    dActor_c *hit;
    int uid;
    Vector3 *playerPos;
    Vector3 *posp;

    player = ClosestPlayer();
    if (player != 0 && player->mIsMetal == 0) {
        dist = DistToCPlayer();
        if (dist < FX32_CONST(1000)) {
            dist = (FX32_CONST(1000) - dist) / WATER_HAKIDASI_PUSH_DIVISOR;
            vec.x = 0;
            vec.y = 0;
            vec.z = dist;
            delta.x = 0;
            delta.y = 0;
            delta.z = 0;
            Matrix4x3_FromRotationY(&gScratchMtx, (s16)(HorzAngleToCPlayer() + DEG(180)));
            Matrix4x3_ApplyInPlaceToRotationX(&gScratchMtx, -DEG(90));
            MTX_MultVec43(&vec, &gScratchMtx, &delta);
            playerPos = &player->mPos;
            vec.x = playerPos->x;
            vec.y = playerPos->y;
            vec.z = playerPos->z;
            vec.x += delta.x;
            vec.y += delta.y;
            vec.z += delta.z;
            player->mPos.x = vec.x;
            player->mPos.y = vec.y;
            player->mPos.z = vec.z;
        }
        mdCcAc_c.Clear();
        mdCcAc_c.dCc_c::Update();
        if (dist > FX32_CONST(2000) && mRingsPassed < WATER_HAKIDASI_RINGS_NEEDED) {
            mRingsPassed = 0;
        }
    }

    if (mNoRings == 0) {
        mParticle =
            Particle::System::New(mParticle, kPtclWaterSpoutRings, mPos.x, mPos.y, mPos.z, 0, 0);
        if (mRingsPassed < WATER_HAKIDASI_RINGS_NEEDED) {
            if (mStateTimer == 0) {
                Vector3_16 rot = mAngle;
                rot.x += WATER_HAKIDASI_RING_TILT;
                ring = static_cast<daWater_Ring_c *>(
                    dActor_c::Spawn(ACTOR_WATER_RING, WATER_HAKIDASI_RING_PARAM, mPos, &rot, mAreaId, -1));
                if (ring != 0) {
                    mSpawnedIDs[mSpawnedHead] = ring->uniqueID;
                    mSpawnedHead++;
                    if (mSpawnedHead >= SPAWNED_RING_NUM) {
                        mSpawnedHead = 0;
                    }
                    ring->mSpawner = this;
                    ring->mSpeed.x = 0;
                    ring->mSpeed.y = FX32_CONST(5);
                    ring->mSpeed.z = 0;
                }
                mStateTimer = WATER_HAKIDASI_RING_SPAWN_INTERVAL;
            }
            hit = mPassedRing;
            if (hit != 0) {
                if (mRingsPassed == 0) {
                    uid = hit->uniqueID;
                    for (i = 0; i < SPAWNED_RING_NUM; i++) {
                        u32 slot = mSpawnedIDs[i];
                        if (slot == uid) {
                            mMatchedSlot = i;
                            mRingsPassed++;
                            Sound_PlayBank2_2D(NCS_SE_SYS_SECRETPOINT);
                            hit = mPassedRing;
                            posp = &hit->mPos;
                            hitPos1.x = posp->x;
                            hitPos1.y = posp->y;
                            hitPos1.z = posp->z;
                            SpawnNumber(hitPos1, mRingsPassed, 0, 0, 0);
                            mPassedRing = 0;
                            return 1;
                        }
                    }
                } else {
                    mMatchedSlot++;
                    if (mMatchedSlot >= SPAWNED_RING_NUM) {
                        mMatchedSlot = 0;
                    }
                    {
                        uid = mPassedRing->uniqueID;
                        i = mMatchedSlot;
                        while (1) {
                            u32 slot = mSpawnedIDs[i];
                            if (slot == uid) {
                                mRingsPassed++;
                                Sound_PlayBank2_2D(NCS_SE_SYS_SECRETPOINT);
                                hit = mPassedRing;
                                posp = &hit->mPos;
                                hitPos2.x = posp->x;
                                hitPos2.y = posp->y;
                                hitPos2.z = posp->z;
                                SpawnNumber(hitPos2, mRingsPassed, 0, 0, 0);
                                mPassedRing = 0;
                                return 1;
                            }
                            break;
                        }
                    }
                }
                mRingsPassed = 0;
                mMatchedSlot = 0;
                mPassedRing = 0;
            }
        }
    } else {
        mParticle = Particle::System::New(mParticle, kPtclWaterSpout, mPos.x, mPos.y, mPos.z, 0, 0);
    }

    if (mRingsPassed == WATER_HAKIDASI_RINGS_NEEDED) {
        rewardPos.x = mPos.x;
        rewardPos.y = mPos.y;
        rewardPos.z = mPos.z;
        rewardPos.y = rewardPos.y - FX32_CONST(100);
        mRewardTimer++;
        if (mRewardTimer > WATER_HAKIDASI_REWARD_DELAY) {
            dActor_c::Spawn(ACTOR_STAR, mStarID | WATER_HAKIDASI_STAR_NO_MARKER, rewardPos, &mAngle, mAreaId, -1);
            mRingsPassed = WATER_HAKIDASI_RINGS_DONE;
        }
    }
    return 1;
}

int daWater_Hakidasi_c::InitState0() {
    int i = 0;
    mPassedRing = 0;
    mSpawnedHead = i;
    mMatchedSlot = i;
    for (int v = i; i < SPAWNED_RING_NUM; i++) {
        mSpawnedIDs[i] = v;
    }
    return 1;
}

int daWater_Hakidasi_c::SetState(State *state) {
    mState = state;
    State *s = mState;
    if (s->mInit == 0)
        return 1;
    return (this->*(s->mInit))();
}

void daWater_Hakidasi_c::EmptyHakidasiStep() {}

s32 daWater_Hakidasi_c::CleanupResources() {
    gWRingModelFile.Release();
    gNumberModelFile.Release();
    return 1;
}

void daWater_Hakidasi_c::OnPendingDestroy() {}

s32 daWater_Hakidasi_c::Render() {
    return 1;
}

s32 daWater_Hakidasi_c::Behavior() {
    DecIfAbove0_Short(&mStateTimer);
    State *h = mState;
    if (h->mMain != 0) {
        (this->*(h->mMain))();
    }
    mAngle.x = mPrevAngle.x;
    mAngle.y = mPrevAngle.y;
    mAngle.z = mPrevAngle.z;
    EmptyHakidasiStep();
    return 1;
}

s32 daWater_Hakidasi_c::InitResources() {
    dExtSimpleModel_c::LoadFile(gWRingModelFile);
    dExtSimpleModel_c::LoadFile(gNumberModelFile);
    mStarID = (param1 >> 0xc) & WATER_HAKIDASI_STAR_ID_MASK;
    mNoRings = param1 & 1;
    if ((param1 & WATER_HAKIDASI_KIND_MASK) > 1)
        mNoRings = 0;
    if (gCurrentSublevel == SUBLEVEL_KAIZOKU_IRIE &&
        (gCurrentStarId == 1 || IsStarCollected(SublevelToLevel(SUBLEVEL_KAIZOKU_IRIE), 1) == 0)) {
        return 0;
    }
    mdCcAc_c.Init(this, FX32_CONST(200), FX32_CONST(400), DCC_CHAR_PROJECTILE | DCC_PLAYER_INTERACT, 0);
    SetState((State *)&sHakidasiState);
    return 1;
}

daWater_Hakidasi_c *daWater_Hakidasi_c_classInit() {
    return new daWater_Hakidasi_c();
}

daWater_Hakidasi_c::State sHakidasiState = {
    &daWater_Hakidasi_c::InitState0,
    &daWater_Hakidasi_c::State0,
};
