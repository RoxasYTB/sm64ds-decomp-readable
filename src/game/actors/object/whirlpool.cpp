#define WATER_TATUMAKI_POS_SHIFT 3

enum daWater_Tatumaki_c_AssetId {
    ASSET_WATER_TATUMAKI_BCA = 0x04a8,
    ASSET_WATER_TATUMAKI_BMD = 0x04a9
};

#pragma defer_codegen off

#include "game/actor/spawn_params.h"
#include "game/actors/object/whirlpool.h"
#include "game/actor/game_actor.h"
#include "game/game_common.h"
#include "game/player/player_actor.h"
#include "engine/file/shared_file_ref.h"
#include "engine/model/model_texture_srt.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "engine/particle/particle_engine.h"

enum {
    kAnimSpeed = 0x1000,
    kSpinTarget = 0x1000,
    kSpinStep = 0x200,
    kTightRadius = 0x100,
    kRadiusStep = 0x1000,
    kFunnelDepth = 0x64000,
    kSinkStep = 0x4000,
    kChaseStep = 0x1e000,
    kHalfTurn = 0x8000,
    kLookDown = -0x2000,
    kPullTilt = 0x2000,
    kCaptureReach = 0x12c000,
    kDrawReach = 0x44c000,
    kDrawDivisor = 35,
    kSprayLift = 0x384000,
    kSprayEffect = 0x139
};

extern "C" ModelFile gWaterTatumakiModelFile;
extern "C" AnimFile gWaterTatumakiAnimationFile;
extern daWater_Tatumaki_c::State sSpinState;
extern daWater_Tatumaki_c::State sDragState;
extern BTA_File sWhirlpoolBta;

extern "C" {
extern void KillPlayer(void);
}

daWater_Tatumaki_c::~daWater_Tatumaki_c() {}

int daWater_Tatumaki_c::StateDrag() {
    Vector3 target;
    Vector3 offset;
    Vector3 playerPos;
    daPly_c *player;

    target.x = 0;
    target.y = 0;
    target.z = 0;
    offset.x = 0;
    offset.y = 0;
    offset.z = 0;
    target.z = this->mPullRadius;
    player = this->ClosestPlayer();
    if (player) {
        Matrix4x3_FromRotationY(&gScratchMtx, this->mPullAngle);
        MTX_MultVec43(&target, &gScratchMtx, &offset);
        target.x = this->mCenter.x;
        target.y = this->mCenter.y;
        target.z = this->mCenter.z;
        ApproachLinear2(this->mPullSpin, kSpinTarget, kSpinStep);
        ApproachLinear(this->mPullRadius, kTightRadius, kRadiusStep);
        ApproachLinear(this->mPullHeight, this->mCenter.y - kFunnelDepth, kSinkStep);
        this->mPullAngle += this->mPullSpin;
        target.y = this->mPullHeight;
        target.x += offset.x;
        target.z += offset.z;
        ApproachLinear(this->mPullPos, target, kChaseStep);
        player->mPos.x = this->mPullPos.x;
        player->mPos.y = this->mPullPos.y;
        player->mPos.z = this->mPullPos.z;
        {
            int ang = this->HorzAngleToCPlayer() + kHalfTurn;
            player->mAngle.x = kLookDown;
            player->mAngle.y = ang;
            player->mAngle.z = 0;
        }
        {
            const Vector3 &p = player->mPos;
            playerPos = p;
            if (this->mCenter.y > playerPos.y) {
                if (this->mPlayerKilled == 0) {
                    KillPlayer();
                    this->mPlayerKilled = 1;
                }
            }
        }
    }
    return 1;
}

int daWater_Tatumaki_c::InitStateDrag() {
    daPly_c *player = this->ClosestPlayer();
    if (player) {
        const Vector3 *playerPos = &player->mPos;
        Vector3 pos;
        pos.x = playerPos->x;
        pos.y = playerPos->y;
        pos.z = playerPos->z;
        this->mPullAngle = Vec3_HorzAngle(&this->mPos, &pos);
        this->mUnusedWord = 0;
        this->mPullHeight = 0;
        this->mPullRadius = 0;
        this->mPullPos.x = pos.x;
        this->mPullPos.y = pos.y;
        this->mPullPos.z = pos.z;
        this->mPullHeight = pos.y;
        this->mPullRadius = Vec3_HorzDist(&this->mCenter, &pos);
    }
    return 1;
}

