#pragma defer_codegen off

#include "game/actors/platform/rickshaw_axle.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_world.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/calc.h"

#define OBJ_KURUMAJIKU_NUM_MOUNTED_ACTOR_IDS 4

#define OBJ_KURUMAJIKU_CLSN_SCALE 0x199

#define MFLAG_OFF_SCREEN 0x8

typedef char AxleResources_size_must_be_0x0c[sizeof(daObjKurumajiku_c::Resources) == 0x0c ? 1 : -1];

Vector3 sKurumajikuCartMountOffsets[4] = {
    Vector3(0, 0x190000, 0x12c000),
    Vector3(0, -0x190000, 0x12c000),
    Vector3(0x190000, 0, 0x12c000),
    Vector3(-0x190000, 0, 0x12c000),
};

void daObjKurumajiku_c_EmitDeletingDestructor(daObjKurumajiku_c *p) {
    delete p;
}

void daObjKurumajiku_c_EmitDestructor(daObjKurumajiku_c *p) {
    p->~daObjKurumajiku_c();
}

int daObjKurumajiku_c::UpdateModelTransform() {
    Matrix4x3_FromRotationZXYExt(&mModel.mat4x3, 0, mAngle.y, mAngle.z);
    mModel.mat4x3.t.x = mPos.x >> 3;
    mModel.mat4x3.t.y = mPos.y >> 3;
    int z = mPos.z >> 3;
    mModel.mat4x3.t.z = z;
    return z;
}

int daObjKurumajiku_c::CleanupResourcesFrom(Resources *resources) {
    if (mMeshCollider.IsEnabled())
        mMeshCollider.Disable();
    resources->model->Release();
    resources->collision->Release();
    return 1;
}

s32 daObjKurumajiku_c::Render() {
    mModel.Render(0);
    return 1;
}

s32 daObjKurumajiku_c::Behavior() {
    int i;
    Vector3 mid;
    Vector3 res;
    mAngle.z += DEG(1.40625);
    int suppressed = (mFlags & MFLAG_OFF_SCREEN) != 0;
    if (suppressed)
        return 1;
    for (i = 0; i < OBJ_KURUMAJIKU_NUM_MOUNTED_ACTOR_IDS; i++) {
        if (mMountedActorIds[i]) {
            dActor_c *rider = dActor_c::FindWithID(mMountedActorIds[i]);
            if (rider) {
                mid.x = 0;
                mid.y = 0;
                mid.z = 0;
                Matrix4x3_FromRotationXYZExt(&gScratchMtx, mAngle.x, mAngle.y, mAngle.z);
                MTX_MultVec43(&sKurumajikuCartMountOffsets[i], &gScratchMtx, &mid);
                Vec3_Add(&res, &mPos, &mid);
                rider->mPos.x = res.x;
                rider->mPos.y = res.y;
                rider->mPos.z = res.z;
            }
        }
    }
    UpdateModelTransform();
    if (IsClsnInRange(0, 0))
        UpdateClsnPosAndRot();
    return 1;
}

int daObjKurumajiku_c::InitResourcesFrom(Resources *resources, unsigned int riderActorID) {
    int i;
    void *file;

    file = dExtSimpleModel_c::LoadFile(*resources->model);
    mModel.SetFile(static_cast<BMD_File *>(file), 1, -1);
    UpdateModelTransform();
    UpdateClsnPosAndRot();
    file = dBgW_Kc::LoadFile(*resources->collision);
    mMeshCollider.SetFile((KCL_File *)file, mClsnMat, OBJ_KURUMAJIKU_CLSN_SCALE, mAngle.y, *resources->clps);
    for (i = 0; i < OBJ_KURUMAJIKU_NUM_MOUNTED_ACTOR_IDS; i++) {
        mMountedActorIds[i] = 0;
        dActor_c *rider = dActor_c::Spawn(riderActorID, 0, mPos, 0, mAreaId, -1);
        if (rider != 0)
            mMountedActorIds[i] = rider->uniqueID;
    }
    return 1;
}
