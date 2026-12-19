enum daObjBk_Lift_c_AssetId { ASSET_BK_LIFT01_BMD = 0x0599, ASSET_BK_LIFT01_KCL = 0x059a };

#include "game/game_common.h"

#include "game/actors/platform/fortress_tower_step.h"
#include "game/player/player_actor.h"
#include "audio/sound_player.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_world.h"
#include "engine/collision/terrain_query_ground.h"
#include "nitro/fx/fx_types.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/math/calc.h"
#include "audio/sound_ids.h"
#include "game/stage/area_ids.h"

#define OBJ_BK_LIFT_INIT_RESOURCES_MOVE_TIMER_FRAMES 135

#define OBJ_BK_LIFT_KIND_PARAM_MASK 0xff
#define OBJ_BK_LIFT_KIND_RISING 2
#define OBJ_BK_LIFT_TURN_FRAMES 135
#define OBJ_BK_LIFT_PAUSE_FRAMES 90

#define OBJ_BK_LIFT_CLSN_SCALE 0x199

#define OBJ_BK_LIFT_SHADOW_ALPHA 15

extern ClsnFile gBkLift01CollisionFile;
extern ModelFile gBkLift01ModelFile;
extern struct CLPS_Block sObjBkLiftClps;

extern s8 gCurrentSublevel;
extern u8 gCurrentStarId;

int IsStarCollectedInCurLevel(int starID);

daObjBk_Lift_c *daObjBk_Lift_c_classInit() {
    return new daObjBk_Lift_c();
}

#pragma long_calls on
void daObjBk_Lift_c::StoodOnCallback(dBgW *collider, dActor_c *lift, dActor_c *rider) {
    static_cast<daObjBk_Lift_c *>(lift)->OnStoodOn(rider);
}
#pragma long_calls off

void daObjBk_Lift_c::OnStoodOn(dActor_c *rider) {
    mJustSteppedOn = 1;
    mMove = 1;
}

int daObjBk_Lift_c::InitResources() {
    mModel.SetFile(dExtSimpleModel_c::LoadFile(gBkLift01ModelFile), 1, -1);
    mShadowModel.InitCuboid();
    UpdateModelPosAndRotY();
    UpdateClsnPosAndRot();

    mMeshCollider.SetFile(dBgW_Kc::LoadFile(gBkLift01CollisionFile), mClsnMat, OBJ_BK_LIFT_CLSN_SCALE, mAngle.y,
                          sObjBkLiftClps);
    mMeshCollider.SetBeforeClsnCallback(&dBgW::UpdatePosWithVelocity);
    mMeshCollider.SetStoodOnCallback(&StoodOnCallback);

    Vector3 probePos;
    probePos.x = mPos.x;
    probePos.y = mPos.y;
    probePos.z = mPos.z;
    probePos.y -= FX32_CONST(20);

    dBgCh_Gnd ground;
    ground.SetObjAndPos(probePos, 0);
    mFloorPosY = probePos.y;
    if (ground.DetectClsn())
        mFloorPosY = ground.clsnY;

    u16 angle = mAngle.y;
    int sine = FX_SinIdx(angle >> 4);
    mShadowOffsetX = FX_MUL(sine, FX32_CONST(200));
    angle = mAngle.y;
    int cosine = FX_CosIdx(angle >> 4);
    mShadowOffsetY = FX_MUL(cosine, FX32_CONST(200));

    UpdateShadow();

    mPrevAngle.y = mAngle.y + DEG(180);
    mMoveTimer = OBJ_BK_LIFT_INIT_RESOURCES_MOVE_TIMER_FRAMES;

    int kind = param1 & OBJ_BK_LIFT_KIND_PARAM_MASK;
    if (kind != OBJ_BK_LIFT_KIND_RISING) {
        mHorzSpeed = FX32_CONST(3);
    } else {
        mMinPosY = mPos.y;
        mMaxPosY = mMinPosY + FX32_CONST(500);
        mTerminalVelocity = -FX32_CONST(60);
        mSpeed.y = FX32_CONST(10);
    }

    if (gCurrentSublevel == SUBLEVEL_BATTAN_KING_MAP && (gCurrentStarId == 1 || IsStarCollectedInCurLevel(1) == 0) &&
        mPos.y >= FX32_CONST(3500))
        return 0;

    return 1;
}

