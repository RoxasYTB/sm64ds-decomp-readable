#pragma defer_codegen off

#include "game/game_decls.h"
#include "game/actors/object/manta_ray.h"
#include "game/game_mode.h"
#include "game/actors/object/water_ring.h"
#include "engine/path/path_cursor.h"
#include "game/player/player_actor.h"
#include "engine/file/shared_file_ref.h"
#include "audio/sound_player.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"

#define MANTA_PATH_ID_PARAM_MASK 0xff
#define MANTA_STAR_ID_PARAM_SHIFT 12
#define MANTA_STAR_ID_PARAM_MASK 15

#define MANTA_POS_SHIFT 3
#define MANTA_YAW_STEP 0x60
#define MANTA_PITCH_STEP 0x40
#define MANTA_FALL_NODE 3
#define MANTA_FALL_PITCH (-0xcfd)
#define MANTA_FALL_YAW 0xb50

struct MantaState {
    int (daManta_c::*init)();
    int (daManta_c::*execute)();
};

enum {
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

struct MantaCylinderOffset {
    fx32 x, y, z;
};
extern MantaCylinderOffset sMantaHurtOffset;

daManta_c::~daManta_c() {}

static inline int IsPlayerActor(dActor_c *actor) {
    return actor->actorID == MANTA_PLAYER;
}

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

int daManta_c::ChangeState(MantaState *state) {
    mState = state;
    MantaState *current = mState;
    if (current->init == 0)
        return 1;
    return (this->*(current->init))();
}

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

ModelFile gMantaModelFile(MANTA_MODEL_FILE);
AnimFile gMantaSwimAnimationFile(MANTA_SWIM_ANIMATION_FILE);
MantaState sSwimState = {
    &daManta_c::EnterSwim,
    &daManta_c::ExecuteSwim,
};

MantaCylinderOffset sMantaHurtOffset = {0, -0x3c000, 0x50000};
