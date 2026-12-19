//cpp
/* daC_Jugem_c -- Lakitu in the level (C_JUGEM). He turns to face Mario,
 * takes his control, and talks through message 0x182 until Mario has
 * finished listening. ov085, 33 functions.
 *
 * Behavior runs a twelve-record state machine: each record is a pair of
 * pointers-to-member (enter, then run), installed by SetState and stored
 * in mState. The variant-1 path opens with StateArrive -> StateTurn ->
 * StateGuide -> StateBob -> StateApproach; both paths then share
 * StateIntro (the camera sweep), StateHidden (wait for the player),
 * StateFlyToPlayer, StateTalk and StateLeave. StateHover is the ambient
 * variant-0 state.
 *
comment leftovers:
 *   - The SharedFilePtr triple, the eleven state records and the two
 *     carry-offset vectors are file-scope objects at the end of this file. The records stay StateFn[2]; the sinit
 *     pairs they copy from are unlicensed .data descriptors.
 *   - Position locals are Vector3. Several are written and never read
 *     (StateIntroMain's pos, StateApproachInit's look/pos); Vector3's
 *     declared destructor is what keeps those stores and frame slots.
 *     StateHiddenMain's copy of the player position is the exception: the
 *     ROM block-copies it (ldm/stm), which only a POD VecFx32 produces.
 *   - mUnusedApproachWord is written once (StateApproachInit) and never read.
 *   - mAuxCounter is per-state scratch: the approach turn rate in
 *     StateApproachMain, the bob phase in StateBobMain, a play-once flag
 *     in StateHoverMain. No single name covers all three.
 */

/* Runtime asset handles resolved through the overlay 0 file table. */
enum daC_Jugem_c_AssetId {
    ASSET_C_JUGEM_BMD = 0x02d7,
    ASSET_C_JUGEM_WAIT_BCA = 0x02d8,
    ASSET_C_JUGEM_WAIT_C_BTP = 0x02d9
};

#include "daC_Jugem_c.h"
#include "SpawnInfo.h"
#include "common.h"
#include "math/CalcLib.h"
#include "dActor_c.h"
#include "daPly_c.h"
#include "dCamera_c.h"
#include "SharedFilePtr.h"
#include "Sound.h"
#include "SaveData.h"
#include "nitro/fx/fx.h"
#include "nitro/fx/fx_trig.h"
#include "math/Approach.h"
#include "math/MtxStack.h"

/* File-scope objects at the end of this file construct the three resource
 * handles (model file 0x2d7, animation file 0x2d8, texture-sequence file
 * 0x2d9), fill the eleven state pairs and build the two carry-offset
 * vectors. mwcc emits __sinit_d_a_c_jugem.cpp from those definitions.
 * JugemVec3's plain overload builds the first vector with ordinary stores;
 * the (int, int, long) overload builds the second through a volatile
 * lvalue, exactly as retail. Both share the one declared-not-defined
 * destructor, aliased to the ROM's canonical ~Vector3. Plain
 * `Vector3(x, y, z)` globals were measured: the first reproduces,
 * but the second hoists its zero x ahead of the address load and __sinit
 * stops matching, so JugemVec3 stays until the second vector's real shape
 * is known. Also measured and ruled out for the second vector:
 * copy-initialisation from a Vector3 temporary, const/static, every literal
 * spelling of the arguments, by-reference, short and long long ctor
 * parameters, a member Set() from the ctor body, and
 * scheduling/peephole/optimisation-level pragmas at end of file. */

struct JugemVec3 {
    int x, y, z;
    JugemVec3(int a, int b, int c)
    {
        x = a;
        y = b;
        z = c;
    }
    JugemVec3(int a, int b, long c)
    {
        /* Kept: a member initialiser list, the stores in reverse order and a plain
           int pointer are 6, 8 and 6 words off in the __sinit. */
        volatile int *p = &x;
        p[0] = a;
        p[1] = b;
        p[2] = c;
    }
    ~JugemVec3();
};