int daObjBk_Lift_c::Behavior() {
    int kind = param1 & OBJ_BK_LIFT_KIND_PARAM_MASK;

    if (kind == 1) {
        if (DecIfAbove0_Byte(&mMoveTimer) == 0) {
            mPrevAngle.y += DEG(180);
            mMoveTimer = OBJ_BK_LIFT_TURN_FRAMES;
        }
        UpdatePos(0);
        UpdateModelPosAndRotY();
        if (IsClsnInRange(FX32_CONST(336), FX32_ONE) != 0)
            UpdateClsnPosAndRot();
    } else if (kind == OBJ_BK_LIFT_KIND_RISING) {
        if (DecIfAbove0_Byte(&mMoveTimer) == 0) {
            if (mMove != 0) {
                int flag;
                int bound;
                int y;

                UpdatePos(0);
                bound = mMinPosY;
                y = mPos.y;
                flag = (y >= bound);
                if (flag == 0) {
                    mPos.y = (y < bound) ? bound : y;
                    mSpeed.y = FX32_CONST(10);
                    if (mJustSteppedOn == 0)
                        mMove = 0;
                } else {
                    bound = mMaxPosY;
                    flag = (y <= bound);
                    if (flag == 0) {
                        mPos.y = (y > bound) ? bound : y;
                        mSpeed.y = -FX32_CONST(10);
                        mMoveTimer = OBJ_BK_LIFT_PAUSE_FRAMES;
                    }
                }
            }
        }
        UpdateModelPosAndRotY();
        if (IsClsnInRange(FX32_CONST(336), FX32_ONE) != 0)
            UpdateClsnPosAndRot();
        if (Vec3_Dist(&mPos, &mPrevPos) != 0) {
            mSoundID = Sound::PlayLong(mSoundID, NCS_SEQARC_SCENE, NCS_SE_SCL_MOVE, mCamSpacePos, 0);
        }
        mJustSteppedOn = 0;
    } else {
        IsClsnInRange(FX32_CONST(336), FX32_ONE);
    }

    mMeshCollider.SetClipRadius(FX32_CONST(336));
    mMeshCollider.SetClipOffsetY(FX32_ONE);
    UpdateShadow();
    return 1;
}

int daObjBk_Lift_c::Render() {
    mModel.Render(0);
    return 1;
}

int daObjBk_Lift_c::CleanupResources() {
    if (mMeshCollider.IsEnabled())
        mMeshCollider.Disable();

    gBkLift01ModelFile.Release();
    gBkLift01CollisionFile.Release();
    return 1;
}

void daObjBk_Lift_c::UpdateShadow() {
    mShadowMat = mModel.mat4x3;
    mShadowMat.t.x = (mPos.x - mShadowOffsetX) >> 3;
    mShadowMat.t.y = mFloorPosY >> 3;
    mShadowMat.t.z = (mPos.z - mShadowOffsetY) >> 3;
    DropShadowScaleXYZ(mShadowModel, mShadowMat, FX32_CONST(400), FX32_CONST(40), FX32_CONST(600), OBJ_BK_LIFT_SHADOW_ALPHA);
}

void daObjBk_Lift_c::OnHitByMegaChar(daPly_c &player) {
    player.IncMegaKillCount();
    Kill();
}

void daObjBk_Lift_c::Kill() {
    Vector3 dustPos;
    Particle::System::NewSimple(kPtclStoneBlockBreak, mPos.x, mPos.y, mPos.z);
    dustPos.x = mPos.x;
    dustPos.y = mPos.y;
    dustPos.z = mPos.z;
    PoofDustAt(dustPos);
    Sound::PlayBank3(NCS_SE_SCT_BLOCK_BURST, mCamSpacePos);
    MarkForDestruction();
}

ModelFile gBkLift01ModelFile(ASSET_BK_LIFT01_BMD);
ClsnFile gBkLift01CollisionFile(ASSET_BK_LIFT01_KCL);
