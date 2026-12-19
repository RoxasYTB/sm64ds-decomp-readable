//cpp
/* daBrq_c -- the Amp (BIRIKYU 266), ov070.
 *
 * It circles its spawn point -- radius 180.0 when param1 bit 1 is set,
 * otherwise 360.0, its direction set by param1 bit 0 -- bobbing and pulsing
 * in size, with its loop sound playing. Once its 15-frame start timer runs
 * out, a Mario who touches it is shocked (daPly_c::Shock) and it rests for 60
 * frames (state 0) before circling again. A hit with collider flag 0x10
 * defeats it instead: it counts a mega kill, flies off tumbling and poofs on
 * landing or after 45 frames (state 2).
 *
 * Source is reverse ROM order: the factory first, the destructor group
 * last. InitResources is the key function; the inline destructor in the
 * header emits retail D1 then D0 plus the complete class data group.
 */

#include "common.h"
#include "daBrq_c.h"
#include "nitro/fx/fx.h"
#include "SpawnInfo.h"
#include "SharedFilePtr.h"
#include "math/Approach.h"
#include "Sound.h"
#include "Particle__System.h"
#include "ParticleIds.h"
#include "dBgCh_Gnd.h"
#include "daPly_c.h"
#include "math/MtxStack.h"
#include "nitro/fx/fx_trig.h"
#include "math/CalcLib.h"
#include "sound_data.h"
#include "Sublevel.h"

/* sBrqStates indices: the state SetState installs. */
#define STATE_COOLDOWN 0
#define STATE_ACTIVE 1
#define STATE_DEFEATED 2



/* dActor_c::mFlags bits, after the bit table in include/dActor_c.h. */
#define MFLAG_CLIP_BEHAVIOR 0x1

/* Actor ids, from symbols/actor_debug_names.tsv. */
#define ACTOR_PLAYER 191

#define BRQ_NUM_ANIMS 2
#define BRQ_COOLDOWN_FRAMES 60
#define BRQ_START_FRAMES 15
#define BRQ_DEFEAT_FRAMES 45
#define BRQ_TURN_TARGET 1000
#define BRQ_TURN_STEP 20
#define BRQ_SCALE_PULSE 0x555 /* amplitude of the scale pulse, in FX_MUL */
#define BRQ_SHADOW_ALPHA 0xf

extern signed char gCurrentSublevel;

/* Runtime asset handles resolved through the overlay 0 file table. */
enum daBrq_c_AssetId {
    ASSET_BIRIKYU_BMD = 0x02b1,
    ASSET_BIRIKYU_ELEC_BCA = 0x02b2,
    ASSET_BIRIKYU_ELEC_BMD = 0x02b3,
    ASSET_BIRIKYU_ELEC_BTP = 0x02b4,
    ASSET_BIRIKYU_ELEC_STOP_BCA = 0x02b5
};

ModelFile gBirikyuModelFile(ASSET_BIRIKYU_BMD);
ModelFile gBirikyuElecModelFile(ASSET_BIRIKYU_ELEC_BMD);
AnimFile gBirikyuElecAnimationFile(ASSET_BIRIKYU_ELEC_BCA);
AnimFile gBirikyuElecStopAnimationFile(ASSET_BIRIKYU_ELEC_STOP_BCA);
TexSeqFile gBirikyuElecTextureSequenceFile(ASSET_BIRIKYU_ELEC_BTP);

/* Retail stores the six member-pointer constants in .data.brqPmf.
 * Definition order is the initializer's copy order; the manifest reorders
 * the equal-sized .data sections to address order. */
daBrq_c::State sBrqStates[3] = {
    {&daBrq_c::EnterCooldownState, &daBrq_c::UpdateCooldownState},
    {&daBrq_c::EnterActiveState, &daBrq_c::UpdateActiveState},
    {&daBrq_c::EnterDefeatedState, &daBrq_c::UpdateDefeatedState},
};

Vector3 sBrqCylinderOffset(0, -0x28000, 0);

/* Actor ID 0xbf is PLAYER. This int-returning predicate is what makes the
 * ROM materialize 0/1 before testing it. */
static inline int IsPlayerActor(dActor_c *actor) {
    return actor->actorID == ACTOR_PLAYER;
}

daBrq_c *daBrq_c_classInit() {
    return new daBrq_c();
}

extern "C" SpawnInfo<daBrq_c> g_profile_BIRIKYU = {
    daBrq_c_classInit, 0x010a, 0x007d, 0x00000003, 0, 0x00028000, 0x01000000, 0x00a28000};

