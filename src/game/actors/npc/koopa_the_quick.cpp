enum daRNk_c_AssetId {
    ASSET_NOKONOKO_BMD = 0x03ba,
    ASSET_NOKONOKO_JUMP_ED_BCA = 0x03be,
    ASSET_NOKONOKO_JUMP_ST_BCA = 0x03bf,
    ASSET_NOKONOKO_WAIT1_BCA = 0x03c2,
    ASSET_NOKONOKO_WAIT2_BCA = 0x03c3,
    ASSET_NOKONOKO_WALK_BCA = 0x03c4,
    ASSET_NOKONOKO_WALK_ED_BCA = 0x03c5,
    ASSET_NOKONOKO_WALK_ST_BCA = 0x03c6
};

#include "game/actors/npc/koopa_the_quick.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "game/actors/npc/koopa_race_flag.h"
#include "game/actors/object/rolling_iron_ball.h"
#include "game/player/player_actor.h"
#include "base_types.h"
#include "game/game_common.h"
#include "game/stage/course_timer.h"
#include "engine/file/shared_file_ref.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/math/calc.h"
#include "audio/sound_player.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/matrix_stack.h"
#include "audio/sound_ids.h"
#include "game/player/player_dialog_ids.h"

#define R_NK_PARAM_PATH_ID_MASK 0xf
#define R_NK_STAR_MARKER_TYPE 2
#define R_NK_MODEL_SCALE 0x14cc
#define R_NK_JUMP_POINT_MASK 0x3f
#define R_NK_NO_JUMP_POINT 0xff
#define R_NK_STAR_ID_MASK 0xf
#define R_NK_CHOICE_NO 2
#define R_NK_RELEASE_DELAY_FRAMES 90
#define R_NK_SLOPE_GAIN 7
#define R_NK_SPEED_MUL_NORMAL 4
#define R_NK_SPEED_MUL_ALT_LEVEL 6
#define R_NK_SPEED_MUL_CATCH_UP 8
#define R_NK_ACCEL_UNIT FX32_CONST(0.1)
#define R_NK_STAR_SPAWN_MODE 4
#define R_NK_BALL_SPEED_MARGIN FX32_CONST(0.7)
#define R_NK_FOOT_A_FIRST 2
#define R_NK_FOOT_A_LAST 8
#define R_NK_FOOT_B_FIRST 0x13
#define R_NK_FOOT_B_LAST 0x19
#define R_NK_FOOTSTEP_SIDE_OFFSET 30

#define R_NK_STATE_SHOW_INIT_TEXT_STATE_TIMER_FRAMES 60
#define R_NK_STATE_AFTER_RACE_STATE_TIMER_FRAMES 60

#define R_NK_POS_SHIFT 3

#define R_NK_SHADOW_ALPHA 15

#define INIT_TEXT_STEP_TURN 0
#define INIT_TEXT_STEP_START_TALK 1
#define INIT_TEXT_STEP_TALK 2

#define RACE_STEP_RELEASE_PLAYER 0
#define RACE_STEP_WAIT_TALK_END 1
#define RACE_STEP_RUN 2
#define RACE_STEP_JUMP 3

#define AFTER_RACE_STEP_WAIT 0
#define AFTER_RACE_STEP_TURN 1
#define AFTER_RACE_STEP_RESULT_MESSAGE 2
#define AFTER_RACE_STEP_WAIT_RESULT_END 3
#define AFTER_RACE_STEP_IDLE 4
#define AFTER_RACE_STEP_WAIT_TALK_START 5
#define AFTER_RACE_STEP_TURN_TO_PLAYER 6
#define AFTER_RACE_STEP_CHAT_MESSAGE 7
#define AFTER_RACE_STEP_WAIT_CHAT_END 8

namespace cstd {
s16 atan2(s32, s32);
}

enum {
    kRaceFlagActorId = 0xcd,
    kIronBallActorId = 0xdc
};

enum {
    MSG_OFFER_NOT_MARIO = 0x9e,
    MSG_OFFER = 0x91,
    MSG_OFFER_ALT_LEVEL = 0xc4,
    MSG_RESULT_KOOPA_FIRST = 0x14d,
    MSG_RESULT_CANNON = 0x14c,
    MSG_RESULT_PLAYER_FIRST = 0x92,
    MSG_RESULT_ALT_LEVEL = 0xc5,
    MSG_RESULT_NOT_MARIO = 0x9f,
    MSG_CHAT_MARIO = 0xa0,
    MSG_CHAT_NOT_MARIO = 0xa1
};

