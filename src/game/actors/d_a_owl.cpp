//cpp
/* STATES: the actor's state is a pointer to a pair of pointers-to-member
 * (enter, main). ov094's __sinit builds five of them from constants in .data.
 * Names are read off what each main handler does:
 *
 * The fourteen functions whose first parameter was the owl are non-static
 * methods. The cartridge keeps no English spelling. Each Enter/Update pair is
 * one state's enter and main handler. ChangeState still takes the State
 * pointer.
 *
 * The actor-id test in TryPickUpRider goes through the int-returning
 *   IsPlayerActor; a bare `other->actorID != ACTOR_PLAYER` shrinks the method
 *   from ROM 0x110 to object 0x104.
 * Leftover: UpdateDormant stores mPos into `d` and then overwrites all
 *   three fields. Dropping those three stores shrank the method from ROM
 *   0x12c to object 0x114. The stores stay.
 * Leftover: dBgCh_Actr::ResetSphereQuery has no member declaration in a shared
 *   header.
 * Leftover: mOwlScratch is scratch that each state uses differently (fade phase,
 *   sound latch, bobbing phase).
 * Leftover: the rider matrix pointer at +0xc8, and the model matrix at +0x328
 *   and bone-matrix pointer at +0x320, stay raw offsets from the actor.
 *   Writing them as mAnmModel members hoists the base.
 * Note: UpdateHover holds `player->mStateFlags & 0x800` in a u16 local; the
 *   ROM masks, then shifts the result through 16 bits. The plain mask test
 *   is 0x234 of 0x23c (ands, no shift).
 * Leftover: RandomIntInternal returns int (math/CalcLib.h); UpdateHover and
 *   EnterHover shift it as u32, the ROM's logical shift. Behavior tests the
 *   carry state twice; the else is what the ROM emits.
 */

/* Runtime asset handles resolved through the overlay 0 file table. */
enum daOwl_c_AssetId {
    ASSET_OWL_BMD = 0x03cb,
    ASSET_OWL_FLY_1_BCA = 0x03cc,
    ASSET_OWL_FLY_2_BCA = 0x03cd,
    ASSET_OWL_FLY_FREE_BCA = 0x03ce
};

#pragma defer_codegen off

#include "decl_common.h"

/* Timer lengths and thresholds, named after the function and the timer member they belong to. */
#define OWL_ENTER_CARRYING_STATE_TIMER_FRAMES 30
#define OWL_UPDATE_HOVER_STATE_TIMER_FRAMES 50

/* Message ids handed to ShowMessage, named after the function that shows each. */
#define OWL_MSG_UPDATE_HOVER 0xa2

/* Positions are shifted right by this to build a model or shadow matrix translation. */
#define OWL_POS_SHIFT 3

/* Spawn offset. 20.12. The middle word is -32.0. */
int sOwlRiderOffset[3] = {0, 0xfffe0000, 0};
#include "daOwl_c.h"
#include "nitro/fx/fx_trig.h"
#include "SharedFilePtr.h"
#include "daPly_c.h"
#include "nitro/fx/fx.h"
#include "math/Approach.h"
#include "math/MtxStack.h"
#include "math/CalcLib.h"
#include "LevelRng.h"
#include "Sound.h"
#include "sound_data.h"
#include "Sublevel.h"

/* Opacity (0..31) of the drop shadow. */
#define OWL_SHADOW_ALPHA 15
#define OWL_FLAP_FRAME 2 /* the wing-beat sound plays while the fly animation is at or before this frame */
#define OWL_GRIP_FLAP_FRAMES 10 /* mStateTimer set while a rider holds on: frames the glide sound is held off */
#define OWL_TURN_DIVISOR 0xa /* ApproachAngle divisor of its yaw and pitch */
#define OWL_WANDER_RANDOM_MASK 0x3f /* hover wander time is OWL_UPDATE_HOVER_STATE_TIMER_FRAMES plus this much random */
#define OWL_BOB_PHASE_STEP 0x200 /* mOwlScratch advance per frame: phase of the hover bob */
#define OWL_BOB_AMPLITUDE FX32_CONST(100) /* height of the hover bob (a sine of the phase times this) */

