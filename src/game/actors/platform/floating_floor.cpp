#pragma defer_codegen off

#include "game/actors/platform/floating_floor.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/file/shared_file_ref.h"
#include "engine/math/calc.h"

#define OBJ_UKIYUKA_BEHAVIOR_REST_TIMER_FRAMES 60

void daObjUkiyuka_c_EmitDeletingDestructor(daObjUkiyuka_c *p) {
    delete p;
}

void daObjUkiyuka_c_EmitDestructor(daObjUkiyuka_c *p) {
    p->~daObjUkiyuka_c();
}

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
