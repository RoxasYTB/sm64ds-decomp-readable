enum daJango_c_AssetId {
    ASSET_JANGO_BMD = 0x0348,
    ASSET_JANGO_ATTACK_BCA = 0x0349,
    ASSET_JANGO_DAMAGE_BCA = 0x034a,
    ASSET_JANGO_FLY_BCA = 0x034b
};

#include "game/actors/enemy/klepto_condor.h"
#include "base_types.h"
#include "game/game_common.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/approach_helpers.h"
#include "engine/particle/particle_engine.h"
#include "engine/math/course_random.h"
#include "nitro/fx/fx_coprocessor.h"

#define JANGO_NO_ITEM 0xff
#define JANGO_STAR_PARAM_INIT 0x50
#define JANGO_STAR_PARAM_DROP 0x40
#define JANGO_SILVER_STAR_PARAM_DROP 0x10
#define JANGO_HELD_ITEM_JOINT 6
#define JANGO_PATH_TURN_DIV 10
#define JANGO_CIRCLE_RAND_MASK 3
#define JANGO_CIRCLE_STEP_FRAMES 100
#define JANGO_CIRCLE_MIN_FRAMES 300
#define JANGO_BANK_DIV 3
#define JANGO_ATTACK_ANIM_RUNNING 2
#define JANGO_ATTACK_ANIM_END 0x18
#define JANGO_SWOOP_RAND_MASK 0xf
#define JANGO_SWOOP_MIN_FRAMES 20
#define JANGO_SWOOP_TURN_BASE 0x300
#define JANGO_SWOOP_TURN_RAND_MASK 3
#define JANGO_HIT_FLAGS_FROM_PLAYER (DCC_MEGA_CHARACTER | DCC_GROUND_POUND | DCC_PUNCH | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK | DCC_DIVE | DCC_EGG)
#define JANGO_BEHAVIOR_TIMER_FRAMES 30
#define JANGO_ENTER_FLY_PATH_STATE_TIMER_FRAMES 60
#define JANGO_ENTER_CIRCLE_STATE_LEAVE_DELAY_FRAMES 2
#define JANGO_UPDATE_CIRCLE_STATE_TIMER_FRAMES 30
#define JANGO_ENTER_SWOOP_STATE_TIMER_FRAMES 50
#define JANGO_UPDATE_SWOOP_STATE_TIMER_FRAMES 30
#define JANGO_ENTER_HURT_STATE_TIMER_FRAMES 30
#define JANGO_UPDATE_HURT_STATE_TIMER_FRAMES 30
#define JANGO_HANDLE_CYLINDER_HIT_TIMER_FRAMES 30

#define JANGO_PATH_ID_PARAM_MASK 0xff
#define JANGO_CARRIED_ITEM_PARAM_SHIFT 8
#define JANGO_CARRIED_ITEM_PARAM_MASK 0xf
#define JANGO_HELD_ITEM_PARAM_SHIFT 0xc
#define JANGO_HELD_ITEM_PARAM_MASK 0xf

#define JANGO_BLEND_FRAMES 4

#define JANGO_POS_SHIFT 3
extern "C" int AngleDiff(int a, int b);
#include "engine/path/path_cursor.h"
#include "engine/file/shared_file_ref.h"
#include "engine/save/save_file_decls.h"
#include "engine/save/save_file.h"
#include "game/player/player_actor.h"
#include "engine/model/model_blended.h"
#include "engine/animation/frame_control.h"
#include "game/actors/item/cap.h"
#include "audio/sound_player.h"
#include "game/stage/area_ids.h"

#define JANGO_SILVER_STAR_MODE 2
#define JANGO_NUM_PATH_NODES 4
#define JANGO_PATH_PICK_PERIOD 8

#define JANGO_VULN_FLAGS (DCC_MEGA_CHARACTER | DCC_GROUND_POUND | DCC_PUNCH | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK | DCC_DIVE | DCC_EGG | DCC_EXPLOSION | DCC_YOSHI_TONGUE | 0x30800)

#define JANGO_SHADOW_ALPHA 15

#define MFLAG_OFF_SCREEN 0x8

typedef int (daJango_c::*JangoPMF)();

struct JangoSwoopRec {
    JangoPMF enter;
    JangoPMF update;
    u8 tailFill[4];

    JangoSwoopRec()
    {
        enter = &daJango_c::EnterSwoopState;
        update = &daJango_c::UpdateSwoopState;
    }
};

extern ModelFile gJangoModelFile;
extern AnimFile gJangoAttackAnimationFile;
extern AnimFile gJangoDamageAnimationFile;
extern AnimFile gJangoFlyAnimationFile;
extern JangoPMF sFlyPathState[2];
extern JangoPMF sCircleState[2];
extern JangoPMF sHurtState[2];
extern JangoPMF sRiseState[2];
extern JangoSwoopRec sSwoopState;

enum Bool { FALSE, TRUE };

struct BCA_File;

extern signed char gCurrentSublevel;
void PlayBank3SoundAtPosition(unsigned int, const Vector3 *);
extern ModelFile gMarioCapModelFile;
extern ModelFile gLuigiCapModelFile;
extern ModelFile gWarioCapModelFile;
extern daPly_c *gPlayers[];