/* One BSS state: two pointer-to-member constants, copied by the initializer. */
struct OwlState {
    int (daOwl_c::*enter)();
    int (daOwl_c::*main)();

    OwlState(int (daOwl_c::*enterFn)(), int (daOwl_c::*mainFn)())
        : enter(enterFn), main(mainFn) {}
};

typedef char OwlState_size_must_be_0x10[sizeof(OwlState) == 0x10 ? 1 : -1];

extern ModelFile gOwlModelFile;
extern AnimFile gOwlFly2AnimationFile;
extern AnimFile gOwlFlyFreeAnimationFile;
extern AnimFile gOwlFly1AnimationFile;
extern OwlState sOwlReturnState;
extern OwlState sDormantState;
extern OwlState sOwlTalkState;
extern OwlState sOwlHoverState;
extern OwlState sCarryingState;

enum {
    ACTOR_PLAYER = 0xbf,
    OPACITY_MAX = 0x1f,
    TALK_IDLE = 0,
    TALK_TALKING = 1,
    TALK_DONE = 2
};

#define OWL_STATE(sym)      ((daOwl_c::State *)&(sym))
#define OWL_STATE_DORMANT   OWL_STATE(sDormantState)
#define OWL_STATE_HOVER     OWL_STATE(sOwlHoverState)
#define OWL_STATE_TALK      OWL_STATE(sOwlTalkState)
#define OWL_STATE_CARRY     OWL_STATE(sCarryingState)
#define OWL_STATE_RETURN    OWL_STATE(sOwlReturnState)

#define OWL_TIMER(o)        ((o)->mStateTimer)

/* Whole animation frame of the dExtAnmModel_c, as the ROM extracts it. */
#define OWL_FRAME(o)        ((u16)((o)->mAnmModel.currFrame >> 12))

extern signed char gCurrentSublevel;
extern unsigned char gCurrentStarId;
void PlayBank3SoundAtPosition(unsigned int a, const Vector3 *pos);
int IsStarCollectedInCurLevel(int);
extern "C" {
int GetOwlGripState(void *c);
}

/* Actor ID 0xbf is PLAYER. This int-returning predicate is what makes the
 * ROM materialize 0/1 before testing it. */
static inline int IsPlayerActor(dActor_c *actor) {
    return actor->actorID == ACTOR_PLAYER;
}

/* The whole body is compiler-emitted: one vptr store, then dExtShadowModel_c
 * (0x370), dExtAnmModel_c (0x30c), dBgCh_Actr (0x150) and dCcAcPos_c (0x110) in
 * reverse declaration order, then dEnemyBase_c::~dEnemyBase_c. D1 is the
 * evidence for the header's four member types; D0 adds dEnemyBase_c's inline
 * operator delete. */
daOwl_c::~daOwl_c()
{
}

/* Hover, once the talk is over: if the player is touching the owl, grab it.
 * The contact owner is the actor id in the hit-box; only the player (0xbf)
 * counts. Attaches the player, zeroes the owl's velocity and enters the carry
 * state; if the attach is refused the rider is dropped again. */
void daOwl_c::TryPickUpRider() {
    Vector3 st;
    Vector3 offset;
    offset.x = sOwlRiderOffset[0];
    offset.y = sOwlRiderOffset[1];
    offset.z = sOwlRiderOffset[2];
    mdCcAcPos_c.SetPosRelativeToActor(offset);
    if (mdCcAcPos_c.otherOwner == 0)
        return;
    dActor_c *other = dActor_c::FindWithID(mdCcAcPos_c.otherOwner);
    if (other == 0)
        return;
    if (!IsPlayerActor(other))
        return;
    mRider = (daPly_c *)other;
    st.x = 0;
    st.y = 0;
    st.z = 0;
    st.y = FX32_CONST(6200);
    if (gCurrentSublevel == SUBLEVEL_HIGH_MT)
        st.y = FX32_CONST(4500);
    mSpeed.x = 0;
    mSpeed.y = 0;
    mSpeed.z = 0;
    if (mRider->GrabOwl(this, &st) != 1) {
        mRider = 0;
        return;
    }
    ChangeState(OWL_STATE_CARRY);
}