extern "C" {

/* Helpers not declared by the included headers. */
int AngleDiff(int a, int b);

/* other overlays / arm9 */
void Player_WakeUpForOpening(daPly_c *player);

/* globals */
extern dCamera_c *gCamera;                  /* the camera object */
extern u8             gMsgScriptCloseRequest;
extern u8             gMsgState;
extern u8 gShowTouchScreenArrows;
extern s8 gCurrentSublevel;

extern ModelFile gCJugemModelFile;         /* model file */
extern AnimFile gCJugemWaitAnimationFile;          /* animation file */
extern TexSeqFile gCJugemWaitCTextureSequenceFile;        /* texture sequence file */
extern JugemVec3        sJugemHomePos;  /* home position */
extern JugemVec3        sJugemApproachTarget;  /* approach target */

/* The twelve state records, {enter, run} pairs written by the module sinit. */
extern daC_Jugem_c::StateFn sArriveState[2];
extern daC_Jugem_c::StateFn sIntroState[2];
extern daC_Jugem_c::StateFn sTurnState[2];
extern daC_Jugem_c::StateFn sGuideState[2];
extern daC_Jugem_c::StateFn sHoverState[2];
extern daC_Jugem_c::StateFn sHiddenState[2];
extern daC_Jugem_c::StateFn sBobState[2];
extern daC_Jugem_c::StateFn sFlyToPlayerState[2];
extern daC_Jugem_c::StateFn sTalkState[2];
extern daC_Jugem_c::StateFn sApproachState[2];
extern daC_Jugem_c::StateFn sLeaveState[2];

/* The ROM PMF constants the eleven state pairs copy from (unlicensed .data). */
extern daC_Jugem_c::StateFn sStateHoverInitPmf;
extern daC_Jugem_c::StateFn sStateHoverMainPmf;
extern daC_Jugem_c::StateFn sStateHiddenInitPmf;
extern daC_Jugem_c::StateFn sStateHiddenMainPmf;
extern daC_Jugem_c::StateFn sStateFlyToPlayerInitPmf;
extern daC_Jugem_c::StateFn sStateFlyToPlayerMainPmf;
extern daC_Jugem_c::StateFn sStateTalkInitPmf;
extern daC_Jugem_c::StateFn sStateTalkMainPmf;
extern daC_Jugem_c::StateFn sStateLeaveInitPmf;
extern daC_Jugem_c::StateFn sStateLeaveMainPmf;
extern daC_Jugem_c::StateFn sStateArriveInitPmf;
extern daC_Jugem_c::StateFn sStateArriveMainPmf;
extern daC_Jugem_c::StateFn sStateTurnInitPmf;
extern daC_Jugem_c::StateFn sStateTurnMainPmf;
extern daC_Jugem_c::StateFn sStateGuideInitPmf;
extern daC_Jugem_c::StateFn sStateGuideMainPmf;
extern daC_Jugem_c::StateFn sStateBobInitPmf;
extern daC_Jugem_c::StateFn sStateBobMainPmf;
extern daC_Jugem_c::StateFn sStateApproachInitPmf;
extern daC_Jugem_c::StateFn sStateApproachMainPmf;
extern daC_Jugem_c::StateFn sStateIntroInitPmf;
extern daC_Jugem_c::StateFn sStateIntroMainPmf;
}
#include "Message.h"
#include "sound_data.h"
#include "Sublevel.h"
#include "player_talk_ids.h"

#define JUGEM_POS_SHIFT 3
#define JUGEM_SHADOW_ALPHA 0xf
#define JUGEM_VARIANT_NONE 0xff /* param1 byte meaning "not set": variant 0 */
#define JUGEM_NO_STEP_LIMIT 0x10000000 /* ApproachLinear step too large to ever limit it */
#define JUGEM_INTRO_FRAMES 100
#define JUGEM_APPROACH_MIN_FRAMES 25
#define JUGEM_AUX_STEP 5 /* mAuxCounter's step while it approaches */
#define JUGEM_AUX_MAX 0x800
#define JUGEM_BOB_START_PHASE 0xa0
#define JUGEM_BOB_PHASE_STEP 0x500 /* mAuxCounter's step per frame while it bobs */
#define JUGEM_BOB_WAKE_FRAME 50
#define JUGEM_BOB_SPEED_LOW 0x4000
#define JUGEM_BOB_SPEED_HIGH 0x8000
#define JUGEM_BOB_SPEED_UP_FRAME 75
#define JUGEM_BOB_FRAMES 120
#define JUGEM_TURN_WAKE_FRAME 90
#define JUGEM_TURN_NOD_FIRST 0x57 /* mAngle.x is 0x2000 on frames 0x58 to 0x5a, 0x1000 otherwise */
#define JUGEM_TURN_NOD_END 0x5b
#define JUGEM_TURN_FRAMES 120
#define JUGEM_ARRIVE_START_TIMER 121
#define JUGEM_LEAVE_FRAMES 70
#define JUGEM_FLY_FRAMES 40
#define JUGEM_MSG_WAKE_UP 2 /* Message::OpenMessage ids of the scripted talks */
#define JUGEM_MSG_GREETING 3
#define JUGEM_MSG_ARRIVE 1
#define JUGEM_MSG_TALK 0x182 /* the message he shows the player */
/* StateGuideMain's timeline, in mTimer frames. */
#define JUGEM_GUIDE_OPEN_FIRST_MSG 1
#define JUGEM_GUIDE_WAKE_PLAYER 20
#define JUGEM_GUIDE_CLOSE_FIRST_MSG 40
#define JUGEM_GUIDE_OPEN_SECOND_MSG 140
#define JUGEM_GUIDE_CLOSE_SECOND_MSG 238
#define JUGEM_GUIDE_END 240
/* StateArriveMain's timeline. */
#define JUGEM_ARRIVE_OPEN_MSG 120
#define JUGEM_ARRIVE_UNMUTE 130
#define JUGEM_ARRIVE_CLOSE_MSG 180
#define JUGEM_ARRIVE_END 210
/* StateTalkMain's mTalkStep values. */
#define JUGEM_TALK_WAIT_PAGE 2
#define JUGEM_TALK_WAIT_CLOSE 3
#define JUGEM_TALK_WAIT_HELD 4

#pragma defer_codegen off

