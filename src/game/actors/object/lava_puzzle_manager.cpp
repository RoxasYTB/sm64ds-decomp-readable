enum daObjFl_Coin_c_AssetId {
    ASSET_FL_14_00_BMD = 0x05ff,
    ASSET_FL_14_00_KCL = 0x0600,
    ASSET_FL_14_01_BMD = 0x0601,
    ASSET_FL_14_02_BMD = 0x0602,
    ASSET_FL_14_03_BMD = 0x0603,
    ASSET_FL_14_04_BMD = 0x0604,
    ASSET_FL_14_05_BMD = 0x0605,
    ASSET_FL_14_06_BMD = 0x0606,
    ASSET_FL_14_07_BMD = 0x0607,
    ASSET_FL_14_08_BMD = 0x0608,
    ASSET_FL_14_09_BMD = 0x0609,
    ASSET_FL_14_10_BMD = 0x060a,
    ASSET_FL_14_11_BMD = 0x060b,
    ASSET_FL_14_12_BMD = 0x060c,
    ASSET_FL_14_13_BMD = 0x060d
};

#include "engine/collision/surface_params.h"
#include "game/actors/object/lava_puzzle_piece.h"
#include "game/actors/object/lava_puzzle_manager.h"
#include "game/game_common.h"
#include "base_types.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_world.h"
#include "game/actors/item/coin.h"
#include "engine/model/model_simple.h"
#include "audio/sound_player.h"
#include "engine/math/matrix_stack.h"
#include "game/actor/spawn_params.h"
#include "audio/sound_ids.h"

#define OBJ_FL_COIN_STATE_WAIT_STEP_TIMER_FRAMES_LIMIT 24

#define OBJ_FL_COIN_TYPE_PARAM_MASK 0xf
#define OBJ_FL_COIN_SHAKE_FRAMES 20
#define OBJ_FL_COIN_SLIDE_TICKS 4
#define OBJ_FL_COIN_PIECE_COIN_PARAM 2

enum daObjFl_Coin_c_ActorId {
    ACTOR_PLAYER = 191,
};

typedef void (daObjFl_Puzzle_c::*PMF)();
struct Entry {
    PMF pmf;
};

enum {
    ACTOR_ID_FL_COIN = 0x4f,
    ACTOR_ID_COIN = 0x120
};

extern Entry sFlPuzzleStates[];
extern SharedFilePtr *const sFlCoinModelFiles[];
extern ClsnFile gFl1400CollisionFile;
extern CLPS_Block sFlCoinClpsBlock;
extern const s8 *sFlPuzzleStepScripts[];

daObjFl_Puzzle_c *daObjFl_Puzzle_c_classInit(void) {
    return new daObjFl_Puzzle_c;
}

daObjFl_Coin_c *daObjFl_Coin_c_classInit(void) {
    return new daObjFl_Coin_c;
}

#pragma push
#pragma long_calls on
void daObjFl_Puzzle_c::StoodOnCallback(dBgW *collider, dActor_c *owner, dActor_c *other) {
    static_cast<daObjFl_Puzzle_c *>(owner)->MarkTouchedByPlayer(other);
}
#pragma pop

void daObjFl_Puzzle_c::MarkTouchedByPlayer(dActor_c *other) {
    u8 isPlayer = other->actorID == ACTOR_PLAYER;
    if (isPlayer)
        mHadClsn = 1;
}

s32 daObjFl_Coin_c::InitResources() {
    mPhase = 0;
    mPieceFlags = 0;
    mLiveCoinCount = 0;
    return 1;
}

int daObjFl_Puzzle_c::InitResources() {
    mType = param1 & OBJ_FL_COIN_TYPE_PARAM_MASK;
    mModel.SetFile(dExtSimpleModel_c::LoadFile(*sFlCoinModelFiles[mType]), 1, -1);
    UpdateModelMatrix();
    UpdateClsnMatrix();
    mMeshCollider.SetFile(dBgW_Kc::LoadFile(gFl1400CollisionFile), mClsnMat, FX32_CONST(1.0), mAngle.y,
                          sFlCoinClpsBlock);
    mMeshCollider.SetStoodOnCallback(&StoodOnCallback);
    mStepScript = sFlPuzzleStepScripts[mType];
    mStepIndex = 0;
    mUnusedWord = 0;
    mStepTimer = 0;
    mHadClsn = 0;
    mStepActive = 1;
    mState = PIECE_STATE_INIT;
    mCanSpawnCoin = 1;
    return 1;
}

