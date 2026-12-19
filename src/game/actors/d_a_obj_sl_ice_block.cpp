//cpp
/**
 * Snowman's Land sliding ice block, shot and spawner variants.
 *
 * Actor ID 0x5d is the shot: it slides, sinks toward mMinPosY and
 * destroys itself. Any other ID is the spawner: it periodically
 * spawns shot blocks above itself. InitResources loads the shared
 * model and collision files for the shot, or arms the spawn timer
 * for the spawner.
 *
 * Notes:
 * - The data homes keep their linker names.
 * - dBgW::SetBeforeClsnCallback stores dBgW::UpdatePosWithVelocity as the collider's
 *   callback.
 */

/* Runtime asset handles resolved through the overlay 0 file table. */
enum daObjSlIceBlock_c_AssetId { ASSET_SL_ICE_BROCK_BMD = 0x06b1, ASSET_SL_ICE_BROCK_KCL = 0x06b2 };

#include "CLPS.h"
#include "daObjSlIceBlock_c.h"
#include "daPly_c.h"
#include "SharedFilePtr.h"
#include "dBgW.h"
#include "dBgActor_c.h"
#include "Sound.h"
#include "math/Approach.h"
#include "math/CalcLib.h"
#include "sound_data.h"

/* Timer lengths and thresholds, named after the function and the timer member they belong to. */
#define OBJ_SL_ICE_BLOCK_INIT_RESOURCES_DELAY_TIMER_FRAMES 100
#define OBJ_SL_ICE_BLOCK_SHOTS_PER_CYCLE 5 /* mNumToBigIce counts the shots down; when it runs out the spawner fires the big one and starts over */
#define OBJ_SL_ICE_BLOCK_SPAWN_SMALL 1 /* spawn param of the shot, small ice (spawned 80 units lower)... */
#define OBJ_SL_ICE_BLOCK_SPAWN_BIG 2 /* ...and the big one (at the spawner's height) */
#define OBJ_SL_ICE_BLOCK_FRAMES_PER_SHOT 20 /* delay before the next shot, per shot still due in the cycle (including this one) */

/* Actor IDs, named after the ROM debug name of their profile. */
enum daObjSlIceBlock_c_ActorId {
    ACTOR_SL_ICEBLOCK_SHOT = 93,
};

/* The sliding ice block's collision-property block handed to dBgW_KcMbg::SetFile. */

extern CLPS_Block sObjSlIceBlockClps;

extern ModelFile gSlIceBrockModelFile;
extern ClsnFile gSlIceBrockCollisionFile;

/* Emission order is ROM order: the destructor pair must stay first.
 * Do not reorder. */
#pragma defer_codegen off

/* One out-of-line definition; mwccarm emits D1 and D0 from it, in that
 * order: its own vptr, then dBgActor_c's inlined, then dBgActor_c's
 * dExtSimpleModel_c and dBgW_KcMbg, then dActor_c. */
daObjSlIceBlock_c::~daObjSlIceBlock_c() {}

/* Same idiom as daObjBk_Dossunbar_c/daObjBk_Lift_c/daObjIceBoard_c: the
 * trailing unqualified Kill() dispatches virtually to the inherited
 * base implementation (this class does not override slot 31). */
void daObjSlIceBlock_c::OnHitByMegaChar(daPly_c &player) {
    player.IncMegaKillCount();
    Kill();
}

int daObjSlIceBlock_c::CleanupResources() {
    unsigned char ok = (actorID == ACTOR_SL_ICEBLOCK_SHOT);
    if (ok) {
        mMeshCollider.Disable();
    }
    gSlIceBrockModelFile.Release();
    gSlIceBrockCollisionFile.Release();
    return 1;
}

int daObjSlIceBlock_c::Render() {
    int x = actorID == ACTOR_SL_ICEBLOCK_SHOT;
    if (x) {
        UpdateModelPosAndRotY();
        UpdateClsnPosAndRot();
        mModel.Render(0);
    }
    return 1;
}

static inline int IsActorID(dActor_c *actor, int id) {
    return actor->actorID == id;
}

