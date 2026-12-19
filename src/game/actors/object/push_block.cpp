enum daObjPushblock_c_AssetId {
    ASSET_OBJ_PUSHBLOCK_BMD = 0x0486,
    ASSET_OBJ_PUSHBLOCK_KCL = 0x0487
};

#include "game/actors/object/push_block.h"
#include "game/actor/spawn_params.h"
#include "audio/sound_player.h"
#include "game/player/player_actor.h"
#include "engine/file/shared_file_ref.h"
#include "game/game_decls.h"
#include "game/actors/trigger/secret_spot.h"
#include "game/actor/platform_decls.h"
#include "engine/collision/terrain_query_ground.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "audio/sound_ids.h"

#define OBJ_PUSHBLOCK_MEGA_KILL_ANGLE 0x1800
enum daObjPushblock_c_ActorId {
    ACTOR_SECRET_COIN = 329,
};

extern ModelFile gObjPushblockModelFile;
extern ClsnFile gObjPushblockCollisionFile;

daObjPushblock_c *daObjPushblock_c_classInit() {
    return new daObjPushblock_c();
}

extern "C" SpawnInfo<daObjPushblock_c> g_profile_PUSHBLOCK = {
    daObjPushblock_c_classInit,
    0x00c0,
    0x001f,
    0x00000002,
    0x00096000,
    0x0012c000,
    0x01000000,
    0,
};

int daObjPushblock_c::InitResources() {
    Vector3 v;
    BMD_File *bmd;
    KCL_File *kcl;

    bmd = dExtSimpleModel_c::LoadFile(gObjPushblockModelFile);
    mModel.SetFile(bmd, 1, -1);
    UpdateModelPosAndRotY();
    UpdateClsnPosAndRot();
    kcl = dBgW_Kc::LoadFile(gObjPushblockCollisionFile);
    mMeshCollider.SetFile(kcl, mClsnMat, FX32_CONST(1.0), mAngle.y, gPushblockClps);

    mVertAccel = -FX32_CONST(2);
    mTerminalVelocity = -FX32_CONST(60);
    mWithMeshClsn.Init(this, FX32_CONST(150), FX32_CONST(150), 0, 0);

    v.x = mPos.x;
    v.y = mPos.y;
    v.z = mPos.z;
    v.y = v.y + FX32_CONST(20);
    dBgCh_Gnd ground;
    ground.SetObjAndPos(v, 0);
    mGroundY = v.y;
    if (ground.DetectClsn())
        mGroundY = ground.clsnY;
    mHomePos.x = mPos.x;
    mHomePos.y = mPos.y;
    mHomePos.z = mPos.z;
    return 1;
}

int daObjPushblock_c::Behavior() {
    Vector3 v;
    Vector3 dst;
    Vector3 pos;
    dActor_c *q;

    if (UpdateKillByMegaChar(OBJ_PUSHBLOCK_MEGA_KILL_ANGLE, 0, 0, FX32_CONST(150)) != 0) {
        return 1;
    }

    if (mHorzSpeed != 0) {
        v.x = 0;
        dst.x = 0;
        dst.y = 0;
        dst.z = 0;
        v.y = FX32_CONST(150);
        v.z = FX32_CONST(150);
        Matrix4x3_FromRotationY(&gScratchMtx, mPrevAngle.y);
        MTX_MultVec43(&v, &gScratchMtx, &dst);
        VEC_Add(&dst, &mPos, &dst);
        dBgCh_Gnd ray;
        ray.SetObjAndPos(dst, 0);
        if (ray.DetectClsn()) {
            if (mGroundY != ray.clsnY) {
                mHorzSpeed = 0;
            }
        } else {
            mHorzSpeed = 0;
        }
        UpdatePos(0);
        dBgCh_Actr_UpdateContinuous_Veneer(&mWithMeshClsn);
        UpdateModelPosAndRotY();
        UpdateClsnPosAndRot();
    }

    mMeshCollider.SetClipRadius(FX32_CONST(300));
    mMeshCollider.SetClipOffsetY(FX32_CONST(150));
    IsClsnInRangeOnScreen(FX32_CONST(1000), FX32_CONST(150));

    if (mHorzSpeed != 0 && Vec3_Dist(&mPos, &mPrevPos) != 0) {
        mSlideSound = Sound::PlayLong(mSlideSound, NCS_SEQARC_SCENE, NCS_SE_SCL_CUBE_SLIDE, mCamSpacePos, 0);
    }

    if (Vec3_HorzDist(&mHomePos, &mPos) >= FX32_CONST(300)) {
        if (mLinkedActor != 0) {
            if (mLinkedActor->actorID == ACTOR_SECRET_COIN) {
                const int homeX = mHomePos.x;
                pos.x = homeX;
                const int homeY = mHomePos.y;
                pos.y = homeY;
                const int homeZ = mHomePos.z;
                pos.z = homeZ;
                pos.y = homeY + FX32_CONST(150);
                q = mLinkedActor;
                q->mPos.x = homeX;
                q->mPos.y = pos.y;
                q->mPos.z = pos.z;
                ((daSCoin_c *)mLinkedActor)->Collect();
            }
            mLinkedActor = 0;
        }
    }

    mHorzSpeed = 0;
    return 1;
}

int daObjPushblock_c::Render() {
    mModel.Render(0);
    return 1;
}

int daObjPushblock_c::CleanupResources() {
    if (mMeshCollider.IsEnabled()) {
        mMeshCollider.Disable();
    }
    gObjPushblockModelFile.Release();
    gObjPushblockCollisionFile.Release();
    return 1;
}

void daObjPushblock_c::OnPushed(dActor_c &other) {
    dActor_c *pusher = &other;
    if (pusher != 0) {
        mPrevAngle.y = pusher->mAngle.y;
        if (pusher->param1 == PLAYER_CHAR_WARIO)
            mHorzSpeed = FX32_CONST(8);
        else
            mHorzSpeed = FX32_CONST(4);
    }
}

void daObjPushblock_c::OnHitByMegaChar(daPly_c &player) {
    player.IncMegaKillCount();
    Kill();
}

void daObjPushblock_c::Kill() {
    Vector3 vec;
    Vector3 vec2;
    vec.x = mPos.x;
    vec.y = mPos.y;
    vec.z = mPos.z;
    vec.y += FX32_CONST(150);
    Particle::System::NewSimple(kPtclStoneBlockBreak, vec.x, vec.y, vec.z);
    vec2.x = vec.x;
    vec2.y = vec.y;
    vec2.z = vec.z;
    PoofDustAt(vec2);
    Sound::PlayBank3(NCS_SE_SCT_BLOCK_BURST, mCamSpacePos);
    MarkForDestruction();
}

ModelFile gObjPushblockModelFile(ASSET_OBJ_PUSHBLOCK_BMD);
ClsnFile gObjPushblockCollisionFile(ASSET_OBJ_PUSHBLOCK_KCL);
