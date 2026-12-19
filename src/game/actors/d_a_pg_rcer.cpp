//cpp
/* daPgRcer_c -- the Cool Cool Mountain racing penguin (PENGUIN_RACER).
 * The path comes from param1. A fall past 0x7d0000 or the cheat volume
 * sets mPlayerCheated; NumStars() == PG_RCER_TOTAL_STARS selects the big penguin.
 *
 * Remaining reconstruction:
 * - Actor position and scale triples are scalar members in dActor_c;
 *   vector views retain their established layout and load grouping.
 * - The state table keeps its address name.
 *   The file handles, the state table, both volumes and
 *   g_profile_PENGUIN_RACER are this TU's statics; mwcc emits their
 *   initializer, __sinit_d_a_pg_rcer.cpp.
 */

#include "daPgRcer_c.h"
#include "Particle__System.h"
#include "ParticleIds.h"
#include "daPly_c.h"
#include "SharedFilePtr.h"
#include "SurfaceInfo.h"
#include "dBgPi.h"
#include "Sound.h"
#include "nitro/fx/fx.h"
#include "math/Approach.h"
#include "SpawnInfo.h"
#include "nitro/fx/fx_cp.h"
#include "math/CalcLib.h"
#include "math/MtxStack.h"
#include "sound_data.h"
#include "player_talk_ids.h"

#define PG_RCER_TOTAL_STARS 150 /* NumStars() once every star is collected */
#define PG_RCER_STAR_MARKER_TYPE 2 /* TrackStar's marker type */
#define PG_RCER_MODEL_SCALE 0x1999 /* mScale on x and z: ~1.6 */
#define PG_RCER_STAR_ID_SHIFT 8 /* param1 bits 8..11 are the star id */
#define PG_RCER_STAR_ID_MASK 0xf
#define PG_RCER_TURN_RATE 0x514 /* ApproachLinear step of his turn toward the player, angle units per frame */
#define PG_RCER_SHOW_MESSAGE_LAST 2 /* ShowMessage's last argument; ordinary NPC talks pass 0 */
#define PG_RCER_CHOICE_NO 2 /* gMsgChoiceResult: the player declined the race */
#define PG_RCER_RELEASE_DELAY_FRAMES 90 /* ReleaseFromTalk: frames the player waits before leaving the talk */
#define PG_RCER_PATH_TURN_DIVISOR 2 /* UpdateAngle divisor of his heading along the path */
#define PG_RCER_NODES_BEFORE_END 2 /* the path counts as finished this many nodes before its last */
#define PG_RCER_FOOT_FRAME_A 9 /* walk-animation frames on which a foot comes down */
#define PG_RCER_FOOT_FRAME_B 0x15
#define PG_RCER_MSG_CHEATED 0xa9 /* final talk when the player cheated */
#define PG_RCER_MSG_PENGUIN_WON 0xaa /* ... when the penguin won */
#define PG_RCER_MSG_PLAYER_WON 0xa8 /* ... when the player won */
#define PG_RCER_STAR_SPAWN_MODE 4 /* UntrackAndSpawnStar's howToSpawnStar */
#define PG_RCER_SPEED_PER_NODE 0x54cc /* target speed gained per path node the player is ahead (~5.3 units) */
#define PG_RCER_BASE_SPEED FX32_CONST(74.5) /* target speed with the player level with him */
#define PG_RCER_PARAM_PATH_ID_MASK 0xff /* param1 bits holding the path id */

/* Message ids, named after the function that shows each; a _BASE id is added to the player's param1. */
#define PG_RCER_MSG_STATE_SHOW_INIT_TEXT 0xab
#define PG_RCER_MSG_STATE_SHOW_INIT_TEXT_2 0xa7

/* Loop bounds: the number of entries each loop walks, named after the array it indexes. */
#define PG_RCER_NUM_ANIM_FILES 7
#define PG_RCER_NUM_MODEL_FILES 3

/* Timer lengths and thresholds, named after the function and the timer member they belong to. */
#define PG_RCER_STATE_SHOW_INIT_TEXT_TALK_WAIT_TIMER_FRAMES 90

/* Opacity (0..31) of the drop shadow. */
#define PG_RCER_SHADOW_ALPHA 15