/* The BTA's texture-SRT keys: one scale, one translation, sixty rotation
 * keys and the single material record that names its target. */
extern const fx32 sBrqElecTexScaleKeys[1] = {0x1000};
extern const fx32 sBrqElecTexTranslationKeys[1] = {0};
extern char sBrqElecTexMaterialName[16];
extern const BTAMaterialRecord sBrqElecTexMaterials[1] = {
    {0xffff, 0, (char *)sBrqElecTexMaterialName, {1, 0}, {1, 0}, {60, 0}, {1, 0}, {1, 0}},
};
extern const u16 sBrqElecTexRotationKeys[60] = {
    0x0044, 0x0089, 0x00cd, 0x0111, 0x0155, 0x019a, 0x01de, 0x0222, 0x0266, 0x02ab, 0x02ef, 0x0333,
    0x0377, 0x03bc, 0x0400, 0x0444, 0x0489, 0x04cd, 0x0511, 0x0555, 0x059a, 0x05de, 0x0622, 0x0666,
    0x06ab, 0x06ef, 0x0733, 0x0777, 0x07bc, 0x0800, 0xf844, 0xf889, 0xf8cd, 0xf911, 0xf955, 0xf99a,
    0xf9de, 0xfa22, 0xfa66, 0xfaab, 0xfaef, 0xfb33, 0xfb77, 0xfbbc, 0xfc00, 0xfc44, 0xfc89, 0xfccd,
    0xfd11, 0xfd55, 0xfd9a, 0xfdde, 0xfe22, 0xfe66, 0xfeab, 0xfeef, 0xff33, 0xff77, 0xffbc, 0x0000,
};

extern SharedFilePtr *const sBrqAnimFiles[2] = {
    &gBirikyuElecAnimationFile,
    &gBirikyuElecStopAnimationFile,
};
extern char sBrqElecTexMaterialName[16] = "mat_bilikyu2";
/* The BTA template Prepare rebases and resolves against the model. */
BTA_File sBrqElecTexAnimation = {
    60,
    0,
    (fx32 *)sBrqElecTexScaleKeys,
    (u16 *)sBrqElecTexRotationKeys,
    (fx32 *)sBrqElecTexTranslationKeys,
    1,
    0,
    (BTAMaterialRecord *)sBrqElecTexMaterials,
};

int daBrq_c::InitResources() {
    BMD_File *bmd;
    bmd = dExtSimpleModel_c::LoadFile(gBirikyuModelFile);
    mAnmModel.SetFile(bmd, 1, 1);
    bmd = dExtSimpleModel_c::LoadFile(gBirikyuElecModelFile);
    mModel.SetFile(bmd, 1, 1);

    int i;
    for (i = 0; i < BRQ_NUM_ANIMS; i++) {
        dExtFrameCtrl_c::LoadFile(*sBrqAnimFiles[i]);
    }

    BMD_File *bmd2 = (BMD_File *)gBirikyuElecModelFile.filePtr;
    BTP_File *btp = dExtAnmTexPat_c::LoadFile(gBirikyuElecTextureSequenceFile);
    dExtAnmTexPat_c::Prepare(*bmd2, *btp);

    bmd2 = (BMD_File *)gBirikyuElecModelFile.filePtr;
    dExtAnmTexSRT_c::Prepare(*bmd2, sBrqElecTexAnimation);

    if (!mShadowModel.InitCylinder())
        return 0;

    if ((unsigned char)((param1 >> 1) & 1)) {
        SetRanges(0, FX32_CONST(525), FX32_CONST(4096), FX32_CONST(2600));
    } else {
        SetRanges(0, FX32_CONST(705), FX32_CONST(4096), FX32_CONST(2600));
    }

    mdCcAcPos_c.Init(this, sBrqCylinderOffset, FX32_CONST(45), FX32_CONST(80), DCC_CHAR_MOVEMENT | DCC_ENEMY, DCC_YOSHI_TONGUE);
    mWithMeshClsn.Init(this, FX32_CONST(45), FX32_CONST(45), 0, 0);

    mVertAccel = 0;
    mTerminalVelocity = 0;
    SetState(STATE_ACTIVE);

    mMat4x3 = IDENTITY_MATRIX4X3;

    UpdateModelTransform();
    return 1;
}