enum { kAltLevelID = 0x18 };

enum {
    kSfxFootstep = 0xe4,
    kSfxTurnToTalk = 0xec,

    kSfx4D = 0x4d,
    kMusicRace = 0x41
};

enum {
    kStartTalkDist = 0xc8000,
    kChatDist = 0x190000,
    kBallAheadRange = 0x190000,
    kBallBehindRange = 0x12c000,
    kCatchUpDist = 0x7d0000,
    kMsgAnchorHeight = 0xc8000,
    kDustHeight = 0x28000,
    kStarSpawnHeight = 0x64000
};

enum { kTurnStep = 0x800 };

enum {
    kAnimLoop = 0,
    kAnimPlayOnce = 0x40000000
};

typedef void (daRNk_c::*StateFunc)();

#define ANIM_IDLE      (gdaRNkNokonokoWait1AnimationFile.filePtr)
#define ANIM_TALK      (gdaRNkNokonokoWait2AnimationFile.filePtr)
#define ANIM_RUN_START (gRNkNokonokoWalkStAnimationFile.filePtr)
#define ANIM_RUN       (gRNkNokonokoWalkAnimationFile.filePtr)
#define ANIM_JUMP      (gNokonokoJumpStAnimationFile.filePtr)
#define ANIM_LAND      (gNokonokoJumpEdAnimationFile.filePtr)
#define ANIM_BRAKE     (gdaRNkNokonokoWalkEdAnimationFile.filePtr)

#define SET_ANIM(this, bca, flags) \
    (this)->mAnmModel.SetAnim((BCA_File *)(bca), (flags), 0x1000, 0)

enum {
    PATH_DONE = -1,
    PATH_TRAVELLING = 0,
    PATH_NODE_REACHED = 1
};

enum {
    BALL_BEHIND_STOP_AND_JUMP = -1,
    BALL_NONE = 0,
    BALL_AHEAD_JUMP = 1
};

extern StateFunc sRNkStates[6];

extern "C" unsigned int Sound_PlayBank3_2D(unsigned int id);
extern signed char gCurrentSublevel;
extern u8 gShowRaceTimer;
void PlayBank3SoundAtPosition(u32 a, const Vector3 *b);
extern u8 gMsgChoiceResult;
extern Timer gRaceTimer;

extern ModelFile gdaRNkNokonokoModelFile;
extern AnimFile gRNkNokonokoWalkStAnimationFile;
extern AnimFile gRNkNokonokoWalkAnimationFile;
extern AnimFile gdaRNkNokonokoWalkEdAnimationFile;
extern AnimFile gdaRNkNokonokoWait1AnimationFile;
extern AnimFile gdaRNkNokonokoWait2AnimationFile;
extern AnimFile gNokonokoJumpStAnimationFile;
extern AnimFile gNokonokoJumpEdAnimationFile;

int *daRNk_c_classInit(void)
{
    return (int *)new daRNk_c;
}

