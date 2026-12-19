enum d_a_obj_clock_huriko_AssetId { ASSET_C2_HURIKO_BMD = 0x05b3 };

#include "game/actors/object/clock_painting_pendulum.h"
#include "engine/file/shared_file_ref.h"
#include "game/actor/spawn_params.h"
#include "audio/sound_player.h"
#include "engine/math/matrix_stack.h"
#include "audio/sound_ids.h"

#define OBJ_CLOCK_HURIKO_ACCEL 8
#define OBJ_CLOCK_HURIKO_TICK_SPEED 0x10

extern signed char gNextSublevel;
extern ModelFile gC2HurikoModelFile;

daObjClockHuriko_c *daObjClockHuriko_c_classInit() {
    return new daObjClockHuriko_c();
}

s32 daObjClockHuriko_c::InitResources() {
    BMD_File *f = dExtSimpleModel_c::LoadFile(gC2HurikoModelFile);
    mModel.SetFile(f, 1, -1);
    UpdateModelTransform();
    mAngSpeed = DEG(1.40625);
    return 1;
}

s32 daObjClockHuriko_c::Behavior() {
    if (gNextSublevel <= 0) {
        if (mAngle.z > 0) {
            mAngSpeed -= OBJ_CLOCK_HURIKO_ACCEL;
        } else {
            mAngSpeed += OBJ_CLOCK_HURIKO_ACCEL;
        }
        mAngle.z += mAngSpeed;
        s16 speed = mAngSpeed;
        if (speed == OBJ_CLOCK_HURIKO_TICK_SPEED || speed == -OBJ_CLOCK_HURIKO_TICK_SPEED) {
            Sound::PlayBank3(NCS_SE_SCT_FURIKO_S, mCamSpacePos);
        }
    }
    UpdateModelTransform();

    return 1;
}

s32 daObjClockHuriko_c::Render() {
    mModel.Render(0);
    return 1;
}

void daObjClockHuriko_c::UpdateModelTransform() {
    Matrix4x3_FromRotationZXYExt(&mModel.mat4x3, mAngle.x, mAngle.y, mAngle.z);
    mModel.mat4x3.t.x = mPos.x >> 3;
    mModel.mat4x3.t.y = mPos.y >> 3;
    mModel.mat4x3.t.z = mPos.z >> 3;
}

s32 daObjClockHuriko_c::CleanupResources() {
    gC2HurikoModelFile.Release();
    return 1;
}

ModelFile gC2HurikoModelFile(ASSET_C2_HURIKO_BMD);

extern "C" SpawnInfo<daObjClockHuriko_c> g_profile_CLOCK_HURIKO = {daObjClockHuriko_c_classInit,
                                                                   294,
                                                                   164,
                                                                   0x00000006,
                                                                   0x00064000,
                                                                   0x000fa000,
                                                                   0x00c80000,
                                                                   0x00640000};