s32 daObjFl_Coin_c::Behavior() {
    switch (mPhase) {
    case 0:
        if (mPieceFlags == (FLCOIN_FLAG_PLAYER_TOUCHED | FLCOIN_FLAG_SCRIPT_WRAPPED)) {
            if (DistToCPlayer() < FX32_CONST(1000)) {
                mPhase++;
            }
        }
        break;
    case 1:
        break;
    }
    return 1;
}

int daObjFl_Puzzle_c::Behavior() {
    AdvanceStepScript();
    (this->*sFlPuzzleStates[mState].pmf)();
    daObjFl_Coin_c *mgr = 0;
    unsigned int id = mCoinMgrId;
    if (id != 0)
        mgr = (daObjFl_Coin_c *)dActor_c::FindWithID(id);
    if (mgr == 0 || mgr->mLiveCoinCount == 0) {
        mStepTimer++;
    }
    UpdateModelMatrix();
    if (IsClsnInRange(0, 0) != 0)
        UpdateClsnMatrix();
    return 1;
}

int daObjFl_Puzzle_c::Render() {
    mModel.Render(0);
    return 1;
}

int daObjFl_Puzzle_c::CleanupResources() {
    unsigned char idx;
    mMeshCollider.Disable();
    idx = mType;
    sFlCoinModelFiles[idx]->Release();
    gFl1400CollisionFile.Release();
    return 1;
}

void daObjFl_Puzzle_c::UpdateModelMatrix() {
    int x = mPos.x >> 3;
    int y = (mPos.y + mShakeOffsetY) >> 3;
    int z = mPos.z >> 3;
    Matrix4x3_FromTranslation(&mModel.mat4x3, x, y, z);
}

void daObjFl_Puzzle_c::UpdateClsnMatrix() {
    Matrix4x3_FromTranslation(&gScratchMtx, mPos.x, mPos.y + mShakeOffsetY, mPos.z);
    mClsnMat = gScratchMtx;
    mMeshCollider.Transform(mClsnMat, mAngle.y);
}

void daObjFl_Puzzle_c::AdvanceStepScript() {
    daObjFl_Coin_c *a;
    if (mHadClsn) {
        if (mCoinMgrId) {
            a = (daObjFl_Coin_c *)dActor_c::FindWithID(mCoinMgrId);
            if (a)
                a->mPieceFlags = FLCOIN_FLAG_PLAYER_TOUCHED;
        }
    }
    if (mStepActive)
        return;
    mState = mStepScript[mStepIndex];
    mStepIndex++;
    if (mStepScript[mStepIndex] == -1) {
        mStepIndex = 0;
        if (mCoinMgrId) {
            a = (daObjFl_Coin_c *)dActor_c::FindWithID(mCoinMgrId);
            if (a)
                a->mPieceFlags |= FLCOIN_FLAG_SCRIPT_WRAPPED;
        }
    }
    mStepActive = 1;
    mStepTimer = 0;
}

void daObjFl_Puzzle_c::ShakeThenSlide(int dx, int dz, int slideTicks) {
    unsigned int st = mStepTimer;

    if (st < OBJ_FL_COIN_SHAKE_FRAMES) {
        if (st & 1) {
            mShakeOffsetY = -FX32_CONST(6);
        } else {
            mShakeOffsetY = 0;
        }
        return;
    }

    if (st == OBJ_FL_COIN_SHAKE_FRAMES) {
        mShakeOffsetY = 0;
        Sound::PlayBank3(NCS_SE_SCT_PUZZLE, mCamSpacePos);
    }

    if (mStepTimer >= slideTicks + OBJ_FL_COIN_SHAKE_FRAMES) {
        mState = PIECE_STATE_WAIT;
        mStepActive = 0;
        return;
    }

    mPos.x += dx;
    mPos.z += dz;
}

void daObjFl_Puzzle_c::StateInit() {
    daObjFl_Coin_c *a = (daObjFl_Coin_c *)dActor_c::FindWithActorID(ACTOR_ID_FL_COIN, 0);
    if (a != 0) {
        Vector3 &p = a->mPos;
        mCoinMgrId = a->uniqueID;
        a->mPos = Vector3(p.x, mPos.y, p.z);
        mStepActive = 0;
        mState++;
        return;
    }
    MarkForDestruction();
}