int daRNk_c::InitResources()
{
    dExtSimpleModel_c::LoadFile(gdaRNkNokonokoModelFile);
    dExtFrameCtrl_c::LoadFile(gRNkNokonokoWalkStAnimationFile);
    dExtFrameCtrl_c::LoadFile(gRNkNokonokoWalkAnimationFile);
    dExtFrameCtrl_c::LoadFile(gdaRNkNokonokoWalkEdAnimationFile);
    dExtFrameCtrl_c::LoadFile(gdaRNkNokonokoWait1AnimationFile);
    dExtFrameCtrl_c::LoadFile(gdaRNkNokonokoWait2AnimationFile);
    dExtFrameCtrl_c::LoadFile(gNokonokoJumpStAnimationFile);
    dExtFrameCtrl_c::LoadFile(gNokonokoJumpEdAnimationFile);
    if (mAnmModel.SetFile((BMD_File *)gdaRNkNokonokoModelFile.filePtr, 1, -1) == 0)
        return 0;
    if (mShadowModel.InitCylinder() == 0)
        return 0;
    SET_ANIM(this, ANIM_IDLE, kAnimLoop);
    mScale.x = R_NK_MODEL_SCALE;
    mScale.y = R_NK_MODEL_SCALE;
    mScale.z = R_NK_MODEL_SCALE;
    mdCcAc_c.Init(this, FX32_CONST(120), FX32_CONST(300), DCC_CHAR_PROJECTILE | DCC_PLAYER_INTERACT, 0);
    mState = STATE_WAIT_FOR_PLAYER;
    mUnusedAngle = 0;
    mHasFinished = 0;
    mSpawnPos.x = mPos.x;
    mSpawnPos.y = mPos.y;
    mSpawnPos.z = mPos.z;
    mVertAccel = -FX32_CONST(2);
    mTerminalVelocity = -FX32_CONST(60);
    mWithMeshClsn.Init(this, FX32_CONST(120), FX32_CONST(120), 0, 0);
    mPathPtr.FromID(param1 & R_NK_PARAM_PATH_ID_MASK);
    mNumPathPts = mPathPtr.NumNodes();
    mCurPathPt = 0;
    mPrevPathPt.x = mPos.x;
    mPrevPathPt.y = mPos.y;
    mPrevPathPt.z = mPos.z;
    mPathPtr.GetNode(mPathTarget, mCurPathPt);
    mHasPlayerUsedCannon = 0;
    mPathPtToJumpAt1 = ((param1 >> 4) + 1) & R_NK_JUMP_POINT_MASK;
    mPathPtToJumpAt2 = ((param1 >> 10) + 1) & R_NK_JUMP_POINT_MASK;
    if (mPathPtToJumpAt1 <= 1)
        mPathPtToJumpAt1 = R_NK_NO_JUMP_POINT;
    if (mPathPtToJumpAt2 <= 1)
        mPathPtToJumpAt2 = R_NK_NO_JUMP_POINT;
    mStarID = mAngle.x & R_NK_STAR_ID_MASK;
    mTrackedStar = TrackStar(mStarID, R_NK_STAR_MARKER_TYPE);
    mFlagID = 0;
    mPlayer = 0;
    mIsRacing = 0;
    mIsTalkingToMario = 0;
    return 1;
}

int daRNk_c::CleanupResources()
{
    gdaRNkNokonokoModelFile.Release();
    gRNkNokonokoWalkStAnimationFile.Release();
    gRNkNokonokoWalkAnimationFile.Release();
    gdaRNkNokonokoWalkEdAnimationFile.Release();
    gdaRNkNokonokoWait1AnimationFile.Release();
    gdaRNkNokonokoWait2AnimationFile.Release();
    gNokonokoJumpStAnimationFile.Release();
    gNokonokoJumpEdAnimationFile.Release();
    if (mIsRacing)
        Sound::StopLoadedMusic_Layer2();
    return 1;
}

int daRNk_c::Behavior()
{
    StateFunc *states = sRNkStates;
    (this->*states[mState])();
    mAnmModel.Advance();
    mAngle.y = mPrevAngle.y;
    UpdatePos(&mdCcAc_c);
    UpdateWMClsn(mWithMeshClsn, 0);
    mdCcAc_c.Clear();
    mdCcAc_c.Update();
    UpdateModelAndShadow();
    return 1;
}

int daRNk_c::Render()
{
    mAnmModel.HideMaterial(0, 1);
    mAnmModel.Render(&mScale);
    return 1;
}

void daRNk_c::UpdateModelAndShadow() {
    struct Vector3 v;
    Vec3_Asr(&v, &this->mPos, R_NK_POS_SHIFT);
    Matrix4x3_FromTranslation(&gScratchMtx, v.x, v.y, v.z);
    Matrix4x3_ApplyInPlaceToRotationY(&gScratchMtx, this->mAngle.y);
    this->mAnmModel.mat4x3 = gScratchMtx;
    DropShadowRadHeight(this->mShadowModel, this->mAnmModel.mat4x3, FX32_CONST(160), FX32_CONST(160), R_NK_SHADOW_ALPHA);
}

void daRNk_c::StateWaitBeforeRace() {
    unsigned short val;
    struct Vector3 v;
    daRFlag_c *flag;
    struct Vector3 *sp;

    val = this->mStateTimer;
    if (val != 0) {
        this->mStateTimer = val - 1;
        return;
    }

    this->mPlayer = this->ClosestPlayer();
    if (this->mPlayer == 0)
        return;

    sp = &this->mPlayer->mPos;
    v.x = sp->x;
    v.y = sp->y;
    v.z = sp->z;

    if (Vec3_Dist(&this->mPos, &v) >= kStartTalkDist)
        return;

    if (this->mPlayer->StartTalk(*this, true) == 0)
        return;

    flag = (daRFlag_c *)dActor_c::FindWithActorID(kRaceFlagActorId, 0);
    if (flag == 0)
        return;

    this->mFlagID = flag->uniqueID;
    flag->mHasTouchedFlag = 0;
    this->mState = daRNk_c::STATE_OFFER_RACE;
    this->mTargetAngleY = Vec3_HorzAngle(&this->mPos, &v);
    this->mStep = 0;
}