enum {
    ACTOR_STAR = 178,
    ACTOR_SILVER_STAR = 179,
    ACTOR_PLAYER = 191,
    ACTOR_OBJ_MARIO_CAP = 269
};

enum { SPAWN_ITEM_SILVER_STAR = 2 };
enum { CARRIES_NO_STAR = 0, CARRIES_STAR = 1 };

enum {
    SND_HELD_RELEASED = 0xa,
    SND_AT_SWOOP_ENTER = 0xee,
    SND_AT_HURT_ENTER = 0xef
};
enum { PARTICLE_AT_HURT_ENTER = 0x7e };

static inline int IsOffScreen(dActor_c *actor) {
    return (actor->mFlags & MFLAG_OFF_SCREEN) != 0;
}

static inline int IsNoControl(daPly_c *player) {
    return player->mIsNoControl != 0;
}

daJango_c *daJango_c_classInit() {
    return new daJango_c();
}

s32 daJango_c::OnAimedAtWithEgg() {
    return FX32_CONST(112);
}

int daJango_c::InitResources()
{
    void *bmd;
    dActor_c *spawned;
    daPly_c *pl;

    bmd = dExtSimpleModel_c::LoadFile(gJangoModelFile);
    mBlendAnmModel.SetFile((BMD_File *)bmd, 1, -1);
    mShadowModel.InitCylinder();
    dExtFrameCtrl_c::LoadFile(gJangoAttackAnimationFile);
    dExtFrameCtrl_c::LoadFile(gJangoDamageAnimationFile);
    dExtFrameCtrl_c::LoadFile(gJangoFlyAnimationFile);
    dExtSimpleModel_c::LoadFile(gMarioCapModelFile);
    dExtSimpleModel_c::LoadFile(gLuigiCapModelFile);
    dExtSimpleModel_c::LoadFile(gWarioCapModelFile);

    mPathId = param1 & JANGO_PATH_ID_PARAM_MASK;
    mCarriedItem = (param1 >> JANGO_CARRIED_ITEM_PARAM_SHIFT) & JANGO_CARRIED_ITEM_PARAM_MASK;
    mHeldItemParam = (param1 >> JANGO_HELD_ITEM_PARAM_SHIFT) & JANGO_HELD_ITEM_PARAM_MASK;
    if (mPathId < 0)
        mPathId = 0;
    if (mCarriedItem == JANGO_NO_ITEM)
        mCarriedItem = 0;
    if (mCarriedItem == SPAWN_ITEM_SILVER_STAR) {
        mSilverStarFlag = JANGO_SILVER_STAR_MODE;
        mCarriedItem = CARRIES_STAR;
    }

    PathPtr path1;
    path1.FromID(mPathId);
    mPathNodeCount = JANGO_NUM_PATH_NODES;
    mTerminalVelocity = -FX32_CONST(30);
    mSpawnPos.x = mPos.x;
    mSpawnPos.y = mPos.y;
    mSpawnPos.z = mPos.z;
    mdCcAc_c1.Init(this, FX32_CONST(100), FX32_CONST(160), DCC_CHAR_MOVEMENT | DCC_ENEMY, JANGO_VULN_FLAGS);
    mdCcAc_c2.Init(this, FX32_CONST(60), FX32_CONST(160), DCC_ENEMY, 0);
    mWithMeshClsn.Init(this, FX32_CONST(30), FX32_CONST(30), 0, 0);

    PathPtr path2;
    path2.FromID(mPathId);
    path2.GetNode(mPathNodePos, mPathNodeIndex);
    mBlendAnmModel.speed = FX32_ONE;
    mHeldActorID = 0;

    if (mCarriedItem == CARRIES_STAR) {
        if (mSilverStarFlag != JANGO_SILVER_STAR_MODE) {
            spawned = dActor_c::Spawn(ACTOR_STAR, mHeldItemParam | JANGO_STAR_PARAM_INIT, mPos, 0, mAreaId, -1);
        } else {
            spawned = dActor_c::Spawn(ACTOR_SILVER_STAR, JANGO_STAR_PARAM_INIT, mPos, 0, mAreaId, -1);
        }
        if (spawned != 0) {
            mHeldActorID = spawned->uniqueID;

            spawned->SetRanges(FX32_CONST(100), FX32_CONST(600), FX32_CONST(8000), FX32_CONST(8000));
        }
        mPos.x = mPathNodePos.x;
        mPos.y = mPathNodePos.y;
        mPos.z = mPathNodePos.z;
        ChangeState(&sFlyPathState);
    } else {
        pl = gPlayers[0];

        if (pl != 0 && pl->param1 != PLAYER_CHAR_YOSHI && SaveData::HasPlayerLostCap() != 0) {
            {
                unsigned int hat = pl->mCharacter;
                int area = mAreaId;
                unsigned int param = 0;
                param = param | (hat << 8);
                spawned = dActor_c::Spawn(ACTOR_OBJ_MARIO_CAP, param, mPos, 0, area, -1);
            }
            if (spawned != 0) {
                spawned->SetRanges(FX32_CONST(100), FX32_CONST(600), FX32_CONST(8000), FX32_CONST(8000));
                mHeldActorID = spawned->uniqueID;
            }
        }
        mTargetAngleY = Vec3_HorzAngle(&mPos, &mSpawnPos);
        ChangeState(sCircleState);
    }
    return 1;
}