void daObjFl_Puzzle_c::StateWait() {
    if (mCanSpawnCoin != 0) {
        unsigned int id = mCoinMgrId;
        if (id != 0) {
            daObjFl_Coin_c *a = (daObjFl_Coin_c *)dActor_c::FindWithID(id);
            if (a != 0 && a->mPhase == 1) {
                mCanSpawnCoin = 0;
                SpawnCoin();
            }
        }
    }
    if (mStepTimer >= OBJ_FL_COIN_STATE_WAIT_STEP_TIMER_FRAMES_LIMIT)
        mStepActive = 0;
}

void daObjFl_Puzzle_c::StateMoveNegX() {
    ShakeThenSlide(-FX32_CONST(120), 0, OBJ_FL_COIN_SLIDE_TICKS);
}

void daObjFl_Puzzle_c::StateMovePosX() {
    ShakeThenSlide(FX32_CONST(120), 0, OBJ_FL_COIN_SLIDE_TICKS);
}

void daObjFl_Puzzle_c::StateMoveNegZ() {
    ShakeThenSlide(0, -FX32_CONST(120), OBJ_FL_COIN_SLIDE_TICKS);
}

void daObjFl_Puzzle_c::StateMovePosZ() {
    ShakeThenSlide(0, FX32_CONST(120), OBJ_FL_COIN_SLIDE_TICKS);
}

void daObjFl_Puzzle_c::SpawnCoin() {
    dActor_c *spawned = dActor_c::Spawn(ACTOR_ID_COIN, OBJ_FL_COIN_PIECE_COIN_PARAM, mPos, 0, mAreaId, -1);
    daObjFl_Coin_c *found;
    if (spawned == 0)
        return;
    if (mCoinMgrId == 0)
        return;
    found = (daObjFl_Coin_c *)dActor_c::FindWithID(mCoinMgrId);
    if (found == 0)
        return;
    ((daCoin_c *)spawned)->mPuzzleManagerID = found->uniqueID;
    found->mLiveCoinCount += 1;
}

void daObjFl_Puzzle_c_EmitDeletingDestructor(daObjFl_Puzzle_c *piece) {
    delete piece;
}

void daObjFl_Puzzle_c_EmitDestructor(daObjFl_Puzzle_c *piece) {
    piece->~daObjFl_Puzzle_c();
}

void daObjFl_Coin_c_EmitDeletingDestructor(daObjFl_Coin_c *coin) {
    delete coin;
}

void daObjFl_Coin_c_EmitDestructor(daObjFl_Coin_c *coin) {
    coin->~daObjFl_Coin_c();
}

ModelFile gFl1400ModelFile(ASSET_FL_14_00_BMD);
ModelFile gFl1401ModelFile(ASSET_FL_14_01_BMD);
ModelFile gFl1402ModelFile(ASSET_FL_14_02_BMD);
ModelFile gFl1403ModelFile(ASSET_FL_14_03_BMD);
ModelFile gFl1404ModelFile(ASSET_FL_14_04_BMD);
ModelFile gFl1405ModelFile(ASSET_FL_14_05_BMD);
ModelFile gFl1406ModelFile(ASSET_FL_14_06_BMD);
ModelFile gFl1407ModelFile(ASSET_FL_14_07_BMD);
ModelFile gFl1408ModelFile(ASSET_FL_14_08_BMD);
ModelFile gFl1409ModelFile(ASSET_FL_14_09_BMD);
ModelFile gFl1410ModelFile(ASSET_FL_14_10_BMD);
ModelFile gFl1411ModelFile(ASSET_FL_14_11_BMD);
ModelFile gFl1412ModelFile(ASSET_FL_14_12_BMD);
ModelFile gFl1413ModelFile(ASSET_FL_14_13_BMD);
ClsnFile gFl1400CollisionFile(ASSET_FL_14_00_KCL);

extern "C" {
extern Entry sFlPuzzleStateWaitPmf;
extern Entry sFlPuzzleStateMovePosXPmf;
extern Entry sFlPuzzleStateMovePosZPmf;
extern Entry sFlPuzzleStateInitPmf;
extern Entry sFlPuzzleStateMoveNegZPmf;
extern Entry sFlPuzzleStateMoveNegXPmf;
}
Entry sFlPuzzleStates[6] = {
    sFlPuzzleStateInitPmf, sFlPuzzleStateWaitPmf, sFlPuzzleStateMoveNegXPmf,
    sFlPuzzleStateMovePosXPmf, sFlPuzzleStateMoveNegZPmf, sFlPuzzleStateMovePosZPmf,
};

