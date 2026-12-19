enum d_a_trs_trap_AssetId {
    ASSET_TH_HONDANA_BMD = 0x06bb,
    ASSET_TH_HONDANA_KCL = 0x06bc,
    ASSET_TH_KAIDAN_BMD = 0x06bd,
    ASSET_TH_KAIDAN_KCL = 0x06be,
    ASSET_TH_MERY_GO_BMD = 0x06c1,
    ASSET_TH_MERY_GO_KCL = 0x06c2,
    ASSET_TH_TRAP_BMD = 0x06c3,
    ASSET_TH_TRAP_KCL = 0x06c4
};

#include "engine/collision/surface_params.h"
#include "game/game_common.h"
#include "game/actors/object/mansion_trap_door.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_world.h"
#include "audio/sound_player.h"
#include "game/actors/enemy/flying_book.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/calc.h"
#include "audio/sound_ids.h"
#include "game/actor/profile_ids.h"

#define ACTOR_BOOK_SWITCH 0xd5

#define STAIRS_STATE_START 0
#define STAIRS_STATE_RISE 1
#define STAIRS_STATE_SETTLE 2
#define STAIRS_STATE_CHIME 3
#define STAIRS_STATE_DONE 4
#define STAIRS_NUM_SETTLE_FRAMES 4
#define STAIRS_RISE_PER_FRAME 8
#define STAIRS_TOP_STEP 2
#define STAIRS_STEP_PARAM_SHIFT 8
#define STAIRS_STEP_PARAM_MASK 3
#define STAIRS_NUM_EXTRA_STEPS 2
#define STAIRS_STEP_SPACING_Z FX32_CONST(200)
#define STAIRS_STEP_ID_STRIDE 0x100
#define MERRY_GO_ROUND_SPIN DEG(0.703125)
#define BOOKSHELF_BOOKS_FIRST 1
#define BOOKSHELF_BOOKS_FIRST_TWO 3
#define BOOKSHELF_CHIME_DELAY_FRAMES 30
#define BOOKSHELF_CHIME_END_FRAMES 100
#define BOOKSHELF_SLIDE_FRAMES 101
#define BOOKSHELF_NUM_BOOKS 3
#define BOOKSHELF_OFFSET_STRIDE 2
#define TRAP_TILT_REST_ANGLE 0xbb8
#define TRAP_TILT_REST_FRAMES 15
#define TRAP_TILT_RETURN_SPEED 0xc8
#define TRAP_CLSN_SCALE 0x199
#define TRAP_BOOK_FACING DEG(-180)
#define TRAP_POS_TO_MATRIX_SHIFT 3

#define TRAP_STAIRCASE 0
#define TRAP_TILTING 1
#define TRAP_BOOKSHELF 2
#define TRAP_MERRY_GO_ROUND 3

#define ACTOR_KAIDAN 65

#pragma defer_codegen off

extern SharedFilePtr *const sTrapModelFiles[4];
extern SharedFilePtr *const sTrapCollisionFiles[4];
CLPS_Block sThTrapClpsBlock = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x0001,
    {{CLPS_W0(0, 0, 5, CLPS_NO_VIEW, 0, 0), CLPS_NO_PATH}, CLPS_UNUSED_ENTRY, CLPS_UNUSED_ENTRY},
};
CLPS_Block sThMeryGoClpsBlock = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x0001,
    {{CLPS_W0(0, 0, 11, CLPS_NO_VIEW, 0, 0), CLPS_NO_PATH}, CLPS_UNUSED_ENTRY, CLPS_UNUSED_ENTRY},
};
CLPS_Block sThKaidanClpsBlock = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x0001,
    {{CLPS_W0(0, 0, 4, CLPS_NO_VIEW, 0, 0), CLPS_NO_PATH}, CLPS_UNUSED_ENTRY, CLPS_UNUSED_ENTRY},
};
CLPS_Block sThHondanaClpsBlock = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x0001,
    {{CLPS_W0(0, 0, 4, CLPS_NO_VIEW, 0, 0), CLPS_NO_PATH}, CLPS_UNUSED_ENTRY, CLPS_UNUSED_ENTRY},
};
CLPS_Block sThUnusedClpsBlock = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x0001,
    {{CLPS_W0(0, 0, 12, CLPS_NO_VIEW, 0, CLPS_CAMERA_PASS_THROUGH), CLPS_NO_PATH}, CLPS_UNUSED_ENTRY, CLPS_UNUSED_ENTRY},
};
CLPS_Block *sTrapClpsBlocks[4] = {&sThKaidanClpsBlock, &sThTrapClpsBlock,
                                      &sThHondanaClpsBlock, &sThMeryGoClpsBlock};
