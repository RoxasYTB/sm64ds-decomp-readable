enum daObjMarioCap_c_AssetId {
    ASSET_MARIO_CAP_ED_L_CAP_OFF_BCA = 0x0476,
    ASSET_MARIO_CAP_ED_L_CAP_OFF_WAIT_BCA = 0x0477,
    ASSET_MARIO_CAP_ED_M_CAP_OFF_BCA = 0x0478,
    ASSET_MARIO_CAP_ED_M_CAP_OFF_WAIT_BCA = 0x0479,
    ASSET_MARIO_CAP_ED_M_KISS_TO_POSE_BCA = 0x047a,
    ASSET_MARIO_CAP_ED_M_KISS_WAIT_BCA = 0x047b,
    ASSET_MARIO_CAP_ED_W_CAP_OFF_BCA = 0x047c,
    ASSET_MARIO_CAP_ED_W_CAP_OFF_WAIT_BCA = 0x047d,
    ASSET_MARIO_CAP_L_FIRST_CHANGE_BCA = 0x047e,
    ASSET_MARIO_CAP_M_FIRST_CHANGE_BCA = 0x047f,
    ASSET_MARIO_CAP_W_FIRST_CHANGE_BCA = 0x0480,
    ASSET_MARIO_CAP_PUTON_BCA = 0x8012,
    ASSET_MARIO_CAP_PUTON_TRUE_BCA = 0x8013
};

#include "game/game_common.h"
#include "game/game_mode.h"
#include "msl/msl_core.h"
#include "nitro/fx/fx_types.h"
#include "game/actors/item/cap.h"
#include "game/actor/spawn_params.h"
#include "game/game_decls.h"
#include "game/player/player_actor.h"
#include "engine/file/shared_file_ref.h"
#include "engine/save/save_file.h"
#include "audio/sound_player.h"
#include "engine/collision/surface_attributes.h"
#include "engine/collision/terrain_query_ground.h"
#include "engine/collision/terrain_query_actor.h"
#include "engine/math/approach_helpers.h"
#include "nitro/fx/fx_coprocessor.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"

#define CAP_COUNTDOWN_VS_FRAMES 210
#define CAP_COUNTDOWN_FRAMES 120
#define CAP_COUNTDOWN_TYPE18_FRAMES 300
#define CAP_COUNTDOWN_TYPE11_FRAMES 180
#define CAP_MODEL_INDEX_MASK 0xff

#define OBJ_MARIO_CAP_INIT_TIMED_WAIT_STATE_TIMER_FRAMES 200
#define OBJ_MARIO_CAP_INIT_TIMED_WAIT2_STATE_TIMER_FRAMES 200
#define OBJ_MARIO_CAP_INIT_TAKEN_STATE_TIMER_FRAMES 150

#define OBJ_MARIO_CAP_MODEL_INDEX_PARAM_SHIFT 8
#define OBJ_MARIO_CAP_MODEL_INDEX_PARAM_MASK 0xf
#define OBJ_MARIO_CAP_ICON_KIND_PARAM_SHIFT 0xc
#define OBJ_MARIO_CAP_ICON_KIND_PARAM_MASK 0xf
#define OBJ_MARIO_CAP_PARAM1_PARAM_MASK 0xfff

#define OBJ_MARIO_CAP_POS_SHIFT 3

#define OBJ_MARIO_CAP_SHADOW_ALPHA 15

#define MFLAG_OFF_SCREEN 0x8
#define MFLAG_YOSHI_MOUTH_A 0x20000
#define MFLAG_YOSHI_MOUTH_B 0x40000

typedef int (daObjMarioCap_c::*McapStatePmf)();
struct McapStateRec { McapStatePmf enter; McapStatePmf exec; };

struct CapStateSelf {};
typedef void (CapStateSelf::*CapStatePmf)();
struct CapStateRec {
    CapStatePmf enter;
    CapStatePmf fn;
};

struct CapEnterSelf;
typedef int (CapEnterSelf::*CapEnterPmf)();
struct CapEnterSelf {};

struct Flags3eb {
    u8 bank : 1;
    u8 real : 1;
};

#define CAP_TIMER(cap) ((cap)->mStateTimer)

#define CAP_PARAM_TYPE_MASK 0xff
#define CAP_ICON_NONE 0xff

#define CAP_ICON_KIND_RESPAWNING_LARGE 2
#define CAP_ICON_KIND_SLIDING 3
#define CAP_ICON_KIND_RESTING 4
#define CAP_MAX_ICON_KIND_WIDE 2
#define CAP_SPAWN_COOLDOWN_FRAMES 3
#define CAP_SHADOW_LIFT_BASE_MODELS -10
#define CAP_BLINK_SLOW_MASK 4
#define CAP_BLINK_FAST_MASK 2
#define CAP_TILT_UPDATE_RATE 4
#define CAP_ONE_UP_LOGO_PARAM 8
#define TAKEN_STEP_PUT_ON 1
#define TAKEN_STEP_WAIT_ANIM 2

#define TYPE_WAIT 0
#define TYPE_TIMED_WAIT 1
#define TYPE_TOUCH_WAIT 2
#define TYPE_TIMED_WAIT2 3
#define TYPE_ANIM 10
#define TYPE_FALL 12
#define TYPE_DORMANT 13
#define TYPE_RESPAWNING_LARGE 14
#define TYPE_FIRST_CHANGE 15
#define TYPE_ENDING_A 20
#define TYPE_ENDING_B 21
#define TYPE_ENDING_C 22
#define TYPE_SLIDE_TIMED 5
#define TYPE_SLIDE_TIMED_LONG 11
#define TYPE_SLIDE_TOUCH_A 16
#define TYPE_SLIDE_TOUCH_B 17
#define TYPE_SLIDE_SPAWNED 18
#define CAP_TYPE_UNSET 0xff
#define CAP_NUM_MODELS 3

