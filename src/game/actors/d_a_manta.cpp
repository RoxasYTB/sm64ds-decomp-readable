//cpp
/* daManta_c -- Jolly Roger Bay manta (MANTA 226).
 *
 * What stays, and why:
 * - ExecuteSwim compares mRingIDs[mRingRead] with the hit
 *   ring's uniqueID in cartridge order (cmp r0, r1). Swapping the
 *   operands DIFFs. The 0x3ac/+4 dance stays; uniqueID is the word
 *   at +4 of that ring.
 * - Behavior keeps the mSpeed.z copy after the terminal clamp.
 *   Dropping it loses the reload of dActor_c's z speed.
 */

#pragma defer_codegen off

#include "decl_common.h"
#include "daManta_c.h"
#include "GameMode.h"
#include "daWater_Ring_c.h"
#include "PathPtr.h"
#include "daPly_c.h"
#include "SharedFilePtr.h"
#include "Sound.h"
#include "math/Approach.h"
#include "math/CalcLib.h"
#include "math/MtxStack.h"

/* Fields of the spawn parameters (param1 etc.), named after the member each one fills. */
#define MANTA_PATH_ID_PARAM_MASK 0xff
#define MANTA_STAR_ID_PARAM_SHIFT 12
#define MANTA_STAR_ID_PARAM_MASK 15

/* Positions are shifted right by this to build a model or shadow matrix translation. */
#define MANTA_POS_SHIFT 3
#define MANTA_YAW_STEP 0x60 /* ApproachLinear step of the yaw toward the next node, angle units (about 0.5 degrees) */
#define MANTA_PITCH_STEP 0x40 /* the same for the pitch */
#define MANTA_FALL_NODE 3 /* path node the manta is snapped onto during the castle-fall script */
#define MANTA_FALL_PITCH (-0xcfd) /* its fixed pitch there, angle units (about -18 degrees) */
#define MANTA_FALL_YAW 0xb50 /* its fixed yaw there, angle units (about 16 degrees) */

/* init at +0, execute at +8. Same shape as daWater_Ring_c::State.
 * The overlay image stores each as (function, this-delta) with delta 0. */
struct MantaState {
    int (daManta_c::*init)();
    int (daManta_c::*execute)();
};

enum {
    /* Runtime asset handles: data/enemy/manta/manta.bmd and manta_swim.bca. */
    MANTA_MODEL_FILE = 0x39d,
    MANTA_SWIM_ANIMATION_FILE = 0x39e,
    MANTA_STAR = 0xb2,
    MANTA_PLAYER = 0xbf,
    MANTA_WATER_RING = 0xf4,
    MANTA_RING_GOAL = 5,
    MANTA_RING_SLOTS = 20,
    MANTA_RING_INTERVAL = 39,
    MANTA_STAR_WAIT = 30,
    MANTA_STAR_SPAWNED = 10,
    MANTA_COLLECT_JINGLE = 0x25,
    MANTA_NODE_REACH = 0x258000,
    MANTA_FORWARD = 0xa000,
    MANTA_STAR_FLAG = 0x40
};

extern ModelFile gMantaModelFile;
extern ModelFile gWRingModelFile;
extern ModelFile gNumberModelFile;
extern AnimFile gMantaSwimAnimationFile;
extern unsigned char gGameMode;

extern MantaState sSwimState;

/* Cylinder offset (0, -0x3c000, 0x50000): a POD twin, since a Vector3
 * global would carry its constructor into .bss. */
struct MantaCylinderOffset {
    fx32 x, y, z;
};
extern MantaCylinderOffset sMantaHurtOffset;

/* One written destructor. The compiler emits D1 then D0 from the
 * members above; D0 adds dEnemyBase_c's inline operator delete. */
daManta_c::~daManta_c() {}

static inline int IsPlayerActor(dActor_c *actor) {
    return actor->actorID == MANTA_PLAYER;
}

/* Cylinder follows sMantaHurtOffset. A PLAYER inside it is hurt
 * from this actor's position. */
void daManta_c::HurtTouchingPlayer() {
    Vector3 offset;
    offset.x = sMantaHurtOffset.x;
    offset.y = sMantaHurtOffset.y;
    offset.z = sMantaHurtOffset.z;
    mdCcAcPos_c.SetPosRelativeToActor(offset);
    unsigned int id = mdCcAcPos_c.otherOwner;
    if (id == 0)
        return;
    dActor_c *actor = dActor_c::FindWithID(id);
    if (!IsPlayerActor(actor))
        return;
    {
        Vector3 hit;
        hit.x = mPos.x;
        hit.y = mPos.y;
        hit.z = mPos.z;
        ((daPly_c *)actor)->Hurt(hit, 1, FX32_CONST(12), 1, 0, 1);
    }
}

/* State execute. Advance the swim anim, hurt, drop the next ring,
 * score an in-order pass, and spawn the star once five have landed. */
