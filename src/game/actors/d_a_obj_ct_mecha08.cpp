//cpp
/* Tick Tock Clock's up-and-down lift block (CT_MECHA08A/CT_MECHA08B): one
 * class behind two profiles. InitResources loads model and collision,
 * remembers home, seeds speed/timer from per-clock-setting tables. Behavior
 * runs the lift between mHomePos.y and mHomePos.y + 0x14a000; setting 3 parks
 * it at the top, setting 2 re-rolls the timer.
 *
 * 8 functions, ov065, closing with the two
 * classInit factories. The destructor pair comes off the in-class
 * `~daObjCtMecha08_c() {}` and lands D1 then D0,
 * the cartridge's order. Source order is reverse ROM order (2004/b56 emits
 * .text back to front); do not reorder. The four file-scope handles fold
 * the __sinit_ov065_0211c9b8 shard (retail construction order); _ZTV/_ZTI/
 * _ZTS stay compiler-only (cartridge copies/
 * _ZTS16daObjCtMecha08_c).
 */

// Notes: the sCtMecha08LiftMotions motion table, gLevelEntryBand clock byte,
// gActorRng RNG, and the ov035 CLPS block stay linker-named.
// g_profile_CT_MECHA08A/B live outside this TU.

/* Runtime asset handles resolved through the overlay 0 file table. */
enum daObjCtMecha08_c_AssetId {
    ASSET_CT_MECHA_OBJ08A_BMD = 0x05c8,
    ASSET_CT_MECHA_OBJ08A_KCL = 0x05c9,
    ASSET_CT_MECHA_OBJ08B_BMD = 0x05ca,
    ASSET_CT_MECHA_OBJ08B_KCL = 0x05cb
};

#include "daObjCtMecha08_c.h"
#include "SharedFilePtr.h"
#include "dBgW.h"
#include "math/CalcLib.h"
#include "LevelRng.h"

/* Scale handed to the mesh collider's SetFile: 0x199 / 4096, a little under 0.1. */
#define OBJ_CT_MECHA08_CLSN_SCALE 0x199
#define OBJ_CT_MECHA08_TIMER_STEPS 6 /* the random move timer is 0..5 steps */
#define OBJ_CT_MECHA08_TIMER_STEP_FRAMES 20 /* frames per step */
#define OBJ_CT_MECHA08_TIMER_MIN_FRAMES 10 /* plus this */

struct CLPS_Block;

/* File-scope objects at the end of this file construct the four resource
 * handles (model files 0x5c8/0x5ca, collision files 0x5c9/0x5cb). mwcc
 * emits __sinit_d_a_obj_ct_mecha08.cpp from those definitions. The
 * CT_MECHA08A handles are named like the 08B pair: this class is a lift
 * block, not a gear. */
extern ModelFile gCtMechaObj08aModelFile;
extern ClsnFile gCtMechaObj08aCollisionFile;

enum {
    CLOCK_SETTING_RANDOM = 2,  /* Behavior re-rolls the timer at random */
    CLOCK_SETTING_STOPPED = 3, /* Behavior parks the lift at the top */
    LIFT_TRAVEL = 0x14a000     /* height above mHomePos.y */
};

extern CLPS_Block sObjCtMecha08Clps;
/* The lift's motion for one clock setting and direction. */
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
extern u8 gLevelEntryBand;                /* arm9 clock setting */

/* int-returning, so the ROM materializes the 0/1 before testing it. */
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

/* Load both files, remember the placed position as home, and start moving in
   direction 0 with that direction's speed and timer for the current clock
   setting. */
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

/* Setting 3 parks the lift at the top of its travel. Otherwise it moves under
   its own speed, and each time the timer runs out it clamps back inside
   [mHomePos.y, mHomePos.y + 0x14a000], turns round, and reloads speed and timer.
   Setting 2 overrides the timer with 0xa plus a random multiple of 0x14, at most 0x6e.
   The in-range test is an int-returning inline, which is what makes the ROM
   materialize its 0/1 before branching on it. */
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

/* Give back exactly what InitResources took: the collider, then both files. */
int daObjCtMecha08_c::CleanupResources() {
    if (mMeshCollider.IsEnabled())
        mMeshCollider.Disable();
    gCtMechaObj08aModelFile.Release();
    gCtMechaObj08aCollisionFile.Release();
    return 1;
}

/* Static-init globals (was the handwritten __sinit_ov065_0211c9b8 shard).
 * Definition order is the retail initializer's construction order. */
ModelFile gCtMechaObj08aModelFile(ASSET_CT_MECHA_OBJ08A_BMD);
ModelFile gCtMechaObj08bModelFile(ASSET_CT_MECHA_OBJ08B_BMD);
ClsnFile gCtMechaObj08aCollisionFile(ASSET_CT_MECHA_OBJ08A_KCL);
ClsnFile gCtMechaObj08bCollisionFile(ASSET_CT_MECHA_OBJ08B_KCL);
