//cpp
/* daMky_c -- Tall Tall Mountain Ukiki (UKIKI_THIEF 0x10b, UKIKI_STAR 0x10c).
 */
#pragma defer_codegen off

#include "types.h"
#include "common.h"
#include "daMky_c.h"
#include "nitro/fx/fx.h"
#include "SharedFilePtr.h"
#include "decl_SaveData.h"
#include "dBgCh_Gnd.h"
#include "dBgCh_Actr.h"
#include "SaveData.h"
#include "daPly_c.h"
#include "daObjMarioCap_c.h"
#include "private/mky_dcamera.h"
#include "SurfaceInfo.h"
#include "dBgCh_Lin.h"
#include "dBgPi.h"
#include "dClipper.h"
#include "Sound.h"
#include "math/MtxStack.h"
#include "math/CalcLib.h"
#include "Vector3s.h"
#include "nitro/fx/fx_cp.h"
#include "nitro/fx/fx_trig.h"
#include "sound_data.h"
#include "player_talk_ids.h"

#define MKY_MSG_EATEN_CAP_SPAWNED 0xc2 /* eaten-step message once mHasSpawnedCap is set */
#define MKY_MSG_EATEN_NO_CAP 0xc3    /* eaten-step message while mHasSpawnedCap is clear */
#define MKY_MSG_GRAB_CAP_SPAWNED 0xbe      /* grab-step message once mHasSpawnedCap is set */
#define MKY_MSG_GRAB_NO_CAP 0xbf     /* grab-step message while mHasSpawnedCap is clear */
#define MKY_TURN_STEP_FAST 0xa28     /* ApproachLinear step per frame when fleeing or chasing */
#define MKY_TURN_STEP_SLOW 0x514     /* half of that: turn toward the player */
#define MKY_PATH_ID_MASK 0xff        /* param1 low byte: path id */
#define MKY_CAGE_PUSH_STEP 0x400     /* mCagePushProgress gained per frame while he pushes the cage */
#define MKY_CAGE_PUSH_END 0x17ffd    /* mCagePushProgress at which the push is over */
#define MKY_RUN_STEP_FRAME_A 0xa /* run animation frames that play the footstep sound */
#define MKY_RUN_STEP_FRAME_B 0xc
#define MKY_WAIT1_SCRATCH_FRAME_A 7 /* wait animation 1 frames that play the scratch sound */
#define MKY_WAIT1_SCRATCH_FRAME_B 0x28
#define MKY_WAIT3_VOICE_FRAME 8 /* wait animation 3 frame that plays the voice */
#define MKY_ANIM_IDX_WRAP 0xb /* mAnimIdx wraps to 0 at this value */
#define MKY_TURN_DIV 2 /* UpdateAngle divisor of his turn toward the next path node */
#define MKY_CARRY_WARIO_ROWS 2 /* rows added to sMkyCarryOffsets' index when Wario carries him */
#define MKY_CARRY_INDEX_MASK 0xff /* the index is kept to a byte */
#define MKY_CAP_PITCH (-0x3f00) /* pitch of the cap on his head, angle units (about -89 degrees) */
#define MKY_HEAD_JOINT 5 /* the head joint of mAnmModel */
#define MKY_PUSH_VEC_Y 0x77a /* y of the local vector set at the top of St_PushCage_Main (fx32, about 0.47) */
#define MKY_PUSH_VEC_Z 0x501 /* its z (fx32, about 0.31) */
#define MKY_CAGE_FACING_YAW (-0x1fb2) /* yaw he turns to before pushing the cage, angle units (about -45 degrees) */
#define MKY_NO_CLSN_ID 0xffffffff /* GetClsnID result when the sphere touched nothing */
#define MKY_CHOICE_DECLINE 2 /* gMsgChoiceResult for the second answer */
#define MKY_CAP_TYPE_TOUCH_WAIT 2 /* OBJ_MARIO_CAP type 2: waits for a touch */
#define MKY_CAP_TYPE_SLIDE_TIMED 5 /* OBJ_MARIO_CAP type 5: slides, then times out */
#define MKY_TALK_CAMERA_FLAG_3 2 /* ShowMessage's camera argument: the player calls the camera's SetFlag_3 */
#define MKY_NUM_PLAYABLE_CAP_OWNERS 3 /* characters with a cap: Mario, Luigi, Wario */

/* Loop bounds: the number of entries each loop walks, named after the array it indexes. */
#define MKY_NUM_MONKEY_ANIM_FILES 10

/* Timer lengths and thresholds, named after the function and the timer member they belong to. */
#define MKY_RETURN_TO_PERCH_RESET_TIMER_FRAMES 150
#define MKY_ENTER_STATE10_ACTION_TIMER_FRAMES 30
#define MKY_ST_PUSH_CAGE_MAIN_ACTION_TIMER_FRAMES 120
#define MKY_ST_STAR_EATEN_MAIN_ACTION_TIMER_FRAMES 60
#define MKY_ENTER_STATE6_ACTION_TIMER_FRAMES 60
#define MKY_ST_STAR_GRABBED_MAIN_ACTION_TIMER_FRAMES 60
#define MKY_ENTER_STATE4_ACTION_TIMER_FRAMES 60
#define MKY_INIT_RESOURCES_RESET_TIMER_FRAMES 150

/* Message ids handed to ShowMessage, named after the function that shows each. */
#define MKY_MSG_ST_PUSH_CAGE_MAIN 0xbd
#define MKY_MSG_ST_STAR_EATEN_MAIN 0xc1
#define MKY_MSG_ST_STAR_GRABBED_MAIN 0xc0

/* Positions are shifted right by this to build a model or shadow matrix translation. */
#define MKY_POS_SHIFT 3

/* Opacity (0..31) of the drop shadow. */
#define MKY_SHADOW_ALPHA 15

/* daMky_c::mSubState in St_PushCage_Main. */
#define PUSH_STEP_FOLLOW_PATH 0
#define PUSH_STEP_TURN_TO_PLAYER 1
#define PUSH_STEP_TALK 2
#define PUSH_STEP_WAIT_TALK_END 3
#define PUSH_STEP_TURN_TO_CAGE 4
#define PUSH_STEP_JUMP 5
#define PUSH_STEP_LAND 6
#define PUSH_STEP_PUSH 7
#define PUSH_STEP_WAIT_JINGLE 8
#define PUSH_STEP_JUMP_OFF 9
#define PUSH_STEP_WAIT_BASKET_GONE 10

/* daMky_c::mSubState in St_KeepAway_Main. */
#define KEEP_STEP_FLEE 0
#define KEEP_STEP_APPROACH 1
#define KEEP_STEP_STAND 2

/* daMky_c::mSubState in St_ThiefEaten_Main. */
#define THIEF_EATEN_STEP_WAIT_IN_MOUTH 0
#define THIEF_EATEN_STEP_MESSAGE 1
#define THIEF_EATEN_STEP_WAIT_TALK_END 2
#define THIEF_EATEN_STEP_WAIT_SPAT 3

/* daMky_c::mSubState in St_StarEaten_Main. */
#define STAR_EATEN_STEP_WAIT_IN_MOUTH 0
#define STAR_EATEN_STEP_ASK 1
#define STAR_EATEN_STEP_WAIT_ANSWER 2
#define STAR_EATEN_STEP_WAIT_ASK_AGAIN 3

/* daMky_c::mSubState in St_StarGrabbed_Main. */
#define STAR_GRAB_STEP_ASK 0
#define STAR_GRAB_STEP_WAIT_ANSWER 1
#define STAR_GRAB_STEP_WAIT_ASK_AGAIN 2

/* daMky_c::mSubState in St_ThiefGrabbed_Main. */
#define THIEF_GRAB_STEP_TAKE_CAP 0
#define THIEF_GRAB_STEP_MESSAGE 1
#define THIEF_GRAB_STEP_WAIT_TALK_END 2
#define THIEF_GRAB_STEP_RELEASED 3
#define THIEF_GRAB_STEP_TOGGLE_CAP 4
#define THIEF_GRAB_STEP_WAIT_LET_GO 5

/* sMkyStates indices: the state ChangeState takes. */
#define STATE_FOLLOW 0
#define STATE_KEEP_AWAY 1
#define STATE_JUMP 2
#define STATE_THIEF_GRABBED 3
#define STATE_STAR_GRABBED 4
#define STATE_THIEF_EATEN 5
#define STATE_STAR_EATEN 6
#define STATE_LEAVE_MOUTH 7
#define STATE_PUSH_CAGE 8
#define STATE_WAIT 9
#define STATE_FLEE 10


/* dActor_c::mFlags bits, after the bit table in include/dActor_c.h. */
#define MFLAG_YOSHI_MOUTH_A 0x20000
#define MFLAG_YOSHI_MOUTH_B 0x40000


/* Actor ids, from symbols/actor_debug_names.tsv. */
#define ACTOR_HM_BASKET 103
#define ACTOR_PLAYER 191
#define ACTOR_MONKEY_THIEF 267
#define ACTOR_MONKEY_STAR 268
#define ACTOR_OBJ_MARIO_CAP 269

