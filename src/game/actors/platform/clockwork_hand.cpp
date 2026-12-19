enum daObjCtMecha10_c_AssetId {
    ASSET_CT_MECHA_OBJ10_BMD = 0x05ce,
    ASSET_CT_MECHA_OBJ10_KCL = 0x05cf,
    ASSET_CT_MECHA_OBJ12L_BMD = 0x05d2,
    ASSET_CT_MECHA_OBJ12S_BMD = 0x05d3
};

#include "game/actors/platform/clockwork_hand.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_world.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/course_random.h"
#include "engine/math/calc.h"

#define OBJ_CT_MECHA10_TURN_STEP 0xc8
#define OBJ_CT_MECHA10_REVERSE_ODDS 3
#define OBJ_CT_MECHA10_FORWARD_STEPS_MASK 3
#define OBJ_CT_MECHA10_HOLD_FORWARD_STEP_FRAMES 60
#define OBJ_CT_MECHA10_HOLD_FORWARD_MIN_FRAMES 90
#define OBJ_CT_MECHA10_HOLD_REVERSE_STEP_FRAMES 30
#define OBJ_CT_MECHA10_PAUSE_STEPS 3
#define OBJ_CT_MECHA10_PAUSE_STEP_FRAMES 20
#define OBJ_CT_MECHA10_PAUSE_MIN_FRAMES 10

enum {
    ACTOR_CT_MECHA10 = 0x77,
    ACTOR_CT_MECHA12L = 0x79,
    CLOCK_SETTING_RANDOM = 2,
    CLOCK_SETTING_STOPPED = 3
};

extern ModelFile gCtMechaObj12sModelFile;
extern ClsnFile gCtMechaObj10CollisionFile;
extern ModelFile gCtMechaObj12lModelFile;
extern ModelFile gCtMechaObj10ModelFile;
extern CLPS_Block sObjCtMecha10Clps;

extern const s16 sTTC2DRotatorSpeeds[2] = {0xfbbc, 0xf334};

extern const s16 sCtMecha10StepTimers[2][4] = {
    {20, 5, 5, 0},
    {20, 5, 5, 0},
};
extern u8 gLevelEntryBand;

daObjCtMecha10_c *daObjCtMecha10_c_classInit_CT_MECHA10() {
    return new daObjCtMecha10_c();
}

daObjCtMecha10_c *daObjCtMecha10_c_classInit_CT_MECHA12L() {
    return new daObjCtMecha10_c();
}

daObjCtMecha10_c *daObjCtMecha10_c_classInit_CT_MECHA12S() {
    return new daObjCtMecha10_c();
}

static inline int IsActorID(dActor_c *actor, int id) {
    return actor->actorID == id;
}

int daObjCtMecha10_c::InitResources() {
    if (IsActorID(this, ACTOR_CT_MECHA10)) {
        mModel.SetFile(dExtSimpleModel_c::LoadFile(gCtMechaObj10ModelFile), 1, -1);
        UpdateModelPosAndRotY();
        UpdateClsnPosAndRot();
        mMeshCollider.SetFile(dBgW_Kc::LoadFile(gCtMechaObj10CollisionFile), mClsnMat, FX32_ONE,
                              mAngle.y, sObjCtMecha10Clps);
        mMeshCollider.SetEdgeToleranceShift(0);
        mMeshCollider.SetBeforeClsnCallback(&dBgW::UpdatePosAndAngs);
        mRotationState = 0;
    } else {
        if (IsActorID(this, ACTOR_CT_MECHA12L))
            mModel.SetFile(dExtSimpleModel_c::LoadFile(gCtMechaObj12lModelFile), 1, -1);
        else
            mModel.SetFile(dExtSimpleModel_c::LoadFile(gCtMechaObj12sModelFile), 1, -1);
        UpdateModelPosAndRotY();
        mRotationState = 1;
    }

    mStepTimer = sCtMecha10StepTimers[mRotationState][gLevelEntryBand];
    mAngleYStep = sTTC2DRotatorSpeeds[mRotationState];
    mUnusedAngleYStep = sTTC2DRotatorSpeeds[mRotationState];
    return 1;
}

int daObjCtMecha10_c::Behavior() {
    if (gLevelEntryBand == CLOCK_SETTING_STOPPED) {
        UpdateModelPosAndRotY();
        if (mRotationState == 0 && IsClsnInRange(0, 0))
            UpdateClsnPosAndRot();
        return 1;
    }

    if (ApproachLinear(mAngle.y, mTargetAngleY, OBJ_CT_MECHA10_TURN_STEP) && DecIfAbove0_Short(&mStepTimer) == 0) {
        mTargetAngleY += mAngleYStep;

        u8 setting = gLevelEntryBand;
        mStepTimer = sCtMecha10StepTimers[mRotationState][setting];
        if (setting == CLOCK_SETTING_RANDOM) {
            u32 rnd = RandomIntInternal(&gActorRng.value);
            if (DecIfAbove0_Short(&mDirTimer) == 0) {
                if (rnd % OBJ_CT_MECHA10_REVERSE_ODDS != 0) {
                    mAngleYStep = sTTC2DRotatorSpeeds[mRotationState];
                    mDirTimer = (rnd & OBJ_CT_MECHA10_FORWARD_STEPS_MASK) * OBJ_CT_MECHA10_HOLD_FORWARD_STEP_FRAMES + OBJ_CT_MECHA10_HOLD_FORWARD_MIN_FRAMES;
                } else {
                    mAngleYStep = -sTTC2DRotatorSpeeds[mRotationState];
                    mDirTimer = ((rnd % OBJ_CT_MECHA10_REVERSE_ODDS) + 1) * OBJ_CT_MECHA10_HOLD_REVERSE_STEP_FRAMES;
                }
            }
            mStepTimer = (rnd % OBJ_CT_MECHA10_PAUSE_STEPS) * OBJ_CT_MECHA10_PAUSE_STEP_FRAMES + OBJ_CT_MECHA10_PAUSE_MIN_FRAMES;
        }
    }

    UpdateModelPosAndRotY();
    if (mRotationState == 0 && IsClsnInRange(0, 0))
        UpdateClsnPosAndRot();
    return 1;
}

int daObjCtMecha10_c::Render() {
    mModel.Render(0);
    return 1;
}

int daObjCtMecha10_c::CleanupResources() {
    if (mRotationState == 0) {
        if (mMeshCollider.IsEnabled())
            mMeshCollider.Disable();
        gCtMechaObj10ModelFile.Release();
        gCtMechaObj10CollisionFile.Release();
    } else {
        if (IsActorID(this, ACTOR_CT_MECHA12L))
            gCtMechaObj12lModelFile.Release();
        else
            gCtMechaObj12sModelFile.Release();
    }
    return 1;
}

ModelFile gCtMechaObj10ModelFile(ASSET_CT_MECHA_OBJ10_BMD);
ClsnFile gCtMechaObj10CollisionFile(ASSET_CT_MECHA_OBJ10_KCL);
ModelFile gCtMechaObj12sModelFile(ASSET_CT_MECHA_OBJ12S_BMD);
ModelFile gCtMechaObj12lModelFile(ASSET_CT_MECHA_OBJ12L_BMD);
