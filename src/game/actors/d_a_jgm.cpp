//cpp
/* *
 * daJgm_c -- Lakitu (`jgm`, JUGEM 265), ov077.
 *
 * Hovers on a cloud and throws Spinies (actor 0x104), but not while four
 * are already out (CountSpinies). Five states: hover, throw, yoshi-mouth, spit, fall. ov077
 * is mixed (HEAVE_HO 238 / SPINY 260 / LAKITU 265). Not daC_Jugem_c
 * (C_JUGEM 235, ov085).
 */

/* Runtime asset handles resolved through the overlay 0 file table. */
enum d_a_jgm_AssetId {
    ASSET_JUGEM_BMD = 0x034c,
    ASSET_JUGEM_THROW_BCA = 0x034d,
    ASSET_JUGEM_THROW_BTP = 0x034e,
    ASSET_JUGEM_WAIT_BCA = 0x034f,
    ASSET_JUGEM_WAIT_BTP = 0x0350,
    ASSET_PAIPO_BMD = 0x0429,
    ASSET_TOGEZO_BMD = 0x042a
};

#include "common.h"
#include "daJgm_c.h"
#include "SpawnInfo.h"
#include "dBgCh_Gnd.h"
#include "Particle__System.h"
#include "ParticleIds.h"
#include "daPly_c.h"
#include "SharedFilePtr.h"
#include "Sound.h"
#include "SurfaceInfo.h"
#include "nitro/fx/fx.h"
#include "math/Approach.h"
#include "math/MtxStack.h"
#include "nitro/fx/fx_cp.h"
#include "nitro/fx/fx_trig.h"
#include "math/CalcLib.h"
#include "sound_data.h"

#define JGM_HURT_DAMAGE 2  /* second argument of daPly_c::Hurt for this actor's attacks */
#define JGM_NUM_COINS 5 /* coins it is worth when eaten as an egg and when it dies */
#define JGM_ACTIVE_RANGE_PARAM1 FX32_CONST(4200) /* IsTooFarAwayFromPlayer range when param1 is non-zero */
#define JGM_ACTIVE_RANGE FX32_CONST(2000) /* the same range when param1 is zero */
#define JGM_THROW_BALL_FIRST_FRAME 25 /* throw animation frame from which the Spiny ball is drawn and its position tracked */
#define JGM_THROW_RELEASE_FRAME 58 /* last frame the ball is drawn; the Spiny is thrown on it */
#define JGM_MAX_SPINIES 4 /* it throws no more while this many exist (CountSpinies) */
#define JGM_SPIT_OFFSET FX32_CONST(80) /* how far in front of the player the spat-out Jgm appears */

/* Loop bounds: the number of entries each loop walks, named after the array it indexes. */
#define JGM_NUM_ANIM_FILES 2
#define JGM_NUM_TEX_SEQ_FILES 2

/* Timer lengths and thresholds, named after the function and the timer member they belong to. */
#define JGM_ENTER_HOVER_STATE_TIMER_FRAMES 150
#define JGM_UPDATE_HOVER_STATE_TIMER_FRAMES 150
#define JGM_ENTER_SPIT_STATE_TIMER_FRAMES 30
#define JGM_ENTER_FALL_STATE_TIMER_FRAMES 45

/* Positions are shifted right by this to build a model or shadow matrix translation. */
#define JGM_POS_SHIFT 3

/* Collider masks: hit flags this actor reacts to / tests for (see DCC_* in dCc_c.h). */
#define JGM_VULN_FLAGS (DCC_MEGA_CHARACTER | DCC_GROUND_POUND | DCC_PUNCH | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK | DCC_DIVE | DCC_EGG | DCC_EXPLOSION | DCC_YOSHI_TONGUE | DCC_FIRE | 0x20800)
#define JGM_HIT_MASK (DCC_GROUND_POUND | DCC_PUNCH | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK | DCC_DIVE | DCC_EGG | DCC_EXPLOSION | DCC_FIRE | 0x20800)