int daManta_c::ExecuteSwim() {
    dActor_c *spawned;
    Vector3 num1;
    Vector3 num2;

    mAnmModel.Advance();
    HurtTouchingPlayer();

    if (mRingCount < MANTA_RING_GOAL) {
        if (mStateTimer == 0) {
            spawned = dActor_c::Spawn(MANTA_WATER_RING, 1, mRingPos, &mAngle, mAreaId, -1);
            if (spawned != 0) {
                mRingIDs[mRingWrite] = spawned->uniqueID;
                mRingWrite += 1;
                if (mRingWrite >= MANTA_RING_SLOTS)
                    mRingWrite = 0;
                ((daWater_Ring_c *)spawned)->mSpawner = this;
            }
            mStateTimer = MANTA_RING_INTERVAL;
        }

        if (mHitRing != 0) {
            if (mRingCount == 0) {
                int i;
                int key = mHitRing->uniqueID;
                for (i = 0; i < MANTA_RING_SLOTS; i++) {
                    int slot = mRingIDs[i];
                    if (slot == key) {
                        mRingRead = i;
                        mRingCount += 1;
                        Sound_PlayBank2_2D(MANTA_COLLECT_JINGLE);
                        num1 = mHitRing->mPos;
                        SpawnNumber(num1, mRingCount, 0, 0, 0);
                        mHitRing = 0;
                        return 1;
                    }
                }
            } else {
                mRingRead += 1;
                if (mRingRead >= MANTA_RING_SLOTS)
                    mRingRead = 0;
                /* mRingIDs[mRingRead] == mHitRing->uniqueID in one expression
                 * is cmp r1, r0 either operand order; the cartridge is cmp r0, r1,
                 * which needs the slot and the ring id each reusing a local. */
                int slot = mRingRead;
                int ringId = (int)mHitRing;
                s32 *ids = mRingIDs;
                ringId = ((dActor_c *)ringId)->uniqueID;
                slot = ids[slot];
                if (slot == ringId) {
                    mRingCount += 1;
                    Sound_PlayBank2_2D(MANTA_COLLECT_JINGLE);
                    num2 = mHitRing->mPos;
                    SpawnNumber(num2, mRingCount, 0, 0, 0);
                    mHitRing = 0;
                    return 1;
                }
            }
            mRingCount = 0;
            mRingRead = 0;
            mHitRing = 0;
        }
    }

    if (mRingCount == MANTA_RING_GOAL) {
        mStarDelay += 1;
        if (mStarDelay > MANTA_STAR_WAIT) {
            dActor_c::Spawn(MANTA_STAR, mStarID | MANTA_STAR_FLAG, mPos, &mAngle, mAreaId, -1);
            mRingCount = MANTA_STAR_SPAWNED;
        }
    }
    return 1;
}