s32 sBookSwitchSpawnOffsets[6] = {0x00002000, 0x000d4000, 0x00055000,
                              0x00043000, 0xfff83000, 0x0008e000};

typedef void (daTrsTrap_c::*PMF)();
extern PMF sTrsTrapStates[];

extern "C" {
extern const signed char sStaircaseSettleOffsets[4] = {-8, 8, -4, 4};
extern const int sStaircaseStepLimits[3] = {200, 400, 600};
}
u8 IsAreaShowing(int idx);

static inline int IsActorType(u16 actorType, int id) {
    return actorType == id;
}

daTrsTrap_c::~daTrsTrap_c() {}

void daTrsTrap_c::UpdateModelTransform() {
    Vector3 v;
    Vec3_Asr(&v, &mPos, TRAP_POS_TO_MATRIX_SHIFT);
    Matrix4x3_FromTranslation(&gScratchMtx, v.x, v.y, v.z);
    Matrix4x3_ApplyInPlaceToRotationXYZExt(&gScratchMtx, mAngle.x, mAngle.y, mAngle.z);
    mModel.mat4x3 = gScratchMtx;
}

void daTrsTrap_c::UpdateClsnMatrix() {
    Matrix4x3_FromTranslation(&gScratchMtx, mPos.x, mPos.y, mPos.z);
    Matrix4x3_ApplyInPlaceToRotationXYZExt(&gScratchMtx, mAngle.x, mAngle.y, mAngle.z);
    mClsnMat = gScratchMtx;
    mMovingMeshCollider.Transform(mClsnMat, mAngle.y);
}

int daTrsTrap_c::SettleStaircase(int frame) {
    if ((unsigned int)frame > STAIRS_NUM_SETTLE_FRAMES - 1 || (short)frame < 0)
        return 1;
    mPos.y += sStaircaseSettleOffsets[frame] << 12;
    return 0;
}

void daTrsTrap_c::UpdateMerryGoRound() {
    short *t;
    if (mState != 0) {
        mAngVelY = 0;
        return;
    }
    mAngVelY = MERRY_GO_ROUND_SPIN;
    t = &mAngle.y;
    *t = (*t + mAngVelY);
    UpdateOccupiedFlag();
    mSoundHandle = Sound::PlayLong(mSoundHandle, NCS_SEQARC_SCENE, NCS_SE_SCL_TURNTABLE, mCamSpacePos, 0);
}

void daTrsTrap_c::UpdateOccupiedFlag() {
    if (mInitLatch == 0) {
        mInitLatch += 1;
        return;
    }
    if (mStandingActor != 0 || IsAreaShowing(mAreaId)) {
        mOccupiedFlag = 1;
    } else {
        mOccupiedFlag = 0;
    }
}