/* The animation handles, declared here ahead of the members that read
 * them; defined at the bottom in retail __sinit order. */
extern AnimFile gMonkeyHoldAnimationFile;
extern AnimFile gMonkeyJumpStAnimationFile;
extern AnimFile gMonkeyJumpEdAnimationFile;
extern AnimFile gMonkeyRunAnimationFile;
extern AnimFile gMonkeyWait1AnimationFile; /* wait 1 */
extern AnimFile gMonkeyWait2AnimationFile;
extern AnimFile gMonkeyWait3AnimationFile;
extern AnimFile gMonkeyWait4AnimationFile;

/* The carry offsets, one per hold pose: UpdateModelAndCap picks one by
 * index. The table is defined at the bottom, in retail __sinit order. */
struct MkyOff {
    Vector3 offset;
    MkyOff(int, int, int, int);
    MkyOff(int, int, int);
    ~MkyOff();
};
typedef char MkyOff_size_must_be_0xc[sizeof(MkyOff) == 0xc ? 1 : -1];

extern MkyOff sMkyCarryOffsets[4];

/* Actor IDs 0xbf, 0x10b and 0x10c are PLAYER, UKIKI_THIEF and UKIKI_STAR.
 * dActor_c::mFlags bits 0x20000 and 0x40000 are the two yoshi-mouth states.
 * These int-returning predicates are what make the ROM materialize 0/1
 * before testing it. */
static inline int IsPlayerActor(dActor_c *actor) {
    return actor->actorID == ACTOR_PLAYER;
}

static inline int IsUkikiThief(dActor_c *actor) {
    return actor->actorID == ACTOR_MONKEY_THIEF;
}

static inline int IsUkikiStar(dActor_c *actor) {
    return actor->actorID == ACTOR_MONKEY_STAR;
}

static inline int IsBeingEaten(dActor_c *actor) {
    return (actor->mFlags & MFLAG_YOSHI_MOUTH_A) != 0;
}

static inline int IsInYoshiMouth(dActor_c *actor) {
    return (actor->mFlags & MFLAG_YOSHI_MOUTH_B) != 0;
}

static inline int IsFlagSet(dActor_c *actor, u32 flag) {
    return (actor->mFlags & flag) != 0;
}

static inline int IsPlayingAnim(daMky_c *mky, SharedFilePtr &animFile) {
    return mky->mAnmModel.file == animFile.filePtr;
}

/* ~daMky_c is the first virtual DECLARED in include/daMky_c.h and it is
 * defined here, out of line, so it is this class's key function: this TU owns
 * _ZTV7daMky_c, _ZTI7daMky_c and _ZTS7daMky_c.
 *
 * The body is empty on purpose.  The compiler writes the whole of both
 * variants from the class definition: the vptr store, then dExtAnmModel_c,
 * dExtShadowModel_c, dCcAc_c and dBgCh_Actr destroyed in reverse declaration order
 * (PathPtr is trivial and skipped), then ~dActor_c; D0 additionally inlines
 * all of that and tail-calls Memory::Deallocate. */
daMky_c::~daMky_c()
{
}

/* Vtable slot 18.  Two instructions: mov r0,#7; bx lr. */
s32 daMky_c::OnYoshiTryEat()
{
    return YOSHI_EAT_CARRY;
}