void daRNk_c::StateShowInitText() {
    switch (this->mStep) {
    case INIT_TEXT_STEP_TURN:
        if (ApproachLinear(this->mPrevAngle.y, this->mTargetAngleY, kTurnStep) != 0) {
            SET_ANIM(this, ANIM_TALK, kAnimLoop);
            this->mStep += 1;
            PlayBank3SoundAt(kSfxTurnToTalk, &this->mCamSpacePos);
            if (this->mPlayer->param1 == PLAYER_CHAR_MARIO) {
                Sound_PlayBank2_2D(NCS_SE_SYS_SMALL_HAPPY);
                this->mIsTalkingToMario = 1;
            }
        }
        this->mAngle.y = this->mPrevAngle.y;
        return;
    case INIT_TEXT_STEP_START_TALK:
        if (this->mPlayer->GetTalkState() != PLAYER_TALK_STARTING)
            return;
        {
            unsigned int msg;
            Vector3 v;
            if (this->mIsTalkingToMario == 0) {
                msg = MSG_OFFER_NOT_MARIO;
            } else if (gCurrentSublevel == kAltLevelID) {
                msg = MSG_OFFER_ALT_LEVEL;
            } else {
                msg = MSG_OFFER;
            }

            {
                int z = this->mPos.z;
                int y = this->mPos.y + kMsgAnchorHeight;
                int x = this->mPos.x;
                v.x = x;
                v.y = y;
                v.z = z;
            }
            if (this->mPlayer->ShowMessage(*this, msg, &v, 1, 0) != 0)
                this->mStep += 1;
        }
        return;
    case INIT_TEXT_STEP_TALK:
        if (this->mPlayer->GetTalkState() != PLAYER_TALK_HELD)
            return;
        if (this->mIsTalkingToMario != 0) {
            if (gMsgChoiceResult == 1) {
                this->mState = daRNk_c::STATE_RACE;
                this->mStateTimer = 50;
                SET_ANIM(this, ANIM_IDLE, kAnimLoop);
                this->mUnusedAngle = 0;
                this->mIsTalkingToMario = 0;
            } else if (gMsgChoiceResult == R_NK_CHOICE_NO) {
                this->mState = daRNk_c::STATE_WAIT_FOR_PLAYER;
                this->mStateTimer = 60;
                this->mPlayer->HasFinishedTalking();
                SET_ANIM(this, ANIM_IDLE, kAnimLoop);
                this->mIsTalkingToMario = 0;
            }
        } else {
            this->mState = daRNk_c::STATE_WAIT_FOR_PLAYER;
            this->mStateTimer = R_NK_STATE_SHOW_INIT_TEXT_STATE_TIMER_FRAMES;
            this->mPlayer->HasFinishedTalking();
            SET_ANIM(this, ANIM_IDLE, kAnimLoop);
        }
        this->mStep = INIT_TEXT_STEP_TURN;
        this->mHorzSpeed = 0;
        gRaceTimer.ResetTimer();
        return;
    default:
        return;
    }
}