void daTrsTrap_c::UpdateBookshelf() {
    Vector3 pp;
    dActor_c *p;

    mAreaId = ~0;
    if (IsAreaShowing(mSavedAreaId) == 0) {
        mBookFlags = 0;
        mAreaId = mSavedAreaId;
        return;
    }
    p = (dActor_c *)ClosestPlayer();
    {
        int *q = &p->mPos.x;
        pp.x = q[0];
        pp.y = q[1];
        pp.z = q[2];
    }
    if (pp.x >= -FX32_CONST(1500))
        mVisible = 0;
    else
        mVisible = 1;

    switch (mState) {
    case BOOKSHELF_STATE_WAIT_BOOKS:
        if ((mBookFlags & BOOKSHELF_FLAG_PLAYER_NEAR) == 0 && Vec3_Dist(&mPos, &pp) < FX32_CONST(800)) {
            short a = Vec3_HorzAngle(&mPos, &pp);
            if (a <= -DEG(157.5) || a >= DEG(157.5))
                mBookFlags |= BOOKSHELF_FLAG_PLAYER_NEAR;
        }
        {
            u8 m = mBookFlags & BOOKSHELF_BOOKS_MASK;
            if (m == BOOKSHELF_BOOKS_ALL) {
                mState = BOOKSHELF_STATE_OPEN_CHIME;
                return;
            }
            if (m == BOOKSHELF_BOOKS_FIRST)
                return;
            if (m == BOOKSHELF_BOOKS_FIRST_TWO)
                return;
            mBookFlags &= BOOKSHELF_FLAG_PLAYER_NEAR;
        }
        return;
    case BOOKSHELF_STATE_OPEN_CHIME: {
        u16 t = mStateTimer;
        if (t > BOOKSHELF_CHIME_END_FRAMES) {
            mState = BOOKSHELF_STATE_SLIDE;
            return;
        }
        if (t < BOOKSHELF_CHIME_DELAY_FRAMES)
            return;
        Sound::PlaySecretSound(this, &mSoundTimer);
    }
        return;
    case BOOKSHELF_STATE_SLIDE:
        mPos.x += FX32_CONST(5);
        mSoundHandle = Sound::PlayLong(mSoundHandle, NCS_SEQARC_SCENE, NCS_SE_SCL_WOODLIFT, mCamSpacePos, 0);
        Sound::PlaySecretSound(this, &mSoundTimer);
        if (mStateTimer > BOOKSHELF_SLIDE_FRAMES)
            mState = BOOKSHELF_STATE_WAIT_CHIME_END;
        return;
    case BOOKSHELF_STATE_WAIT_CHIME_END:
        if (Sound::PlaySecretSound(this, &mSoundTimer) == 0)
            return;
        MarkForDestruction();
        return;
    }
}

void daTrsTrap_c::OnBookSwitch(int m) {
    mBookFlags |= m;
    unsigned char v = mBookFlags & BOOKSHELF_BOOKS_MASK;
    if (v != BOOKSHELF_BOOKS_FIRST && v != BOOKSHELF_BOOKS_FIRST_TWO && v != BOOKSHELF_BOOKS_ALL) {
        Sound_PlayBank2_2D(NCS_SE_SYS_BUZZER);
        return;
    }
    Sound_PlayBank2_2D(NCS_SE_SYS_CORRECT_CHIME);
}

void daTrsTrap_c::UpdateTiltingTrap() {
    if (mStandingActor != 0) {
        mAngVelX = (s16)((mStandingActor->mPos.z - mPos.z) >> 0xc);
        mAngle.x += mAngVelX;
    } else {
        int a = mAngle.x;
        if (a < 0)
            a = -a;
        if (a < TRAP_TILT_REST_ANGLE || mStateTimer > TRAP_TILT_REST_FRAMES) {
            int v;
            mAngVelX = 0;
            v = mAngle.x;
            if (v > 0) {
                if (v < TRAP_TILT_RETURN_SPEED)
                    mAngle.x = 0;
                else
                    mAngVelX = -TRAP_TILT_RETURN_SPEED;
            } else {
                if (v > -TRAP_TILT_RETURN_SPEED)
                    mAngle.x = 0;
                else
                    mAngVelX = TRAP_TILT_RETURN_SPEED;
            }
        }
    }
    mAngle.x += mAngVelX;
}