enum {
    kActorPlayer = 0xbf,
    kActorMarioCap = 0x10d,
    kActor1UpLogo = 0x14b
};

enum { kSfx1Up = 0x6e };

enum {
    kClsnSizeSmall = 0x1e000,
    kClsnSizeLarge = 0x32000,
    kClipFar = 0x1000000
};

extern "C" {
extern int gLevelMinY;
extern u8 gGameMode;

extern AnimFile gMarioCapEdWCapOffWaitAnimationFile, gMarioCapEdLCapOffAnimationFile;
extern AnimFile gMarioCapEdLCapOffWaitAnimationFile, gMarioCapEdMKissToPoseAnimationFile;
extern AnimFile gMarioCapEdWCapOffAnimationFile, gMarioCapEdMCapOffAnimationFile;
extern AnimFile gMarioCapPutonAnimationFile, gMarioCapPutonTrueAnimationFile;
extern AnimFile gMarioCapEdMCapOffWaitAnimationFile, gMarioCapMFirstChangeAnimationFile;
extern AnimFile gMarioCapWFirstChangeAnimationFile, gMarioCapEdMKissWaitAnimationFile;
extern AnimFile gMarioCapLFirstChangeAnimationFile;

extern McapStateRec sMarioCapTouchWaitState, sMarioCapFallState;
extern McapStateRec sMarioCapTimedWait2State, sMarioCapSlideState;
extern McapStateRec sMarioCapDormantState, sMarioCapTakenState;
extern McapStateRec sMarioCapWaitState, sMarioCapAnimState;
extern McapStateRec sMarioCapTimedWaitState;

extern SharedFilePtr *const sMarioCapFirstChangeAnimationFiles[];
extern SharedFilePtr *const sMarioCapModelFiles[];
extern SharedFilePtr *const sMarioCapEndingCapOffAnimationFiles[];
extern SharedFilePtr *const sMarioCapEndingCapOffWaitAnimationFiles[];
extern ModelFile gMarioCapModelFile;
extern ModelFile gLuigiCapModelFile;
extern ModelFile gWarioCapModelFile;
}

static inline int IsVsMode(void) {
    return gGameMode == GAME_MODE_VS;
}

static inline int IsInYoshiMouth(dActor_c *actor) {
    return (actor->mFlags & MFLAG_YOSHI_MOUTH_B) != 0;
}

void PlayerRegainCap(void);

int Slope_GetSlideLossFactor(int x);

daObjMarioCap_c *daObjMarioCap_c_classInit(void) {
    return new daObjMarioCap_c();
}

extern "C" SpawnInfo<daObjMarioCap_c> g_profile_OBJ_MARIO_CAP = {
    daObjMarioCap_c_classInit,
    0x010d,
    0x0061,
    0x00800002,
    0x00032000,
    0x00032000,
    0x01000000,
    0x01000000,
};

inline u32 daObjMarioCap_c::GetParam1() const {
    return param1;
}

