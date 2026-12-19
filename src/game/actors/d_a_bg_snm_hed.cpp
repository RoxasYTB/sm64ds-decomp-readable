//cpp
/* daBgSnmHed_c -- the snowman's head (BIG_SNOWMAN_HEAD), ov072
 * Its RTTI names dActor_c as the base. The destructor is the key function.
 * defer_codegen off emits D1 at daBgSnmHed_c, D0 at daBgSnmHed_c, then a D2
 * with no ROM home. Source order is ROM order. The factory was
 * SnowmanHead_Spawn; `new daBgSnmHed_c()` is the same sequence.
 */

#pragma defer_codegen off

/* daBgSnmHed_c::mStateValue, the index into gBgSnmHedStates: the head cries
 * and talks while it waits for its body, jumps onto it, then gives the star. */
#define SNM_HED_STATE_CRY 0
#define SNM_HED_STATE_TALK 1
#define SNM_HED_STATE_JUMP_ON_BODY 2
#define SNM_HED_STATE_GIVE_STAR 3


#include "decl_common.h"
#include "daBgSnmHed_c.h"
#include "SpawnInfo.h"
#include "daPly_c.h"
#include "SharedFilePtr.h"
#include "dExtAnmTexPat_c.h"
#include "dBgCh_Gnd.h"
#include "Sound.h"
#include "math/Approach.h"
#include "math/CalcLib.h"
#include "math/MtxStack.h"
#include "Particle__System.h"
#include "ParticleIds.h"
#include "nitro/fx/fx.h"
#include "sound_data.h"
#include "player_talk_ids.h"

/* dActor_c::mFlags bits, after the bit table in include/dActor_c.h. */
#define MFLAG_CLIP_BEHAVIOR 0x1


/* Actor ids, from symbols/actor_debug_names.tsv. */
#define ACTOR_STAR 178

#define SNM_HED_MSG_AFTER_STAR 0xb1 /* ShowMessage ids, as used by each state */
#define SNM_HED_MSG_TALK 0xaf
#define SNM_HED_PARAM_MASK 0xf /* param1's low nibble: the star id */
#define SNM_HED_STAR_PARAM_FLAG 0x40 /* or-ed into the star's spawnParam */
#define SNM_HED_TURN_STEP 0x514
#define SNM_HED_JUMP_WAIT 120
#define SNM_HED_TALK_WAIT 150
#define SNM_HED_NUM_TEXTURE_SEQUENCES 2

struct BMD_File;
struct BTP_File;

/* Runtime asset handles, distinct from the NitroFS file IDs. */
enum BgSnmHedAssetId {
    ASSET_BIG_SNOWMAN_CRY_BTP = 0x02ae,
    ASSET_BIG_SNOWMAN_HEAD_BMD = 0x02af,
    ASSET_BIG_SNOWMAN_SMILE_BTP = 0x02b0
};

/* This TU's statics, in the order the retail initializer
 * builds them. */
ModelFile gBgSnmHedModelFile(ASSET_BIG_SNOWMAN_HEAD_BMD);
TexSeqFile gBigSnowmanCryTextureSequenceFile(ASSET_BIG_SNOWMAN_CRY_BTP);
TexSeqFile gBigSnowmanSmileTextureSequenceFile(ASSET_BIG_SNOWMAN_SMILE_BTP);

extern SharedFilePtr *const sBigSnowmanTextureSequenceFiles[2] = {
    &gBigSnowmanCryTextureSequenceFile,
    &gBigSnowmanSmileTextureSequenceFile,
};

daBgSnmHed_c::StateEntry gBgSnmHedStates[4] = {
    {&daBgSnmHed_c::InitState0, &daBgSnmHed_c::State0},
    {&daBgSnmHed_c::InitState1, &daBgSnmHed_c::State1},
    {&daBgSnmHed_c::InitState2, &daBgSnmHed_c::State2},
    {&daBgSnmHed_c::InitState3, &daBgSnmHed_c::State3},
};

daBgSnmHed_c::~daBgSnmHed_c() {}

void daBgSnmHed_c::UpdateModel() {
    Matrix4x3_FromRotationY(&mModel.mat4x3, mAngle.y);
    mModel.mat4x3.t.x = mPos.x >> 3;
    mModel.mat4x3.t.y = (mPos.y + FX32_CONST(150)) >> 3;
    mModel.mat4x3.t.z = mPos.z >> 3;
}