/* Empty body: one vptr store and the member destructors in reverse
   declaration order are the whole work, and D0's deallocation is the
   inline operator delete reached through dEnemyBase_c. */
daC_Jugem_c::~daC_Jugem_c()
{
}

/* The intro camera sweep: pull the look-at and eye down toward the player
   while the fanfare plays; on the last frame hand the camera back and go
   wait in StateHidden. */
int daC_Jugem_c::StateIntroMain() {
    dCamera_c *cam = gCamera;
    Vector3 look, pos;
    cam->SetFlag_3();
    look.x = -FX32_CONST(1200);
    look.y = FX32_CONST(415);
    look.z = FX32_CONST(6800);
    pos.x = -FX32_CONST(1200);
    pos.y = FX32_CONST(592);
    pos.z = FX32_CONST(7500);
    ApproachLinear(mCamLook, look, FX32_CONST(112));
    cam->SetLookAt(mCamLook);
    cam->SetPos(mCamPos);
    ::Vec3_Dist(&mCamLook, &look);
    mTimer++;
    if (mTimer > JUGEM_INTRO_FRAMES) {
        if (Sound::PlaySub(NCS_BGM_WAKEUP, SOUND_VOLUME_MAX, 0, FX32_CONST(7.1333), false) != 0) {
            cam->mFlags &= ~CAMERA_FLAG_SCRIPT_HOLD;
            mHorzSpeed = 0;
            mTimer = 0;
            mAuxCounter = 0;
            mSpeed.x = 0;
            mSpeed.y = 0;
            mSpeed.z = 0;
            mAngle.x = 0;
            daPly_c *player = ClosestPlayer();
            if (player != 0) {
                (player)->StartWalk();
                gSaveBlock.file.flags2 |= FILE_FLAGS2_INTRO_DONE;
            }
            SetState(sHiddenState);
        }
    }
    return 1;
}

int daC_Jugem_c::StateIntroInit()
{
  mHidden = 1;
  mTimer = 0;
  return 1;
}

/* Fly toward the fixed vantage point, camera tracking, until close enough
   to start the intro sweep.
   Kept: the approach target sJugemApproachTarget is the coined
   JugemVec3 (see the note above struct JugemVec3: a plain Vector3 global
   moves its zero x store and __sinit stops matching), so the four uses below
   reach the game's Vector3 helpers through casts. Re-measured on this base:
   the plain `Vector3 sJugemApproachTarget(0, 0x4d8000, -0x104000)` still
   hoists `mov r2, #0` above the address load (__sinit 0x370 -> 0x374). */
int daC_Jugem_c::StateApproachMain()
{
    Vector3 v[3];
    dCamera_c *cam;
    int spd;
    int len;

    cam = gCamera;
    cam->SetFlag_3();
    mSfxHandle = Sound::PlayLong(mSfxHandle, NCS_SEQARC_SCENE, NCS_SE_SCL_JGM_FLY, mCamSpacePos, 0);
    ApproachLinear(mAngle.y, ::Vec3_HorzAngle(&mPos, (const Vector3 *)&sJugemApproachTarget), DEG(2.812));
    ApproachLinear(mAngle.x, Vec3_VertAngle(&mPos, (const Vector3 *)&sJugemApproachTarget), DEG(2.812));
    ApproachLinear(mHorzSpeed, FX32_CONST(40), FX32_CONST(2));
    ApproachLinear(mPrevAngle.y, ::Vec3_HorzAngle(&mPos, (const Vector3 *)&sJugemApproachTarget),
                   (s16)mAuxCounter);
    mAngle.y = mPrevAngle.y;
    mAuxCounter += JUGEM_AUX_STEP;
    if (mAuxCounter > JUGEM_AUX_MAX)
        mAuxCounter = JUGEM_AUX_MAX;
    mTimer += 1;
    if (mTimer < JUGEM_APPROACH_MIN_FRAMES)
        return 1;
    v[1].x = -FX32_CONST(1292);
    v[1].y = FX32_CONST(277);
    v[1].z = FX32_CONST(7445);
    spd = mHorzSpeed >> 1;
    ApproachLinear(mCamLook, mPos, spd);
    ApproachLinear(mCamPos, v[1], spd);
    cam->SetLookAt(mCamLook);
    cam->SetPos(mCamPos);
    Vec3_Sub(&v[2], &mPos, (const Vector3 *)&sJugemApproachTarget);
    len = VEC_Mag(&v[2]);
    if (len == 0 || len < FX32_CONST(2000))
        SetState(sIntroState);
    return 1;
}

int daC_Jugem_c::StateApproachInit()
{
    Vector3 look, pos;
    dCamera_c *cam;
    mHorzSpeed = 0;
    mTimer = 0;
    mAuxCounter = 0;
    mUnusedApproachWord = 0;
    cam = gCamera;
    cam->SetFlag_3();
    mCamLook.x = -FX32_CONST(921);
    mCamLook.y = FX32_CONST(1770);
    mCamLook.z = FX32_CONST(4626);
    mCamPos.x = -FX32_CONST(1179);
    mCamPos.y = FX32_CONST(469);
    mCamPos.z = FX32_CONST(6140);
    cam->SetLookAt(mCamLook);
    cam->SetPos(mCamPos);
    mAuxCounter = JUGEM_BOB_START_PHASE;
    mPos.x = sJugemHomePos.x;
    mPos.y = sJugemHomePos.y;
    mPos.z = sJugemHomePos.z;
    return 1;
}

