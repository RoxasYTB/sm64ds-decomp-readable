enum daObj1UpLogo_c_AssetId {
    ASSET_BIG_1UP_NUMBER_BMD = 0x0436,
    ASSET_BIG_1UP_NUMBER_BTP = 0x0437
};

#include "game/game_common.h"
#include "game/actor/spawn_params.h"
#include "game/game_decls.h"
#include "game/actors/item/one_up_logo.h"
#include "engine/file/shared_file_ref.h"
#include "engine/particle/particle_engine.h"
#include "engine/math/matrix_stack.h"

enum {
    kRiseSpeed = 0x14000,
    kGravity = -0x2000,
    kTerminalSpeed = -0x32000,
    kBounceSpeed = 0xf000,
    kPopParticle = 0xd2,
    kBtpFlags = 0x40000000,
    kFrameCountCap = 8,
    kLastFrame = 7
};

extern ModelFile gBig1upNumberModelFile;
extern TexSeqFile gBig1upNumberTextureSequenceFile;

#pragma defer_codegen off

daObj1UpLogo_c::~daObj1UpLogo_c() {}

void daObj1UpLogo_c::SetFollowTarget(dActor_c *owner) {
    if (owner == 0)
        return;
    mOwnerUniqueID = owner->uniqueID;
    mFollowOffsetY = mPos.y - owner->mPos.y;
}

s32 daObj1UpLogo_c::CleanupResources() {
    gBig1upNumberModelFile.Release();
    gBig1upNumberTextureSequenceFile.Release();
    return 1;
}

s32 daObj1UpLogo_c::Render() {
    if (mDelay != 0) {
        mDelay--;
        return 1;
    }
    mTextureSequence.Update(mModel.data);
    mModel.Render(0);
    return 1;
}

static inline void SpawnPopParticle(const Vector3 &pos) {
    Particle::System::NewSimple(kPopParticle, pos.x, pos.y, pos.z);
}

s32 daObj1UpLogo_c::Behavior() {
    Vector3 pos;

    if (mDelay != 0)
        return 1;

    mSpeed.y += mVertAccel;
    if (mSpeed.y < mTerminalVelocity)
        mSpeed.y = mTerminalVelocity;
    mPos.y += mSpeed.y;

    switch (mState) {
    case 0:
        if (mPos.y < mStartPos.y) {
            mPos.y = mStartPos.y;
            mSpeed.y = kBounceSpeed;
            mState++;
        }
        break;
    case 1:
        if (mPos.y < mStartPos.y) {
            SpawnPopParticle(mPos);
            MarkForDestruction();
        }
        break;
    }

    pos.x = mPos.x;
    pos.y = mPos.y;
    pos.z = mPos.z;
    if (mOwnerUniqueID != 0) {
        dActor_c *other = FindWithID(mOwnerUniqueID);
        if (other != 0) {
            Vector3 *otherPos = &other->mPos;
            s32 otherY;
            pos.x = otherPos->x;
            pos.y = otherY = otherPos->y;
            pos.z = otherPos->z;
            pos.y = otherY + (mFollowOffsetY + (mPos.y - mStartPos.y));
        }
    }
    Matrix4x3_FromTranslation(&mModel.mat4x3, pos.x >> 3, pos.y >> 3, pos.z >> 3);
    return 1;
}

s32 daObj1UpLogo_c::InitResources() {
    unsigned int count = param1;
    unsigned short frame = (unsigned short)(count > kFrameCountCap ? kLastFrame : (count - 1));
    dExtAnmTexPat_c::LoadFile(gBig1upNumberTextureSequenceFile);
    if (mModel.SetFile(dExtSimpleModel_c::LoadFile(gBig1upNumberModelFile), 1, -1) == 0)
        return 0;
    dExtAnmTexPat_c::Prepare(*(BMD_File *)gBig1upNumberModelFile.filePtr,
                             *(BTP_File *)gBig1upNumberTextureSequenceFile.filePtr);
    mTextureSequence.SetFile(*(BTP_File *)gBig1upNumberTextureSequenceFile.filePtr, kBtpFlags, 0, frame);
    mState = 0;
    mStartPos.x = mPos.x;
    mStartPos.y = mPos.y;
    mStartPos.z = mPos.z;
    mSpeed.y = kRiseSpeed;
    mVertAccel = kGravity;
    mTerminalVelocity = kTerminalSpeed;
    mDelay = 0;
    mOwnerUniqueID = 0;
    mFollowOffsetY = 0;
    return 1;
}

daObj1UpLogo_c *daObj1UpLogo_c_classInit() {
    return new daObj1UpLogo_c();
}

extern "C" SpawnInfo<daObj1UpLogo_c> g_profile_OBJ_1UPLOGO = {
    daObj1UpLogo_c_classInit,
    0x014b,
    0x014d,
    ACTOR_UPDATE_MASK_STAR_CUTSCENE | ACTOR_UPDATE_MASK_TALK,
    0,
    0x0000a000,
    0,
    0,
};

ModelFile gBig1upNumberModelFile(ASSET_BIG_1UP_NUMBER_BMD);
TexSeqFile gBig1upNumberTextureSequenceFile(ASSET_BIG_1UP_NUMBER_BTP);
