//cpp
/* daObjCtMecha09_c, Tick Tock Clock's moving beam (CT_MECHA09).
 *
 * The whole unit, ov065, 8 functions: the
 * destructor pair, UpdateShadow, CleanupResources, Render, Behavior,
 * InitResources and the registry factory daObjCtMecha09_c_classInit. The
 * unit is bounded below by daObjCtMecha08_c's classInit pair (ending at
 * daObjCtMecha09_c::~daObjCtMecha09_c) and above by __sinit_ov065_0211c110 in .init.
 *
 * The out-of-line destructor is the key function, so this TU emits the
 * vtable and RTTI. Under `#pragma defer_codegen off` it comes out D1, D0,
 * then a D2 the cartridge has no home for, and .text follows source order.
 *
 * InitResources loads one level-overlay word, the CLPS block,
 * which dsd leaves ambiguous across eleven level overlays. Of those, overlay
 * residency (tools/overlay_residency.py) leaves only ov035, the level overlay
 * that also carries daObjCtMecha10_c, loadable beside ov065, so the reference
 * names sObjCtMecha09Clps.
 */

// Notes: the two file-scope handles keep data_ov065_* spellings (the only
// names in the tree).

/* Runtime asset handles resolved through the overlay 0 file table. */
enum daObjCtMecha09_c_AssetId {
    ASSET_CT_MECHA_OBJ09_BMD = 0x05cc,
    ASSET_CT_MECHA_OBJ09_KCL = 0x05cd
};

#pragma defer_codegen off

#include "daObjCtMecha09_c.h"
#include "SharedFilePtr.h"
#include "dBgCh_Gnd.h"
#include "math/MtxStack.h"
#include "LevelRng.h"
#include "math/CalcLib.h"

/* Fields of the spawn parameters (param1 etc.), named after the member each one fills. */
#define OBJ_CT_MECHA09_DISTANCE_PARAM_MASK 0xff

/* Opacity (0..31) of the drop shadow. */
#define OBJ_CT_MECHA09_SHADOW_ALPHA 15
#define CLOCK_SETTING_RANDOM 2 /* gLevelEntryBand in TTC: the elevator picks random legs */
#define OBJ_CT_MECHA09_SHADOW_Y FX32_CONST(1) /* how far above the ground its shadow is drawn */
#define OBJ_CT_MECHA09_RAND_HALF 0x7fff /* a 16-bit roll at or above this sends it up */
#define OBJ_CT_MECHA09_LEG_STEPS 6 /* a random leg lasts 1..6 steps */
#define OBJ_CT_MECHA09_LEG_STEP_FRAMES 30 /* frames per step */
#define OBJ_CT_MECHA09_STOP_FRAMES 5 /* frames at the start of a leg during which it stands still */
#define OBJ_CT_MECHA09_DISTANCE_UNSET 0xff /* param1 distance value read as 'default distance' like 0 */

/* Resource handles constructed by this TU's static initializer. */
extern ClsnFile gCtMechaObj09CollisionFile;
extern ModelFile gCtMechaObj09ModelFile;
extern u8 gLevelEntryBand;
s32 sTTCElevatorSpeeds[4] = {
    0x6000,
    0xa000,
    0x6000,
    0x0,
};

extern CLPS_Block sObjCtMecha09Clps;

/* The compiler writes the body: this class's vtable, then dBgActor_c's
 * inlined destructor, then the mesh collider and the model. */
daObjCtMecha09_c::~daObjCtMecha09_c() {}

/* Drops the beam's shadow when it is close enough to the ground sample. */
void daObjCtMecha09_c::UpdateShadow() {
    int d = mPos.y - mGroundY;
    if (d < 0)
        d = -d;
    if (d > FX32_CONST(2000))
        return;
    Matrix4x3_FromRotationY(&mShadowMat, mAngle.y);
    mShadowMat.t.x = mPos.x >> 3;
    mShadowMat.t.y = (mGroundY + OBJ_CT_MECHA09_SHADOW_Y) >> 3;
    mShadowMat.t.z = mPos.z >> 3;
    DropShadowScaleXYZ(mShadowModel, mShadowMat, FX32_CONST(480), FX32_CONST(50), FX32_CONST(250), OBJ_CT_MECHA09_SHADOW_ALPHA);
}

int daObjCtMecha09_c::CleanupResources() {
    if (mMeshCollider.IsEnabled())
        mMeshCollider.Disable();
    gCtMechaObj09ModelFile.Release();
    gCtMechaObj09CollisionFile.Release();
    return 1;
}