int daObjMarioCap_c::InitResources()
{
    int flag;
    unsigned char v;

    mType = param1 & CAP_PARAM_TYPE_MASK;
    mModelIndex = (param1 >> OBJ_MARIO_CAP_MODEL_INDEX_PARAM_SHIFT) & OBJ_MARIO_CAP_MODEL_INDEX_PARAM_MASK;
    mIconKind = (param1 >> OBJ_MARIO_CAP_ICON_KIND_PARAM_SHIFT) & OBJ_MARIO_CAP_ICON_KIND_PARAM_MASK;

    if (mType == CAP_TYPE_UNSET)
        mType = 0;

    if (mModelIndex >= CAP_NUM_MODELS)
        return 0;

    if (mType == TYPE_SLIDE_TOUCH_B || mType == TYPE_RESPAWNING) {
        if (mIconKind > CAP_MAX_ICON_KIND_WIDE)
            mIconKind = 0;
    } else {
        if (mIconKind > 1)
            mIconKind = 0;
    }

    switch (mType) {
    case TYPE_FIRST_CHANGE:
        dExtFrameCtrl_c::LoadFile(gMarioCapWFirstChangeAnimationFile);
        dExtFrameCtrl_c::LoadFile(gMarioCapLFirstChangeAnimationFile);
        dExtFrameCtrl_c::LoadFile(gMarioCapMFirstChangeAnimationFile);
        break;
    case TYPE_ENDING_A:
    case TYPE_ENDING_B:
    case TYPE_ENDING_C:
        dExtFrameCtrl_c::LoadFile(gMarioCapEdMCapOffAnimationFile);
        dExtFrameCtrl_c::LoadFile(gMarioCapEdLCapOffAnimationFile);
        dExtFrameCtrl_c::LoadFile(gMarioCapEdWCapOffAnimationFile);
        dExtFrameCtrl_c::LoadFile(gMarioCapEdMCapOffWaitAnimationFile);
        dExtFrameCtrl_c::LoadFile(gMarioCapEdLCapOffWaitAnimationFile);
        dExtFrameCtrl_c::LoadFile(gMarioCapEdWCapOffWaitAnimationFile);
        dExtFrameCtrl_c::LoadFile(gMarioCapEdMKissWaitAnimationFile);
        dExtFrameCtrl_c::LoadFile(gMarioCapEdMKissToPoseAnimationFile);
        break;
    case TYPE_SLIDE_TOUCH_A:
    case TYPE_SLIDE_TOUCH_B:
    case TYPE_SLIDE_SPAWNED:
    case TYPE_START_TAKEN:
    default:
        dExtFrameCtrl_c::LoadFile(gMarioCapPutonAnimationFile);
        dExtFrameCtrl_c::LoadFile(gMarioCapPutonTrueAnimationFile);
        break;
    }

    SharedFilePtr *modelFile = sMarioCapModelFiles[mModelIndex];
    if (mAnmModel.SetFile(dExtSimpleModel_c::LoadFile(*modelFile), 1, -1) == 0)
        return 0;

    mShadowModel.InitCylinder();

    mScale.x = FX32_ONE;
    mScale.y = FX32_ONE;
    mScale.z = FX32_ONE;

    flag = 0;

    mdCcAc_c.Init(this, kClsnSizeSmall, kClsnSizeSmall, DCC_CHAR_MOVEMENT | DCC_PLAYER_INTERACT, 0);
    mWithMeshClsn.Init(this, kClsnSizeSmall, FX32_CONST(22), 0, 0);

    mHomePos = mPos;

    mVertAccel = -FX32_CONST(1.0);
    mTerminalVelocity = -FX32_CONST(30);

    switch (mType) {
    default:
        break;
    case TYPE_WAIT:
        mdCcAc_c.vulnFlags |= DCC_YOSHI_TONGUE;
        mIconKind = CAP_ICON_KIND_RESTING;
        EnterState(&sMarioCapWaitState);
        break;
    case TYPE_TIMED_WAIT:
        mIconKind = CAP_ICON_NONE;
        EnterState(&sMarioCapTimedWaitState);
        break;
    case TYPE_TOUCH_WAIT:
        mdCcAc_c.vulnFlags |= DCC_YOSHI_TONGUE;
        mIconKind = CAP_ICON_KIND_RESTING;
        EnterState(&sMarioCapTouchWaitState);
        break;
    case TYPE_TIMED_WAIT2:
        mIconKind = CAP_ICON_NONE;
        EnterState(&sMarioCapTimedWait2State);
        break;
    case TYPE_START_TAKEN:
        mIconKind = CAP_ICON_NONE;
        mPlayer = ClosestPlayer();
        EnterState(&sMarioCapTakenState);
        mTakenStep = 1;
        break;
    case TYPE_ENDING_A:
    case TYPE_ENDING_B:
    case TYPE_ENDING_C:

        UpdateMatrix();
    case TYPE_ANIM:
    case TYPE_FIRST_CHANGE:
        mIconKind = CAP_ICON_NONE;
        EnterState(&sMarioCapAnimState);
        break;
    case TYPE_FALL:
        mIconKind = CAP_ICON_KIND_RESTING;
        EnterState(&sMarioCapFallState);
        break;
    case TYPE_DORMANT:
        mIconKind = CAP_ICON_KIND_RESTING;
        EnterState(&sMarioCapDormantState);
        break;
    case TYPE_RESPAWNING_LARGE:
        mIconKind = CAP_ICON_KIND_RESPAWNING_LARGE;
        mdCcAc_c.radius = kClsnSizeLarge;
        mdCcAc_c.height = kClsnSizeLarge;
        param1 = GetParam1() - 0xa;
        mType = TYPE_RESPAWNING;
        EnterState(&sMarioCapSlideState);
        break;
    case TYPE_SLIDE_TOUCH_B:
        mdCcAc_c.radius = kClsnSizeLarge;
        mdCcAc_c.height = kClsnSizeLarge;
        flag = 1;
        EnterState(&sMarioCapSlideState);
        break;
    case TYPE_VANISH_LUIGI_A:
    case TYPE_VANISH_LUIGI_B:
    case TYPE_METAL_WARIO_A:
    case TYPE_METAL_WARIO_B:
        mIconKind = CAP_ICON_NONE;
        mdCcAc_c.radius = kClsnSizeLarge;
        mdCcAc_c.height = kClsnSizeLarge;
        EnterState(&sMarioCapSlideState);
        break;
    case TYPE_SLIDE_TIMED:
    case TYPE_SLIDE_TIMED_LONG:
    case TYPE_SLIDE_SPAWNED:
        mAreaId = -1;
    case TYPE_SLIDE_TOUCH_A:
        mIconKind = CAP_ICON_KIND_SLIDING;
    case TYPE_RESPAWNING:
        mdCcAc_c.radius = kClsnSizeLarge;
        mdCcAc_c.height = kClsnSizeLarge;
        EnterState(&sMarioCapSlideState);
        break;
    }

    mAnmModel.speed = FX32_ONE;

    if (mIconKind != CAP_ICON_NONE) {
        if (flag != 0)
            v = 1;
        else
            v = 0;
        mCapIcon.Link(this, mModelIndex & CAP_MODEL_INDEX_MASK, mIconKind, v);
    }

    param1 = GetParam1() & OBJ_MARIO_CAP_PARAM1_PARAM_MASK;
    return 1;
}

int daObjMarioCap_c::Behavior()
{
    if (mIconKind != CAP_ICON_NONE) {
        if (((Flags3eb *)&mCapIcon.mFlags)->real == 0) {
            mDormant = 1;
        } else if (mDormant == 1) {
            mScale.x = 0;
            mScale.y = 0;
            mScale.z = 0;
            mDormant = 0;
            mPopScale = FX32_CONST(2.0);
            mPopIn = 1;
            mSpeed.y = FX32_CONST(15);
            SmallPoofDust();
        }
    }

    if (mDormant == 1) {
        return 1;
    }

    if (mIconKind != CAP_ICON_NONE && mPopIn != 0) {
        ApproachLinear(mPopScale, FX32_ONE, FX32_CONST(0.125));
        ApproachLinear(mScale.x, mPopScale, FX32_CONST(0.25));
        mScale.z = mScale.x;
        mScale.y = mScale.z;
        UpdatePos(&mdCcAc_c);
        UpdateWMClsn(mWithMeshClsn, 0);
        if (mWithMeshClsn.IsOnGround() != 0) {
            if (mScale.x == FX32_ONE) {
                mPopIn = 0;
            }
        }
    }

    {
        CapStateRec *q = (CapStateRec *)mStateEntry;
        if (q->fn != 0) {
            (((CapStateSelf *)this)->*(q->fn))();
        }
    }

    UpdateMatrix();
    mAnmModel.Advance();

    if (mAnmModel.file != 0) {
        mAnmModel.UpdateBonesOnly();
        mAnmModel.UpdateVerts();
    }

    if (UpdateYoshiEat(mWithMeshClsn) != 0) {
        return 1;
    }

    {
        int v = mType;
        if (v != TYPE_RESPAWNING && v != TYPE_SLIDE_TOUCH_B && v != TYPE_VANISH_LUIGI_A && v != TYPE_METAL_WARIO_A && v != TYPE_FALL && v != TYPE_ANIM
            && v != TYPE_START_TAKEN && v != TYPE_FIRST_CHANGE && v != TYPE_ENDING_A && v != TYPE_ENDING_B && v != TYPE_ENDING_C && v != TYPE_DORMANT) {
            UpdatePos(&mdCcAc_c);
            UpdateWMClsn(mWithMeshClsn, 0);
        }
    }

    mdCcAc_c.Clear();
    mdCcAc_c.Update();
    return 1;
}