int daWater_Tatumaki_c::StateSpin() {
    daPly_c *player = this->ClosestPlayer();
    if (player != 0) {
        Vector3 pos;
        {
            const Vector3 *playerPos = &player->mPos;
            pos = *playerPos;
        }

        if (Vec3_HorzDist(&this->mCenter, &pos) <= kCaptureReach) {
            int dy = this->mCenter.y - pos.y;
            if (dy < 0)
                dy = -dy;
            if (dy <= kCaptureReach) {
                player->EnterWhirlpool();
                SetState(&sDragState);
                return 1;
            }
        }

        if (player->mIsMetal == 0) {
            int dist = Vec3_Dist(&this->mCenter, &pos);
            if (dist < kDrawReach) {
                Vector3 pull;
                Vector3 out;
                int speed;
                speed = kDrawReach;
                speed -= dist;
                speed = speed / kDrawDivisor;
                pull.x = 0;
                pull.y = 0;
                pull.z = speed;
                out.x = 0;
                out.y = 0;
                out.z = 0;

                Matrix4x3_FromRotationY(&gScratchMtx,
                                        (short)(this->HorzAngleToCPlayer() + kHalfTurn));
                Matrix4x3_ApplyInPlaceToRotationX(&gScratchMtx, kPullTilt);
                MTX_MultVec43(&pull, &gScratchMtx, &out);

                {
                    const Vector3 *playerPos = &player->mPos;
                    pull = *playerPos;
                }
                pull.x += out.x;
                pull.y += out.y;
                pull.z += out.z;
                player->mPos.x = pull.x;
                player->mPos.y = pull.y;
                player->mPos.z = pull.z;
            }
        }
    }
    return 1;
}

int daWater_Tatumaki_c::InitStateSpin() {
    return 1;
}

int daWater_Tatumaki_c::SetState(const State *state) {
    mState = state;
    const State *s = mState;
    if (s->enter == 0)
        return 1;
    return (this->*s->enter)();
}

void daWater_Tatumaki_c::UpdateModelMatrix() {
    Vector3 pos;
    Vec3_Asr(&pos, &mPos, WATER_TATUMAKI_POS_SHIFT);
    Matrix4x3_FromTranslation(&gScratchMtx, pos.x, pos.y, pos.z);
    Matrix4x3_ApplyInPlaceToRotationXYZExt(&gScratchMtx, mAngle.x, mAngle.y, mAngle.z);
    mAnmModel.mat4x3 = gScratchMtx;
}

int daWater_Tatumaki_c::CleanupResources() {
    gWaterTatumakiModelFile.Release();
    gWaterTatumakiAnimationFile.Release();
    return 1;
}

void daWater_Tatumaki_c::OnPendingDestroy() {}

int daWater_Tatumaki_c::Render() {
    mTextureTransformer.Update(mAnmModel.data);
    mAnmModel.Render(0);
    return 1;
}

int daWater_Tatumaki_c::Behavior() {
    DecIfAbove0_Short(&mStateTimer);
    if (mState->execute != 0) {
        (this->*mState->execute)();
    }
    UpdatePos(0);

    Vector3 pos = mPos;
    pos.y += kSprayLift;
    mParticleID = Particle::System::New(mParticleID, kSprayEffect, pos.x, pos.y, pos.z, 0, 0);

    mAngle.x = mPrevAngle.x;
    mAngle.y = mPrevAngle.y;
    mAngle.z = mPrevAngle.z;

    UpdateModelMatrix();
    mTextureTransformer.Advance();
    mAnmModel.Advance();
    return 1;
}

int daWater_Tatumaki_c::InitResources() {
    BMD_File *model = dExtSimpleModel_c::LoadFile(gWaterTatumakiModelFile);
    mAnmModel.SetFile(model, 1, -1);

    dExtFrameCtrl_c::LoadFile(gWaterTatumakiAnimationFile);

    BMD_File *loadedModel = (BMD_File *)gWaterTatumakiModelFile.filePtr;
    dExtAnmTexSRT_c::Prepare(*loadedModel, sWhirlpoolBta);
    mTextureTransformer.SetFile(sWhirlpoolBta, ANIM_LOOP, kAnimSpeed, 0);

    mTextureTransformer.speed = kAnimSpeed;
    mAnmModel.speed = kAnimSpeed;

    mCenter.x = mPos.x;
    mCenter.y = mPos.y;
    mCenter.z = mPos.z;
    mCenter.y -= kFunnelDepth;

    mAnmModel.SetAnim((BCA_File *)gWaterTatumakiAnimationFile.filePtr, ANIM_LOOP, kAnimSpeed, 0);

    SetState(&sSpinState);
    return 1;
}

daWater_Tatumaki_c *daWater_Tatumaki_c_classInit() {
    return new daWater_Tatumaki_c();
}

ModelFile gWaterTatumakiModelFile(ASSET_WATER_TATUMAKI_BMD);
AnimFile gWaterTatumakiAnimationFile(ASSET_WATER_TATUMAKI_BCA);

daWater_Tatumaki_c::State sSpinState = {
    &daWater_Tatumaki_c::InitStateSpin,
    &daWater_Tatumaki_c::StateSpin,
};
daWater_Tatumaki_c::State sDragState = {
    &daWater_Tatumaki_c::InitStateDrag,
    &daWater_Tatumaki_c::StateDrag,
};

extern "C" SpawnInfo<daWater_Tatumaki_c> g_profile_WATER_TATUMAKI = {daWater_Tatumaki_c_classInit,
                                                                     246,
                                                                     104,
                                                                     0x00000002,
                                                                     0x01000000,
                                                                     0x01000000,
                                                                     0x01000000,
                                                                     0x01000000};
