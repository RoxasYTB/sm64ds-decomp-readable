//cpp
/**
 * Arrow sign (YAJIRUSI_L / YAJIRUSI_R).
 *
 * Mesh-collision signpost. actorID 0x12b (YAJIRUSI_L) selects file-table
 * column 0 and 0x12c (YAJIRUSI_R) selects column 1. Kill and OnHitByMegaChar
 * break it; OnAttacked1 does the same when the other actor is a Bob-omb
 * (actorID 0xce).
 *
 * daObjYajirusi_c_classInit_YAJIRUSI_R and _L stay those names. They are one
 * body (alloc 0x380, dBgActor_c C2, this vtable, dExtShadowModel_c C1 at +0x320)
 * and sit contiguous, so the TU is
 * with no hole: 12 functions. Retail does not store
 * the factory spellings. Historical aliases ArrowSignRight_Spawn /
 * ArrowSignLeft_Spawn.
 *
 * SOURCE ORDER IS REVERSE ROM ORDER. mwccarm 2004/b56 emits one .text
 * section per function in reverse source order. Do not reorder. The
 * destructor is inline-first in daObjYajirusi_c.h, which is what puts D1
 * ahead of D0, and the inline base destructor emits a homeless
 * _ZN10dBgActor_cD2Ev (licensed deadstrip). The "// address (size)" line
 * above each definition is its ROM location.
 *
 * NOTES:
 * - Particle::System::NewSimple and Matrix4x3_FromRotationY are still
 *   declared locally. This file does not include Particle__System.h or
 *   math/MtxStack.h.
 * - dBgW::SetClipOffsetY / dBgW::SetClipRadius store the collider words at +0x10
 *   and +0x0c (0xc0000 / 0xe0000, the profile ranges). Those names belong
 *   to dBgW.
 * - PlayBank3SoundAtPosition is Sound::Play of bank 3 at a pointer
 *   (src/engine/sound/Sound.cpp). OnHitByMegaChar passes &mCamSpacePos. It is
 * not Sound::PlayBank3.
 * - OnAttacked1 and OnHitByMegaChar take coined references. A
 *   reference and a pointer mangle differently and generate the same ARM
 *   for these bodies.
 * - Kill copies dustPos memberwise. Vector3's destructor turns a
 *   whole-object assignment into ldm/stm, four instructions where the ROM
 *   stores six.
 * - g_profile_YAJIRUSI_R/L live outside this TU.
 * - _ZN7Vector3D1Ev is vague linkage, licensed as a deadstrip
 * duplicate of Vector3::~Vector3. This TU does not rehome it.
 */

#include "daObjYajirusi_c.h"
#define OBJ_YAJIRUSI_PTCL_BREAK 0xe /* particle id of the burst when the sign breaks (not named in ParticleIds.h) */
#include "Particle__System.h"
#include "Sound.h"
#include "SharedFilePtr.h"
#include "dBgW.h"
#include "daPly_c.h"
#include "decl_ActorBase.h"
#include "decl_Platform.h"
#include "decl_ShadowModel.h"
#include "sound_data.h"

/* Scale handed to the mesh collider's SetFile: 0x199 / 4096, a little under 0.1. */
#define OBJ_YAJIRUSI_CLSN_SCALE 0x199

/* Opacity (0..31) of the drop shadow. */
#define OBJ_YAJIRUSI_SHADOW_ALPHA 15

/* Actor IDs, named after the ROM debug name of their profile. */
enum daObjYajirusi_c_ActorId {
    ACTOR_BOMBHEI = 206,
    ACTOR_YAJIRUSI_L = 0x12b, /* column 0 of sYajirusiAssets */
    ACTOR_YAJIRUSI_R = 0x12c, /* column 1 */
};

/* One row of the table, indexed by mVariant. */
struct ArrowSignAssets {
    SharedFilePtr *modelFile;
    SharedFilePtr *clsnFile;
    CLPS_Block *clps;
};

/* local extern: this file does not include the header that declares it. */
extern "C" void Matrix4x3_FromRotationY(void *mtx, int angle);
void PlayBank3SoundAtPosition(unsigned int id, const Vector3 *pos);

/* The model, KCL and CLPS for each of the two variants. */
extern "C" ArrowSignAssets sYajirusiAssets[];
extern CLPS_Block gYajirusiLClps;
extern CLPS_Block gYajirusiRClps;

/* Second registry factory for the same class (YAJIRUSI_L profile); body twin
 * of _R below. Contiguous, so the genuine TU spans
 * with no hole. Historical alias: ArrowSignLeft_Spawn. */
int *daObjYajirusi_c_classInit_YAJIRUSI_L(void) {
    return (int *)new daObjYajirusi_c;
}

int *daObjYajirusi_c_classInit_YAJIRUSI_R(void) {
    return (int *)new daObjYajirusi_c;
}

int daObjYajirusi_c::InitResources() {
    /* 0x12b YAJIRUSI_L -> column 0, 0x12c YAJIRUSI_R -> column 1.
       Any other id leaves mVariant untouched. */
    u16 id = actorID;
    if (id != ACTOR_YAJIRUSI_L) {
        if (id == ACTOR_YAJIRUSI_R)
            mVariant = 1;
    } else {
        mVariant = 0;
    }

    u32 modelIndex = mVariant;
    BMD_File *model = dExtSimpleModel_c::LoadFile(*sYajirusiAssets[modelIndex].modelFile);
    mModel.dExtModel_c::SetFile(model, 1, -1);
    mShadowModel.InitCuboid();
    UpdateModelPosAndRotY();
    UpdateClsnPosAndRot();
    UpdateShadowMatrix();

    u32 collisionIndex = mVariant;
    KCL_File *kcl = dBgW_Kc::LoadFile(*sYajirusiAssets[collisionIndex].clsnFile);
    mMeshCollider.SetFile(kcl, mClsnMat, OBJ_YAJIRUSI_CLSN_SCALE, mAngle.y,
                          *sYajirusiAssets[collisionIndex].clps);
    return 1;
}

