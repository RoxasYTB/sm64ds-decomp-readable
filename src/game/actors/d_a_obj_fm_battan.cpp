//cpp
/* daObjFm_Battan_c -- the slamming slab (FM_BATTAN), ov023.
 *
 * It waits until the player is within 1000.0 (sound 0x43), then tips over
 * about X, accelerating until it lies flat (mAngle.x -0x4000). On impact it
 * shakes the ground, plays 0x44 and raises dust 400.0 behind its heading
 * (position - 400.0 * facing). After 60 frames it swings back upright
 * (0x45), rests 60 frames, and the cycle starts over. The shadow stretches with the tilt (UpdateShadow).
 *
 * daObjFm_Battan_c_classInit and g_profile_FM_BATTAN are reconstructed
 * source-style names. SM64DS proves the RTTI class, FM_BATTAN registry ID,
 * descriptor/factory relationship, and object shape; later EAD lineage
 * supplies the spelling prior. Historical project aliases: Squasher_Spawn
 * and Squasher_SpawnInfo. Private helper spellings are likewise inferred;
 * their class ownership, bodies, calls, and ordering are byte/relocation
 * proven.
 *
 * _ZTS16daObjFm_Battan_c. _ZTI16daObjFm_Battan_c.
 * _ZTV16daObjFm_Battan_c. InitResources is the key function;
 * with the inline destructor in the real header this emits retail D1
 * then D0.
 *
 * DO NOT "TIDY" THESE -- each one is load-bearing:
 *   Source is reverse ROM order: keep the ROM-high factory first and the
 *   ROM-low helper last. InitResources is the key function; with the inline
 *   destructor in the real header this emits retail D1 then D0 and the
 *   class RTTI/vtable without a forcing object.
 *
 * Known limits:
 *   gFmBattanModelFile / gFmBattanCollisionFile are resource handles this
 *   TU's sinit owns; sFmBattanClpsBlock (CLPS) is overlay .data.
 *   No daPly_c.h / dCamera_c.h.
 */

/* Runtime asset handles resolved through the overlay 0 file table. */
enum d_a_obj_fm_battan_AssetId { ASSET_FM_BATTAN_BMD = 0x0616, ASSET_FM_BATTAN_KCL = 0x0617 };

#include "daObjFm_Battan_c.h"
#include "SpawnInfo.h"
#include "SharedFilePtr.h"
#include "Sound.h"
#include "nitro/fx/fx.h"
#include "nitro/fx/fx_trig.h"
#include "math/MtxStack.h"
#include "math/CalcLib.h"
#include "sound_data.h"

/* Timer lengths and thresholds, named after the function and the timer member they belong to. */
#define OBJ_FM_BATTAN_BEHAVIOR_STATE_TIMER_FRAMES_LIMIT 60
#define BATTAN_STATE_WAIT_PLAYER 0 /* waits for the player to come within 1000 units */
#define BATTAN_STATE_TIP_DOWN 1 /* swings down until it hits (wall-hit sound) */
#define BATTAN_STATE_LIE 2 /* waits, then starts to rise (wall-up sound) */
#define BATTAN_STATE_RISE 3 /* swings back up to level */
#define BATTAN_STATE_WAIT_RESET 4 /* waits, then goes back to the first state */
#define OBJ_FM_BATTAN_DOWN_ACCEL 0x40 /* mAngVelX lost per frame while it tips down, angle units */
#define OBJ_FM_BATTAN_RISE_SPEED 0x80 /* mAngVelX while it rises, angle units per frame */
#define OBJ_FM_BATTAN_DUST_OFFSET FX32_CONST(400) /* how far back along its facing the wall-hit effect is placed */

/* Opacity (0..31) of the drop shadow. */
#define OBJ_FM_BATTAN_SHADOW_ALPHA 15

extern CLPS_Block sFmBattanClpsBlock;

/* The retail static initializer constructs these two 8-byte resource handles
 * in source order and lets the C++ runtime register their destructors. */
ModelFile gFmBattanModelFile(ASSET_FM_BATTAN_BMD);
ClsnFile gFmBattanCollisionFile(ASSET_FM_BATTAN_KCL);

/* Every instruction the cartridge has here falls out of the one `new`.
 * sizeof(daObjFm_Battan_c) is 0x37c, passed to the inherited
 * fBase_c::operator new; the implicit constructor calls dBgActor_c's C2,
 * stores this class's vptr, and constructs mShadowModel. The null check is
 * the one `new` itself emits. */
daObjFm_Battan_c *daObjFm_Battan_c_classInit() {
    return new daObjFm_Battan_c();
}

extern "C" SpawnInfo<daObjFm_Battan_c> g_profile_FM_BATTAN = {
    daObjFm_Battan_c_classInit, 0x0054, 0x0124, 0x02000000, 0, 0x00500000, 0x01000000, 0x01000000};