/* daPgRcer_c::mActionStep in StateShowInitText. */
#define INIT_TEXT_STEP_TURN_TO_PLAYER 0
#define INIT_TEXT_STEP_WAIT_ANSWER 1

/* daPgRcer_c::mActionStep in StatePrepareForRace. */
#define PREPARE_STEP_RELEASE_TALK 0
#define PREPARE_STEP_TURN_TO_START 1
#define PREPARE_STEP_WAIT_ANIM 2

/* daPgRcer_c::mActionStep in StateRace. */
#define RACE_STEP_START_SLIDE 0
#define RACE_STEP_SLIDE 1
#define RACE_STEP_STAND_UP 2

/* daPgRcer_c::mActionStep in StateFinishRace. */
#define FINISH_STEP_WALK_TO_END 0
#define FINISH_STEP_TURN_TO_PLAYER 1

/* daPgRcer_c::mActionStep in StateShowFinalText. */
#define FINAL_TEXT_STEP_WAIT_PLAYER_NEAR 0
#define FINAL_TEXT_STEP_TURN_TO_PLAYER 1
#define FINAL_TEXT_STEP_WAIT_ANSWER 2

/* sPgRcerStates indices: the state SetState installs. */
#define STATE_WAIT_FOR_MARIO 0
#define STATE_SHOW_INIT_TEXT 1
#define STATE_PREPARE_FOR_RACE 2
#define STATE_RACE 3
#define STATE_FINISH_RACE 4
#define STATE_SHOW_FINAL_TEXT 5



extern "C" {

extern unsigned char gMsgChoiceResult;                /* talk-script choice */
}
extern unsigned char NumStars(void);

/* Runtime asset handles resolved through the overlay 0 file table. */
enum PgRcerAssetId {
    ASSET_PENGUIN_BMD = 0x03fb,
    ASSET_PENGUIN_ANGRY_BTP = 0x03fd,
    ASSET_PENGUIN_DIVE_BCA = 0x0400,
    ASSET_PENGUIN_JUMP_ED_BCA = 0x0401,
    ASSET_PENGUIN_JUMP_ST_BCA = 0x0402,
    ASSET_PENGUIN_SLIDER_BCA = 0x0403,
    ASSET_PENGUIN_SLIDER_BTP = 0x0404,
    ASSET_PENGUIN_STAND_UP_BCA = 0x0405,
    ASSET_PENGUIN_WAIT1_BCA = 0x0406,
    ASSET_PENGUIN_WAIT1_BTP = 0x0407,
    ASSET_PENGUIN_WALK_BCA = 0x0408
};

/* This TU's statics, in the order the retail initializer
   builds them. */
ModelFile gOV019PenguinModelFile(ASSET_PENGUIN_BMD);
AnimFile gOV019PenguinWait1AnimationFile(ASSET_PENGUIN_WAIT1_BCA); /* idle */
AnimFile gOV019PenguinWalkAnimationFile(ASSET_PENGUIN_WALK_BCA);
AnimFile gPenguinJumpStAnimationFile(ASSET_PENGUIN_JUMP_ST_BCA);           /* jump */
AnimFile gPenguinJumpEdAnimationFile(ASSET_PENGUIN_JUMP_ED_BCA);           /* land */
AnimFile gPenguinDiveAnimationFile(ASSET_PENGUIN_DIVE_BCA);                /* race start */
AnimFile gPenguinSliderAnimationFile(ASSET_PENGUIN_SLIDER_BCA);            /* race */
AnimFile gPenguinStandUpAnimationFile(ASSET_PENGUIN_STAND_UP_BCA);         /* near finish */
TexSeqFile gOV019PenguinAngryTextureSequenceFile(ASSET_PENGUIN_ANGRY_BTP); /* lost */
TexSeqFile gPenguinSliderTextureSequenceFile(ASSET_PENGUIN_SLIDER_BTP);    /* race */
TexSeqFile gOV019PenguinWait1TextureSequenceFile(ASSET_PENGUIN_WAIT1_BTP); /* neutral */

extern SharedFilePtr *const sPgRcerModelFiles[3] = {
    &gOV019PenguinAngryTextureSequenceFile,
    &gPenguinSliderTextureSequenceFile,
    &gOV019PenguinWait1TextureSequenceFile,
};

