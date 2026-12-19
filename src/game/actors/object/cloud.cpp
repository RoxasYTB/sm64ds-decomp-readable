enum d_a_obj_kumo_AssetId { ASSET_OBJ_KUMO_BMD = 0x0475 };

#include "game/actors/object/cloud.h"
#include "engine/file/shared_file_ref.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"

#define OBJ_KUMO_MODEL_ARG_B 2
#define OBJ_KUMO_POLY_ID_BASE 2
#define OBJ_KUMO_POLY_ID_MASK 0xff
enum d_a_obj_kumo_ActorId {
    ACTOR_OBJ_KUMO = 314,
};

extern ModelFile gOV039ObjKumoModelFile;
extern int sKumoLoadCount;

daObjKumo_c *daObjKumo_c_classInit(void) {
    return new daObjKumo_c();
}

int daObjKumo_c::InitResources() {
    BMD_File *f = dExtSimpleModel_c::LoadFile(gOV039ObjKumoModelFile);
    mModel.SetFile(f, 1, OBJ_KUMO_MODEL_ARG_B);
    UpdateModelMatrix();
    sKumoLoadCount++;
    return 1;
}

int daObjKumo_c::Behavior() {
    int d = Vec3_Dist(&mCamSpacePos, &mPos);
    int rank = 1;
    int polyID = OBJ_KUMO_POLY_ID_BASE;
    dActor_c *actor = FindWithActorID(ACTOR_OBJ_KUMO, 0);
    while (actor) {
        if (actor != this) {
            int d2 = Vec3_Dist(&mCamSpacePos, &actor->mPos);
            if (d > d2)
                rank++;
        }
        actor = FindWithActorID(ACTOR_OBJ_KUMO, actor);
    }
    polyID += rank;
    mModel.SetPolygonID(polyID & OBJ_KUMO_POLY_ID_MASK);
    return 1;
}

int daObjKumo_c::Render() {
    mModel.Render(0);
    return 1;
}

int daObjKumo_c::CleanupResources() {
    gOV039ObjKumoModelFile.Release();
    return 1;
}

void daObjKumo_c::UpdateModelMatrix() {
    Matrix4x3_FromRotationY(&mModel.mat4x3, mAngle.y);
    mModel.mat4x3.t.x = mPos.x >> 3;
    mModel.mat4x3.t.y = mPos.y >> 3;
    mModel.mat4x3.t.z = mPos.z >> 3;
}

int sKumoLoadCount;
ModelFile gOV039ObjKumoModelFile(ASSET_OBJ_KUMO_BMD);

int sKumoBssTail[2];
