#include "engine/collision/surface_params.h"
#include "game/actors/enemy/mad_piano.h"
#include "game/actors/enemy/mad_piano_resources.h"
#include "engine/file/shared_file_ref.h"
#include "game/player/player_actor.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "audio/sound_player.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "audio/sound_ids.h"

#define PIANO_DIST_NONE 0x7fffffff

#define PIANO_HURT_DAMAGE 3

#define PIANO_NUM_CYLINDER_CLSN 2

#define PIANO_INIT_STATE_ATTACK_ATTACK_TIMER_FRAMES 30

#define PIANO_CLSN_SCALE 0x199

#define PIANO_SHADOW_ALPHA 15
#define PIANO_CLSN_REACH FX32_CONST(36)
#define PIANO_TURN_STEP 0x200

#define ACTOR_PLAYER 191

extern ModelFile sPianoModelFile;
extern ClsnFile sPianoCollisionFile;
extern AnimFile sPianoAttackAnimationFile;
CLPS_Block sPianoClpsBlock = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x0001,
    {{CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 0, CLPS_CAMERA_PASS_THROUGH), CLPS_NO_PATH}, CLPS_UNUSED_ENTRY, CLPS_UNUSED_ENTRY},
};

daPiano_c *daPiano_c_classInit() {
    return new daPiano_c();
}

int daPiano_c::InitResources() {
    int i;
    dCcAcPos_c *cylinder;
    void *f;

    f = dExtSimpleModel_c::LoadFile(sPianoModelFile);
    mAnmModel.SetFile((BMD_File *)f, 1, -1);
    mShadowModel1.InitCuboid();
    mShadowModel2.InitCuboid();
    mShadowModel3.InitCylinder();
    f = dExtFrameCtrl_c::LoadFile(sPianoAttackAnimationFile);
    mAnmModel.SetAnim((BCA_File *)f, ANIM_LOOP, FX32_ONE, 0);
    mVertAccel = -FX32_CONST(2);
    mTerminalVelocity = -FX32_CONST(60);
    mHomePos.x = mPos.x;
    mHomePos.y = mPos.y;
    mHomePos.z = mPos.z;
    mWithMeshClsn.Init(this, FX32_CONST(345), FX32_CONST(345), 0, 0);
    for (i = 0, cylinder = mCylinderClsn; i < PIANO_NUM_CYLINDER_CLSN; i++) {
        cylinder->Init(this, mPos, FX32_CONST(155), FX32_CONST(250), DCC_CHAR_PROJECTILE | DCC_ENEMY, 0);
        cylinder++;
    }
    f = dBgW_Kc::LoadFile(sPianoCollisionFile);
    mMeshCollider.SetFile((KCL_File *)f, mClsnMat, PIANO_CLSN_SCALE, mAngle.y, sPianoClpsBlock);
    UpdateModelMatrix();
    UpdateClsnMatrix();
    UpdateShadows();
    return 1;
}

int daPiano_c::Behavior() {
    CallStateBehavior();
    UpdatePos(0);
    if (Vec3_HorzDist(&mHomePos, &mPos) > FX32_CONST(384)) {
        mPos.x = mPrevPos.x;
        mPos.y = mPrevPos.y;
        mPos.z = mPrevPos.z;
    }
    if (mPos.y <= mMinPosY)
        mPos.y = mMinPosY;
    dBgCh_Actr_UpdateContinuous_Veneer(&mWithMeshClsn);
    mWithMeshClsn.SetRadius(FX32_CONST(345));
    mWithMeshClsn.SetHeight(FX32_CONST(345));
    if (ClosestPlayer()->mIsVanish != 0) {
        if (mMeshCollider.IsEnabled())
            mMeshCollider.Disable();
    } else {
        IsClsnInRange(FX32_CONST(500), 0);
    }
    UpdateModelMatrix();
    UpdateClsnMatrix();
    UpdateShadows();
    return 1;
}

int daPiano_c::Render() {
    mAnmModel.Render(0);
    return 1;
}

int daPiano_c::CleanupResources() {
    if (mMeshCollider.IsEnabled()) {
        mMeshCollider.Disable();
    }
    sPianoModelFile.Release();
    sPianoAttackAnimationFile.Release();
    sPianoCollisionFile.Release();
    return 1;
}

typedef void (daPiano_c::*PianoPMF)();
struct PianoStateEntry {
    PianoPMF pmf[2];
};
extern PianoStateEntry sPianoStates[2];

