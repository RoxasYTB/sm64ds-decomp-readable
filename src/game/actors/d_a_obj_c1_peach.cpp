//cpp
/**
 * d_a_obj_c1_peach.cpp
 * Object - Peach's painting
 *
 * Castle painting (profile C1_PEACH). RTTI _ZTI14daObjC1Peach_c names
 * daObjC1Peach_c, a direct dActor_c subclass of size 0x128.
 *
 * Ordinary functions are written in reverse ROM order: mwccarm emits one
 * .text section per function, reversed from source order. InitResources is
 * the out-of-line key function. The inline destructor in daObjC1Peach_c.h
 * makes that key function emit retail's D1 then D0, with no D2.
 *
 * _ZN14daObjC1Peach_cD1Ev daObjC1Peach_c::~daObjC1Peach_c
 * _ZN14daObjC1Peach_cD0Ev daObjC1Peach_c::~daObjC1Peach_c
 * _ZN14daObjC1Peach_c20UpdateModelTransformEv daObjC1Peach_c::UpdateModelTransform
 * _ZN14daObjC1Peach_c16CleanupResourcesEv daObjC1Peach_c::CleanupResources
 * _ZN14daObjC1Peach_c6RenderEv daObjC1Peach_c::Render
 * _ZN14daObjC1Peach_c8BehaviorEv daObjC1Peach_c::Behavior
 * _ZN14daObjC1Peach_c13InitResourcesEv daObjC1Peach_c::InitResources
 *
 * gC1PeachModelFile is the model SharedFilePtr this Init LoadFile's,
 * defined at the end of this file (constructed as file ID 1454).
 * g_profile_C1_PEACH stays outside this .text run.
 */

/* Runtime asset handles resolved through the overlay 0 file table. */
enum daObjC1Peach_c_AssetId {
    ASSET_C1_PEACH_BMD = 0x05ae
};

#include "SpawnInfo.h"
#include "daObjC1Peach_c.h"
#include "SharedFilePtr.h"
#include "nitro/fx/fx.h"
#include "math/MtxStack.h"
#include "nitro/fx/fx_cp.h"

/* mOpacity of a fully opaque actor. */
#define OBJ_C1_PEACH_OPACITY_FULL 0xff

extern "C" {
/* Defined at the end of this file so its constructor does not enter .text. */
extern ModelFile gC1PeachModelFile;
}

/* Reconstructed source-style name. SM64DS proves daObjC1Peach_c through
 * RTTI, the 0x128 allocation, the vtable, and profile C1_PEACH; later EAD
 * lineage supplies classInit. Historical alias: PeachPainting_Spawn.
 *
 * fBase_c::operator new(unsigned long) keeps the allocation on
 * _ZN7fBase_cnwEm. The emitted constructor stores the vtable address point. */
daObjC1Peach_c *daObjC1Peach_c_classInit() {
    return new daObjC1Peach_c();
}

int daObjC1Peach_c::InitResources()
{
    mModel.SetFile(dExtSimpleModel_c::LoadFile(gC1PeachModelFile), 1, -1);
    mOpacity = OBJ_C1_PEACH_OPACITY_FULL;
    UpdateModelTransform();
    return 1;
}

int daObjC1Peach_c::Behavior()
{
    int distance = DistToCPlayer();
    if (distance >= FX32_CONST(3600)) {
        mOpacity = OBJ_C1_PEACH_OPACITY_FULL;
    } else if (distance <= FX32_CONST(3060)) {
        mOpacity = 0;
    } else {
        int fraction = FX_Div(distance - FX32_CONST(3060), FX32_CONST(540));
        int opacity = FX_MUL(fraction, OBJ_C1_PEACH_OPACITY_FULL);
        mOpacity = (u8)(opacity >> 3);
    }

    mModel.ApplyOpacity(mOpacity, 1);
    return 1;
}

int daObjC1Peach_c::Render()
{
    if (mOpacity == 0)
        return 1;

    mModel.Render(0);
    return 1;
}

int daObjC1Peach_c::CleanupResources()
{
    gC1PeachModelFile.Release();
    return 1;
}

void daObjC1Peach_c::UpdateModelTransform()
{
    Matrix4x3_FromRotationY(&mModel.mat4x3, mAngle.y);
    mModel.mat4x3.t.x = mPos.x >> 3;
    mModel.mat4x3.t.y = mPos.y >> 3;
    mModel.mat4x3.t.z = mPos.z >> 3;
}

/* The ROM's initializer constructs the model handle with file ID 1454 and
 * registers a destructor node for it. mwcc emits
 * __sinit_d_a_obj_c1_peach.cpp from this definition. */
ModelFile gC1PeachModelFile(ASSET_C1_PEACH_BMD);

extern "C" SpawnInfo<daObjC1Peach_c> g_profile_C1_PEACH = {
    daObjC1Peach_c_classInit, 38, 325, 0x00000000, 0x00000000, 0x00001000, 0x00000000, 0x00000000};

extern "C" {
u32 sC1PeachBssTail[2];
}

#pragma explicit_zero_data on
extern "C" u32 sC1PeachZeroData[7] = {0, 0, 0, 0, 0, 0, 0};
#pragma explicit_zero_data off
