//cpp
/* The floating floors' shared base -- ov002/daObjUkiyuka_c.
 * Abstract: slots 0 (InitResources) and 3 (CleanupResources) are pure.
 * daObjFl_Ukiyuka_c (ov022) and daObjKm2_Ukishima_c (ov045) implement them
 * by handing their own Resources record to InitResourcesFrom /
 * CleanupResourcesFrom. Setup seeds mRestY from mPos.y and mBobAmplitude
 * from its argument; Behavior bobs mPos.y on a sine of mBobPhase.
 *
 * Notes:
 * - mBobPhase is a u16 (the step loads it with ldrh); Behavior reads it
 *   back into an s16 phase and indexes the table with (u16)phase >> 4,
 *   which is the ldrsh + zero-extend the ROM shows.
 * - FX_SinIdx reads the sine table, which keeps its arm9 linker name,
 *   FX_SinCosTable_.
 * - Abstract class: no factory, no g_profile row.
 */

#pragma defer_codegen off

#include "daObjUkiyuka_c.h"
#include "nitro/fx/fx.h"
#include "nitro/fx/fx_trig.h"
#include "SharedFilePtr.h"
#include "math/CalcLib.h"

/* Timer lengths and thresholds, named after the function and the timer member they belong to. */
#define OBJ_UKIYUKA_BEHAVIOR_REST_TIMER_FRAMES 60

/* No source here: both destructor variants come from the ONE
 * inline body in include/daObjUkiyuka_c.h, which the class's descendants need
 * visible to inline its vptr store.
 *
 * The two calls below are never executed. Under `#pragma defer_codegen off`
 * the compiler emits ordinary functions at parse time in source order, so the
 * delete-expression pulls the deleting variant out of line first and the
 * explicit destructor call pulls the complete-object variant out second --
 * the cartridge's D0-then-D1 order, which no deferred form reaches without a
 * D2 the image does not contain. A delete-expression for D0 because
 * dBgActor_c declares Kill, a key function reachable from this class. */

/* Not called. Forces the out-of-line copy of the deleting destructor. */
void daObjUkiyuka_c_EmitDeletingDestructor(daObjUkiyuka_c *p) {
    delete p;
}

/* Not called. Forces the out-of-line copy of the inline destructor. */
void daObjUkiyuka_c_EmitDestructor(daObjUkiyuka_c *p) {
    p->~daObjUkiyuka_c();
}

/* Teardown half both leaves call. */
int daObjUkiyuka_c::CleanupResourcesFrom(Resources *resources) {
    if (mMeshCollider.IsEnabled())
        mMeshCollider.Disable();
    resources->model->Release();
    resources->collision->Release();
    return 1;
}

s32 daObjUkiyuka_c::Render() {
    mModel.Render(0);
    return 1;
}

/* mRestTimer is passed to DecIfAbove0_Short by address. */
s32 daObjUkiyuka_c::Behavior() {
    if (DecIfAbove0_Short(&mRestTimer) != 0) {
        IsClsnInRange(0, 0);
        return 1;
    }
    mBobPhase += DEG(1.40625);
    {
        s16 phase = mBobPhase;
        mPos.y -= FX_MUL(mBobAmplitude, FX_SinIdx((u16)phase >> 4));
    }
    {
        int d = mPos.y - mRestY;
        if (d < 0)
            d = -d;
        if (d == 0)
            mRestTimer = OBJ_UKIYUKA_BEHAVIOR_REST_TIMER_FRAMES;
    }
    UpdateModelPosAndRotY();
    if (IsClsnInRange(0, 0) != 0)
        UpdateClsnPosAndRot();
    return 1;
}

/* Shared resource setup both leaves call. Slot 0 is dExtSimpleModel_c::LoadFile, slot 1
 * is dBgW_Kc::LoadFile, slot 2 is CLPS into SetFile; then mRestY = mPos.y
 * and mBobAmplitude = bobAmplitude. */
int daObjUkiyuka_c::InitResourcesFrom(Resources *resources, int bobAmplitude) {
    mModel.SetFile(dExtSimpleModel_c::LoadFile(*resources->model), 1, -1);
    UpdateModelPosAndRotY();
    UpdateClsnPosAndRot();
    mMeshCollider.SetFile(dBgW_Kc::LoadFile(*resources->collision), mClsnMat, FX32_CONST(1.0), mAngle.y,
                          *resources->clps);
    mRestY = mPos.y;
    mBobAmplitude = bobAmplitude;
    return 1;
}