typedef int (daJango_c::*PMF)();
struct StateRecord { PMF enter; PMF update; };
struct dCc_c;
struct dBgCh_Actr;

int daJango_c::Behavior()
{
    StateRecord *m;

    DecIfAbove0_Short(&mStateTimer);
    DecIfAbove0_Short(&mTimer);

    m = (StateRecord *)mState;
    if (m->update != 0)
        (this->*(m->update))();

    {
        int accum = mSpeed.y;
        int a0 = mVertAccel;
        int lim = mTerminalVelocity;
        int sum = accum + a0;
        if (sum >= lim)
            lim = sum;
        int t = mSpeed.z;
        mSpeed.y = lim;
        mSpeed.z = t;
    }
    UpdatePosWithOnlySpeed(&mdCcAc_c1);
    UpdateWMClsn(mWithMeshClsn, 0);

    mAngle.x = mPrevAngle.x;
    mAngle.y = mPrevAngle.y;
    mAngle.z = mPrevAngle.z;
    UpdateModelAndShadow();

    unsigned int actorId = mHeldActorID;
    if (actorId != 0) {
        dActor_c *p = dActor_c::FindWithID(actorId);
        if (p != 0) {
            if (mCarriedItem == CARRIES_STAR) {
                p->mPos.x = mHeldPos.x;
                p->mPos.y = mHeldPos.y;
                p->mPos.z = mHeldPos.z;
            } else if (static_cast<daObjMarioCap_c *>(p)->mTaken == 0) {
                p->mPos.x = mHeldPos.x;
                p->mPos.y = mHeldPos.y;
                p->mPos.z = mHeldPos.z;
            } else {
                mHeldActorID = 0;
                ((void (*)(int, int))Sound_PlayBank2_2D)(SND_HELD_RELEASED, 0);
                mTimer = JANGO_BEHAVIOR_TIMER_FRAMES;
                ChangeState(sCircleState);
            }
        } else {
            mHeldActorID = 0;
            ((void (*)(int, int))Sound_PlayBank2_2D)(SND_HELD_RELEASED, 0);
            mTimer = JANGO_BEHAVIOR_TIMER_FRAMES;
            ChangeState(sCircleState);
        }
    } else if (mCarriedItem == CARRIES_STAR && mSilverStarFlag != JANGO_SILVER_STAR_MODE) {
        if (IsOffScreen(this))
            MarkForDestruction();
    }

    mBlendAnmModel.Advance();
    if (mState != (void *)sHurtState) {
        HandleCylinderHit();
    }

    mdCcAc_c1.Clear();
    mdCcAc_c1.Update();
    mdCcAc_c2.Clear();
    mdCcAc_c2.Update();

    return 1;
}

int daJango_c::Render()
{
    mBlendAnmModel.Render(0);
    return 1;
}

void daJango_c::OnPendingDestroy()
{
}

int daJango_c::CleanupResources()
{
    gMarioCapModelFile.Release();
    gLuigiCapModelFile.Release();
    gWarioCapModelFile.Release();
    gJangoModelFile.Release();
    gJangoAttackAnimationFile.Release();
    gJangoDamageAnimationFile.Release();
    gJangoFlyAnimationFile.Release();
    return 1;
}

void daJango_c::UpdateModelAndShadow() {
    Vector3 v;
    dActor_c* actor;

    Vec3_Asr(&v, &mPos, JANGO_POS_SHIFT);
    Matrix4x3_FromTranslation(&gScratchMtx, v.x, v.y, v.z);
    Matrix4x3_ApplyInPlaceToRotationZXYExt(&gScratchMtx, mAngle.x, mAngle.y, mAngle.z);
    mBlendAnmModel.mat4x3 = gScratchMtx;

    if (mHeldActorID != 0)
    {
        actor = dActor_c::FindWithID(mHeldActorID);
        if (actor != 0)
        {
            mHeldPos.x = 0;
            mHeldPos.y = 0;
            mHeldPos.z = 0;
            MTX_Concat43(&mBlendAnmModel.data.transforms[JANGO_HELD_ITEM_JOINT], &mBlendAnmModel.mat4x3, &mHeldMat);
            mHeldPos.x = gScratchMtx.t.x;
            mHeldPos.y = gScratchMtx.t.y;
            mHeldPos.z = gScratchMtx.t.z;
            mHeldPos.x <<= 3;
            mHeldPos.y <<= 3;
            mHeldPos.z <<= 3;
            if (mCarriedItem == CARRIES_STAR)
            {
                Matrix4x3_FromTranslation(&gScratchMtx, -FX32_CONST(13), FX32_CONST(3), -FX32_CONST(4));
                Matrix4x3_ApplyInPlaceToRotationXYZExt(&gScratchMtx, 0, -DEG(180), -FX32_CONST(4.25));
            }
            else
            {
                Matrix4x3_FromTranslation(&gScratchMtx, -FX32_CONST(7), FX32_CONST(1.5), 0);
                Matrix4x3_ApplyInPlaceToRotationXYZExt(&gScratchMtx, -DEG(67.5), -DEG(180), -FX32_CONST(4));
            }
            MTX_Concat43(&gScratchMtx, &mHeldMat, &mHeldMat);
            actor->mCarryMatrix = &mHeldMat;
        }
    }

    Matrix4x3_FromTranslation(&gScratchMtx, mPos.x >> 3, (mPos.y - FX32_CONST(24)) >> 3, mPos.z >> 3);
    mShadowMat = gScratchMtx;
    DropShadowRadHeight(mShadowModel, mShadowMat, FX32_CONST(64), FX32_CONST(600), JANGO_SHADOW_ALPHA);
}