enum PianoState { kStateSearch = 0, kStateAttack = 1 };

void daPiano_c::CallStateBehavior() {
    int cur = mStateIdx;
    (this->*sPianoStates[cur].pmf[1])();
}

void daPiano_c::SetState(int state) {
    mStateIdx = state;
    int cur = mStateIdx;
    (this->*sPianoStates[cur].pmf[0])();
}

int daPiano_c::IsTargetMoving(dActor_c *cand) {
    if (cand->mSpeed.y > FX32_CONST(20) || cand->mHorzSpeed > FX32_CONST(20))
        return 1;
    return 0;
}

void daPiano_c::InitStateSearch() {
    this->mHorzSpeed = 0;
}

void daPiano_c::StateSearch() {
    extern unsigned char gNumPlayers;
    extern daPly_c *gPlayers[];

    Vector3 tip;
    Vector3 v;
    int bestDist;
    int i;
    daPly_c *cand;
    int dist;
    int j;

    bestDist = PIANO_DIST_NONE;
    for (i = 0; i < gNumPlayers; i++) {
        cand = gPlayers[i];
        if (cand == 0)
            continue;
        Vec3_Sub(&v, &this->mPos, &cand->mPos);
        dist = VEC_Mag(&v);
        if (IsTargetMoving(cand) != 0 && dist < FX32_CONST(500) && dist < bestDist) {
            this->mTarget = cand;
            SetState(kStateAttack);
            return;
        }
    }

    tip = this->mPos;
    tip.x += FX_MUL(FX_SinIdx((u16)this->mAngle.y >> 4), PIANO_CLSN_REACH);
    tip.z += FX_MUL(FX_CosIdx((u16)this->mAngle.y >> 4), PIANO_CLSN_REACH);

    this->mCylinderClsn[0].pos = this->mPos;
    this->mCylinderClsn[1].pos = tip;

    for (j = 0; j < PIANO_NUM_CYLINDER_CLSN; j++) {
        this->mCylinderClsn[j].radius = FX32_CONST(155);
        this->mCylinderClsn[j].Clear();
    }
}

void daPiano_c::InitStateAttack() {
    this->mAnmModel.speed = FX32_ONE;
    this->mAttackTimer = PIANO_INIT_STATE_ATTACK_ATTACK_TIMER_FRAMES;
}

static inline int IsPlayerActor(dActor_c *actor) {
    return actor->actorID == ACTOR_PLAYER;
}

void daPiano_c::StateAttack() {
    daPly_c *victim;
    int i;
    Vector3 tip;
    Vector3 hurtPos;
    Vector3 diff;
    int dist;
    dActor_c *target;
    int k;

    if (DecIfAbove0_Byte(&this->mAttackTimer) != 0)
        return;

    this->mHorzSpeed = FX32_CONST(5);
    victim = 0;
    for (i = 0; i < PIANO_NUM_CYLINDER_CLSN; i++) {
        int id = this->mCylinderClsn[i].otherOwner;
        if (id != 0) {
            victim = static_cast<daPly_c *>(dActor_c::FindWithID(id));
            if (victim != 0) {
                if (IsPlayerActor(victim)) {
                    hurtPos = this->mPos;
                    victim->Hurt(hurtPos, PIANO_HURT_DAMAGE, FX32_CONST(12), 1, 0, 1);
                }
            }
        }
        if (victim != 0)
            break;
    }

    if ((u16)(this->mAnmModel.currFrame >> 12) == 0)
        PlayBank3SoundAt(NCS_SE_SCT_PIA_ATTACK, &this->mCamSpacePos);

    target = this->mTarget;
    if (target != 0) {
        Vec3_Sub(&diff, &this->mPos, &target->mPos);
        dist = VEC_Mag(&diff);
        ApproachLinear(this->mPrevAngle.y, Vec3_HorzAngle(&this->mPos, &this->mTarget->mPos),
                       PIANO_TURN_STEP);
        this->mAngle.y = this->mPrevAngle.y;
        if (dist > FX32_CONST(939)) {
            if ((u16)(this->mAnmModel.currFrame >> 12) == 0) {
                SetState(kStateSearch);
                return;
            }
        }
    } else {
        if ((u16)(this->mAnmModel.currFrame >> 12) == 0) {
            SetState(kStateSearch);
            return;
        }
    }

    this->mAnmModel.Advance();

    tip = this->mPos;
    tip.x += FX_MUL(FX_SinIdx((u16)this->mAngle.y >> 4), PIANO_CLSN_REACH);
    tip.z += FX_MUL(FX_CosIdx((u16)this->mAngle.y >> 4), PIANO_CLSN_REACH);

    this->mCylinderClsn[0].pos = this->mPos;
    this->mCylinderClsn[1].pos = tip;

    for (k = 0; k < PIANO_NUM_CYLINDER_CLSN; k++) {
        this->mCylinderClsn[k].radius = FX32_CONST(155);
        this->mCylinderClsn[k].Clear();
        if (this->ClosestPlayer()->mIsVanish == 0)
            this->mCylinderClsn[k].Update();
    }
}