void daTrsTrap_c::UpdateStaircase() {
    int limit;
    daTrsTrap_c *other;

    limit = sStaircaseStepLimits[mStepIndex];
    other = (daTrsTrap_c *)dActor_c::FindWithID(mParentUniqueID);
    if (other != 0) {
        if (other->mTriggered == 0)
            return;
        mVisible = 1;
    } else {
        if (mTriggered == 0)
            return;
        mVisible = 1;
    }

    switch (mState) {
    case STAIRS_STATE_START:
        mPos.y = mHomePos.y;
        mRiseProgress = 0;
        mState++;
    case STAIRS_STATE_RISE:
        mPos.y += FX32_CONST(STAIRS_RISE_PER_FRAME);
        mRiseProgress += STAIRS_RISE_PER_FRAME;
        mSoundHandle = Sound::PlayLong(mSoundHandle, NCS_SEQARC_SCENE, NCS_SE_SCL_MOVE, mCamSpacePos, 0);
        if (mRiseProgress <= limit)
            return;
        mRiseProgress = limit;
        mPos.y = mHomePos.y + (limit << 12);
        mState++;
        return;
    case STAIRS_STATE_SETTLE:
        if (mStateTimer == 0)
            Sound::PlayBank3(NCS_SE_SCT_WOODHIT, mCamSpacePos);
        if (SettleStaircase(mStateTimer) != 0)
            mState++;
        return;
    case STAIRS_STATE_CHIME:
        if (mStepIndex == STAIRS_TOP_STEP) {
            if (Sound::PlaySecretSound(this, &mSoundTimer) != 0)
                mState++;
        } else {
            mState++;
        }
        return;
    case STAIRS_STATE_DONE:
    default:
        return;
    }
}

int daTrsTrap_c::CleanupResources() {
    mMovingMeshCollider.Disable();
    sTrapModelFiles[mIndex]->Release();
    sTrapCollisionFiles[mIndex]->Release();
    return 1;
}

void daTrsTrap_c::OnPendingDestroy() {}

int daTrsTrap_c::Render() {
    if (mVisible == 0)
        return 1;
    mModel.Render(0);
    return 1;
}

int daTrsTrap_c::Behavior() {
    unsigned char before = mState;
    int idx = mIndex;
    (this->*sTrsTrapStates[idx])();
    mStateTimer++;
    if (before != mState) {
        mStateTimer = 0;
    }
    UpdateModelTransform();
    UpdateClsnMatrix();
    mStandingActor = 0;
    return 1;
}

int daTrsTrap_c::InitResources() {
    u16 actorType;
    u32 param;
    s32 dx;
    int i;
    int bit;
    Vector3 pos;
    void *sp;

    param = param1;
    mStepIndex = (param >> STAIRS_STEP_PARAM_SHIFT) & STAIRS_STEP_PARAM_MASK;
    mParentUniqueID = 0;
    mVisible = 1;
    actorType = actorID;
    if (IsActorType(actorType, PROFILE_KAIDAN)) {
        mIndex = TRAP_STAIRCASE;
        if (mStepIndex == 0) {
            bit = param1 & 1;
            dx = (bit ^ 1) * FX32_CONST(200);
            if (bit)
                mVisible = 0;
            mPos.y = mPos.y - FX32_CONST(600) + dx;
            pos.x = mPos.x;
            pos.y = mPos.y;
            pos.z = mPos.z;
            for (i = 1; i <= STAIRS_NUM_EXTRA_STEPS; i++) {
                pos.z -= STAIRS_STEP_SPACING_Z;
                pos.y += dx;
                sp = dActor_c::Spawn(ACTOR_KAIDAN, STAIRS_STEP_ID_STRIDE * i, pos, 0, mAreaId, -1);
                ((daTrsTrap_c *)sp)->mParentUniqueID = uniqueID;
                ((daTrsTrap_c *)sp)->mVisible = mVisible;
            }
        }
    } else if (IsActorType(actorType, PROFILE_TERESAPIT)) {
        mIndex = TRAP_TILTING;
    } else if (IsActorType(actorType, PROFILE_BOOKSHELF)) {
        mIndex = TRAP_BOOKSHELF;
    } else {
        mIndex = TRAP_MERRY_GO_ROUND;
    }

    mHomePos.x = mPos.x;
    mHomePos.y = mPos.y;
    mHomePos.z = mPos.z;
    mState = 0;
    mStandingActor = 0;
    mInitLatch = 0;
    mOccupiedFlag = 0;
    mUnusedFlag = 0;
    mTriggered = 0;
    mSoundHandle = 0;
    mSoundTimer = 0;

    dBgW_Kc::LoadFile(*sTrapCollisionFiles[mIndex]);
    if (mModel.SetFile(dExtSimpleModel_c::LoadFile(*sTrapModelFiles[mIndex]), 1, -1) == 0)
        return 0;

    UpdateClsnMatrix();

    {
        int m = mIndex;
        if (m == TRAP_MERRY_GO_ROUND) {
            mMovingMeshCollider.SetFile((KCL_File *)(sTrapCollisionFiles[m]->filePtr), mClsnMat,
                                        FX32_CONST(1.0), mAngle.y, *(sTrapClpsBlocks[m]));
        } else {
            mMovingMeshCollider.SetFile((KCL_File *)(sTrapCollisionFiles[m]->filePtr), mClsnMat,
                                        TRAP_CLSN_SCALE, mAngle.y, *(sTrapClpsBlocks[m]));
        }
    }

    mMovingMeshCollider.SetBeforeClsnCallback(&dBgW::UpdatePosAndAngs);
    mMovingMeshCollider.SetStoodOnCallback(&daTrsTrap_c::OnMeshClsnTouch);
    mMovingMeshCollider.Enable(this);

    if (mIndex == TRAP_BOOKSHELF) {
        Vector3 base;
        Vector3_16 v16;
        int j, even, odd, actorId, neg1;
        base.x = mHomePos.x;
        base.y = mHomePos.y;
        j = 0;
        base.z = mHomePos.z;
        v16.x = 0;
        even = j;
        v16.y = TRAP_BOOK_FACING;
        v16.z = 0;
        odd = 1;
        actorId = ACTOR_BOOK_SWITCH;
        neg1 = -1;
        for (; j < BOOKSHELF_NUM_BOOKS; j++) {
            base.x = mHomePos.x - sBookSwitchSpawnOffsets[even];
            base.y = mHomePos.y + sBookSwitchSpawnOffsets[odd];
            base.z = mHomePos.z - FX32_CONST(180);
            sp = dActor_c::Spawn(actorId, j, base, &v16, mAreaId, neg1);
            ((daBook_c *)sp)->mLinkedActorID = uniqueID;
            even += BOOKSHELF_OFFSET_STRIDE;
            odd += BOOKSHELF_OFFSET_STRIDE;
        }
        mSavedAreaId = mAreaId;
    }
    mBookFlags = 0;
    mAngVelX = 0;
    mAngVelY = 0;
    mAngVelZ = 0;
    return 1;
}