int daJango_c::ChangeState(void *p) {
    StateRecord *qq = (StateRecord *)p;
    mState = qq;
    StateRecord *q = (StateRecord *)mState;
    if (q->enter == 0)
        return 1;
    return (this->*q->enter)();
}

int daJango_c::EnterFlyPathState() {
    Vector3 in;
    Vector3 out;

    mSpeed.x = 0;
    mSpeed.y = 0;
    mSpeed.z = 0;

    if (mRiseToFarNode == 1) {
        in.x = 0; in.y = 0; in.z = 0;
        out.x = 0; out.y = 0; out.z = 0;
        in.z = FX32_CONST(20);
        Matrix4x3_FromRotationY(&gScratchMtx, mAngle.y);
        Matrix4x3_ApplyInPlaceToRotationX(&gScratchMtx, -DEG(90));
        MTX_MultVec43(&in, &gScratchMtx, &out);
        mSpeed.y = out.y;
        mStateTimer = JANGO_ENTER_FLY_PATH_STATE_TIMER_FRAMES;
    }

    mBlendAnmModel.SetAnim(*(BCA_File *)gJangoFlyAnimationFile.filePtr, JANGO_BLEND_FRAMES, ANIM_LOOP, FX32_ONE, 0);
    return 1;
}

int daJango_c::UpdateFlyPathState() {
    PathPtr path;
    int zero[6];
    Vector3 node;
    Vector3 node2;
    Vector3 diff;
    Vector3 scaled;
    int len;
    s32 idx;

    path.FromID(mPathId);
    zero[0] = 0; zero[1] = 0; zero[2] = 0; zero[3] = 0; zero[4] = 0; zero[5] = 0;
    path.GetNode(node, mPathNodeIndex);
    ApproachAngle(&mPrevAngle.y, Vec3_HorzAngle(&mPos, &node), JANGO_PATH_TURN_DIV, DEG(2.8125), DEG(1.40625));
    ApproachAngle(&mPrevAngle.z, 0, JANGO_PATH_TURN_DIV, DEG(1.40625), DEG(0.44));

    idx = mPathNodeIndex - 1;
    if (idx < 0)
        idx = mPathNodeCount - 1;
    path.GetNode(node2, idx);
    Vec3_Sub(&diff, &mPos, &node);
    len = VEC_Mag(&diff);

    if (len == 0 || len <= FX32_CONST(20)) {
        mPathPickTick = JANGO_PATH_PICK_PERIOD - 1;
        if (mSilverStarFlag == JANGO_SILVER_STAR_MODE || (u8)(s8)(gCurrentSublevel - SUBLEVEL_TIBI_DEKA_D) <= 1) {
            mPathNodeIndex++;
            if (mPathNodeIndex >= JANGO_NUM_PATH_NODES)
                mPathNodeIndex = 0;
        } else if (ChangeTarget() == 0) {
            u32 r = (u32)RandomIntInternal(&gActorRng.value) >> 8 & (JANGO_NUM_PATH_NODES - 1);
            if (mPathNodeIndex != r) {
                mPathNodeIndex = r;
            } else {
                mPathNodeIndex++;
                mPathNodeIndex &= JANGO_NUM_PATH_NODES - 1;
            }
        }
        mPos.x = node.x;
        mPos.y = node.y;
        mPos.z = node.z;
        mPathNodePos.x = mPos.x;
        mPathNodePos.y = mPos.y;
        mPathNodePos.z = mPos.z;
        zero[2] = 0;
        zero[0] = 0;
        zero[1] = 0;
        zero[2] = FX32_CONST(20);
        Matrix4x3_FromRotationY(&gScratchMtx, mAngle.y);
        MTX_MultVec43((Vector3 *)zero, &gScratchMtx, &mSpeed);
        ChangeState(sCircleState);
        return 1;
    }

    if (AngleDiff(Vec3_HorzAngle(&mPos, &node), mAngle.y) < DEG(45)) {
        int s;
        zero[1] = mPos.y;
        s = FX_Div(FX32_CONST(20), len);
        Vec3_MulScalar(&scaled, &diff, s);
        VEC_Subtract(&mPos, &scaled, &mPos);
        if (mRiseToFarNode == 1) {
            mPos.y = zero[1];
            if (mStateTimer == 0) {
                mSpeed.y = 0;
                mRiseToFarNode = 0;
            }
        }
    }
    return 1;
}