/* Opacity (0..31) of the drop shadow. */
#define JGM_SHADOW_ALPHA 15

/* sJgmStates indices: the state SetState installs. */
#define STATE_HOVER 0
#define STATE_THROW 1
#define STATE_YOSHI_MOUTH 2
#define STATE_SPIT 3
#define STATE_FALL 4


/* dActor_c::mFlags bits, after the bit table in include/dActor_c.h. */
#define MFLAG_YOSHI_MOUTH_A 0x20000
#define MFLAG_YOSHI_MOUTH_B 0x40000

/* Actor ids, from symbols/actor_debug_names.tsv. */
#define ACTOR_PLAYER 191
#define ACTOR_TOGEZO 260

/* File-scope objects at the end of this file construct the seven resource
 * handles (model files 0x34c/0x429/0x42a, animation files 0x34f/0x34d,
 * texture-sequence files 0x350/0x34e), fill the five-pair state table and
 * set the collision-offset vector (0, -0x1e000, 0). mwcc emits
 * __sinit_d_a_jgm.cpp from those definitions. */

extern "C" {
extern ModelFile gJugemModelFile;
extern ModelFile gPaipoModelFile;
extern ModelFile gTogezoModelFile;
extern AnimFile gJugemWaitAnimationFile;
extern AnimFile gJugemThrowAnimationFile;
extern TexSeqFile gJugemWaitTextureSequenceFile;
extern TexSeqFile gJugemThrowTextureSequenceFile;
extern SharedFilePtr *const sJgmAnimFiles[];
extern TexSeqFile *const sJgmTexSeqFiles[];
extern DaJgmStateHandlers sJgmStates[];
extern Vector3 sJgmCylinderOffset;

}

daJgm_c *daJgm_c_classInit() {
    return new daJgm_c();
}

extern "C" SpawnInfo<daJgm_c> g_profile_JUGEM = {
    daJgm_c_classInit, 0x0109, 0x007c, 0x10000006, 0x0001e000, 0x00064000, 0x01000000, 0x01000000};

void daJgm_c::OnTurnIntoEgg(daPly_c &player) {
    if (player.IsCollectingCap())
        GivePlayerCoins(player, JGM_NUM_COINS, 0);
    else
        player.RegisterEggCoinCount(JGM_NUM_COINS, 0, 0);
    KillAndTrackInDeathTable();
}

s32 daJgm_c::InitResources()
{
    dExtSimpleModel_c::LoadFile(gTogezoModelFile);
    BMD_File *bodyFile = dExtSimpleModel_c::LoadFile(gJugemModelFile);
    mAnmModel.SetFile(bodyFile, 1, 1);
    BMD_File *heldFile = dExtSimpleModel_c::LoadFile(gPaipoModelFile);
    mModel.SetFile(heldFile, 1, 1);
    for (int i = 0; i < JGM_NUM_ANIM_FILES; i++)
        dExtFrameCtrl_c::LoadFile(*sJgmAnimFiles[i]);
    for (int i = 0; i < JGM_NUM_TEX_SEQ_FILES; i++) {
        TexSeqFile *t = sJgmTexSeqFiles[i];
        dExtAnmTexPat_c::LoadFile(*t);
        dExtAnmTexPat_c::Prepare(*(BMD_File *)gJugemModelFile.filePtr, *(BTP_File *)t->filePtr);
    }
    if (mShadowModel.InitCylinder() == 0)
        return 0;
    mdCcAcPos_c.Init(this, sJgmCylinderOffset, FX32_CONST(65), FX32_CONST(120), DCC_CHAR_MOVEMENT | DCC_ENEMY, JGM_VULN_FLAGS);
    mWithMeshClsn.Init(this, FX32_CONST(45), FX32_CONST(45), 0, 0);

    mVertAccel = 0;
    mTerminalVelocity = 0;
    mScale.x = FX32_ONE;
    mScale.y = FX32_ONE;
    mScale.z = FX32_ONE;
    mSpawnPos = mPos;
    mSoundHandle = 0;

    SetState(STATE_HOVER);
    mMatrix = IDENTITY_MATRIX4X3;
    UpdateModels();
    return 1;
}

