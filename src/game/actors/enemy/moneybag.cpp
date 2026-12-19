enum daGmch_c_AssetId {
    ASSET_GAMAGUCHI_BMD = 0x02fd,
    ASSET_GAMAGUCHI_JUMP_BCA = 0x02fe,
    ASSET_GAMAGUCHI_JUMP_END_BCA = 0x02ff,
    ASSET_GAMAGUCHI_WALK_BCA = 0x0300,
    ASSET_GAMAGUCHI_WALK_END_BCA = 0x0301
};

#define GMCH_STATE_HIDDEN 0
#define GMCH_STATE_WALK 1
#define GMCH_STATE_WALK_END 2
#define GMCH_STATE_HOP 3
#define GMCH_STATE_HOP_END 4
#define GMCH_STATE_RETURN_HOME 5
#define GMCH_STATE_EATEN 6
#define GMCH_STATE_SPAT_OUT 7
#define GMCH_STATE_KNOCKED_AWAY 8

#define GMCH_HIDDEN_PHASE_SINK 0
#define GMCH_HIDDEN_PHASE_WAIT_PLAYER 1
#define GMCH_HIDDEN_PHASE_RISE 2

#pragma defer_codegen off

#include "base_types.h"
#include "engine/math/approach_helpers.h"
#include "nitro/fx/fx_coprocessor.h"
#include "game/game_common.h"
#include "game/actors/enemy/moneybag.h"
#include "engine/collision/terrain_query_ground.h"
#include "game/player/player_actor.h"
#include "audio/sound_player.h"
#include "engine/model/model_simple.h"
#include "engine/animation/frame_control.h"
#include "engine/file/shared_file_ref.h"
#include "game/actor/spawn_params.h"
#include "nitro/fx/fx_types.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "engine/math/calc.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/math/matrix_stack.h"
#include "audio/sound_ids.h"

#define MFLAG_CLIP_BEHAVIOR 0x1

#define GMCH_HOP_CHANCE 7
#define GMCH_DEATH_COINS 5
#define GMCH_EGG_COINS 5
#define GMCH_HURT_HIT_MASK 0x66fe0
#define GMCH_HIT_MASK 0x6eff0
#define GMCH_FLAGS_BASE 0x10000000
#define GMCH_OPACITY_LEVELS 0x20
#define GMCH_OPACITY_FULL 0x1f
#define GMCH_SUNK_LEVEL 1
#define GMCH_FADE_STEP 2
#define GMCH_SHADOW_ALPHA 0xf
#define GMCH_HOP_FRAMES 45
#define GMCH_BOUNCE_PERCENT 60
#define GMCH_WALK_STEP_FRAME 7
#define GMCH_WANDER_FRAMES 120
#define GMCH_NUM_ANIMS 4

enum {
    ACTOR_PLAYER = 191
};

enum {
    MFLAG_YOSHI_MOUTH_A = 0x20000,
    MFLAG_YOSHI_MOUTH_B = 0x40000
};

enum {
    HIT_MEGA_CHARACTER = 0x10
};

typedef void (daGmch_c::*StateFn)();

typedef int (daGmch_c::*StatePmf)();
struct StatePair { StatePmf enter, update; };

extern SharedFilePtr *const sGamaguchiAnimationFiles[4];

struct GmchDrawReg { GmchDrawReg(Vector3 &v) { v.x = 0; v.y = FX32_CONST(2); v.z = 0; } };

daGmch_c::~daGmch_c()
{
}

int daGmch_c::OnYoshiTryEat()
{
    return YOSHI_EAT_HOLD;
}

int daGmch_c::OnAimedAtWithEgg()
{
    return FX32_CONST(57.5);
}

