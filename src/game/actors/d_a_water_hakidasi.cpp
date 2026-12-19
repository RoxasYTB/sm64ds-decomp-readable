//cpp
/* The out-of-line destructor is the key function, so this TU emits _ZTV/_ZTI/
 * _ZTS. Under `#pragma defer_codegen off` it comes out D1, D0, then a D2 the cartridge has no home for (manifest: deadstrip);
 * the same pragma lays .text down in source order, so this file is
 * ROM-ascending.
 *
 * The class has one state: InitState0
 * enters it, State0 runs it every frame. SetState
 * installs it from InitResources.
 */

#include "daWater_Hakidasi_c.h"
#include "SharedFilePtr.h"
#include "daPly_c.h"
#include "daWater_Ring_c.h"
#include "dExtSimpleModel_c.h"
#include "Sound.h"
#include "Particle__System.h"
#include "ParticleIds.h"
#include "math/CalcLib.h"
#include "math/MtxStack.h"
#include "nitro/fx/fx.h"
#include "sound_data.h"
#include "Sublevel.h"

#pragma defer_codegen off

/* Actor ids, from symbols/actor_debug_names.tsv. */
#define ACTOR_STAR 178
#define ACTOR_WATER_RING 244
#define WATER_HAKIDASI_RINGS_NEEDED 5 /* rings to pass through before the star is rewarded */
#define WATER_HAKIDASI_RINGS_DONE 0xa /* mRingsPassed once the star was spawned (never reset) */
#define WATER_HAKIDASI_RING_SPAWN_INTERVAL 80 /* frames between two rings leaving the spout */
#define WATER_HAKIDASI_REWARD_DELAY 30 /* frames after the last ring before the star appears */
#define WATER_HAKIDASI_STAR_NO_MARKER 0x40 /* star spawn param bit: no map marker */
#define WATER_HAKIDASI_RING_PARAM 2 /* spawn param of the water ring */
#define WATER_HAKIDASI_RING_TILT 0x4000 /* the ring leaves the spout lying flat: 90 degrees about X */
#define WATER_HAKIDASI_STAR_ID_MASK 0xf /* param1 bits 12-15 */
#define WATER_HAKIDASI_KIND_MASK 0xf /* param1 low nibble: kinds above 1 never switch the rings off */
#define WATER_HAKIDASI_PUSH_DIVISOR 30 /* the push speed is the remaining distance to 1000 units divided by this */

/* The state table (defined at the end of this file). Its initializer names
 * the two non-virtual handlers; mwcc emits those as .data constants and
 * __sinit copies them here. InitResources hands the table to SetState. */
extern daWater_Hakidasi_c::State sHakidasiState;

extern "C" {
extern int SublevelToLevel(int);
}
extern int IsStarCollected(int r0, int r1);

extern ModelFile gWRingModelFile;
extern ModelFile gNumberModelFile;
extern signed char gCurrentSublevel;
extern unsigned char gCurrentStarId;

/* D0 is the deleting destructor: it destroys through this class and its
 * bases, which is why more than one vptr store appears, then frees through an
 * inline operator delete, which is why nothing here mentions a heap. */
daWater_Hakidasi_c::~daWater_Hakidasi_c() {}

/* Per-frame update. Moves a non-metal player's position while within
 * 0x3e8000 of the spout, spawns a WATER_RING (actor 0xf4) every 0x50 frames
 * (recording its uniqueID in the mSpawnedIDs buffer), and counts the rings the
 * player passes, as reported in mPassedRing, in spawn order. At a count of 5 it
 * waits 0x1e frames, spawns a STAR (actor 0xb2) and sets mRingsPassed to 0xa. */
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
    if (player != 0 && player->mIsMetal == 0) { /* daPly_c::mIsMetal */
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
                /* Registry slot 0xf4 constructs daWater_Ring_c. */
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


/* Enters the state: clears the passed ring, the ring head, the matched slot
 * and the spawned-ring buffer. */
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

/* Installs a state and runs its enter handler, if it has one. */
int daWater_Hakidasi_c::SetState(State *state) {
    mState = state;
    State *s = mState;
    if (s->mInit == 0)
        return 1;
    return (this->*(s->mInit))();
}

void daWater_Hakidasi_c::EmptyHakidasiStep() {}

/* Gives back the two shared files the spout renders from. Both live in ov002,
 * not in this overlay: the class borrows models the always-resident module
 * owns, so the handles are released rather than freed. */
s32 daWater_Hakidasi_c::CleanupResources() {
    gWRingModelFile.Release();
    gNumberModelFile.Release();
    return 1;
}

/* Empty: the ROM body is a single `bx lr`. The override exists to suppress
 * whatever the base does on pending destroy. */
void daWater_Hakidasi_c::OnPendingDestroy() {}

/* `mov r0,#1; bx lr` and nothing else: the class draws nothing of its own
 * from the render slot. */
s32 daWater_Hakidasi_c::Render() {
    return 1;
}

/* The state pointer at 0x300 is daWater_Hakidasi_c::State (see the header),
 * the same shape and treatment as daPropeller_Heyho_Fire_c::Behavior. */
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

/* Static-init global (was the handwritten __sinit_ov064_0211b4dc shard):
 * InitState0 then State0, plain-copied from the .data member-pointer
 * constants. Retail stores State0's constant first; the manifest reorders
 * the two equal-sized .data sections to that address order. */
daWater_Hakidasi_c::State sHakidasiState = {
    &daWater_Hakidasi_c::InitState0,
    &daWater_Hakidasi_c::State0,
};