extern SharedFilePtr *const sFlCoinModelFiles[] = {
    &gFl1400ModelFile, &gFl1401ModelFile, &gFl1402ModelFile, &gFl1403ModelFile, &gFl1404ModelFile,
    &gFl1405ModelFile, &gFl1406ModelFile, &gFl1407ModelFile, &gFl1408ModelFile, &gFl1409ModelFile,
    &gFl1410ModelFile, &gFl1411ModelFile, &gFl1412ModelFile, &gFl1413ModelFile,
};

CLPS_Block sFlCoinClpsBlock = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x0001,
    {{CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 0, 0), CLPS_NO_PATH}, CLPS_UNUSED_ENTRY, CLPS_UNUSED_ENTRY},
};

s8 sFlPuzzleUnusedPattern0[] = {1, 2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,  1,
                            1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 3, 1, -1, 0};
s8 sFlPuzzleUnusedPattern1[] = {1, 1, 2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,  1,
                            1, 1, 1, 1, 1, 1, 1, 1, 1, 3, 1, 1, -1, 0};
s8 sFlPuzzleUnusedPattern2[] = {1, 1, 1, 4, 1, 1, 1, 1, 1, 1, 1, 1, 1,  1,
                            1, 1, 1, 1, 1, 1, 1, 1, 5, 1, 1, 1, -1, 0};
s8 sFlPuzzleUnusedPattern3[] = {1, 1, 1, 1, 2, 1, 1, 1, 1, 1, 1, 1, 1,  1,
                            1, 1, 1, 1, 1, 1, 1, 3, 1, 1, 1, 1, -1, 0};
s8 sFlPuzzleUnusedPattern4[] = {1, 1, 1, 1, 1, 4, 1, 1, 1, 1, 1, 1, 1,  1,
                            1, 1, 1, 1, 1, 1, 5, 1, 1, 1, 1, 1, -1, 0};
s8 sFlPuzzleUnusedPattern5[] = {1, 1, 1, 1, 1, 1, 3, 1, 1, 1, 1, 1, 1,  1,
                            1, 1, 1, 1, 1, 2, 1, 1, 1, 1, 1, 1, -1, 0};
s8 sFlPuzzleUnusedPattern6[] = {1, 1, 1, 1, 1, 1, 1, 4, 1, 1, 1, 1, 1,  1,
                            1, 1, 1, 1, 5, 1, 1, 1, 1, 1, 1, 1, -1, 0};
s8 sFlPuzzleUnusedPattern7[] = {1, 1, 1, 1, 1, 1, 1, 1, 3, 1, 1, 1, 1,  1,
                            1, 1, 1, 2, 1, 1, 1, 1, 1, 1, 1, 1, -1, 0};
s8 sFlPuzzleUnusedPattern8[] = {1, 1, 1, 1, 1, 1, 1, 1, 1, 5, 1, 1, 1,  1,
                            1, 1, 4, 1, 1, 1, 1, 1, 1, 1, 1, 1, -1, 0};
s8 sFlPuzzleUnusedPattern9[] = {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 3, 1, 1,  1,
                            1, 2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, -1, 0};
s8 sFlPuzzleUnusedPattern10[] = {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 5, 1,  1,
                            4, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, -1, 0};
s8 sFlPuzzleUnusedPattern11[] = {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2,  3,
                            1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, -1, 0};
s8 sFlPuzzleUnusedPattern12[] = {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,  1,
                            1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, -1, 0};
s8 sFlPuzzleUnusedPattern13[] = {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,  1,
                            1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, -1, 0};

SpawnInfo<daObjFl_Puzzle_c> g_profile_FL_PUZZLE = {
    daObjFl_Puzzle_c_classInit, 0x004e, 0x011e, 2, 0, 0x180000, 0x02000000, 0x02000000,
};

SpawnInfo<daObjFl_Coin_c> g_profile_FL_COIN = {
    daObjFl_Coin_c_classInit, 0x004f, 0x011f, 0, 0, 0x400000, 0x02000000, 0x02000000,
};