int daJango_c::EnterCircleState() {
    mTargetAngleY = mAngle.y;
    mStateParam = 0;
    mStateTimer = (((unsigned int)RandomIntInternal(&gActorRng.value) >> 8) & JANGO_CIRCLE_RAND_MASK) * JANGO_CIRCLE_STEP_FRAMES + JANGO_CIRCLE_MIN_FRAMES;
    if (mHitPlayer == 1) {
        mStateTimer = 0;
        mHitPlayer = 0;
    }
    mLeaveDelay = 0;
    mBlendAnmModel.SetAnim(*(BCA_File *)gJangoFlyAnimationFile.filePtr, JANGO_BLEND_FRAMES, ANIM_LOOP, FX32_ONE, 0);
    if (mSilverStarFlag == JANGO_SILVER_STAR_MODE || (unsigned char)(signed char)(gCurrentSublevel - SUBLEVEL_TIBI_DEKA_D) <= 1) {
        mLeaveDelay = JANGO_ENTER_CIRCLE_STATE_LEAVE_DELAY_FRAMES;
        mStateTimer = 0;
    }
    return 1;
}

int daJango_c::UpdateCircleState() {
    s16 angV;
    s16 angD;
    daPly_c *player;
    Vector3 ppos;
    Vector3 node;
    int thr;
    s8 stage;
    int *pp;
    int coord;

    if (mTimer != 0) {
        if (mWithMeshClsn.IsOnWall() != 0) {
            mTargetAngleY = (s16)(mPrevAngle.y + DEG(90));
        } else {
            mTargetAngleY = Vec3_HorzAngle(&mPos, &mSpawnPos);
        }
        ApproachLinear(mPrevAngle.y, mTargetAngleY, DEG(22.5));
        ApproachLinear(mPrevAngle.x, Vec3_VertAngle(&mPos, &mSpawnPos), DEG(7.03125));
        ApproachLinear(mPrevAngle.z, 0, DEG(7.03125));
        if (Vec3_Dist(&mPos, &mSpawnPos) < FX32_CONST(500)) {
            mTimer = 0;
        } else {
            mTimer = JANGO_UPDATE_CIRCLE_STATE_TIMER_FRAMES;
        }
        UpdateCircleVelocity();
        return 1;
    }

    if (mCarriedItem == CARRIES_NO_STAR && mHeldActorID == 0) {
        angV = Vec3_VertAngle(&mPos, &mSpawnPos);
        angD = (s16)(AngleDiff(mTargetAngleY, mPrevAngle.y) / JANGO_BANK_DIV);
    } else {
        angV = Vec3_VertAngle(&mPos, &mPathNodePos);
        angD = (s16)(AngleDiff(mTargetAngleY, mPrevAngle.y) / JANGO_BANK_DIV);
    }

    if (gCurrentSublevel == SUBLEVEL_DESERT_LAND) {
        ApproachAngle(&mPrevAngle.x, angV, JANGO_PATH_TURN_DIV, DEG(5.625), DEG(2.8125));
    } else {
        ApproachLinear(mPrevAngle.x, angV, DEG(4.21875));
    }
    ApproachAngle(&mPrevAngle.z, angD, JANGO_PATH_TURN_DIV, DEG(2.8125), DEG(1.40625));

    if (gCurrentSublevel == SUBLEVEL_DESERT_LAND || mSilverStarFlag == JANGO_SILVER_STAR_MODE) {
        mPrevAngle.y -= DEG(2.8125);
    } else {
        mPrevAngle.y -= DEG(5.625);
    }

    if (mHeldActorID == 0 && mCarriedItem == CARRIES_NO_STAR) {
        if (SaveData::HasPlayerLostCap() == 0) {
            player = ClosestPlayer();
            if (player != 0) {
                pp = &player->mPos.x;
                coord = pp[0];
                ppos.x = coord;
                coord = pp[1];
                stage = gCurrentSublevel;
                ppos.y = coord;
                coord = pp[2];
                ppos.z = coord;
                if (stage != SUBLEVEL_DESERT_LAND && (mPos.y + FX32_CONST(40) < ppos.y || player->mIsUnderwater != 0)) {
                    UpdateCircleVelocity();
                    return 1;
                }
                thr = FX32_CONST(1000);
                ppos.y = mPos.y;
                if (stage != SUBLEVEL_DESERT_LAND) {
                    thr = FX32_CONST(700);
                }
                if (Vec3_Dist(&mPos, &ppos) < thr) {
                    if (!IsNoControl(player) && player->mIsVanish == 0)
                        ChangeState(&sSwoopState);
                }
            }
        }
        UpdateCircleVelocity();
        return 1;
    }

    if (angD < DEG(4.21875)) {
        if (mStateParam == 1) {
            mBlendAnmModel.SetAnim(*(BCA_File *)gJangoFlyAnimationFile.filePtr, JANGO_BLEND_FRAMES, ANIM_LOOP, FX32_ONE, 0);
            if (mSilverStarFlag == JANGO_SILVER_STAR_MODE || (unsigned)(u8)(s8)(gCurrentSublevel - SUBLEVEL_TIBI_DEKA_D) <= 1u) {
                mLeaveDelay--;
                if (mLeaveDelay <= 0) {
                    mLeaveDelay = 0;
                }
            }
            mStateParam = JANGO_ATTACK_ANIM_RUNNING;
        }
    } else if (mStateParam == 0) {
        mBlendAnmModel.SetAnim(*(BCA_File *)gJangoAttackAnimationFile.filePtr, JANGO_BLEND_FRAMES, ANIM_LOOP, FX32_ONE, 0);
        mStateParam++;
    }

    if (mStateParam >= JANGO_ATTACK_ANIM_RUNNING) {
        mStateParam++;
        if (mStateParam > JANGO_ATTACK_ANIM_END) {
            mStateParam = 0;
        }
    }

    if (mSilverStarFlag != JANGO_SILVER_STAR_MODE && gCurrentSublevel != SUBLEVEL_TIBI_DEKA_D && gCurrentSublevel != SUBLEVEL_TIBI_DEKA_T &&
        (mCarriedItem != CARRIES_NO_STAR || mHeldActorID != 0) && ChangeTarget() != 0 &&
        mStateTimer != 0) {
        mStateTimer = 0;
    }

    UpdateCircleVelocity();

    if (mStateTimer == 0 && mLeaveDelay == 0) {
        PathPtr path;
        path.FromID(mPathId);
        path.GetNode(node, mPathNodeIndex);
        if (AngleDiff(Vec3_HorzAngle(&mPos, &node), mAngle.y) < DEG(45)) {
            ChangeState(&sFlyPathState);
        }
    }

    return 1;
}