void daRNk_c::StateRace() {
    int progress;
    int speedMul;
    int status;
    int speedScale;

    switch (this->mStep) {
    case RACE_STEP_RELEASE_PLAYER:
        if (this->mPlayer->ReleaseFromTalk(R_NK_RELEASE_DELAY_FRAMES) != 0)
            this->mStep++;
        return;
    case RACE_STEP_WAIT_TALK_END:
        Sound::PlaySub(NCS_BGM_GOAL, SOUND_VOLUME_DUCKED, SOUND_VOLUME_MAX, FX32_CONST(107), 0);
        if (this->mPlayer->GetTalkState() != PLAYER_TALK_NONE)
            return;
        Sound::PlaySub(NCS_BGM_GOAL, SOUND_VOLUME_MAX, 0, FX32_CONST(127), 0);
        PlayBank3SoundAtPosition(kSfx4D, &this->mCamSpacePos);
        Sound::LoadAndSetMusic_Layer2(kMusicRace);
        this->mIsRacing = 1;
        this->mStep++;
        SET_ANIM(this, ANIM_RUN_START, kAnimPlayOnce);
        gShowRaceTimer = 1;
        gRaceTimer.StartTimer();
        PlayBank3SoundAt(kSfx4D, &this->mCamSpacePos);
        return;
    case RACE_STEP_RUN:
        progress = FollowPath();
        if (this->mAnmModel.file == (BCA_File *)ANIM_RUN)
            PlayFootsteps();
        if (progress == PATH_DONE) {
            daRFlag_c *flag;
            if (this->mFlagID == 0)
                return;
            flag = (daRFlag_c *)dActor_c::FindWithID(this->mFlagID);
            if (flag == 0)
                return;
            this->mState = daRNk_c::STATE_PULL_UP;
            this->mStep = RACE_STEP_RELEASE_PLAYER;
            gRaceTimer.StopTimer();
            this->mPlayerWon = flag->mHasTouchedFlag != 0;
            flag->mHasTouchedFlag = 1;
            return;
        }
        status = DetectBowlingBall();

        if (this->GetSubtraction(this->mPrevAngle.y,
                                 cstd::atan2(this->mFloorNormal.x, this->mFloorNormal.z)) >= FX32_CONST(6))
            speedScale = this->mFloorNormal.y * R_NK_SLOPE_GAIN - FX32_CONST(6);
        else
            speedScale = FX32_CONST(1.0);
        if (this->mHasPlayerUsedCannon == 0)
            this->mHasPlayerUsedCannon = this->mPlayer->IsBeingShotOutOfCannon();

        speedMul = R_NK_SPEED_MUL_NORMAL;
        if (this->mFlagID != 0) {
            daRFlag_c *flag = (daRFlag_c *)dActor_c::FindWithID(this->mFlagID);
            if (flag != 0) {
                if (flag->mHasTouchedFlag != 0 &&
                    Vec3_Dist(&this->mPos, &this->mPlayer->mPos) > kCatchUpDist)
                    speedMul = R_NK_SPEED_MUL_CATCH_UP;
                else if (gCurrentSublevel == kAltLevelID)
                    speedMul = R_NK_SPEED_MUL_ALT_LEVEL;
            }
        }
        {
            int acc = speedMul * FX32_CONST(6);
            ApproachLinear(this->mHorzSpeed, FX_MUL(acc, speedScale), speedMul * R_NK_ACCEL_UNIT);
        }
        ApproachLinear(this->mPrevAngle.y, this->mTargetAngleY, kTurnStep);
        if (this->mAnmModel.file == (BCA_File *)ANIM_RUN) {
            this->mAnmModel.speed = this->mHorzSpeed >> 3;
        } else {
            this->mAnmModel.speed = FX32_ONE;
            if (this->mAnmModel.Finished() != 0 &&
                (this->mAnmModel.file == (BCA_File *)ANIM_RUN_START ||
                 this->mAnmModel.file == (BCA_File *)ANIM_LAND))
                SET_ANIM(this, ANIM_RUN, kAnimLoop);
        }
        if (progress == PATH_NODE_REACHED && (this->mCurPathPt == this->mPathPtToJumpAt1 || this->mCurPathPt == this->mPathPtToJumpAt2)) {
            BeginJump();
            return;
        }
        if (status != 0) {
            if (status < 0)
                this->mHorzSpeed = 0;
            if (status == 0)
                return;
            BeginJump();
            return;
        }
        if (this->mWithMeshClsn.IsOnGround() != 0)
            return;

        SET_ANIM(this, ANIM_JUMP, kAnimPlayOnce);
        this->mSpeed.y = FX32_CONST(10);
        this->mHorzSpeed = FX_MUL(this->mHorzSpeed, FX32_CONST(0.8125));
        this->mStep = RACE_STEP_JUMP;
        return;
    case RACE_STEP_JUMP:
        if (FollowPath() == PATH_DONE) {
            daRFlag_c *flag;
            this->mState = daRNk_c::STATE_PULL_UP;
            this->mStep = RACE_STEP_RELEASE_PLAYER;
            gRaceTimer.StopTimer();
            flag = (daRFlag_c *)dActor_c::FindWithID(this->mFlagID);
            this->mPlayerWon = flag->mHasTouchedFlag != 0;
            flag->mHasTouchedFlag = 1;
            SET_ANIM(this, ANIM_LAND, kAnimPlayOnce);
            return;
        }
        ApproachLinear(this->mPrevAngle.y, this->mTargetAngleY, kTurnStep);
        if (this->mWithMeshClsn.IsOnGround() == 0)
            return;
        this->mStep = RACE_STEP_RUN;
        this->mVertAccel = -FX32_CONST(2);
        SET_ANIM(this, ANIM_LAND, kAnimPlayOnce);
        this->mAnmModel.currFrame = 0;
        {
            Vector3 dustPos = this->mPos;
            dustPos.y += kDustHeight;
            Particle::System::NewSimple(kPtclLandingDust, dustPos.x, dustPos.y, dustPos.z);
        }
        return;
    default:
        return;
    }
}