void daGmch_c::ChooseNextState()
{
    extern int gActorRng;

    fx32 distC;
    fx32 dist;
    int curState;

    distC = DistToCPlayer();
    dist = Vec3_Dist(&mPos, &mSpawnPos);
    if (dist > FX32_CONST(1500)) {
        mNextState = GMCH_STATE_RETURN_HOME;
    } else if (distC > FX32_CONST(1000)) {
        mNextState = GMCH_STATE_HIDDEN;
    } else if (distC < FX32_CONST(500)) {
        mNextState = GMCH_STATE_HOP;
    } else {
        if ((unsigned int)RandomIntInternal(&gActorRng) % 10 < GMCH_HOP_CHANCE )
            mNextState = GMCH_STATE_HOP;
        else
            mNextState = GMCH_STATE_WALK;

        if (mStateIndex == GMCH_STATE_WALK && mNextState == GMCH_STATE_WALK) {
            ChooseNextState();
            return;
        }
    }

    curState = mStateIndex;
    if (curState == GMCH_STATE_WALK && mNextState != GMCH_STATE_WALK) {
        SetState(GMCH_STATE_WALK_END);
        return;
    }
    if (curState == GMCH_STATE_HOP && mNextState != GMCH_STATE_HOP) {
        SetState(GMCH_STATE_HOP_END);
        return;
    }
    SetState(mNextState);
}

void daGmch_c::SpawnCoinsAndDie()
{
    Vector3 coinPos;
    coinPos.x = mPos.x;
    coinPos.y = mPos.y;
    coinPos.z = mPos.z;
    SpawnCoins(coinPos, GMCH_DEATH_COINS, FX32_CONST(15), 0);
    PoofDust();
    KillAndTrackInDeathTable();
}

void daGmch_c::CheckPlayerContact()
{
    daPly_c *player;
    int cmp;

    if (FindEgg(mdCcAc_c) != 0) {
        Sound::PlayBank0(NCS_SE_PT_HIT_S, mCamSpacePos);
        SpawnCoinsAndDie();
        return;
    }

    {
        unsigned int otherID = mdCcAc_c.otherOwner;
        if (otherID == 0)
            return;
        player = (daPly_c *)dActor_c::FindWithID(otherID);
    }
    if (player == 0)
        return;

    cmp = (player->actorID == ACTOR_PLAYER);
    if (cmp == 0)
        return;

    cmp = ((mFlags & MFLAG_YOSHI_MOUTH_A) != 0);
    if (cmp != 0) {
        SetState(GMCH_STATE_EATEN);
        return;
    }

    if ((mdCcAc_c.hitFlags & GMCH_HURT_HIT_MASK)
        || player->IsOnShell() != 0
        || player->mIsMetal != 0) {
        Sound::PlayBank0(NCS_SE_PT_HIT_S, mCamSpacePos);
        SpawnCoinsAndDie();
        return;
    }

    if (mdCcAc_c.hitFlags & HIT_MEGA_CHARACTER) {
        mPrevAngle.y = Vec3_HorzAngle(&player->mPos, &mPos);
        mAngle.y = (mPrevAngle.y + DEG(180));
        player->IncMegaKillCount();
        SetState(GMCH_STATE_KNOCKED_AWAY);
        return;
    }

    if (JumpedOnByPlayer(mdCcAc_c, *player) != 0) {
        if (mStateIndex == GMCH_STATE_HIDDEN)
            return;
        player->Bounce(FX32_CONST(40));
        SpawnCoinsAndDie();
        return;
    }

    if (mStateIndex == GMCH_STATE_SPAT_OUT)
        return;

    {
        Vector3 hurtPos;
        hurtPos.x = mPos.x;
        hurtPos.y = mPos.y;
        hurtPos.z = mPos.z;
        player->Hurt(hurtPos, 2, FX32_CONST(12), 1, 0, 1);
    }
}

void daGmch_c::ApplySlopeToVertSpeed(dBgCh_Actr *clsn) {
    Vector3 floorNormal;
    Vector3 wallNormal;
    clsn->UpdateDiscreteNoLava2Veneer();
    if (clsn->IsOnGround()) {
        clsn->GetFloorResult()->surface.CopyNormalTo(floorNormal);
        if (floorNormal.y != 0) {
            s32 velX = mSpeed.x;
            s32 velZ = mSpeed.z;
            int termX = FX_MUL(floorNormal.x, velX);
            int termZ = FX_MUL(floorNormal.z, velZ);
            int dot = termX + termZ;
            int slope = FX_Div(dot, floorNormal.y);
            mSpeed.y = -(slope + FX32_CONST(8));
        }
    }
    if (clsn->IsOnWall()) {
        clsn->GetWallResult()->surface.CopyNormalTo(wallNormal);
    }
}