int daBrq_c::Behavior() {
    UpdateState();
    mCylinderOffset.y += sBrqCylinderOffset.y;
    mdCcAcPos_c.SetPosRelativeToActor(mCylinderOffset);
    mdCcAcPos_c.Clear();
    mdCcAcPos_c.Update();
    UpdateModelTransform();
    return 1;
}

int daBrq_c::Render() {
    mAnmModel.Render(0);

    if (mState != STATE_COOLDOWN && mState != STATE_DEFEATED) {
        mTextureSequence.Update(mModel.data);
        mTextureTransformer.Update(mModel.data);
        mModel.Render(&mScale);
    }

    return 1;
}

void daBrq_c::OnPendingDestroy() {}

int daBrq_c::CleanupResources() {
    gBirikyuModelFile.Release();
    gBirikyuElecModelFile.Release();

    int i = 0;
    do {
        sBrqAnimFiles[i]->Release();
        i++;
    } while (i < BRQ_NUM_ANIMS);

    gBirikyuElecTextureSequenceFile.Release();
    return 1;
}

void daBrq_c::SetState(s32 state) {
    mStateHandlers = &sBrqStates[state];
    EnterState();
}

void daBrq_c::EnterState() {
    StateFn *handler = &mStateHandlers->enter;
    (this->**handler)();
}

void daBrq_c::UpdateState() {
    StateFn *handler = &mStateHandlers->update;
    (this->**handler)();
}

