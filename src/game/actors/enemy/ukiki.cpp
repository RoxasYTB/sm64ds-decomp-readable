#pragma defer_codegen off

#include "base_types.h"
#include "game/game_common.h"
#include "game/actors/enemy/ukiki.h"
#include "nitro/fx/fx_types.h"
#include "engine/file/shared_file_ref.h"
#include "engine/save/save_file_decls.h"
#include "engine/collision/terrain_query_ground.h"
#include "engine/collision/terrain_query_actor.h"
#include "engine/save/save_file.h"
#include "game/player/player_actor.h"
#include "game/actors/item/cap.h"
#include "game/actors/enemy/ukiki_camera.h"
#include "engine/collision/surface_attributes.h"
#include "engine/collision/terrain_query_ray.h"
#include "engine/collision/surface_hit.h"
#include "engine/collision/view_culling.h"
#include "audio/sound_player.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/calc.h"
#include "engine/math/vector3_s16.h"
#include "nitro/fx/fx_coprocessor.h"
#include "nitro/fx/fx_trigonometry.h"
#include "audio/sound_ids.h"
#include "game/player/player_dialog_ids.h"

#define MKY_MSG_EATEN_CAP_SPAWNED 0xc2
#define MKY_MSG_EATEN_NO_CAP 0xc3
#define MKY_MSG_GRAB_CAP_SPAWNED 0xbe
#define MKY_MSG_GRAB_NO_CAP 0xbf
#define MKY_TURN_STEP_FAST 0xa28
#define MKY_TURN_STEP_SLOW 0x514
#define MKY_PATH_ID_MASK 0xff
#define MKY_CAGE_PUSH_STEP 0x400
#define MKY_CAGE_PUSH_END 0x17ffd
#define MKY_RUN_STEP_FRAME_A 0xa
#define MKY_RUN_STEP_FRAME_B 0xc
#define MKY_WAIT1_SCRATCH_FRAME_A 7
#define MKY_WAIT1_SCRATCH_FRAME_B 0x28
#define MKY_WAIT3_VOICE_FRAME 8
#define MKY_ANIM_IDX_WRAP 0xb
#define MKY_TURN_DIV 2
#define MKY_CARRY_WARIO_ROWS 2
#define MKY_CARRY_INDEX_MASK 0xff
#define MKY_CAP_PITCH (-0x3f00)
#define MKY_HEAD_JOINT 5
#define MKY_PUSH_VEC_Y 0x77a
#define MKY_PUSH_VEC_Z 0x501
#define MKY_CAGE_FACING_YAW (-0x1fb2)
#define MKY_NO_CLSN_ID 0xffffffff
#define MKY_CHOICE_DECLINE 2
#define MKY_CAP_TYPE_TOUCH_WAIT 2
#define MKY_CAP_TYPE_SLIDE_TIMED 5
#define MKY_TALK_CAMERA_FLAG_3 2
#define MKY_NUM_PLAYABLE_CAP_OWNERS 3

#define MKY_NUM_MONKEY_ANIM_FILES 10

#define MKY_RETURN_TO_PERCH_RESET_TIMER_FRAMES 150
#define MKY_ENTER_STATE10_ACTION_TIMER_FRAMES 30
#define MKY_ST_PUSH_CAGE_MAIN_ACTION_TIMER_FRAMES 120
#define MKY_ST_STAR_EATEN_MAIN_ACTION_TIMER_FRAMES 60
#define MKY_ENTER_STATE6_ACTION_TIMER_FRAMES 60
#define MKY_ST_STAR_GRABBED_MAIN_ACTION_TIMER_FRAMES 60
#define MKY_ENTER_STATE4_ACTION_TIMER_FRAMES 60
#define MKY_INIT_RESOURCES_RESET_TIMER_FRAMES 150

#define MKY_MSG_ST_PUSH_CAGE_MAIN 0xbd
#define MKY_MSG_ST_STAR_EATEN_MAIN 0xc1
#define MKY_MSG_ST_STAR_GRABBED_MAIN 0xc0