int daObjCtMecha09_c::Render() {
    mModel.Render(0);
    return 1;
}

/* Clock setting gLevelEntryBand picks a vertical speed from sTTCElevatorSpeeds.
 * Setting 2 rerolls direction and a countdown; the last five frames of a leg
 * hold the beam still. Travel is clamped to [mStartPosY, mEndPosY]. */
int daObjCtMecha09_c::Behavior() {
    u8 setting = gLevelEntryBand;
    mSpeed.y = mDirection * sTTCElevatorSpeeds[setting];

    if (setting == CLOCK_SETTING_RANDOM) {
        if (DecIfAbove0_Short(&mLegTimer) == 0) {
            u16 rnd = (u32)RandomIntInternal(&gActorRng.value) >> 16;
            if (rnd >= OBJ_CT_MECHA09_RAND_HALF)
                mDirection = 1;
            else
                mDirection = -1;
            mLegTimer = (rnd % OBJ_CT_MECHA09_LEG_STEPS + 1) * OBJ_CT_MECHA09_LEG_STEP_FRAMES;
            mLegLength = mLegTimer;
        } else if (mLegTimer >= mLegLength - OBJ_CT_MECHA09_STOP_FRAMES) {
            mSpeed.y = 0;
        }
    }

    UpdatePos(0);

    {
        int y = mPos.y;
        int lo = mStartPosY;
        int hi = mEndPosY;
        int in = 0;
        if (y >= lo)
            in = (y <= hi);
        if (in == 0) {
            mPos.y = (y < lo) ? lo : ((y > hi) ? hi : y);
            mDirection = -mDirection;
        }
    }

    UpdateModelPosAndRotY();
    UpdateShadow();
    if (IsClsnInRange(0, 0) != 0)
        UpdateClsnPosAndRot();
    return 1;
}

/* Loads the beam's model and mesh collider, sets the travel range from
 * param1's low byte (0 or 0xff means the default 0x1f4000), and casts a
 * dBgCh_Gnd ray from 0xa000 below the beam for the shadow's ground height.
 * The local dBgCh_Gnd emits the ROM's C1 and D1 calls. */
int daObjCtMecha09_c::InitResources() {
    BMD_File *bmd;
    KCL_File *kcl;
    Vector3 pos;

    bmd = dExtSimpleModel_c::LoadFile(gCtMechaObj09ModelFile);
    mModel.SetFile(bmd, 1, -1);
    mShadowModel.InitCuboid();
    UpdateModelPosAndRotY();
    UpdateClsnPosAndRot();
    kcl = dBgW_Kc::LoadFile(gCtMechaObj09CollisionFile);
    mMeshCollider.SetFile(kcl, mClsnMat, FX32_CONST(1.0), mAngle.y, sObjCtMecha09Clps);

    mStartPosY = mPos.y;
    {
        int distance = param1 & OBJ_CT_MECHA09_DISTANCE_PARAM_MASK;
        if (distance != OBJ_CT_MECHA09_DISTANCE_UNSET && distance != 0)
            mEndPosY = distance * FX32_CONST(10) + mStartPosY;
        else
            mEndPosY = mStartPosY + FX32_CONST(500);
    }
    mTerminalVelocity = -FX32_CONST(60);
    mSpeed.y = FX32_CONST(6);
    mDirection = 1;

    pos.x = mPos.x;
    pos.y = mPos.y;
    pos.z = mPos.z;
    pos.y -= FX32_CONST(10);
    dBgCh_Gnd ray;
    ray.SetObjAndPos(pos, 0);
    mGroundY = pos.y;
    if (ray.DetectClsn())
        mGroundY = ray.clsnY;
    return 1;
}

/* Reconstructed source-style name: SM64DS proves daObjCtMecha09_c through
 * RTTI, allocation size, vtable identity, and the CT_MECHA09 registry profile;
 * later EAD lineage supplies classInit. Exact original spelling is not
 * preserved. Historical aliases: TTC_MovingBeam, TTC_MovingBeam_Spawn. */
daObjCtMecha09_c *daObjCtMecha09_c_classInit() {
    return new daObjCtMecha09_c();
}

ModelFile gCtMechaObj09ModelFile(ASSET_CT_MECHA_OBJ09_BMD);
ClsnFile gCtMechaObj09CollisionFile(ASSET_CT_MECHA_OBJ09_KCL);

/* Bound tail of this TU's .bss. One object; interior labels stay in symbols.txt. */
u8 sCtMecha09BssTail[0xc];