extern SharedFilePtr *const sPgRcerAnimFiles[7] = {
    &gOV019PenguinWait1AnimationFile, &gOV019PenguinWalkAnimationFile, &gPenguinJumpStAnimationFile,
    &gPenguinJumpEdAnimationFile,     &gPenguinDiveAnimationFile,      &gPenguinSliderAnimationFile,
    &gPenguinStandUpAnimationFile,
};

/* The six states, {init, behavior}; SetState installs one. */
daPgRcerState sPgRcerStates[6] = {
    {&daPgRcer_c::InitStateWaitForMario, &daPgRcer_c::StateWaitForMario},
    {&daPgRcer_c::InitStateShowInitText, &daPgRcer_c::StateShowInitText},
    {&daPgRcer_c::InitStatePrepareForRace, &daPgRcer_c::StatePrepareForRace},
    {&daPgRcer_c::InitStateRace, &daPgRcer_c::StateRace},
    {&daPgRcer_c::InitStateFinishRace, &daPgRcer_c::StateFinishRace},
    {&daPgRcer_c::InitStateShowFinalText, &daPgRcer_c::StateShowFinalText}};

/* The finish volume and the cheat volume. */
Vector3 sRaceGoalPos(-0x18c28a1, -0x164c644, -0x18f1a11);
Vector3 sRaceTalkPos(-0x1290000, 0x600000, 0);

daPgRcer_c *daPgRcer_c_classInit() {
    return new daPgRcer_c();
}

/* The actor profile, in SpawnInfo's layout (include/SpawnInfo.h): the
   factory, behavior and render priorities (the behavior priority equals the
   PENGUIN_RACER registry id), actor flags, then the clip offset Y, clip
   radius, clip distance and far distance passed to SetRanges. The retail
   values are unchanged. */
SpawnInfo<daPgRcer_c> g_profile_PENGUIN_RACER = {
    daPgRcer_c_classInit, 0x0103, 0x0075, 2, 0x96000, 0x96000, 0x02648000, 0x02648000};

int daPgRcer_c::InitResources()
{
    int i;

    mAnmModel.SetFile(dExtSimpleModel_c::LoadFile(gOV019PenguinModelFile), 1, 1);

    for (i = 0; i < PG_RCER_NUM_ANIM_FILES; i++)
        dExtFrameCtrl_c::LoadFile(*sPgRcerAnimFiles[i]);

    for (int j = 0; j < PG_RCER_NUM_MODEL_FILES; j++) {
        SharedFilePtr *t = sPgRcerModelFiles[j];
        dExtAnmTexPat_c::LoadFile(*t);
        dExtAnmTexPat_c::Prepare(*(BMD_File *)gOV019PenguinModelFile.filePtr,
                                 *(BTP_File *)t->filePtr);
    }

    if (mShadowModel.InitCylinder() == 0)
        return 0;

    if (NumStars() == PG_RCER_TOTAL_STARS) {
        mdCcAc_c.Init(this, FX32_CONST(208), FX32_CONST(300), DCC_CHAR_PROJECTILE | DCC_PLAYER_INTERACT, 0);
        mScale.x = PG_RCER_MODEL_SCALE;
        mScale.y = FX32_ONE;
        mScale.z = PG_RCER_MODEL_SCALE;
        mWithMeshClsn.Init(this, FX32_CONST(208), FX32_CONST(208), 0, 0);
        SetRanges(FX32_CONST(240), FX32_CONST(240), FX32_CONST(7200), FX32_CONST(7200));
    } else {
        mdCcAc_c.Init(this, FX32_CONST(130), FX32_CONST(300), DCC_CHAR_PROJECTILE | DCC_PLAYER_INTERACT, 0);
        mScale.x = FX32_ONE;
        mScale.y = FX32_ONE;
        mScale.z = FX32_ONE;
        mWithMeshClsn.Init(this, FX32_CONST(130), FX32_CONST(130), 0, 0);
    }

    mStarSlot = TrackStar((u8)((param1 >> PG_RCER_STAR_ID_SHIFT) & PG_RCER_STAR_ID_MASK), PG_RCER_STAR_MARKER_TYPE);
    SetState(STATE_WAIT_FOR_MARIO);
    mPath.FromID(param1 & PG_RCER_PARAM_PATH_ID_MASK);
    mPathNodeIndex = 0;
    mPath.GetNode(mPos, mPathNodeIndex);
    AdvancePathNode();
    UpdateModelMatrix();
    return 1;
}