/* Bob on a sine wave and pick up speed; at the end of the timer switch to
   the long approach. */
int daC_Jugem_c::StateBobMain()
{
    daPly_c *pl = ClosestPlayer();
    if (pl == 0) return 1;

    mTimer += 1;
    mAuxCounter += JUGEM_BOB_PHASE_STEP;

    ApproachLinear(mPos.y, FX_MUL(FX_SinIdx((u16)(s16)mAuxCounter >> 4), FX32_CONST(26)) + mTarget.y,
                   JUGEM_NO_STEP_LIMIT);

    if (mTimer == JUGEM_BOB_WAKE_FRAME) {
        pl->StartOpeningWait();
    }
    mAngle.y = DEG(135);
    mPrevAngle.y = mAngle.y;
    {
        int a1 = JUGEM_BOB_SPEED_LOW;
        if (mTimer >= JUGEM_BOB_SPEED_UP_FRAME)
            a1 = JUGEM_BOB_SPEED_HIGH;
        ApproachLinear(mHorzSpeed, a1, FX32_ONE);
    }

    mSfxHandle = Sound::PlayLong(mSfxHandle, NCS_SEQARC_SCENE, NCS_SE_SCL_JGM_FLY, mCamSpacePos, 0);

    if (mTimer > JUGEM_BOB_FRAMES) {
        mAngle.y = DEG(90);
        mPrevAngle.y = mAngle.y;
        SetState(sApproachState);
    }
    return 1;
}

int daC_Jugem_c::StateBobInit()
{
    Vector3 look, pos;
    dCamera_c *cam;
    mTimer = 0;
    mAuxCounter = 0;
    mPos.x = -FX32_CONST(1440);
    mPos.y = FX32_CONST(704);
    mPos.z = FX32_CONST(7279);
    mTarget.x = mPos.x;
    mTarget.y = mPos.y;
    mTarget.z = mPos.z;
    cam = gCamera;
    cam->SetFlag_3();
    look.x = -FX32_CONST(772);
    look.y = FX32_CONST(961);
    look.z = FX32_CONST(7287);
    pos.x = -FX32_CONST(1344);
    pos.y = FX32_CONST(225);
    pos.z = FX32_CONST(6628);
    cam->SetLookAt(look);
    cam->SetPos(pos);
    mHorzSpeed = 0;
    return 1;
}

/* Walk the player into the talking spot on a fixed beat: message steps at
   0x14 and 0x28..0xee, player angles snapped at 0xf0. */
int daC_Jugem_c::StateGuideMain()
{
    daPly_c *p = ClosestPlayer();
    if (p == 0)
        return 1;
    mTimer += 1;
    switch (mTimer) {
    case JUGEM_GUIDE_OPEN_FIRST_MSG:
        Message::OpenMessage(JUGEM_MSG_WAKE_UP);
        break;
    case JUGEM_GUIDE_WAKE_PLAYER:
        (p)->StartOpeningWakeUp();
        break;
    case JUGEM_GUIDE_CLOSE_FIRST_MSG:
        gMsgScriptCloseRequest = 1;
        break;
    case JUGEM_GUIDE_OPEN_SECOND_MSG:
        Message::OpenMessage(JUGEM_MSG_GREETING);
        break;
    case JUGEM_GUIDE_CLOSE_SECOND_MSG:
        gMsgScriptCloseRequest = 1;
        break;
    case JUGEM_GUIDE_END: {
        s16 a = mSavedAngleY;
        s16 b;
        p->mAngle.x = 0;
        p->mAngle.y = a;
        p->mAngle.z = 0;
        b = mSavedAngleY;
        p->mPrevAngle.x = 0;
        p->mPrevAngle.y = b;
        p->mPrevAngle.z = 0;
        SetState(sBobState);
    } break;
    }
    return 1;
}

int daC_Jugem_c::StateGuideInit()
{
    mTalkPlayer = 0;
    mTimer = 0;
    return 1;
}

/* Turn the player around to face Lakitu while Lakitu pitches up toward
   him, then move on to StateGuide. */
int daC_Jugem_c::StateTurnMain()
{
    daPly_c *p = ClosestPlayer();
    if (!p) return 1;
    {
        short v = mAngle.y;
        short w = v + DEG(180);
        p->mAngle.x = 0;
        p->mAngle.y = w;
        p->mAngle.z = 0;
        mTimer += 1;
    }
    if (mTimer == JUGEM_TURN_WAKE_FRAME)
        Player_WakeUpForOpening(p);
    {
        int s = mTimer;
        if (s > JUGEM_TURN_NOD_FIRST && s < JUGEM_TURN_NOD_END)
            ApproachLinear(mAngle.x, DEG(45), DEG(5.625));
        else
            ApproachLinear(mAngle.x, DEG(22.5), DEG(5.625));
    }
    if (mTimer > JUGEM_TURN_FRAMES)
        SetState(sGuideState);
    return 1;
}

