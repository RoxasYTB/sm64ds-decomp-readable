enum daPopoi_c_AssetId {
    ASSET_POPOI_BMD = 0x040d,
    ASSET_POPOI_ATTACK_BCA = 0x040e,
    ASSET_POPOI_MOVE1_BCA = 0x040f,
    ASSET_POPOI_MOVE2_BCA = 0x0410
};

#include "game/game_common.h"
#include "base_types.h"
#include "game/actors/enemy/heave_ho.h"
#include "engine/model/model_simple.h"
#include "game/player/player_actor.h"
#include "engine/animation/frame_control.h"
#include "engine/collision/surface_attributes.h"
#include "engine/collision/terrain_query_ray.h"
#include "engine/file/shared_file_ref.h"
#include "audio/sound_player.h"
#include "game/game_decls.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/calc.h"
#include "engine/math/course_random.h"
#include "engine/math/matrix_stack.h"
#include "game/stage/area_ids.h"

#define POPOI_UPDATE_WANDER_STATE_TIMER_FRAMES 20
#define POPOI_CLIFF_MAX_SLOPE 0x2888
#define POPOI_MAX_FLOOR_PITCH 0x100
#define POPOI_WALL_CLSN_MODE 2
#define POPOI_HEADING_MASK 0xf
#define POPOI_DURATION_RANDOM_MASK 0x3f
#define POPOI_DURATION_BASE_FRAMES 170
#define POPOI_RETURN_TIMER_FRAMES 100
#define POPOI_TURN_AWAY_RATE 0x500
#define POPOI_TURN_AWAY_DONE_ANGLE 0x100
#define POPOI_CHASE_SLOWDOWN_STEP 20
#define POPOI_CHASE_SLOWDOWN_BASE 5
#define POPOI_THROW_HORZ_SPEED FX32_CONST(40)
#define POPOI_THROW_VERT_SPEED FX32_CONST(112)
#define POPOI_ENTER_PAUSE_STATE_TIMER_FRAMES 70
#define POPOI_UPDATE_TURN_AWAY_STATE_COOLDOWN_FRAMES 30

typedef int (daPopoi_c::*PopoiPMF)();

struct daPopoi_StateRecord {
    int (daPopoi_c::*enter)();
    int (daPopoi_c::*update)();
};

struct PopoiTurnAwayRec {
    daPopoi_StateRecord state;
    u8 tailFill[0x18];

    PopoiTurnAwayRec()
    {
        state.enter = &daPopoi_c::EnterTurnAwayState;
        state.update = &daPopoi_c::UpdateTurnAwayState;
    }
};

extern ModelFile gPopoiModelFile;
extern AnimFile gPopoiAttackAnimationFile;
extern AnimFile gPopoiMove1AnimationFile;
extern AnimFile gPopoiMove2AnimationFile;
extern daPopoi_StateRecord sPopoiWanderState;
extern daPopoi_StateRecord sPopoiPauseState;
extern daPopoi_StateRecord sPopoiChaseState;
extern PopoiTurnAwayRec sPopoiTurnAwayState;
extern daPopoi_StateRecord sGrabState;

extern "C" {
extern int gWaterHeight;
extern signed char gCurrentSublevel;
extern Vector3 sPopoiSensorOffset;
}
void PlayBank3SoundAtPosition(unsigned int id, const Vector3 *pos);

static inline int IsPlayerActor(dActor_c *actor) {
    return actor->actorID == daPopoi_ACTOR_PLAYER;
}

static inline int IsNoControl(daPly_c *player) {
    return player->mIsNoControl != 0;
}

int *daPopoi_c_classInit(void) {
    return (int *)new daPopoi_c;
}