int daObjYajirusi_c::Behavior() {
    if (UpdateKillByMegaChar(-DEG(45), 0, 0, FX32_CONST(150)))
        return 1;
    mMeshCollider.SetClipOffsetY(FX32_CONST(192));
    mMeshCollider.SetClipRadius(FX32_CONST(224));
    DropShadowScaleXYZ(mShadowModel, mShadowMat, FX32_CONST(270), FX32_CONST(100), FX32_CONST(70), OBJ_YAJIRUSI_SHADOW_ALPHA);
    IsClsnInRangeOnScreen(FX32_CONST(1536), 0);
    return 1;
}

int daObjYajirusi_c::Render() {
    mModel.Render(0);
    return 1;
}

int daObjYajirusi_c::CleanupResources() {
    if (mMeshCollider.IsEnabled())
        mMeshCollider.Disable();
    sYajirusiAssets[mVariant].modelFile->Release();
    sYajirusiAssets[mVariant].clsnFile->Release();
    return 1;
}

void daObjYajirusi_c::OnHitByMegaChar(daPly_c &player) {
    player.IncMegaKillCount();
    PlayBank3SoundAtPosition(NCS_SE_SCT_HIT_LARGE, &mCamSpacePos);
    KillByMegaChar(player);
}

/* Slot 22. A Bob-omb (actorID 0xce) breaks the sign. The slot's type is
 * int, and neither path returns a value. */
void daObjYajirusi_c::OnAttacked1(dActor_c &other) {
    unsigned r = (other.actorID == ACTOR_BOMBHEI) ? 1u : 0u;
    if (r == 0)
        return;
    Kill();
}

/* Kill is vtable slot 31: _ZTV15daObjYajirusi_c relocates +0x7c to
 * daObjYajirusi_c::Kill where _ZTV10dBgActor_c carries dBgActor_c::Kill, so this is the
 * class's own override. Slot 30 is the same main-module function in both
 * tables, which makes 31 the first slot where they differ.
 *
 * Same shape as dBgActor_c::Kill with three differences the ROM dictates:
 * particle 0xe instead of 0xa, spawned 0x28000 (forty 20.12 units) above the
 * sign instead of a hundred, and DisappearPoofDustAt (particles 0x127/0x128)
 * instead of PoofDustAt.
 *
 * The second Vector3 is copied memberwise on purpose: Vector3 declares a
 * destructor (types.h), so a whole-object assignment compiles to an ldm/stm
 * pair, four instructions where the ROM has six. */
void daObjYajirusi_c::Kill() {
    Vector3 pos;
    Vector3 dustPos;
    fx32 x = mPos.x;
    fx32 y = mPos.y + FX32_CONST(40);
    fx32 z = mPos.z;
    pos.x = x;
    pos.y = y;
    pos.z = z;
    Particle::System::NewSimple(OBJ_YAJIRUSI_PTCL_BREAK, pos.x, pos.y, pos.z);
    dustPos.x = pos.x;
    dustPos.y = pos.y;
    dustPos.z = pos.z;
    DisappearPoofDustAt(dustPos);
    Sound::PlayBank3(NCS_SE_SCT_BLOCK_BURST, mCamSpacePos);
    MarkForDestruction();
}

/* Shadow matrix at mShadowMat: rotation from mAngle.y, translation
 * mPos >> 3 (model matrices are in eighths of a unit). */
void daObjYajirusi_c::UpdateShadowMatrix() {
    Matrix4x3_FromRotationY(&mShadowMat, mAngle.y);
    mShadowMat.t.x = mPos.x >> 3;
    mShadowMat.t.y = mPos.y >> 3;
    mShadowMat.t.z = mPos.z >> 3;
}

// daObjYajirusi_c::~daObjYajirusi_c, daObjYajirusi_c::~daObjYajirusi_c
/* The destructor is defined inline-first in daObjYajirusi_c.h, which is what
 * makes mwccarm emit the retail D1-then-D0 pair in ROM order with the vtable
 * homed in this TU and no leaf D2 (class-form skill). Its body is the empty
 * braces plus the implicit member/base destruction the ROM's own D1/D0 show:
 * this class adds no member with a destructor of its own; D0 additionally
 * destroys through the base and returns the object to its heap via an inline
 * operator delete. */

/* Construction order follows the two models, then the two collision files. */
/* Runtime asset handles resolved through the overlay 0 file table. */
enum daObjYajirusi_c_AssetId {
    ASSET_YAJIRUSI_L_BMD = 0x0497,
    ASSET_YAJIRUSI_L_KCL = 0x0498,
    ASSET_YAJIRUSI_R_BMD = 0x0499,
    ASSET_YAJIRUSI_R_KCL = 0x049a
};

ModelFile gYajirusiLModelFile(ASSET_YAJIRUSI_L_BMD);
ModelFile gYajirusiRModelFile(ASSET_YAJIRUSI_R_BMD);
ClsnFile gYajirusiLCollisionFile(ASSET_YAJIRUSI_L_KCL);
ClsnFile gYajirusiRCollisionFile(ASSET_YAJIRUSI_R_KCL);
ArrowSignAssets sYajirusiAssets[2] = {
    {&gYajirusiLModelFile, &gYajirusiLCollisionFile, &gYajirusiLClps},
    {&gYajirusiRModelFile, &gYajirusiRCollisionFile, &gYajirusiRClps},
};