int daC_Jugem_c::StateTurnInit()
{
    Vector3 look, pos;
    dCamera_c *cam;
    mTimer = 0;
    mTalkPlayer = 0;
    mAngle.z = 0;
    cam = gCamera;
    cam->SetFlag_3();
    look.x = -FX32_CONST(1315);
    look.y = FX32_CONST(382);
    look.z = FX32_CONST(6697);
    pos.x = -FX32_CONST(1452);
    pos.y = FX32_CONST(500);
    pos.z = FX32_CONST(7375);
    cam->SetLookAt(look);
    cam->SetPos(pos);
    return 1;
}

/* Face the player and pitch up, stepping through the greeting beats; the
   last beat hands off to StateTurn. */
int daC_Jugem_c::StateArriveMain()
{
    daPly_c *p = ClosestPlayer();
    if (p == 0)
        return 1;
    {
        short t = mAngle.y + DEG(180);
        p->mAngle.x = 0;
        p->mAngle.y = t;
        p->mAngle.z = 0;
    }
    mAngle.y = HorzAngleToCPlayer();
    mHidden = 0;
    mAngle.x = DEG(22.5);
    mAngle.z = DEG(11.25);
    mTimer += 1;
    Sound::PlaySub(NCS_BGM_WAKEUP, SOUND_VOLUME_DUCKED, SOUND_VOLUME_MAX, FX32_CONST(21.4), false);
    switch (mTimer) {
    case 1:
        p->mMuteSleepVoice = 1;
        break;
    case JUGEM_ARRIVE_OPEN_MSG:
        Message::OpenMessage(JUGEM_MSG_ARRIVE);
        break;
    case JUGEM_ARRIVE_UNMUTE:
        p->mMuteSleepVoice = 0;
        break;
    case JUGEM_ARRIVE_CLOSE_MSG:
        gMsgScriptCloseRequest = 1;
        break;
    case JUGEM_ARRIVE_END:
        SetState(sTurnState);
        break;
    }
    return 1;
}

int daC_Jugem_c::StateArriveInit()
{
    Vector3 look, pos;
    dCamera_c *cam;
    daPly_c *player;
    mTarget.x = -FX32_CONST(1440);
    mTarget.y = FX32_CONST(448);
    mTarget.z = FX32_CONST(6758);
    player = ClosestPlayer();
    if (player) {
        mSavedAngleY = player->mAngle.y;
        player->FallAsleep();
    }
    cam = gCamera;
    cam->SetFlag_3();
    look.x = -FX32_CONST(1917);
    look.y = FX32_CONST(751);
    look.z = FX32_CONST(6710);
    pos.x = -FX32_CONST(1256);
    pos.y = FX32_CONST(396);
    pos.z = FX32_CONST(6793);
    cam->SetLookAt(look);
    cam->SetPos(pos);
    mStateTimer = JUGEM_ARRIVE_START_TIMER;
    mPos.x = mTarget.x;
    mPos.y = mTarget.y;
    mPos.z = mTarget.z;
    mTalkPlayer = 0;
    return 1;
}

/* Fly to the target point; when the countdown ends and the talk is over,
   mark for destruction. */
int daC_Jugem_c::StateLeaveMain() {
    ApproachLinear(mPrevAngle.y, ::Vec3_HorzAngle(&mPos, &mTarget), DEG(11.25));
    ApproachLinear(mAngle.y, mPrevAngle.y, DEG(11.25));
    mSfxHandle = Sound::PlayLong(mSfxHandle, NCS_SEQARC_SCENE, NCS_SE_SCL_JGM_FLY, mCamSpacePos, 0);
    if (AngleDiff(mPrevAngle.y, ::Vec3_HorzAngle(&mPos, &mTarget)) < DEG(45)) {
        Vec3_ApproachHorz(&mPos, &mTarget, FX32_CONST(30));
        ApproachLinear(mPos.y, mTarget.y, FX32_CONST(30));
    }
    if (mStateTimer == 0) {
        if (Sound::PlaySub(NCS_BGM_JUGEMU, SOUND_VOLUME_MAX, 0, FX32_CONST(7.1333), 0) != 0) {
            if (mTalkPlayer->HasFinishedTalking() == 1) {
                MarkForDestruction();
                gShowTouchScreenArrows = 0;
            }
        }
    }
    return 1;
}

int daC_Jugem_c::StateLeaveInit()
{
    short r3 = mAngle.y;
    mPrevAngle.y = r3;
    mStateTimer = JUGEM_LEAVE_FRAMES;
    return 1;
}

/* The message 0x182 exchange, step by step; when the talk is done go
   StateLeave. */
