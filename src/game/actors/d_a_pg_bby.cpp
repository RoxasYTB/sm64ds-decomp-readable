//cpp
/* leftovers:
 * - The state steps stay func_ov072_*. The cartridge has no names
 *   for them.
 */
#include "daPgBby_c.h"
#include "SpawnInfo.h"
#include "daPly_c.h"
#include "SharedFilePtr.h"
#include "dBgCh_Gnd.h"
#include "dBgCh_Actr.h"
#include "dClipper.h"
#include "nitro/fx/fx.h"
#include "Sound.h"
#include "math/Approach.h"
#include "nitro/fx/fx_cp.h"
#include "nitro/fx/fx_trig.h"
#include "math/CalcLib.h"
#include "math/MtxStack.h"
#include "sound_data.h"
#include "player_talk_ids.h"

/* Loop bounds: the number of entries each loop walks, named after the array it indexes. */
#define PG_BBY_NUM_PENGUIN_BABY_ANIMATION_FILES 5

/* Timer lengths and thresholds, named after the function and the timer member they belong to. */
#define PG_BBY_BEHAVIOR_RESPAWN_TIMER_FRAMES 900

/* Message ids handed to ShowMessage, named after the function that shows each. */
#define PG_BBY_MSG_STATE_EATEN_UPDATE 0xb2

/* Positions are shifted right by this to build a model or shadow matrix translation. */
#define PG_BBY_POS_SHIFT 3

/* Opacity (0..31) of the drop shadow. */
#define PG_BBY_SHADOW_ALPHA 15
#define PG_BBY_TURN_RATE 0x514 /* ApproachLinear step of its yaw toward the player/target while fleeing and approaching */
#define PG_BBY_WALK_TURN_RATE 0x2bc /* ... while it walks to its mother */
#define PG_BBY_FOOT_FRAME_A 9 /* walk-animation frames on which a foot comes down */
#define PG_BBY_FOOT_FRAME_B 0x15
#define PG_BBY_CRY_FRAME_A 0x10 /* frames of the idle animation on which it squeaks (param1 0 only) */
#define PG_BBY_CRY_FRAME_B 0x25
#define EATEN_STEP_SHOW_MESSAGE 1 /* mSubState while eaten: the carrier says its line... */
#define EATEN_STEP_WAIT_TALK_END 2 /* ...then lets go once the talk ends... */
#define EATEN_STEP_WAIT_SPIT 3 /* ...then waits to be spat out */
#define PG_BBY_PERCENT 100
#define PG_BBY_IDX_MASK 0xff /* the carry-offset index is a byte */
#define PG_BBY_BOUNCE_PERCENT 40 /* the spat-out hop keeps this share of the fall speed */
#define PG_BBY_CARRY_WARIO_OFFSET 2 /* Wario's carry offsets are two entries past Mario's in gPenguinBabyCarryOffsets */
#define PG_BBY_GROUND_MAX_DROP FX32_CONST(1.5625) /* a step is undone if the ground below it is further than this from the baby */

/* daPgBby_c::mSubState in StateKeepDistance. */
#define KEEP_STEP_FLEE 0
#define KEEP_STEP_APPROACH 1
#define KEEP_STEP_STAND 2

/* daPgBby_c::mSubState in StateDive. */
#define DIVE_STEP_DIVE 0
#define DIVE_STEP_SLIDE 1
#define DIVE_STEP_STAND_UP 2

/* gPenguinBabyStates indices: the state ChangeState installs. */
#define STATE_KEEP_DISTANCE 0
#define STATE_DIVE 1
#define STATE_HELD 2
#define STATE_WALK_TO_MOTHER 3
#define STATE_EATEN 4
#define STATE_SPAT_OUT 5



/* dActor_c::mFlags bits, after the bit table in include/dActor_c.h. */
#define MFLAG_YOSHI_MOUTH_A 0x20000
#define MFLAG_YOSHI_MOUTH_B 0x40000

