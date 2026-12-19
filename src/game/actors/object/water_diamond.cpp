enum d_a_obj_wc_obj03_AssetId {
    ASSET_WC_OBJ03_BMD = 0x06d0
};

#include "game/actors/object/water_diamond.h"
#include "game/actors/object/wet_dry_water.h"
#include "engine/file/shared_file_ref.h"
#include "audio/sound_player.h"
#include "engine/math/matrix_stack.h"
#include "game/actor/spawn_params.h"
#include "audio/sound_ids.h"

enum d_a_obj_wc_obj03_ActorId {
    ACTOR_WC_MIZU = 101,
    ACTOR_PLAYER = 191,
};

extern ModelFile gWcObj03ModelFile;

static inline int IsPlayerActor(dActor_c *actor) {
    return actor->actorID == ACTOR_PLAYER;
}

daObjWc_Obj03_c *daObjWc_Obj03_c_classInit() {
    return new daObjWc_Obj03_c();
}

int daObjWc_Obj03_c::InitResources()
{
    mModel.SetFile(dExtSimpleModel_c::LoadFile(gWcObj03ModelFile), 1, -1);
    mCylinder.Init(this, FX32_CONST(50), FX32_CONST(100), DCC_CHAR_MOVEMENT | DCC_PLAYER_INTERACT, 0);
    mWaterID = 0;
    mWaterParam = param1 & 1;
    mActive = 0;
    mAngle.y = 0;
    return 1;
}

int daObjWc_Obj03_c::Behavior()
{
    SetWaterID();
    if (mWaterID == 0) return 1;
    CheckClsnWithPlayer();
    if (mActive != 0) {
        mAngle.y += DEG(5.625);
        daObjWc_Mizu_c *water = (daObjWc_Mizu_c *)dActor_c::FindWithID(mWaterID);
        if (water != 0) {
            if (mPos.y == water->mPos.y) {
                if (mAngle.y == 0)
                    mActive = 0;
            }
            if (mPos.y != water->mTargetPosY) {
                mActive = 0;
                mAngle.y = 0;
            }
        }
    }
    UpdateModelTransform();
    mCylinder.Clear();
    mCylinder.Update();
    return 1;
}

int daObjWc_Obj03_c::Render()
{
    mModel.Render(0);
    return 1;
}

int daObjWc_Obj03_c::CleanupResources()
{
    gWcObj03ModelFile.Release();
    return 1;
}

void daObjWc_Obj03_c::UpdateModelTransform()
{
    Matrix4x3_FromRotationY(&mModel.mat4x3, mAngle.y);
    mModel.mat4x3.t.x = mPos.x >> 3;
    mModel.mat4x3.t.y = mPos.y >> 3;
    mModel.mat4x3.t.z = mPos.z >> 3;
}

void daObjWc_Obj03_c::SetWaterID()
{
  dActor_c *water;
  if (mWaterID != 0) return;
  water = 0;
  for (;;) {
    water = dActor_c::FindWithActorID(ACTOR_WC_MIZU, water);
    if (water == 0)
        break;
    if (mWaterParam == ((daObjWc_Mizu_c *)water)->mUseSpawnPosY) {
        mWaterID = water->uniqueID;
        break;
    }
  }
  if (mWaterID != 0) return;
  MarkForDestruction();
}

void daObjWc_Obj03_c::CheckClsnWithPlayer()
{
    if (mActive != 0)
        return;
    u32 id = mCylinder.otherOwner;
    if (id == 0)
        return;
    dActor_c *actor = dActor_c::FindWithID(id);
    if (actor == 0)
        return;
    if (!IsPlayerActor(actor))
        return;
    daObjWc_Mizu_c *water = (daObjWc_Mizu_c *)dActor_c::FindWithID(mWaterID);
    int targetPosY = water->mTargetPosY;
    if (targetPosY != water->mPos.y)
        return;
    if (targetPosY == mPos.y)
        return;
    mActive = 1;
    water->mTargetPosY = mPos.y;
    Sound::PlayBank3(NCS_SE_SCT_WATERLEVEL_SWITCH, mCamSpacePos);
}

ModelFile gWcObj03ModelFile(ASSET_WC_OBJ03_BMD);

extern "C" SpawnInfo<daObjWc_Obj03_c> g_profile_WC_OBJ03 = {
    daObjWc_Obj03_c_classInit, 97, 273, 0x00000002, 0x00000000, 0x00040000, 0x01000000, 0x00000000};