int daJango_c::EnterSwoopState() {
    if (gCurrentSublevel == SUBLEVEL_DESERT_LAND) {
        mStateTimer = JANGO_ENTER_SWOOP_STATE_TIMER_FRAMES;
    } else {
        mStateTimer = (((unsigned)RandomIntInternal(&gActorRng.value) >> 8) & JANGO_SWOOP_RAND_MASK) + JANGO_SWOOP_MIN_FRAMES;
    }
    mSpeed.x = 0;
    mSpeed.y = 0;
    mSpeed.z = 0;
    PlayBank3SoundAtPosition(SND_AT_SWOOP_ENTER, &mCamSpacePos);
    mStateParam = ((((unsigned)RandomIntInternal(&gActorRng.value) >> 8) & JANGO_SWOOP_TURN_RAND_MASK) << 8) + JANGO_SWOOP_TURN_BASE;
    mBlendAnmModel.SetAnim(*(BCA_File *)gJangoAttackAnimationFile.filePtr, JANGO_BLEND_FRAMES, ANIM_LOOP, FX32_ONE, 0);
    return 1;
}

int daJango_c::UpdateSwoopState() {
    Vector3 v;
    s16 pitch;
    daPly_c *player;
    int tx, ty, tz;

    pitch = 0;
    v.x = 0;
    v.y = 0;
    v.z = 0;
    player = ClosestPlayer();
    if (player != 0) {
        if (player->mIsVanish == 1) {
            mTimer = JANGO_UPDATE_SWOOP_STATE_TIMER_FRAMES;
            ChangeState(sCircleState);
            return 1;
        }

        VecFx32 t = *(VecFx32 *)&player->mPos;
        tx = t.x;
        {
            int y = player->mGroundY;
            t.y = y;
            t.y = y + FX32_CONST(40);
        }
        tz = t.z;
        ty = t.y;
        Vector3 hv;
        hv.x = tx; hv.y = ty; hv.z = tz;
        mTargetAngleY = Vec3_HorzAngle(&mPos, &hv);
        Vector3 vv;
        vv.x = tx; vv.y = ty; vv.z = tz;
        pitch = Vec3_VertAngle(&mPos, &vv);
    }
    if (gCurrentSublevel == SUBLEVEL_DESERT_LAND) {
        ApproachLinear(mPrevAngle.y, mTargetAngleY, (s16)mStateParam);
        ApproachLinear(mPrevAngle.x, pitch, (s16)mStateParam);
    } else {
        ApproachLinear(mPrevAngle.y, mTargetAngleY, (s16)(mStateParam + DEG(7.03125)));
        ApproachLinear(mPrevAngle.x, pitch, (s16)(mStateParam + DEG(7.03125)));
    }
    v.z = FX32_CONST(30);
    Matrix4x3_FromRotationY(&gScratchMtx, mAngle.y);
    Matrix4x3_ApplyInPlaceToRotationX(&gScratchMtx, mAngle.x);
    MTX_MultVec43(&v, &gScratchMtx, &mSpeed);
    HandleCylinderHit();
    if (mStateTimer == 0 || mWithMeshClsn.IsOnWall() != 0) {
        mTimer = JANGO_UPDATE_SWOOP_STATE_TIMER_FRAMES;
        ChangeState(sCircleState);
    }
    return 1;
}