s32 daBrq_c::EnterCooldownState() {
    mAnmModel.SetAnim((BCA_File *)gBirikyuElecStopAnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
    mStateTimer = BRQ_COOLDOWN_FRAMES;
    mState = STATE_COOLDOWN;
    return 1;
}

s32 daBrq_c::UpdateCooldownState() {
    mAnmModel.Advance();
    unsigned char timeLeft = DecIfAbove0_Byte(&mStateTimer);
    if (timeLeft == 0) {
        SetState(STATE_ACTIVE);
    }
    return 1;
}

s32 daBrq_c::EnterActiveState() {
    mAnmModel.SetAnim((BCA_File *)gBirikyuElecAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    mAnmModel.speed = FX32_ONE;
    mTextureSequence.SetFile(*(BTP_File *)gBirikyuElecTextureSequenceFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    mTextureSequence.speed = FX32_ONE;
    mTextureTransformer.SetFile(sBrqElecTexAnimation, ANIM_LOOP, FX32_ONE, 0);
    mTextureTransformer.speed = FX32_CONST(2);
    mStateTimer = BRQ_START_FRAMES;
    mTurnSpeed = 0;
    mSpinAngle = 0;
    mScale.x = FX32_ONE;
    mScale.y = FX32_ONE;
    mScale.z = FX32_ONE;
    mState = STATE_ACTIVE;
    return 1;
}

s32 daBrq_c::UpdateActiveState() {
    ApproachLinear(mTurnSpeed, BRQ_TURN_TARGET, BRQ_TURN_STEP);

    if ((u8)(param1 & 1)) {
        mPrevAngle.y = mPrevAngle.y + mTurnSpeed;
    } else {
        mPrevAngle.y = mPrevAngle.y - mTurnSpeed;
    }

    mOrbitAngle = mOrbitAngle + DEG(14.0625);

    int orbitRadius = (u8)(param1 >> 1 & 1) ? FX32_CONST(180.0) : FX32_CONST(360.0);

    mOrbitCenter = mPos;

    mCylinderOffset.x = FX_MUL(orbitRadius, FX_SinIdx((u16)mPrevAngle.y >> 4));
    mCylinderOffset.y = FX_MUL(FX32_CONST(20), FX_SinIdx((u16)mOrbitAngle >> 4));
    mCylinderOffset.z = FX_MUL(orbitRadius, FX_CosIdx((u16)mPrevAngle.y >> 4));

    VEC_Add(&mOrbitCenter, &mCylinderOffset, &mOrbitCenter);

    mSpinAngle = mSpinAngle + DEG(90);

    int scale = FX_MUL(BRQ_SCALE_PULSE, FX_SinIdx((u16)mSpinAngle >> 4)) + FX32_CONST(0.5);
    mScale.x = scale;
    mScale.y = scale;
    mScale.z = scale;

    mAnmModel.Advance();
    mTextureSequence.Advance();
    mTextureTransformer.Advance();

    mSoundHandle = Sound::PlayLong(mSoundHandle, NCS_SEQARC_SCENE, NCS_SE_SCL_BRI_SPARK, mCamSpacePos, 0);

    if (DecIfAbove0_Byte(&mStateTimer) == 0) {
        HandlePlayerCollision();
    }
    return 1;
}

s32 daBrq_c::EnterDefeatedState() {
    Sound::PlayBank0(NCS_SE_PT_HIT_S, mCamSpacePos);
    mFlags &= ~MFLAG_CLIP_BEHAVIOR;
    mVertAccel = -FX32_CONST(2);
    mTerminalVelocity = -FX32_CONST(60);
    mPos.x = mOrbitCenter.x;
    mPos.y = mOrbitCenter.y;
    mPos.z = mOrbitCenter.z;
    mHorzSpeed = FX32_CONST(10);
    mSpeed.y = FX32_CONST(40);
    mStateTimer = BRQ_DEFEAT_FRAMES;
    mAnmModel.SetAnim((BCA_File *)gBirikyuElecStopAnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
    Particle::System::NewSimple(kPtclKnockAwayA, mPos.x, mPos.y, mPos.z);
    Particle::System::NewSimple(kPtclKnockAwayB, mPos.x, mPos.y, mPos.z);
    mState = STATE_DEFEATED;
    return 1;
}


s32 daBrq_c::UpdateDefeatedState() {
    mAngle.x = (mAngle.x - DEG(22.5));
    mAnmModel.Advance();
    UpdatePos(&mdCcAcPos_c);
    dBgCh_Actr_UpdateDiscreteNoLava_veneer(&mWithMeshClsn);

    if (mWithMeshClsn.JustHitGround() != 0 || DecIfAbove0_Byte(&mStateTimer) == 0) {
        PoofDust();
        MarkForDestruction();
    }
    return 1;
}

void daBrq_c::UpdateModelTransform() {
    int shadowDepth;

    if (mState == STATE_DEFEATED) {
        Matrix4x3_FromRotationXYZExt(&mAnmModel.mat4x3, mAngle.x, mAngle.y, mAngle.z);
        mAnmModel.mat4x3.t.x = mPos.x >> 3;
        mAnmModel.mat4x3.t.y = mPos.y >> 3;
        mAnmModel.mat4x3.t.z = mPos.z >> 3;
        mMat4x3.t.x = mPos.x >> 3;
        mMat4x3.t.y = mPos.y >> 3;
        mMat4x3.t.z = mPos.z >> 3;
    } else {
        mAnmModel.mat4x3.t.x = mOrbitCenter.x >> 3;
        mAnmModel.mat4x3.t.y = mOrbitCenter.y >> 3;
        mAnmModel.mat4x3.t.z = mOrbitCenter.z >> 3;
        mModel.mat4x3 = mAnmModel.mat4x3;
        mMat4x3.t.x = mOrbitCenter.x >> 3;
        mMat4x3.t.y = mOrbitCenter.y >> 3;
        mMat4x3.t.z = mOrbitCenter.z >> 3;
    }

    shadowDepth = FX32_CONST(500);
    if (gCurrentSublevel == SUBLEVEL_DESERT_PY) {
        Vector3 pos;
        int y;
        pos.x = mPos.x;
        y = mPos.y;
        pos.y = y;
        pos.z = mPos.z;
        pos.y = y - FX32_CONST(10);
        dBgCh_Gnd ground;
        ground.SetObjAndPos(pos, 0);
        if (ground.DetectClsn() != 0) {
            shadowDepth = (mPos.y - ground.clsnY) + FX32_CONST(40);
        }
    }

    DropShadowRadHeight(mShadowModel, mMat4x3, FX32_CONST(90), shadowDepth, BRQ_SHADOW_ALPHA);
}

s32 daBrq_c::HandlePlayerCollision() {
    u32 id = mdCcAcPos_c.otherOwner;
    if (id == 0)
        return 0;

    dActor_c *other = dActor_c::FindWithID(id);
    if (other == 0 || !IsPlayerActor(other))
        return 0;

    daPly_c *player = (daPly_c *)other;
    if (player->mIsVanish != 0)
        return 0;

    if (mdCcAcPos_c.hitFlags & DCC_MEGA_CHARACTER) {
        mPrevAngle.y = Vec3_HorzAngle(&player->mPos, &mPos);
        mAngle.y = (mPrevAngle.y + DEG(180));
        player->IncMegaKillCount();
        SetState(STATE_DEFEATED);
    } else {
        if (player->Shock(1) != 0)
            SetState(STATE_COOLDOWN);
    }
    return 1;
}
/* The inline destructor and InitResources key function emit the retail D1/D0
 * group without a retained D2 or forcing helper. */