void daMky_c::ReturnToPerch() {

    extern dClipper gClipper;
    extern Matrix4x3 gViewMtx;
    struct Vector3 a, b, out, asr;

    if (DecIfAbove0_Byte(&this->mResetTimer))
        return;

    dBgCh_Lin rc;

    a.x = this->mPos.x;
    a.y = this->mPos.y;
    a.z = this->mPos.z;
    a.y = a.y + FX32_CONST(50);
    b.x = this->mPos.x;
    b.y = this->mPos.y;
    b.z = this->mPos.z;
    b.y = b.y - FX32_CONST(150);
    rc.SetObjAndLine(a, b, this);

    if (this->mPerchPos.y - this->mPos.y > FX32_CONST(150) || rc.DetectClsn()) {
        Vec3_Asr(&asr, &this->mPerchPos, MKY_POS_SHIFT);

        if (gClipper.TransformAndClip(gViewMtx, asr, FX32_CONST(31.25), out) > FX32_CONST(50000)) {
            this->mPos = this->mPerchPos;
            this->mSpawnPos = this->mPerchPos;
            this->mPrevPos = this->mPerchPos;
            UpdateModelAndCap();
            this->mResetTimer = MKY_RETURN_TO_PERCH_RESET_TIMER_FRAMES;
        }
    }
}
void daMky_c::PlayRunFootstepSound() {
    if (!IsPlayingAnim(this, gMonkeyRunAnimationFile))
        return;
    int v = (short)((unsigned int)this->mAnmModel.currFrame << 4 >> 16);
    if (v == MKY_RUN_STEP_FRAME_A || v == MKY_RUN_STEP_FRAME_B)
        PlayBank3SoundAt(NCS_SE_SCT_UKY_RUNNING, &this->mCamSpacePos);
}
void daMky_c::PlayIdleSounds() {
    int frame = (short)(((unsigned)(this->mAnmModel.currFrame << 4)) >> 16);

    if (IsPlayingAnim(this, gMonkeyWait1AnimationFile)) {
        if (frame == MKY_WAIT1_SCRATCH_FRAME_A || frame == MKY_WAIT1_SCRATCH_FRAME_B)
            PlayBank3SoundAt(NCS_SE_SCT_UKY_SCRATCH, &this->mCamSpacePos);
    } else if (IsPlayingAnim(this, gMonkeyWait2AnimationFile)) {
        if (frame == 1) {
            PlayBank3SoundAt(NCS_SE_SCT_KMO_JUMP, &this->mCamSpacePos);
            PlayBank3SoundAt(NCS_SE_SCT_UKY_VOICE1, &this->mCamSpacePos);
        }
    } else if (IsPlayingAnim(this, gMonkeyWait3AnimationFile)) {
        if (frame == MKY_WAIT3_VOICE_FRAME)
            PlayBank3SoundAt(NCS_SE_SCT_UKY_VOICE2, &this->mCamSpacePos);
    }
}
int daMky_c::CycleIdleAnimation() {
    extern void** sMonkeyIdleAnimFiles[];
    PlayIdleSounds();
    if (this->mAnmModel.WillHitFrame(0) != 0 || (!IsPlayingAnim(this, gMonkeyWait1AnimationFile) &&
                                                 !IsPlayingAnim(this, gMonkeyWait2AnimationFile) &&
                                                 !IsPlayingAnim(this, gMonkeyWait3AnimationFile) &&
                                                 !IsPlayingAnim(this, gMonkeyWait4AnimationFile))) {
        this->mAnmModel.SetAnim((BCA_File *)(sMonkeyIdleAnimFiles[this->mAnimIdx][1]), ANIM_LOOP, FX32_ONE, 0);
        {
            this->mAnmModel.speed = FX32_ONE;
            this->mAnimIdx++;
        }
        if (this->mAnimIdx >= MKY_ANIM_IDX_WRAP)
            this->mAnimIdx = 0;
        return 1;
    }
    return 0;
}
int daMky_c::FollowPath() {
    typedef short s16;

  struct Vector3 v;
  int d;
  s16 ang;
  int *p;
  int n;
  mPathPtr.GetNode(v, mPathNode);
  d = Vec3_HorzDist(&this->mPos, &v);
  ang = Vec3_HorzAngle(&this->mPos, &v);
  UpdateAngle(this->mAngle.y, ang, MKY_TURN_DIV, DEG(5.625));
  this->mPrevAngle.y = this->mAngle.y;
  if (d < this->mHorzSpeed) {
      n = mPathPtr.NumNodes();
      p = &mPathNode;
      n = n - 1;
      *p = *p + 1;
      if (mPathNode >= n)
          return 1;
  }
  return 0;
}
int daMky_c::HandleContact() {
    daPly_c *player;

    if (IsBeingEaten(this) && this->mState != STATE_JUMP) {
        this->mPlayer = mEatingPlayer;
        if (IsUkikiThief(this))
            ChangeState(STATE_THIEF_EATEN);
        else if (IsUkikiStar(this))
            ChangeState(STATE_STAR_EATEN);
        return 1;
    }

    if (this->mdCcAc_c.otherOwner == 0)
        return 0;

    if ((this->mdCcAc_c.hitFlags & DCC_FIRE) && this->mState != STATE_JUMP) {
        this->mPlayer = this->ClosestPlayer();
        this->mPrevState = this->mState;
        ChangeState(STATE_JUMP);
        return 1;
    }

    player = (daPly_c *)dActor_c::FindWithID(this->mdCcAc_c.otherOwner);
    if (player == 0 || !IsPlayerActor(player))
        return 0;

    if (player->mIsUnderwater != 0)
        return 0;
    if (player->mIsMetal != 0)
        return 0;
    if (player->mIsVanish != 0)
        return 0;
    if (player->mHasWings != 0)
        return 0;

    if (this->mdCcAc_c.hitFlags & DCC_GRAB) {
        if (player->TryGrab(*this)) {
            this->mPlayer = player;
            if (IsUkikiThief(this))
                ChangeState(STATE_THIEF_GRABBED);
            else if (IsUkikiStar(this))
                ChangeState(STATE_STAR_GRABBED);
        }
    }
    return 1;
}
int daMky_c::UpdateSafePos() {
    if (this->mWithMeshClsn.IsOnGround() != 0) {
        dBgCh_Gnd rg;
        Vector3 v;
        int y, z, x, s;
        y = this->mPos.y;
        z = this->mPos.z;
        x = this->mPos.x;
        s = y + FX32_CONST(30);
        v.x = x;
        v.y = s;
        v.z = z;
        rg.SetObjAndPos(v, this);
        if (rg.DetectClsnSlot0() == 0 || this->mPos.y - rg.clsnY > FX32_CONST(2)) {
            this->mPos = this->mSpawnPos;
            return 1;
        }
        this->mSpawnPos = this->mPos;
    }
    return 0;
}
int daMky_c::RevertOffLedge() {

#define ABS(x) ((x) < 0 ? -(x) : (x))
    if (this->mWithMeshClsn.IsOnGround() != 0) {
        dBgCh_Gnd rg;
        Vector3 pos;
        {
            int y = this->mPos.y;
            int z = this->mPos.z;
            int x = this->mPos.x;
            int y2 = y + FX32_CONST(30);
            pos.x = x;
            pos.y = y2;
            pos.z = z;
        }
        rg.SetObjAndPos(pos, this);
        if (rg.DetectClsn() == 0 || ABS(rg.clsnY - this->mPos.y) > FX32_ONE) {
            this->mHorzSpeed = 0;
            this->mPos.x = this->mPrevPos.x;
            this->mPos.y = this->mPrevPos.y;
            this->mPos.z = this->mPrevPos.z;
            return 1;
        }
    }
    return 0;
}
void daMky_c::UpdateFloorAndWalls(dBgCh_Actr *w) {
    if (IsFlagSet(this, ACTOR_FLAG_CARRIED))
        return;
    if (IsUkikiThief(this) && this->mState != STATE_WAIT)
        dBgCh_Actr_UpdateContinuousNoLava_Veneer(&this->mWithMeshClsn);
    else
        dBgCh_Actr_UpdateContinuous_Veneer(&this->mWithMeshClsn);
    if (w->IsOnGround() != 0) {
        Vector3 n;
        w->GetFloorResult()->surface.CopyNormalTo(n);
        if (n.y != 0) {
            int s = FX_MUL(n.x, this->mSpeed.x) + FX_MUL(n.z, this->mSpeed.z);
            this->mSpeed.y = -(FX_Div(s, n.y) + FX32_CONST(8));
        }
    }
    if (w->IsOnWall() != 0) {
        Vector3 wn;
        w->GetWallResult()->surface.CopyNormalTo(wn);
    }
}
void daMky_c::UpdateModelAndCap() {
    int idx;
    Matrix4x3 *res;
    dActor_c* obj;
    unsigned int id;
    Vector3s rot;
    Vector3 trans;

    if (IsFlagSet(this, ACTOR_FLAG_HELD) && this->mPlayer && this->mPlayer->mCarryMatrix) {
        idx = 0;
        if (this->mPlayer->IsFrontSliding() || this->mPlayer->LostGrabbedObject()) {
            idx = 1;
        }
        if (this->mPlayer->param1 == PLAYER_CHAR_WARIO) {
            idx = (idx + MKY_CARRY_WARIO_ROWS) & MKY_CARRY_INDEX_MASK;
        }
        res = UpdateCarry(*this->mPlayer, sMkyCarryOffsets[idx].offset);
        mAnmModel.mat4x3 = *res;
    } else {
        Matrix4x3_FromRotationY(&this->mAnmModel.mat4x3, this->mAngle.y);
        this->mAnmModel.mat4x3.t.x = this->mPos.x >> 3;
        this->mAnmModel.mat4x3.t.y = this->mPos.y >> 3;
        this->mAnmModel.mat4x3.t.z = this->mPos.z >> 3;
    }

    if (!IsInYoshiMouth(this)) {
        DropShadowRadHeight(this->mShadowModel, this->mAnmModel.mat4x3, FX32_CONST(90), FX32_CONST(400), MKY_SHADOW_ALPHA);
    }

    id = this->mCapUniqueID;
    if (id == 0)
        return;

    obj = dActor_c::FindWithID(id);

    trans = Vector3(FX32_CONST(0.625), 0, -FX32_CONST(2.9375));
    rot.x = MKY_CAP_PITCH;
    rot.y = 0;
    rot.z = -FX32_CONST(4);

    MtxStack::copy(mAnmModel.mat4x3);
    MtxStack::concat(mAnmModel.data.transforms[MKY_HEAD_JOINT]);
    MtxStack::transM(trans);
    MtxStack::XYZrotM(rot.x, rot.y, rot.z);
    mCapMtx = MtxStack::get();

    obj->mCarryMatrix = &mCapMtx;
    obj->mPos.x = this->mPos.x;
    obj->mPos.y = this->mPos.y;
    obj->mPos.z = this->mPos.z;
}
/* State 10's tick. Steers mAngle.y toward HorzAngleToCPlayer() + 0x8000 -- the
 * heading away from the player -- at the 0x13000 EnterState10 armed, and hands
 * over to state 0 once mActionTimer runs out. */