int daPopoi_c::InitResources()
{
    Vector3 v;
    mAnmModel.SetFile(dExtSimpleModel_c::LoadFile(gPopoiModelFile), 1, -1);
    dExtFrameCtrl_c::LoadFile(gPopoiAttackAnimationFile);
    dExtFrameCtrl_c::LoadFile(gPopoiMove1AnimationFile);
    dExtFrameCtrl_c::LoadFile(gPopoiMove2AnimationFile);
    mVertAccel = -FX32_CONST(1.0);
    mTerminalVelocity = -FX32_CONST(30);
    mdCcAc_c.Init(this, FX32_CONST(82), FX32_CONST(82), DCC_CHAR_PROJECTILE | DCC_PLAYER_INTERACT, 0);
    v.x = sPopoiSensorOffset.x;
    v.y = sPopoiSensorOffset.y;
    v.z = sPopoiSensorOffset.z;
    mdCcAcPos_c.Init(this, v, FX32_CONST(84), FX32_CONST(50), DCC_CHAR_PROJECTILE | DCC_ENEMY, 0);
    mAngle.y = mPrevAngle.y;
    mWithMeshClsn.Init(this, FX32_CONST(100), FX32_CONST(100), 0, 0);
    mCaughtPlayer = 0;
    mHomePos.x = mPos.x;
    mHomePos.y = mPos.y;
    mHomePos.z = mPos.z;
    mAnmModel.speed = FX32_ONE;
    mSavedPos.x = mPos.x;
    mSavedPos.y = mPos.y;
    mSavedPos.z = mPos.z;
    ChangeState(&sPopoiWanderState);
    return 1;
}

int daPopoi_c::Behavior()
{
    int goingOffCliff;
    Vector3 floorNormal;
    int slope;
    daPopoi_StateRecord *state;

    if (mPos.y < gWaterHeight) {
        mPos.x = mHomePos.x;
        mPos.y = mHomePos.y;
        mPos.z = mHomePos.z;
        return 1;
    }

    DecIfAbove0_Short(&mStateTimer);
    DecIfAbove0_Short(&mCooldown);

    state = mState;
    if (state->update != 0)
        (this->*state->update)();

    UpdatePos(&mdCcAcPos_c);

    slope = 0;
    if (mWithMeshClsn.IsOnGround()) {
        dBgPi *floorResult = mWithMeshClsn.GetFloorResult();
        floorResult->surface.CopyNormalTo(floorNormal);
        slope = GetPitchAlongHeading(&floorNormal, mAngle.y);
    }

    goingOffCliff = IsGoingOffCliff(mWithMeshClsn, FX32_CONST(60), POPOI_CLIFF_MAX_SLOPE, 0, 1, FX32_CONST(50));
    if (goingOffCliff != 0 || (slope < 0 ? (s16)-slope : slope) > POPOI_MAX_FLOOR_PITCH) {
        mPos.x = mSavedPos.x;
        mPos.y = mSavedPos.y;
        mPos.z = mSavedPos.z;
    }
    mSavedPos.x = mPos.x;
    mSavedPos.y = mPos.y;
    mSavedPos.z = mPos.z;
    UpdateWMClsn(mWithMeshClsn, POPOI_WALL_CLSN_MODE);

    mAngle.y = mPrevAngle.y;
    UpdateModelTransform();

    if (mWithMeshClsn.IsOnGround() && mState != &sGrabState) {
        TryGrabPlayer();
    }
    mdCcAc_c.Clear();
    mdCcAc_c.Update();
    mdCcAcPos_c.Clear();
    mdCcAcPos_c.Update();

    mAnmModel.Advance();
    return 1;
}

int daPopoi_c::Render()
{
    if (mPos.y < gWaterHeight)
        return 1;
    mAnmModel.Render(0);
    return 1;
}

void daPopoi_c::OnPendingDestroy()
{
}

int daPopoi_c::CleanupResources()
{
    gPopoiModelFile.Release();
    gPopoiAttackAnimationFile.Release();
    gPopoiMove1AnimationFile.Release();
    gPopoiMove2AnimationFile.Release();
    return 1;
}

void daPopoi_c::UpdateModelTransform() {
    Matrix4x3_FromRotationY(&mAnmModel.mat4x3, mAngle.y);
    mAnmModel.mat4x3.t.x = mPos.x >> 3;
    mAnmModel.mat4x3.t.y = mPos.y >> 3;
    mAnmModel.mat4x3.t.z = mPos.z >> 3;
}

int daPopoi_c::ChangeState(daPopoi_StateRecord *next) {
    mState = next;

    if (mState->enter == 0) return 1;
    return (this->*mState->enter)();
}