int daC_Jugem_c::StateTalkMain()
{
    ApproachLinear(mAngle.y, HorzAngleToCPlayer(), DEG(11.25));
    switch (mTalkStep) {
    case 0:
        mTalkPlayer->mStateFlags |= PLAYER_SF_RELEASE_NO_CONTROL;
        if (mTalkPlayer->ShowMessage(*this, JUGEM_MSG_TALK, &mPos, 1, 0) == 1) {
            mTalkStep += 1;
        }
        break;
    case 1:
        if (gMsgState == MSG_STATE_WAIT_PAGE) { mTalkStep += 1; }
        break;
    case JUGEM_TALK_WAIT_PAGE:
        if (gMsgState == MSG_STATE_WAIT_PAGE)
            break;
        Sound_PlayBank2_2D(NCS_SE_SYS_WATCH_LOWER);
        gShowTouchScreenArrows = 1;
        { mTalkStep += 1; }
        break;
    case JUGEM_TALK_WAIT_CLOSE:
        if (gMsgState == MSG_STATE_CLOSED) { mTalkStep += 1; }
        break;
    case JUGEM_TALK_WAIT_HELD:
        if (mTalkPlayer->GetTalkState() == PLAYER_TALK_HELD)
            SetState(sLeaveState);
        break;
    }
    return 1;
}

int daC_Jugem_c::StateTalkInit()
{
    SaveBlock *save = &gSaveBlock;
    save->file.flags2 |= FILE_FLAGS2_LAKITU_TALK_DONE;
    mTalkStep = 0;
    return 1;
}

/* Home in on a point above and ahead of the player; once close enough,
   start the talk. */
int daC_Jugem_c::StateFlyToPlayerMain()
{
    Vector3 in;
    Vector3 out;
    daPly_c *p;

    p = ClosestPlayer();
    if (p == 0) {
        return 1;
    }

    p->mStateTarget = mPos;

    if (mStateTimer == 0) {
        Sound::PlaySub(NCS_BGM_JUGEMU, SOUND_VOLUME_DUCKED, SOUND_VOLUME_MAX, FX32_CONST(21.4), 0);
    }

    mSfxHandle = Sound::PlayLong(mSfxHandle, NCS_SEQARC_SCENE, NCS_SE_SCL_JGM_FLY, mCamSpacePos, 0);

    in.x = 0;
    in.y = 0;
    in.z = 0;
    out.x = 0;
    out.y = 0;
    out.z = 0;
    in.z = FX32_CONST(200);
    Matrix4x3_FromRotationY(&gScratchMtx, 0);
    MTX_MultVec43(&in, &gScratchMtx, &out);
    out.x += p->mPos.x;
    out.y += p->mPos.y + FX32_CONST(112);
    out.z += p->mPos.z;

    ApproachLinear(mPos, out, FX32_CONST(20));
    ApproachLinear(mPrevAngle.y, ::Vec3_HorzAngle(&mPos, &out), DEG(11.25));
    mAngle.y = mPrevAngle.y;

    if (::Vec3_Dist(&mPos, &out) < FX32_CONST(20)) {
        mTalkPlayer = p;
        SetState(sTalkState);
    }

    return 1;
}

int daC_Jugem_c::StateFlyToPlayerInit()
{
    mPos.z = FX32_CONST(600);
    mTimer = 0;
    mStateTimer = JUGEM_FLY_FRAMES;
    return 1;
}

/* Hidden; watch for the player to step inside the trigger volume, then
   take his control and fly to him. */
int daC_Jugem_c::StateHiddenMain()
{
    daPly_c *p = ClosestPlayer();
    if (p != 0) {
        /* Measured: copied as a Vector3 this is memberwise, not the ROM's ldm/stm. */
        VecFx32 v = *(VecFx32 *)&p->mPos;
        if ((gSaveBlock.file.flags2 & FILE_FLAGS2_KEY_DOOR_5_MESSAGE_SHOWN) != 0 && v.z > -FX32_CONST(40) &&
            p->SetNoControlState(PLAYER_NOCTRL_HEAD_TRACK_TARGET, -1, 0) != 0) {
            p->mStateTarget = mPos;
            *(VecFx32 *)&mPos = v;
            mPos.x -= FX32_CONST(1000);
            mPos.y = p->mGroundY + FX32_CONST(1000);
            mTarget.x = mPos.x;
            mTarget.y = mPos.y;
            mTarget.z = mPos.z;
            mHidden = 0;
            SetState(sFlyToPlayerState);
        }
    }
    return 1;
}

int daC_Jugem_c::StateHiddenInit()
{
    mHidden = 1; return 1;
}

/* The ambient state: hover in place beside the camera, one shadow tracking
   the player, one sound trigger behind it. */