s32 daJgm_c::Behavior()
{
    int v = param1;
    if (IsTooFarAwayFromPlayer(v ? JGM_ACTIVE_RANGE_PARAM1 : JGM_ACTIVE_RANGE))
        return 1;
    UpdateState();
    UpdateModels();
    return 1;
}

static inline int IsInYoshiMouth(dActor_c *actor) {
    return (actor->mFlags & MFLAG_YOSHI_MOUTH_B) != 0;
}

s32 daJgm_c::Render()
{
    if (IsInYoshiMouth(this))
        return 1;
    mTextureSequence.Update(mAnmModel.data);
    mAnmModel.Render(0);
    if (mState == STATE_THROW) {
        unsigned int v = ((unsigned int)(mAnmModel.currFrame << 4)) >> 0x10;
        if (v >= JGM_THROW_BALL_FIRST_FRAME && v <= JGM_THROW_RELEASE_FRAME)
            mModel.Render(0);
    }
    return 1;
}

void daJgm_c::OnPendingDestroy()
{
}

s32 daJgm_c::CleanupResources()
{
    gJugemModelFile.Release();
    gPaipoModelFile.Release();
    gTogezoModelFile.Release();

    for (int i = 0; i < JGM_NUM_ANIM_FILES; i++)
        sJgmAnimFiles[i]->Release();

    for (int i = 0; i < JGM_NUM_TEX_SEQ_FILES; i++)
        sJgmTexSeqFiles[i]->Release();

    return 1;
}

void daJgm_c::SetState(int state)
{
    mStateHandlers = &sJgmStates[state];
    EnterState();
}

void daJgm_c::EnterState()
{
    DaJgmStateHandler *handler = &mStateHandlers->enter;
    (this->**handler)();
}

void daJgm_c::UpdateState()
{
    DaJgmStateHandler *handler = &mStateHandlers->update;
    (this->**handler)();
}