int daPopoi_c::EnterWanderState() {
    mTargetAngleY = ((((unsigned int)RandomIntInternal(&gActorRng.value) >> 8) & POPOI_HEADING_MASK) << 0xc);
    mStateTimer = ((((unsigned int)RandomIntInternal(&gActorRng.value) >> 8) & POPOI_DURATION_RANDOM_MASK) + POPOI_DURATION_BASE_FRAMES);
    mAnmModel.speed = FX32_ONE;
    mHorzSpeed = FX32_CONST(8);
    mUnusedWord = 0;
    mAnmModel.SetAnim((BCA_File *)gPopoiMove1AnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    return 1;
}

int daPopoi_c::UpdateWanderState() {
    int dist;
    daPly_c *player;
    struct Vector3 pp;

    dist = Vec3_Dist(&mPos, &mHomePos);
    mSoundHandle = Sound::PlayLong(mSoundHandle, NCS_SEQARC_SCENE, daPopoi_SND_MOVE_LOOP, mCamSpacePos, 0);

    if (IsBlockedAhead() != 0) {
        ChangeState(&sPopoiTurnAwayState.state);
        return 1;
    }

    if (mWithMeshClsn.IsOnWall() != 0) {
        mPos.x = mSavedPos.x;
        mPos.y = mSavedPos.y;
        mPos.z = mSavedPos.z;
    }

    if (dist > FX32_CONST(500)) {
        mTargetAngleY = Vec3_HorzAngle(&mPos, &mHomePos);
        if (mStateTimer < POPOI_UPDATE_WANDER_STATE_TIMER_FRAMES)
            mStateTimer = POPOI_UPDATE_WANDER_STATE_TIMER_FRAMES;
        ApproachLinear(mPrevAngle.y, mTargetAngleY, DEG(5.625));
    }
    ApproachLinear(mPrevAngle.y, mTargetAngleY, DEG(1.40625));

    if (mStateTimer < POPOI_RETURN_TIMER_FRAMES)
        mAnmModel.speed = FX32_ONE / (POPOI_RETURN_TIMER_FRAMES - mStateTimer);

    if (mStateTimer == 0) {
        ChangeState(&sPopoiPauseState);
        return 1;
    }

    if (mCooldown != 0)
        return 1;

    player = ClosestPlayer();
    if (player != 0) {
        struct Vector3 *src = &player->mPos;
        pp.x = src->x;
        pp.y = src->y;
        pp.z = src->z;
        if (Vec3_Dist(&mHomePos, &pp) < FX32_CONST(1000) && player->mIsMetal == 0 && player->mIsMega == 0 &&
            player->GetHurtState() < 0) {
            ChangeState(&sPopoiChaseState);
            return 1;
        }
    }
    return 1;
}

int daPopoi_c::EnterPauseState() {
    mHorzSpeed = 0;
    mStateTimer = POPOI_ENTER_PAUSE_STATE_TIMER_FRAMES;
    mAnmModel.speed = FX32_ONE;
    mAnmModel.SetAnim((BCA_File *)gPopoiMove2AnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    return 1;
}

int daPopoi_c::UpdatePauseState() {
    unsigned short timer = mStateTimer;
    if (timer == 0) {
        ChangeState(&sPopoiWanderState);
    }
    return 1;
}

int daPopoi_c::EnterTurnAwayState() {
    mTargetAngleY = mAngle.y + DEG(90);
    mAnmModel.speed = FX32_ONE;
    mAnmModel.SetAnim((BCA_File *)gPopoiMove1AnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    return 1;
}

int daPopoi_c::UpdateTurnAwayState() {
    ApproachLinear(mPrevAngle.y, mTargetAngleY, POPOI_TURN_AWAY_RATE);
    int diff = AngleDiff(mPrevAngle.y, mTargetAngleY);
    if (diff < POPOI_TURN_AWAY_DONE_ANGLE) {
        mCooldown = POPOI_UPDATE_TURN_AWAY_STATE_COOLDOWN_FRAMES;
        ChangeState(&sPopoiWanderState);
    }
    return 1;
}

int daPopoi_c::EnterChaseState() {
    mStateTimer = (((unsigned int)RandomIntInternal(&gActorRng.value) >> 8 & POPOI_DURATION_RANDOM_MASK) + POPOI_DURATION_BASE_FRAMES);
    mHorzSpeed = FX32_CONST(6);
    mTurnRate = 0;
    mUnusedWord = 0;
    mAnmModel.speed = FX32_CONST(2);
    mAnmModel.SetAnim((BCA_File *)gPopoiMove1AnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    return 1;
}

int daPopoi_c::UpdateChaseState() {
    struct Vector3 pv;
    struct Vector3 *pp;
    int dist;
    daPly_c *p;
    unsigned short spd;

    dist = Vec3_Dist(&mPos, &mHomePos);

    if (IsBlockedAhead() != 0) {
        ChangeState(&sPopoiTurnAwayState.state);
        return 1;
    }

    if (mWithMeshClsn.IsOnWall() != 0) {
        mPos.x = mSavedPos.x;
        mPos.y = mSavedPos.y;
        mPos.z = mSavedPos.z;
    }

    p = ClosestPlayer();
    if (p != 0) {
        pp = &p->mPos;
        pv.x = pp->x;
        pv.y = pp->y;
        pv.z = pp->z;
        mTargetAngleY = Vec3_HorzAngle(&mPos, &pv);
    }

    ApproachLinear(mPrevAngle.y, mTargetAngleY, mTurnRate);
    ApproachLinear(mTurnRate, DEG(8.4375), DEG(1.40625));

    mSoundHandle = Sound::PlayLong(mSoundHandle, NCS_SEQARC_SCENE, daPopoi_SND_MOVE_LOOP, mCamSpacePos, 0);

    spd = mStateTimer;
    if (spd < POPOI_RETURN_TIMER_FRAMES) {
        mAnmModel.speed = FX32_CONST(1) / (POPOI_CHASE_SLOWDOWN_BASE - spd / POPOI_CHASE_SLOWDOWN_STEP);
    }

    if (dist > FX32_CONST(1500) || mStateTimer == 0 || IsBlockedAhead() != 0)
        ChangeState(&sPopoiPauseState);

    return 1;
}

int daPopoi_c::EnterGrabState() {
    mHorzSpeed = 0;
    mAnmModel.speed = FX32_ONE;
    mAnmModel.SetAnim((BCA_File *)gPopoiAttackAnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
    return 1;
}

int daPopoi_c::UpdateGrabState() {
    Vector3 v;
    daPly_c *a;
    if (mCaughtPlayer != 0) {
        v.x = sPopoiSensorOffset.x;
        v.y = sPopoiSensorOffset.y;
        v.z = sPopoiSensorOffset.z;
        mdCcAcPos_c.SetPosRelativeToActor(v);
        if (mdCcAcPos_c.otherOwner != 0) {
            a = (daPly_c *)dActor_c::FindWithID(mdCcAcPos_c.otherOwner);
            if (a != 0) {
                if (a == mCaughtPlayer) {
                    if (a->mIsMetal == 0) {
                        if (a->mIsMega == 0) {
                            if (!IsNoControl(a)) {
                                if (a->GetHurtState() < 0) {
                                    if ((a)->KnockBack(POPOI_THROW_HORZ_SPEED, POPOI_THROW_VERT_SPEED,
                                                       (short)(mAngle.y + DEG(180))) != 0) {
                                        mCaughtPlayer = 0;
                                        PlayBank3SoundAtPosition(daPopoi_SND_THROW_PLAYER, &mCamSpacePos);
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    if (mAnmModel.Finished() != 0) {
        ChangeState(&sPopoiPauseState);
    }
    return 1;
}

void daPopoi_c::TryGrabPlayer() {
    Vector3 v;
    daPly_c *a;
    v.x = sPopoiSensorOffset.x;
    v.y = sPopoiSensorOffset.y;
    v.z = sPopoiSensorOffset.z;
    mdCcAcPos_c.SetPosRelativeToActor(v);
    if (mdCcAcPos_c.otherOwner == 0) return;
    a = (daPly_c *)dActor_c::FindWithID(mdCcAcPos_c.otherOwner);
    if (a == 0) return;
    if (!IsPlayerActor(a))
        return;
    if (a->mIsMetal == 1)
        return;
    if (a->mIsMega == 1)
        return;
    if (IsNoControl(a) == 1)
        return;
    if (a->GetHurtState() >= 0) return;
    if (a->IsCollectingCap() != 0) return;
    mCaughtPlayer = a;
    ChangeState(&sGrabState);
}

int daPopoi_c::IsBlockedAhead() {
    int y;

    if (gCurrentSublevel == SUBLEVEL_VS_CROSS) {
        dBgCh_Lin ray1;
        dBgCh_Lin ray2;
        Vector3 start;
        Vector3 end;
        Vector3 dir;
        Vector3 out;

        start.x = 0;
        start.y = 0;
        start.z = 0;
        end.x = 0;
        end.y = 0;
        end.z = 0;
        dir.x = 0;
        dir.y = 0;
        dir.z = 0;
        out.x = 0;
        out.y = 0;
        out.z = 0;

        start.x = mPos.x;
        y = mPos.y;
        start.y = y;
        start.z = mPos.z;
        start.y = y + FX32_CONST(40);
        dir.z = FX32_CONST(200);
        Matrix4x3_FromRotationY(&gScratchMtx, mAngle.y);
        MTX_MultVec43(&dir, &gScratchMtx, &out);
        {
            int sx = start.x;
            int ox = out.x;
            int sy = start.y;
            int sz = start.z;
            int oy;
            int oz;
            end.x = sx;
            end.x = sx + ox;
            oy = out.y;
            oz = out.z;
            end.y = sy;
            end.y = sy + oy;
            end.z = sz;
            end.z = sz + oz;
        }
        ray1.SetObjAndLine(start, end, this);

        start.x = mPos.x;
        y = mPos.y;
        start.y = y;
        start.z = mPos.z;
        start.y = y + FX32_CONST(40);
        dir.x = 0;
        dir.y = 0;
        dir.z = FX32_CONST(44);
        Matrix4x3_FromRotationY(&gScratchMtx, mAngle.y);
        Matrix4x3_ApplyInPlaceToRotationX(&gScratchMtx, DEG(67.5));
        MTX_MultVec43(&dir, &gScratchMtx, &out);
        {
            int sx = start.x;
            int ox = out.x;
            int sy = start.y;
            int sz = start.z;
            int oy;
            int oz;
            end.x = sx;
            end.x = sx + ox;
            oy = out.y;
            oz = out.z;
            end.y = sy;
            end.y = sy + oy;
            end.z = sz;
            end.z = sz + oz;
        }
        ray2.SetObjAndLine(start, end, this);

        if (ray1.DetectClsn() != 0 || ray2.DetectClsn() == 0) {
            mPos.x = mSavedPos.x;
            mPos.y = mSavedPos.y;
            mPos.z = mSavedPos.z;
            mHorzSpeed = 0;
            return 1;
        }
    }
    return 0;
}

ModelFile gPopoiModelFile(ASSET_POPOI_BMD);
AnimFile gPopoiAttackAnimationFile(ASSET_POPOI_ATTACK_BCA);
AnimFile gPopoiMove1AnimationFile(ASSET_POPOI_MOVE1_BCA);
AnimFile gPopoiMove2AnimationFile(ASSET_POPOI_MOVE2_BCA);

daPopoi_StateRecord sPopoiWanderState = {
    &daPopoi_c::EnterWanderState,
    &daPopoi_c::UpdateWanderState,
};

daPopoi_StateRecord sPopoiPauseState = {
    &daPopoi_c::EnterPauseState,
    &daPopoi_c::UpdatePauseState,
};

daPopoi_StateRecord sPopoiChaseState = {
    &daPopoi_c::EnterChaseState,
    &daPopoi_c::UpdateChaseState,
};

PopoiTurnAwayRec sPopoiTurnAwayState;

daPopoi_StateRecord sGrabState = {
    &daPopoi_c::EnterGrabState,
    &daPopoi_c::UpdateGrabState,
};
