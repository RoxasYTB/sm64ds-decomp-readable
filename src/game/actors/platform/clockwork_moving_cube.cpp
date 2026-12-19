enum daObjCtMecha08_c_AssetId {
    ASSET_CT_MECHA_OBJ08A_BMD = 0x05c8,
    ASSET_CT_MECHA_OBJ08A_KCL = 0x05c9,
    ASSET_CT_MECHA_OBJ08B_BMD = 0x05ca,
    ASSET_CT_MECHA_OBJ08B_KCL = 0x05cb
};

#include "game/actors/platform/clockwork_moving_cube.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_world.h"
#include "engine/math/calc.h"
#include "engine/math/course_random.h"

#define OBJ_CT_MECHA08_CLSN_SCALE 0x199
#define OBJ_CT_MECHA08_TIMER_STEPS 6
#define OBJ_CT_MECHA08_TIMER_STEP_FRAMES 20
#define OBJ_CT_MECHA08_TIMER_MIN_FRAMES 10

struct CLPS_Block;

extern ModelFile gCtMechaObj08aModelFile;
extern ClsnFile gCtMechaObj08aCollisionFile;

enum {
    CLOCK_SETTING_RANDOM = 2,
    CLOCK_SETTING_STOPPED = 3,
    LIFT_TRAVEL = 0x14a000
};

extern CLPS_Block sObjCtMecha08Clps;
struct LiftMotion {
    s32 vertSpeed;
    u16 moveTimer;
};
extern const LiftMotion sCtMecha08LiftMotions[4][2] = {
    {{0xb000, 0x14}, {-0x9000, 0x1e}},
    {{0x12000, 0xf}, {-0xb000, 0xf}},
    {{0xb000, 0x14}, {-0x9000, 0x0}},
    {{0x0, 0x0}, {0x0, 0x0}},
};
extern u8 gLevelEntryBand;

static inline int IsInRange(s32 v, s32 lo, s32 hi) {
    return v >= lo && v <= hi;
}

static inline s32 Clamp(s32 v, s32 lo, s32 hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

daObjCtMecha08_c *daObjCtMecha08_c_classInit_CT_MECHA08A() {
    return new daObjCtMecha08_c();
}

daObjCtMecha08_c *daObjCtMecha08_c_classInit_CT_MECHA08B() {
    return new daObjCtMecha08_c();
}

int daObjCtMecha08_c::InitResources() {
    mModel.SetFile(dExtSimpleModel_c::LoadFile(gCtMechaObj08aModelFile), 1, -1);
    UpdateModelPosAndRotY();
    UpdateClsnPosAndRot();
    mMeshCollider.SetFile(dBgW_Kc::LoadFile(gCtMechaObj08aCollisionFile), mClsnMat, OBJ_CT_MECHA08_CLSN_SCALE, mAngle.y,
                          sObjCtMecha08Clps);

    mHomePos.x = mPos.x;
    mHomePos.y = mPos.y;
    mHomePos.z = mPos.z;
    mMoveDir = 0;

    u8 setting = gLevelEntryBand;
    mMoveTimer = sCtMecha08LiftMotions[setting][mMoveDir].moveTimer;
    mSpeed.y = sCtMecha08LiftMotions[setting][mMoveDir].vertSpeed;
    mTerminalVelocity = -FX32_CONST(60);
    return 1;
}

int daObjCtMecha08_c::Behavior() {
    if (gLevelEntryBand == CLOCK_SETTING_STOPPED) {
        mPos.y = mHomePos.y + LIFT_TRAVEL;
        UpdateModelPosAndRotY();
        if (IsClsnInRange(0, 0) != 0)
            UpdateClsnPosAndRot();
    } else {
        if (DecIfAbove0_Short(&mMoveTimer) == 0) {
            s32 lower, upper;

            UpdatePos(0);
            lower = mHomePos.y;
            upper = lower + LIFT_TRAVEL;
            if (!IsInRange(mPos.y, lower, upper)) {
                mPos.y = Clamp(mPos.y, lower, upper);

                mMoveDir ^= 1;

                int setting = gLevelEntryBand;
                u8 d = mMoveDir;
                mMoveTimer = sCtMecha08LiftMotions[setting][d].moveTimer;
                d = mMoveDir;
                mSpeed.y = sCtMecha08LiftMotions[setting][d].vertSpeed;
                if (gLevelEntryBand == CLOCK_SETTING_RANDOM) {
                    u32 rnd = RandomIntInternal(&gActorRng.value);
                    mMoveTimer = (u16)((rnd % OBJ_CT_MECHA08_TIMER_STEPS) * OBJ_CT_MECHA08_TIMER_STEP_FRAMES + OBJ_CT_MECHA08_TIMER_MIN_FRAMES);
                }
            }
        }

        UpdateModelPosAndRotY();
        if (IsClsnInRange(0, 0) != 0)
            UpdateClsnPosAndRot();
    }
    return 1;
}

int daObjCtMecha08_c::Render() {
    mModel.Render(0);
    return 1;
}

int daObjCtMecha08_c::CleanupResources() {
    if (mMeshCollider.IsEnabled())
        mMeshCollider.Disable();
    gCtMechaObj08aModelFile.Release();
    gCtMechaObj08aCollisionFile.Release();
    return 1;
}

ModelFile gCtMechaObj08aModelFile(ASSET_CT_MECHA_OBJ08A_BMD);
ModelFile gCtMechaObj08bModelFile(ASSET_CT_MECHA_OBJ08B_BMD);
ClsnFile gCtMechaObj08aCollisionFile(ASSET_CT_MECHA_OBJ08A_KCL);
ClsnFile gCtMechaObj08bCollisionFile(ASSET_CT_MECHA_OBJ08B_KCL);