int daC_Jugem_c::StateHoverMain()
{
    Vector3 in, out, plpos;
    dCamera_c *cam;
    Vector3 *src;
    daPly_c *p;

    cam = gCamera;
    in.x = 0; in.y = 0; in.z = 0;
    out.x = 0; out.y = 0; out.z = 0;
    src = &cam->pos;
    plpos.x = src->x;
    plpos.y = src->y;
    plpos.z = src->z;
    if (gCurrentSublevel == SUBLEVEL_EX_LUIGI) {
        mPos.x = 0;
    } else {
        mPos.x = FX32_CONST(4230);
        if (mAuxCounter == 0) {
            p = ClosestPlayer();
            if (p != 0 && p->mPos.x > FX32_CONST(4230)) {
                SpawnSoundObj(0);
                mAuxCounter = 1;
            }
        }
    }
    mPos.y = plpos.y;
    mPos.z = plpos.z;
    in.z = ::Vec3_HorzDist(&plpos, &mPos);
    Matrix4x3_FromRotationY(&gScratchMtx, ::Vec3_HorzAngle(&plpos, &mPos));
    MTX_MultVec43(&in, &gScratchMtx, &out);
    mPos.x += out.x;
    if (gCurrentSublevel == SUBLEVEL_EX_LUIGI) {
        if (mPos.x > FX32_CONST(1950)) {
            mPos.x = FX32_CONST(1950);
        }
    }
    mPos.z += out.z;
    mPrevAngle.y = DEG(180) - cam->mAngleY;
    mPrevAngle.x = -cam->mAngleX;
    return 1;
}

int daC_Jugem_c::StateHoverInit()
{
    return 1;
}

/* Install a state record and run its enter slot, if it has one. */
int daC_Jugem_c::SetState(StateFn *record)
{
    mState = record;
    StateFn *q = mState;
    if (*q == 0) return 1;
    return (this->**q)();
}

/* The single blob shadow, used by the cutscene variant. */
void daC_Jugem_c::UpdateShadow()
{
    Vector3 v;
    Vec3_Asr(&v, &mPos, JUGEM_POS_SHIFT);
    Matrix4x3_FromTranslation(&gScratchMtx, v.x, v.y, v.z);
    Matrix4x3_ApplyInPlaceToRotationZXYExt(&gScratchMtx, mAngle.x, mAngle.y, mAngle.z);
    mAnmModel1.mat4x3 = gScratchMtx;
    Matrix4x3_FromTranslation(&gScratchMtx, mPos.x >> 3, (mPos.y - FX32_CONST(56)) >> 3, mPos.z >> 3);
    mShadowMat1 = gScratchMtx;
    DropShadowRadHeight(mShadowModel1, mShadowMat1, FX32_CONST(70), FX32_CONST(600), JUGEM_SHADOW_ALPHA);
}

/* The ambient variant's two shadows: one at Lakitu's own position, one
   projected ahead of the player. */
void daC_Jugem_c::UpdateShadowPlayer()
{
    Vector3 p;
    Vector3 z1;
    Vector3 off;
    Vector3 pp;
    Vector3 t;
    daPly_c *pl;
    int p1, p2;
    signed char lvl;
    Vector3 *ps;

    Vec3_Asr(&t, &mPos, JUGEM_POS_SHIFT);
    Matrix4x3_FromTranslation(&gScratchMtx, t.x, t.y, t.z);
    Matrix4x3_ApplyInPlaceToRotationXYZExt(&gScratchMtx, mAngle.x, mAngle.y, mAngle.z);
    mAnmModel1.mat4x3 = gScratchMtx;

    Matrix4x3_FromTranslation(&gScratchMtx, mPos.x >> 3, (mPos.y - FX32_CONST(56)) >> 3, mPos.z >> 3);
    mShadowMat1 = gScratchMtx;

    DropShadowRadHeight(mShadowModel1, mShadowMat1, FX32_CONST(70), FX32_CONST(600), JUGEM_SHADOW_ALPHA);

    pl = ClosestPlayer();
    if (pl == 0) return;

    lvl = gCurrentSublevel;
    p.x = 0;
    p.y = 0;
    p.z = 0;
    z1.x = 0;
    z1.y = 0;
    z1.z = 0;
    off.x = 0;
    off.y = 0;
    off.z = 0;
    ps = &pl->mPos;
    pp.x = ps->x;
    pp.y = ps->y;
    pp.z = ps->z;
    if (lvl == SUBLEVEL_EX_LUIGI) {
        p.x = 0;
    } else {
        p.x = FX32_CONST(4230);
    }
    p.y = pp.y;
    p.z = pp.z;

    z1.z = ::Vec3_HorzDist(&pp, &p);
    {
        short ang = ::Vec3_HorzAngle(&pp, &p);
        Matrix4x3_FromRotationY(&gScratchMtx, ang);
    }
    MTX_MultVec43(&z1, &gScratchMtx, &off);

    p.x = p.x + off.x;
    p.y = pp.y;
    p.z = p.z + off.z;
    Matrix4x3_FromTranslation(&gScratchMtx, p.x >> 3, p.y >> 3, p.z >> 3);

    pl->GetShadowSize(&p1, &p2);

    mShadowMat2 = gScratchMtx;
    DropShadowRadHeight(mShadowModel2, mShadowMat2, p2, p1, JUGEM_SHADOW_ALPHA);
}

int daC_Jugem_c::CleanupResources()
{
    gCJugemModelFile.Release();
    gCJugemWaitAnimationFile.Release();
    gCJugemWaitCTextureSequenceFile.Release();
    return 1;
}

/* Empty on purpose: the override suppresses whatever the base does on
   pending destroy. */
void daC_Jugem_c::OnPendingDestroy()
{
}

int daC_Jugem_c::Render()
{
    if (mHidden == 1)
        return 1;
    mTextureSequence.Update(mAnmModel1.data);
    mAnmModel1.Render(0);
    return 1;
}

