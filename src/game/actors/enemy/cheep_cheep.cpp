#include "game/game_common.h"
#include "game/actors/enemy/cheep_cheep.h"
#include "game/player/player_actor.h"
#include "engine/file/shared_file_ref.h"
#include "engine/animation/frame_control.h"
#include "game/game_decls.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/course_random.h"

#define PUKUPUKU_DIRECTION_MASK 0xf
#define PUKUPUKU_PHASE_TIMER_RANDOM_MASK 0x3f
#define PUKUPUKU_PHASE_TIMER_MIN 50
#define PUKUPUKU_STATE_SWIM_STATE_TIMER_FRAMES 50

#define PUKUPUKU_POS_SHIFT 3

#define MFLAG_YOSHI_MOUTH_B 0x40000

#define ACTOR_PLAYER 191

typedef void (dEnemyBase_c::*PukuMainPMF)();
struct PukuMainView {
    char enter[8];
    PukuMainPMF main;
};

typedef int (daPukupuku_c::*PukuStateEntry)();
struct PukuStateRow {
    PukuStateEntry enter, update;
};

struct PukuBodyOffset {
    fx32 x, y, z;
};

extern ModelFile gPukupukuModelFile;
extern AnimFile gPukupukuSwimAnimationFile;
extern PukuStateRow sPukupukuSwimState;
extern PukuStateRow sPukupukuPauseState;

extern PukuBodyOffset sPukupukuColliderOffset;

int *daPukupuku_c_classInit(void) {
    return (int *)new daPukupuku_c;
}

int daPukupuku_c::InitResources() {
    struct BMD_File *bmd;
    struct Vector3 v;

    bmd = (struct BMD_File *)dExtSimpleModel_c::LoadFile(gPukupukuModelFile);
    mAnmModel.SetFile(bmd, 1, -1);

    dExtFrameCtrl_c::LoadFile(gPukupukuSwimAnimationFile);

    v.x = sPukupukuColliderOffset.x;
    v.y = sPukupukuColliderOffset.y;
    v.z = sPukupukuColliderOffset.z;
    mdCcAcPos_c.Init(this, v, FX32_CONST(50), FX32_CONST(60), DCC_CHAR_PROJECTILE | DCC_ENEMY, DCC_YOSHI_TONGUE);

    mHomePos.x = mPos.x;
    mHomePos.y = mPos.y;
    mHomePos.z = mPos.z;
    mAngle.y = mPrevAngle.y;
    mWithMeshClsn.Init(this, FX32_CONST(30), FX32_CONST(30), 0, 0);

    mAnmModel.SetAnim((BCA_File *)gPukupukuSwimAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);

    SetState((PukuStatePMF *)&sPukupukuSwimState);
    return 1;
}

int daPukupuku_c::Behavior() {
    if (UpdateYoshiEat(mWithMeshClsn) != 0) {
        mdCcAcPos_c.Clear();
        if (mEatenByYoshi != 0) {
            if (mSpitOutTimer == 0) {
                mdCcAcPos_c.Update();
            }
        }
        UpdateModelMatrix();
        return 1;
    }

    DecIfAbove0_Short(&mStateTimer);
    UpdatePos(&mdCcAcPos_c);
    {
        PukuMainView *q = (PukuMainView *)mState;
        if (q->main != 0)
            (this->*(q->main))();
    }
    mAngle.y = mPrevAngle.y;
    mAnmModel.speed = FX32_ONE;
    static_cast<dExtFrameCtrl_c &>(mAnmModel).Advance();
    UpdateModelMatrix();
    CheckPlayerHit();
    mdCcAcPos_c.Clear();
    {
        daPly_c *p = ClosestPlayer();
        if (p != 0 && p->mIsVanish == 0) {
            mdCcAcPos_c.Update();
        }
    }
    return 1;
}

static inline int IsInYoshiMouth(dActor_c *actor) {
    return (actor->mFlags & MFLAG_YOSHI_MOUTH_B) != 0;
}

int daPukupuku_c::Render() {
    if (IsInYoshiMouth(this))
        return 1;
    mAnmModel.Render(0);
    return 1;
}

void daPukupuku_c::OnPendingDestroy() {}