extern ModelFile gThKaidanModelFile;
extern ModelFile gThTrapModelFile;
extern ModelFile gThHondanaModelFile;
extern ModelFile gThMeryGoModelFile;
extern ClsnFile gThKaidanCollisionFile;
extern ClsnFile gThTrapCollisionFile;
extern ClsnFile gThHondanaCollisionFile;
extern ClsnFile gThMeryGoCollisionFile;
extern SharedFilePtr *const sTrapModelFiles[4] = {
    &gThKaidanModelFile,
    &gThTrapModelFile,
    &gThHondanaModelFile,
    &gThMeryGoModelFile,
};
extern SharedFilePtr *const sTrapCollisionFiles[4] = {
    &gThKaidanCollisionFile,
    &gThTrapCollisionFile,
    &gThHondanaCollisionFile,
    &gThMeryGoCollisionFile,
};
ModelFile gThHondanaModelFile(ASSET_TH_HONDANA_BMD);
ModelFile gThKaidanModelFile(ASSET_TH_KAIDAN_BMD);
ModelFile gThMeryGoModelFile(ASSET_TH_MERY_GO_BMD);
ModelFile gThTrapModelFile(ASSET_TH_TRAP_BMD);
ClsnFile gThHondanaCollisionFile(ASSET_TH_HONDANA_KCL);
ClsnFile gThKaidanCollisionFile(ASSET_TH_KAIDAN_KCL);
ClsnFile gThMeryGoCollisionFile(ASSET_TH_MERY_GO_KCL);
ClsnFile gThTrapCollisionFile(ASSET_TH_TRAP_KCL);

PMF sTrsTrapStates[] = {
    &daTrsTrap_c::UpdateStaircase,
    &daTrsTrap_c::UpdateTiltingTrap,
    &daTrsTrap_c::UpdateBookshelf,
    &daTrsTrap_c::UpdateMerryGoRound,
};
