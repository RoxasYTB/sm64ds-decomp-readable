#include "game/actors/object/number_display.h"
#include "game/actor/spawn_params.h"
#include "game/actors/item/power_star.h"
#include "engine/file/shared_file_ref.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "engine/math/matrix_stack.h"
#include "nitro/fx/fx_types.h"

#define OBJ_NUMBER_SILVER_PARAM 0x10
#define OBJ_NUMBER_DIGIT_PARAM_MASK 15
#define OBJ_NUMBER_DIGIT_COUNT 10
#define OBJ_NUMBER_STAR_CAM_SEQ_DONE 0x64
enum daObjNumber_c_ActorId {
    ACTOR_STAR = 178,
};

inline void *Particle::System::NewSimple(u32 id, const Vector3 &pos) {
    return NewSimple(id, pos.x, pos.y, pos.z);
}

extern TexSeqFile gSNumberTextureSequenceFile;
extern ModelFile gSilverNumberModelFile;
extern TexSeqFile gNumberTextureSequenceFile;
extern ModelFile gNumberModelFile;

extern u32 gNextActorUpdateMask;

daObjNumber_c *daObjNumber_c_classInit(void) {
    return new daObjNumber_c();
}

extern "C" SpawnInfo<daObjNumber_c> g_profile_OBJ_NUMBER = {
    daObjNumber_c_classInit,
    0x014a,
    0x014c,
    ACTOR_UPDATE_MASK_STAR_CUTSCENE | ACTOR_UPDATE_MASK_TALK,
    0,
    0x0000a000,
    0,
    0,
};

s32 daObjNumber_c::InitResources() {
    if (param1 & OBJ_NUMBER_SILVER_PARAM) {
        dExtAnmTexPat_c::LoadFile(gSNumberTextureSequenceFile);
        BMD_File *m = dExtSimpleModel_c::LoadFile(gSilverNumberModelFile);
        if (mModel.SetFile(m, 1, 1) == 0)
            return 0;
        dExtAnmTexPat_c::Prepare(*(BMD_File *)gSilverNumberModelFile.filePtr,
                                 *(BTP_File *)gSNumberTextureSequenceFile.filePtr);
        mTextureSequence.SetFile(*(BTP_File *)gSNumberTextureSequenceFile.filePtr, ANIM_PLAY_ONCE, 0,
                                 0);
        mTextureSequence.currFrame = (int)((((param1 & OBJ_NUMBER_DIGIT_PARAM_MASK) % OBJ_NUMBER_DIGIT_COUNT) << 16) >> 4);
    } else {
        dExtAnmTexPat_c::LoadFile(gNumberTextureSequenceFile);
        BMD_File *m = dExtSimpleModel_c::LoadFile(gNumberModelFile);
        if (mModel.SetFile(m, 1, 1) == 0)
            return 0;
        dExtAnmTexPat_c::Prepare(*(BMD_File *)gNumberModelFile.filePtr,
                                 *(BTP_File *)gNumberTextureSequenceFile.filePtr);
        mTextureSequence.SetFile(*(BTP_File *)gNumberTextureSequenceFile.filePtr, ANIM_PLAY_ONCE, 0, 0);
        mTextureSequence.currFrame = (int)((((param1 & OBJ_NUMBER_DIGIT_PARAM_MASK) % OBJ_NUMBER_DIGIT_COUNT) << 16) >> 4);
    }

    mState = 0;
    mStartPos.x = mPos.x;
    mStartPos.y = mPos.y;
    mStartPos.z = mPos.z;
    mSpeed.y = FX32_CONST(20);
    mVertAccel = -FX32_CONST(2);
    mTerminalVelocity = -FX32_CONST(50);
    mDelay = 0;
    mOwnerUniqueID = 0;
    mFollowOffsetY = 0;
    return 1;
}

s32 daObjNumber_c::Behavior() {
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
            mSpeed.y = FX32_CONST(15);
            mState++;
        }
        break;
    case 1:
        if (mPos.y < mStartPos.y) {
            Particle::System::NewSimple(kPtclItemVanish, mPos);
            MarkForDestruction();
        }
        break;
    }

    pos = mPos;
    if (mOwnerUniqueID != 0) {
        dActor_c *other = FindWithID(mOwnerUniqueID);
        if (other != 0) {
            {
                const Vector3 &op = other->mPos;
                pos = op;
            }
            pos.y += mFollowOffsetY + (mPos.y - mStartPos.y);
        }
    }
    Matrix4x3_FromTranslation(&mModel.mat4x3, pos.x >> 3, pos.y >> 3, pos.z >> 3);
    return 1;
}

s32 daObjNumber_c::Render() {
    if (gNextActorUpdateMask & ACTOR_UPDATE_MASK_STAR_CUTSCENE) {
        daStar_c *a = 0;
        for (;;) {
            if ((a = (daStar_c *)FindWithActorID(ACTOR_STAR, a)) == 0)
                break;
            if (a->mKind == daStar_c::KIND_6 && a->mCamSeq == OBJ_NUMBER_STAR_CAM_SEQ_DONE) {
                MarkForDestruction();
                return 1;
            }
        }
    }

    if (mDelay != 0) {
        mDelay--;
        return 1;
    }

    mTextureSequence.Update(mModel.data);
    mModel.Render(0);
    return 1;
}

s32 daObjNumber_c::CleanupResources() {
    if (param1 & OBJ_NUMBER_SILVER_PARAM) {
        gSilverNumberModelFile.Release();
        gSNumberTextureSequenceFile.Release();
    } else {
        gNumberModelFile.Release();
        gNumberTextureSequenceFile.Release();
    }
    return 1;
}

daObjNumber_c *daObjNumber_c::SetOwner(dActor_c *owner) {
    if (!owner)
        return this;
    mOwnerUniqueID = owner->uniqueID;
    mFollowOffsetY = mPos.y - owner->mPos.y;
    return this;
}
