#pragma defer_codegen off

#include "game/actors/enemy/thwomp_base.h"
#include "game/game_common.h"
#include "game/game_decls.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_world.h"
#include "engine/collision/terrain_query_ground.h"
#include "nitro/fx/fx_types.h"
#include "audio/sound_player.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "engine/math/course_random.h"
#include "engine/math/calc.h"
#include "audio/sound_ids.h"
#include "game/actors/enemy/thwomp_states.h"

enum {
    kYoshiEggActorID = 9,
    kDosunActorID = 0xa1, 
};

#define DSNBASE_RISE_TIME 40
#define DSNBASE_REST_RANGE 10
#define DSNBASE_REST_MIN 20
#define DSNBASE_REST_TIME 10
#define DSNBASE_HOVER_RANGE 30
#define DSNBASE_HOVER_MIN 10
#define DSNBASE_SHADOW_GROW 0x60
#define DSNBASE_SHADOW_ALPHA 0xf
#define DSNBASE_KCL_SCALE 0x199

void daDsnBase_c_EmitDeletingDestructor(daDsnBase_c *p) {
    delete p;
}

void daDsnBase_c_EmitDestructor(daDsnBase_c *p) {
    p->~daDsnBase_c();
}

int daDsnBase_c::WakeNearYoshiEgg() {
    dActor_c *egg = ClosestWithActorID(kYoshiEggActorID);
    if (egg != 0) {
        Vector3 aimPos;
        aimPos.x = mPos.x;
        aimPos.y = mPos.y;
        aimPos.z = mPos.z;
        aimPos.y = aimPos.y + OnAimedAtWithEgg();
        if (Vec3_Dist(&mPos, &egg->mPos) < (mClipRadius << 3)) {
            if (!mMeshCollider.IsEnabled()) {
                mMeshCollider.Enable(this);
                return 1;
            }
        }
    }
    return 0;
}

void daDsnBase_c::StateRecover() {
    int timeLeft = DecIfAbove0_Byte(&mTimer);
    if (timeLeft == 0) {
        mState = DSN_STATE_RISE;
        mTimer = DSNBASE_RISE_TIME;
    }
}

void daDsnBase_c::StateRest() {
    if (DecIfAbove0_Byte(&mTimer) != 0)
        return;
    mState = DSN_STATE_RECOVER;
    unsigned int roll = RandomIntInternal(&gActorRng.value);
    unsigned int rollHigh = roll >> 16;
    mTimer = (rollHigh % DSNBASE_REST_RANGE + DSNBASE_REST_MIN);
}

static inline int IsActorID(dActor_c *actor, int id) {
    return actor->actorID == id;
}

void daDsnBase_c::StateSlam() {
    Vector3 dustPos;
    Vector3 quakePos;
    mSpeed.y = mSpeed.y - FX32_CONST(4);
    mPos.y = mPos.y + mSpeed.y;
    if (mPos.y > mGroundY)
        return;
    mPos.y = mGroundY;
    mSpeed.y = 0;
    mState = DSN_STATE_REST;
    mTimer = DSNBASE_REST_TIME;
    if (IsActorID(this, kDosunActorID)) {
        HugeLandingDust(true);
    } else {
        dustPos.x = mPos.x;
        dustPos.y = mPos.y;
        dustPos.z = mPos.z;
        dustPos.y = dustPos.y + FX32_CONST(60);
        Particle::System::NewSimple(kPtclGrindelLanding, dustPos.x, dustPos.y, dustPos.z);
    }
    quakePos.x = mPos.x;
    quakePos.y = mPos.y;
    quakePos.z = mPos.z;
    Earthquake(quakePos, FX32_CONST(2000));
    PlayBank3SoundAt(NCS_SE_SCT_DSN_FALL, &mCamSpacePos);
}

void daDsnBase_c::StateHover() {
    int timeLeft = DecIfAbove0_Byte(&mTimer);
    if (timeLeft == 0)
        mState = DSN_STATE_SLAM;
}

void daDsnBase_c::StateRise() {
    mPos.y += FX32_CONST(10);
    if (mPos.y < mRiseY)
        return;
    mPos.y = mRiseY;
    mState = DSN_STATE_HOVER;
    mTimer = (((unsigned int)RandomIntInternal(&gActorRng.value) >> 0x10) % DSNBASE_HOVER_RANGE + DSNBASE_HOVER_MIN);
}