/* Actor ids, from symbols/actor_debug_names.tsv. */
#define ACTOR_PLAYER 191
#define ACTOR_PENGUIN_MOTHER 257

extern "C" {

extern dClipper gClipper;
extern Matrix4x3 gViewMtx;

extern ModelFile gPenguinBabyModelFile;
extern AnimFile gPenguinBabyDiveAnimationFile;
extern AnimFile gPenguinBabyWaitAnimationFile;
extern AnimFile gPenguinBabyStandUpAnimationFile;
extern AnimFile gPenguinBabySlideAnimationFile;
extern AnimFile gPenguinBabyWalkAnimationFile;
extern SharedFilePtr *const gPenguinBabyAnimationFiles[5];
extern Vector3 gPenguinBabyCarryOffsets[4];
extern daPgBby_c::State gPenguinBabyStates[6];
}

daPgBby_c *daPgBby_c_classInit() {
    return new daPgBby_c();
}

void daPgBby_c::OnTurnIntoEgg(daPly_c &player) {
    MarkForDestruction();
}

s32 daPgBby_c::InitResources()
{
    BMD_File *f = dExtSimpleModel_c::LoadFile(gPenguinBabyModelFile);
    mAnmModel.SetFile(f, 1, -1);
    int i;
    for (i = 0; i < PG_BBY_NUM_PENGUIN_BABY_ANIMATION_FILES; i++) {
        dExtFrameCtrl_c::LoadFile(*gPenguinBabyAnimationFiles[i]);
    }
    if (mShadowModel.InitCylinder() == 0) return 0;
    mCylClsn.Init(this, FX32_CONST(40), FX32_CONST(80), DCC_CHAR_PROJECTILE | DCC_PLAYER_INTERACT, DCC_GRAB | DCC_YOSHI_TONGUE);
    mVertAccel = -FX32_CONST(2);
    mTerminalVelocity = -FX32_CONST(60);
    mSpawnPos.x = mPos.x;
    mSpawnPos.y = mPos.y;
    mSpawnPos.z = mPos.z;
    mScale.x = FX32_CONST(0.25);
    mScale.y = FX32_CONST(0.25);
    mScale.z = FX32_CONST(0.25);
    mWithMeshClsn.Init(this, FX32_CONST(50), FX32_CONST(50), 0, 0);
    mEatingPlayer = 0;
    mCarrier = 0;
    ChangeState(STATE_KEEP_DISTANCE);
    UpdateModelAndShadow();
    return 1;
}

s32 daPgBby_c::Behavior()
{
    if (IsTooFarAwayFromPlayer(FX32_CONST(2000)) && mWithMeshClsn.IsOnGround()) {
        CheckRespawn();
    } else {
        if (mMother == 0)
            mMother = FindWithActorID(ACTOR_PENGUIN_MOTHER, 0);
        mRespawnTimer = PG_BBY_BEHAVIOR_RESPAWN_TIMER_FRAMES;
        CallStateUpdate();
        UpdateModelAndShadow();
    }
    return 1;
}

static inline int IsInYoshiMouth(dActor_c *actor) {
    return (actor->mFlags & MFLAG_YOSHI_MOUTH_B) != 0;
}

s32 daPgBby_c::Render()
{
    if (IsInYoshiMouth(this))
        return 1;
    mAnmModel.Render(&mScale);
    return 1;
}

void daPgBby_c::OnPendingDestroy()
{
}

s32 daPgBby_c::CleanupResources()
{
    gPenguinBabyModelFile.Release();

    int i = 0;
    do {
        gPenguinBabyAnimationFiles[i]->Release();
        i++;
    } while (i < PG_BBY_NUM_PENGUIN_BABY_ANIMATION_FILES);

    return 1;
}

/* Switch to state `state` and run its enter step. */
void daPgBby_c::ChangeState(int state) {
    mState = &gPenguinBabyStates[state];
    CallStateEnter();
}