int daC_Jugem_c::Behavior()
{
    DecIfAbove0_Short(&mStateTimer);
    if (mState[1])
        (this->*mState[1])();
    UpdatePos(0);
    mAnmModel1.Advance();
    mTextureSequence.Advance();
    if (mState == sHoverState) {
        mAngle.x = mPrevAngle.x;
        mAngle.y = mPrevAngle.y;
        mAngle.z = mPrevAngle.z;
    }
    if (mState == sHiddenState)
        return 1;
    if (mVariant == 0)
        UpdateShadowPlayer();
    else
        UpdateShadow();
    return 1;
}

int daC_Jugem_c::InitResources()
{
    BMD_File *bmd = dExtSimpleModel_c::LoadFile(gCJugemModelFile);
    mAnmModel1.SetFile(bmd, 1, -1);
    dExtFrameCtrl_c::LoadFile(gCJugemWaitAnimationFile);
    dExtAnmTexPat_c::LoadFile(gCJugemWaitCTextureSequenceFile);
    mShadowModel1.InitCylinder();
    mShadowModel2.InitCylinder();
    dExtAnmTexPat_c::Prepare(*(BMD_File *)gCJugemModelFile.filePtr,
                             *(BTP_File *)gCJugemWaitCTextureSequenceFile.filePtr);
    mAnmModel1.SetAnim((BCA_File *)gCJugemWaitAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    mTextureSequence.SetFile(*(BTP_File *)gCJugemWaitCTextureSequenceFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    mAnmModel1.speed = FX32_ONE;
    mVariant = param1 & JUGEM_VARIANT_NONE;
    if (mVariant == JUGEM_VARIANT_NONE)
        mVariant = 0;
    switch (mVariant) {
    case 0:
        SetState(sHoverState);
        break;
    case 1: {
        int v = gSaveBlock.file.flags2;
        if (v & FILE_FLAGS2_LAKITU_TALK_DONE)
            return 0;
        if (v & FILE_FLAGS2_KEY_DOOR_5_MESSAGE_SHOWN)
            gSaveBlock.file.flags2 = v & ~FILE_FLAGS2_KEY_DOOR_5_MESSAGE_SHOWN;
        mHidden = 1;
        if (!(gSaveBlock.file.flags2 & FILE_FLAGS2_INTRO_DONE))
            SetState(sArriveState);
        else
            SetState(sHiddenState);
    } break;
    }
    return 1;
}

daC_Jugem_c *daC_Jugem_c_classInit(void) {
    return new daC_Jugem_c();
}

extern "C" SpawnInfo<daC_Jugem_c> g_profile_C_JUGEM = {
    daC_Jugem_c_classInit, 0x00eb, 0x005a, 0, 0x00064000, 0x0012c000, 0x01000000, 0x01000000};

/* Static-init globals (was the handwritten __sinit_ov085_0212fa40 shard).
 * Definition order is the retail initializer's construction order: the
 * model handle (file 0x2d7), the animation handle (file 0x2d8), the
 * texture-sequence handle (file 0x2d9), the eleven state pairs copied from
 * the ROM PMF constants, then the two carry-offset vectors (first plain,
 * the second volatile). */
ModelFile gCJugemModelFile(ASSET_C_JUGEM_BMD);
AnimFile gCJugemWaitAnimationFile(ASSET_C_JUGEM_WAIT_BCA);
TexSeqFile gCJugemWaitCTextureSequenceFile(ASSET_C_JUGEM_WAIT_C_BTP);
daC_Jugem_c::StateFn sHoverState[2] = {sStateHoverInitPmf, sStateHoverMainPmf};
daC_Jugem_c::StateFn sHiddenState[2] = {sStateHiddenInitPmf, sStateHiddenMainPmf};
daC_Jugem_c::StateFn sFlyToPlayerState[2] = {sStateFlyToPlayerInitPmf, sStateFlyToPlayerMainPmf};
daC_Jugem_c::StateFn sTalkState[2] = {sStateTalkInitPmf, sStateTalkMainPmf};
daC_Jugem_c::StateFn sLeaveState[2] = {sStateLeaveInitPmf, sStateLeaveMainPmf};
daC_Jugem_c::StateFn sArriveState[2] = {sStateArriveInitPmf, sStateArriveMainPmf};
daC_Jugem_c::StateFn sTurnState[2] = {sStateTurnInitPmf, sStateTurnMainPmf};
daC_Jugem_c::StateFn sGuideState[2] = {sStateGuideInitPmf, sStateGuideMainPmf};
daC_Jugem_c::StateFn sBobState[2] = {sStateBobInitPmf, sStateBobMainPmf};
daC_Jugem_c::StateFn sApproachState[2] = {sStateApproachInitPmf, sStateApproachMainPmf};
daC_Jugem_c::StateFn sIntroState[2] = {sStateIntroInitPmf, sStateIntroMainPmf};
JugemVec3 sJugemHomePos(-0x640000, 0x378000, 0x1670000);
JugemVec3 sJugemApproachTarget(0, 0x4d8000, (long)-0x104000);