int daPukupuku_c::CleanupResources() {
    gPukupukuModelFile.Release();
    gPukupukuSwimAnimationFile.Release();
    return 1;
}

void daPukupuku_c::UpdateModelMatrix() {
    Vector3 v;
    Vec3_Asr(&v, &mPos, PUKUPUKU_POS_SHIFT);
    Matrix4x3_FromTranslation(&gScratchMtx, v.x, v.y, v.z);
    Matrix4x3_ApplyInPlaceToRotationXYZExt(&gScratchMtx, mAngle.x, mAngle.y, mAngle.z);
    mAnmModel.mat4x3 = gScratchMtx;
}

struct PukuStateC {};
int daPukupuku_c::SetState(PukuStatePMF *p) {
    mState = p;
    PukuStatePMF *q = mState;
    if (*q == 0)
        return 1;
    return (((PukuStateC *)this)->**q)();
}

int daPukupuku_c::InitStateSwim() {
    unsigned int r = RandomIntInternal(&gActorRng.value);
    mTargetAngleY = ((r >> 8) & PUKUPUKU_DIRECTION_MASK) << 0xc;
    r = RandomIntInternal(&gActorRng.value);
    mStateTimer = (s16)(((r >> 8) & PUKUPUKU_PHASE_TIMER_RANDOM_MASK) + PUKUPUKU_PHASE_TIMER_MIN);
    mHorzSpeed = FX32_CONST(5);
    return 1;
}

int daPukupuku_c::StateSwim() {
    if (Vec3_Dist(&mPos, &mHomePos) > FX32_CONST(1000)) {
        mStateTimer = PUKUPUKU_STATE_SWIM_STATE_TIMER_FRAMES;
        mTargetAngleY = Vec3_HorzAngle(&mPos, &mHomePos);
    }
    ApproachAngle(&mPrevAngle.y, mTargetAngleY, 1, DEG(1.40625), DEG(2.8125));
    if (mStateTimer == 0)
        SetState((PukuStatePMF *)&sPukupukuPauseState);
    return 1;
}

int daPukupuku_c::InitStatePause() {
    unsigned int r = RandomIntInternal(&gActorRng.value);
    mStateTimer = (s16)(((r >> 8) & PUKUPUKU_PHASE_TIMER_RANDOM_MASK) + PUKUPUKU_PHASE_TIMER_MIN);
    mHorzSpeed = 0;
    return 1;
}

int daPukupuku_c::StatePause() {
    if (mStateTimer == 0) {
        SetState((PukuStatePMF *)&sPukupukuSwimState);
    }
    return 1;
}

static inline int IsPlayerActor(dActor_c *actor) {
    return actor->actorID == ACTOR_PLAYER;
}

void daPukupuku_c::CheckPlayerHit() {
    Vector3 v;
    v.x = sPukupukuColliderOffset.x;
    v.y = sPukupukuColliderOffset.y;
    v.z = sPukupukuColliderOffset.z;
    mdCcAcPos_c.SetPosRelativeToActor(v);
    {
        unsigned int id = mdCcAcPos_c.otherOwner;
        if (id == 0)
            return;
        {
            daPly_c *a = (daPly_c *)dActor_c::FindWithID(id);
            if (!IsPlayerActor(a))
                return;
            if (a->mIsVanish != 0)
                return;
            {
                Vector3 hv;
                hv.x = mPos.x;
                hv.y = mPos.y;
                hv.z = mPos.z;
                a->Hurt(hv, 1, FX32_CONST(12), 1, 0, 1);
            }
        }
    }
}

enum daPukupuku_c_AssetId {
    ASSET_PUKUPUKU_BMD = 0x0418,
    ASSET_PUKUPUKU_SWIM_BCA = 0x0419
};

ModelFile gPukupukuModelFile(ASSET_PUKUPUKU_BMD);
AnimFile gPukupukuSwimAnimationFile(ASSET_PUKUPUKU_SWIM_BCA);
PukuStateRow sPukupukuSwimState = {&daPukupuku_c::InitStateSwim, &daPukupuku_c::StateSwim};
PukuStateRow sPukupukuPauseState = {&daPukupuku_c::InitStatePause, &daPukupuku_c::StatePause};

PukuBodyOffset sPukupukuColliderOffset = {0, -0x1e000, 0};