static inline int IsInYoshiMouth(dActor_c *actor) {
    return (actor->mFlags & MFLAG_YOSHI_MOUTH_B) != 0;
}

void daGmch_c::UpdateDrawMatrices()
{
    extern Matrix4x3 gScratchMtx;
    extern Vector3 sGmchDrawPivot;

    if (IsInYoshiMouth(this))
        return;

    Matrix4x3_FromRotationY(&mAnmModel.mat4x3, mAngle.y);
    mAnmModel.mat4x3.t.x = mPos.x >> 3;
    mAnmModel.mat4x3.t.y = mPos.y >> 3;
    mAnmModel.mat4x3.t.z = mPos.z >> 3;

    mAnmModel.ApplyOpacity(mState, 0);

    if (mAngle.x != 0) {
        gScratchMtx = mAnmModel.mat4x3;
        int y1 = OnAimedAtWithEgg() >> 3;
        Matrix4x3_ApplyInPlaceToTranslation(&gScratchMtx, 0, y1, 0);
        Matrix4x3_ApplyInPlaceToRotationX(&gScratchMtx, mAngle.x);
        int y2 = (-OnAimedAtWithEgg()) >> 3;
        Matrix4x3_ApplyInPlaceToTranslation(&gScratchMtx, 0, y2, 0);
        mAnmModel.mat4x3 = gScratchMtx;
    } else {
        gScratchMtx = mAnmModel.mat4x3;
        Matrix4x3_ApplyInPlaceToTranslation(&gScratchMtx, sGmchDrawPivot.x,
                                            sGmchDrawPivot.y, sGmchDrawPivot.z);
        Matrix4x3_ApplyInPlaceToRotationY(&gScratchMtx, mSpinAngleY);
        mModel.mat4x3 = gScratchMtx;
    }

    mModel.ApplyOpacity((GMCH_OPACITY_LEVELS - mState) & 0xff, 0);

    mMatrix.t.x = mPos.x >> 3;
    mMatrix.t.y = mPos.y >> 3;
    mMatrix.t.z = mPos.z >> 3;

    int dh = (mStateIndex == GMCH_STATE_KNOCKED_AWAY) ? FX32_CONST(600) : FX32_CONST(300);
    DropShadowRadHeight(mShadowModel, mMatrix, FX32_CONST(120), dh, GMCH_SHADOW_ALPHA);
}

int daGmch_c::UpdateState8()
{
    mAngle.x = mAngle.x - DEG(22.5);
    mAnmModel.Advance();
    UpdatePos(&mdCcAc_c);
    mWithMeshClsn.UpdateDiscreteNoLava2Veneer();
    if (mWithMeshClsn.JustHitGround() != 0 || DecIfAbove0_Byte(&mTimer) == 0) {
        SpawnCoinsAndDie();
    }
    return 1;
}