int daBgSnmHed_c::State3() {
    Vector3 pos;
    pos.x = mPos.x;
    pos.y = mPos.y;
    pos.z = mPos.z;
    pos.y += FX32_CONST(450);

    switch (mSubstate) {
    case 0:
        mTalkPlayer = ClosestPlayer();
        if (Vec3_HorzDist(&mPos, &mTalkPlayer->mPos) < FX32_CONST(280)) {
            if (mTalkPlayer->StartTalk(*this, true))
                mSubstate++;
        }
        break;
    case 1:
        if (mTalkPlayer->ShowMessage(*this, SNM_HED_MSG_AFTER_STAR, &pos, 0, 2)) /* the last two arguments of ShowMessage */
            mSubstate++;
        break;
    case 2: /* waits for the message to end, then spawns the star */
        if (mTalkPlayer->GetTalkState() == PLAYER_TALK_NONE) {
            u8 starID = param1 & SNM_HED_PARAM_MASK;
            Spawn(ACTOR_STAR, starID | SNM_HED_STAR_PARAM_FLAG, mPos, 0, mAreaId, -1);
            mSubstate++;
        }
        break;
    }
    mTextureSequence.Advance();
    ApproachLinear(mAngle.y, DEG(-90), SNM_HED_TURN_STEP);
    mPos.y = -FX32_CONST(957.515625);
    return 1;
}

int daBgSnmHed_c::InitState3() {
    mTextureSequence.SetFile(*(BTP_File *)gBigSnowmanSmileTextureSequenceFile.filePtr, ANIM_LOOP, FX32_ONE,
                             0);
    mVertAccel = 0;
    mTerminalVelocity = 0;
    mSubstate = 0;
    mStateValue = SNM_HED_STATE_GIVE_STAR;
    return 1;
}

int daBgSnmHed_c::State2() {
    Vector3 pos;
    switch (mSubstate) {
    case 0:
        UpdatePos(&mCylinder);
        if (mSpeed.y < 0 && mPos.y < -FX32_CONST(957.515625)) {
            pos.x = mPos.x;
            pos.y = mPos.y;
            pos.z = mPos.z;
            Earthquake(pos, FX32_CONST(1500));
            PlayBank3SoundAt(NCS_SE_SCT_GYK_LAND, &mCamSpacePos);
            Particle::System::NewSimple(kPtclBigSnowmanHeadLandA, mPos.x, mPos.y, mPos.z);
            Particle::System::NewSimple(kPtclBigSnowmanHeadLandB, mPos.x, mPos.y, mPos.z);
            Sound::PlaySub(NCS_BGM_NAZO, SOUND_VOLUME_DUCKED, SOUND_VOLUME_MAX, FX32_CONST(21.4), 0);
            mSubstate++;
        }
        break;
    case 1:
        if (DecIfAbove0_Byte(&mStateTimer) == 0) {
            Sound::PlaySub(NCS_BGM_NAZO, SOUND_VOLUME_MAX, 0, FX32_CONST(21.4), 0);
            SetState(SNM_HED_STATE_GIVE_STAR);
        }
        break;
    }
    return 1;
}

int daBgSnmHed_c::InitState2() {
    mFlags &= ~MFLAG_CLIP_BEHAVIOR;
    mVertAccel = -FX32_CONST(2);
    mTerminalVelocity = -FX32_CONST(60);
    mSpeed.y = FX32_CONST(45);
    mStateTimer = SNM_HED_JUMP_WAIT;
    mSubstate = 0;
    mStateValue = SNM_HED_STATE_JUMP_ON_BODY;
    return 1;
}

int daBgSnmHed_c::State1() {
    switch (mSubstate) {
    case 0: {
        short angle = Vec3_HorzAngle(&mPos, &mTalkPlayer->mPos);
        if (ApproachLinear(mAngle.y, angle, SNM_HED_TURN_STEP)) {
            Vector3 pos;
            pos.x = mPos.x;
            pos.y = mPos.y;
            pos.z = mPos.z;
            pos.y += FX32_CONST(250);
            if (mTalkPlayer->ShowMessage(*this, SNM_HED_MSG_TALK, &pos, 0, 0))
                mSubstate++;
        }
        break;
    }
    case 1:
        if (mTalkPlayer->GetTalkState() == PLAYER_TALK_NONE)
            SetState(SNM_HED_STATE_CRY);
        break;
    }
    return 1;
}