int daPgRcer_c::Behavior()
{
    CallStateBehavior();
    mAnmModel.dExtFrameCtrl_c::Advance();
    mTextureSequence.Advance();
    mdCcAc_c.Clear();
    mdCcAc_c.Update();
    UpdateModelMatrix();
    return 1;
}

int daPgRcer_c::Render()
{
    mTextureSequence.Update(mAnmModel.data);
    mAnmModel.Render(&mScale);
    return 1;
}

void daPgRcer_c::OnPendingDestroy()
{
}

int daPgRcer_c::CleanupResources()
{
    gOV019PenguinModelFile.Release();
    for (int i = 0; i < PG_RCER_NUM_ANIM_FILES; i++)
        sPgRcerAnimFiles[i]->Release();
    for (int i = 0; i < PG_RCER_NUM_MODEL_FILES; i++)
        sPgRcerModelFiles[i]->Release();
    return 1;
}

void daPgRcer_c::SetState(int state) {
    mStateDesc = &sPgRcerStates[state];
    CallStateInit();
}

void daPgRcer_c::CallStateInit() {
    daPgRcerStateMethod *p = &mStateDesc->init;
    (this->**p)();
}

void daPgRcer_c::CallStateBehavior() {
    daPgRcerStateMethod *p = &mStateDesc->behavior;
    (this->**p)();
}