int daObjSlIceBlock_c::Behavior() {
    if (IsActorID(this, ACTOR_SL_ICEBLOCK_SHOT)) {
        if (DecIfAbove0_Short(&mDelayTimer) == 0) {
            ApproachLinear(mHorzSpeed, 0, FX32_CONST(3));
            if (ApproachLinear(mPos.y, mMinPosY, FX32_CONST(10)) != 0) {
                MarkForDestruction();
            }
        }
        UpdatePos(0);
        mSoundID = Sound::PlayLong(mSoundID, NCS_SEQARC_SCENE, NCS_SE_SCL_TRIANGLE_SLIDE, mCamSpacePos, 0);
    } else {
        if (DecIfAbove0_Short(&mDelayTimer) == 0) {
            Vector3 pos;
            pos.x = mPos.x;
            pos.y = mPos.y;
            pos.z = mPos.z;
            int spawnType = OBJ_SL_ICE_BLOCK_SPAWN_SMALL;
            if (DecIfAbove0_Byte(&mNumToBigIce) == 0) {
                mNumToBigIce = OBJ_SL_ICE_BLOCK_SHOTS_PER_CYCLE;
                spawnType = OBJ_SL_ICE_BLOCK_SPAWN_BIG;
            } else {
                pos.y -= FX32_CONST(80);
            }
            unsigned char cnt = mNumToBigIce;
            mDelayTimer = (cnt + 1) * OBJ_SL_ICE_BLOCK_FRAMES_PER_SHOT;
            dActor_c::Spawn(ACTOR_SL_ICEBLOCK_SHOT, spawnType, pos, &mAngle, mAreaId, -1);
        }
    }
    return 1;
}

int daObjSlIceBlock_c::InitResources() {
    dExtSimpleModel_c::LoadFile(gSlIceBrockModelFile);
    dBgW_Kc::LoadFile(gSlIceBrockCollisionFile);

    if (IsActorID(this, ACTOR_SL_ICEBLOCK_SHOT)) {
        if (mModel.SetFile((BMD_File *)gSlIceBrockModelFile.filePtr, 1, -1) == 0)
            return 0;
        UpdateModelPosAndRotY();
        UpdateClsnPosAndRot();
        mMeshCollider.SetFile((KCL_File *)gSlIceBrockCollisionFile.filePtr, mClsnMat, FX32_CONST(1.0), mAngle.y,
                              sObjSlIceBlockClps);
        mMeshCollider.SetBeforeClsnCallback(&dBgW::UpdatePosWithVelocity);
        mMeshCollider.edgeContacts = false;
        mMeshCollider.Enable(this);
        mHorzSpeed = FX32_CONST(45);
        mDelayTimer = OBJ_SL_ICE_BLOCK_INIT_RESOURCES_DELAY_TIMER_FRAMES;
        mPrevAngle.y = -DEG(90);
        mMinPosY = mPos.y - FX32_CONST(200);
    } else {
        mDelayTimer = mNumToBigIce * OBJ_SL_ICE_BLOCK_FRAMES_PER_SHOT;
        mNumToBigIce = OBJ_SL_ICE_BLOCK_SHOTS_PER_CYCLE;
    }
    return 1;
}

/* Reconstructed source-style name: SM64DS proves daObjSlIceBlock_c through
 * RTTI, allocation size, vtable identity, and the SL_ICEBLOCK_SHOT registry
 * profile; later EAD lineage supplies classInit. Exact original spelling is
 * not preserved. Historical alias: SlidingIce_Spawn. */
daObjSlIceBlock_c *daObjSlIceBlock_c_classInit_SL_ICEBLOCK_SHOT() {
    return new daObjSlIceBlock_c();
}

/* Reconstructed source-style name: SM64DS proves daObjSlIceBlock_c through
 * RTTI, allocation size, vtable identity, and the SL_ICEBLOCK registry
 * profile; later EAD lineage supplies classInit. Exact original spelling is
 * not preserved. Historical alias: SlidingIceSpawner_Spawn. */
daObjSlIceBlock_c *daObjSlIceBlock_c_classInit_SL_ICEBLOCK() {
    return new daObjSlIceBlock_c();
}

/* The ice block's shared file handles: the model, then the collision map.
 * Their constructors and the destructor registrations make mwcc emit this
 * TU's __sinit. */
ModelFile gSlIceBrockModelFile(ASSET_SL_ICE_BROCK_BMD);
ClsnFile gSlIceBrockCollisionFile(ASSET_SL_ICE_BROCK_KCL);
