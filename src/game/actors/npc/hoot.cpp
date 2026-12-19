enum daOwl_c_AssetId {
    ASSET_OWL_BMD = 0x03cb,
    ASSET_OWL_FLY_1_BCA = 0x03cc,
    ASSET_OWL_FLY_2_BCA = 0x03cd,
    ASSET_OWL_FLY_FREE_BCA = 0x03ce
};

#pragma defer_codegen off

#include "game/game_decls.h"

#define OWL_ENTER_CARRYING_STATE_TIMER_FRAMES 30
#define OWL_UPDATE_HOVER_STATE_TIMER_FRAMES 50

#define OWL_MSG_UPDATE_HOVER 0xa2

#define OWL_POS_SHIFT 3

int sOwlRiderOffset[3] = {0, 0xfffe0000, 0};
#include "game/actors/npc/hoot.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/file/shared_file_ref.h"
#include "game/player/player_actor.h"
#include "nitro/fx/fx_types.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/calc.h"
#include "engine/math/course_random.h"
#include "audio/sound_player.h"
#include "audio/sound_ids.h"
#include "game/stage/area_ids.h"

#define OWL_SHADOW_ALPHA 15
#define OWL_FLAP_FRAME 2
#define OWL_GRIP_FLAP_FRAMES 10
#define OWL_TURN_DIVISOR 0xa
#define OWL_WANDER_RANDOM_MASK 0x3f
#define OWL_BOB_PHASE_STEP 0x200
#define OWL_BOB_AMPLITUDE FX32_CONST(100)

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

#define OWL_FRAME(o)        ((u16)((o)->mAnmModel.currFrame >> 12))

extern signed char gCurrentSublevel;
extern unsigned char gCurrentStarId;
void PlayBank3SoundAtPosition(unsigned int a, const Vector3 *pos);
int IsStarCollectedInCurLevel(int);
extern "C" {
int GetOwlGripState(void *c);
}

static inline int IsPlayerActor(dActor_c *actor) {
    return actor->actorID == ACTOR_PLAYER;
}

daOwl_c::~daOwl_c()
{
}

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

int daOwl_c::EnterReturn() {
    mOwlScratch = 0;
    mStateTimer = 0;
    mAnimSpeed = FX32_CONST(2);
    mAnmModel.SetAnim((BCA_File *)gOwlFly1AnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    return 1;
}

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
    if (rider == 0 || (rider != 0 && (rider)->GetOwlGripState() < 0)) {
        mRider = 0;
        mOwlScratch = 0;
        mStateTimer = 0;
        ChangeState(OWL_STATE_RETURN);
    }
    return 1;
}

int daOwl_c::EnterCarrying() {
    mStateTimer = OWL_ENTER_CARRYING_STATE_TIMER_FRAMES;
    mOwlScratch = 0;
    mAnmModel.SetAnim((BCA_File *)gOwlFly1AnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    mAnimSpeed = FX32_CONST(2);
    return 1;
}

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

    Vector3 step(0, 0, FX32_CONST(5));
    Vector3 unused(0, 0, 0);

    mOwlScratch += OWL_BOB_PHASE_STEP;
    ApproachLinear(mPos.y, mAnchor.y + FX_MUL(FX_SinIdx((u16)(s16)mOwlScratch >> 4), OWL_BOB_AMPLITUDE), FX32_CONST(3));

    Matrix4x3_FromRotationY(&gScratchMtx, mPrevAngle.y);
    MTX_MultVec43(&step, &gScratchMtx, &mSpeed);
    return 1;
}

int daOwl_c::EnterHover() {
    mAnmModel.SetAnim((BCA_File *)gOwlFlyFreeAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    mWanderAngleY = (((u32)RandomIntInternal(&gActorRng.value) >> 8) << 0xc);
    mStateTimer = (((u32)RandomIntInternal(&gActorRng.value) >> 8) & OWL_WANDER_RANDOM_MASK) + OWL_UPDATE_HOVER_STATE_TIMER_FRAMES;
    mAnimSpeed = FX32_ONE;
    return 1;
}

int daOwl_c::UpdateTalk() {
    if (mTalkTarget == 0) {
        ChangeState(OWL_STATE_HOVER);
        return 1;
    }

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

int daOwl_c::EnterTalk() {
    mSpeed.x = 0;
    mSpeed.y = 0;
    mSpeed.z = 0;
    mAnmModel.SetAnim((BCA_File *)gOwlFlyFreeAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    return 1;
}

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

int daOwl_c::EnterDormant() {
    mAnmModel.SetAnim((BCA_File *)gOwlFlyFreeAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    return 1;
}

int daOwl_c::ChangeState(State *state) {
    mCurrentState = state;
    State *s = mCurrentState;
    if (s->mEnter == 0)
        return 1;
    return (this->*(s->mEnter))();
}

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

ModelFile gOwlModelFile(ASSET_OWL_BMD);
AnimFile gOwlFly1AnimationFile(ASSET_OWL_FLY_1_BCA);
AnimFile gOwlFly2AnimationFile(ASSET_OWL_FLY_2_BCA);
AnimFile gOwlFlyFreeAnimationFile(ASSET_OWL_FLY_FREE_BCA);

OwlState sDormantState(&daOwl_c::EnterDormant, &daOwl_c::UpdateDormant);
OwlState sOwlTalkState(&daOwl_c::EnterTalk, &daOwl_c::UpdateTalk);
OwlState sOwlHoverState(&daOwl_c::EnterHover, &daOwl_c::UpdateHover);
OwlState sCarryingState(&daOwl_c::EnterCarrying, &daOwl_c::UpdateCarrying);
OwlState sOwlReturnState(&daOwl_c::EnterReturn, &daOwl_c::UpdateReturn);
