enum daObjBk_Botaosi_c_AssetId { ASSET_BK_BOTAOSI_BMD = 0x0589, ASSET_BK_BOTAOSI_KCL = 0x058a };

#pragma defer_codegen off

#include "game/actors/object/knock_down_plank.h"
#include "game/player/player_actor.h"
#include "audio/sound_player.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_world.h"
#include "engine/collision/terrain_query_ground.h"
#include "nitro/fx/fx_types.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "nitro/fx/fx_trigonometry.h"
#include "audio/sound_ids.h"
#include "game/stage/area_ids.h"

#define OBJ_BK_BOTAOSI_ON_HIT_BY_MEGA_CHAR_WOBBLE_TIMER_FRAMES 1600
#define OBJ_BK_BOTAOSI_HANDLE_HIT_WOBBLE_TIMER_FRAMES_LIMIT 800
#define OBJ_BK_BOTAOSI_HANDLE_HIT_WOBBLE_TIMER_FRAMES 1600

#define OBJ_BK_BOTAOSI_SHADOW_ALPHA 15

#define STATE_STAND 0
#define STATE_WOBBLE 1
#define STATE_FALL 2
#define STATE_FALLEN 3

extern ClsnFile gBkBotaosiCollisionFile;
extern ModelFile gBkBotaosiModelFile;
extern struct CLPS_Block sObjBkBotaosiClps;

extern s8 gCurrentSublevel;
extern u8 gCurrentStarId;

extern "C" {
int AngleDiff(int a, int b);
}
int IsStarCollectedInCurLevel(int starID);

daObjBk_Botaosi_c::~daObjBk_Botaosi_c() {}

void daObjBk_Botaosi_c::OnHitByMegaChar(daPly_c &player) {
    if (mState >= STATE_FALL)
        return;
    player.IncMegaKillCount();
    mState = STATE_FALL;
    mWobbleTimer = OBJ_BK_BOTAOSI_ON_HIT_BY_MEGA_CHAR_WOBBLE_TIMER_FRAMES;
}

#pragma long_calls on
void daObjBk_Botaosi_c::OnKicked(dActor_c &other) {
    HandleHit(&other);
}
#pragma long_calls off

#pragma long_calls on
void daObjBk_Botaosi_c::OnAttacked2(dActor_c &other) {
    HandleHit(&other);
}
#pragma long_calls off

void daObjBk_Botaosi_c::HandleHit(dActor_c *other) {
    int diff;
    s16 angle;

    if (mState >= STATE_FALL)
        return;
    if (mState == STATE_STAND)
        mState++;

    angle = Vec3_HorzAngle(&mPos, &other->mPos);
    diff = AngleDiff(angle, mAngle.y);
    if (diff < DEG(45)) {
        mKnockDir = -1;
    } else {
        if (diff < DEG(45)) {
        } else if (diff < DEG(135)) {
            return;
        }
        mKnockDir = 1;
    }

    if (mState == STATE_WOBBLE) {
        if (mWobbleTimer >= OBJ_BK_BOTAOSI_HANDLE_HIT_WOBBLE_TIMER_FRAMES_LIMIT) {
            if (other->mPos.y > mPos.y + FX32_CONST(100))
                mState++;
        }
    }
    mWobbleTimer = OBJ_BK_BOTAOSI_HANDLE_HIT_WOBBLE_TIMER_FRAMES;
}

void daObjBk_Botaosi_c::UpdateShadow() {
    u16 yaw;
    int lean = 0;
    int sine = FX_SinIdx((u16)mAngle.x >> 4);
    int tilt = FX_MUL(sine, FX32_CONST(2000));
    yaw = DEG(180);
    if (tilt <= 0) {
        yaw += DEG(180);
        tilt = -tilt;
    }
    lean = lean + tilt;
    Matrix4x3_FromRotationY(&mShadowMat, (s16)(mAngle.y + yaw));
    {
        int front = mFrontPos.x;
        int cosine = FX_CosIdx((u16)(s16)(mAngle.y + yaw) >> 4);
        mShadowMat.t.x = (front + FX_MUL(cosine, (lean >> 1))) >> 3;
    }
    mShadowMat.t.y = mFrontPos.y >> 3;
    {
        int front = mFrontPos.z;
        int sine2 = FX_SinIdx((u16)(s16)(mAngle.y + yaw) >> 4);
        mShadowMat.t.z = (front + FX_MUL(sine2, (lean >> 1))) >> 3;
    }
    if (mState >= STATE_FALL)
        mShadowMat.t.y = mFrontFloorY >> 3;
    DropShadowScaleXYZ(mShadowModel, mShadowMat, FX32_CONST(200), FX32_CONST(300), lean, OBJ_BK_BOTAOSI_SHADOW_ALPHA);
}

void daObjBk_Botaosi_c::UpdateModelMatrix() {
    Matrix4x3_FromRotationXYZExt(&mModel.mat4x3, mAngle.x, mAngle.y, mAngle.z);
    mModel.mat4x3.t.x = mPos.x >> 3;
    mModel.mat4x3.t.y = mPos.y >> 3;
    mModel.mat4x3.t.z = mPos.z >> 3;
}