void daDsnBase_c::UpdateDropShadow() {
    int shadowDrop = FX32_CONST(32);
    int heightAboveGround = mPos.y - mGroundY;
    if (heightAboveGround <= FX32_CONST(20)) {
        heightAboveGround = FX32_CONST(20);
        shadowDrop = 0;
    }
    int radius = FX_MUL(heightAboveGround, DSNBASE_SHADOW_GROW);
    DsnBaseFileTable *files = mFileTable;
    int scaleX = files->shadowExtentX - radius;
    if (scaleX < FX32_CONST(10.0))
        scaleX = FX32_CONST(10.0);
    int scaleZ = files->shadowExtentZ - radius;
    if (scaleZ < FX32_CONST(10.0))
        scaleZ = FX32_CONST(10.0);
    mClipRadius = heightAboveGround + FX32_CONST(140);
    {
        int clamped = mClipRadius;
        if (clamped < FX32_CONST(512))
            clamped = FX32_CONST(512);
        mClipRadius = clamped;
    }
    mClipRadius >>= 3;
    mShadowMtx = mModel.mat4x3;
    mShadowMtx.t.x = mPos.x >> 3;
    mShadowMtx.t.y = (mPos.y - shadowDrop) >> 3;
    mShadowMtx.t.z = mPos.z >> 3;
    DropShadowScaleXYZ(mShadowModel, mShadowMtx, scaleX, heightAboveGround + FX32_CONST(40), scaleZ, DSNBASE_SHADOW_ALPHA);
}

int daDsnBase_c::CleanupResources() {
    DsnBaseFileTable *files;
    if (mMeshCollider.IsEnabled())
        mMeshCollider.Disable();
    files = mFileTable;
    files->model->Release();
    files = mFileTable;
    files->collision->Release();
    files = mFileTable;
    if (files->texAnim != 0)
        files->texAnim->Release();
    return 1;
}

int daDsnBase_c::Render() {
    DsnBaseFileTable *files = mFileTable;
    if (files->texAnim != 0)
        mTextureSequence.Update(mModel.data);
    mModel.Render(0);
    return 1;
}

s32 daDsnBase_c::Init() {
    Vector3 probePos;
    BMD_File *bmd;
    KCL_File *kcl;
    DsnBaseFileTable *files;
    CLPS_Block *clps;
    SharedFilePtr *texAnim;

    files = mFileTable;
    bmd = dExtSimpleModel_c::LoadFile(*files->model);
    mModel.SetFile(bmd, 1, -1);
    UpdateModelPosAndRotY();
    UpdateClsnPosAndRot();

    files = mFileTable;
    kcl = dBgW_Kc::LoadFile(*files->collision);
    clps = files->clps;
    mMeshCollider.SetFile(kcl, mClsnMat, DSNBASE_KCL_SCALE, mAngle.y, *clps);
    mMeshCollider.SetBeforeClsnCallback(&dBgW::UpdatePosAndAngs);
    mMeshCollider.Enable(this);

    texAnim = mFileTable->texAnim;
    if (texAnim != 0) {
        dExtAnmTexPat_c::LoadFile(*texAnim);
        files = mFileTable;
        dExtAnmTexPat_c::Prepare(*(BMD_File *)files->model->filePtr,
                                 *(BTP_File *)files->texAnim->filePtr);
        files = mFileTable;
        texAnim = files->texAnim;
        mTextureSequence.SetFile(*(BTP_File *)texAnim->filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
    }

    if (!mShadowModel.InitCuboid())
        return 0;

    probePos.x = mPos.x;
    probePos.y = mPos.y;
    probePos.z = mPos.z;
    probePos.y = probePos.y + FX32_CONST(50);
    {
        dBgCh_Gnd ground;
        ground.SetObjAndPos(probePos, 0);
        mGroundY = probePos.y;
        if (ground.DetectClsn())
            mGroundY = ground.clsnY;

        mRiseY = mPos.y + FX32_CONST(400);
        mPos.y = mGroundY;
        mTimer = DSNBASE_RISE_TIME;
        mVertAccel = -FX32_CONST(4);
        mTerminalVelocity = -FX32_CONST(60);
        mHorzSpeed = FX32_CONST(12);
        mLandCount = 0;
    }
    return 1;
}
