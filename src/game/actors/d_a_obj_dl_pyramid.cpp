//cpp
/* daObjDlPyramid_c and daObjDlPyramidDummy_c.,
 * 16 functions.
 *
 * The pyramid top in Shifting Sand Land and the four invisible tags on its
 * faces. Each tag that is touched looks the top up by unique ID and bumps
 * its count; at four the top plays the secret jingle, spins its way down
 * into the sand and leaves the level-specific event flag set.
 *
 * ROM names from _ZTS16daObjDlPyramid_c and _ZTS21daObjDlPyramidDummy_c.
 * Vtables _ZTV16daObjDlPyramid_c and
 * _ZTV21daObjDlPyramidDummy_c. The two classInit factories
 * that follow InitResources are zero-gap and folded
 * in here; the next run starts.
 *
 * #pragma defer_codegen off lays .text down in source order, so the file
 * reads in ROM order.
 *
 * S41: _ZTS16daObjDlPyramid_c / _ZTS21daObjDlPyramidDummy_c;
 * _ZTV16daObjDlPyramid_c, _ZTV21daObjDlPyramidDummy_c;
 * D1 daObjDlPyramid_c::~daObjDlPyramid_c / D0 daObjDlPyramid_c::~daObjDlPyramid_c (pyramid), D1 daObjDlPyramidDummy_c::~daObjDlPyramidDummy_c / D0 daObjDlPyramidDummy_c::~daObjDlPyramidDummy_c (dummy);
 * D0 emitted from D1 definition, defer_codegen off keeps ROM order.
 *
 * The two resource handles below (model gDlPyramidModelFile, collision
 * gDlPyramidCollisionFile) are defined by this TU; mwcc builds
 * __sinit_d_a_obj_dl_pyramid.cpp from them. sObjDlPyramidClps is the
 * stage collision-property block in d_s_map_ov024.c.
 */

/* Runtime asset handles resolved through the overlay 0 file table. */
enum daObjDlPyramid_c_AssetId { ASSET_DL_PYRAMID_BMD = 0x05dd, ASSET_DL_PYRAMID_KCL = 0x05de };

#include "CLPS.h"
#include "daObjDlPyramid_c.h"
#include "daObjDlPyramidDummy_c.h"
#include "common.h"
#include "Sound.h"
#include "SharedFilePtr.h"
#include "dBgW.h"
#include "dMap_c.h"
#include "Event.h"
#include "Particle__System.h"
#include "ParticleIds.h"
#include "math/MtxStack.h"
#include "nitro/fx/fx_trig.h"
#include "sound_data.h"

/* Timer lengths and thresholds, named after the function and the timer member they belong to. */
#define OBJ_DL_PYRAMID_DESCEND_STATE_TIMER_FRAMES_LIMIT 60

/* Scale handed to the mesh collider's SetFile: 0x199 / 4096, a little under 0.1. */
#define OBJ_DL_PYRAMID_CLSN_SCALE 0x199
#define OBJ_DL_PYRAMID_EVENT_SUNK 0xe /* Event bit set when the pyramid has sunk (the map is updated) and cleared when it loads */
#define OBJ_DL_PYRAMID_SWAY_AMP 0x28 /* units of sideways sway while it sinks */
#define OBJ_DL_PYRAMID_BOB_AMP 0xa /* units of the bob that drives the dust while it sinks */

/* mState. */
#define STATE_WAIT_TAGS 0
#define STATE_DESCEND 1
#define STATE_SETTLE 2

/* The four pyramid-top tags to stand on. */
#define PYRAMID_TAG_COUNT 4

/* Frames of descent before STATE_SETTLE. */
#define PYRAMID_DESCEND_FRAMES 150

/* Actor IDs, named after the ROM debug name of their profile. */
enum daObjDlPyramid_c_ActorId {
    ACTOR_DL_PYRAMID = 85,
};

struct BMD_File;
struct KCL_File;

extern CLPS_Block sObjDlPyramidClps;

/* The retail static initializer constructs these two 8-byte resource handles
 * in source order (model 1501, then collision 1502) and lets the C++ runtime
 * register their destructors. InitResources loads the model through the first
 * (dExtSimpleModel_c::LoadFile) and the collision through the second (dBgW_Kc::LoadFile);
 * CleanupResources releases both (S19/S31: typed from this TU's callees). */