s32 daJgm_c::EnterHoverState()
{
    mHorzSpeed = FX32_CONST(12);
    mAnmModel.SetAnim((BCA_File *)gJugemWaitAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    mAnmModel.speed = FX32_ONE;
    mTextureSequence.SetFile(*(BTP_File *)gJugemWaitTextureSequenceFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    mTextureSequence.speed = FX32_ONE;
    mTimer = JGM_ENTER_HOVER_STATE_TIMER_FRAMES;
    mState = STATE_HOVER;
    return 1;
}

s32 daJgm_c::UpdateHoverState()
{
    mHorzSpeed = FX32_CONST(12);
    if (DecIfAbove0_Byte(&mTimer) == 0) {
        /* Nested on purpose: one flat && chain is 12 bytes shorter. */
        daPly_c *p = ClosestNonVanishPlayer();
        if (p != 0) {
            if (p->mPos.y < mPos.y && Vec3_HorzDist(&mPos, &p->mPos) < FX32_CONST(400) &&
                CountSpinies() < JGM_MAX_SPINIES)
                SetState(STATE_THROW);
            else
                mTimer = JGM_UPDATE_HOVER_STATE_TIMER_FRAMES;
        } else {
            mTimer = JGM_UPDATE_HOVER_STATE_TIMER_FRAMES;
        }
    }
    UpdateFlight();
    UpdateHoverBob();
    mAnmModel.Advance();
    mTextureSequence.Advance();
    HandlePlayerCollision();
    {
        const Vector3 &offset = sJgmCylinderOffset;
        Vector3 pos;
        pos.y = offset.y + mBobOffsetY;
        pos.x = offset.x;
        pos.z = offset.z;
        mdCcAcPos_c.SetPosRelativeToActor(pos);
    }
    mdCcAcPos_c.Clear();
    mdCcAcPos_c.Update();
    mSoundHandle = Sound::PlayLong(mSoundHandle, NCS_SEQARC_SCENE, NCS_SE_SCL_JGM_FLY, mCamSpacePos, 0);
    return 1;
}

s32 daJgm_c::EnterThrowState()
{
    mAnmModel.SetAnim((BCA_File *)gJugemThrowAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    mAnmModel.SetFlags(ANIM_PLAY_ONCE);
    mAnmModel.speed = FX32_ONE;
    mAnmModel.currFrame = 0;
    mTextureSequence.SetFile(*(BTP_File *)gJugemThrowTextureSequenceFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    mTextureSequence.SetFlags(ANIM_PLAY_ONCE);
    mTextureSequence.speed = FX32_ONE;
    mTextureSequence.currFrame = 0;
    mState = STATE_THROW;
    return 1;
}

s32 daJgm_c::UpdateThrowState()
{
    unsigned int frame = (unsigned int)(mAnmModel.currFrame << 4) >> 16;
    if (frame == JGM_THROW_RELEASE_FRAME) {
        dActor_c::Spawn(ACTOR_TOGEZO, 0, mThrowPos, &mAngle, mAreaId, -1);
        PlayBank3SoundAt(NCS_SE_SCT_THROW_S, &mCamSpacePos);
    }
    if (mAnmModel.Finished())
        SetState(STATE_HOVER);
    UpdateFlight();
    UpdateHoverBob();
    mAnmModel.Advance();
    mTextureSequence.Advance();
    HandlePlayerCollision();
    {
        const Vector3 &offset = sJgmCylinderOffset;
        Vector3 pos;
        pos.y = offset.y + mBobOffsetY;
        pos.x = offset.x;
        pos.z = offset.z;
        mdCcAcPos_c.SetPosRelativeToActor(pos);
    }
    mdCcAcPos_c.Clear();
    mdCcAcPos_c.Update();
    mSoundHandle = Sound::PlayLong(mSoundHandle, NCS_SEQARC_SCENE, NCS_SE_SCL_JGM_FLY, mCamSpacePos, 0);
    return 1;
}

s32 daJgm_c::EnterYoshiMouthState()
{
    mHorzSpeed = 0;
    mdCcAcPos_c.Clear();
    mState = STATE_YOSHI_MOUTH;
    return 1;
}

static inline int IsFlagSet(dActor_c *actor, u32 bit) {
    return (actor->mFlags & bit) != 0;
}

static inline int IsBeingEaten(dActor_c *actor) {
    return (actor->mFlags & MFLAG_YOSHI_MOUTH_A) != 0;
}

s32 daJgm_c::UpdateYoshiMouthState()
{
    if (IsInYoshiMouth(this)) {
        dActor_c *carrier = mEatingPlayer;
        s32 *carrierPos = &carrier->mPos.x;
        mPos.x = carrierPos[0];
        mPos.y = carrierPos[1];
        mPos.z = carrierPos[2];
    }
    if (IsFlagSet(this, ACTOR_FLAG_SPAT_OUT))
        SetState(STATE_SPIT);
    else if (!IsBeingEaten(this) && !IsInYoshiMouth(this))
        SetState(STATE_HOVER);
    return 1;
}

s32 daJgm_c::EnterSpitState()
{
    mFlags &= ~ACTOR_FLAG_SPAT_OUT;

    mHorzSpeed = mEatingPlayer->mHorzSpeed + FX32_CONST(10);
    mPrevAngle.y = mEatingPlayer->mAngle.y;
    mPos = mEatingPlayer->mPos;
    mPos.x += FX_MUL(FX_SinIdx((u16)mPrevAngle.y >> 4), JGM_SPIT_OFFSET);
    mPos.y += FX32_CONST(80);
    mPos.z += FX_MUL(FX_CosIdx((u16)mPrevAngle.y >> 4), JGM_SPIT_OFFSET);

    mAngVelY = DEG(157.5);
    mTimer = JGM_ENTER_SPIT_STATE_TIMER_FRAMES;
    mEatingPlayer = 0;
    mState = STATE_SPIT;
    return 1;
}

s32 daJgm_c::UpdateSpitState()
{
    mAngle.y = (short)(mAngle.y + mAngVelY);
    ApproachLinear2(mAngVelY, 0, DEG(4.21875));
    UpdatePos(&mdCcAcPos_c);
    UpdateWallAndWater(mWithMeshClsn);
    HandlePlayerCollision();
    mdCcAcPos_c.Clear();
    mdCcAcPos_c.Update();
    if (!DecIfAbove0_Byte(&mTimer))
        SetState(STATE_HOVER);
    return 1;
}

s32 daJgm_c::EnterFallState()
{
    Sound::PlayBank0(NCS_SE_PT_HIT_S, mCamSpacePos);
    mVertAccel = -FX32_CONST(2);
    mTerminalVelocity = -FX32_CONST(60);
    mHorzSpeed = FX32_CONST(10);
    mSpeed.y = FX32_CONST(40);
    mTimer = JGM_ENTER_FALL_STATE_TIMER_FRAMES;
    mAnmModel.SetAnim((BCA_File *)gJugemWaitAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    mAnmModel.speed = FX32_CONST(4);
    {
        int aimHeight = OnAimedAtWithEgg();
        Particle::System::NewSimple(kPtclKnockAwayA, mPos.x, mPos.y + aimHeight, mPos.z);
        int aimHeightAgain = OnAimedAtWithEgg();
        Particle::System::NewSimple(kPtclKnockAwayB, mPos.x, mPos.y + aimHeightAgain, mPos.z);
    }
    mState = STATE_FALL;
    return 1;
}

s32 daJgm_c::UpdateFallState()
{
    mAngle.x = (short)(mAngle.x - DEG(22.5));
    mAnmModel.Advance();
    UpdatePos(&mdCcAcPos_c);
    dBgCh_Actr_UpdateDiscreteNoLava_veneer(&mWithMeshClsn);
    if (mWithMeshClsn.JustHitGround() || !DecIfAbove0_Byte(&mTimer))
        DieAndDropCoins();
    return 1;
}

void daJgm_c::UpdateModels()
{
    if (IsInYoshiMouth(this))
        return;

    Matrix4x3_FromRotationY(&mAnmModel.mat4x3, mAngle.y);
    mAnmModel.mat4x3.t.x = mPos.x >> 3;
    mAnmModel.mat4x3.t.y = (mPos.y + mBobOffsetY) >> 3;
    mAnmModel.mat4x3.t.z = mPos.z >> 3;

    if (mState == STATE_FALL) {
        gScratchMtx = mAnmModel.mat4x3;
        int y1 = OnAimedAtWithEgg() >> 3;
        Matrix4x3_ApplyInPlaceToTranslation(&gScratchMtx, 0, y1, 0);
        Matrix4x3_ApplyInPlaceToRotationX(&gScratchMtx, mAngle.x);
        int y2 = (-OnAimedAtWithEgg()) >> 3;
        Matrix4x3_ApplyInPlaceToTranslation(&gScratchMtx, 0, y2, 0);
        mAnmModel.mat4x3 = gScratchMtx;
    }

    mMatrix.t.x = mPos.x >> 3;
    mMatrix.t.y = mPos.y >> 3;
    mMatrix.t.z = mPos.z >> 3;

    DropShadowRadHeight(mShadowModel, mMatrix, FX32_CONST(90), FX32_CONST(800), JGM_SHADOW_ALPHA);

    if (mState != STATE_THROW)
        return;

    u32 t = (u32)(mAnmModel.currFrame << 4) >> 0x10;
    if (t < JGM_THROW_BALL_FIRST_FRAME)
        return;
    if (t > JGM_THROW_RELEASE_FRAME)
        return;

    Vector3 offset(-FX32_CONST(2), FX32_CONST(1.5), FX32_ONE);
    Vector3 pos;

    gScratchMtx = mAnmModel.mat4x3;
    MTX_Concat43(&mAnmModel.data.transforms[3], &gScratchMtx, &gScratchMtx);

    mThrowPos.x = gScratchMtx.t.x;
    mThrowPos.y = gScratchMtx.t.y;
    mThrowPos.z = gScratchMtx.t.z;

    Vec3_LslInPlace(&mThrowPos, JGM_POS_SHIFT);
    Vec3_Asr(&pos, &mThrowPos, JGM_POS_SHIFT);

    Matrix4x3_FromTranslation(&gScratchMtx, pos.x, pos.y, pos.z);
    Matrix4x3_ApplyInPlaceToRotationY(&gScratchMtx, mAngle.y);
    Matrix4x3_ApplyInPlaceToTranslation(&gScratchMtx, offset.x, offset.y, offset.z);

    mModel.mat4x3 = gScratchMtx;
}

void daJgm_c::UpdateWallAndWater(dBgCh_Actr &collision)
{
    Vector3 nrm;
    Vector3 pos;

    dBgCh_Actr_UpdateDiscreteNoLava_veneer(&collision);
    if (collision.IsOnWall() != 0) {
        collision.GetWallResult()->surface.CopyNormalTo(nrm);
        mTurnDir ^= 1;
    }
    pos = mPos;
    pos.y += FX32_CONST(100);
    {
        dBgCh_Gnd rg;
        rg.SetObjAndPos(pos, 0);
        rg.StartDetectingWater();
        if (rg.DetectClsn() != 0) {
            int yy = rg.clsnY + FX32_CONST(60);
            if (mPos.y < yy)
                mPos.y = yy;
        }
        rg.StopDetectingWater();
    }
}

void daJgm_c::HandlePlayerCollision()
{
    dActor_c *other;
    int b;

    if (FindEgg(mdCcAcPos_c) != 0) {
        Sound::PlayBank0(NCS_SE_PT_HIT_S, mCamSpacePos);
        DieAndDropCoins();
        return;
    }

    {
        unsigned int id = mdCcAcPos_c.otherOwner;
        if (id == 0)
            return;
        other = dActor_c::FindWithID(id);
    }
    if (other == 0)
        return;

    b = (other->actorID == ACTOR_PLAYER);
    if (b == 0)
        return;

    b = ((mFlags & MFLAG_YOSHI_MOUTH_A) != 0);
    if (b != 0) {
        SetState(STATE_YOSHI_MOUTH);
        return;
    }

    daPly_c *player = (daPly_c *)other;
    if ((mdCcAcPos_c.hitFlags & JGM_HIT_MASK)
        || BumpedUnderneathByPlayer(*player) != 0
        || player->IsOnShell() != 0
        || player->mIsMetal != 0) {
        Sound::PlayBank0(NCS_SE_PT_HIT_S, mCamSpacePos);
        DieAndDropCoins();
        return;
    }

    if (mdCcAcPos_c.hitFlags & DCC_MEGA_CHARACTER) {
        mPrevAngle.y = Vec3_HorzAngle(&player->mPos, &mPos);
        mAngle.y = (short)(mPrevAngle.y + DEG(180));
        player->IncMegaKillCount();
        SetState(STATE_FALL);
        return;
    }

    if (JumpedOnByPlayer(mdCcAcPos_c, *player) != 0) {
        player->Bounce(FX32_CONST(40));
        DieAndDropCoins();
        return;
    }

    if (mState == STATE_SPIT)
        return;

    {
        Vector3 v = mPos;
        player->Hurt(v, JGM_HURT_DAMAGE, FX32_CONST(12), 1, 0, 1);
    }
}

void daJgm_c::DieAndDropCoins()
{
    Vector3 t = mPos;
    SpawnCoins(t, JGM_NUM_COINS, FX32_CONST(3), 0);
    PoofDust();
    KillAndTrackInDeathTable();
}

void daJgm_c::UpdateFlight() {
    daPly_c *p = ClosestNonVanishPlayer();
    const Vector3 *target;
    int chaseRange;
    if (p != 0) {
        chaseRange = (param1 != 0) ? FX32_CONST(4200) : FX32_CONST(2000);
        for (;;) {
            if (Vec3_HorzDist(&mSpawnPos, &p->mPos) < chaseRange) {
                int d = mSpawnPos.y - p->mPos.y;
                if (d < 0)
                    d = -d;
                if (d < FX32_CONST(1500)) {
                    target = &p->mPos;
                    break;
                }
            }
            target = &mSpawnPos;
            break;
        }
    } else {
        target = &mSpawnPos;
    }
    int hd = Vec3_HorzDist(&mPos, target);
    short ha = Vec3_HorzAngle(&mPos, target);
    ApproachLinear(mAngle.y, ha, 0x5e8); /* turn step per frame, angle units (about 8.3 degrees) */
    if (mTurnDir != 0)
        mPrevAngle.y = (short)(mAngle.y - TurnOffsetFromDist(hd));
    else
        mPrevAngle.y = (short)(mAngle.y + TurnOffsetFromDist(hd));
    ApproachLinear(mPos.y, target->y + FX32_CONST(300), FX32_CONST(2));
    UpdatePos(&mdCcAcPos_c);
    UpdateWallAndWater(mWithMeshClsn);
}

int daJgm_c::TurnOffsetFromDist(int dist)
{
    if (dist > FX32_CONST(400))
        return 0;
    int q = FX_Div(FX32_CONST(4), FX32_CONST(200));
    long long m = (long long)q * dist;
    m += FX32_CONST(0.5); /* rounds the >> 12 below */
    int r = (int)(m >> 12);
    r = DEG(180) - r;
    return (short)r;
}

int daJgm_c::CountSpinies()
{
    int count = 0;
    dActor_c *spiny = 0;
    do {
        spiny = dActor_c::FindWithActorID(ACTOR_TOGEZO, spiny);
        if (spiny)
            count++;
    } while (spiny);
    return count;
}

void daJgm_c::UpdateHoverBob()
{
    unsigned short v = mBobAngle;
    short s = FX_SinIdx(v >> 4);
    long long prod = (long long)s * FX32_CONST(39); /* bob amplitude */
    mBobOffsetY = (int)((prod + FX32_CONST(0.5)) >> 12);
    mBobAngle = (short)(mBobAngle + DEG(9.84375));
}

int daJgm_c::OnAimedAtWithEgg()
{
    return FX32_CONST(60);
}

ModelFile gJugemModelFile(ASSET_JUGEM_BMD);
ModelFile gPaipoModelFile(ASSET_PAIPO_BMD);
ModelFile gTogezoModelFile(ASSET_TOGEZO_BMD);
AnimFile gJugemWaitAnimationFile(ASSET_JUGEM_WAIT_BCA);
AnimFile gJugemThrowAnimationFile(ASSET_JUGEM_THROW_BCA);
TexSeqFile gJugemWaitTextureSequenceFile(ASSET_JUGEM_WAIT_BTP);
TexSeqFile gJugemThrowTextureSequenceFile(ASSET_JUGEM_THROW_BTP);
DaJgmStateHandlers sJgmStates[5] = {
    {&daJgm_c::EnterHoverState, &daJgm_c::UpdateHoverState},
    {&daJgm_c::EnterThrowState, &daJgm_c::UpdateThrowState},
    {&daJgm_c::EnterYoshiMouthState, &daJgm_c::UpdateYoshiMouthState},
    {&daJgm_c::EnterSpitState, &daJgm_c::UpdateSpitState},
    {&daJgm_c::EnterFallState, &daJgm_c::UpdateFallState},
};
Vector3 sJgmCylinderOffset(0, -0x1e000, 0);

extern TexSeqFile *const sJgmTexSeqFiles[2] = {
    &gJugemWaitTextureSequenceFile,
    &gJugemThrowTextureSequenceFile,
};
extern SharedFilePtr *const sJgmAnimFiles[2] = {
    &gJugemWaitAnimationFile,
    &gJugemThrowAnimationFile,
};

int daJgm_c::OnYoshiTryEat()
{
    return YOSHI_EAT_HOLD;
}