/* State init. Swim anim at 1.0, empty ring list. */
int daManta_c::EnterSwim() {
    mAnmModel.SetAnim((BCA_File *)gMantaSwimAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    mHitRing = 0;
    mRingWrite = 0;
    mRingRead = 0;
    mAnmModel.speed = FX32_ONE;
    int i;
    for (i = 0; i < MANTA_RING_SLOTS; i++)
        mRingIDs[i] = 0;
    return 1;
}

/* Install state and run its init PMF. A null init is "do nothing". */
int daManta_c::ChangeState(MantaState *state) {
    mState = state;
    MantaState *current = mState;
    if (current->init == 0)
        return 1;
    return (this->*(current->init))();
}

/* Position >> 3 and the angle triple become the model matrix. Bone 3's
 * transform is then folded in, and its translation << 3 is where the
 * next ring spawns. */
void daManta_c::UpdateModelAndRingPos() {
    Vector3 scaled;
    Vec3_Asr(&scaled, &mPos, MANTA_POS_SHIFT);
    Matrix4x3_FromTranslation(&gScratchMtx, scaled.x, scaled.y, scaled.z);
    Matrix4x3_ApplyInPlaceToRotationXYZExt(&gScratchMtx, mAngle.x, mAngle.y, mAngle.z);
    mAnmModel.mat4x3 = gScratchMtx;
    mRingPos.x = 0;
    mRingPos.y = 0;
    mRingPos.z = 0;
    gScratchMtx = mAnmModel.mat4x3;
    MTX_Concat43(&mAnmModel.data.transforms[3], &gScratchMtx, &gScratchMtx);
    mRingPos.x = gScratchMtx.t.x;
    mRingPos.y = gScratchMtx.t.y;
    mRingPos.z = gScratchMtx.t.z;
    mRingPos.x <<= 3;
    mRingPos.y <<= 3;
    mRingPos.z <<= 3;
}

int daManta_c::CleanupResources() {
    gMantaModelFile.Release();
    gWRingModelFile.Release();
    gNumberModelFile.Release();
    gMantaSwimAnimationFile.Release();
    return 1;
}

void daManta_c::OnPendingDestroy() {}

int daManta_c::Render() {
    mAnmModel.Render(0);
    return 1;
}

int daManta_c::Behavior() {
    DecIfAbove0_Short(&mStateTimer);
    {
        MantaState *state = mState;
        if (state->execute != 0)
            (this->*(state->execute))();
    }
    {
        PathPtr path;
        Vector3 node;
        Vector3 diff;
        Vector3 forward;
        int len;

        path.FromID(mPathID);
        path.GetNode(node, mPathNode);
        Vec3_Sub(&diff, &mPos, &node);
        len = VEC_Mag(&diff);
        if (len == 0 || len <= MANTA_NODE_REACH) {
            mPathNode++;
            if (mPathNode >= mNumNodes)
                mPathNode = 0;
        }
        ApproachLinear(mPrevAngle.y, Vec3_HorzAngle(&mPos, &node), MANTA_YAW_STEP);
        ApproachLinear(mPrevAngle.x, Vec3_VertAngle(&mPos, &node), MANTA_PITCH_STEP);
        mAngle.x = mPrevAngle.x;
        mAngle.y = mPrevAngle.y;
        mAngle.z = mPrevAngle.z;
        forward.y = forward.x = forward.z = 0;
        forward.z = MANTA_FORWARD;
        Matrix4x3_FromRotationY(&gScratchMtx, mPrevAngle.y);
        Matrix4x3_ApplyInPlaceToRotationX(&gScratchMtx, mPrevAngle.x);
        MTX_MultVec43(&forward, &gScratchMtx, &mSpeed);
    }
    {
        int speed = mSpeed.y + mVertAccel;
        int clamped = mTerminalVelocity;
        int keep0ac = mSpeed.z;
        if (speed >= clamped)
            clamped = speed;
        mSpeed.y = clamped;
        mSpeed.z = keep0ac;
    }
    UpdatePosWithOnlySpeed(&mdCcAcPos_c);
    UpdateModelAndRingPos();
    mdCcAcPos_c.Clear();
    mdCcAcPos_c.Update();
    return 1;
}

static inline int IsGameMode(int mode) {
    return gGameMode == mode;
}

int daManta_c::InitResources() {
    mAnmModel.SetFile(dExtSimpleModel_c::LoadFile(gMantaModelFile), 1, -1);
    dExtSimpleModel_c::LoadFile(gWRingModelFile);
    dExtSimpleModel_c::LoadFile(gNumberModelFile);
    dExtFrameCtrl_c::LoadFile(gMantaSwimAnimationFile);

    mPathID = param1 & MANTA_PATH_ID_PARAM_MASK;
    mStarID = (param1 >> MANTA_STAR_ID_PARAM_SHIFT) & MANTA_STAR_ID_PARAM_MASK;
    if (mPathID < 0)
        mPathID = 0;

    {
        PathPtr path;
        path.FromID(mPathID);
        mNumNodes = path.NumNodes();
    }

    mTerminalVelocity = -FX32_CONST(60);

    {
        Vector3 offset;
        offset.x = sMantaHurtOffset.x;
        offset.y = sMantaHurtOffset.y;
        offset.z = sMantaHurtOffset.z;
        mdCcAcPos_c.Init(this, offset, FX32_CONST(336), FX32_CONST(200), DCC_CHAR_PROJECTILE | DCC_ENEMY, 0);
    }

    {
        PathPtr path;
        path.FromID(mPathID);
        mPathNode = 1;
        path.GetNode(mPos, mPathNode);
    }

    {
        /* ContinueKuppaScriptIfNecessary stores 2 here. That visit snaps
         * the manta onto node 3 at a fixed pose and clears mFlags. */
        if (IsGameMode(GAME_MODE_CASTLE_FALL)) {
            mPathNode = MANTA_FALL_NODE;
            mPrevAngle.x = MANTA_FALL_PITCH;
            mPrevAngle.y = MANTA_FALL_YAW;
            mPrevAngle.z = 0;
            mPos.x = -FX32_CONST(8264);
            mPos.y = -FX32_CONST(1800);
            mPos.z = FX32_CONST(666);
            mFlags = 0;
        }
    }

    ChangeState(&sSwimState);
    return 1;
}

daManta_c *daManta_c_classInit() {
    return new daManta_c();
}

/* dExtSimpleModel_c, anim, then the state record. The record's pointer-to-member
 * descriptors stay anonymous. This is what emits __sinit_d_a_manta.cpp. */
ModelFile gMantaModelFile(MANTA_MODEL_FILE);
AnimFile gMantaSwimAnimationFile(MANTA_SWIM_ANIMATION_FILE);
MantaState sSwimState = {
    &daManta_c::EnterSwim,
    &daManta_c::ExecuteSwim,
};

MantaCylinderOffset sMantaHurtOffset = {0, -0x3c000, 0x50000};