int daJango_c::EnterHurtState() {
    dActor_c* found;
    mBlendAnmModel.SetAnim(*(BCA_File *)gJangoDamageAnimationFile.filePtr, JANGO_BLEND_FRAMES, ANIM_PLAY_ONCE, FX32_ONE, 0);
    mStateParam = 1;
    if (mHeldActorID != 0 && (found = dActor_c::FindWithID(mHeldActorID)) != 0) {
        found->mVertAccel = -FX32_CONST(2);
        found->mTerminalVelocity = -FX32_CONST(50);
        found->mCarryMatrix = 0;
        if (mCarriedItem == CARRIES_STAR) {
            ((fBase_c*)found)->MarkForDestruction();
            if (mSilverStarFlag != JANGO_SILVER_STAR_MODE) {
                dActor_c::Spawn(ACTOR_STAR, mHeldItemParam | JANGO_STAR_PARAM_DROP, mPos, &mAngle, mAreaId, -1);
            } else {
                dActor_c::Spawn(ACTOR_SILVER_STAR, JANGO_SILVER_STAR_PARAM_DROP, mPos, &mAngle, mAreaId, -1);
                mCarriedItem = CARRIES_NO_STAR;
            }
        } else {
            Sound_PlayBank2_2D(SND_HELD_RELEASED);
        }
        mStateParam = 0;
        mHeldActorID = 0;
        mTimer = JANGO_ENTER_HURT_STATE_TIMER_FRAMES;
    }
    PlayBank3SoundAtPosition(SND_AT_HURT_ENTER, &mCamSpacePos);
    Particle::System::NewSimple(PARTICLE_AT_HURT_ENTER, mPos.x, mPos.y, mPos.z);
    mSpeed.x = 0;
    mSpeed.y = 0;
    mSpeed.z = 0;
    mVertAccel = 0;
    return 1;
}

int daJango_c::UpdateHurtState() {
    int f = mBlendAnmModel.currFrame;
    int fc = mBlendAnmModel.GetFrameCount();
    if ((int)((unsigned int)(f << 4) >> 16) >= fc - 1) {
        mTimer = JANGO_UPDATE_HURT_STATE_TIMER_FRAMES;
        ChangeState(sCircleState);
    }
    return 1;
}

int daJango_c::EnterRiseState() {
    mBlendAnmModel.speed = FX32_CONST(2);
    mSpeed.x = 0;
    mSpeed.y = 0;
    mSpeed.z = 0;
    mVertAccel = 0;
    mBlendAnmModel.SetAnim(*(BCA_File *)gJangoFlyAnimationFile.filePtr, JANGO_BLEND_FRAMES, ANIM_LOOP, FX32_ONE, 0);
    return 1;
}

int daJango_c::UpdateRiseState() {
    mSpeed.y = FX32_CONST(20);
    ApproachLinear(mPrevAngle.x, 0, DEG(4.21875));
    ApproachLinear(mPrevAngle.z, 0, DEG(4.21875));
    if (mPos.y >= mPathNodePos.y - FX32_CONST(2)) {
        mSpeed.x = 0;
        mSpeed.y = 0;
        mSpeed.z = 0;
        mPos.y = mPathNodePos.y;
        mBlendAnmModel.speed = FX32_ONE;
        ChangeState(sCircleState);
    }
    return 1;
}

int daJango_c::HandleCylinderHit() {
    daPly_c *pl;
    dActor_c *sp;
    Vector3 pos;
    unsigned int flag;
    int fl;
    int id;
    enum Bool isPlayer;
    void *state;
    int r;
    u8 hc;
    u8 st;
    int newchar;

    id = mdCcAc_c1.otherOwner;
    if (id != 0) {
        pl = (daPly_c *)dActor_c::FindWithID(id);
        if (pl == 0)
            return (int)pl;
        fl = mdCcAc_c1.hitFlags;
        if ((fl & DCC_EXPLOSION) != 0)
            return ChangeState(sHurtState);
        if ((fl & JANGO_HIT_FLAGS_FROM_PLAYER) != 0)
            return ChangeState(sHurtState);
        isPlayer = (enum Bool)(pl->actorID == ACTOR_PLAYER);
        if (isPlayer) {
            if (BumpedUnderneathByPlayer(*pl) == 1 ||
                pl->mIsMetal == 1 ||
                pl->IsOnShell() == 1)
                return ChangeState(sHurtState);
        }
    }

    id = mdCcAc_c2.otherOwner;
    if (id == 0)
        return id;
    pl = (daPly_c *)dActor_c::FindWithID(id);
    if (pl == 0)
        return (int)pl;
    isPlayer = (enum Bool)(pl->actorID == ACTOR_PLAYER);
    if (!isPlayer)
        return (int)isPlayer;
    state = &sSwoopState;
    if (mState != state)
        return (int)state;
    r = pl->IsCollectingCap();
    if (r != 0)
        return r;
    r = mHeldActorID;
    if (r != 0)
        return r;

    st = mSilverStarFlag;
    hc = pl->mCharacter;
    if (st != JANGO_SILVER_STAR_MODE && pl->mHasWings == 0 && pl->mIsBalloon == 0 && pl->mIsVanish == 0 &&
        pl->mIsMetal == 0 && pl->param1 != PLAYER_CHAR_YOSHI) {
        newchar = pl->param1;
        if (hc != newchar) {
            pl->SetNewHatCharacter(hc, 0, 0);
        } else {
            r = SaveData::HasPlayerLostCap();
            if (r != 0)
                return r;
            SaveData::PlayerLoseCap();
        }
        {
            int area = mAreaId;
            unsigned int ch = pl->param1;
            unsigned int param = 0;
            param = param | (ch << 8);
            sp = dActor_c::Spawn(ACTOR_OBJ_MARIO_CAP, param, mPos, 0, area, -1);
        }
        if (sp != 0) {
            sp->SetRanges(FX32_CONST(100), FX32_CONST(600), FX32_CONST(8000), FX32_CONST(8000));
            mHeldActorID = sp->uniqueID;
            ChangeState(sCircleState);
        }
    }

    mHitPlayer = 1;
    flag = 0;
    if (mSilverStarFlag == JANGO_SILVER_STAR_MODE || pl->param1 == PLAYER_CHAR_YOSHI)
        flag = 1;

    pos.x = mPos.x;
    pos.y = mPos.y;
    pos.z = mPos.z;
    r = pl->Hurt(pos, flag, FX32_CONST(12), 1, 0, 1);
    if (r == 0)
        return r;
    mTimer = JANGO_HANDLE_CYLINDER_HIT_TIMER_FRAMES;
    return ChangeState(sCircleState);
}