int daObjBk_Botaosi_c::CleanupResources() {
    if (mMeshCollider.IsEnabled())
        mMeshCollider.Disable();

    gBkBotaosiModelFile.Release();
    gBkBotaosiCollisionFile.Release();
    return 1;
}

int daObjBk_Botaosi_c::Render() {
    mModel.Render(0);
    return 1;
}

int daObjBk_Botaosi_c::Behavior() {
    switch (mState) {
    case STATE_STAND:
        break;
    case STATE_WOBBLE: {
        unsigned short ang = mWobbleAng;
        int s = FX_SinIdx(ang >> 4);
        int amp = mKnockDir;
        int prod = amp * s;
        int d = FX_MUL(prod, mWobbleTimer);
        mAngle.x = d;
        if (mWobbleTimer <= 0) {
            mAngle.x = 0;
            mWobbleAng = 0;
            mState = STATE_STAND;
        } else {
            mWobbleTimer -= 8;
        }
        mWobbleAng += DEG(5.625);
        break;
    }
    case STATE_FALL: {
        int amt = mKnockDir << 0x17;
        mFallAngVel += amt >> 16;
        mAngle.x += mFallAngVel;
        if (mKnockDir == -1) {
            if (mAngle.x < -DEG(90)) {
                mAngle.x = -DEG(90);
                mFallAngVel = 0;
                mState++;

                Vector3 pos;
                pos.x = mPos.x;
                pos.y = mPos.y;
                pos.z = mPos.z;
                Earthquake(pos, FX32_CONST(8192));
                Sound::PlayBank3(NCS_SE_SCT_WALL_HIT, mCamSpacePos);
            }
        } else {
            mJumpSpeed += FX32_CONST(2);
            mPos.y += mJumpSpeed;
            int limit = mOriginalPosY + FX32_CONST(70);
            if (mPos.y > limit) {
                mPos.y = limit;
            }
            if (mAngle.x > DEG(90)) {
                mAngle.x = DEG(90);
                mFallAngVel = 0;
                mState++;

                Vector3 pos;
                pos.x = mPos.x;
                pos.y = mPos.y;
                pos.z = mPos.z;
                Earthquake(pos, FX32_CONST(8192));
                Sound::PlayBank3(NCS_SE_SCT_WALL_HIT, mCamSpacePos);
            }
        }
        break;
    }
    case STATE_FALLEN:
        break;
    default:
        break;
    }

    UpdateModelMatrix();
    if (IsClsnInRange(0, 0))
        UpdateClsnPosAndRot();
    UpdateShadow();
    return 1;
}

int daObjBk_Botaosi_c::InitResources() {
    Vector3 a, b, c, d;
    int one;

    mModel.SetFile(dExtSimpleModel_c::LoadFile(gBkBotaosiModelFile), 1, -1);
    mShadowModel.InitCuboid();
    UpdateModelMatrix();
    UpdateClsnPosAndRot();
    mMeshCollider.SetFile(dBgW_Kc::LoadFile(gBkBotaosiCollisionFile), mClsnMat, FX32_CONST(1.0), mAngle.y,
                          sObjBkBotaosiClps);

    mAngle.y += DEG(180);
    a.x = 0;
    a.y = 0;
    a.z = -FX32_CONST(250);
    b.x = 0;
    b.y = 0;
    b.z = 0;

    Matrix4x3_FromRotationY(&gScratchMtx, mAngle.y);
    MTX_MultVec43(&a, &gScratchMtx, &b);
    Vec3_Add(&c, &b, &mPos);
    c.y += FX32_CONST(20);

    dBgCh_Gnd gnd;
    gnd.SetObjAndPos(c, 0);
    mFrontFloorY = c.y;
    if (gnd.DetectClsn() != 0)
        mFrontFloorY = gnd.clsnY;

    a.x = 0;
    a.y = 0;
    a.z = FX32_CONST(50);
    b.x = 0;
    b.y = 0;
    b.z = 0;

    Matrix4x3_FromRotationY(&gScratchMtx, mAngle.y);
    MTX_MultVec43(&a, &gScratchMtx, &b);
    Vec3_Add(&d, &b, &mPos);

    one = 1;
    mFrontPos.x = d.x;
    mFrontPos.y = d.y;
    mFrontPos.z = d.z;
    mOriginalPosY = mPos.y;
    mKnockDir = one;

    if (gCurrentSublevel == SUBLEVEL_BATTAN_KING_MAP && (gCurrentStarId == 1 || IsStarCollectedInCurLevel(one) == 0) &&
        mPos.y >= FX32_CONST(3500)) {
        return 0;
    }
    return 1;
}

daObjBk_Botaosi_c *daObjBk_Botaosi_c_classInit() {
    return new daObjBk_Botaosi_c();
}

ModelFile gBkBotaosiModelFile(ASSET_BK_BOTAOSI_BMD);
ClsnFile gBkBotaosiCollisionFile(ASSET_BK_BOTAOSI_KCL);