void daRNk_c::StateDecelerate() {
    ApproachLinear(this->mHorzSpeed, FX32_CONST(3), FX32_ONE);
    if (this->mAnmModel.WillHitFrame((unsigned short)(this->mAnmModel.GetFrameCount() - 1)) == 0)
        return;
    this->mState = daRNk_c::STATE_STOP;
    this->mHorzSpeed = FX32_CONST(3);
    this->mStep = 0;
    SET_ANIM(this, ANIM_BRAKE, kAnimPlayOnce);
}

void daRNk_c::StateStop() {
    ApproachLinear(this->mHorzSpeed, 0, FX32_CONST(4));
    if (!this->mAnmModel.Finished())
        return;
    SET_ANIM(this, ANIM_IDLE, kAnimLoop);
    this->mState = daRNk_c::STATE_POST_RACE_TALK;
    this->mStep = 0;
    this->mStateTimer = 0;
}

void daRNk_c::StateAfterRace() {
    Vector3 playerPos;
    Vector3 msgPos;
    Vector3 starPos;
    unsigned int msg;
    unsigned short t;
    unsigned short *tp;
    int x;
    int y;
    int z;

    tp = &this->mStateTimer;
    t = *tp;
    if (t != 0) {
        t--;
        *tp = t;
    }

    switch (this->mStep) {
    case AFTER_RACE_STEP_WAIT:
        if (this->mStateTimer != 0)
            return;
        {
            Vector3 *pp = &this->mPlayer->mPos;
            playerPos.x = pp->x;
            playerPos.y = pp->y;
            playerPos.z = pp->z;
        }
        if (Vec3_Dist(&this->mPos, &playerPos) >= kChatDist)
            return;
        if (this->mPlayer->StartTalk(*this, 1) == 0)
            return;
        this->mTargetAngleY = Vec3_HorzAngle(&this->mPos, &playerPos);
        this->mStep++;
        SET_ANIM(this, ANIM_TALK, kAnimLoop);
        if (this->mHasFinished == 0) {
            Sound::StopLoadedMusic_Layer2();
            Sound_PlayBank3_2D(kSfx4D);
            this->mIsRacing = 0;
            this->mHasFinished = 1;
        }
        this->mRestartTalk = 0;
        return;
    case AFTER_RACE_STEP_TURN:
        if (ApproachLinear(this->mPrevAngle.y, this->mTargetAngleY, kTurnStep) != 0)
            this->mStep++;
        this->mAngle.y = this->mPrevAngle.y;
        return;
    case AFTER_RACE_STEP_RESULT_MESSAGE:
        if (this->mPlayer->param1 == PLAYER_CHAR_MARIO) {
            if (this->mPlayerWon == 0) {
                msg = MSG_RESULT_KOOPA_FIRST;
            } else if (this->mHasPlayerUsedCannon != 0) {
                this->mPlayerWon = 0;
                msg = MSG_RESULT_CANNON;
            } else if (gCurrentSublevel == kAltLevelID) {
                msg = MSG_RESULT_ALT_LEVEL;
            } else {
                msg = MSG_RESULT_PLAYER_FIRST;
            }
        } else {
            this->mPlayerWon = 0;
            this->mRestartTalk = 1;
            msg = MSG_RESULT_NOT_MARIO;
        }
        x = this->mPlayer->GetTalkState();
        if (x != 0)
            return;
        x = this->mPos.x;
        z = this->mPos.z;
        y = this->mPos.y + kMsgAnchorHeight;
        msgPos.x = x;
        msgPos.y = y;
        msgPos.z = z;
        if (this->mPlayer->ShowMessage(*this, msg, &msgPos, 0, 0) != 0)
            this->mStep++;
        return;
    case AFTER_RACE_STEP_WAIT_RESULT_END:
        if (this->mPlayer->GetTalkState() != PLAYER_TALK_NONE)
            return;
        this->mStep++;
        SET_ANIM(this, ANIM_IDLE, kAnimLoop);
        this->mStateTimer = R_NK_STATE_AFTER_RACE_STATE_TIMER_FRAMES;
        if (this->mPlayerWon != 0) {
            starPos.x = this->mPos.x;
            starPos.y = this->mPos.y;
            starPos.z = this->mPos.z;
            starPos.y += kStarSpawnHeight;
            this->UntrackAndSpawnStar(this->mTrackedStar, this->mStarID, starPos, R_NK_STAR_SPAWN_MODE);
            return;
        }
        if (this->mRestartTalk == 1) {
            this->mRestartTalk = 0;
            this->mStep = AFTER_RACE_STEP_WAIT;
        }
        return;
    case AFTER_RACE_STEP_IDLE: {
        Vector3 *pp = &this->mPlayer->mPos;
        playerPos.x = pp->x;
        playerPos.y = pp->y;
        playerPos.z = pp->z;
    }
        if (Vec3_Dist(&this->mPos, &playerPos) >= kChatDist)
            return;
        if (this->mPlayer->StartTalk(*this, 0) != 0)
            this->mStep++;
        return;
    case AFTER_RACE_STEP_WAIT_TALK_START:
        if (this->mPlayer->GetTalkState() != PLAYER_TALK_STARTING)
            return;
        this->mTargetAngleY = Vec3_HorzAngle(&this->mPos, &this->mPlayer->mPos);
        SET_ANIM(this, ANIM_TALK, kAnimLoop);
        this->mStep++;
        return;
    case AFTER_RACE_STEP_TURN_TO_PLAYER:
        if (ApproachLinear(this->mPrevAngle.y, this->mTargetAngleY, kTurnStep) != 0)
            this->mStep++;
        this->mAngle.y = this->mPrevAngle.y;
        return;
    case AFTER_RACE_STEP_CHAT_MESSAGE: {
        daPly_c *p = this->mPlayer;
        if (p->param1 == PLAYER_CHAR_MARIO)
            msg = MSG_CHAT_MARIO;
        else
            msg = MSG_CHAT_NOT_MARIO;
        x = p->GetTalkState();
        if (x != 0)
            return;
    }
        x = this->mPos.x;
        z = this->mPos.z;
        y = this->mPos.y + kMsgAnchorHeight;
        msgPos.x = x;
        msgPos.y = y;
        msgPos.z = z;
        if (this->mPlayer->ShowMessage(*this, msg, &msgPos, 0, 0) != 0)
            this->mStep++;
        return;
    case AFTER_RACE_STEP_WAIT_CHAT_END:
        if (this->mPlayer->GetTalkState() != PLAYER_TALK_NONE)
            return;
        this->mStep = AFTER_RACE_STEP_IDLE;
        SET_ANIM(this, ANIM_IDLE, kAnimLoop);
        return;
    }
}