int daJango_c::ChangeTarget() {
    daPly_c *player;
    Vector3 node;
    Vector3 best;
    Vector3 ppos;
    int i;
    int bestIdx;
    int bestDist;

    mPathPickTick++;
    mPathPickTick &= JANGO_PATH_PICK_PERIOD - 1;
    if (mPathPickTick != 0)
        return 0;

    player = ClosestPlayer();
    PathPtr path;
    path.FromID(mPathId);

    bestIdx = 0;
    node.x = bestIdx; node.y = bestIdx; node.z = bestIdx;
    best.x = bestIdx; best.y = bestIdx; best.z = bestIdx;

    if (player != 0) {
        int *pp = &player->mPos.x;
        ppos.x = *pp;
        i = bestIdx;
        ppos.y = pp[1];
        bestDist = FX32_CONST(65536);
        ppos.z = pp[2];
        while (i < JANGO_NUM_PATH_NODES) {
            path.GetNode(node, i);
            if (bestDist > Vec3_HorzDist(&node, &ppos)) {
                bestIdx = i;
                bestDist = Vec3_HorzDist(&node, &ppos);
                best = node;
            }
            i = i + 1;
        }
    }

    if (Vec3_HorzDist(&best, &mPathNodePos) == 0)
        return 0;

    if (gCurrentSublevel == SUBLEVEL_DESERT_LAND) {
        mRiseToFarNode = 0;
        if (mPathNodeIndex == (bestIdx ^ (JANGO_NUM_PATH_NODES / 2)))
            mRiseToFarNode = 1;
    }
    mPathNodeIndex = bestIdx;
    return 1;
}

void daJango_c::UpdateCircleVelocity() {
    Vector3 v[2];
    v[0].z = 0;
    v[0].x = 0;
    v[0].y = 0;
    v[0].z = 0;
    v[1].x = 0;
    v[1].y = 0;
    v[1].z = 0;
    v[0].x = 0;
    v[0].y = 0;
    v[0].z = FX32_CONST(20);
    if (mCarriedItem == CARRIES_NO_STAR && mHeldActorID == 0) {
        if (mTimer == 0) {
            mPrevAngle.y -= DEG(1.40625);
        }
        v[0].z = FX32_CONST(40);
    }
    Matrix4x3_FromRotationY(&gScratchMtx, mAngle.y);
    Matrix4x3_ApplyInPlaceToRotationX(&gScratchMtx, mAngle.x);
    MTX_MultVec43(&v[0], &gScratchMtx, &mSpeed);
}

ModelFile gJangoModelFile(ASSET_JANGO_BMD);
AnimFile gJangoAttackAnimationFile(ASSET_JANGO_ATTACK_BCA);
AnimFile gJangoDamageAnimationFile(ASSET_JANGO_DAMAGE_BCA);
AnimFile gJangoFlyAnimationFile(ASSET_JANGO_FLY_BCA);

JangoPMF sFlyPathState[2] = {
    &daJango_c::EnterFlyPathState,
    &daJango_c::UpdateFlyPathState,
};

JangoPMF sCircleState[2] = {
    &daJango_c::EnterCircleState,
    &daJango_c::UpdateCircleState,
};

JangoSwoopRec sSwoopState;

JangoPMF sHurtState[2] = {
    &daJango_c::EnterHurtState,
    &daJango_c::UpdateHurtState,
};

JangoPMF sRiseState[2] = {
    &daJango_c::EnterRiseState,
    &daJango_c::UpdateRiseState,
};
