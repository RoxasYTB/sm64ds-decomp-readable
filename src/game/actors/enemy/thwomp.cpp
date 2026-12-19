enum daDsn_c_AssetId {
    ASSET_DOSUNE_BMD = 0x02f4,
    ASSET_DOSUNE_BTP = 0x02f5,
    ASSET_DOSUNE_KCL = 0x02f6
};

#include "engine/collision/surface_params.h"
#include "audio/sound_ids.h"
#include "game/actors/enemy/thwomp.h"
#include "game/player/player_actor.h"
#include "engine/file/shared_file_ref.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "game/actors/enemy/thwomp_states.h"

#define DSN_HOLD_RISE 10
#define DSN_HOLD_SLAM 5
#define DSN_TRIGGER_WAIT 0x5a

extern ModelFile gDosuneModelFile;
extern ClsnFile gDosuneCollisionFile;
extern TexSeqFile gDosuneTextureSequenceFile;

CLPS_Block sDosuneClpsBlock = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x0002,
    {{CLPS_W0(0, 1, 4, CLPS_NO_VIEW, 0, CLPS_CAMERA_PASS_THROUGH), CLPS_NO_PATH}, {CLPS_W0(0, 0, 4, CLPS_NO_VIEW, 0, CLPS_CAMERA_PASS_THROUGH), CLPS_NO_PATH}, CLPS_UNUSED_ENTRY},
};
DsnBaseFileTable sDosuneFileTable = {
    &gDosuneModelFile,
    &gDosuneCollisionFile,
    &sDosuneClpsBlock,
    &gDosuneTextureSequenceFile,
    0x140000,
    0xe6000,
};

void PlayBank3SoundAtPosition(unsigned int id, const Vector3 *pos);

daDsn_c *daDsn_c_classInit() {
    return new daDsn_c();
}

int daDsn_c::InitResources() {
    mFileTable = &sDosuneFileTable;
    int result = Init();
    mState = DSN_STATE_RISE;
    mHoldTimer = 0;
    mTriggered = 0;
    return result;
}

int daDsn_c::Behavior() {
    if (mState < DSN_STATE_SLAM) {
        if (mTriggered != 0)
            mState = DSN_STATE_SLAM;
    }
    switch (mState) {
    case DSN_STATE_RISE: {
        unsigned short frame = (unsigned short)(mTextureSequence.currFrame >> 12);
        if (frame != 0) {
            mTextureSequence.currFrame = (((unsigned)frame - 1) << 16) >> 4;
            frame = (unsigned short)(mTextureSequence.currFrame >> 12);
            if (frame == 0)
                mHoldTimer = DSN_HOLD_RISE;
        } else {
            if (mHoldTimer != 0)
                mHoldTimer--;
            else
                StateRise();
        }
        break;
    }
    case DSN_STATE_HOVER:
        StateHover();
        break;
    case DSN_STATE_SLAM:
        if (mTriggered != 0) {
            mTextureSequence.currFrame = 0;
            StateSlam();
        } else {
            mTextureSequence.Advance();
            if (mTextureSequence.Finished() != 0) {
                if (mHoldTimer != 0)
                    mHoldTimer--;
                else
                    StateSlam();
            } else {
                mHoldTimer = DSN_HOLD_SLAM;
            }
        }
        break;
    case DSN_STATE_REST:
        StateRest();
        if (mState == DSN_STATE_RECOVER) {
            if (mTriggered != 0) {
                mTimer = DSN_TRIGGER_WAIT;
                mTriggered = 0;
            }
        }
        break;
    case DSN_STATE_RECOVER:
        if (mTriggered != 0) {
            mTriggered = 0;
            mTimer = DSN_TRIGGER_WAIT;
        }
        StateRecover();
        break;
    }
    UpdateModelPosAndRotY();
    UpdateDropShadow();
    if (IsClsnInRange(0, 0) != 0 || WakeNearYoshiEgg() != 0)
        UpdateClsnPosAndRot();
    return 1;
}

void daDsn_c::OnHitByMegaChar(daPly_c &player) {
    player.IncMegaKillCount();
    Vector3 poofPos;
    poofPos.x = mPos.x;
    poofPos.y = mPos.y;
    poofPos.z = mPos.z;
    poofPos.y += OnAimedAtWithEgg();
    Particle::System::NewSimple(kPtclStoneBlockBreak, poofPos.x, poofPos.y, poofPos.z);
    Vector3 poofPosCopy;
    poofPosCopy.x = poofPos.x;
    poofPosCopy.y = poofPos.y;
    poofPosCopy.z = poofPos.z;
    PoofDustAt(poofPosCopy);
    MarkForDestruction();
    PlayBank3SoundAtPosition(NCS_SE_SCT_HIT_LARGE, &mCamSpacePos);
}

int daDsn_c::OnAimedAtWithEgg() {
    return FX32_CONST(206);
}

ModelFile gDosuneModelFile(ASSET_DOSUNE_BMD);
ClsnFile gDosuneCollisionFile(ASSET_DOSUNE_KCL);
TexSeqFile gDosuneTextureSequenceFile(ASSET_DOSUNE_BTP);