int daGmch_c::EnterState8()
{
    extern AnimFile gGamaguchiWalkAnimationFile;

    Sound::PlayBank0(NCS_SE_PT_HIT_S, mCamSpacePos);
    mFlags &= ~MFLAG_CLIP_BEHAVIOR;
    mHorzSpeed = FX32_CONST(10);
    mSpeed.y = FX32_CONST(40);
    mTimer = GMCH_HOP_FRAMES;
    mAnmModel.SetAnim((BCA_File *)gGamaguchiWalkAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    mAnmModel.speed = FX32_CONST(4);
    int yOffset1 = OnAimedAtWithEgg();
    Particle::System::NewSimple(kPtclKnockAwayA, mPos.x, mPos.y + yOffset1, mPos.z);
    int yOffset2 = OnAimedAtWithEgg();
    Particle::System::NewSimple(kPtclKnockAwayB, mPos.x, mPos.y + yOffset2, mPos.z);
    mStateIndex = GMCH_STATE_KNOCKED_AWAY;
    return 1;
}

int daGmch_c::UpdateState7()
{
    mWithMeshClsn.UpdateDiscreteNoLava2Veneer();
    mAngle.x = mAngle.x + DEG(22.5);
    if (mWithMeshClsn.JustHitGround() != 0) {
        mSpeed.y = mSpeed.y * -GMCH_BOUNCE_PERCENT / 100;
    } else if (mWithMeshClsn.IsOnGround() != 0) {
        mSpeed.y = 0;
        mWithMeshClsn.ClearLimMovFlag();
        {
            short heading = mPrevAngle.y;
            mAngle.x = 0;
            mAngle.y = heading;
            mAngle.z = 0;
            ChooseNextState();
        }
    }
    UpdatePos(&mdCcAc_c);
    CheckPlayerContact();
    mdCcAc_c.Clear();
    mdCcAc_c.Update();
    return 1;
}

int daGmch_c::EnterState7()
{
    Vector3 rayStart;
    dActor_c *holder;
    s32 *holderPos;
    int zero;
    s16 holderAngle;
    int angleIdx;
    s16 trig;

    mFlags &= ~ACTOR_FLAG_SPAT_OUT;
    zero = 0;
    holder = mEatingPlayer;
    mHorzSpeed = holder->mHorzSpeed + FX32_CONST(7);
    mSpeed.y = zero;
    holder = mEatingPlayer;
    holderAngle = holder->mAngle.y;
    mAngle.y = holderAngle;
    mPrevAngle.y = mAngle.y;

    holder = mEatingPlayer;
    holderPos = &holder->mPos.x;
    mPos.x = holderPos[0];
    mPos.y = holderPos[1];
    mPos.z = holderPos[2];

    angleIdx = ((u16)mAngle.y >> 4);
    trig = FX_SinIdx(angleIdx);
    mPos.x = mPos.x + FX_MUL(trig, FX32_CONST(80));
    mPos.y = mPos.y + FX32_CONST(80);
    angleIdx = ((u16)mAngle.y >> 4);
    trig = FX_CosIdx(angleIdx);
    mPos.z = mPos.z + FX_MUL(trig, FX32_CONST(80));

    holder = mEatingPlayer;
    {
        int y = holder->mPos.y;
        int z = holder->mPos.z;
        int y2 = y + FX32_CONST(20);
        int x = holder->mPos.x;
        rayStart.x = x;
        rayStart.y = y2;
        rayStart.z = z;
    }

    DetectRaycastClsn(rayStart, mPos, 1);
    mEatingPlayer = (daPly_c *)zero;
    mWithMeshClsn.SetLimMovFlag();
    mStateIndex = GMCH_STATE_SPAT_OUT;
    return 1;
}

int daGmch_c::UpdateState6()
{
    int flagSet;
    flagSet = (mFlags & MFLAG_YOSHI_MOUTH_B) != 0;
    if (flagSet) {
        s32 *sv = &mEatingPlayer->mPos.x;
        mPos.x = sv[0];
        mPos.y = sv[1];
        mPos.z = sv[2];
    }
    flagSet = (mFlags & ACTOR_FLAG_SPAT_OUT) != 0;
    if (flagSet) {
        SetState(GMCH_STATE_SPAT_OUT);
    } else {
        flagSet = (mFlags & MFLAG_YOSHI_MOUTH_A) != 0;
        if (!flagSet) {
            flagSet = (mFlags & MFLAG_YOSHI_MOUTH_B) != 0;
            if (!flagSet) {
                ChooseNextState();
            }
        }
    }
    return 1;
}

int daGmch_c::EnterState6()
{
    mHorzSpeed = 0;
    mdCcAc_c.Clear();
    mStateIndex = GMCH_STATE_EATEN;
    return 1;
}

int daGmch_c::UpdateState5()
{
    fx32 distToSpawn = Vec3_Dist(&mPos, &mSpawnPos);
    if (distToSpawn < mHorzSpeed) {
        mAngle.y = Vec3_HorzAngle(&mPos, &mSpawnPos);
        mPrevAngle.y = mAngle.y;
        mHorzSpeed = distToSpawn;
    } else {
        ApproachLinear(mAngle.y, Vec3_HorzAngle(&mPos, &mSpawnPos), DEG(3.845));
        mPrevAngle.y = mAngle.y;
    }
    mAnmModel.Advance();
    UpdatePos(&mdCcAc_c);
    ApplySlopeToVertSpeed(&mWithMeshClsn);
    CheckPlayerContact();
    if (distToSpawn < FX32_CONST(10)) {
        ChooseNextState();
    }
    mdCcAc_c.Clear();
    mdCcAc_c.Update();
    return 1;
}

int daGmch_c::EnterState5()
{
    extern AnimFile gGamaguchiWalkAnimationFile;

    mHorzSpeed = FX32_CONST(10);
    mAnmModel.SetAnim((BCA_File *)gGamaguchiWalkAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    mAnmModel.speed = FX32_ONE;
    mStateIndex = GMCH_STATE_RETURN_HOME;
    return 1;
}

int daGmch_c::UpdateState4()
{
    mAnmModel.Advance();
    if (mAnmModel.Finished()) {
        mFlags |= MFLAG_CLIP_BEHAVIOR;
        SetState(mNextState);
    }
    CheckPlayerContact();
    mdCcAc_c.Clear();
    mdCcAc_c.Update();
    return 1;
}

int daGmch_c::EnterState4()
{
    extern AnimFile gGamaguchiJumpEndAnimationFile;

    mAnmModel.SetAnim((BCA_File *)gGamaguchiJumpEndAnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
    mAnmModel.speed = FX32_ONE;
    mHorzSpeed = 0;
    mStateIndex = GMCH_STATE_HOP_END;
    return 1;
}

int daGmch_c::UpdateState3()
{
    switch (mPhase) {
    case 0:
        if ((((unsigned int)mAnmModel.currFrame) << 4) >> 16 == GMCH_WALK_STEP_FRAME) {
            mHorzSpeed = FX32_CONST(18);
            mSpeed.y = FX32_CONST(30);
            PlayBank3SoundAt(NCS_SE_SCT_FLOG_JUMP, &mCamSpacePos);
            mPhase++;
        }
        break;
    case 1:
        if (mWithMeshClsn.JustHitGround()) {
            PlayBank3SoundAt(NCS_SE_SCT_FLOG_DOWN, &mCamSpacePos);
            ChooseNextState();
        }
        break;
    }
    mAnmModel.Advance();
    UpdatePos(&mdCcAc_c);
    ApplySlopeToVertSpeed(&mWithMeshClsn);
    CheckPlayerContact();
    mdCcAc_c.Clear();
    mdCcAc_c.Update();
    return 1;
}

int daGmch_c::EnterState3()
{
    extern AnimFile gGamaguchiJumpAnimationFile;
    extern int gActorRng[];

    mFlags &= ~MFLAG_CLIP_BEHAVIOR;
    mAnmModel.SetAnim((BCA_File *)gGamaguchiJumpAnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
    mAnmModel.currFrame = 0;
    mAngle.y = (short)RandomIntInternal(gActorRng);
    mPrevAngle.y = mAngle.y;
    mHorzSpeed = 0;
    mPhase = 0;
    mStateIndex = GMCH_STATE_HOP;
    return 1;
}

int daGmch_c::UpdateState2()
{
    if (mAnmModel.Finished()) {
        SetState(mNextState);
    }
    mAnmModel.Advance();
    CheckPlayerContact();
    mdCcAc_c.Clear();
    mdCcAc_c.Update();
    return 1;
}

int daGmch_c::EnterState2()
{
    extern AnimFile gGamaguchiWalkEndAnimationFile;

    mAnmModel.SetAnim((BCA_File *)gGamaguchiWalkEndAnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
    mAnmModel.speed = FX32_ONE;
    mHorzSpeed = 0;
    mStateIndex = GMCH_STATE_WALK_END;
    return 1;
}

int daGmch_c::UpdateState1()
{
    ApproachLinear(mAngle.y, mTargetAngleY, DEG(3.845));
    mPrevAngle.y = mAngle.y;
    UpdatePos(&mdCcAc_c);
    ApplySlopeToVertSpeed(&mWithMeshClsn);
    CheckPlayerContact();
    mAnmModel.Advance();
    if (DecIfAbove0_Byte(&mTimer) == 0) {
        ChooseNextState();
    }
    mdCcAc_c.Clear();
    mdCcAc_c.Update();
    return 1;
}

void daGmch_c::EnterState1()
{
    extern AnimFile gGamaguchiWalkAnimationFile;
    extern int gActorRng[];

    mAnmModel.SetAnim((BCA_File *)gGamaguchiWalkAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    mAnmModel.speed = FX32_ONE;
    mHorzSpeed = FX32_CONST(10);
    mTargetAngleY = (short)RandomIntInternal(gActorRng);
    mTimer = (unsigned char)((unsigned int)RandomIntInternal(gActorRng) % GMCH_WANDER_FRAMES);
    mStateIndex = GMCH_STATE_WALK;
}

int daGmch_c::UpdateState0()
{
    switch (mPhase) {
    case GMCH_HIDDEN_PHASE_SINK:
        if (ApproachLinear2(mState, GMCH_SUNK_LEVEL, GMCH_FADE_STEP) != 0) {
            mdCcAc_c.Init(this, FX32_CONST(75), FX32_CONST(115), DCC_ENEMY, 0);
            mFlags &= ~GMCH_FLAGS_BASE;
            mPhase++;
        }
        break;
    case GMCH_HIDDEN_PHASE_WAIT_PLAYER:
        if (DistToCPlayer() < FX32_CONST(500)) {
            mFlags |= GMCH_FLAGS_BASE;
            PlayBank3SoundAt(NCS_SE_SCT_FLOG_APPEAR, &mCamSpacePos);
            mPhase++;
        }
        break;
    case GMCH_HIDDEN_PHASE_RISE:
        if (ApproachLinear2(mState, GMCH_OPACITY_FULL, GMCH_FADE_STEP) != 0) {
            mdCcAc_c.Init(this, FX32_CONST(75), FX32_CONST(115), DCC_ENEMY, GMCH_HIT_MASK);
            SetState(GMCH_STATE_HOP);
        }
        break;
    }

    {
        s16 spin = mSpinAngleY;
        mSpinAngleY = (s16)(spin + DEG(16.875));
    }
    CheckPlayerContact();
    mdCcAc_c.Clear();
    mdCcAc_c.Update();
    return 1;
}

int daGmch_c::EnterState0()
{
    extern AnimFile gGamaguchiJumpEndAnimationFile;

    mAnmModel.SetAnim((BCA_File *)gGamaguchiJumpEndAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    mAnmModel.speed = FX32_ONE;
    mAnmModel.currFrame = FX32_CONST(6);
    mPhase = GMCH_HIDDEN_PHASE_SINK;
    mStateIndex = GMCH_STATE_HIDDEN;
    return 1;
}

void daGmch_c::CallStateUpdate()
{
    StateFn *p = ((StateFn *)mStatePmfPair) + 1;
    (this->*(*p))();
}

void daGmch_c::CallStateEnter()
{
    StateFn *p = (StateFn *)mStatePmfPair;
    (this->*(*p))();
}

void daGmch_c::SetState(int n)
{
    extern StatePair sGmchStates[GMCH_STATE_KNOCKED_AWAY + 1];

    mStatePmfPair = (void *)((int)&sGmchStates + (n << 4));
    CallStateEnter();
}

int daGmch_c::CleanupResources()
{
    extern ModelFile gGamaguchiModelFile;

    gGamaguchiModelFile.Release();
    for (int i = 0; i < GMCH_NUM_ANIMS; i++) {
        sGamaguchiAnimationFiles[i]->Release();
    }
    return 1;
}

void daGmch_c::OnPendingDestroy()
{
}

int daGmch_c::Render()
{
    bool inMouth = mFlags & MFLAG_YOSHI_MOUTH_B;
    if (inMouth != 0)
        return 1;
    if (mState > 1) {
        mAnmModel.Render(0);
    }
    if (mState <= GMCH_OPACITY_FULL) {
        mModel.Render(0);
    }
    return 1;
}

int daGmch_c::Behavior()
{
    CallStateUpdate();
    MakeVanishLuigiWork(mdCcAc_c);
    if (mWithMeshClsn.GetResultFlag1() != 0) {
        if (mWithMeshClsn.TouchesWater() != 0) {
            SpawnCoinsAndDie();
        }
    }
    UpdateDrawMatrices();
    return 1;
}

int daGmch_c::InitResources()
{
    extern ModelFile gGamaguchiModelFile;
    extern ModelFile gCoinYellowPoly32ModelFile;

    Vector3 pos;
    BMD_File *modelFile = dExtSimpleModel_c::LoadFile(gGamaguchiModelFile);
    mAnmModel.SetFile(modelFile, 1, 1);
    if (mModel.SetFile((BMD_File *)gCoinYellowPoly32ModelFile.filePtr, 1, 1) == 0)
        return 0;
    for (int i = 0; i < GMCH_NUM_ANIMS; i++)
        dExtFrameCtrl_c::LoadFile(*sGamaguchiAnimationFiles[i]);
    if (mShadowModel.InitCylinder() == 0)
        return 0;
    mdCcAc_c.Init(this, FX32_CONST(75), FX32_CONST(115), DCC_ENEMY, GMCH_HIT_MASK);
    mWithMeshClsn.Init(this, FX32_CONST(75), FX32_CONST(75), 0, 0);
    mWithMeshClsn.StartDetectingWater();
    SetState(GMCH_STATE_HIDDEN);
    mVertAccel = -FX32_CONST(2);
    mTerminalVelocity = -FX32_CONST(60);
    {
        int curY;
        pos.x = mPos.x;
        curY = mPos.y;
        pos.y = curY;
        pos.z = mPos.z;
        pos.y = curY + FX32_CONST(20);
    }
    dBgCh_Gnd ground;
    ground.SetObjAndPos(pos, 0);
    if (ground.DetectClsn())
        mPos.y = ground.clsnY;
    else
        mPos.y = pos.y;
    mScale.x = FX32_ONE;
    mScale.y = FX32_ONE;
    mScale.z = FX32_ONE;
    mSpawnPos.x = mPos.x;
    mSpawnPos.y = mPos.y;
    mSpawnPos.z = mPos.z;
    mState = 1;
    mMatrix = IDENTITY_MATRIX4X3;
    UpdateDrawMatrices();
    return 1;
}

void daGmch_c::OnTurnIntoEgg(daPly_c &player) {
    if (player.IsCollectingCap())
        GivePlayerCoins(player, GMCH_EGG_COINS, 0);
    else
        player.RegisterEggCoinCount(GMCH_EGG_COINS, 0, 0);
    KillAndTrackInDeathTable();
}

daGmch_c *daGmch_c_classInit(void) {
    return new daGmch_c();
}

ModelFile gGamaguchiModelFile(ASSET_GAMAGUCHI_BMD);
AnimFile gGamaguchiWalkAnimationFile(ASSET_GAMAGUCHI_WALK_BCA);
AnimFile gGamaguchiWalkEndAnimationFile(ASSET_GAMAGUCHI_WALK_END_BCA);
AnimFile gGamaguchiJumpAnimationFile(ASSET_GAMAGUCHI_JUMP_BCA);
AnimFile gGamaguchiJumpEndAnimationFile(ASSET_GAMAGUCHI_JUMP_END_BCA);

SharedFilePtr *const sGamaguchiAnimationFiles[4] = {
    &gGamaguchiWalkAnimationFile,
    &gGamaguchiWalkEndAnimationFile,
    &gGamaguchiJumpAnimationFile,
    &gGamaguchiJumpEndAnimationFile,
};

StatePair sGmchStates[9] = {
    { &daGmch_c::EnterState0, &daGmch_c::UpdateState0 },
    { (StatePmf)&daGmch_c::EnterState1, &daGmch_c::UpdateState1 },
    { &daGmch_c::EnterState2, &daGmch_c::UpdateState2 },
    { &daGmch_c::EnterState3, &daGmch_c::UpdateState3 },
    { &daGmch_c::EnterState4, &daGmch_c::UpdateState4 },
    { &daGmch_c::EnterState5, &daGmch_c::UpdateState5 },
    { &daGmch_c::EnterState6, &daGmch_c::UpdateState6 },
    { &daGmch_c::EnterState7, &daGmch_c::UpdateState7 },
    { &daGmch_c::EnterState8, &daGmch_c::UpdateState8 },
};

extern Vector3 sGmchDrawPivot;
GmchDrawReg gmchDrawReg(sGmchDrawPivot);
Vector3 sGmchDrawPivot;

extern "C" SpawnInfo<daGmch_c> g_profile_GAMAGUCHI = {
    daGmch_c_classInit, 0x105, 0x77, 0x10000007, 0x3f000, 0x50000, 0x1000000, 0xa28000};