int daRNk_c::FollowPath() {
    daRNk_c *p = this;
    int dxc;
    int dzc;
    int dx;
    int dz;
    int targetX;
    int posX;
    int prevX;
    int targetZ;
    int posZ;
    int prevZ;

    targetX = p->mPathTarget.x;
    posX = p->mPos.x;
    prevX = p->mPrevPathPt.x;
    dx = targetX - posX;
    dxc = targetX - prevX;
    targetZ = p->mPathTarget.z;
    posZ = p->mPos.z;
    prevZ = p->mPrevPathPt.z;
    dz = targetZ - posZ;
    dzc = targetZ - prevZ;
    p->mTargetAngleY = cstd::atan2(dx, dz);
    int dot = (dxc >> 0xc) * (dx >> 0xc) + (dzc >> 0xc) * (dz >> 0xc);
    if (dot <= 0 || Vec3_Dist(&p->mPos, &p->mPathTarget) < (p->mHorzSpeed >> 1)) {
        int v = p->mPathTarget.x;
        p->mPrevPathPt.x = v;
        p->mPrevPathPt.y = p->mPathTarget.y;
        p->mPrevPathPt.z = p->mPathTarget.z;
        p->mCurPathPt++;
        if (p->mCurPathPt >= p->mNumPathPts) {
            p->mCurPathPt = 0;
        }
        int idx = p->mCurPathPt;
        if (idx == 0) return PATH_DONE;
        p->mPathPtr.GetNode(p->mPathTarget, idx);
        return PATH_NODE_REACHED;
    }
    return PATH_TRAVELLING;
}

