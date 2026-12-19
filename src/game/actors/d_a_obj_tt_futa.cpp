//cpp
/* Tiny-Huge Island's pounded lid (TT_FUTA). Ground-pounding it bursts
 * particles, plays the bank sound, sets the drain event bit and destroys
 * it. The lid stays shut until event bit 0xe opens it.
 */
/* sObjTtFutaClps is the CLPS block InitResources hands SetFile. */

/* Runtime asset handles resolved through the overlay 0 file table. */
enum daObjTtFuta_c_AssetId { ASSET_TT_OBJ_FUTA_BMD = 0x06c5, ASSET_TT_OBJ_FUTA_KCL = 0x06c6 };

#include "daObjTtFuta_c.h"
#include "SharedFilePtr.h"
#include "Sound.h"
#include "Event.h"
#include "Particle__System.h"
#include "ParticleIds.h"
#include "sound_data.h"

/* Scale handed to the mesh collider's SetFile: 0x199 / 4096, a little under 0.1. */
#define OBJ_TT_FUTA_DRAIN_EVENT_BIT 0xe /* Event bit set when the drain lid (d_a_obj_tt_futa) is pounded off; the water and lid read it */
#define OBJ_TT_FUTA_CLSN_SCALE 0x199

/* BSS file homes; Init loads them, Cleanup releases them. Defined at the
   end of this file so the constructors do not enter .text. */
extern ModelFile gTtObjFutaModelFile;
extern ClsnFile gTtObjFutaCollisionFile;

extern CLPS_Block sObjTtFutaClps;

/* Emission order is ROM order: the destructor pair must stay first.
 * Do not reorder. */
#pragma defer_codegen off

/* One out-of-line definition; mwccarm emits D1 and D0 from it, in that
 * order: its own vptr, then dBgActor_c's inlined, then dBgActor_c's
 * dExtSimpleModel_c and dBgW_KcMbg, then dActor_c. */
daObjTtFuta_c::~daObjTtFuta_c() {}

/* Bursts particles at the pounder, plays the bank sound, sets the drain
 * event bit and destroys the lid. */
void daObjTtFuta_c::OnGroundPounded(dActor_c &other) {
    Vector3 *v = &other.mPos;
    Particle::System::NewSimple(kPtclDrainLidPounded, v->x, v->y, v->z);
    Sound::PlayBank3(NCS_SE_SCT_WALLCRASH, mCamSpacePos);
    Event::SetBit(OBJ_TT_FUTA_DRAIN_EVENT_BIT);
    MarkForDestruction();
}

s32 daObjTtFuta_c::CleanupResources() {
    if (mMeshCollider.IsEnabled()) {
        mMeshCollider.Disable();
    }
    gTtObjFutaModelFile.Release();
    gTtObjFutaCollisionFile.Release();
    return 1;
}

s32 daObjTtFuta_c::Render() {
    mModel.Render(0);
    return 1;
}

s32 daObjTtFuta_c::Behavior() {
    IsClsnInRange(0, 0);
    return 1;
}

s32 daObjTtFuta_c::InitResources() {
    BMD_File *f = dExtSimpleModel_c::LoadFile(gTtObjFutaModelFile);
    mModel.SetFile(f, 1, -1);
    UpdateModelPosAndRotY();
    UpdateClsnPosAndRot();
    KCL_File *k = dBgW_Kc::LoadFile(gTtObjFutaCollisionFile);
    mMeshCollider.SetFile(k, mClsnMat, OBJ_TT_FUTA_CLSN_SCALE, mAngle.y, sObjTtFutaClps);
    return Event::GetBit(OBJ_TT_FUTA_DRAIN_EVENT_BIT) == 0;
}

/* TT_FUTA factory. */
daObjTtFuta_c *daObjTtFuta_c_classInit() {
    return new daObjTtFuta_c();
}

/* Source order is construction order: model file 1733, collision file 1734.
 * __sinit_d_a_obj_tt_futa.cpp emits both constructions and registers the
 * destructors; the registration nodes are compiler temporaries. */
ModelFile gTtObjFutaModelFile(ASSET_TT_OBJ_FUTA_BMD);
ClsnFile gTtObjFutaCollisionFile(ASSET_TT_OBJ_FUTA_KCL);