#define MKY_POS_SHIFT 3

#define MKY_SHADOW_ALPHA 15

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

#define KEEP_STEP_FLEE 0
#define KEEP_STEP_APPROACH 1
#define KEEP_STEP_STAND 2

#define THIEF_EATEN_STEP_WAIT_IN_MOUTH 0
#define THIEF_EATEN_STEP_MESSAGE 1
#define THIEF_EATEN_STEP_WAIT_TALK_END 2
#define THIEF_EATEN_STEP_WAIT_SPAT 3

#define STAR_EATEN_STEP_WAIT_IN_MOUTH 0
#define STAR_EATEN_STEP_ASK 1
#define STAR_EATEN_STEP_WAIT_ANSWER 2
#define STAR_EATEN_STEP_WAIT_ASK_AGAIN 3

#define STAR_GRAB_STEP_ASK 0
#define STAR_GRAB_STEP_WAIT_ANSWER 1
#define STAR_GRAB_STEP_WAIT_ASK_AGAIN 2

#define THIEF_GRAB_STEP_TAKE_CAP 0
#define THIEF_GRAB_STEP_MESSAGE 1
#define THIEF_GRAB_STEP_WAIT_TALK_END 2
#define THIEF_GRAB_STEP_RELEASED 3
#define THIEF_GRAB_STEP_TOGGLE_CAP 4
#define THIEF_GRAB_STEP_WAIT_LET_GO 5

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

#define MFLAG_YOSHI_MOUTH_A 0x20000
#define MFLAG_YOSHI_MOUTH_B 0x40000

#define ACTOR_HM_BASKET 103
#define ACTOR_PLAYER 191
#define ACTOR_MONKEY_THIEF 267
#define ACTOR_MONKEY_STAR 268
#define ACTOR_OBJ_MARIO_CAP 269

extern AnimFile gMonkeyHoldAnimationFile;
extern AnimFile gMonkeyJumpStAnimationFile;
extern AnimFile gMonkeyJumpEdAnimationFile;
extern AnimFile gMonkeyRunAnimationFile;
extern AnimFile gMonkeyWait1AnimationFile;
extern AnimFile gMonkeyWait2AnimationFile;
extern AnimFile gMonkeyWait3AnimationFile;
extern AnimFile gMonkeyWait4AnimationFile;

struct MkyOff {
    Vector3 offset;
    MkyOff(int, int, int, int);
    MkyOff(int, int, int);
#ifndef SM64DS_MOD_OPT
    ~MkyOff();
#endif
};
typedef char MkyOff_size_must_be_0xc[sizeof(MkyOff) == 0xc ? 1 : -1];

extern MkyOff sMkyCarryOffsets[4];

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

daMky_c::~daMky_c()
{
}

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
    case PUSH_STEP_PUSH: {
        this->mCagePushProgress += MKY_CAGE_PUSH_STEP;
        if (this->mCagePushProgress > MKY_CAGE_PUSH_END) {
            {
                this->mSubState++;
            }
        }
    }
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

int daMky_c::St_ThiefGrabbed_Main() {
    typedef short s16;
    typedef signed char s8;
    typedef unsigned char u8;
    typedef unsigned int u32;
    typedef int s32;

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

extern "C" {
extern ModelFile gMarioCapModelFile;
extern ModelFile gLuigiCapModelFile;
extern ModelFile gWarioCapModelFile;
extern SharedFilePtr *sMonkeyAnimFiles[10];
}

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

void daMky_c::OnPendingDestroy()
{
}

s32 daMky_c::Render()
{
    if (IsInYoshiMouth(this))
        return 1;
    mAnmModel.dExtSimpleModel_c::Render(0);
    return 1;
}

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

void daMky_c::OnTurnIntoEgg(daPly_c &player) {
    MarkForDestruction();
}

daMky_c *daMky_c_classInit_MONKEY_STAR() {
    return new daMky_c();
}

daMky_c *daMky_c_classInit_MONKEY_THIEF() {
    return new daMky_c();
}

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