int daRNk_c::DetectBowlingBall() {
    daIbl_c *other;
    s16 angle;
    s32 dist;
    s16 selfAngle;
    s16 otherAngle;
    u16 idx;
    s16 tableVal;
    s32 otherK;
    s32 fixed1;
    s32 r;

    other = (daIbl_c *)this->ClosestWithActorID(kIronBallActorId);
    if (other != 0 && other->mVariant == daIbl_KIND_PATH_SLOPE) {
        angle = Vec3_HorzAngle(&this->mPos, &other->mPos);
        dist = Vec3_Dist(&this->mPos, &other->mPos);
        selfAngle = this->mPrevAngle.y;
        otherAngle = other->mPrevAngle.y;
        idx = (s16)(otherAngle - selfAngle);
        tableVal = FX_CosIdx(idx >> 4);
        otherK = other->mHorzSpeed;
        fixed1 = FX_MUL(otherK, tableVal);

        r = this->GetSubtraction(selfAngle, angle);
        if (r < DEG(90)) {
            if (dist < kBallAheadRange) {
                if (fixed1 < FX_MUL(this->mHorzSpeed, R_NK_BALL_SPEED_MARGIN))
                    return BALL_AHEAD_JUMP;
                this->mHorzSpeed -= FX32_CONST(2);
            }
        } else if (dist < kBallBehindRange && fixed1 > this->mHorzSpeed) {
            return BALL_BEHIND_STOP_AND_JUMP;
        }
    }
    return BALL_NONE;
}

void daRNk_c::BeginJump() {
    SET_ANIM(this, ANIM_JUMP, kAnimPlayOnce);
    this->mSpeed.y = FX32_CONST(45);
    this->mVertAccel = -FX32_CONST(4);
    this->mStep = RACE_STEP_JUMP;
}

void daRNk_c::PlayFootsteps() {
    unsigned int kind = ((unsigned int)(this->mAnmModel.currFrame << 4)) >> 16;

    if ((kind >= R_NK_FOOT_A_FIRST && kind <= R_NK_FOOT_A_LAST) || (kind >= R_NK_FOOT_B_FIRST && kind <= R_NK_FOOT_B_LAST)) {
        if (this->mFootstepDone != 0)
            return;
        PlayBank3SoundAt(kSfxFootstep, &this->mCamSpacePos);
        this->mFootstepDone = 1;
        s16 ang = this->mAngle.y + 0x4000;
        Vector3 pos = this->mPos;
        pos.y += FX32_CONST(30);
        if (kind <= R_NK_FOOT_A_LAST) {
            pos.x -= FX_SinIdx((u16)ang >> 4) * R_NK_FOOTSTEP_SIDE_OFFSET;
            pos.z -= FX_CosIdx((u16)ang >> 4) * R_NK_FOOTSTEP_SIDE_OFFSET;
        } else {
            pos.x += FX_SinIdx((u16)ang >> 4) * R_NK_FOOTSTEP_SIDE_OFFSET;
            pos.z += FX_CosIdx((u16)ang >> 4) * R_NK_FOOTSTEP_SIDE_OFFSET;
        }
        Particle::System::NewSimple(kPtclFootstepDust, pos.x, pos.y, pos.z);
    } else {
        this->mFootstepDone = 0;
    }
}

StateFunc sRNkStates[6] = {
    &daRNk_c::StateWaitBeforeRace, &daRNk_c::StateShowInitText, &daRNk_c::StateRace,
    &daRNk_c::StateDecelerate,     &daRNk_c::StateStop,         &daRNk_c::StateAfterRace,
};
ModelFile gdaRNkNokonokoModelFile(ASSET_NOKONOKO_BMD);
AnimFile gRNkNokonokoWalkStAnimationFile(ASSET_NOKONOKO_WALK_ST_BCA);
AnimFile gRNkNokonokoWalkAnimationFile(ASSET_NOKONOKO_WALK_BCA);
AnimFile gdaRNkNokonokoWalkEdAnimationFile(ASSET_NOKONOKO_WALK_ED_BCA);
AnimFile gdaRNkNokonokoWait1AnimationFile(ASSET_NOKONOKO_WAIT1_BCA);
AnimFile gdaRNkNokonokoWait2AnimationFile(ASSET_NOKONOKO_WAIT2_BCA);
AnimFile gNokonokoJumpStAnimationFile(ASSET_NOKONOKO_JUMP_ST_BCA);
AnimFile gNokonokoJumpEdAnimationFile(ASSET_NOKONOKO_JUMP_ED_BCA);