/* State 0: idle. */
int daPgRcer_c::InitStateWaitForMario() {
    mVertAccel = 0;
    mTerminalVelocity = 0;
    mAnmModel.SetAnim((BCA_File *)gOV019PenguinWait1AnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    mAnmModel.speed = FX32_ONE;
    mTextureSequence.SetFile(*(BTP_File *)gOV019PenguinWait1TextureSequenceFile.filePtr, ANIM_LOOP, FX32_ONE,
                             0);
    mAction = STATE_WAIT_FOR_MARIO;
    return 1;
}

int daPgRcer_c::StateWaitForMario() {
    if (DecIfAbove0_Byte(&mTalkWaitTimer))
        return 1;
    daPly_c *pl = ClosestPlayer();
    if (pl == 0)
        return 1;
    int radius = mdCcAc_c.radius;
    if (Vec3_Dist(&mPos, &pl->mPos) < radius + FX32_CONST(120)) {
        if (pl->StartTalk(*this, 1)) {
            mTalkPlayer = pl;
            SetState(STATE_SHOW_INIT_TEXT);
        }
    }
    return 1;
}

/* State 1: invite. */
int daPgRcer_c::InitStateShowInitText() {
    mActionStep = INIT_TEXT_STEP_TURN_TO_PLAYER;
    PlayBank3SoundAt(NCS_SE_SCT_LPN_VOICE, &mCamSpacePos);
    mAction = STATE_SHOW_INIT_TEXT;
    return 1;
}

int daPgRcer_c::StateShowInitText() {
    switch (mActionStep) {
    case INIT_TEXT_STEP_TURN_TO_PLAYER: {
        short ang = Vec3_HorzAngle(&mPos, &mTalkPlayer->mPos);
        if (ApproachLinear(mAngle.y, ang, PG_RCER_TURN_RATE) != 0) {
            Vector3 pos;
            int msg;
            int eq;
            int y;
            int z;
            pos.x = mPos.x;
            y = mPos.y;
            pos.y = y;
            z = mPos.z;
            pos.z = z;
            pos.y = y + FX32_CONST(400);
            eq = (NumStars() == PG_RCER_TOTAL_STARS);
            if (eq != 0)
                msg = PG_RCER_MSG_STATE_SHOW_INIT_TEXT;
            else
                msg = PG_RCER_MSG_STATE_SHOW_INIT_TEXT_2;
            if (mTalkPlayer->ShowMessage(*this, (short)msg, &pos, 1, PG_RCER_SHOW_MESSAGE_LAST) != 0) {
                ++mActionStep;
            }
        }
        break;
    }
    case INIT_TEXT_STEP_WAIT_ANSWER:
        if (mTalkPlayer->GetTalkState() == PLAYER_TALK_HELD) {
            unsigned char choice = gMsgChoiceResult;
            if (choice == 1) {
                Sound_PlayBank2_2D(NCS_SE_SYS_MENU_DECIDE);
                SetState(STATE_PREPARE_FOR_RACE);
            } else if (choice == PG_RCER_CHOICE_NO) {
                Sound_PlayBank2_2D(NCS_SE_SYS_TITLE_RETBUTTON);
                mTalkWaitTimer = PG_RCER_STATE_SHOW_INIT_TEXT_TALK_WAIT_TIMER_FRAMES;
                mTalkPlayer->HasFinishedTalking();
                SetState(STATE_WAIT_FOR_MARIO);
            }
        }
        break;
    }
    return 1;
}

/* State 2: jump into the countdown. */
int daPgRcer_c::InitStatePrepareForRace() {
    mAnmModel.SetAnim((BCA_File *)gPenguinJumpStAnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
    mVertAccel = -FX32_CONST(2);
    mTerminalVelocity = -FX32_CONST(60);
    mSpeed.y = FX32_CONST(22);
    mActionStep = PREPARE_STEP_RELEASE_TALK;
    Sound::PlaySub(NCS_BGM_GOAL, SOUND_VOLUME_DUCKED, SOUND_VOLUME_MAX, FX32_CONST(21.4), 0);
    PlayBank3SoundAt(NCS_SE_SCT_SPN_JUMP, &mCamSpacePos);
    mAction = STATE_PREPARE_FOR_RACE;
    return 1;
}

int daPgRcer_c::StatePrepareForRace() {
    switch (mActionStep) {
    case PREPARE_STEP_RELEASE_TALK:
        if (mTalkPlayer->ReleaseFromTalk(PG_RCER_RELEASE_DELAY_FRAMES) != 0) {
            ++mActionStep;
        }
        break;
    case PREPARE_STEP_TURN_TO_START:
        UpdateAngle(mPrevAngle.y, mTargetAngY, PG_RCER_PATH_TURN_DIVISOR, DEG(11.25));
        mAngle.y = mPrevAngle.y;
        UpdatePos(&mdCcAc_c);
        UpdateFloorAndWalls(&mWithMeshClsn);
        if (mWithMeshClsn.JustHitGround() != 0) {
            mAnmModel.SetAnim((BCA_File *)gPenguinJumpEdAnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE,
                              0);
            ++mActionStep;
        }
        break;
    case PREPARE_STEP_WAIT_ANIM:
        if (mAnmModel.dExtFrameCtrl_c::Finished() != 0) {
            mAnmModel.SetAnim((BCA_File *)gOV019PenguinWait1AnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
        }
        if (mTalkPlayer->GetTalkState() == PLAYER_TALK_NONE) {
            Sound::PlaySub(NCS_BGM_GOAL, SOUND_VOLUME_MAX, 0, FX32_CONST(21.4), 0);
            PlayBank3SoundAt(NCS_SE_SCT_READY_GO_SHOT, &mCamSpacePos);
            SetState(STATE_RACE);
        }
        break;
    }
    return 1;
}

/* State 3: the race. */
int daPgRcer_c::InitStateRace() {
    mVertAccel = -FX32_CONST(2);
    mTerminalVelocity = -FX32_CONST(60);
    mAnmModel.SetAnim((BCA_File *)gPenguinDiveAnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
    mTextureSequence.SetFile(*(BTP_File *)gPenguinSliderTextureSequenceFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    mHorzSpeed = FX32_CONST(48);
    mActionStep = RACE_STEP_START_SLIDE;
    mPlayerFinished = 0;
    mAction = STATE_RACE;
    return 1;
}

int daPgRcer_c::StateRace() {
    switch (mActionStep) {
    case RACE_STEP_START_SLIDE:
        if (FollowPath()) {
            AdvancePathNode();
        }
        if (mAnmModel.dExtFrameCtrl_c::Finished()) {
            mAnmModel.SetAnim((BCA_File *)gPenguinSliderAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
            mAnmModel.speed = FX32_ONE;
            mActionStep++;
        }
        UpdatePos(&mdCcAc_c);
        UpdateFloorAndWalls(&mWithMeshClsn);
        if (mPlayerCheated == 0 && mPlayerFinished == 0) {
            {
                Vector3 v;
                v.x = mPos.x;
                v.y = mPos.y;
                v.z = mPos.z;
                if (IsNearPathNode(&v, mPenguinCheckpoints)) {
                    mPenguinCheckpoints++;
                }
            }
            {
                daPly_c *o = mTalkPlayer;
                const Vector3 *p = &o->mPos;
                Vector3 v;
                v.x = p->x;
                v.y = p->y;
                v.z = p->z;
                if (IsNearPathNode(&v, mPlayerCheckpoints)) {
                    mPlayerCheckpoints++;
                }
            }
        }
        break;

    case RACE_STEP_SLIDE:
        if (FollowPath()) {
            if (mPathNodeIndex >= (int)mPath.NumNodes() - PG_RCER_NODES_BEFORE_END) {
                mAnmModel.SetAnim((BCA_File *)gPenguinStandUpAnimationFile.filePtr, ANIM_PLAY_ONCE,
                                  FX32_ONE, 0);
                mActionStep++;
            } else {
                AdvancePathNode();
            }
        }
        UpdatePos(&mdCcAc_c);
        UpdateFloorAndWalls(&mWithMeshClsn);
        if (mPlayerCheated == 0 && mPlayerFinished == 0 &&
            mPathNodeIndex < (int)mPath.NumNodes() - PG_RCER_NODES_BEFORE_END) {
            {
                Vector3 v;
                v.x = mPos.x;
                v.y = mPos.y;
                v.z = mPos.z;
                if (IsNearPathNode(&v, mPenguinCheckpoints)) {
                    mPenguinCheckpoints++;
                }
            }
            {
                daPly_c *o = mTalkPlayer;
                const Vector3 *p = &o->mPos;
                Vector3 v;
                v.x = p->x;
                v.y = p->y;
                v.z = p->z;
                if (IsNearPathNode(&v, mPlayerCheckpoints)) {
                    mPlayerCheckpoints++;
                }
            }
        }
        if (mPlayerCheckpoints > 1) {
            int val = GetTargetSpeed(mPlayerCheckpoints - mPenguinCheckpoints);
            if (mPlayerCheated != 0 || mPlayerFinished != 0) {
                val = FX32_CONST(101);
            }
            ApproachLinear(mHorzSpeed, val, FX32_CONST(0.5));
        }
        if (mPenguinFinished == 0 && Vec3_Dist(&sRaceGoalPos, &mPos) < FX32_CONST(400)) {
            if (mPlayerFinished != 0) {
                mPenguinWon = 0;
            } else {
                mPenguinWon = 1;
            }
            mPenguinFinished = 1;
        }
        mSlideSound = Sound::PlayLong(mSlideSound, NCS_SEQARC_SCENE, NCS_SE_SCL_LPN_SLIDE, mCamSpacePos, 0);
        mDustParticle = Particle::System::New(mDustParticle, kPtclSlideDust, mPos.x,
                                              mPos.y + FX32_CONST(50), mPos.z, 0, 0);
        break;

    case RACE_STEP_STAND_UP:
        if (mAnmModel.dExtFrameCtrl_c::Finished()) {
            SetState(STATE_FINISH_RACE);
        }
        break;
    }

    CheckFallCheat();
    if (Vec3_Dist(&sRaceTalkPos, &mTalkPlayer->mPos) < FX32_CONST(640)) {
        mPlayerCheated = 1;
    }
    if (Vec3_Dist(&sRaceGoalPos, &mTalkPlayer->mPos) < FX32_CONST(400)) {
        mPlayerFinished = 1;
    }
    return 1;
}

/* State 4: walk up to the player. */
int daPgRcer_c::InitStateFinishRace() {
    mAnmModel.SetAnim((BCA_File *)gOV019PenguinWalkAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    mAnmModel.speed = FX32_ONE;
    mTextureSequence.SetFile(*(BTP_File *)gOV019PenguinWait1TextureSequenceFile.filePtr, ANIM_LOOP, FX32_ONE,
                             0);
    mActionStep = FINISH_STEP_WALK_TO_END;
    mHorzSpeed = FX32_CONST(5);
    mAction = STATE_FINISH_RACE;
    return 1;
}

int daPgRcer_c::StateFinishRace() {
    Vector3 node;
    switch (mActionStep) {
    case FINISH_STEP_WALK_TO_END: {
        int n = mPath.NumNodes();
        mPath.GetNode(node, n - 1);
        mPathDist = Vec3_Dist(&mPos, &node);
        mTargetAngY = Vec3_HorzAngle(&mPos, &node);
        ApproachLinear(mAngle.y, mTargetAngY, DEG(2.8125));
        mPrevAngle.y = mAngle.y;
        if (mPathDist < mHorzSpeed) {
            mHorzSpeed = mPathDist;
            ++mActionStep;
        }
        UpdatePos(&mdCcAc_c);
        UpdateFloorAndWalls(&mWithMeshClsn);
        {
            unsigned int frame = ((unsigned int)mAnmModel.currFrame << 4) >> 0x10;
            if (frame == PG_RCER_FOOT_FRAME_A || frame == PG_RCER_FOOT_FRAME_B) {
                PlayBank3SoundAt(NCS_SE_SCT_LPN_WALK, &mCamSpacePos);
            }
        }
        break;
    }
    case FINISH_STEP_TURN_TO_PLAYER: {
        short ang = Vec3_HorzAngle(&mPos, &mTalkPlayer->mPos);
        if (ApproachLinear(mAngle.y, ang, PG_RCER_TURN_RATE) != 0) {
            SetState(STATE_SHOW_FINAL_TEXT);
        }
        break;
    }
    }
    {
        unsigned int frame = ((unsigned int)mAnmModel.currFrame << 4) >> 0x10;
        if (frame == PG_RCER_FOOT_FRAME_A || frame == PG_RCER_FOOT_FRAME_B) {
            PlayBank3SoundAt(NCS_SE_SCT_SPN_WALK, &mCamSpacePos);
        }
    }
    return 1;
}

/* State 5: result, and the star if the penguin did not win. */
int daPgRcer_c::InitStateShowFinalText() {
    mAnmModel.SetAnim((BCA_File *)gOV019PenguinWait1AnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    mAnmModel.speed = FX32_ONE;
    mActionStep = FINAL_TEXT_STEP_WAIT_PLAYER_NEAR;
    mAction = STATE_SHOW_FINAL_TEXT;
    return 1;
}

int daPgRcer_c::StateShowFinalText() {
    switch (mActionStep) {
    case FINAL_TEXT_STEP_WAIT_PLAYER_NEAR: {
        int radius = mdCcAc_c.radius;
        int d = Vec3_Dist(&mPos, &mTalkPlayer->mPos);
        if (d < radius + FX32_CONST(120)) {
            if (mTalkPlayer->StartTalk(*this, 1) != 0) {
                ++mActionStep;
            }
        }
        break;
    }
    case FINAL_TEXT_STEP_TURN_TO_PLAYER: {
        short ang = Vec3_HorzAngle(&mPos, &mTalkPlayer->mPos);
        if (ApproachLinear(mAngle.y, ang, PG_RCER_TURN_RATE) != 0) {
            unsigned int id;
            Vector3 v;
            int z = mPos.z;
            int y = mPos.y + FX32_CONST(400);
            int x = mPos.x;
            v.x = x;
            v.y = y;
            v.z = z;
            if (mPlayerCheated != 0) {
                id = PG_RCER_MSG_CHEATED;
                mTextureSequence.SetFile(*(BTP_File *)gOV019PenguinAngryTextureSequenceFile.filePtr,
                                         ANIM_LOOP, FX32_ONE, 0);
                mPenguinWon = 1;
            } else {
                if (mPenguinWon != 0)
                    id = PG_RCER_MSG_PENGUIN_WON;
                else
                    id = PG_RCER_MSG_PLAYER_WON;
            }
            if (mTalkPlayer->ShowMessage(*this, id, &v, 1, PG_RCER_SHOW_MESSAGE_LAST) != 0) {
                PlayBank3SoundAt(NCS_SE_SCT_LPN_VOICE, &mCamSpacePos);
                ++mActionStep;
            }
        }
        break;
    }
    case FINAL_TEXT_STEP_WAIT_ANSWER:
        if (mTalkPlayer->GetTalkState() == PLAYER_TALK_HELD) {
            if (mPenguinWon == 0) {
                UntrackAndSpawnStar(mStarSlot, (unsigned char)((param1 >> PG_RCER_STAR_ID_SHIFT) & PG_RCER_STAR_ID_MASK), mPos, PG_RCER_STAR_SPAWN_MODE);
            }
            mTalkPlayer->HasFinishedTalking();
            mTextureSequence.SetFile(*(BTP_File *)gOV019PenguinWait1TextureSequenceFile.filePtr, ANIM_LOOP,
                                     FX32_ONE, 0);
            ++mActionStep;
        }
        break;
    }
    return 1;
}

void daPgRcer_c::UpdateModelMatrix() {
    Matrix4x3_FromRotationY(&mAnmModel.mat4x3, mAngle.y);
    mAnmModel.mat4x3.t.x = mPos.x >> 3;
    mAnmModel.mat4x3.t.y = mPos.y >> 3;
    mAnmModel.mat4x3.t.z = mPos.z >> 3;
    DropShadowRadHeight(mShadowModel, mAnmModel.mat4x3, FX32_CONST(320), FX32_CONST(80), PG_RCER_SHADOW_ALPHA);
}

void daPgRcer_c::UpdateFloorAndWalls(dBgCh_Actr *clsn) {
    Vector3 floorNormal;
    Vector3 wallNormal;
    clsn->UpdateDiscreteNoLava2Veneer();
    if (clsn->IsOnGround()) {
        clsn->GetFloorResult()->surface.CopyNormalTo(floorNormal);
        if (floorNormal.y != 0) {
            int x = FX_MUL(floorNormal.x, mSpeed.x);
            int y = FX_MUL(floorNormal.z, mSpeed.z);
            mSpeed.y = -(FX_Div(x + y, floorNormal.y) + FX32_CONST(8));
            if (mSpeed.y > 0)
                mSpeed.y = 0;
        }
    }
    if (clsn->IsOnWall()) {
        clsn->GetWallResult()->surface.CopyNormalTo(wallNormal);
    }
}

void daPgRcer_c::AdvancePathNode() {
    Vector3 node;
    mPathNodeIndex = mPathNodeIndex + 1;
    mPath.GetNode(node, mPathNodeIndex);
    mPathDist = Vec3_Dist(&mPos, &node);
    mTargetAngY = Vec3_HorzAngle(&mPos, &node);
}

int daPgRcer_c::FollowPath() {
    UpdateAngle(mPrevAngle.y, mTargetAngY, PG_RCER_PATH_TURN_DIVISOR, DEG(8.4375));
    int n = mPathNodeIndex;
    if (n >= (int)mPath.NumNodes() - PG_RCER_NODES_BEFORE_END) {
        mAngle.y = mPrevAngle.y;
    } else {
        Vector3 node;
        mPath.GetNode(node, n + 1);
        mAngle.y = Vec3_HorzAngle(&mPos, &node);
    }
    mPathDist = mPathDist - mHorzSpeed;
    return mPathDist < 0;
}

void daPgRcer_c::CheckFallCheat() {
    if (mPlayerCheated != 0)
        return;
    daPly_c *t = mTalkPlayer;
    if (t->mIsAirborne != 0) {
        int vertSpeed = t->mSpeed.y;
        int terminalVel = t->mTerminalVelocity;
        if (vertSpeed > terminalVel)
            return;
        {
            int d = vertSpeed;
            if (d < 0)
                d = -d;
            mFallAccum = mFallAccum + d;
            if (mFallAccum > FX32_CONST(2000))
                mPlayerCheated = 1;
        }
        return;
    }
    mFallAccum = 0;
}

int daPgRcer_c::IsNearPathNode(Vector3 *pos, unsigned int nodeIndex) {
    Vector3 node;
    mPath.GetNode(node, nodeIndex);
    fx32 dist = Vec3_HorzDist(&node, pos);
    return dist <= FX32_CONST(800);
}

/* The further ahead the player is, in path nodes, the faster the penguin
 * runs. Clamped to 0x30000..0x65000. */
int daPgRcer_c::GetTargetSpeed(int playerLead) {
    int speed = playerLead * PG_RCER_SPEED_PER_NODE + PG_RCER_BASE_SPEED;

    if (speed > FX32_CONST(101)) {
        speed = FX32_CONST(101);
    }
    if (speed < FX32_CONST(48)) {
        speed = FX32_CONST(48);
    }

    return speed;
}