int daBgSnmHed_c::InitState1() {
    mSubstate = 0;
    mStateTimer = SNM_HED_TALK_WAIT;
    mStateValue = SNM_HED_STATE_TALK;
    return 1;
}

int daBgSnmHed_c::State0() {
    ApproachLinear(mAngle.y, DEG(-90), SNM_HED_TURN_STEP);
    mTextureSequence.Advance();
    if (mBodyArriving) {
        SetState(SNM_HED_STATE_JUMP_ON_BODY);
        return 1;
    }
    if (DecIfAbove0_Byte(&mStateTimer) == 0) {
        daPly_c *player = ClosestPlayer();
        if (Vec3_HorzDist(&mPos, &player->mPos) < FX32_CONST(280) && player->StartTalk(*this, true) != 0) {
            mTalkPlayer = player;
            SetState(SNM_HED_STATE_TALK);
        }
    }
    return 1;
}

int daBgSnmHed_c::InitState0() {
    mTextureSequence.SetFile(*(BTP_File *)gBigSnowmanCryTextureSequenceFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    mVertAccel = 0;
    mTerminalVelocity = 0;
    mStateValue = SNM_HED_STATE_CRY;
    return 1;
}

void daBgSnmHed_c::CallStateBehavior() {
    (this->*mState->behavior)();
}

void daBgSnmHed_c::CallStateInit() {
    (this->*mState->init)();
}

void daBgSnmHed_c::SetState(int state) {
    mState = &gBgSnmHedStates[state];
    CallStateInit();
}

int daBgSnmHed_c::CleanupResources() {
    gBgSnmHedModelFile.Release();
    int i = 0;
    do {
        sBigSnowmanTextureSequenceFiles[i]->Release();
        i++;
    } while (i < SNM_HED_NUM_TEXTURE_SEQUENCES);
    return 1;
}

void daBgSnmHed_c::OnPendingDestroy() {}

int daBgSnmHed_c::Render() {
    mTextureSequence.Update(mModel.data);
    mModel.Render(&mScale);
    return 1;
}

int daBgSnmHed_c::Behavior() {
    CallStateBehavior();
    mCylinder.Clear();
    mCylinder.Update();
    UpdateModel();
    return 1;
}

int daBgSnmHed_c::InitResources() {
    struct Vector3 pos;
    int i;

    mModel.SetFile(dExtSimpleModel_c::LoadFile(gBgSnmHedModelFile), 1, -1);

    for (i = 0; i < SNM_HED_NUM_TEXTURE_SEQUENCES; i++) {
        SharedFilePtr *tex = sBigSnowmanTextureSequenceFiles[i];
        dExtAnmTexPat_c::LoadFile(*tex);
        dExtAnmTexPat_c::Prepare(*(BMD_File *)gBgSnmHedModelFile.filePtr,
                                 *(BTP_File *)tex->filePtr);
    }

    mCylinder.Init(this, FX32_CONST(150), FX32_CONST(300), DCC_CHAR_PROJECTILE | DCC_PLAYER_INTERACT, 0);
    mScale.x = FX32_CONST(1.5);
    mScale.y = FX32_CONST(1.5);
    mScale.z = FX32_CONST(1.5);
    mWithMeshClsn.Init(this, FX32_CONST(150), FX32_CONST(150), 0, 0);

    pos.x = mPos.x;
    pos.y = mPos.y;
    pos.z = mPos.z;
    pos.y += FX32_CONST(20);
    dBgCh_Gnd ground;
    ground.SetObjAndPos(pos, 0);
    if (ground.DetectClsn() != 0)
        mPos.y = ground.clsnY;
    else
        mPos.y = pos.y;

    SetState(SNM_HED_STATE_CRY);
    UpdateModel();
    return 1;
}

daBgSnmHed_c *daBgSnmHed_c_classInit() {
    return new daBgSnmHed_c();
}

/* The actor profile, in SpawnInfo's layout (include/SpawnInfo.h): the
 * factory, behavior and render priorities (the behavior priority equals the
 * BIG_SNOWMAN_HEAD registry id), actor flags, then the clip offset Y, clip
 * radius, clip distance and far distance passed to SetRanges. The retail
 * values are unchanged. */
SpawnInfo<daBgSnmHed_c> g_profile_BIG_SNOWMAN_HEAD = {
    daBgSnmHed_c_classInit, 0x0111, 0x0084, 3, 0x96000, 0x96000, 0x01194000, 0x00bb8000};