/* Main of the return state. Phase 0 fades the owl out (with an upward speed);
 * once invisible it jumps to just above the anchor and starts phase 1, which
 * eases it onto the anchor while fading back in, then goes to hover. */
int daOwl_c::UpdateReturn() {
    if (mOwlScratch == 0) {
        if (mOpacity != 0) {
            mOpacity--;
            mPrevAngle.x = 0;
            mSpeed.y = FX32_CONST(20);
        } else {
            mOwlScratch = 1;
            mSpeed.x = 0;
            mSpeed.y = 0;
            mSpeed.z = 0;
            mPos.x = mAnchor.x;
            mPos.y = mAnchor.y;
            mPos.z = mAnchor.z;
            mPos.y += FX32_CONST(100);
        }
    } else {
        ApproachLinear(mPos, mAnchor, FX32_CONST(2));
        if (mOpacity < OPACITY_MAX) {
            mOpacity++;
        } else {
            mOpacity = OPACITY_MAX;
            ChangeState(OWL_STATE_HOVER);
        }
    }
    return 1;
}

/* Enter of the return state: restart the fade and play the animation
 * gOwlFly1AnimationFile[1] at double speed. */
int daOwl_c::EnterReturn() {
    mOwlScratch = 0;
    mStateTimer = 0;
    mAnimSpeed = FX32_CONST(2);
    mAnmModel.SetAnim((BCA_File *)gOwlFly1AnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    return 1;
}

/* Main of the carry state. Once the 30-frame timer has run out it keeps
 * sound 0x18c playing, plays sound 0x139 once per animation loop, levels the pitch, and
 * hands the rider back (to the return state) when the rider lets go, is lost,
 * or the owl hits a wall. */
int daOwl_c::UpdateCarrying() {
    daPly_c *rider;

    if (OWL_TIMER(this) == 1) {
        mAnmModel.SetAnim((BCA_File *)gOwlFly2AnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
        mAnimSpeed = FX32_ONE;
    }

    if (OWL_TIMER(this) == 0) {
        mSoundHandle = Sound::PlayLong(mSoundHandle, NCS_SEQARC_SCENE, NCS_SE_SCL_OWL_GLIDE_LV, mCamSpacePos, 0);
    }

    if (OWL_TIMER(this) != 0) {
        if (mOwlScratch == 0 && OWL_FRAME(this) <= OWL_FLAP_FRAME) {
            PlayBank3SoundAtPosition(NCS_SE_SCT_OWL, &mCamSpacePos);
            mOwlScratch = 1;
        } else {
            if (OWL_FRAME(this) > OWL_FLAP_FRAME)
                mOwlScratch = 0;
        }
    }

    rider = mRider;
    if (rider != 0 && (rider)->GetOwlGripState() == 1) {
        OWL_TIMER(this) = OWL_GRIP_FLAP_FRAMES;
        mAnmModel.SetAnim((BCA_File *)gOwlFly1AnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    }

    ApproachAngle(&mPrevAngle.x, 0, OWL_TURN_DIVISOR, DEG(2.8125), DEG(1.40625));

    if (mWithMeshClsn.IsOnWall() != 0 || dBgCh_Actr_IsOnCeiling(&mWithMeshClsn) != 0) {
        rider = mRider;
        if (rider != 0 && rider->ReleaseOwl() != 0) {
            mWithMeshClsn.ResetSphereQuery();
            mRider = 0;
            mOwlScratch = 0;
            mStateTimer = 0;
            ChangeState(OWL_STATE_RETURN);
            return 1;
        }
    }

    rider = mRider;
    /* The second null test is dead, but the ROM keeps it as a real cmp. */
    if (rider == 0 || (rider != 0 && (rider)->GetOwlGripState() < 0)) {
        mRider = 0;
        mOwlScratch = 0;
        mStateTimer = 0;
        ChangeState(OWL_STATE_RETURN);
    }
    return 1;
}

/* Enter of the carry state: 30-frame timer, animation gOwlFly1AnimationFile[1] at double speed. */
int daOwl_c::EnterCarrying() {
    mStateTimer = OWL_ENTER_CARRYING_STATE_TIMER_FRAMES;
    mOwlScratch = 0;
    mAnmModel.SetAnim((BCA_File *)gOwlFly1AnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    mAnimSpeed = FX32_CONST(2);
    return 1;
}

/* Main of the hover state. Until a conversation has happened it tries to
 * start one with the player (message 0xa2) and, if that takes, enters the talk
 * state. Otherwise it wanders: when it is too far from the anchor it turns
 * back toward it, else it picks a random heading and duration. It bobs on a
 * sine table around the anchor's height and moves along its heading. */
int daOwl_c::UpdateHover() {
    if (mTalkState == TALK_IDLE) {
        if (ClosestPlayer() != 0) {
            daPly_c *player = mTalkTarget;
            if (player != 0) {
                u16 busy = player->mStateFlags & PLAYER_SF_HELD_BY_MESSAGE;
                if (busy == 0) {
                    if (player->StartTalk(*this, 1) != 0) {
                        if (mTalkTarget->ShowMessage(*this, OWL_MSG_UPDATE_HOVER, &mPos, 0, 0) == 1) {
                            PlayBank3SoundAtPosition(NCS_SE_OWL_VOICE, &mCamSpacePos);
                            mTalkState = TALK_TALKING;
                            ChangeState(OWL_STATE_TALK);
                            return 1;
                        }
                    }
                }
            }
        }
    }

    if (Vec3_Dist(&mPos, &mAnchor) > FX32_CONST(400)) {
        mStateTimer = OWL_UPDATE_HOVER_STATE_TIMER_FRAMES;
        mWanderAngleY = Vec3_HorzAngle(&mPos, &mAnchor);
    } else if (OWL_TIMER(this) == 0) {
        mWanderAngleY = (((u32)RandomIntInternal(&gActorRng.value) >> 8) << 12);
        mStateTimer = (((u32)RandomIntInternal(&gActorRng.value) >> 8) & OWL_WANDER_RANDOM_MASK) + OWL_UPDATE_HOVER_STATE_TIMER_FRAMES;
    }

    ApproachAngle(&mPrevAngle.y, mWanderAngleY, OWL_TURN_DIVISOR, DEG(2.8125), DEG(1.40625));
    ApproachAngle(&mPrevAngle.x, 0, OWL_TURN_DIVISOR, DEG(2.8125), DEG(1.40625));

    /* The forward step rotated into the speed, and a zero vector nothing
       reads. Without it the function is 0x230 of 0x23c.
       Kept: as a `speed` local the transform writes, copied to mSpeed -> 0x254. */
    Vector3 step(0, 0, FX32_CONST(5));
    Vector3 unused(0, 0, 0);

    mOwlScratch += OWL_BOB_PHASE_STEP;
    ApproachLinear(mPos.y, mAnchor.y + FX_MUL(FX_SinIdx((u16)(s16)mOwlScratch >> 4), OWL_BOB_AMPLITUDE), FX32_CONST(3));

    Matrix4x3_FromRotationY(&gScratchMtx, mPrevAngle.y);
    MTX_MultVec43(&step, &gScratchMtx, &mSpeed);
    return 1;
}

/* Enter of the hover state: animation gOwlFlyFreeAnimationFile[1] at normal speed, random heading and a
 * 50..113 frame wander timer. */
int daOwl_c::EnterHover() {
    mAnmModel.SetAnim((BCA_File *)gOwlFlyFreeAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    mWanderAngleY = (((u32)RandomIntInternal(&gActorRng.value) >> 8) << 0xc);
    mStateTimer = (((u32)RandomIntInternal(&gActorRng.value) >> 8) & OWL_WANDER_RANDOM_MASK) + OWL_UPDATE_HOVER_STATE_TIMER_FRAMES;
    mAnimSpeed = FX32_ONE;
    return 1;
}

/* Main of the talk state: turn to face the player (yaw, then pitch toward a
 * point 200 units above its feet). When the player's talk state goes negative
 * the conversation is over; mark it done and return to hover. */
int daOwl_c::UpdateTalk() {
    if (mTalkTarget == 0) {
        ChangeState(OWL_STATE_HOVER);
        return 1;
    }
    /* Kept: `Vector3 v = mTalkTarget->mPos;` is three ldr/str (UpdateTalk 0x100, 9 words
       off); the ROM's ldm/stm needs a POD source. */
    VecFx32 v = *(VecFx32 *)&mTalkTarget->mPos;
    Vector3 w;
    w.x = v.x;
    w.y = v.y;
    w.z = v.z;
    ApproachAngle(&mPrevAngle.y, Vec3_HorzAngle(&mPos, &w), OWL_TURN_DIVISOR, DEG(2.8125), DEG(1.40625));
    Vector3 u;
    v.y += FX32_CONST(200);
    u.x = v.x;
    u.y = v.y;
    u.z = v.z;
    ApproachAngle(&mPrevAngle.x, Vec3_VertAngle(&mPos, &u), OWL_TURN_DIVISOR, DEG(2.8125), DEG(1.40625));
    if (mTalkTarget->GetTalkState() < 0) {
        mTalkState = TALK_DONE;
        ChangeState(OWL_STATE_HOVER);
    }
    return 1;
}

/* Enter of the talk state: stop, and play the animation gOwlFlyFreeAnimationFile[1]. */
int daOwl_c::EnterTalk() {
    mSpeed.x = 0;
    mSpeed.y = 0;
    mSpeed.z = 0;
    mAnmModel.SetAnim((BCA_File *)gOwlFlyFreeAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    return 1;
}

/* Main of the dormant state. Watches the nearest player and keeps the owl 400
 * units above that player's ground height. When the player's position is
 * within 40 units of the owl (VEC_Mag < 0x28000) it sets the anchor 800 units
 * from the owl along a fixed yaw, faces it, and enters hover.
 */
int daOwl_c::UpdateDormant() {
    daPly_c *p = ClosestPlayer();
    if (p != 0 && p->mClimbClsn != 0) {
        const Vector3 *playerPos = &p->mPos;
        Vector3 pp;
        Vector3 d;
        pp.x = playerPos->x;
        pp.y = playerPos->y;
        pp.z = playerPos->z;
        mPos.y = p->mGroundY + FX32_CONST(400);
        mTalkTarget = p;
        Vec3_Sub(&d, &mPos, &pp);
        if (VEC_Mag(&d) < FX32_CONST(40)) {
            d.x = mPos.x;
            d.y = mPos.y;
            d.z = mPos.z;
            d.x = 0;
            d.y = 0;
            d.z = FX32_CONST(800);
            Matrix4x3_FromRotationY(&gScratchMtx, DEG(90));
            MTX_MultVec43(&d, &gScratchMtx, &mAnchor);
            {
                mAnchor.x += mPos.x;
                mAnchor.y += mPos.y;
                mAnchor.z += mPos.z;
            }
            mPrevAngle.y = Vec3_HorzAngle(&mPos, &mAnchor);
            mAngle.y = mPrevAngle.y;
            ChangeState(OWL_STATE_HOVER);
        }
    }
    return 1;
}

/* Enter of the dormant state: animation gOwlFlyFreeAnimationFile[1]. */
int daOwl_c::EnterDormant() {
    mAnmModel.SetAnim((BCA_File *)gOwlFlyFreeAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    return 1;
}

/* Switch state: store it, then run its enter handler if it has one. */
int daOwl_c::ChangeState(State *state) {
    mCurrentState = state;
    State *s = mCurrentState;
    if (s->mEnter == 0)
        return 1;
    return (this->*(s->mEnter))();
}

/* Per-frame model setup: world matrix from position (>> 3) and angles, the
 * model's opacity, its shadow matrix, and the drop shadow. */
void daOwl_c::UpdateModelTransform() {
    Matrix4x3 out;
    Vector3 v;
    Vec3_Asr(&v, &mPos, OWL_POS_SHIFT);
    Matrix4x3_FromTranslation(&gScratchMtx, v.x, v.y, v.z);
    Matrix4x3_ApplyInPlaceToRotationXYZExt(&gScratchMtx, mAngle.x, mAngle.y, mAngle.z);
    mAnmModel.ApplyOpacity(mOpacity, 1);
    mAnmModel.mat4x3 = gScratchMtx;
    MTX_Concat43(&mAnmModel.data.transforms[1], &mAnmModel.mat4x3, &out);
    Matrix4x3_FromTranslation(&gScratchMtx, mPos.x >> 3, (mPos.y - FX32_CONST(56)) >> 3, mPos.z >> 3);
    mShadowMat = gScratchMtx;
    DropShadowRadHeight(mShadowModel, mShadowMat, FX32_CONST(100), FX32_CONST(800), OWL_SHADOW_ALPHA);
}

/* Carry state's placement: take the rider's matrix (pointer at rider + 0xc8),
 * offset and rotate it, and use the result as the owl's own position, yaw and
 * model matrix. */
void daOwl_c::FollowRiderMatrix() {
    daPly_c *m;
    if (mRider == 0)
        return;
    Vector3 v(0, 0, 0);
    m = mRider;
    gScratchMtx = *m->mCarryMatrix;
    Matrix4x3_ApplyInPlaceToTranslation(&gScratchMtx, FX32_CONST(3), 0, 0);
    Matrix4x3_ApplyInPlaceToRotationXYZExt(&gScratchMtx, -DEG(135), DEG(22.5), FX32_CONST(4));
    v.x = gScratchMtx.t.x;
    v.y = gScratchMtx.t.y;
    v.z = gScratchMtx.t.z;
    mPos.x = v.x << 3;
    mPos.y = v.y << 3;
    mPos.z = v.z << 3;
    mPrevAngle.y = mRider->mAngle.y;
    mPrevAngle.x = 0;
    mAnmModel.mat4x3 = gScratchMtx;
}

int daOwl_c::CleanupResources()
{
    gOwlModelFile.Release();
    gOwlFly1AnimationFile.Release();
    gOwlFly2AnimationFile.Release();
    gOwlFlyFreeAnimationFile.Release();
    return 1;
}

void daOwl_c::OnPendingDestroy()
{
}

int daOwl_c::Render()
{
    if (mCurrentState == OWL_STATE_DORMANT)
        return 1;
    mAnmModel.Render(0);
    return 1;
}

int daOwl_c::Behavior()
{
    DecIfAbove0_Short(&OWL_TIMER(this));
    {
        State *o = mCurrentState;
        if (o->mMain != 0) {
            (this->*(o->mMain))();
        }
    }
    if (mCurrentState == OWL_STATE_DORMANT)
        return 1;
    mAnmModel.speed = mAnimSpeed;
    mAnmModel.Advance();
    {
        State *m = mCurrentState;
        if ((m == OWL_STATE_TALK || m == OWL_STATE_HOVER ||
             m == OWL_STATE_RETURN) &&
            (unsigned short)(mAnmModel.currFrame >> 0xc) == 0) {
            PlayBank3SoundAtPosition(NCS_SE_SCT_OWL, &mCamSpacePos);
        }
    }
    /* The ROM tests this state twice; the else is unreachable. */
    if (mCurrentState == OWL_STATE_CARRY) {
        if (mCurrentState == OWL_STATE_CARRY) {
            FollowRiderMatrix();
            mAngle.x = mPrevAngle.x;
            mAngle.y = mPrevAngle.y;
            mAngle.z = mPrevAngle.z;
            UpdateWMClsn(mWithMeshClsn, 0);
        } else {
            UpdateModelTransform();
        }
        return 1;
    }
    {
        int fallSpeed = mSpeed.y + mVertAccel;
        int clamped = mTerminalVelocity;
        int keep = mSpeed.z;
        if (fallSpeed >= clamped)
            clamped = fallSpeed;
        mSpeed.y = clamped;
        mSpeed.z = keep;
    }
    UpdatePosWithOnlySpeed(&mdCcAcPos_c);
    mAngle.x = mPrevAngle.x;
    mAngle.y = mPrevAngle.y;
    mAngle.z = mPrevAngle.z;
    UpdateModelTransform();
    if (mCurrentState == OWL_STATE_HOVER && mTalkState == TALK_DONE) {
        TryPickUpRider();
    }
    mdCcAcPos_c.Clear();
    mdCcAcPos_c.Update();
    return 1;
}

int daOwl_c::InitResources()
{
    Vector3 v0;
    void *f;

    f = dExtSimpleModel_c::LoadFile(gOwlModelFile);
    mAnmModel.SetFile((BMD_File *)f, 1, -1);
    mShadowModel.InitCylinder();
    dExtFrameCtrl_c::LoadFile(gOwlFly1AnimationFile);
    dExtFrameCtrl_c::LoadFile(gOwlFly2AnimationFile);
    dExtFrameCtrl_c::LoadFile(gOwlFlyFreeAnimationFile);
    v0.x = sOwlRiderOffset[0];
    v0.y = sOwlRiderOffset[1];
    v0.z = sOwlRiderOffset[2];
    mdCcAcPos_c.Init(this, v0, FX32_CONST(100), FX32_CONST(100), DCC_CHAR_PROJECTILE | DCC_PLAYER_INTERACT, 0);

    mRider = 0;
    mdCcAcPos_c.flags |= DCC_CHAR_MOVEMENT;
    mTerminalVelocity = -FX32_CONST(30);
    mAnimSpeed = FX32_ONE;
    mOpacity = OPACITY_MAX;
    mWithMeshClsn.Init(this, FX32_CONST(80), FX32_CONST(100), (Vector3_16 *)0, 0);
    ChangeState(OWL_STATE_DORMANT);

    if (gCurrentSublevel == SUBLEVEL_BATTAN_KING_MAP) {
        if (gCurrentStarId == 1 || IsStarCollectedInCurLevel(1) == 0) {
            MarkForDestruction();
            return 0;
        }
    }
    return 1;
}

daOwl_c *daOwl_c_classInit() {
    return new daOwl_c();
}

/* Static-resource ownership, formerly the handwritten __sinit_ov094_021367e8.
 * Definition order is the retail initializer's construction order. The
 * registration nodes and the pointer-to-member descriptors are compiler
 * temporaries. */
ModelFile gOwlModelFile(ASSET_OWL_BMD);
AnimFile gOwlFly1AnimationFile(ASSET_OWL_FLY_1_BCA);
AnimFile gOwlFly2AnimationFile(ASSET_OWL_FLY_2_BCA);
AnimFile gOwlFlyFreeAnimationFile(ASSET_OWL_FLY_FREE_BCA);

OwlState sDormantState(&daOwl_c::EnterDormant, &daOwl_c::UpdateDormant);
OwlState sOwlTalkState(&daOwl_c::EnterTalk, &daOwl_c::UpdateTalk);
OwlState sOwlHoverState(&daOwl_c::EnterHover, &daOwl_c::UpdateHover);
OwlState sCarryingState(&daOwl_c::EnterCarrying, &daOwl_c::UpdateCarrying);
OwlState sOwlReturnState(&daOwl_c::EnterReturn, &daOwl_c::UpdateReturn);