/* Run the current state's enter step. */
void daPgBby_c::CallStateEnter() {
    StateFunc *step = &mState->enter;
    (this->**step)();
}

/* Run the current state's per-frame update step. */
void daPgBby_c::CallStateUpdate() {
    StateFunc *step = &mState->update;
    (this->**step)();
}

/* State 0, enter. */
int daPgBby_c::StateKeepDistanceEnter() {
    mSubState = KEEP_STEP_FLEE;
    mAnmModel.SetAnim((BCA_File *)gPenguinBabyWaitAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    mStateId = STATE_KEEP_DISTANCE;
    return 1;
}

/* State 0, update: keep a comfortable distance from the closest player,
   walking away when it comes near and back when it wanders off. */
int daPgBby_c::StateKeepDistanceUpdate() {
    daPly_c *player;
    int dist;
    short angle;
    int frame;

    player = ClosestPlayer();
    dist = Vec3_Dist(&mPos, &player->mPos);
    switch (mSubState) {
    case KEEP_STEP_FLEE:
        angle = (Vec3_HorzAngle(&mPos, &player->mPos) + DEG(180));
        ApproachLinear(mAngle.y, angle, PG_BBY_TURN_RATE);
        mPrevAngle.y = mAngle.y;
        mHorzSpeed = FX32_CONST(5);
        if (dist >= FX32_CONST(450)) {
            mSubState = KEEP_STEP_STAND;
        }
        break;
    case KEEP_STEP_APPROACH:
        angle = Vec3_HorzAngle(&mPos, &player->mPos);
        ApproachLinear(mAngle.y, angle, PG_BBY_TURN_RATE);
        mPrevAngle.y = mAngle.y;
        mHorzSpeed = FX32_CONST(5);
        if (dist > FX32_CONST(900)) {
            mSubState = KEEP_STEP_STAND;
        } else if (dist < FX32_CONST(450)) {
            mSubState = KEEP_STEP_STAND;
        }
        break;
    case KEEP_STEP_STAND:
        mHorzSpeed = 0;
        if (dist < FX32_CONST(350)) {
            mSubState = KEEP_STEP_FLEE;
        } else if (dist >= FX32_CONST(550)) {
            if (dist < FX32_CONST(900)) {
                mSubState = KEEP_STEP_APPROACH;
            }
        }
        break;
    }
    if (mHorzSpeed != 0) {
        mAnmModel.SetAnim((BCA_File *)gPenguinBabyWalkAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    } else {
        mAnmModel.SetAnim((BCA_File *)gPenguinBabyWaitAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    }
    mAnmModel.speed = FX32_ONE;
    mAnmModel.Advance();
    CheckDive();
    CheckNearMother();
    UpdatePos(&mCylClsn);
    UpdateFloorAndWalls(&mWithMeshClsn);
    GuardStepHeight();
    CheckCarrierContact();
    mCylClsn.Clear();
    mCylClsn.Update();
    if (mAnmModel.file == (BCA_File *)gPenguinBabyWalkAnimationFile.filePtr) {
        frame = (((u32)mAnmModel.currFrame << 4) >> 16);
        if (frame == PG_BBY_FOOT_FRAME_A || frame == PG_BBY_FOOT_FRAME_B) {
            PlayBank3SoundAt(NCS_SE_SCT_SPN_WALK, &mCamSpacePos);
        }
    }
    return 1;
}

/* State 1, enter: a hop. */
int daPgBby_c::StateDiveEnter() {
    mHorzSpeed = FX32_CONST(25);
    mSpeed.y = FX32_CONST(12);
    mAnmModel.SetAnim((BCA_File *)gPenguinBabyDiveAnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
    mSubState = DIVE_STEP_DIVE;
    mStateId = STATE_DIVE;
    return 1;
}

/* State 1, update. */
int daPgBby_c::StateDiveUpdate() {
    switch (mSubState) {
    case DIVE_STEP_DIVE:
        if (mAnmModel.Finished()) {
            mAnmModel.SetAnim((BCA_File *)gPenguinBabySlideAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
            mAnmModel.speed = FX32_ONE;
            mSubState++;
        }
        break;
    case DIVE_STEP_SLIDE:
        mHorzSpeed -= FX32_CONST(3);
        if (mHorzSpeed < 0) {
            mAnmModel.SetAnim((BCA_File *)gPenguinBabyStandUpAnimationFile.filePtr, ANIM_PLAY_ONCE,
                              FX32_ONE, 0);
            mHorzSpeed = 0;
            mSubState++;
        }
        break;
    case DIVE_STEP_STAND_UP:
        if (mAnmModel.Finished()) {
            ChangeState(STATE_KEEP_DISTANCE);
        }
        break;
    }
    mAnmModel.Advance();
    UpdatePos(&mCylClsn);
    UpdateFloorAndWalls(&mWithMeshClsn);
    GuardStepHeight();
    CheckCarrierContact();
    mCylClsn.Clear();
    mCylClsn.Update();
    return 1;
}

/* State 2, enter: picked up. */
int daPgBby_c::StateHeldEnter() {
    mAnmModel.SetAnim((BCA_File *)gPenguinBabyWaitAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    mAnmModel.speed = FX32_ONE;
    mStateId = STATE_HELD;
    return 1;
}

static inline int IsFlagSet(dActor_c *actor, u32 bit) {
    return (actor->mFlags & bit) != 0;
}

/* State 2, update: face where the carrier faces; once no longer held, drop
   to the ground under the carrier and return to state 0. */
int daPgBby_c::StateHeldUpdate() {
    mAngle.y = mCarrier->mAngle.y;
    mPrevAngle.y = mAngle.y;
    if (!IsFlagSet(this, ACTOR_FLAG_HELD) || IsFlagSet(this, ACTOR_FLAG_DROPPED)) {
        daPly_c *carrier = mCarrier;
        Vector3 from;
        int y = carrier->mPos.y;
        int z = carrier->mPos.z;
        int x = carrier->mPos.x;
        int aboveY = y + FX32_CONST(50);
        from.x = x;
        from.y = aboveY;
        from.z = z;
        DetectRaycastClsn(from, mPos, true);
        mCarrier = 0;
        ChangeState(STATE_KEEP_DISTANCE);
    }
    mAnmModel.Advance();
    mCylClsn.Clear();
    if (param1 == 0) {
        u32 frame = (u32)(mAnmModel.currFrame << 4) >> 16;
        if (frame == PG_BBY_CRY_FRAME_A || frame == PG_BBY_CRY_FRAME_B) {
            PlayBank3SoundAt(NCS_SE_SCT_SPN_VOICE, &mCamSpacePos);
        }
    }
    return 1;
}

/* State 3, enter. */
int daPgBby_c::StateWalkToMotherEnter() {
    mAnmModel.SetAnim((BCA_File *)gPenguinBabyWalkAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    mAnmModel.speed = FX32_ONE;
    mHorzSpeed = FX32_CONST(5);
    mStateId = STATE_WALK_TO_MOTHER;
    return 1;
}

/* State 3, update: walk to the mother, keeping between 0xc8 and 0xdc
   units from her. */
int daPgBby_c::StateWalkToMotherUpdate() {
    int dist = Vec3_Dist(&mPos, &mMother->mPos);
    short tgt = mAngle.y;
    if (dist > FX32_CONST(220)) {
        tgt = Vec3_HorzAngle(&mPos, &mMother->mPos);
    } else if (dist < FX32_CONST(200)) {
        tgt = (Vec3_HorzAngle(&mPos, &mMother->mPos) + DEG(180));
    }
    ApproachLinear(mAngle.y, tgt, PG_BBY_WALK_TURN_RATE);
    mPrevAngle.y = mAngle.y;
    mAnmModel.Advance();
    UpdatePos(&mCylClsn);
    UpdateFloorAndWalls(&mWithMeshClsn);
    GuardStepHeight();
    CheckCarrierContact();
    mCylClsn.Clear();
    mCylClsn.Update();
    {
        int frame = ((unsigned)(mAnmModel.currFrame << 4) >> 16);
        if (frame == PG_BBY_FOOT_FRAME_A || frame == PG_BBY_FOOT_FRAME_B) {
            PlayBank3SoundAt(NCS_SE_SCT_SPN_WALK, &mCamSpacePos);
        }
    }
    return 1;
}

/* State 4, enter. */
int daPgBby_c::StateEatenEnter()
{
    mSubState = 0;
    mHorzSpeed = 0;
    mCylClsn.Clear();
    mStateId = STATE_EATEN;
    return 1;
}

/* State 4, update: the carrier's message 0xb2, then wait for the talk to
   close and be put down. */
int daPgBby_c::StateEatenUpdate()
{
    switch (mSubState) {
    case 0:
    {
        u32 flags = mFlags;
        int inMouth = (flags & MFLAG_YOSHI_MOUTH_B) != 0;
        if (inMouth) {
            mSubState++;
        } else {
            int talking = (flags & MFLAG_YOSHI_MOUTH_A) != 0;
            if (talking) break;
            if (inMouth) break;
            mEatingPlayer = 0;
            ChangeState(STATE_KEEP_DISTANCE);
        }
        break;
    }
    case EATEN_STEP_SHOW_MESSAGE:
    {
        if (mCarrier->ShowMessage(*this, PG_BBY_MSG_STATE_EATEN_UPDATE, 0, 0, 0)) {
            PlayBank3SoundAt(NCS_SE_SCT_SPN_VOICE, &mCamSpacePos);
            mSubState++;
        }
        int spat = (mFlags & ACTOR_FLAG_SPAT_OUT) != 0;
        if (spat) {
            ChangeState(STATE_SPAT_OUT);
        }
        break;
    }
    case EATEN_STEP_WAIT_TALK_END:
        if (mCarrier->GetTalkState() == PLAYER_TALK_NONE) {
            mCarrier->DropActor();
            mSubState++;
        }
        break;
    case EATEN_STEP_WAIT_SPIT:
    {
        int spat = (mFlags & ACTOR_FLAG_SPAT_OUT) != 0;
        if (spat) {
            ChangeState(STATE_SPAT_OUT);
        }
        break;
    }
    }
    return 1;
}

/* State 5, enter: spat out by Yoshi -- appear 0x50 units in front of the
   eating player and raycast down from above it. The statement order below
   is the retail schedule's. */
int daPgBby_c::StateSpatOutEnter()
{
    Vector3 from;
    Vector3 *fromp;
    daPly_c *eater;
    s32 *posX;
    s32 *posY;
    s32 *posZ;
    s16 angle;
    u16 index;
    int dist;
    int round;
    int store;
    int x;
    int y;
    int z;
    int aboveY;

    mFlags &= ~ACTOR_FLAG_SPAT_OUT;
    mHorzSpeed = FX32_CONST(10);
    mSpeed.y = 0;

    eater = mEatingPlayer;
    posX = &mPos.x;
    angle = eater->mAngle.y;
    dist = FX32_CONST(80);
    round = FX32_CONST(0.5);
    mAngle.y = angle;
    angle = mAngle.y;
    posY = &mPos.y;
    posZ = &mPos.z;
    mPrevAngle.y = angle;

    eater = mEatingPlayer;
    {
        s32 *src = &eater->mPos.x;
        s32 srcX = src[0];
        fromp = &from;
        mPos.x = srcX;
        s32 srcY = src[1];
        store = 1;
        mPos.y = srcY;
        s32 srcZ = src[2];
        mPos.z = srcZ;
    }

    index = mAngle.y;
    angle = FX_SinIdx(index >> 4);
    *posX = *posX + (int)(((s64)angle * dist + round) >> 12);
    *posY = *posY + dist;

    index = mAngle.y;
    angle = FX_CosIdx(index >> 4);
    *posZ = *posZ + (int)(((s64)angle * dist + round) >> 12);

    eater = mEatingPlayer;
    y = eater->mPos.y;
    z = eater->mPos.z;
    aboveY = y + dist;
    x = eater->mPos.x;
    from.x = x;
    from.y = aboveY;
    from.z = z;
    DetectRaycastClsn(*fromp, mPos, store);

    mEatingPlayer = 0;
    mWithMeshClsn.SetLimMovFlag();
    mStateId = STATE_SPAT_OUT;
    return 1;
}

/* State 5, update: fall, bounce once at 40% and settle back into state 0. */
int daPgBby_c::StateSpatOutUpdate()
{
    dBgCh_Actr_UpdateContinuous_Veneer(&mWithMeshClsn);
    if (mWithMeshClsn.JustHitGround()) {
        mSpeed.y = (mSpeed.y * -PG_BBY_BOUNCE_PERCENT) / PG_BBY_PERCENT;
    } else if (mWithMeshClsn.IsOnGround()) {
        mSpeed.y = 0;
        mWithMeshClsn.ClearLimMovFlag();
        ChangeState(STATE_KEEP_DISTANCE);
    }
    UpdatePos(&mCylClsn);
    CheckCarrierContact();
    mCylClsn.Clear();
    mCylClsn.Update();
    return 1;
}

/* Place the model: in the carrier's hands (one of four carry offsets) or at
   the actor, then size the drop shadow by the height above the ground. */
void daPgBby_c::UpdateModelAndShadow() {
    int idx;
    Matrix4x3 *carry;
    Vector3 v;
    int shadowHeight;
    int shadowRadius;

    if (mCarrier && IsFlagSet(this, ACTOR_FLAG_CARRIED) && mCarrier->mCarryMatrix) {
        idx = 0;
        if (mCarrier->IsFrontSliding() || mCarrier->LostGrabbedObject()) {
            idx = 1;
        }
        if (mCarrier->param1 == PLAYER_CHAR_WARIO) {
            idx = (idx + PG_BBY_CARRY_WARIO_OFFSET) & PG_BBY_IDX_MASK;
        }
        carry = UpdateCarry(*mCarrier, gPenguinBabyCarryOffsets[idx]);
        mAnmModel.mat4x3 = *carry;
    } else {
        Matrix4x3_FromRotationY(&mAnmModel.mat4x3, mAngle.y);
        mAnmModel.mat4x3.t.x = mPos.x >> 3;
        mAnmModel.mat4x3.t.y = mPos.y >> 3;
        mAnmModel.mat4x3.t.z = mPos.z >> 3;
    }

    if (IsInYoshiMouth(this)) {
        return;
    }

    shadowHeight = FX32_CONST(180);
    shadowRadius = FX32_CONST(90);
    if (mCarrier && IsFlagSet(this, ACTOR_FLAG_CARRIED)) {
        v.x = mPos.x;
        v.y = mPos.y;
        v.z = mPos.z;
        v.y -= FX32_CONST(10);
        dBgCh_Gnd ground;
        ground.SetObjAndPos(v, 0);
        if (ground.DetectClsn()) {
            shadowHeight = mPos.y - ground.clsnY;
            if (shadowHeight < FX32_CONST(1.0)) shadowHeight = FX32_CONST(1.0);
            shadowRadius = shadowRadius - FX_MUL(shadowHeight, FX32_CONST(0.09375));
            if (shadowRadius < FX32_CONST(1.0)) shadowRadius = FX32_CONST(1.0);
            if (shadowRadius > FX32_CONST(90)) shadowRadius = FX32_CONST(90);
            shadowHeight = shadowHeight + FX32_CONST(40);
        }
    }

    DropShadowRadHeight(mShadowModel, mAnmModel.mat4x3, shadowRadius, shadowHeight, PG_BBY_SHADOW_ALPHA);
}

/* Wall/floor pass: on a slope, turn horizontal motion into vertical speed. */
void daPgBby_c::UpdateFloorAndWalls(dBgCh_Actr *clsn) {
    Vector3 floorNormal;
    Vector3 wallNormal;
    if (IsFlagSet(this, ACTOR_FLAG_CARRIED))
        return;
    dBgCh_Actr_UpdateContinuous_Veneer(clsn);
    if (clsn->IsOnGround()) {
        clsn->GetFloorResult()->surface.CopyNormalTo(floorNormal);
        if (floorNormal.y != 0) {
            int x = FX_MUL(floorNormal.x, mSpeed.x);
            int y = FX_MUL(floorNormal.z, mSpeed.z);
            mSpeed.y = -(FX_Div(x + y, floorNormal.y) + FX32_CONST(8));
        }
    }
    if (clsn->IsOnWall()) {
        clsn->GetWallResult()->surface.CopyNormalTo(wallNormal);
    }
}

static inline int Abs(int v) {
    return v < 0 ? -v : v;
}

/* Refuse a step onto ground more than 0x1.9 away from the current height:
   put the actor back where it was last frame. */
int daPgBby_c::GuardStepHeight() {
    Vector3 v;

    if (mWithMeshClsn.IsOnGround()) {
        dBgCh_Gnd ground;
        {
            int z = mPos.z;
            int y = mPos.y + FX32_CONST(30);
            int x = mPos.x;
            v.x = x;
            v.y = y;
            v.z = z;
        }
        ground.SetObjAndPos(v, this);
        if (ground.DetectClsn() == 0 || Abs(ground.clsnY - mPos.y) > PG_BBY_GROUND_MAX_DROP) {
            mPos.x = mPrevPos.x;
            mPos.y = mPrevPos.y;
            mPos.z = mPrevPos.z;
            return 1;
        }
    }
    return 0;
}

/* Touched by the player (actor 0xbf): enter state 4 while talking, or
   state 2 when the player grabs it. */
int daPgBby_c::CheckCarrierContact()
{
    daPly_c *a;
    int isType;
    int flag;
    if (mCylClsn.otherOwner == 0) return 0;
    a = static_cast<daPly_c *>(dActor_c::FindWithID(mCylClsn.otherOwner));
    if (a == 0 || (isType = (a->actorID == ACTOR_PLAYER)) == 0) return 0;
    flag = ((mFlags & MFLAG_YOSHI_MOUTH_A) != 0);
    if (flag) {
        mCarrier = a;
        ChangeState(STATE_EATEN);
    } else if ((mCylClsn.hitFlags & DCC_GRAB) && a->TryGrab(*this)) {
        mCarrier = a;
        ChangeState(STATE_HELD);
    }
    return 1;
}

/* A diving player nearby startles it into state 1. */
void daPgBby_c::CheckDive() {
    daPly_c *player = ClosestPlayer();
    if (player->IsDiving())
        ChangeState(STATE_DIVE);
}

/* Within 0x190 of the mother: state 3. */
void daPgBby_c::CheckNearMother() {
    dActor_c *mother = mMother;
    if (mother == 0)
        return;
    if (Vec3_Dist(&mPos, &mother->mPos) >= FX32_CONST(400))
        return;
    ChangeState(STATE_WALK_TO_MOTHER);
}

/* Respawn: fallen far below the level, or far from home with the timer
   run out, and off screen -- go back to the spawn position. */
void daPgBby_c::CheckRespawn() {
    Vector3 out;
    Vector3 scaledPos;
    if (mStateId == STATE_WALK_TO_MOTHER) return;
    if ((unsigned)mPos.y > (unsigned)(-FX32_CONST(6144))) {
        if (Vec3_Dist(&mSpawnPos, &mPos) < FX32_CONST(400))
            return;
        if (DecIfAbove0_Short(&mRespawnTimer) != 0) return;
    }
    Vec3_Asr(&scaledPos, &mSpawnPos, PG_BBY_POS_SHIFT);
    if (gClipper.TransformAndClip(gViewMtx, scaledPos, FX32_CONST(31.25), out) <= FX32_CONST(50000))
        return;
    mPos.x = mSpawnPos.x;
    mPos.y = mSpawnPos.y;
    mPos.z = mSpawnPos.z;
}

s32 daPgBby_c::OnYoshiTryEat()
{
    return YOSHI_EAT_CARRY;
}

/* NOT WRITTEN HERE ON PURPOSE. The inline destructor in the header
   emits D1 then D0 -- the cartridge's order -- and no D2. */

/* Runtime asset handles, distinct from NitroFS file IDs. Construction order
 * follows the retail initializer, including each destructor registration. */
enum PenguinBabyAssetId {
    ASSET_PENGUIN_CHILD_BMD = 0x03ff,
    ASSET_PENGUIN_DIVE_BCA = 0x0400,
    ASSET_PENGUIN_SLIDER_BCA = 0x0403,
    ASSET_PENGUIN_STAND_UP_BCA = 0x0405,
    ASSET_PENGUIN_WAIT1_BCA = 0x0406,
    ASSET_PENGUIN_WALK_BCA = 0x0408
};

ModelFile gPenguinBabyModelFile(ASSET_PENGUIN_CHILD_BMD);
AnimFile gPenguinBabyWaitAnimationFile(ASSET_PENGUIN_WAIT1_BCA);
AnimFile gPenguinBabyWalkAnimationFile(ASSET_PENGUIN_WALK_BCA);
AnimFile gPenguinBabyDiveAnimationFile(ASSET_PENGUIN_DIVE_BCA);
AnimFile gPenguinBabySlideAnimationFile(ASSET_PENGUIN_SLIDER_BCA);
AnimFile gPenguinBabyStandUpAnimationFile(ASSET_PENGUIN_STAND_UP_BCA);

SharedFilePtr *const gPenguinBabyAnimationFiles[5] = {
    &gPenguinBabyWaitAnimationFile,    &gPenguinBabyWalkAnimationFile,
    &gPenguinBabyDiveAnimationFile,    &gPenguinBabySlideAnimationFile,
    &gPenguinBabyStandUpAnimationFile,
};

daPgBby_c::State gPenguinBabyStates[6] = {
    {&daPgBby_c::StateKeepDistanceEnter, &daPgBby_c::StateKeepDistanceUpdate},
    {&daPgBby_c::StateDiveEnter, &daPgBby_c::StateDiveUpdate},
    {&daPgBby_c::StateHeldEnter, &daPgBby_c::StateHeldUpdate},
    {&daPgBby_c::StateWalkToMotherEnter, &daPgBby_c::StateWalkToMotherUpdate},
    {&daPgBby_c::StateEatenEnter, &daPgBby_c::StateEatenUpdate},
    {&daPgBby_c::StateSpatOutEnter, &daPgBby_c::StateSpatOutUpdate},
};

Vector3 gPenguinBabyCarryOffsets[4] = {
    Vector3(0x1c000, 0, 0x1e000),
    Vector3(0x1c000, 0, 0x1e000),
    Vector3(0x2b000, 0, 0x1e000),
    Vector3(0x30000, 0, 0x32000),
};

/* The registry's typed factory and the actor profile consumed by dActor_c. */
extern "C" {
SpawnInfo<daPgBby_c> g_profile_PENGUIN_BABY = {
    daPgBby_c_classInit, 0x0100, 0x0072, 0x00808282, 0x00028000, 0x00028000, 0x01000000, 0x01000000,
};
}
