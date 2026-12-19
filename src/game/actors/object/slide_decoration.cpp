enum d_a_obj_hs_billboard_AssetId {
    ASSET_HS_B_STAR_BMD = 0x061c,
    ASSET_HS_MOON_BMD = 0x061d,
    ASSET_HS_STAR_BMD = 0x061e,
    ASSET_HS_Y_STAR_BMD = 0x0621
};

#include "game/actors/object/slide_decoration.h"
#include "engine/file/shared_file_ref.h"
#include "engine/model/model_file.h"
#include "engine/math/matrix_stack.h"

enum d_a_obj_hs_billboard_ActorId {
    ACTOR_HS_MOON = 302,
    ACTOR_HS_STAR = 303,
    ACTOR_HS_Y_STAR = 304,
    ACTOR_HS_B_STAR = 305,
};

#define HS_BILLBOARD_MOON 0
#define HS_BILLBOARD_STAR 1
#define HS_BILLBOARD_Y_STAR 2
#define HS_BILLBOARD_B_STAR 3

extern SharedFilePtr *const sHsBillboardModelFiles[4];

daObjHsBillboard_c *daObjHsBillboard_c_classInit_HS_MOON() {
    return new daObjHsBillboard_c();
}

daObjHsBillboard_c *daObjHsBillboard_c_classInit_HS_STAR() {
    return new daObjHsBillboard_c();
}

daObjHsBillboard_c *daObjHsBillboard_c_classInit_HS_Y_STAR() {
    return new daObjHsBillboard_c();
}

daObjHsBillboard_c *daObjHsBillboard_c_classInit_HS_B_STAR() {
    return new daObjHsBillboard_c();
}

int daObjHsBillboard_c::InitResources() {
    switch (actorID) {
    case ACTOR_HS_MOON:
        mVariant = HS_BILLBOARD_MOON;
        break;
    case ACTOR_HS_STAR:
        mVariant = HS_BILLBOARD_STAR;
        break;
    case ACTOR_HS_Y_STAR:
        mVariant = HS_BILLBOARD_Y_STAR;
        break;
    case ACTOR_HS_B_STAR:
        mVariant = HS_BILLBOARD_B_STAR;
        break;
    }

    BMD_File *file = dExtSimpleModel_c::LoadFile(*sHsBillboardModelFiles[mVariant]);
    mModel.SetFile(file, 1, -1);
    UpdateModelTransform();
    return 1;
}

int daObjHsBillboard_c::Render() {
    mModel.Render(0);
    return 1;
}

int daObjHsBillboard_c::CleanupResources() {
    sHsBillboardModelFiles[mVariant]->Release();
    return 1;
}

void daObjHsBillboard_c::UpdateModelTransform() {
    Matrix4x3_FromRotationY(&mModel.mat4x3, mAngle.y);
    mModel.mat4x3.t.x = mPos.x >> 3;
    mModel.mat4x3.t.y = mPos.y >> 3;
    mModel.mat4x3.t.z = mPos.z >> 3;
}

ModelFile gHsMoonModelFile(ASSET_HS_MOON_BMD);
ModelFile gHsStarModelFile(ASSET_HS_STAR_BMD);
ModelFile gHsYStarModelFile(ASSET_HS_Y_STAR_BMD);
ModelFile gHsBStarModelFile(ASSET_HS_B_STAR_BMD);

extern SharedFilePtr *const sHsBillboardModelFiles[4] = {
    &gHsMoonModelFile,
    &gHsStarModelFile,
    &gHsYStarModelFile,
    &gHsBStarModelFile,
};