int daObjMarioCap_c::Render()
{
    if (IsInYoshiMouth(this))
        return 1;
    if (mDormant == 1 || mScale.x < FX32_CONST(0.0625))
        return 1;

    int t = mType;
    if (t == TYPE_RESPAWNING || t == TYPE_SLIDE_TOUCH_B || t == TYPE_SLIDE_TIMED || t == TYPE_SLIDE_SPAWNED || t == TYPE_SLIDE_TOUCH_A || t == TYPE_SLIDE_TIMED_LONG || (unsigned)(t - TYPE_VANISH_LUIGI_A) <= TYPE_METAL_WARIO_B - TYPE_VANISH_LUIGI_A) {
        if (!(mBlinkHidden & 1) || mStateEntry == (int)&sMarioCapTakenState) {
            mAnmModel.dExtSimpleModel_c::Render(&mScale);
        }
    } else {
        mAnmModel.dExtSimpleModel_c::Render(&mScale);
    }
    return 1;
}

void daObjMarioCap_c::OnPendingDestroy()
{
    if (mIconKind == CAP_ICON_NONE)
        return;
    mCapIcon.Unlink();
}

int daObjMarioCap_c::CleanupResources() {
    int i = mModelIndex;
    if (i >= CAP_NUM_MODELS)
        return 1;
    sMarioCapModelFiles[i]->Release();
    switch (mType) {
    case TYPE_FIRST_CHANGE:
        gMarioCapWFirstChangeAnimationFile.Release();
        gMarioCapLFirstChangeAnimationFile.Release();
        gMarioCapMFirstChangeAnimationFile.Release();
        break;
    case TYPE_ENDING_A:
    case TYPE_ENDING_B:
    case TYPE_ENDING_C:
        gMarioCapEdMCapOffAnimationFile.Release();
        gMarioCapEdLCapOffAnimationFile.Release();
        gMarioCapEdWCapOffAnimationFile.Release();
        gMarioCapEdMCapOffWaitAnimationFile.Release();
        gMarioCapEdLCapOffWaitAnimationFile.Release();
        gMarioCapEdWCapOffWaitAnimationFile.Release();
        gMarioCapEdMKissWaitAnimationFile.Release();
        gMarioCapEdMKissToPoseAnimationFile.Release();
        break;
    default:
        gMarioCapPutonAnimationFile.Release();
        gMarioCapPutonTrueAnimationFile.Release();
        break;
    }
    return 1;
}

s32 daObjMarioCap_c::OnYoshiTryEat() {
  if (mType == TYPE_TOUCH_WAIT) return YOSHI_EAT_NONE;
  return YOSHI_EAT_SWALLOW;
}