extern ModelFile gDlPyramidModelFile;
extern ClsnFile gDlPyramidCollisionFile;

#pragma defer_codegen off

/* -------------------------------------------------------------------------- */
daObjDlPyramid_c::~daObjDlPyramid_c() {}

/* The deleting destructor (D0) has no source of its own: the compiler emits
   it from the definition above. */

/* -------------------------------------------------------------------------- */
daObjDlPyramidDummy_c::~daObjDlPyramidDummy_c() {}

/* The deleting destructor (D0) has no source of its own: the compiler emits
   it from the definition above. */

/* The top has finished sinking: four puffs of dust at the old summit, then
 * the top removes itself and raises the event the level script waits on. */
void daObjDlPyramid_c::FinishDescent() {
    Vector3 v;
    v.x = mPos.x;
    v.y = mPos.y;
    v.z = mPos.z;
    v.y += FX32_CONST(250);
    Particle::System::NewSimple(kPtclPyramidTopSunkA, v.x, v.y, v.z);
    Particle::System::NewSimple(kPtclPyramidTopSunkB, v.x, v.y, v.z);
    Particle::System::NewSimple(kPtclPyramidTopSunkC, v.x, v.y, v.z);
    Particle::System::NewSimple(kPtclPyramidTopSunkD, v.x, v.y, v.z);
    MarkForDestruction();
    Event::SetBit(OBJ_DL_PYRAMID_EVENT_SUNK);
    dMap_c::UpdateLevelSpecific();
}

/* One frame of the descent: wobble along X off the home position, bob up
 * for the first two seconds, then spin up and sink. Keeps the dust
 * particle alive and moves to state 2 at frame 150. */
void daObjDlPyramid_c::Descend() {
    mPos.x = FX_SinIdx((u16)(s16)(mStateTimer << 14) >> 4) * OBJ_DL_PYRAMID_SWAY_AMP + mHomePos.x;
    if (mStateTimer < OBJ_DL_PYRAMID_DESCEND_STATE_TIMER_FRAMES_LIMIT) {
        int bob = FX_SinIdx((u16)(s16)(mStateTimer << 13) >> 4) * OBJ_DL_PYRAMID_BOB_AMP;
        if (bob < 0)
            bob = -bob;
        mPos.y = mHomePos.y + bob;
    } else {
        mAngVelY += DEG(1.40625);
        if (mAngVelY > FX32_CONST(1.5)) {
            mAngVelY = DEG(33.75);
            mSpeed.y = FX32_CONST(5);
        }
        mAngle.y += mAngVelY;
        mPos.y += mSpeed.y;
    }
    mSpinParticleID = Particle::System::New(mSpinParticleID, kPtclPyramidTopSinking, mPos.x, mPos.y,
                                            mPos.z, 0, 0);
    if (mStateTimer == PYRAMID_DESCEND_FRAMES)
        mState = STATE_SETTLE;
}

/* The collider follows the top: yaw matrix, actor position in the
 * translation row, then hand both to the mesh collider. */
void daObjDlPyramid_c::UpdateClsnMatrix() {
    Matrix4x3_FromRotationY(&mClsnMat2, mAngle.y);
    mClsnMat2.t.x = mPos.x;
    mClsnMat2.t.y = mPos.y;
    mClsnMat2.t.z = mPos.z;
    mMeshCollider.Transform(mClsnMat2, mAngle.y);
}

/* The model follows the top: yaw matrix, position at 1/8 scale. */
void daObjDlPyramid_c::UpdateModelMatrix() {
    Matrix4x3_FromRotationY(&mTopModel.mat4x3, mAngle.y);
    mTopModel.mat4x3.t.x = mPos.x >> 3;
    mTopModel.mat4x3.t.y = mPos.y >> 3;
    mTopModel.mat4x3.t.z = mPos.z >> 3;
}

int daObjDlPyramid_c::CleanupResources() {
    mMeshCollider.Disable();
    gDlPyramidModelFile.Release();
    gDlPyramidCollisionFile.Release();
    return 1;
}

int daObjDlPyramid_c::Render() {
    mTopModel.Render(0);
    return 1;
}