void daPiano_c::UpdateModelMatrix() {
    Matrix4x3_FromRotationY(&mAnmModel.mat4x3, mAngle.y);
    mAnmModel.mat4x3.t.x = mPos.x >> 3;
    mAnmModel.mat4x3.t.y = mPos.y >> 3;
    mAnmModel.mat4x3.t.z = mPos.z >> 3;
}

void daPiano_c::UpdateClsnMatrix() {
    mClsnMat = mAnmModel.mat4x3;
    mClsnMat.t.x = mPos.x;
    mClsnMat.t.y = mPos.y;
    mClsnMat.t.z = mPos.z;
    mMeshCollider.Transform(mClsnMat, mAngle.y);
}

void daPiano_c::UpdateShadows() {
    Vector3 in, out;

    in.x = FX32_CONST(64);
    in.y = 0;
    out.x = 0;
    out.y = 0;
    out.z = 0;
    in.z = -FX32_CONST(16);
    Matrix4x3_FromRotationY(&gScratchMtx, mAngle.y);
    MTX_MultVec43(&in, &gScratchMtx, &out);
    VEC_Add(&out, &mPos, &out);
    Matrix4x3_FromRotationY(&mShadowMats[2], mAngle.y);
    mShadowMats[2].t.x = out.x >> 3;
    mShadowMats[2].t.y = mPos.y >> 3;
    mShadowMats[2].t.z = out.z >> 3;

    out.x = 0;
    out.y = 0;
    out.z = 0;
    in.y = 0;
    in.z = 0;
    in.x = -FX32_CONST(96);
    Matrix4x3_FromRotationY(&gScratchMtx, mAngle.y);
    MTX_MultVec43(&in, &gScratchMtx, &out);
    VEC_Add(&out, &mPos, &out);
    Matrix4x3_FromRotationY(&mShadowMats[0], mAngle.y);
    mShadowMats[0].t.x = out.x >> 3;
    mShadowMats[0].t.y = mPos.y >> 3;
    mShadowMats[0].t.z = out.z >> 3;

    out.x = 0;
    out.y = 0;
    out.z = 0;
    in.x = 0;
    in.y = 0;
    in.z = -FX32_CONST(16);
    Matrix4x3_FromRotationY(&gScratchMtx, mAngle.y);
    MTX_MultVec43(&in, &gScratchMtx, &out);
    VEC_Add(&out, &mPos, &out);
    Matrix4x3_FromRotationY(&mShadowMats[1], mAngle.y);
    mShadowMats[1].t.x = out.x >> 3;
    mShadowMats[1].t.y = mPos.y >> 3;
    mShadowMats[1].t.z = out.z >> 3;

    DropShadowRadHeight(mShadowModel3, mShadowMats[2], FX32_CONST(240), FX32_CONST(80), PIANO_SHADOW_ALPHA);
    DropShadowScaleXYZ(mShadowModel1, mShadowMats[0], FX32_CONST(160), FX32_CONST(80), FX32_CONST(272), PIANO_SHADOW_ALPHA);
    DropShadowScaleXYZ(mShadowModel2, mShadowMats[1], FX32_CONST(128), FX32_CONST(80), FX32_CONST(240), PIANO_SHADOW_ALPHA);
}

ModelFile sPianoModelFile(MAD_PIANO_MODEL_ASSET);
ClsnFile sPianoCollisionFile(MAD_PIANO_COLLISION_ASSET);
AnimFile sPianoAttackAnimationFile(MAD_PIANO_ATTACK_ANIMATION_ASSET);

PianoStateEntry sPianoStates[2] = {
    {&daPiano_c::InitStateSearch, &daPiano_c::StateSearch},
    {&daPiano_c::InitStateAttack, &daPiano_c::StateAttack},
};

u32 sPianoBssTail[1];