int daObjFm_Battan_c::InitResources() {
    mModel.SetFile(dExtSimpleModel_c::LoadFile(gFmBattanModelFile), 1, -1);
    mShadowModel.InitCuboid();
    UpdateModelTransform();
    UpdateClsnPosAndRot();

    KCL_File *file = dBgW_Kc::LoadFile(gFmBattanCollisionFile);
    mMeshCollider.SetFile(file, mClsnMat, FX32_CONST(1.0), mAngle.y, sFmBattanClpsBlock);
    mMeshCollider.SetBeforeClsnCallback(&dBgW::UpdatePosWithTransform);
    mMeshCollider.Enable(this);

    mAngVelX = 0;
    mStateTimer = 0;
    mState = 0;
    return 1;
}

int daObjFm_Battan_c::Behavior() {
    switch (mState) {
    case BATTAN_STATE_WAIT_PLAYER:
        if (DistToCPlayer() < FX32_CONST(1000)) {
            mState++;
            Sound::PlayBank3(NCS_SE_SCT_WALL_DOWN, mCamSpacePos);
        }
        break;

    case BATTAN_STATE_TIP_DOWN:
        mAngVelX -= OBJ_FM_BATTAN_DOWN_ACCEL;
        if (mAngVelX <= -FX32_CONST(1.0))
            mAngVelX = -DEG(22.5);
        mAngle.x += mAngVelX;
        if (mAngle.x <= -DEG(90)) {
            Vector3 offset;
            Vector3 pos;
            Vector3 dustPos;

            mAngle.x = -DEG(90);
            mAngVelX = 0;
            mStateTimer = 0;

            pos = mPos;
            Earthquake(pos, FX32_CONST(16384));
            Sound::PlayBank3(NCS_SE_SCT_WALL_HIT, mCamSpacePos);

            offset.x = FX_MUL(FX_SinIdx((u16)mAngle.y >> 4), -OBJ_FM_BATTAN_DUST_OFFSET);
            offset.z = FX_MUL(FX_CosIdx((u16)mAngle.y >> 4), -OBJ_FM_BATTAN_DUST_OFFSET);
            VEC_Add(&offset, &mPos, &offset);

            dustPos.x = offset.x;
            dustPos.y = offset.y;
            dustPos.z = offset.z;
            SpawnBossLandingDust(&dustPos, 1);
            mState++;
        }
        break;

    case BATTAN_STATE_LIE:
        if (mStateTimer >= OBJ_FM_BATTAN_BEHAVIOR_STATE_TIMER_FRAMES_LIMIT) {
            mAngVelX = OBJ_FM_BATTAN_RISE_SPEED;
            mState++;
            Sound::PlayBank3(NCS_SE_SCT_WALL_UP, mCamSpacePos);
        } else {
            mStateTimer++;
        }
        break;

    case BATTAN_STATE_RISE:
        mAngle.x += mAngVelX;
        if (mAngle.x >= 0) {
            mAngVelX = 0;
            mAngle.x = 0;
            mStateTimer = 0;
            mState++;
        }
        break;

    case BATTAN_STATE_WAIT_RESET:
        if (mStateTimer >= OBJ_FM_BATTAN_BEHAVIOR_STATE_TIMER_FRAMES_LIMIT)
            mState = 0;
        else
            mStateTimer++;
        break;
    }

    UpdateModelTransform();
    UpdateClsnPosAndRot();
    UpdateShadow();
    return 1;
}

int daObjFm_Battan_c::Render() {
    mModel.Render(0);
    return 1;
}

int daObjFm_Battan_c::CleanupResources() {
    mMeshCollider.Disable();
    gFmBattanModelFile.Release();
    gFmBattanCollisionFile.Release();
    return 1;
}

void daObjFm_Battan_c::UpdateModelTransform() {
    Matrix4x3_FromRotationXYZExt(&mModel.mat4x3, mAngle.x, mAngle.y, mAngle.z);
    mModel.mat4x3.t.x = mPos.x >> 3;
    mModel.mat4x3.t.y = mPos.y >> 3;
    mModel.mat4x3.t.z = mPos.z >> 3;
}

void daObjFm_Battan_c::UpdateShadow() {
    int tableIndex = (u16)mAngle.x >> 4;
    int sinX = FX_SinIdx(tableIndex);
    int depth = FX_MUL(sinX, FX32_CONST(1180));

    Matrix4x3_FromRotationY(&mShadowMat, mAngle.y);
    mShadowMat.t.x = mPos.x >> 3;
    mShadowMat.t.y = mPos.y >> 3;
    mShadowMat.t.z = mPos.z >> 3;
    DropShadowScaleXYZ(mShadowModel, mShadowMat, FX32_CONST(600), FX32_CONST(50), -depth, OBJ_FM_BATTAN_SHADOW_ALPHA);
}