int daMky_c::St_Flee_Main() {
    short ang = this->HorzAngleToCPlayer() + DEG(180);
    ApproachLinear(this->mAngle.y, ang, MKY_TURN_STEP_FAST);
    this->mPrevAngle.y = this->mAngle.y;
    if (DecIfAbove0_Byte(&this->mActionTimer) == 0)
        ChangeState(STATE_FOLLOW);
    this->mAnmModel.Advance();
    if (IsUkikiThief(this)) {
        this->UpdatePos(&this->mdCcAc_c);
        UpdateSafePos();
        UpdateFloorAndWalls(&this->mWithMeshClsn);
        HandleContact();
    } else {
        this->UpdatePos(&this->mdCcAc_c);
        UpdateFloorAndWalls(&this->mWithMeshClsn);
        HandleContact();
        RevertOffLedge();
    }
    this->mdCcAc_c.Clear();
    this->mdCcAc_c.Update();
    PlayRunFootstepSound();
    return 1;
}
int daMky_c::EnterState10(){
    mAnmModel.SetAnim((BCA_File *)gMonkeyRunAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    this->mAnmModel.speed = FX32_ONE;
    mHorzSpeed = FX32_CONST(19);
    mActionTimer = MKY_ENTER_STATE10_ACTION_TIMER_FRAMES;
    mState = STATE_FLEE;
    return 1;
}

/* State 9's tick. It never moves: EnterState9 zeroed mHorzSpeed and nothing here
 * restores it. It cycles the idle animations and waits for the one condition that
 * lets this Ukiki resume -- the star back within 0x514000 of mPerchPos (state 1),
 * the thief standing on plain collision again (state 0). */
int daMky_c::St_Wait_Main() {
    CycleIdleAnimation();
    this->mAnmModel.Advance();
    this->UpdatePos(&this->mdCcAc_c);
    UpdateFloorAndWalls(&this->mWithMeshClsn);
    HandleContact();
    this->mdCcAc_c.Clear();
    this->mdCcAc_c.Update();

    if (IsUkikiStar(this)) {
        if (Vec3_Dist(&this->mPerchPos, &this->mPos) < FX32_CONST(1300)) {
            if (this->mPos.y > this->mPerchPos.y - FX32_CONST(300)) {
                ChangeState(STATE_KEEP_AWAY);
            }
        }
    } else {
        if (this->mWithMeshClsn.IsOnGround()) {
            dBgPi res = *mWithMeshClsn.GetSphereResult();
            if (res.GetClsnID() == -1 || res.GetOwner() == 0) {
                ChangeState(STATE_FOLLOW);
            }
        }
    }
    return 1;
}
int daMky_c::EnterState9()
{
    mHorzSpeed = 0;
    mState = STATE_WAIT;
    return 1;
}

/* State 8's tick. Walks mPathPtr to UKIKI_CAGE (actor 0x67) and talks (message
 * 0xbd), then shoves the cage: mCagePushProgress climbs 0x400 a frame while the
 * cage carries mHorzSpeed 0x400 and then falls, and once the cage is gone the
 * Ukiki marks itself for destruction. */
int daMky_c::St_PushCage_Main() {

    dActor_c *cage = dActor_c::FindWithActorID(ACTOR_HM_BASKET, 0);
    daPly_c *player = this->ClosestPlayer();
    Vector3 v;
    v.x = FX32_CONST(0.594);
    v.y = MKY_PUSH_VEC_Y;
    v.z = MKY_PUSH_VEC_Z;

    switch (this->mSubState) {
    case PUSH_STEP_FOLLOW_PATH:
        if (FollowPath() != 0) {
            this->mAnmModel.SetAnim((BCA_File *)gMonkeyWait2AnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
            this->mAnmModel.speed = FX32_ONE;
            this->mHorzSpeed = 0;
            this->mSubState++;
        }
        PlayRunFootstepSound();
        break;
    case PUSH_STEP_TURN_TO_PLAYER:
        ApproachLinear(this->mAngle.y, Vec3_HorzAngle(&this->mPos, &player->mPos), DEG(4.21875));
        if (Vec3_Dist(&this->mPos, &player->mPos) < FX32_CONST(150)) {
            if (player->StartTalk(*this, 1) != 0) {
                {
                    this->mSubState++;
                }
            }
        }
        PlayIdleSounds();
        break;
    case PUSH_STEP_TALK: {
        Vector3 sp = this->mPos;
        sp.y += FX32_CONST(80);
        if (player->ShowMessage(*this, MKY_MSG_ST_PUSH_CAGE_MAIN, &sp, 1, 0) != 0) {
            this->mAnmModel.SetAnim((BCA_File *)gMonkeyWait3AnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
            this->mAnmModel.SetFlags(ANIM_LOOP);
            PlayBank3SoundAt(NCS_SE_SCT_UKY_VOICE0, &this->mCamSpacePos);
            this->mSubState++;
        }
        break;
    }
    case PUSH_STEP_WAIT_TALK_END:
        if (player->GetTalkState() == PLAYER_TALK_HELD) {
            player->HasFinishedTalking();
            this->mAnmModel.SetAnim((BCA_File *)gMonkeyRunAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
            this->mSubState++;
        }
        break;
    case PUSH_STEP_TURN_TO_CAGE:
        if (ApproachLinear(this->mAngle.y, MKY_CAGE_FACING_YAW, DEG(5.625)) != 0) {
            this->mAnmModel.SetAnim((BCA_File *)gMonkeyJumpStAnimationFile.filePtr, ANIM_PLAY_ONCE,
                                    FX32_ONE, 0);
            this->mPrevAngle.y = this->mAngle.y;
            this->mHorzSpeed = FX32_CONST(15);
            this->mSpeed.y = FX32_CONST(47);
            PlayBank3SoundAt(NCS_SE_SCT_KMO_JUMP, &this->mCamSpacePos);
            this->mSubState++;
        }
        break;
    case PUSH_STEP_JUMP:
        if (this->mWithMeshClsn.JustHitGround() != 0) {
            this->mAnmModel.SetAnim((BCA_File *)gMonkeyJumpEdAnimationFile.filePtr, ANIM_PLAY_ONCE,
                                    FX32_ONE, 0);
            this->mHorzSpeed = 0;
            this->mSubState++;
        }
        break;
    case PUSH_STEP_LAND:
        if (this->mAnmModel.Finished() != 0) {
            this->mAnmModel.SetAnim((BCA_File *)gMonkeyWait2AnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
            this->mAnmModel.speed = FX32_ONE;
            cage->mHorzSpeed = FX32_CONST(0.25);
            Sound::PlaySub(NCS_BGM_NAZO, SOUND_VOLUME_DUCKED, SOUND_VOLUME_MAX, FX32_CONST(21.4), 0);
            this->mActionTimer = MKY_ST_PUSH_CAGE_MAIN_ACTION_TIMER_FRAMES;
            this->mSubState++;
        }
        /* fallthrough */
    case PUSH_STEP_PUSH: {
        this->mCagePushProgress += MKY_CAGE_PUSH_STEP;
        if (this->mCagePushProgress > MKY_CAGE_PUSH_END) {
            {
                this->mSubState++;
            }
        }
    }
        /* fallthrough */
    case PUSH_STEP_WAIT_JINGLE:
        if (DecIfAbove0_Byte(&this->mActionTimer) == 0) {
            Sound::PlaySub(NCS_BGM_NAZO, SOUND_VOLUME_MAX, 0, FX32_CONST(21.4), 0);
            this->mSubState++;
        }
        break;
    case PUSH_STEP_JUMP_OFF:
        this->mAnmModel.SetAnim((BCA_File *)gMonkeyJumpStAnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE,
                                0);
        cage->mVertAccel = -FX32_CONST(2);
        cage->mTerminalVelocity = -FX32_CONST(60);
        this->mSubState++;
        break;
    case PUSH_STEP_WAIT_BASKET_GONE:
        if (dActor_c::FindWithActorID(ACTOR_HM_BASKET, 0) == 0) {
            MarkForDestruction();
        }
        break;
    default:
        break;
    }

    this->mAnmModel.Advance();
    UpdatePos(&this->mdCcAc_c);
    UpdateFloorAndWalls(&this->mWithMeshClsn);
    this->mdCcAc_c.Clear();
    return 1;
}
int daMky_c::EnterState8() {
    this->mAnmModel.SetAnim((BCA_File *)gMonkeyRunAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    this->mAnmModel.speed = FX32_ONE;
    this->mPathPtr.FromID(this->param1 & MKY_PATH_ID_MASK);
    mPathNode = 1;
    mSubState = PUSH_STEP_FOLLOW_PATH;
    this->mHorzSpeed = FX32_CONST(6);
    mState = STATE_PUSH_CAGE;
    return 1;
}

/* State 7's tick, reached only from the two in-mouth states. EnterState7 cleared
 * the 0x80000 flag, dropped mEatingPlayer and placed the Ukiki 0x4b000 in front of
 * the player, so this half only waits for the ground and then resumes. */
int daMky_c::St_LeaveMouth_Main() {
    dBgCh_Actr_UpdateContinuous_Veneer(&this->mWithMeshClsn);
    if (this->mWithMeshClsn.JustHitGround() || this->mWithMeshClsn.IsOnGround()) {
        this->mSpeed.y = 0;
        if (IsUkikiThief(this)) {
            dBgPi res = *mWithMeshClsn.GetSphereResult();
            if (res.GetClsnID() != MKY_NO_CLSN_ID)
                ChangeState(STATE_WAIT);
            else
                ChangeState(this->mPrevState);
        } else if (IsUkikiStar(this)) {
            if (Vec3_Dist(&this->mPerchPos, &this->mPos) < FX32_CONST(1300) &&
                this->mPos.y > this->mPerchPos.y - FX32_CONST(300)) {
                ChangeState(this->mPrevState);
            } else {
                ChangeState(STATE_WAIT);
            }
        }
    }

    this->mAnmModel.Advance();
    this->UpdatePos(&this->mdCcAc_c);
    HandleContact();
    this->mdCcAc_c.Clear();
    return 1;
}
int daMky_c::EnterState7()
{
    typedef unsigned char u8;
    typedef unsigned short u16;
    typedef short s16;
    int *pos;
    int *py;
    int *pz;
    struct Vector3 v;
    daPly_c *other;
    u16 ang;
    s16 s;
    int mul = FX32_CONST(75);
    mFlags &= ~ACTOR_FLAG_SPAT_OUT;
    this->mAnmModel.SetAnim((BCA_File *)gMonkeyJumpStAnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
    this->mHorzSpeed = FX32_CONST(10);
    this->mSpeed.y = 0;
    other = this->mPlayer;
    pos = &mPos.x;
    s = other->mAngle.y;
    this->mAngle.y = s;
    s = this->mAngle.y;
    py = &mPos.y;
    pz = &mPos.z;
    this->mPrevAngle.y = s;
    other = this->mPlayer;
    {
        int *op = &other->mPos.x;
        int t0 = op[0];
        mPos.x = t0;
        int t1 = op[1];
        this->mPos.y = t1;
        int t2 = op[2];
        this->mPos.z = t2;
    }
    ang = this->mAngle.y;
    s = FX_SinIdx(ang >> 4);
    *pos = (*pos) + FX_MUL(s, mul);
    *py = (*py) + FX32_CONST(80);
    ang = this->mAngle.y;
    s = FX_CosIdx(ang >> 4);
    *pz = (*pz) + FX_MUL(s, mul);
    other = this->mPlayer;
    {
        int oy = other->mPos.y;
        int oz = other->mPos.z;
        mul = oy + FX32_CONST(80);
        v.x = other->mPos.x;
        v.y = mul;
        v.z = oz;
    }
    this->DetectRaycastClsn(v, *reinterpret_cast<Vector3 *>(pos), 1);
    mEatingPlayer = 0;
    this->mPlayer = 0;
    this->mState = STATE_LEAVE_MOUTH;
    return 1;
}

/* State 6's tick -- the star Ukiki in Yoshi's mouth; HandleContact sends the star
 * here while IsBeingEaten. Message 0xc1 is a question: yes drops the Ukiki and
 * queues state 8, the cage. */
int daMky_c::St_StarEaten_Main() {
    extern u8 gMsgChoiceResult;
    if (IsInYoshiMouth(this))
        mPos = mPlayer->mPos;

    if (IsFlagSet(this, ACTOR_FLAG_SPAT_OUT)) {
        this->mPrevState = STATE_KEEP_AWAY;
        ChangeState(STATE_LEAVE_MOUTH);
        return 1;
    }

    switch (this->mSubState) {
    case STAR_EATEN_STEP_WAIT_IN_MOUTH: {
        if (IsInYoshiMouth(this)) {
            mPos = mPlayer->mPos;
            mSubState++;
        } else if (!IsBeingEaten(this) && !IsInYoshiMouth(this)) {
            /* Out of Yoshi altogether; the ROM re-tests the mouth bit. */
            mEatingPlayer = 0;
            ChangeState(this->mPrevState);
        }
        break;
    }
    case STAR_EATEN_STEP_ASK:
        if (Vec3_Dist(&this->mPerchPos, &this->mPos) < FX32_CONST(1300) &&
            this->mPos.y > this->mPerchPos.y - FX32_CONST(300)) {
            if (this->mPlayer->ShowMessage(*this, MKY_MSG_ST_STAR_EATEN_MAIN, 0, 0, 0) != 0) {
                PlayBank3SoundAt(NCS_SE_SCT_UKY_VOICE0, &this->mCamSpacePos);
                this->mSubState++;
            }
        }
        mPos = mPlayer->mPos;
        mActionTimer = MKY_ST_STAR_EATEN_MAIN_ACTION_TIMER_FRAMES;
        break;
    case STAR_EATEN_STEP_WAIT_ANSWER:
        if (this->mPlayer->GetTalkState() == PLAYER_TALK_NONE) {
            u8 g = gMsgChoiceResult;
            if (g == 1) {
                this->mPlayer->DropActor();
                this->mPrevState = STATE_PUSH_CAGE;
                ChangeState(STATE_LEAVE_MOUTH);
            } else if (g == MKY_CHOICE_DECLINE) {
                this->mSubState++;
            }
        }
        break;
    case STAR_EATEN_STEP_WAIT_ASK_AGAIN:
        if (DecIfAbove0_Byte(&this->mActionTimer) == 0) {
            this->mSubState = STAR_EATEN_STEP_ASK;
        }
        break;
    }
    return 1;
}
int daMky_c::EnterState6()
{
    this->mFlags &= ~ACTOR_FLAG_SPAT_OUT;
    if (Vec3_Dist(&this->mPerchPos, &this->mPos) < FX32_CONST(1300) && mPos.y > mPerchPos.y - FX32_CONST(300)) {
        mSubState = STAR_EATEN_STEP_WAIT_IN_MOUTH;
        this->SpawnSoundObj(1);
    } else {
        mSubState = STAR_EATEN_STEP_WAIT_ASK_AGAIN;
    }
    mHorzSpeed = 0;
    mActionTimer = MKY_ENTER_STATE6_ACTION_TIMER_FRAMES;
    this->mdCcAc_c.Clear();
    mPrevState = mState;
    mState = STATE_STAR_EATEN;
    return 1;
}

/* State 5's tick -- the thief in Yoshi's mouth; HandleContact sends the thief here
 * while IsBeingEaten. Message 0xc2 or 0xc3 depending on mHasSpawnedCap; on the way
 * out it respawns the cap with parameter 5 and queues state 10. */
int daMky_c::St_ThiefEaten_Main() {
    if (IsInYoshiMouth(this)) {
        int *p = &this->mPlayer->mPos.x;
        this->mPos.x = p[0];
        this->mPos.y = p[1];
        this->mPos.z = p[2];
    }

    switch (this->mSubState) {
    case THIEF_EATEN_STEP_WAIT_IN_MOUTH: {
        if (IsInYoshiMouth(this)) {
            if (this->mHasSpawnedCap != 0) {
                ::dActor_c *a = ::dActor_c::FindWithID(this->mCapUniqueID);
                a->mEatingPlayer = mPlayer;
                a->mFlags |= MFLAG_YOSHI_MOUTH_B;
            }
            this->mSubState++;
        } else if (!IsBeingEaten(this) && !IsInYoshiMouth(this)) {
            /* Out of Yoshi altogether; the ROM re-tests the mouth bit. */
            mEatingPlayer = 0;
            ChangeState(this->mPrevState);
        }
        break;
    }
    case THIEF_EATEN_STEP_MESSAGE: {
        s16 msg = (this->mHasSpawnedCap != 0) ? MKY_MSG_EATEN_CAP_SPAWNED : MKY_MSG_EATEN_NO_CAP;
        if (this->mPlayer->ShowMessage(*this, msg, 0, 0, 0) != 0) {
            PlayBank3SoundAt(NCS_SE_SCT_UKY_VOICE0, &this->mCamSpacePos);
            this->mSubState++;
        }
        if (IsFlagSet(this, ACTOR_FLAG_SPAT_OUT))
            ChangeState(STATE_LEAVE_MOUTH);
        break;
    }
    case THIEF_EATEN_STEP_WAIT_TALK_END:
        if (this->mPlayer->GetTalkState() == PLAYER_TALK_NONE) {
            this->mPlayer->DropActor();
            this->mSubState++;
        }
        break;
    case THIEF_EATEN_STEP_WAIT_SPAT: {
        if (IsFlagSet(this, ACTOR_FLAG_SPAT_OUT)) {
            if (this->mHasSpawnedCap != 0) {
                Spawn(ACTOR_OBJ_MARIO_CAP, (this->mCapPlayerNo << 8) | MKY_CAP_TYPE_SLIDE_TIMED, this->mPlayer->mPos, 0, this->mAreaId,
                      -1);
                ((fBase_c *)::dActor_c::FindWithID(this->mCapUniqueID))->MarkForDestruction();
                this->mCapUniqueID = 0;
                this->mHasSpawnedCap = 0;
                this->mPrevState = STATE_FLEE;
            }
            ChangeState(STATE_LEAVE_MOUTH);
        }
        break;
    }
    }

    return 1;
}
int daMky_c::EnterState5() {
    this->mFlags &= ~ACTOR_FLAG_SPAT_OUT;
    mSubState = THIEF_EATEN_STEP_WAIT_IN_MOUTH;
    this->mHorzSpeed = 0;
    this->mdCcAc_c.Clear();
    this->mWithMeshClsn.ClearGroundFlag();
    mPrevState = mState;
    mState = STATE_THIEF_EATEN;
    return 1;
}

/* State 4's tick -- the star Ukiki held by the player; HandleContact sends the star
 * here when TryGrab succeeds. Message 0xc0 is a question: yes starts state 8, no
 * re-asks after mActionTimer. Being let go sends it to state 1 or state 9. */
int daMky_c::St_StarGrabbed_Main() {

    extern dCamera_c *gCamera;
    extern unsigned char gMsgChoiceResult;

    this->mAngle.y = this->mPlayer->mAngle.y;
    this->mPrevAngle.y = this->mAngle.y;

    if (!IsFlagSet(this, ACTOR_FLAG_HELD) || IsFlagSet(this, ACTOR_FLAG_DROPPED)) {
        daPly_c *other = this->mPlayer;
        Vector3 v;
        int oy = other->mPos.y;
        int oz = other->mPos.z;
        int vy = oy + FX32_CONST(50);
        v.x = other->mPos.x;
        v.y = vy;
        v.z = oz;
        this->DetectRaycastClsn(v, this->mPos, 1);

        if (Vec3_Dist(&this->mPerchPos, &this->mPos) < FX32_CONST(1300) &&
            this->mPos.y > this->mPerchPos.y - FX32_CONST(300)) {
            ChangeState(STATE_KEEP_AWAY);
        } else {
            ChangeState(STATE_WAIT);
        }
        this->mPlayer = 0;
        return 1;
    }

    switch (this->mSubState) {
    case STAR_GRAB_STEP_ASK:
        if (Vec3_Dist(&this->mPerchPos, &this->mPos) < FX32_CONST(1300) &&
            this->mPos.y > this->mPerchPos.y - FX32_CONST(300)) {
            if (this->mPlayer->StartTalk(*this, 1) != 0) {
                Vector3 camPos;
                {
                    Vector3 *src = &gCamera->pos;
                    camPos.x = src->x;
                    camPos.y = src->y;
                    camPos.z = src->z;
                }
                short ang = Vec3_HorzAngle(&camPos, &this->mPlayer->mPos);
                {
                    Vector3 *op = &this->mPlayer->mPos;
                    MtxStack::transS(op->x, op->y, op->z);
                }
                MtxStack::YrotM(ang);
                MtxStack::transM(0, 0, -FX32_CONST(100));

                Vector3 msgPos;
                msgPos.x = MtxStack::get().t.x;
                msgPos.y = MtxStack::get().t.y;
                msgPos.z = MtxStack::get().t.z;
                msgPos.y = this->mPos.y + FX32_CONST(100);

                if (this->mPlayer->ShowMessage(*this, MKY_MSG_ST_STAR_GRABBED_MAIN, &msgPos, 0, MKY_TALK_CAMERA_FLAG_3) != 0) {
                    PlayBank3SoundAt(NCS_SE_SCT_UKY_VOICE0, &this->mCamSpacePos);
                    this->mSubState++;
                }
            }
        }
        this->mActionTimer = MKY_ST_STAR_GRABBED_MAIN_ACTION_TIMER_FRAMES;
        break;
    case STAR_GRAB_STEP_WAIT_ANSWER:
        if (this->mPlayer->GetTalkState() == PLAYER_TALK_NONE) {
            unsigned char g = gMsgChoiceResult;
            if (g == 1) {
                this->mPlayer->DropActor();
                ChangeState(STATE_PUSH_CAGE);
            } else if (g == MKY_CHOICE_DECLINE) {
                this->mSubState++;
            }
        }
        break;
    case STAR_GRAB_STEP_WAIT_ASK_AGAIN:
        if (DecIfAbove0_Byte(&this->mActionTimer) == 0)
            this->mSubState = STAR_GRAB_STEP_ASK;
        break;
    }

    this->mAnmModel.Advance();
    this->mdCcAc_c.Clear();
    return 1;
}
int daMky_c::EnterState4(){
    this->mAnmModel.SetAnim((BCA_File *)gMonkeyHoldAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    this->mAnmModel.speed = FX32_ONE;
    if (Vec3_Dist(&this->mPerchPos, &this->mPos) < FX32_CONST(1300) &&
        this->mPos.y > mPerchPos.y - FX32_CONST(300)) {
        mSubState = STAR_GRAB_STEP_ASK;
        this->SpawnSoundObj(1);
    } else {
        mSubState = STAR_GRAB_STEP_WAIT_ASK_AGAIN;
    }
    mActionTimer = MKY_ENTER_STATE4_ACTION_TIMER_FRAMES;
    mState = STATE_STAR_GRABBED;
    return 1;
}

/* State 3's tick -- the thief held by the player; HandleContact sends the thief here
 * when TryGrab succeeds. With mHasSpawnedCap set it takes the cap (SaveData::
 * PlayerLoseCap or the player's mHasNoCap, plus the 0x10d cap actor); with it clear
 * it hands the cap back and flees into state 10. */
int daMky_c::St_ThiefGrabbed_Main() {
    typedef short s16;
    typedef signed char s8;
    typedef unsigned char u8;
    typedef unsigned int u32;
    typedef int s32;


    /* The arm9 symbols.txt row spells this Vector3_16 (not Vector3s) — a wrong mangling here left the reloc BLIND and broke mwldarm. */

    extern dCamera_c *gCamera;
    int msg;
    s16 a = this->mPlayer->mAngle.y;
    this->mAngle.y = a;
    this->mPrevAngle.y = this->mAngle.y;

    switch (this->mSubState) {
    case THIEF_GRAB_STEP_TAKE_CAP:
        if (this->mHasSpawnedCap != 0) {
            {
                daPly_c *p = this->mPlayer;
                int t = (p->mCharacter == p->param1);
                t = (t != 0);
                this->mPlayerWasOwnCharacter = t;
            }
            if (this->mPlayerWasOwnCharacter == 0) {
                daPly_c *p = this->mPlayer;
                p->mHasNoCap = 1;
            } else {
                SaveData::PlayerLoseCap();
            }
            {
                daPly_c *p = this->mPlayer;
                void *spawned;
                this->mCapPlayerNo = p->param1;
                msg = this->mAreaId;
                spawned = Spawn(ACTOR_OBJ_MARIO_CAP, (this->mCapPlayerNo << 8) | MKY_CAP_TYPE_TOUCH_WAIT, this->mPos, 0, msg, -1);
                this->mCapUniqueID = ((dActor_c *)spawned)->uniqueID;
            }
        } else {
            if (this->mPlayerWasOwnCharacter != 0)
                Sound_PlayBank2_2D(NCS_SE_SYS_SMALL_HAPPY);
        }
        this->mSubState++;
        /* fall through */
    case THIEF_GRAB_STEP_MESSAGE: {
        s16 ang;
        Vector3 camPos;
        Vector3 msgPos;
        {
            u8 fl = this->mHasSpawnedCap;
            msg = fl ? MKY_MSG_GRAB_CAP_SPAWNED : MKY_MSG_GRAB_NO_CAP;
            dCamera_c *camBase = gCamera;
            Vector3 *src = &camBase->pos;
            camPos.x = src->x;
            camPos.y = src->y;
            camPos.z = src->z;
            ang = Vec3_HorzAngle(&camPos, &this->mPlayer->mPos);
        }
        {
            int *op = &this->mPlayer->mPos.x;
            MtxStack::transS(op[0], op[1], op[2]);
        }
        MtxStack::YrotM(ang);
        MtxStack::transM(0, 0, -FX32_CONST(100));
        {
            int msgArg = (msg << 16) >> 16;
            int my = MtxStack::get().t.y;
            int mx = MtxStack::get().t.x;
            int mz = MtxStack::get().t.z;
            msgPos.x = mx;
            msgPos.y = my;
            msgPos.z = mz;
            msgPos.y = this->mPos.y + FX32_CONST(100);
            if (this->mPlayer->ShowMessage(*this, msgArg, &msgPos, 0, MKY_TALK_CAMERA_FLAG_3) != 0) {
                PlayBank3SoundAt(NCS_SE_SCT_UKY_VOICE0, &this->mCamSpacePos);
                this->mSubState++;
            }
        }
        break;
    }
    case THIEF_GRAB_STEP_WAIT_TALK_END:
        if (this->mPlayer->GetTalkState() == PLAYER_TALK_NONE) {
            if (this->mHasSpawnedCap != 0) {
                this->mFlags &= ~ACTOR_FLAG_NOT_THROWABLE;
                this->mPlayer->DropActor();
                this->mFlags |= ACTOR_FLAG_NOT_THROWABLE;
            } else {
                this->mPlayer->DropActor();
            }
            this->mSubState++;
        }
        break;
    case THIEF_GRAB_STEP_RELEASED: {
        if (!IsFlagSet(this, ACTOR_FLAG_HELD)) {
            if (this->mHasSpawnedCap != 0) {
                if (this->mPlayerWasOwnCharacter == 0) {
                    daPly_c *p = this->mPlayer;
                    p->SetNewHatCharacter(p->mCharacter, 0, 0);
                }
                this->mPrevState = STATE_KEEP_AWAY;
                ChangeState(STATE_JUMP);
            } else {
                dActor_c *act = dActor_c::FindWithID(this->mCapUniqueID);
                act->mCarryMatrix = 0;
                {
                    int *src = &this->mPlayer->mPos.x;
                    act->mPos.x = src[0];
                    act->mPos.y = src[1];
                    act->mPos.z = src[2];
                }
                this->mCapUniqueID = 0;
                ChangeState(STATE_FLEE);
            }
            this->mPlayer = 0;
        }
        break;
    }
    case THIEF_GRAB_STEP_TOGGLE_CAP: {
        daPly_c *p = this->mPlayer;
        if (p->mIsMetal == 0 &&
            p->mIsVanish == 0 &&
            p->mHasWings == 0) {
            this->mSubState = THIEF_GRAB_STEP_TAKE_CAP;
            this->mHasSpawnedCap ^= 1;
            break;
        }
        /* fall through */
    }
    case THIEF_GRAB_STEP_WAIT_LET_GO:
        if (!IsFlagSet(this, ACTOR_FLAG_HELD) || IsFlagSet(this, ACTOR_FLAG_DROPPED)) {
            ChangeState(STATE_FLEE);
            this->mPlayer = 0;
        }
        break;
    default:
        break;
    }

    this->mAnmModel.Advance();
    this->mdCcAc_c.Clear();
    return 1;
}
int daMky_c::EnterState3()
{
    this->mAnmModel.SetAnim((BCA_File *)gMonkeyHoldAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    this->mAnmModel.speed = FX32_ONE;
    if (mHasSpawnedCap == 0 && SaveData::HasPlayerLostCap()) {
        mSubState = THIEF_GRAB_STEP_WAIT_LET_GO;
    } else {
        daPly_c *p = this->mPlayer;
        if (p->mIsMetal != 0 ||
            p->mIsVanish != 0 ||
            p->mHasWings != 0) {
            mSubState = THIEF_GRAB_STEP_TOGGLE_CAP;
        } else {
            mSubState = THIEF_GRAB_STEP_TAKE_CAP;
            this->mHasSpawnedCap ^= 1;
        }
    }
    mState = STATE_THIEF_GRABBED;
    return 1;
}

/* State 2's tick. EnterState2 set the jump-start animation, the launch speeds and
 * the limited-movement flag; this waits for JustHitGround, then clears that flag,
 * returns to the run animation and resumes mPrevState. */
int daMky_c::St_Jump_Main() {
    this->mAnmModel.Advance();
    this->UpdatePos(&this->mdCcAc_c);
    UpdateFloorAndWalls(&this->mWithMeshClsn);
    if (this->mWithMeshClsn.JustHitGround() != 0) {
        this->mWithMeshClsn.ClearLimMovFlag();
        this->mAnmModel.SetAnim((BCA_File *)gMonkeyRunAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
        this->mAnmModel.speed = FX32_ONE;
        this->mSpawnPos = this->mPos;
        ChangeState(this->mPrevState);
    }
    this->mdCcAc_c.Clear();
    HandleContact();
    return 1;
}
int daMky_c::EnterState2() {
    typedef short s16;

    daPly_c *p;

    p = this->mPlayer;
    if (p == 0)
        p = this->ClosestPlayer();

    if (IsUkikiThief(this)) {
        this->mAngle.y = Vec3_HorzAngle(&this->mPos, &this->mPerchPos);
    } else if (Vec3_Dist(&this->mPerchPos, &this->mPos) < FX32_CONST(1300) &&
               this->mPos.y > this->mPerchPos.y - FX32_CONST(300)) {
        this->mAngle.y = Vec3_HorzAngle(&this->mPos, &p->mPos);
    } else {
        this->mAngle.y = Vec3_HorzAngle(&this->mPos, &this->mPerchPos);
    }

    this->mPrevAngle.y = this->mAngle.y;
    this->mHorzSpeed = FX32_CONST(13);
    this->mSpeed.y = IsUkikiThief(this) ? FX32_CONST(35) : FX32_CONST(30);

    this->mWithMeshClsn.SetLimMovFlag();
    this->mAnmModel.SetAnim((BCA_File *)gMonkeyJumpStAnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
    PlayBank3SoundAt(NCS_SE_SCT_UKY_VOICE0, &this->mCamSpacePos);
    PlayBank3SoundAt(NCS_SE_SCT_KMO_JUMP, &this->mCamSpacePos);
    this->mState = STATE_JUMP;
    return 1;
}

/* State 1's tick. Holds the player at arm's length through three substates: 0 runs
 * away (the player's heading + 0x8000) at 0x13000 inside 0x190000, 1 closes again at
 * 0xc000 beyond 0x258000, 2 stands still in between. Cornered on a wall within
 * 0x12c000 of a fast or airborne player, it jumps (state 2). */
int daMky_c::St_KeepAway_Main() {
    typedef short s16;

    daPly_c *p;
    fx32 dist;
    s16 angle;
    int onWall;

    p = this->mPlayer;
    if (p == 0)
        p = this->ClosestPlayer();

    dist = Vec3_Dist(&this->mPos, &p->mPos);

    if ((IsUkikiStar(this) && Vec3_Dist(&this->mPerchPos, &p->mPos) > FX32_CONST(1300)) ||
        p->mPos.y < this->mPerchPos.y - FX32_CONST(300)) {
        this->mSubState = KEEP_STEP_STAND;
    }

    switch (this->mSubState) {
    case KEEP_STEP_FLEE:
        angle = Vec3_HorzAngle(&this->mPos, &p->mPos) + DEG(180);
        this->mHorzSpeed = FX32_CONST(19);
        if (dist >= FX32_CONST(500))
            this->mSubState = KEEP_STEP_STAND;
        break;
    case KEEP_STEP_APPROACH:
        angle = Vec3_HorzAngle(&this->mPos, &p->mPos);
        this->mHorzSpeed = FX32_CONST(12);
        if (dist < FX32_CONST(400))
            this->mSubState = KEEP_STEP_FLEE;
        else if (dist < FX32_CONST(500))
            this->mSubState = KEEP_STEP_STAND;
        break;
    case KEEP_STEP_STAND:
        angle = Vec3_HorzAngle(&this->mPos, &p->mPos);
        this->mHorzSpeed = 0;
        if (dist < FX32_CONST(400))
            this->mSubState = KEEP_STEP_FLEE;
        else if (dist >= FX32_CONST(600))
            this->mSubState = KEEP_STEP_APPROACH;
        break;
    }

    ApproachLinear(this->mAngle.y, angle, MKY_TURN_STEP_FAST);
    this->mPrevAngle.y = this->mAngle.y;
    if (this->mHorzSpeed != 0)
        this->mAnmModel.SetAnim((BCA_File *)gMonkeyRunAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    else
        CycleIdleAnimation();

    this->mAnmModel.Advance();

    if (IsUkikiThief(this)) {
        UpdatePos(&this->mdCcAc_c);
        onWall = (UpdateSafePos() | this->mWithMeshClsn.IsOnWall()) != 0;
        UpdateFloorAndWalls(&this->mWithMeshClsn);
        HandleContact();
    } else {
        UpdatePos(&this->mdCcAc_c);
        UpdateFloorAndWalls(&this->mWithMeshClsn);
        HandleContact();
        onWall = (RevertOffLedge() | this->mWithMeshClsn.IsOnWall()) != 0;
    }

    if (this->mState == STATE_KEEP_AWAY && onWall && dist < FX32_CONST(300)) {
        if (p->mHorzSpeed > FX32_CONST(9) || p->IsInAir() != 0) {
            this->mPrevState = STATE_KEEP_AWAY;
            ChangeState(STATE_JUMP);
        }
    }

    this->mdCcAc_c.Clear();
    if (this->mState == STATE_KEEP_AWAY)
        this->mdCcAc_c.Update();
    PlayRunFootstepSound();
    return 1;
}
int daMky_c::EnterState1(){
    mSubState = KEEP_STEP_FLEE;
    mState = STATE_KEEP_AWAY;
    return 1;
}

/* State 0's tick -- the thief's resting behaviour. It always turns toward the
 * closest player, walks at 0xc000 past 0x15e000 and stops to idle inside 0xfa000. */
int daMky_c::St_Follow_Main() {
    typedef short s16;
    int dist = this->DistToCPlayer();
    if (dist > FX32_CONST(350)) {
        this->mHorzSpeed = FX32_CONST(12);
        this->mAnmModel.SetAnim((BCA_File *)gMonkeyRunAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    } else if (dist <= FX32_CONST(250)) {
        this->mHorzSpeed = 0;
        CycleIdleAnimation();
    }
    ApproachLinear(this->mAngle.y, this->HorzAngleToCPlayer(), MKY_TURN_STEP_SLOW);
    this->mPrevAngle.y = this->mAngle.y;
    this->mAnmModel.speed = FX32_ONE;
    this->mAnmModel.Advance();
    if (IsUkikiThief(this)) {
        this->UpdatePos(&this->mdCcAc_c);
        UpdateSafePos();
        UpdateFloorAndWalls(&this->mWithMeshClsn);
        HandleContact();
    } else {
        this->UpdatePos(&this->mdCcAc_c);
        UpdateFloorAndWalls(&this->mWithMeshClsn);
        HandleContact();
        RevertOffLedge();
    }
    this->mdCcAc_c.Clear();
    this->mdCcAc_c.Update();
    PlayRunFootstepSound();
    return 1;
}
int daMky_c::EnterState0()
{
    mState = STATE_FOLLOW;
    return 1;
}

void daMky_c::CallStateUpdate() {
    (this->*mStateDesc->update)();
}
void daMky_c::CallStateEnter() {
    (this->*mStateDesc->enter)();
}
void daMky_c::ChangeState(int idx) {
    extern StateFunctions sMkyStates[];

    this->mStateDesc = &sMkyStates[idx];
    CallStateEnter();
}
extern ModelFile gMonkeyModelFile;

/* File-scope extern "C" for the six virtuals below. A block-scope extern
 * inside a daMky_c method gets C++ linkage and the reference mangles a
 * second time, so these callees are declared here. The daMky_c methods
 * above are members of this class and are not redeclared. */
extern "C" {

extern ModelFile gMarioCapModelFile;
extern ModelFile gLuigiCapModelFile;
extern ModelFile gWarioCapModelFile;
extern SharedFilePtr *sMonkeyAnimFiles[10];
}

/* Vtable slot 3.  Releases the four shared files the class holds plus its
 * ten-entry table; it never touches `this`, which is why the legacy C form
 * could declare itself nullary and still reproduce. */
s32 daMky_c::CleanupResources()
{
    int i;
    gMarioCapModelFile.Release();
    gLuigiCapModelFile.Release();
    gWarioCapModelFile.Release();
    gMonkeyModelFile.Release();
    for (i = 0; i < MKY_NUM_MONKEY_ANIM_FILES; i++)
        sMonkeyAnimFiles[i]->Release();
    return 1;
}

/* Vtable slot 12.  The ROM body is one `bx lr`: the override exists only to
 * occupy the slot. */
void daMky_c::OnPendingDestroy()
{
}

/* Vtable slot 9. */
s32 daMky_c::Render()
{
    if (IsInYoshiMouth(this))
        return 1;
    mAnmModel.dExtSimpleModel_c::Render(0);
    return 1;
}

/* Vtable slot 6. */
s32 daMky_c::Behavior()
{
    if (IsTooFarAwayFromPlayer(FX32_CONST(1500)) != 0 && mState != STATE_PUSH_CAGE) {
        if (IsUkikiThief(this) && mHasSpawnedCap == 0 && SaveData::HasPlayerLostCap() != 0) {
            daPly_c *pl = ClosestPlayer();
            unsigned cp = pl->param1;
            if (cp < MKY_NUM_PLAYABLE_CAP_OWNERS) {
                dActor_c *spawned;
                mCapPlayerNo = cp;
                spawned = Spawn(ACTOR_OBJ_MARIO_CAP, (mCapPlayerNo << 8) | MKY_CAP_TYPE_TOUCH_WAIT, mPos, 0, mAreaId, -1);
                mCapUniqueID = spawned->uniqueID;
                mHasSpawnedCap = 1;
                ChangeState(STATE_KEEP_AWAY);
            }
        }
        ReturnToPerch();
    } else {
        CallStateUpdate();
        mAnmModel.UpdateVerts();
        UpdateModelAndCap();
    }
    return 1;
}

/* Vtable slot 0. */
s32 daMky_c::InitResources()
{
    int i;

    dExtSimpleModel_c::LoadFile(gMarioCapModelFile);
    dExtSimpleModel_c::LoadFile(gLuigiCapModelFile);
    dExtSimpleModel_c::LoadFile(gWarioCapModelFile);
    mAnmModel.SetFile(dExtSimpleModel_c::LoadFile(gMonkeyModelFile), 1, 1);
    for (i = 0; i < MKY_NUM_MONKEY_ANIM_FILES; i++)
        dExtFrameCtrl_c::LoadFile(*sMonkeyAnimFiles[i]);
    if (mShadowModel.InitCylinder() == 0)
        return 0;
    mAnmModel.SetAnim((BCA_File *)gMonkeyWait1AnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    mAnmModel.speed = FX32_ONE;
    mdCcAc_c.Init(this, FX32_CONST(40), FX32_CONST(100), DCC_CHAR_PROJECTILE | DCC_PLAYER_INTERACT, DCC_GRAB | DCC_YOSHI_TONGUE | DCC_FIRE);
    mWithMeshClsn.Init(this, FX32_CONST(50), FX32_CONST(50), 0, 0);
    mVertAccel = -FX32_CONST(2);
    mTerminalVelocity = -FX32_CONST(60);
    mPerchPos = mPos;
    mPerchPos.y += FX32_CONST(100);
    mSpawnPos = mPos;
    mScale.x = FX32_ONE;
    mScale.y = FX32_ONE;
    mScale.z = FX32_ONE;
    mPlayer = 0;
    mCapUniqueID = 0;
    mResetTimer = MKY_INIT_RESOURCES_RESET_TIMER_FRAMES;
    if (IsUkikiThief(this)) {
        if (SaveData::HasPlayerLostCap() != 0) {
            daPly_c *player = ClosestPlayer();
            if (player->param1 < PLAYER_CHAR_YOSHI) {
                dActor_c *spawned;
                mCapPlayerNo = player->param1;
                spawned = Spawn(ACTOR_OBJ_MARIO_CAP, (mCapPlayerNo << 8) | MKY_CAP_TYPE_TOUCH_WAIT, mPos, 0, mAreaId, -1);
                mCapUniqueID = spawned->uniqueID;
                mHasSpawnedCap = 1;
                ChangeState(STATE_KEEP_AWAY);
            } else {
                ChangeState(STATE_FOLLOW);
            }
        } else {
            ChangeState(STATE_FOLLOW);
        }
    } else if (IsUkikiStar(this)) {
        ChangeState(STATE_KEEP_AWAY);
    }
    UpdateModelAndCap();
    return 1;
}

/* Vtable slot 19.  The cartridge's twelve bytes at this address are a linker
 * long-branch veneer to _ZN7fBase_c18MarkForDestructionEv in arm9 -- r0 still
 * holds `this` at the jump and the daPly_c& is dropped -- so the source form
 * that reproduces it is a one-line forwarding member with no return. */
void daMky_c::OnTurnIntoEgg(daPly_c &player) {
    MarkForDestruction();
}

daMky_c *daMky_c_classInit_MONKEY_STAR() {
    return new daMky_c();
}

daMky_c *daMky_c_classInit_MONKEY_THIEF() {
    return new daMky_c();
}

/* File handles, the eleven state pairs, and the four carry offsets.
 * Definition order is the retail __sinit order: model, ten animations,
 * the state table, then the four Vector3s. mwcc emits
 * __sinit_d_a_mky.cpp from these, including one ~Vector3 registration
 * per offset against the destructor this TU already emits. */

enum {
    ASSET_MONKEY_BMD = 0x03aa,
    ASSET_MONKEY_HOLD_BCA = 0x03ab,
    ASSET_MONKEY_JUMP_ED_BCA = 0x03ac,
    ASSET_MONKEY_JUMP_ST_BCA = 0x03ad,
    ASSET_MONKEY_RUN_BCA = 0x03ae,
    ASSET_MONKEY_RUN_ED_BCA = 0x03af,
    ASSET_MONKEY_RUN_ST_BCA = 0x03b0,
    ASSET_MONKEY_WAIT1_BCA = 0x03b1,
    ASSET_MONKEY_WAIT2_BCA = 0x03b2,
    ASSET_MONKEY_WAIT3_BCA = 0x03b3,
    ASSET_MONKEY_WAIT4_BCA = 0x03b4
};

ModelFile gMonkeyModelFile(ASSET_MONKEY_BMD);
AnimFile gMonkeyHoldAnimationFile(ASSET_MONKEY_HOLD_BCA);
AnimFile gMonkeyJumpStAnimationFile(ASSET_MONKEY_JUMP_ST_BCA);
AnimFile gMonkeyJumpEdAnimationFile(ASSET_MONKEY_JUMP_ED_BCA);
AnimFile gMonkeyRunStAnimationFile(ASSET_MONKEY_RUN_ST_BCA);
AnimFile gMonkeyRunAnimationFile(ASSET_MONKEY_RUN_BCA);
AnimFile gMonkeyRunEdAnimationFile(ASSET_MONKEY_RUN_ED_BCA);
AnimFile gMonkeyWait1AnimationFile(ASSET_MONKEY_WAIT1_BCA);
AnimFile gMonkeyWait2AnimationFile(ASSET_MONKEY_WAIT2_BCA);
AnimFile gMonkeyWait3AnimationFile(ASSET_MONKEY_WAIT3_BCA);
AnimFile gMonkeyWait4AnimationFile(ASSET_MONKEY_WAIT4_BCA);

/* Eleven {enter, update} pairs. Brace-init is what makes __sinit copy the
 * 22 pointer-to-member constants; a constructor body here scalarizes. */
extern "C" daMky_c::StateFunctions sMkyStates[11] = {
    {&daMky_c::EnterState0, &daMky_c::St_Follow_Main},
    {&daMky_c::EnterState1, &daMky_c::St_KeepAway_Main},
    {&daMky_c::EnterState2, &daMky_c::St_Jump_Main},
    {&daMky_c::EnterState3, &daMky_c::St_ThiefGrabbed_Main},
    {&daMky_c::EnterState4, &daMky_c::St_StarGrabbed_Main},
    {&daMky_c::EnterState5, &daMky_c::St_ThiefEaten_Main},
    {&daMky_c::EnterState6, &daMky_c::St_StarEaten_Main},
    {&daMky_c::EnterState7, &daMky_c::St_LeaveMouth_Main},
    {&daMky_c::EnterState8, &daMky_c::St_PushCage_Main},
    {&daMky_c::EnterState9, &daMky_c::St_Wait_Main},
    {&daMky_c::EnterState10, &daMky_c::St_Flee_Main},
};

/* Vector3(x, y, z) matches only the first offset. The other three store
 * y before z, which is what an unsigned-int view does, and the first is
 * three field stores. ~MkyOff is not defined here: after this TU's vague
 * ~Vector3 is stripped it is aliased onto _ZN7Vector3D1Ev, the one
 * destructor the cartridge registers for all four. */
inline MkyOff::MkyOff(int px, int py, int pz, int) {
    offset.x = px;
    offset.y = py;
    offset.z = pz;
}
inline MkyOff::MkyOff(int px, int py, int pz) {
    unsigned int *p = (unsigned int *)this;
    p[0] = px;
    p[1] = py;
    p[2] = pz;
}

MkyOff sMkyCarryOffsets[4] = {
    MkyOff(0x1c000, -0x42000, 0x18000, 0),
    MkyOff(0x1c000, -0x28000, 0x28000),
    MkyOff(0x2b000, -0x42000, 0x18000),
    MkyOff(0x30000, -0x1e000, 0x1e000),
};