void daObjMarioCap_c::OnTurnIntoEgg(daPly_c &player) {
    if (player.SetNoControlState(PLAYER_NOCTRL_CHANGE_CAP, -1, 0) == 1) {
        player.SetNewHatCharacter(mModelIndex & CAP_MODEL_INDEX_MASK, 1, 0);
        mAnmModel.SetAnim((BCA_File *)gMarioCapPutonAnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
        mAnimStarted = 1;
    }
    mPlayer = &player;
    EnterState(&sMarioCapTakenState);
}

void daObjMarioCap_c::UpdateMatrix()
{
    Vector3 probe;
    Vector3 v;
    int m = mType;
    if (m != TYPE_SLIDE_TIMED && m != TYPE_SLIDE_SPAWNED && m != TYPE_SLIDE_TOUCH_A && m != TYPE_SLIDE_TIMED_LONG && m != TYPE_VANISH_LUIGI_B && m != TYPE_METAL_WARIO_B &&
        m != TYPE_ENDING_A && m != TYPE_ENDING_B && m != TYPE_ENDING_C) {
        mAngle.x = mPrevAngle.x;
        mAngle.y = mPrevAngle.y;
        mAngle.z = mPrevAngle.z;
    }

    if (mCarryMatrix != 0) {
        mAnmModel.mat4x3 = *mCarryMatrix;
        return;
    }

    if ((unsigned int)(mType - TYPE_VANISH_LUIGI_A) <= TYPE_VANISH_LUIGI_B - TYPE_VANISH_LUIGI_A)
        mAnmModel.ApplyOpacity(0, 0);

    Vec3_Asr(&v, &mPos, OBJ_MARIO_CAP_POS_SHIFT);
    Matrix4x3_FromTranslation(&gScratchMtx, v.x, v.y, v.z);
    Matrix4x3_ApplyInPlaceToRotationXYZExt(&gScratchMtx, mAngle.x, mAngle.y, mAngle.z);
    mAnmModel.mat4x3 = gScratchMtx;

    {
        McapStateRec *s = (McapStateRec *)mStateEntry;
        if (s == &sMarioCapTakenState)
            return;
        if (s == &sMarioCapAnimState)
            return;
        if (s == &sMarioCapDormantState)
            return;
    }

    if (mScale.x < FX32_CONST(0.3125))
        return;

    {
        int y = mPos.y;
        int off;
        if (mWithMeshClsn.IsOnGround() == 0) {
            probe = mPos;
            probe.y = probe.y + FX32_CONST(40);
            dBgCh_Gnd ray;
            ray.SetObjAndPos(probe, 0);
            y = probe.y;
            if (ray.DetectClsn() != 0)
                y = ray.clsnY;
        }

        off = 0;
        switch (mModelIndex) {
        case 0:
        case 1:
            off = CAP_SHADOW_LIFT_BASE_MODELS;
            break;
        }
        Matrix4x3_FromRotationY(&mShadowMat, mAngle.y);
        mShadowMat.t.x = mPos.x >> 3;
        mShadowMat.t.y = (y + (off << 12)) >> 3;
        mShadowMat.t.z = mPos.z >> 3;
        DropShadowRadHeight(mShadowModel, mShadowMat, FX32_CONST(80), FX32_CONST(50), OBJ_MARIO_CAP_SHADOW_ALPHA);
    }
}

int daObjMarioCap_c::EnterState(void *rec)
{
    mStateEntry = (int)rec;
    CapEnterPmf *q = (CapEnterPmf *)mStateEntry;
    if (*q == 0) return 0;
    return (((CapEnterSelf *)this)->**q)();
}

int daObjMarioCap_c::InitWait()
{
    return 1;
}

int daObjMarioCap_c::Wait() {
    if (mCarryMatrix == 0 && !SaveData::HasPlayerLostCap()) {
        if (CAP_TIMER(this) == 0 && mWithMeshClsn.IsOnGround()) {
            if (dActor_c::Spawn(kActorMarioCap, param1 | TYPE_SLIDE_SPAWNED, mPos, 0, mAreaId, -1)) {
                CAP_TIMER(this) = CAP_SPAWN_COOLDOWN_FRAMES;
            }
        }
        if (DecIfAbove0_Short(&CAP_TIMER(this)) == 1) {
            MarkForDestruction();
        }
        return 1;
    }
    if (mCarryMatrix == 0) {
        SetRanges(FX32_CONST(50), FX32_CONST(50), kClipFar, kClipFar);
    }
    CheckTouch();
    if (gLevelMinY > mPos.y) {
        SaveData::PlayerLoseCap();
        MarkForDestruction();
    }
    return 1;
}

int daObjMarioCap_c::InitTimedWait()
{
    mStateTimer = OBJ_MARIO_CAP_INIT_TIMED_WAIT_STATE_TIMER_FRAMES;
    return 1;
}

int daObjMarioCap_c::TimedWait()
{
    if (gLevelMinY > mPos.y || mWithMeshClsn.IsOnGround() || !DecIfAbove0_Short(&mStateTimer) ||
        (mFlags & MFLAG_OFF_SCREEN)) {
        MarkForDestruction();
        return 1;
    }
    return 1;
}

int daObjMarioCap_c::InitTouchWait()
{
    return 1;
}

int daObjMarioCap_c::TouchWait()
{
    if (mCarryMatrix == 0)
        CheckTouch();
    return 1;
}

int daObjMarioCap_c::InitTimedWait2()
{
    mStateTimer = OBJ_MARIO_CAP_INIT_TIMED_WAIT2_STATE_TIMER_FRAMES;
    return 1;
}

int daObjMarioCap_c::TimedWait2()
{
    if (gLevelMinY > mPos.y || mWithMeshClsn.IsOnGround() || !DecIfAbove0_Short(&mStateTimer) ||
        (mFlags & MFLAG_OFF_SCREEN)) {
        MarkForDestruction();
        return 1;
    }
    return 1;
}

int daObjMarioCap_c::InitFall()
{
    mVertAccel = 0;
    return 1;
}

int daObjMarioCap_c::Fall() {
  if (mVertAccel != 0) {
    UpdatePos(&mdCcAc_c);
    UpdateWMClsn(mWithMeshClsn, 0);
    mdCcAc_c.vulnFlags |= DCC_YOSHI_TONGUE;
    if (mWithMeshClsn.IsOnGround()) {
      mHorzSpeed = 0;
      CheckTouch();
      SetRanges(FX32_CONST(50), FX32_CONST(50), kClipFar, kClipFar);
    }
  }
  if (gLevelMinY > mPos.y) {
      SaveData::PlayerLoseCap();
      MarkForDestruction();
  }
  return 1;
}

int daObjMarioCap_c::InitSlide()
{
    int state;

    state = mType;
    if (state == TYPE_SLIDE_TIMED || state == TYPE_VANISH_LUIGI_B || state == TYPE_METAL_WARIO_B) {
        CAP_TIMER(this) = CAP_COUNTDOWN_VS_FRAMES;
        if (!IsVsMode())
            CAP_TIMER(this) = CAP_COUNTDOWN_FRAMES;
        mStartTimer = CAP_TIMER(this);
    }

    state = mType;
    if (state == TYPE_SLIDE_SPAWNED) {
        CAP_TIMER(this) = CAP_COUNTDOWN_TYPE18_FRAMES;
        mStartTimer = CAP_TIMER(this);
    }

    state = mType;
    if (state == TYPE_SLIDE_TIMED_LONG) {
        CAP_TIMER(this) = CAP_COUNTDOWN_TYPE11_FRAMES;
        mStartTimer = CAP_TIMER(this);
    }

    mdCcAc_c.vulnFlags |= DCC_YOSHI_TONGUE;
    return 1;
}

int daObjMarioCap_c::Slide()
{
    struct Vector3 ownVel;
    struct Vector3 slopeVel;
    struct Vector3 out;
    int st;
    dBgPi *fr;
    int surface;
    int slopePush;
    int spd;
    short ang;
    short pitch;
    short roll;
    int b;
    int s;
    int co;

    st = mType;
    if (st == TYPE_RESPAWNING || st == TYPE_SLIDE_TOUCH_B || st == TYPE_VANISH_LUIGI_A || st == TYPE_METAL_WARIO_A || st == TYPE_SLIDE_TOUCH_A) {
        CheckTouch();
        return 1;
    }
    if (DecIfAbove0_Short(&mStateTimer) == 0)
        return 1;
    if (CAP_TIMER(this) == 1) {
        b = ((mFlags & (MFLAG_YOSHI_MOUTH_A | MFLAG_YOSHI_MOUTH_B)) != 0);
        if (b == 0) {
            MarkForDestruction();
            return 1;
        }
    }
    if (mWithMeshClsn.IsOnGround() == 0) {
        mSavedHorzSpeed = mHorzSpeed;
        return 1;
    }
    CheckTouch();
    if (CAP_TIMER(this) < mStartTimer >> 1) {
        mBlinkHidden = (CAP_TIMER(this) & CAP_BLINK_SLOW_MASK) >> 2;
        if (CAP_TIMER(this) < mStartTimer >> 2)
            mBlinkHidden = (CAP_TIMER(this) & CAP_BLINK_FAST_MASK) >> 1;
    }
    if (mType == TYPE_SLIDE_SPAWNED) {
        mHorzSpeed = 0;
        return 1;
    }
    fr = mWithMeshClsn.GetFloorResult();
    fr->surface.CopyNormalTo(mFloorNormal);
    surface = fr->surface.clps.GetFloorClass();
    mSlopeAngle = cstd::atan2(mFloorNormal.x, mFloorNormal.z);
    slopePush = Slope_GetSlideAccel(surface);
    Slope_GetSlideLossFactor(surface);
    spd = mHorzSpeed;
    s = FX_SinIdx((u16)mPrevAngle.y >> 4);
    co = FX_CosIdx((u16)mPrevAngle.y >> 4);

    ownVel.x = FX_MUL(spd, s);
    ownVel.y = 0;
    ownVel.z = FX_MUL(spd, co);
    s = FX_SinIdx((u16)mSlopeAngle >> 4);
    co = FX_CosIdx((u16)mSlopeAngle >> 4);
    slopeVel.x = FX_MUL(slopePush, s);
    slopeVel.y = 0;
    slopeVel.z = FX_MUL(slopePush, co);
    Vec3_MulScalarInPlace(&slopeVel, Vec3_HorzLen(&mFloorNormal));
    Vec3_Add(&out, &ownVel, &slopeVel);
    ang = cstd::atan2(out.x, out.z);
    mHorzSpeed = Vec3_HorzLen(&out);
    if (mHorzSpeed > FX32_CONST(15))
        mHorzSpeed = FX32_CONST(15);
    mPrevAngle.y = ang;
    mSpeed.y = -(FX_Div(FX_MUL(mFloorNormal.x, mSpeed.x) + FX_MUL(mFloorNormal.z, mSpeed.z),
                        mFloorNormal.y) +
                 FX32_CONST(8));
    pitch = GetPitchAlongHeading(&mFloorNormal, mAngle.y);
    roll = GetPitchAlongHeading(&mFloorNormal, mAngle.y - DEG(90));
    UpdateAngle(mAngle.x, pitch, CAP_TILT_UPDATE_RATE, DEG(22.5));
    UpdateAngle(mAngle.z, roll, CAP_TILT_UPDATE_RATE, DEG(22.5));
    return 1;
}

int daObjMarioCap_c::InitTaken()
{
    mSpeed.x = 0;
    mSpeed.y = 0;
    mSpeed.z = 0;
    mVertAccel = 0;
    mTakenStep = 0;
    mBlinkHidden = 0;
    mCarryMatrix = 0;
    mTaken = 1;

    mFlags &= ~MFLAG_YOSHI_MOUTH_B;
    mdCcAc_c.vulnFlags &= ~DCC_YOSHI_TONGUE;

    if (mPlayer == 0) {
        mPlayer = ClosestPlayer();
    }

    if (!IsVsMode()) {
        daPly_c *p = mPlayer;
        if (p->mCharacter == PLAYER_CHAR_YOSHI) {
            if (mModelIndex == p->param1) {
                struct Vector3 v;
                Sound::PlayBank3(kSfx1Up, mCamSpacePos);
                GiveLives(1);
                v.x = mPos.x;
                v.y = mPos.y;
                v.z = mPos.z;
                v.y += FX32_CONST(100);
                dActor_c::Spawn(kActor1UpLogo, CAP_ONE_UP_LOGO_PARAM, v, 0, mAreaId, -1);
            }
        }
    }

    mStateTimer = OBJ_MARIO_CAP_INIT_TAKEN_STATE_TIMER_FRAMES;
    mScale.x = FX32_ONE;
    mScale.y = FX32_ONE;
    mScale.z = FX32_ONE;
    return 1;
}

int daObjMarioCap_c::Taken() {
    if (DecIfAbove0_Short(&mStateTimer) == 0) {
        MarkForDestruction();
        return 1;
    }

    if (mPlayer == 0) {
        mPlayer = ClosestPlayer();
        return 1;
    }

    mCarryMatrix = 0;

    {
        s16 *q = &mPlayer->mAngle.x;
        mPrevAngle.x = q[0];
        mPrevAngle.y = q[1];
        mPrevAngle.z = q[2];
    }
    mAngle.x = mPrevAngle.x;
    mAngle.y = mPrevAngle.y;
    mAngle.z = mPrevAngle.z;

    {
        s32 *q = &mPlayer->mPos.x;
        mPos.x = q[0];
        mPos.y = q[1];
        mPos.z = q[2];
    }

    switch (mTakenStep) {
    case TAKEN_STEP_PUT_ON:
        if (mPlayer->SetNoControlState(PLAYER_NOCTRL_PUT_CAP_BACK_ON, -1, 0) == 1) {
            mPlayer->SetNewHatCharacter(mModelIndex & CAP_MODEL_INDEX_MASK, 0, 0);
            PlayerRegainCap();
            mAnmModel.SetAnim((BCA_File *)gMarioCapPutonTrueAnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
            mTakenStep = TAKEN_STEP_WAIT_ANIM;
        }
        break;
    case TAKEN_STEP_WAIT_ANIM:
        if (mAnmModel.Finished() != 0) {
            MarkForDestruction();
        }
        break;
    }

    if (mTakenStep != 0) {
        return 1;
    }

    if (mAnimStarted == 0) {
        if (mPlayer->IsInNoControlKind(PLAYER_NOCTRL_CHANGE_CAP) == 1) {
            mAnmModel.SetAnim((BCA_File *)gMarioCapPutonAnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
            mAnimStarted = 1;
        }
    }

    if (mAnimStarted == 1) {
        if (mAnmModel.Finished() != 0) {
            if (mType == TYPE_RESPAWNING) {
                dActor_c::Spawn(kActorMarioCap, param1, mHomePos, 0, mAreaId, -1);
            }
            MarkForDestruction();
        }
    }

    return 1;
}

int daObjMarioCap_c::InitAnim()
{
    int state;

    mBlinkHidden = 0;
    mAnimStarted = 0;

    state = mType;
    if (state == TYPE_ANIM || state == TYPE_FIRST_CHANGE) {
        daPly_c *closest = ClosestPlayer();
        if (closest != 0) {
            s16 *src = &closest->mAngle.x;
            mPrevAngle.x = src[0];
            mPrevAngle.y = src[1];
            mPrevAngle.z = src[2];
            mAngle.x = mPrevAngle.x;
            mAngle.y = mPrevAngle.y;
            mAngle.z = mPrevAngle.z;
            mPlayer = closest;
        }
    }

    switch (mType) {
    case TYPE_ANIM:
        mAnmModel.SetAnim((BCA_File *)gMarioCapPutonAnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
        break;
    case TYPE_FIRST_CHANGE:
        mAnmModel.SetAnim((BCA_File *)(sMarioCapFirstChangeAnimationFiles[mModelIndex]->filePtr), ANIM_PLAY_ONCE,
                          FX32_ONE, 0);
        break;
    case TYPE_ENDING_A:
        mAnmModel.SetAnim((BCA_File *)(sMarioCapEndingCapOffAnimationFiles[mModelIndex]->filePtr), ANIM_PLAY_ONCE,
                          FX32_ONE, 0);
        break;
    case TYPE_ENDING_B:
        mAnmModel.SetAnim((BCA_File *)gMarioCapEdMKissWaitAnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
        break;
    case TYPE_ENDING_C:
        mAnmModel.SetAnim((BCA_File *)gMarioCapEdMKissToPoseAnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
        break;
    }

    return 1;
}

int daObjMarioCap_c::Anim()
{
    short* sp;
    int* ip;

    if (mType == TYPE_ANIM || mType == TYPE_FIRST_CHANGE) {
        if (mPlayer != 0) {
            sp = &mPlayer->mAngle.x;
            mPrevAngle.x = sp[0];
            mPrevAngle.y = sp[1];
            mPrevAngle.z = sp[2];
            mAngle.x = mPrevAngle.x;
            mAngle.y = mPrevAngle.y;
            mAngle.z = mPrevAngle.z;

            ip = &mPlayer->mPos.x;
            mPos.x = ip[0];
            mPos.y = ip[1];
            mPos.z = ip[2];
        }
    }

    if (mAnmModel.Finished() != 0) {
        switch (mType) {
        case TYPE_ANIM:
        case TYPE_FIRST_CHANGE:
        case TYPE_ENDING_C:
            MarkForDestruction();
            break;

        case TYPE_ENDING_B:
            break;

        case TYPE_ENDING_A:
            if (mAnimStarted == 0) {
                mAnmModel.SetAnim((BCA_File *)(sMarioCapEndingCapOffWaitAnimationFiles[mModelIndex]->filePtr), ANIM_LOOP,
                                  FX32_ONE, 0);
                mAnimStarted = 1;
            }
            break;
        }
    }

    return 1;
}

int daObjMarioCap_c::InitDormant()
{
    mBlinkHidden = 0;
    return 1;
}

int daObjMarioCap_c::Dormant()
{
    return 1;
}

static inline int IsPlayerActor(dActor_c *actor) {
    return actor->actorID == kActorPlayer;
}

void daObjMarioCap_c::CheckTouch()
{
    Vector3_16 v;
    Vector3 normal;
    int state;

    if (mWithMeshClsn.IsOnWall() != 0) {
        dBgPi *wr = mWithMeshClsn.GetWallResult();
        wr->surface.CopyNormalTo(normal);
        mPrevAngle.y = ReflectAngle(normal.x, normal.z, mPrevAngle.y);
    }

    if (mdCcAc_c.otherOwner == 0) return;

    mPlayer = (daPly_c *)dActor_c::FindWithID(mdCcAc_c.otherOwner);
    if (mPlayer == 0) return;

    {
        if (!IsPlayerActor(mPlayer))
            return;
    }

    if ((mdCcAc_c.hitFlags & DCC_YOSHI_TONGUE) != 0) return;
    if (mPlayer->IsCollectingCap() != 0) return;

    if (mPlayer->param1 == PLAYER_CHAR_YOSHI) {
        if (mPlayer->mObjInMouth != 0) return;
    }

    state = mType;
    if ((unsigned)(state - TYPE_VANISH_LUIGI_A) <= TYPE_VANISH_LUIGI_B - TYPE_VANISH_LUIGI_A) {
        mPlayer->InitVanishLuigi();
        MarkForDestruction();
        return;
    }
    if ((unsigned)(state - TYPE_METAL_WARIO_A) <= TYPE_METAL_WARIO_B - TYPE_METAL_WARIO_A) {
        mPlayer->InitMetalWario();
        MarkForDestruction();
        return;
    }

    if (mCarryMatrix != 0) {
        if (state != 0) return;
    }

    if (SaveData::HasPlayerLostCap() != 0) {
        EnterState(&sMarioCapTakenState);
        mTakenStep = 1;
        return;
    }

    if (mPlayer->SetNoControlState(PLAYER_NOCTRL_CHANGE_CAP, -1, 0) == 0) return;

    mPlayer->SetNewHatCharacter(
        mModelIndex & CAP_MODEL_INDEX_MASK, 0, 0);

    {
        daPly_c *found = mPlayer;
        int a = *(u16 *)&found->mAngle.x;
        int b = *(u16 *)&found->mAngle.y;
        a = b ? a : a;
        v.x = a;
        v.y = b;
        v.z = *(u16 *)&found->mAngle.z;
        mPrevAngle.x = v.x;
        mPrevAngle.y = v.y;
        mPrevAngle.z = *(s16 *)&v.z;
        mAngle.x = mPrevAngle.x;
        mAngle.y = mPrevAngle.y;
        mAngle.z = mPrevAngle.z;
    }

    EnterState(&sMarioCapTakenState);
}

AnimFile gMarioCapPutonAnimationFile(ASSET_MARIO_CAP_PUTON_BCA);
AnimFile gMarioCapPutonTrueAnimationFile(ASSET_MARIO_CAP_PUTON_TRUE_BCA);
AnimFile gMarioCapWFirstChangeAnimationFile(ASSET_MARIO_CAP_W_FIRST_CHANGE_BCA);
AnimFile gMarioCapLFirstChangeAnimationFile(ASSET_MARIO_CAP_L_FIRST_CHANGE_BCA);
AnimFile gMarioCapMFirstChangeAnimationFile(ASSET_MARIO_CAP_M_FIRST_CHANGE_BCA);
AnimFile gMarioCapEdMCapOffAnimationFile(ASSET_MARIO_CAP_ED_M_CAP_OFF_BCA);
AnimFile gMarioCapEdLCapOffAnimationFile(ASSET_MARIO_CAP_ED_L_CAP_OFF_BCA);
AnimFile gMarioCapEdWCapOffAnimationFile(ASSET_MARIO_CAP_ED_W_CAP_OFF_BCA);
AnimFile gMarioCapEdMCapOffWaitAnimationFile(ASSET_MARIO_CAP_ED_M_CAP_OFF_WAIT_BCA);
AnimFile gMarioCapEdLCapOffWaitAnimationFile(ASSET_MARIO_CAP_ED_L_CAP_OFF_WAIT_BCA);
AnimFile gMarioCapEdWCapOffWaitAnimationFile(ASSET_MARIO_CAP_ED_W_CAP_OFF_WAIT_BCA);
AnimFile gMarioCapEdMKissWaitAnimationFile(ASSET_MARIO_CAP_ED_M_KISS_WAIT_BCA);
AnimFile gMarioCapEdMKissToPoseAnimationFile(ASSET_MARIO_CAP_ED_M_KISS_TO_POSE_BCA);

McapStateRec sMarioCapWaitState = {&daObjMarioCap_c::InitWait, &daObjMarioCap_c::Wait};
McapStateRec sMarioCapTimedWaitState = {&daObjMarioCap_c::InitTimedWait, &daObjMarioCap_c::TimedWait};
McapStateRec sMarioCapTouchWaitState = {&daObjMarioCap_c::InitTouchWait, &daObjMarioCap_c::TouchWait};
McapStateRec sMarioCapTimedWait2State = {&daObjMarioCap_c::InitTimedWait2, &daObjMarioCap_c::TimedWait2};
McapStateRec sMarioCapSlideState = {&daObjMarioCap_c::InitSlide, &daObjMarioCap_c::Slide};
McapStateRec sMarioCapTakenState = {&daObjMarioCap_c::InitTaken, &daObjMarioCap_c::Taken};
McapStateRec sMarioCapAnimState = {&daObjMarioCap_c::InitAnim, &daObjMarioCap_c::Anim};
McapStateRec sMarioCapFallState = {&daObjMarioCap_c::InitFall, &daObjMarioCap_c::Fall};
McapStateRec sMarioCapDormantState = {&daObjMarioCap_c::InitDormant, &daObjMarioCap_c::Dormant};

SharedFilePtr *const sMarioCapFirstChangeAnimationFiles[3] = {
    &gMarioCapMFirstChangeAnimationFile,
    &gMarioCapLFirstChangeAnimationFile,
    &gMarioCapWFirstChangeAnimationFile,
};
SharedFilePtr *const sMarioCapModelFiles[3] = {
    &gMarioCapModelFile,
    &gLuigiCapModelFile,
    &gWarioCapModelFile,
};
SharedFilePtr *const sMarioCapEndingCapOffAnimationFiles[3] = {
    &gMarioCapEdMCapOffAnimationFile,
    &gMarioCapEdLCapOffAnimationFile,
    &gMarioCapEdWCapOffAnimationFile,
};
SharedFilePtr *const sMarioCapEndingCapOffWaitAnimationFiles[3] = {
    &gMarioCapEdMCapOffWaitAnimationFile,
    &gMarioCapEdLCapOffWaitAnimationFile,
    &gMarioCapEdWCapOffWaitAnimationFile,
};
