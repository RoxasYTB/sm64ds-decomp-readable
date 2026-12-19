enum d_a_obj_wc_obj05_AssetId { ASSET_WC_OBJ05_BMD = 0x06d3, ASSET_WC_OBJ05_KCL = 0x06d4 };

#include "game/game_common.h"
#include "game/actors/platform/wet_dry_cage_lift.h"
#include "game/game_decls.h"
#include "engine/file/shared_file_ref.h"
#include "audio/sound_player.h"
#include "game/actor/spawn_params.h"
#include "audio/sound_ids.h"

#define STATE_WAIT_PLAYER 0
#define STATE_DESCEND 1
#define STATE_DWELL_THEN_RISE 2
#define STATE_PARKED 3

#define CAGE_LIFT_PARAM_PARKED 1

#define CAGE_LIFT_DWELL_FRAMES 110

enum d_a_obj_wc_obj05_ActorId {
    ACTOR_PLAYER = 191,
};

extern ModelFile gWcObj05ModelFile;
extern ClsnFile gWcObj05CollisionFile;
extern CLPS_Block sObjWcObj05Clps;

daObjWc_Obj05_c *daObjWc_Obj05_c_classInit() {
    return new daObjWc_Obj05_c();
}

#pragma long_calls on
void daObjWc_Obj05_c::StoodOnCallback(void *collider, daObjWc_Obj05_c *self, dActor_c *other) {
    self->OnStoodOn(other);
}
#pragma long_calls off

void daObjWc_Obj05_c::OnStoodOn(dActor_c *other) {
    unsigned char ok = other->actorID == ACTOR_PLAYER;
    if (ok)
        mPlayerOnTop = 1;
}

s32 daObjWc_Obj05_c::InitResources() {
    BMD_File *f = dExtSimpleModel_c::LoadFile(gWcObj05ModelFile);
    mModel.SetFile(f, 1, -1);
    UpdateModelPosAndRotY();
    UpdateClsnPosAndRot();
    KCL_File *mc = dBgW_Kc::LoadFile(gWcObj05CollisionFile);
    mMeshCollider.SetFile(mc, mClsnMat, FX32_CONST(1.0), mAngle.y, sObjWcObj05Clps);
    mMeshCollider.SetBeforeClsnCallback(&dBgW::UpdatePosWithTransform);
    mMeshCollider.SetStoodOnCallback((::StoodOnCallback)&StoodOnCallback);
    mPrevPlayerOnTop = 0;
    mPlayerOnTop = mPrevPlayerOnTop;
    mDwellTimer = 0;
    if (param1 & CAGE_LIFT_PARAM_PARKED)
        mState = STATE_PARKED;
    else
        mState = STATE_WAIT_PLAYER;
    mRestPosY = mPos.y;
    return 1;
}

s32 daObjWc_Obj05_c::Behavior() {
    mMeshCollider.SetClipRadius(FX32_CONST(592));

    switch (mState) {
    case STATE_WAIT_PLAYER:
        if (mPlayerOnTop != 0) {
            if (mPrevPlayerOnTop == 0) {
                mState++;
            }
        }
        mPrevPlayerOnTop = mPlayerOnTop;
        break;
    case STATE_DESCEND: {
        mPos.y -= FX32_CONST(20);
        mSoundHandle = Sound::PlayLong(mSoundHandle, NCS_SEQARC_SCENE, NCS_SE_SCL_WOODLIFT, mCamSpacePos, 0);
        {
            int v = mRestPosY - FX32_CONST(2600);
            if (mPos.y <= v) {
                mPos.y = v;
                mState++;
                mDwellTimer = 0;
            }
        }
        break;
    }
    case STATE_DWELL_THEN_RISE: {
        if (mDwellTimer >= CAGE_LIFT_DWELL_FRAMES) {
            int snd = Sound::PlayLong(mSoundHandle, NCS_SEQARC_SCENE, NCS_SE_SCL_WOODLIFT, mCamSpacePos, 0);
            mSoundHandle = snd;
            mPos.y += FX32_CONST(10);
            if (mPos.y >= mRestPosY) {
                mPos.y = mRestPosY;
                mState = STATE_WAIT_PLAYER;
                mDwellTimer = 0;
            }
        } else {
            mDwellTimer++;
        }
        break;
    }
    case STATE_PARKED:
        break;
    }

    UpdateModelPosAndRotY();
    if (IsClsnInRange(0, 0)) {
        UpdateClsnPosAndRot();
    }
    mMeshCollider.Transform(mClsnMat, mAngle.y);
    mPlayerOnTop = 0;
    return 1;
}

s32 daObjWc_Obj05_c::Render() {
    mModel.Render(0);
    return 1;
}

s32 daObjWc_Obj05_c::CleanupResources() {
    if (mMeshCollider.IsEnabled()) {
        mMeshCollider.Disable();
    }
    gWcObj05ModelFile.Release();
    gWcObj05CollisionFile.Release();
    return 1;
}

ModelFile gWcObj05ModelFile(ASSET_WC_OBJ05_BMD);
ClsnFile gWcObj05CollisionFile(ASSET_WC_OBJ05_KCL);

extern "C" SpawnInfo<daObjWc_Obj05_c> g_profile_WC_OBJ05 = {
    daObjWc_Obj05_c_classInit, 99, 275, 0x00000002, 0x00000000, 0x00250000, 0x02000000, 0x02000000};