/* 0: wait for all four tags. 1: jingle, then descend. 2: descend until the
 * jingle has finished, then settle. */
int daObjDlPyramid_c::Behavior() {
    u8 state = mState;
    switch (state) {
    case STATE_WAIT_TAGS:
        if (mNumTagsTriggered == PYRAMID_TAG_COUNT)
            mState++;
        break;
    case STATE_DESCEND:
        Sound::PlaySecretSound(this, &mSoundTimer);
        if (mStateTimer == 0)
            Sound::PlayBank3(NCS_SE_SCT_PYRAMID_SHAKE, mCamSpacePos);
        Descend();
        break;
    case STATE_SETTLE:
        if (Sound::PlaySecretSound(this, &mSoundTimer)) {
            Sound::PlayBank3(NCS_SE_SCT_PYRAMID_EXPLODE, mCamSpacePos);
            FinishDescent();
        } else {
            Descend();
        }
        break;
    }
    mStateTimer++;
    if (state != mState)
        mStateTimer = 0;
    UpdateModelMatrix();
    UpdateClsnMatrix();
    return 1;
}

/* A touched tag counts once on the top it was bound to, then goes away. */
s32 daObjDlPyramidDummy_c::Behavior() {
    if (mCylinder.otherOwner != 0) {
        if (mPyramidTopID == 0) {
            MarkForDestruction();
            return 1;
        }

        daObjDlPyramid_c *top = (daObjDlPyramid_c *)dActor_c::FindWithID(mPyramidTopID);
        if (top != 0)
            ++top->mNumTagsTriggered;

        MarkForDestruction();
        return 1;
    }

    mCylinder.Clear();
    mCylinder.Update();
    return 1;
}

int daObjDlPyramid_c::InitResources() {
    BMD_File *bmd = dExtSimpleModel_c::LoadFile(gDlPyramidModelFile);
    mTopModel.SetFile(bmd, 1, -1);
    UpdateModelMatrix();
    UpdateClsnMatrix();
    KCL_File *kcl = dBgW_Kc::LoadFile(gDlPyramidCollisionFile);
    mMeshCollider.SetFile(kcl, mClsnMat2, OBJ_DL_PYRAMID_CLSN_SCALE, mAngle.y, sObjDlPyramidClps);
    mMeshCollider.SetBeforeClsnCallback(&dBgW::UpdatePosAndAngs);
    mMeshCollider.Enable(this);
    mHomePos.x = mPos.x;
    mHomePos.y = mPos.y;
    mHomePos.z = mPos.z;
    mAngVelY = 0;
    mNumTagsTriggered = 0;
    mState = STATE_WAIT_TAGS;
    mSpinParticleID = 0;
    mSoundTimer = 0;
    Event::ClearBit(OBJ_DL_PYRAMID_EVENT_SUNK);
    return 1;
}

/* Binds to the one pyramid top in the level, or removes itself. */
s32 daObjDlPyramidDummy_c::InitResources() {
    dActor_c *top = dActor_c::FindWithActorID(ACTOR_DL_PYRAMID, 0);
    if (top == 0) {
        MarkForDestruction();
        return 1;
    }

    mPyramidTopID = top->uniqueID;
    mCylinder.Init(this, FX32_CONST(125), FX32_CONST(40), DCC_CHAR_MOVEMENT, DCC_PLAYER);
    return 1;
}

/* -------------------------------------------------------------------------- */
/* Factories. `return new` calls the inherited fBase_c::operator new -- the
   allocator the cartridge's own factories call. Spelled by hand they read as a four-step C
   transcription; this is the original shape. */
/* -------------------------------------------------------------------------- */
daObjDlPyramidDummy_c *daObjDlPyramidDummy_c_classInit() {
    return new daObjDlPyramidDummy_c;
}

/* -------------------------------------------------------------------------- */
daObjDlPyramid_c *daObjDlPyramid_c_classInit() {
    return new daObjDlPyramid_c;
}

/* Retail construction order: model 1501, then collision 1502. mwcc emits
 * __sinit_d_a_obj_dl_pyramid.cpp from these two definitions. */
ModelFile gDlPyramidModelFile(ASSET_DL_PYRAMID_BMD);
ClsnFile gDlPyramidCollisionFile(ASSET_DL_PYRAMID_KCL);
