#include "engine/particle/particle_engine.h"
#include "game/game_mode.h"
#include "engine/particle/particle_effect_ids.h"

#define STAR_GROUND_Y_NONE 0x7fffffff

#define STAR_TRANSPARENT_STAR_POLYGON_ID 0x18
#define STAR_BASE_POLYGON_ID 0x18
#define STAR_BOX_POLYGON_ID 0x19

#define STAR_INIT_RESOURCES_STATE_TIMER_FRAMES 15
#define STAR_INIT_RESOURCES_SPARKLE_TIMER_FRAMES 50
#define STAR_BEHAVIOR_APPEAR_TIMER_FRAMES 42
#define STAR_STATE_IDLE_APPEAR_TIMER_FRAMES 61
#define STAR_STATE_IDLE_STATE_TIMER_FRAMES_LIMIT 15
#define STAR_STATE_COLLECT_TALK_MUSIC_TIMER_FRAMES_LIMIT 120
#define STAR_STATE_COLLECT_TALK_SEQ_TIMER_FRAMES 10
#define STAR_STATE_SAVE_MESSAGE_MUSIC_TIMER_FRAMES_LIMIT 120
#define STAR_STATE_WAIT_MARKER_STATE_TIMER_FRAMES 15
#define STAR_STATE_SPIN_AND_END_SEQ_TIMER_FRAMES_LIMIT 100
#define STAR_RETURN_TO_HOME_STATE_TIMER_FRAMES 15

#define STAR_RAW_PARAM_SHIFT 4
#define STAR_RAW_PARAM_MASK 0xf

#define STAR_POS_SHIFT 3

enum daStar_c_AssetId {
    ASSET_STAR_BASE_BMD = 0x04a0,
    ASSET_OBJ_STAR_BMD = 0x8015,
    ASSET_OBJ_STAR_GET_BCA = 0x8016,
    ASSET_OBJ_STAR_KARA_BMD = 0x8017,
    ASSET_OBJ_STAR_OPEN_BCA = 0x8018,
    ASSET_OBJ_STAR_SILVER_BMD = 0x8019,
    ASSET_OBJ_STAR_SWIM_GET_BCA = 0x801a,
    ASSET_OBJ_STAR_WAIT_BCA = 0x801b,
    ASSET_STAR_BOX_BMD = 0x801c
};

#include "game/actors/item/power_star.h"
#include "game/actors/item/star_marker.h"
#include "game/actors/object/ice_block.h"
#include "base_types.h"
#include "nitro/fx/fx_types.h"
#include "game/game_common.h"
#include "engine/collision/terrain_query_ray.h"
#include "engine/collision/terrain_query_ground.h"
#include "game/actor/actor_decls.h"
#include "game/player/player_actor.h"
#include "menu/message/message_screen.h"
#include "engine/save/save_file.h"
#include "engine/file/shared_file_ref.h"
#include "engine/animation/frame_control.h"
#include "game/camera/camera.h"
#include "game/framework/process_root.h"
#include "game/actors/trigger/sound_object.h"
#include "engine/model/model_simple.h"
#include "audio/sound_player.h"
#include "msl/msl_core.h"
#include "game/stage/stage_events.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/course_random.h"
#include "nitro/fx/fx_trigonometry.h"
#include "game/cutscene/cutscene_script.h"
#include "audio/sound_ids.h"
#include "game/stage/area_ids.h"
#include "game/player/player_dialog_ids.h"

#define STAR_SOUND_OBJ6_SPAWNED 0x78
#define STAR_SPIN_VS_STAR_FRAME 30
#define STAR_LAST_COIN_RECORD_LEVEL 0xe
#define STAR_SILVER_SOUND_BASE 0x19
#define STAR_COLLECT_SOUND_VS 0x4f
#define STAR_COLLECT_SOUND 0x22

#define STAR_EVENT_BIT_COLLECTING 0x1e
#define STAR_NUM_RED_COINS 8
#define STAR_NUM_VS_STARS 5
#define STAR_NUM_MARKER_SLOTS 12
#define STAR_NUM_FREE_MARKERS 5
#define STAR_AIM_FRAMES 50

#define STAR_SHADOW_ALPHA 15

#define STAR_PARAM_LOW_BITS_MASK 0x7f
#define STAR_PARAM_KIND8 0x7f
#define STAR_PARAM_KIND9 0x6f
#define STAR_FLAG_CHOICE_MASK 0xc00
#define STAR_FLAG_CHOICE_SHIFT 10
#define STAR_VS_APPEAR_FRAMES 20
#define STAR_VS_APPEAR_SCALE_STEP FX32_CONST(0.0625)
#define STAR_SWITCH_APPEAR_FRAMES 5
#define STAR_SWITCH_APPEAR_SCALE_STEP FX32_CONST(0.125)
#define STAR_APPEAR_START_OFFSET 11
#define STAR_APPEAR_END_OFFSET 10
#define STAR_DISAPPEAR_SCALE_STEP FX32_CONST(0.0625)
#define STAR_SLOPE_LIMIT_ANGLE_IDX 341
#define STAR_CLSN_RADIUS_STAR 160
#define STAR_CLSN_RADIUS_OTHER 100
#define STAR_CAM_PUSH_DISTANCE 1000
#define STAR_CAM_MAX_TRIES 0x14
#define STAR_CAM_TRY_DROP_FAR 0x10
#define STAR_CAM_TRY_DROP_NEAR 0xc
#define STAR_CAM_TRY_RISE_FAR 8
#define STAR_CAM_TRY_RISE_NEAR 4
#define STAR_CAM_TRY_YAW(r) (((r) & 3) << 14)
#define STAR_HIGH_MT_STAR_ENTRANCE 4
#define STAR_CAM_TRIES_PER_RING 4
#define STAR_CAM_TRY_MASK 0xff
#define STAR_NUM_COURSE_STARS 8
#define STAR_ID_UNRECORDED 8
#define STAR_ID_SNOW_SLIDER_SHORT_ARC 3
#define STAR_ID_KIND9 6
#define STAR_TALK_COLLECT_LEVEL 1
#define STAR_TALK_VS_OR_MARKER 2
#define STAR_TALK_UNRECORDED 3
#define STAR_COLLECT_VOLUME 0x14
#define STAR_SOUND_OBJ_COLLECT 4
#define STAR_SOUND_OBJ_AMBIENT 6
#define STAR_SOUND_MODE_STOP_COUNTER 1
#define STAR_SOUND_MODE_DESTROY 2
#define STAR_BASE_PARAM_PLAIN 0x40
#define STAR_BASE_PARAM_VS_OR_SILVER 0x50
#define STAR_BASE_PARAM_STAY_HIDDEN 0x20
#define STAR_PARAM_COIN_STAR 0x20
#define STAR_PARAM_NO_MARKER 0x40
#define STAR_MFLAGS_YOSHI_MOUTH 0xe0000
#define STAR_HEAL_AMOUNT 0x880
#define STAR_KIND_BIT_HOLD 2
#define STAR_ANSWER_YES 1
#define STAR_ANSWER_NO 2
#define STAR_CHOICE_MASK 3
#define STAR_PROMPT_KIND9_TALK_STATE 0x11
#define STAR_VS_FOURTH_STAR_FRAME 1
#define STAR_VS_NORMAL_STAR_FRAME 5
#define STAR_POSE_FIRST_FRAME 2
#define STAR_COLLECT_MSG_FIRST_STAR 0x186
#define STAR_COLLECT_MSG_LEVEL 0x187
#define STAR_NUM_COIN_RECORD_MASK 0xff
#define STAR_CENTER_LIFT_SCALE 13
#define STAR_CENTER_OFFSET_SHIFT 3
#define STAR_FLOOR_CLASS_SLIDE 5
#define STAR_NUMBER_DELAY_FRAMES 0x15

#define SAVE_STEP_WAIT_ANSWER 2
#define SAVE_STEP_WAIT_SAVED 3
#define SAVE_STEP_STAR_COUNT 4
#define SAVE_STEP_WAIT_COUNT_CLOSED 5
#define SAVE_STEP_FINISH 6

#define STAR_CAM_SEQ_FLY_START 0
#define STAR_CAM_SEQ_FLY 1
#define STAR_CAM_SEQ_APPEAR_START 0x64
#define STAR_CAM_SEQ_APPEAR 0x65
#define STAR_CAM_SEQ_APPEAR_WAIT 0x1b6
#define STAR_CAM_SEQ_LAND_WAIT 0x1d6
#define STAR_CAM_SEQ_RESTORE 0x1f4
#define STAR_CAM_SEQ_END 0x1f5
#define STAR_CAM_SEQ_NONE 0xffff

#define STAR_MARKER_AUTO 0
#define STAR_MARKER_SILVER 1
#define STAR_MARKER_POWER 2
#define STAR_MARKER_COLLECTED 3

#define STAR_PARAM_ID_MASK 0xf

#define SOUND_OBJ6_IDLE 0xff

#define MFLAG_YOSHI_MOUTH_B 0x40000

typedef void (daStar_c::*StateHandler)();

extern AnimFile gPowerStarGetAnimationFile;

enum {
    ACTOR_ICE_BLOCK_LL   = 0x12,
    ACTOR_CAMERA_MARKER  = 0xb1,
    ACTOR_STAR           = 0xb2,
    ACTOR_SILVER_STAR    = 0xb3,
    ACTOR_STAR_MARKER    = 0xb4
};

enum { CUTSCENE_FLAG = ACTOR_UPDATE_MASK_STAR_CUTSCENE };

extern "C" {
}

extern "C" void DeathTable_ClearBit(int);
extern "C" void ShowVsNewStarBanner(void);

extern void UnloadSilverStarAndNumber(void);
extern "C" {
extern AnimFile gPowerStarOpenAnimationFile;
extern unsigned int gNextActorUpdateMask;
extern ModelFile gSilverNumberModelFile;
extern signed char gNumStageStars[];
}

extern signed char NumRedCoins(void);
extern "C" {
extern unsigned char gGameMode;
}

static inline int IsVsMode(void) {
    return gGameMode == GAME_MODE_VS;
}

static inline int IsSilverStar(dActor_c *actor) {
    return actor->actorID == ACTOR_SILVER_STAR;
}

extern void dBgCh_Actr_SetActorPos(dBgCh_Actr *o, const Vector3 *src);
extern "C" {
extern dCamera_c *gCamera;
}

extern unsigned char IsAreaShowing(int idx);
extern void PlayBank3SoundAtPosition(unsigned int a, const Vector3 *p);

extern int SurfaceInfo_TestFlag0x20(int *p);
extern "C" {
extern int gWaterHeight;
extern signed char gCurrentSublevel;
}

extern void SetStarMarker(int i, dActor_c *actor, int v2);
extern int IsStarCollectedInCurLevel(int starID);
extern "C" {
extern dActor_c *STAR_MARKERS[12];
extern u8 gNumVsStarsCollected;
extern unsigned char gCurrentEntranceId;
}

void GiveVsStars(int idx, int delta);
void CollectStarInCurLevel(int i);
extern "C" int SublevelToLevel(int i);
s16 NumCoins(void);
extern "C" {
extern u8 gCollectedStarId;
extern u8 gNewStarCollected;
extern s16 gNumCoins[];
extern u8 gMsgChoiceResult;
}

extern "C" s16 GetAngleToCamera(int i);
extern "C" {
extern u8 *gVsStarSpawnOrder;
}

extern "C" {
extern u8 gMsgBoxOpen;
extern s8 gNumStageStars[];
extern signed char gNumStageStars[];
}

extern "C" int NumVsStarsObtained(void);
extern "C" {
extern ModelFile gStarBoxModelFile;
extern ModelFile gStarBaseModelFile;
extern AnimFile gPowerStarSwimGetAnimationFile;
extern AnimFile gPowerStarWaitAnimationFile;
extern ModelFile gNumberModelFile;
extern int gStarClsnOffset[3];
extern StateHandler sPowerStarStates[];
extern u8 gCurrentStarId;
extern s32 gStageResourcesReady;
extern s32 gLevelMinY;
extern ModelFile gPowerStarModelFile;
extern ModelFile gSilverStarModelFile;
extern ModelFile gTransparentStarModelFile;
}

extern void LoadSilverStarAndNumber(void);

extern s32 IsStarCollected(s32 level, s32 idx);

#pragma defer_codegen off

daStar_c::~daStar_c()
{
}

#pragma defer_codegen on

daStar_c *daStar_c_classInit_STAR() {
    return new daStar_c();
}

daStar_c *daStar_c_classInit_SILVER_STAR() {
    return new daStar_c();
}

daStarBase_c *daStarBase_c_classInit() {
    return new daStarBase_c();
}

void *StarCamera_Spawn(void) {
    return new dActor_c;
}

s32 daStar_c::InitResources()
{
    s32 ret;
    s32 b;
    u32 p;
    u32 k;
    s32 kind;
    char *sp;
    Vector3 *q;
    Vector3 v;
    Vector3 v2;

    ret = 1;
    mStarFlags = 0;
    mSoundObjMode = 0;
    mCamSeq = STAR_CAM_SEQ_NONE;
    mSavedAreaId = mAreaId;
    mMarkerSlot = -1;
    mScale.x = FX32_ONE;
    mScale.y = FX32_ONE;
    mScale.z = FX32_ONE;
    mMarkerID = 0;
    mSoundObjID = 0;
    mParticle[3] = 0;
    mParticle[2] = mParticle[3];
    mParticle[1] = mParticle[2];
    mParticle[0] = mParticle[1];
    mAppearTimer = 0;
    mSeqTimer = 0;
    mSoundObj6State = SOUND_OBJ6_IDLE;
    mInitPos = mPos;
    mMusicTimer = 0;
    dExtFrameCtrl_c::LoadFile(gPowerStarGetAnimationFile);
    dExtFrameCtrl_c::LoadFile(gPowerStarSwimGetAnimationFile);
    dExtFrameCtrl_c::LoadFile(gPowerStarWaitAnimationFile);
    dExtFrameCtrl_c::LoadFile(gPowerStarOpenAnimationFile);

    b = (actorID == ACTOR_STAR);
    if (b != 0) {
        if (mAnmModel1.SetFile((BMD_File *)gPowerStarModelFile.filePtr, 1, 1) == 0 ||
            mAnmModel2.SetFile((BMD_File *)gTransparentStarModelFile.filePtr, 1, STAR_TRANSPARENT_STAR_POLYGON_ID) == 0)
            ret = 0;
    } else {
        LoadSilverStarAndNumber();
        if (mAnmModel1.SetFile((BMD_File *)gSilverStarModelFile.filePtr, 1, 1) == 0 ||
            mAnmModel2.SetFile((BMD_File *)gSilverStarModelFile.filePtr, 1, 1) == 0)
            ret = 0;
    }

    p = param1;
    k = p & STAR_PARAM_LOW_BITS_MASK;
    if (k == STAR_PARAM_KIND8) {
        InitKind8();
        return ret;
    }
    if (k == STAR_PARAM_KIND9) {
        InitKind9();
        return ret;
    }
    mKind = (p >> STAR_RAW_PARAM_SHIFT) & STAR_RAW_PARAM_MASK;

    b = (actorID == ACTOR_STAR);
    if (b != 0) {
        if (gCurrentStarId == (param1 & STAR_PARAM_ID_MASK) || SublevelToLevel(gCurrentSublevel) > COURSE_RAINBOW_CRUISE)
            mMarkerType = STAR_MARKER_POWER;
        else
            mMarkerType = STAR_MARKER_AUTO;
        if (mKind == KIND_6) {
            LoadSilverStarAndNumber();
            mFlags |= CUTSCENE_FLAG;
        }
    } else {
        mMarkerType = STAR_MARKER_SILVER;
    }

    mAnmModel1.SetAnim((BCA_File *)gPowerStarWaitAnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
    mAnmModel2.SetAnim((BCA_File *)gPowerStarWaitAnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
    if (mShadowModel.InitCylinder() == 0)
        return 0;

    v2.x = gStarClsnOffset[0];
    v2.y = gStarClsnOffset[1];
    v2.z = gStarClsnOffset[2];
    mdCc_c.Init(this, v2, FX32_CONST(100), FX32_CONST(150), DCC_CHAR_MOVEMENT | DCC_COLLECTABLE, DCC_YOSHI_TONGUE);
    mWithMeshClsn.Init(this, FX32_CONST(80), 0, 0, 0);
    mWithMeshClsn.SetLimMovFlag();
    mStarID = (u8)(param1 & STAR_PARAM_ID_MASK);
    if (mKind != KIND_7 && mKind != KIND_3)
        mStarFlags |= FLAG_VISIBLE;

    kind = mKind;
    if (kind == KIND_0 || (u32)(kind - KIND_5) <= KIND_7 - KIND_5) {
        mState = STATE_IDLE;
        if (mKind != KIND_6) {
            b = (actorID == ACTOR_SILVER_STAR);
            if (b != 0) {
                mVertAccel = -FX32_CONST(2);
                mTerminalVelocity = -FX32_CONST(40);
            }
        } else {
            v.x = mPos.x;
            v.y = mPos.y;
            v.z = mPos.z;
            v.y = v.y + FX32_CONST(10);
            sp = (char *)dActor_c::Spawn(ACTOR_STAR_MARKER, STAR_BASE_PARAM_PLAIN, v, 0, mSavedAreaId, -1);
            if (sp != 0) {
                mMarkerID = ((dActor_c *)sp)->uniqueID;
            } else {
                return 0;
            }
            if (NumVsStarsObtained() == STAR_NUM_VS_STARS) {
                mScale.x = FX32_ONE;
                mScale.y = FX32_ONE;
                mScale.z = FX32_ONE;
            } else {
                mScale.x = 0;
                mScale.y = 0;
                mScale.z = 0;
            }
        }
        if (mKind != KIND_0)
            mdCc_c.flags |= DCC_DISABLED;
    } else if (kind == KIND_1) {
        mState = STATE_BOUNCE;
        mSpeed.y = FX32_CONST(32);
        SetDefaultGravity();
        mStateTimer = STAR_INIT_RESOURCES_STATE_TIMER_FRAMES;
        mSparkleTimer = STAR_INIT_RESOURCES_SPARKLE_TIMER_FRAMES;
        mWithMeshClsn.StartDetectingWater();
    } else if (kind == KIND_2 || kind == KIND_4) {
        mState = STATE_LAUNCH;
        mdCc_c.flags |= DCC_DISABLED;
    } else {
        mState = STATE_WAIT_MARKER;
        mStarFlags |= FLAG_NO_PICKUP;
        mdCc_c.flags |= DCC_DISABLED;
        if (mMarkerType != STAR_MARKER_SILVER)
            mMarkerType = STAR_MARKER_POWER;
    }

    mHomeState = mState;
    mSafePos = mPos;
    q = &mSafePos;
    mHomePos = *q;
    mMinPosY = gLevelMinY;
    if (!mBits.visible)
        mdCc_c.flags |= DCC_DISABLED;

    if (mStarID < STAR_NUM_COURSE_STARS && mKind != KIND_5 && mKind != KIND_3 && !IsVsMode() &&
        IsStarCollectedInCurLevel(mStarID) != 0) {
        if (SublevelToLevel(gCurrentSublevel) == COURSE_CASTLE) {
            MarkForDestruction();
            return 0;
        }
        mStarFlags |= FLAG_COLLECTED_MODEL;
    }

    if (mKind == KIND_0 || mKind == KIND_5 || mKind == KIND_7 || mKind == KIND_1)
        MaybeAddStarMarker();
    ProbeGround();
    if (gStageResourcesReady == 0) {
        Event::ClearBit(STAR_EVENT_BIT_COLLECTING);
        Event::ClearBit(EVENT_COLLECTING_STAR);
        if (mKind != KIND_3) {
            if (IsVsMode() || IsSilverStar(this)) {
                sp = (char *)dActor_c::Spawn(ACTOR_STAR_MARKER, STAR_BASE_PARAM_VS_OR_SILVER, mPos, 0, mSavedAreaId, -1);
                if (sp != 0) {
                    mMarkerID = ((dActor_c *)sp)->uniqueID;
                } else {
                    return 0;
                }
            }
        }
    }

    sp = (char *)dActor_c::FindWithID(mMarkerID);
    if (sp != 0)
        ((daStarBase_c *)(sp))->LinkSilverStarAndStarMarker(this);
    if (gCurrentSublevel == SUBLEVEL_KAIZOKU_IRIE && mStarID == 7) {
        if (IsStarCollected(SublevelToLevel(SUBLEVEL_KAIZOKU_IRIE), 1) == 0 || gCurrentStarId == 1) {
            MarkForDestruction();
            return ret;
        }
    }
    if (gCurrentSublevel == SUBLEVEL_BATTAN_KING_MAP && mStarID == 2) {
        if (gCurrentStarId == 1 || IsStarCollectedInCurLevel(1) == 0) {
            MarkForDestruction();
            return 0;
        }
    }
    if (GetBitInDeathTable() != 0 && mStarID == 1 && gCurrentSublevel == SUBLEVEL_EX_L_MAP) {
        KillAndTrackInDeathTable();
        sp = (char *)dActor_c::FindWithID(mMarkerID);
        if (sp != 0)
            ((daStarBase_c *)(sp))->LinkSilverStarAndStarMarker(0);
    }
    return ret;
}

int daStarBase_c::InitResources()
{
    Vector3 pos;
    Vector3 v0;
    Vector3 v4;
    Vector3 v5;
    u32 raw;
    u8 kind;
    int r3;

    raw = (param1 >> STAR_RAW_PARAM_SHIFT) & STAR_RAW_PARAM_MASK;
    kind = (u8)raw;
    mFlags = 0;
    v0.x = 0;
    v0.y = -FX32_CONST(80);
    v0.z = 0;
    mdCcAcPos_c.Init(this, v0, FX32_CONST(80), FX32_CONST(160), DCC_CHAR_MOVEMENT | DCC_COLLECTABLE, DCC_YOSHI_TONGUE);
    dBgCh_Gnd ground;
    ground.StartDetectingWater();

    {
        s32 pyb = mPos.y;
        s32 pz = mPos.z;
        s32 px = mPos.x;
        s32 pyy = pyb + FX32_CONST(30);
        pos.x = px;
        pos.y = pyy;
        pos.z = pz;
    }
    ground.SetObjAndPos(pos, this);
    if (ground.DetectClsn() != 0)
        mGroundY = ground.clsnY;

    r3 = 0;
    mStarID = (u8)(param1 & STAR_PARAM_ID_MASK);
    mState = 0;

    if (kind == daStar_c::KIND_6) {
        void *sp;
        sp = dActor_c::Spawn(ACTOR_STAR, mStarID | STAR_PARAM_COIN_STAR | STAR_PARAM_NO_MARKER, mPos, 0, mAreaId, -1);
        if (sp != 0) {
            ((daStar_c *)sp)->mBits.switchStar = 1;
        }
        mModel.SetFile(dExtSimpleModel_c::LoadFile(gStarBaseModelFile), 1, STAR_BASE_POLYGON_ID);
        return 0;
    }

    if (kind == daStar_c::KIND_4) {
        mState = daStar_c::STATE_FLY_TO_MARKER;
        mBits.visible = 1;
        v4.x = 0;
        v4.y = -FX32_CONST(80);
        v4.z = 0;
        mdCcAcPos_c.Init(this, v4, FX32_CONST(80), FX32_CONST(160), DCC_CHAR_PROJECTILE | DCC_COLLECTABLE, 0);
        mAppearTimer = 0;
    } else if (kind == daStar_c::KIND_5) {
        mState = daStar_c::STATE_LAND;
        v5.x = 0;
        v5.y = -FX32_CONST(80);
        v5.z = 0;
        mdCcAcPos_c.Init(this, v5, FX32_CONST(80), FX32_CONST(160), DCC_DISABLED, 0);
    } else if (kind & 1) {
        mState = 1;
        if (kind & STAR_KIND_BIT_HOLD) {
            mBits.hold = 1;
        }
        mBits.refresh = 1;
    } else {
        mBits.visible = ((kind >> 1) & 1) ^ 1;
    }

    if (mState != 0) {
        dExtSimpleModel_c::LoadFile(gNumberModelFile);
        if (mModel.SetFile(dExtSimpleModel_c::LoadFile(gStarBoxModelFile), 1, STAR_BOX_POLYGON_ID) == 0) {
            return 0;
        }
    } else {
        if (mModel.SetFile(dExtSimpleModel_c::LoadFile(gStarBaseModelFile), 1, STAR_BASE_POLYGON_ID) == 0) {
            return 0;
        }
    }

    if (mShadowModel.InitCylinder() == 0) {
        return 0;
    }

    if (!mBits.visible) {
        mdCcAcPos_c.flags |= DCC_DISABLED;
    }
    r3 = 0;
    mSpawnPos.x = mPos.x;
    mSpawnPos.y = mPos.y;
    mSpawnPos.z = mPos.z;
    mLinkedStarID = r3;
    mLinkedStarDeathTableID = -1;
    mHitActor = 0;

    if (gGameMode == GAME_MODE_VS)
        r3 = 1;
    if (r3 == 0 && SublevelToLevel(gCurrentSublevel) == COURSE_CASTLE &&
        IsStarCollectedInCurLevel(mStarID) != 0) {
        MarkForDestruction();
        return 0;
    }
    if (GetBitInDeathTable() != 0) {
        MarkForDestruction();
        return 0;
    }
    return 1;
}

int daStar_c::Behavior()
{
    CheckIceBlock();
    mCenter.x = 0;
    mCenter.y = 0;
    mCenter.z = 0;

    if (UpdateYoshiEat(mWithMeshClsn) != 0) {
        int state = mState;
        if (state >= STATE_COLLECT_BEGIN && state <= STATE_COLLECT_TALK && mEatingPlayer != 0) {
            mEatingPlayer->ClearMouthObject();
            mEatingPlayer = 0;
            mFlags &= ~STAR_MFLAGS_YOSHI_MOUTH;
            UpdateModelMatrix();
            mdCc_c.Clear();
            return 1;
        }
        if ((gNextActorUpdateMask & CUTSCENE_FLAG) != 0) {
            if ((int)((mFlags & CUTSCENE_FLAG) != 0) != 0) {
                dActor_c *p = mEatingPlayer;
                if (p != 0)
                    p->mFlags |= CUTSCENE_FLAG;
            }
        }
        UpdateModelMatrix();
        mdCc_c.Clear();
        return 1;
    }

    mEatingPlayer = 0;
    StepCameraCutscene();
    (this->*sPowerStarStates[mState])();
    UpdatePos(0);
    UpdateModelMatrix();
    mdCc_c.Clear();
    {
        Vector3 v;
        v.x = gStarClsnOffset[0];
        v.y = gStarClsnOffset[1];
        v.z = gStarClsnOffset[2];
        mdCc_c.SetPosRelativeToActor(v);
    }
    if (mInIceBlock == 0)
        mdCc_c.Update();
    UpdateSilverTrailEffect();
    return 1;
}

int daStarBase_c::Behavior()
{
    if (mBits.refresh) {
        if (mStarID == gVsStarSpawnOrder[gNumVsStarsCollected]) {
            mAppearTimer = 0;
            if (!mBits.hold) {
                mBits.visible = 1;
                mdCcAcPos_c.flags &= ~DCC_DISABLED;
            }
        } else {
            mAppearTimer = STAR_BEHAVIOR_APPEAR_TIMER_FRAMES;
        }
        mBits.refresh = 0;
    }
    if (mState != 0) {
        if (mAppearTimer != 0) {
            if (!mBits.visible) {
                if (mStarID == gVsStarSpawnOrder[gNumVsStarsCollected]) {
                    mAppearTimer -= 1;
                    if (mAppearTimer == 0) {
                        if (!mBits.hold) {
                            mBits.visible = 1;
                            mdCcAcPos_c.flags &= ~DCC_DISABLED;
                        }
                    }
                }
            }
        }
        Matrix4x3_FromTranslation(&mModel.mat4x3, mPos.x >> 3, mPos.y >> 3, mPos.z >> 3);
    } else {
        mAngle.y += DEG(5.625);
        Matrix4x3_FromRotationY(&mModel.mat4x3, mAngle.y);
        mModel.mat4x3.t.x = mPos.x >> 3;
        mModel.mat4x3.t.y = mPos.y >> 3;
        mModel.mat4x3.t.z = mPos.z >> 3;
    }
    if (mBits.visible) {
        mShadowMtx = IDENTITY_MATRIX4X3;
        mShadowMtx.t.x = mPos.x >> 3;
        mShadowMtx.t.y = mPos.y >> 3;
        mShadowMtx.t.z = mPos.z >> 3;
        {
            int d = mPos.y - mGroundY;
            int rad = FX32_CONST(160);
            if (mState != 0)
                rad = FX32_CONST(200);
            this->DropShadowRadHeight(mShadowModel, mShadowMtx, rad, d + FX32_CONST(40), STAR_SHADOW_ALPHA);
        }
    }
    if (mState != 0) {
        if (mBits.visible) {
            if (mState != daStar_c::STATE_FLY_TO_MARKER && mdCcAcPos_c.otherOwner != 0) {
                dActor_c *a = dActor_c::FindWithID(mdCcAcPos_c.otherOwner);
                if (a != 0) {
                    if ((mdCcAcPos_c.hitFlags & (DCC_YOSHI_TONGUE | DCC_PLAYER)) != 0) {
                        mHitActor = a;
                        Collect();
                        return 1;
                    }
                }
            }
            mdCcAcPos_c.Clear();
            mdCcAcPos_c.Update();
        }
    }
    return 1;
}

int daStar_c::Render()
{
    int locked;
    if (mScale.x == 0 || (locked = (mFlags & MFLAG_YOSHI_MOUTH_B) != 0) || !mBits.visible)
        return 1;
    else {
        if (!mBits.collectedModel)
            mAnmModel1.Render(&mScale);
        else
            mAnmModel2.Render(&mScale);
        return 1;
    }
}

int daStarBase_c::Render()
{
    if (mBits.visible)
        mModel.Render(0);
    return 1;
}

static inline int IsActorID(dActor_c *actor, int id) {
    return actor->actorID == id;
}

int daStar_c::CleanupResources()
{
    if (IsActorID(this, ACTOR_STAR)) {
        int v = mKind;
        if (v != KIND_8) {
            if (v == KIND_6)
                UnloadSilverStarAndNumber();
            UntrackStar(mMarkerSlot);
        }
    } else {
        UntrackStar(mMarkerSlot);
        UnloadSilverStarAndNumber();
    }
    gPowerStarGetAnimationFile.Release();
    gPowerStarSwimGetAnimationFile.Release();
    gPowerStarWaitAnimationFile.Release();
    gPowerStarOpenAnimationFile.Release();
    return 1;
}

int daStarBase_c::CleanupResources()
{
    if (mState != 0) {
        gStarBoxModelFile.Release();
        gNumberModelFile.Release();
    } else {
        gStarBaseModelFile.Release();
    }
    return 1;
}

void daStarBase_c::OnPendingDestroy()
{
    dActor_c *star = dActor_c::FindWithID(mLinkedStarID);
    if (star == 0) return;
    if (star->mDeathTableID >= 0) return;
    DeathTable_ClearBit(mLinkedStarDeathTableID);
}

void daStar_c::StateLaunch() {
    dActor_c *other;
    s32 area;
    struct Vector3 *op;
    struct Vector3 v0;
    struct Vector3 v1;
    struct Vector3 v2;
    struct Vector3 v3;

    if (mStarID != 0) {
        FindMarker();
        if (mMarkerID == 0) {
            MarkForDestruction();
            return;
        }
    }
    mFlags |= CUTSCENE_FLAG;
    gNextActorUpdateMask |= CUTSCENE_FLAG;
    mCamSeq = 0;
    PlayBank3SoundAtPosition(NCS_SE_SCT_STAR_FINISH, &mCamSpacePos);
    mSpeed.y = FX32_CONST(32);
    SetDefaultGravity();
    other = dActor_c::FindWithID(mMarkerID);
    if (mKind == KIND_4) {
        if (other == 0 || Vec3_HorzDist(&mPos, &other->mPos) == 0) {
            mSpeed.y = FX32_CONST(24);
            mState = STATE_LAND;
        } else {
            mState = STATE_FLY_TO_MARKER;
            op = &other->mPos;
            v0.x = op->x;
            v0.y = op->y;
            v0.z = op->z;
            v0.y = v0.y + FX32_CONST(200);
            area = gCurrentSublevel;
            if (area == SUBLEVEL_DESERT_PY) {
                v1.x = v0.x;
                v1.y = v0.y;
                v1.z = v0.z;
                AimArcTo(&v1, FX32_CONST(100));
            } else if (area == SUBLEVEL_SNOW_SLIDER && mStarID == STAR_ID_SNOW_SLIDER_SHORT_ARC) {
                v2.x = v0.x;
                v2.y = v0.y;
                v2.z = v0.z;
                AimArcTo(&v2, FX32_CONST(70));
            } else {
                v3.x = v0.x;
                v3.y = v0.y;
                v3.z = v0.z;
                AimArcTo(&v3, FX32_CONST(400));
            }
        }
    } else {
        mState = STATE_RISE;
    }
    MaybeAddStarMarker();
    SpawnSoundObj6();
    ProbeGround();
}

void daStar_c::StateRise() {
    if (mSpeed.y <= -FX32_CONST(32)) {
        dActor_c *other = dActor_c::FindWithID(mMarkerID);
        if (other == 0 || Vec3_HorzDist(&mPos, &other->mPos) == 0) {
            mSpeed.y = FX32_CONST(24);
            mState = STATE_LAND;
        } else {
            Vector3 *pp = &other->mPos;
            Vector3 v;
            int yv;
            v.x = pp->x;
            yv = pp->y;
            v.y = yv;
            v.z = pp->z;
            v.y = yv + FX32_CONST(200);

            Vector3 w = v;
            AimArcTo(&w, FX32_CONST(400));
            mState = STATE_FLY_TO_MARKER;
        }
    }
    UpdateTrailEffect();
    SpawnSoundObj6();
    ProbeGround();
}

void daStar_c::StateFlyToMarker() {
    dActor_c *o = dActor_c::FindWithID(mMarkerID);
    if (o == 0) { MarkForDestruction(); return; }
    if (Vec3_HorzDist(&mPos, &o->mPos) < mHorzSpeed) {
        int *src = &o->mPos.x;
        mPos.x = src[0];
        mPos.y = src[1];
        mPos.z = src[2];
        mPos.y += FX32_CONST(200);
        mHorzSpeed = 0;
        mSpeed.y = FX32_CONST(24);
        if (gCurrentSublevel == SUBLEVEL_SNOW_SLIDER && mStarID == STAR_ID_SNOW_SLIDER_SHORT_ARC)
            mSpeed.y = FX32_CONST(16);
        else
            mSpeed.y = FX32_CONST(24);
        SetDefaultGravity();
        mState = STATE_LAND;
    }
    UpdateTrailEffect();
    SpawnSoundObj6();
    ProbeGround();
}

void daStar_c::StateLand() {
    if (mSpeed.y <= -FX32_CONST(24)) {
        StopMotion();
        mdCc_c.flags &= ~DCC_DISABLED;
    } else {
        if (mVertAccel == 0) {
            mState = STATE_IDLE;
            mCamSeq = STAR_CAM_SEQ_LAND_WAIT;
        } else {
            SpawnSoundObj6();
        }
    }
    UpdateTrailEffect();
    ProbeGround();
}

void daStar_c::StateIdle() {
    int spd;
    int spd2;
    int en;
    int lim;
    int step;

    if (mKind == KIND_6) {
        en = 0;
        if (!mBits.switchStar && NumVsStarsObtained() == STAR_NUM_VS_STARS) {
            lim = STAR_VS_APPEAR_FRAMES;
            step = STAR_VS_APPEAR_SCALE_STEP;
            en = 1;
        } else {
            if (mBits.switchStar != 0 && mBits.switchOn != 0) {
                lim = STAR_SWITCH_APPEAR_FRAMES;
                step = STAR_SWITCH_APPEAR_SCALE_STEP;
                en = 1;
            }
        }
        if (en != 0) {
            if (mScale.x != FX32_ONE && (gNextActorUpdateMask & CUTSCENE_FLAG) == 0) {
                mFlags |= CUTSCENE_FLAG;
                gNextActorUpdateMask |= CUTSCENE_FLAG;
            } else if (mScale.x == FX32_ONE) {
                mAppearTimer = lim + STAR_APPEAR_START_OFFSET;
                mBits.appeared = 1;
                AddStarMarker();
                mdCc_c.flags &= ~DCC_DISABLED;
            }
            if (mAppearTimer < (unsigned int)lim) {
                mAppearTimer += 1;
                if (mAppearTimer == lim) {
                    if (mCamSeq == STAR_CAM_SEQ_NONE)
                        mCamSeq = STAR_CAM_SEQ_APPEAR_START;
                }
            } else if (mScale.x != FX32_ONE) {
                spd = mScale.x;
                if (mAppearTimer >= lim + STAR_APPEAR_END_OFFSET) {
                    if (ApproachLinear(spd, FX32_ONE, step) != 0) {
                        AddStarMarker();
                        mdCc_c.flags &= ~DCC_DISABLED;
                    }
                } else {
                    mAppearTimer += 1;
                }
                {
                    int v = spd;
                    mScale.x = v;
                    mScale.y = v;
                    mScale.z = v;
                }
            } else {
                if (!mBits.switchStar)
                    mAppearTimer = STAR_STATE_IDLE_APPEAR_TIMER_FRAMES;
                else
                    mAppearTimer = 0;
            }
            if (mAppearTimer >= lim + STAR_APPEAR_END_OFFSET &&
                !mBits.appeared) {
                mBits.appeared = 1;
                Sound_PlayBank2_2D(NCS_SE_SYS_STAR_APPEAR);
            }
            mStateTimer = 0;
        } else {
            mdCc_c.flags |= DCC_DISABLED;
            if (mAppearTimer != 0) {
                mAppearTimer -= 1;
            } else if (mScale.x != 0) {
                int step2;
                if (mStateTimer == 0)
                    Sound_PlayBank2_2D(NCS_SE_SYS_STAR_DISAPPEAR);
                spd2 = mScale.x;
                if (mStateTimer <= STAR_STATE_IDLE_STATE_TIMER_FRAMES_LIMIT) {
                    mStateTimer += 1;
                    step2 = 0;
                } else {
                    step2 = STAR_DISAPPEAR_SCALE_STEP;
                }
                if (ApproachLinear(spd2, 0, step2) != 0) {
                    mBits.appeared = 0;
                    UntrackStar(mMarkerSlot);
                }
                {
                    int v2 = spd2;
                    mScale.x = v2;
                    mScale.y = v2;
                    mScale.z = v2;
                }
                if ((gNextActorUpdateMask & CUTSCENE_FLAG) == 0) {
                    mFlags |= CUTSCENE_FLAG;
                    gNextActorUpdateMask |= CUTSCENE_FLAG;
                    mCamSeq = STAR_CAM_SEQ_APPEAR_START;
                }
            }
        }
    } else {
        int t = actorID;
        t = t == ACTOR_SILVER_STAR;
        if (t != false) {
            if (mPos.y <= mHomePos.y) {
                mPos.y = mHomePos.y;
                mSpeed.y = FX32_CONST(16);
            }
        } else {
            RearmSoundObj6();
        }
    }
    CheckPickup();
}

void daStar_c::StateTouched() {
    Collect(mPlayer);
}

int daStar_c::PickCollectSoundID() {
    if (IsActorID(this, ACTOR_SILVER_STAR)) {
        unsigned char idx = mPlayer->mPlayerNo;
        mSoundObjSoundID = gNumStageStars[idx] + STAR_SILVER_SOUND_BASE;
    } else {
        if (IsVsMode())
            mSoundObjSoundID = STAR_COLLECT_SOUND_VS;
        else mSoundObjSoundID = STAR_COLLECT_SOUND;
    }
    return mSoundObjSoundID;
}

void daStar_c::StateCollectBegin() {
    daPly_c *common;
    u8 state;

    common = mPlayer;
    state = PickTalkState();

    if (common->IsInNoControlKind(state)) {
        if ((int)state == STAR_TALK_COLLECT_LEVEL || (int)state == STAR_TALK_VS_OR_MARKER) {
            SpawnCollectSoundObj(STAR_COLLECT_VOLUME);
            mSoundObjMode = STAR_SOUND_MODE_STOP_COUNTER;
        } else if (state != STAR_TALK_UNRECORDED) {
            SpawnCollectSoundObj(0);
            mSoundObjMode = STAR_SOUND_MODE_DESTROY;
        }

        mState = STATE_COLLECT_HOLD;
        mBits.collectedModel = 0;
        mBits.visible = 1;
        mSeqTimer = 0;

        {
            Vector3 *src = &mPlayer->mPos;

            Vector3 *cache = &mHomePos;
            mHomePos.x = src->x;
            mHomePos.y = src->y;
            mHomePos.z = src->z;
            mPos.x = cache->x;
            mPos.y = cache->y;
            mPos.z = cache->z;
            mPos.y += FX32_CONST(30);
        }

        mPrevAngle.y = mPlayer->mAngle.y;
        mAngle.x = 0;

        if (common->mIsMega != 0) {
            mScale.x = FX32_CONST(3);
            mScale.y = FX32_CONST(3);
            mScale.z = FX32_CONST(3);
        } else {
            mScale.x = FX32_ONE;
            mScale.y = FX32_ONE;
            mScale.z = FX32_ONE;
        }

        StopMotion();

        if (common->mIsUnderwater != 0) {
            mAnmModel1.SetAnim((BCA_File *)gPowerStarSwimGetAnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
        } else {
            mAnmModel1.SetAnim((BCA_File *)gPowerStarGetAnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
        }

        {
            mBits.noSpin = 1;
            mShadowModel.~dExtShadowModel_c();
        }

        if (mKind == KIND_9) {
            Sound::ChangeMusicVolume(0, FX32_CONST(127));
        }
    } else {
        if ((common)->IsStateNoControl() != 0) {
            int *s = &mPlayer->mPos.x;
            mPos.x = s[0];
            mPos.y = s[1];
            mPos.z = s[2];
            mPos.y += FX32_CONST(200);
        } else {
            if (IsVsMode()) {
                unsigned char idx = common->mPlayerNo;
                if (gNumStageStars[idx] != 0) {
                    GiveVsStars(idx, -1);
                }
            }
            mState = STATE_BOUNCE;
            mSpeed.y = FX32_CONST(32);
            mHorzSpeed = FX32_CONST(12);
            SetDefaultGravity();
            mdCc_c.flags &= ~DCC_DISABLED;
        }
    }

    mParticle[1] = 0;
    mParticle[0] = mParticle[1];
}

void daStar_c::StateCollectHold() {
    int *s = &mPlayer->mPos.x;
    mPos.x = s[0];
    mPos.y = s[1];
    mPos.z = s[2];
    mPrevAngle.y = mPlayer->mAngle.y;
    mState = STATE_COLLECT_TALK;
    mSeqTimer = 0;
    mTalkStep = 0;
    mAnmModel1.Advance();
    SpawnCollectEffects();
    if (mKind == KIND_9) {
        Sound::ChangeMusicVolume(0, FX32_CONST(127));
    }
    ++mMusicTimer;
}

void daStar_c::StateCollectTalk() {
    u32 r2v;
    u32 b2;
    bool st;
    int *src;
    u8 st2;

    src = &mPlayer->mPos.x;
    mPos.x = src[0];
    mPos.y = src[1];
    mPos.z = src[2];
    mPrevAngle.y = mPlayer->mAngle.y;
    if (mKind == KIND_9) {
        if (mMusicTimer < STAR_STATE_COLLECT_TALK_MUSIC_TIMER_FRAMES_LIMIT) {
            Sound::ChangeMusicVolume(0, FX32_CONST(127));
            mMusicTimer++;
        } else {
            Sound::ChangeMusicVolume(SOUND_VOLUME_HALF, FX32_CONST(12.7));
        }
    }
    if (mAnmModel1.Finished() != 0) {
        mSeqTimer++;
    } else {
        EmptyCollectTalkStep();
    }
    r2v = gGameMode == GAME_MODE_VS;
    if (r2v != false || (b2 = (actorID == ACTOR_SILVER_STAR)) != 0) {
        u32 isSilver;
        u16 mode;
        isSilver = actorID;
        isSilver = isSilver == ACTOR_SILVER_STAR;
        if (isSilver != false)
            st = 1;
        else
            st = 0;
        mode = mSeqTimer;
        if (mode == STAR_VS_FOURTH_STAR_FRAME && r2v == 0) {
            int idx = mPlayer->mPlayerNo;
            if (gNumStageStars[idx] == STAR_NUM_VS_STARS - 1) {
                GiveVsStars(idx, 1);
                Vector3 t1 = this->ComputeStarCenter();
                SpawnNumber(t1, STAR_NUM_VS_STARS, st, 0, mPlayer);
                FinishCollection();
            }
        } else if (mode == STAR_VS_NORMAL_STAR_FRAME) {
            int idx2 = mPlayer->mPlayerNo;
            if (!(gNumStageStars[idx2] == STAR_NUM_VS_STARS && r2v == false)) {
                if (r2v == false)
                    GiveVsStars(idx2, 1);
                Vector3 t2 = this->ComputeStarCenter();
                SpawnNumber(t2, gNumStageStars[mPlayer->mPlayerNo], st, 0, mPlayer);
                FinishCollection();
            }
        }
    } else {
        if (mKind == KIND_9) {
            st2 = STAR_PROMPT_KIND9_TALK_STATE;
LA:
        if (mBits.answer == 0) {
            u16 *starFlags = &mStarFlags;
            *starFlags = (*starFlags & ~STAR_FLAG_CHOICE_MASK) | ((gMsgChoiceResult & STAR_CHOICE_MASK) << STAR_FLAG_CHOICE_SHIFT);
            {
                u32 b3 = mBits.answer;
                if (b3 == STAR_ANSWER_YES) {
                    Sound_PlayBank2_2D(NCS_SE_SYS_CLEAR_SAVE);
                } else if (b3 != STAR_ANSWER_NO) {
                    mBits.answer = 0;
                } else {
                    Sound_PlayBank2_2D(NCS_SE_SYS_KEY_BACK);
                }
            }
        }
        mSeqTimer = STAR_STATE_COLLECT_TALK_SEQ_TIMER_FRAMES;
        if (mPlayer->IsInNoControlKind(st2) == 0) {
            mTalkStep = SAVE_STEP_WAIT_ANSWER;
            mState = STATE_SAVE_MESSAGE;
            mSeqTimer = 0;
            mPlayer->mFlags &= ~CUTSCENE_FLAG;
            KuppaScript::End();
        }
        mAnmModel1.Advance();
        SpawnCollectEffects();
        return;
        }
        if (mStarID == 0 || IsCollectTalkLevel() != 0) {
            st2 = 1;
            goto LA;
        }
        if (mHomeState == STATE_WAIT_MARKER || mStarID == STAR_ID_UNRECORDED)
            FinishCollection();
    }
    mAnmModel1.Advance();
    SpawnCollectEffects();
}

void daStar_c::StateSaveMessage() {
    if (mKind == KIND_9) {
        if (mMusicTimer < STAR_STATE_SAVE_MESSAGE_MUSIC_TIMER_FRAMES_LIMIT) {
            Sound::ChangeMusicVolume(0, FX32_CONST(127));
            mMusicTimer++;
        } else {
            Sound::ChangeMusicVolume(SOUND_VOLUME_HALF, FX32_CONST(12.7));
        }
    }
    mPrevAngle.y = mPlayer->mAngle.y;
    switch (mTalkStep) {
    case SAVE_STEP_WAIT_ANSWER:
        if (mPlayer->GetTalkState() == PLAYER_TALK_NONE) {
            u32 t = mBits.answer;
            if (t == STAR_ANSWER_YES) {
                Message::DisplaySaving(MSG_SAVING);
                mTalkStep++;
                mPlayer->mStateFlags |= PLAYER_SF_HELD_BY_MESSAGE;
            } else if (t == STAR_ANSWER_NO) {
                mTalkStep += SAVE_STEP_STAR_COUNT - SAVE_STEP_WAIT_ANSWER;
                Message::EndTalk();
            }
        }
        break;
    case SAVE_STEP_WAIT_SAVED:
        if (gMsgBoxOpen == 0) {
            mTalkStep++;
        }
        break;
    case SAVE_STEP_STAR_COUNT:
        if (mPlayer->ShowStarCountMessage() != 0) {
            mTalkStep++;
        } else {
            mTalkStep += SAVE_STEP_FINISH - SAVE_STEP_STAR_COUNT;
        }
        break;
    case SAVE_STEP_WAIT_COUNT_CLOSED:
        if (gMsgBoxOpen == 0) {
            Message::EndTalk();
            mTalkStep++;
        }
        break;
    case SAVE_STEP_FINISH:
        mPlayer->mStateFlags &= ~PLAYER_SF_HELD_BY_MESSAGE;
        mBits.visible = 0;
        FinishCollection();
        break;
    }
}

void daStar_c::StateBounce() {
    CheckBounds();
    mPrevPos.y = mPos.y;
    UpdateWMClsn(mWithMeshClsn, 2);
    if (mWithMeshClsn.IsOnWall()) {
        mPrevAngle.y = ReflectAngle(mWallNormal.x, mWallNormal.z, mPrevAngle.y);
    }
    UpdateWater();
    if (mWithMeshClsn.JustHitGround()) {
        OnBounceLand();
    } else if (mWithMeshClsn.IsOnGround()) {
        mPrevAngle.y = ReflectAngle(mWallNormal.x, mWallNormal.z, mPrevAngle.y);
        if (mBits.water == WATER_IN)
            mSpeed.y = FX32_CONST(14);
        else
            mSpeed.y = FX32_CONST(23);
    }
    if (mStateTimer == 0) {
        if (!mBits.noPickup)
            CheckPickup();
    } else {
        mStateTimer--;
    }
    ProbeGround();
    UpdateSparkleEffect();
}

void daStar_c::StateWaitMarker() {
    daStarBase_c *actor;

    actor = (daStarBase_c *)dActor_c::FindWithID(mMarkerID);
    if (actor == 0) {
        FindMarker();
        return;
    }
    if (actor == 0) return;

    if (!mBits.visible) {
        if (mStarID != gVsStarSpawnOrder[gNumVsStarsCollected])
            return;
        if (actor->mAppearTimer != 0) return;

        mBits.visible = 1;
        MaybeAddStarMarker();
        PlayBank3SoundAtPosition(NCS_SE_SCT_STAR_APPEAR, &mCamSpacePos);
        return;
    }

    if (!actor->mBits.hold) return;

    mBits.noPickup = 0;
    mStateTimer = STAR_STATE_WAIT_MARKER_STATE_TIMER_FRAMES;
    mState = STATE_BOUNCE;
    mSpeed.y = FX32_CONST(32);
    SetDefaultGravity();

    mdCc_c.flags &= ~DCC_DISABLED;

    {
        daPly_c *player = static_cast<daPly_c *>(actor->mHitActor);
        if (!IsVsMode() || player == 0)
            return;

        mBits.noPickup = 1;
        mHorzSpeed = FX32_CONST(12);
        mPrevAngle.y = GetAngleToCamera(player->mPlayerNo) + DEG(180);
    }
}

void daStar_c::StatePlayAndEnd() {
    mAnmModel1.Advance();
    SpawnPoseEffects();
    if (!mAnmModel1.Finished())
        return;
    MarkForDestruction();
}

void daStar_c::StateSpinAndEnd() {
    char *p;
    int *src;
    unsigned short t;

    mSeqTimer += 1;
    mAngle.y += DEG(11.25);
    t = mSeqTimer;
    if (t >= STAR_SPIN_VS_STAR_FRAME) {
        if (t == STAR_SPIN_VS_STAR_FRAME) {
            GiveVsStars(mPlayer->mPlayerNo, 1);
            Vector3 center = this->ComputeStarCenter();
            p = (char *)mPlayer;
            SpawnNumber(center, gNumStageStars[mPlayer->mPlayerNo], 1, 0, (dActor_c *)p);
            UntrackStar(mMarkerSlot);
        }
        mBits.visible = 0;
        if (mSeqTimer < STAR_STATE_SPIN_AND_END_SEQ_TIMER_FRAMES_LIMIT)
            return;
        StopCollectSoundObj();
        if (IsVsMode()) {
            MarkForDestruction();
        } else {
            KillAndTrackInDeathTable();
        }
    } else {
        src = &mPlayer->mPos.x;
        mPos.x = src[0];
        mPos.y = src[1];
        mPos.z = src[2];
        mPos.y += FX32_CONST(260);
        SpawnCollectEffects();
    }
}

int daStar_c::IsCollectTalkLevel() {
    int lv = SublevelToLevel(gCurrentSublevel);
    if (lv == COURSE_KOOPA1 || lv == COURSE_KOOPA2 || lv == COURSE_KOOPA3 || lv == COURSE_EX_MARIO ||
        lv == COURSE_EX_LUIGI || lv == COURSE_EX_WARIO || lv == COURSE_CASTLE)
        return STAR_TALK_COLLECT_LEVEL;
    return 0;
}

void daStar_c::FindMarker() {
    daStarBase_c *found;
    if (dActor_c::FindWithID(mMarkerID))
        return;
    found = 0;
    for (;;) {
        found = (daStarBase_c *)dActor_c::FindWithActorID(ACTOR_STAR_MARKER, found);
        if (!found)
            return;
        if (mStarID == found->mStarID) {
            int v444 = mHomeState;
            if (v444 == STATE_WAIT_MARKER && found->mState)
                break;
            if (v444 == STATE_WAIT_MARKER)
                continue;
            if (!found->mState)
                break;
        }
    }
    mMarkerID = found->uniqueID;
    found->LinkSilverStarAndStarMarker(this);
}

void daStar_c::AimArcTo(Vector3 *p, int n) {
    int dy = p->y - mPos.y;
    if (dy < 0)
        dy = -dy;
    {
        int s0 = cstd::sqrt(n);
        int s1 = cstd::sqrt(n + dy);
        int s2 = cstd::sqrt(n);
        dy = (s0 * STAR_AIM_FRAMES) / (s1 + s2);
    }
    {
        int left = -(n << 1);
        int den = dy * dy;
        n = STAR_AIM_FRAMES - dy;
        mVertAccel = left / den;
    }
    if (p->y >= mPos.y) {
        int v = mVertAccel;
        if (v < 0)
            v = -v;
        mSpeed.y = n * v;
    } else {
        int v = mVertAccel;
        if (v < 0)
            v = -v;
        mSpeed.y = (dy + 1) * v;
    }
    mTerminalVelocity = -FX32_CONST(50);
    mHorzSpeed = Vec3_HorzDist(&mPos, p) / STAR_AIM_FRAMES;
    mPrevAngle.y = Vec3_HorzAngle(&mPos, p);
}

void daStar_c::StopMotion() {
    mSpeed.y = 0;
    mVertAccel = 0;
    mTerminalVelocity = 0;
    mHorzSpeed = 0;
}

void daStar_c::SetDefaultGravity() {
    mVertAccel = -FX32_CONST(1.375);
    mTerminalVelocity = -FX32_CONST(32);
}

void daStar_c::CheckPickup() {
    void* o;
    daPly_c *b;
    int flags;
    unsigned int id;

    id = mdCc_c.otherOwner;
    if (id == 0) return;
    o = dActor_c::FindWithID(id);
    if (o == 0) return;
    b = (daPly_c *)o;

    flags = mdCc_c.hitFlags;
    if (flags & DCC_PLAYER) {
        if (b->mIsNoControl != 0) return;
        if (Event::GetBit(STAR_EVENT_BIT_COLLECTING) != 0)
            return;
        if (Collect(b) == 0)
            return;
        if (mKind != KIND_6) return;
        o = dActor_c::FindWithID(mMarkerID);
        if (o == 0)
            return;
        ((daStarBase_c *)o)->Collect();
    } else {
        if (flags & DCC_YOSHI_TONGUE) {
            if (b->mIsNoControl != 0) return;
            if (Event::GetBit(STAR_EVENT_BIT_COLLECTING) != 0)
                return;
            if (mKind != KIND_6) return;
            o = dActor_c::FindWithID(mMarkerID);
            if (o == 0)
                return;
            ((daStarBase_c *)o)->Collect();
        }
    }
}

int daStar_c::Collect(daPly_c *player) {
    void* found;
    int r5;
    u8 r4;
    int sb;

    mState = STATE_TOUCHED;
    found = dActor_c::FindWithID(mMarkerID);
    if (found) {
        ((daStarBase_c *)((char *)found))->LinkSilverStarAndStarMarker(0);
    }
    mPlayer = player;

    if (player->IsOnShell() != 0) {
        if (IsActorID(this, ACTOR_SILVER_STAR)) {
            mState = STATE_SPIN_AND_END;
            mBits.collectedModel = 0;
            mSeqTimer = 0;
            mParticle[1] = 0;
            mParticle[0] = mParticle[1];
            Sound_PlayBank2_2D(NCS_SE_SYS_GET_STAR);
            mdCc_c.flags |= DCC_DISABLED;
            mdCc_c.Clear();
            SpawnCollectSoundObj(STAR_COLLECT_VOLUME);
            mSoundObjMode = STAR_SOUND_MODE_STOP_COUNTER;
            return 1;
        }
    }

    r5 = 0;
    r4 = PickTalkState();
    {
        int t1;
        int t2;
        if (r4 != 0 && !(t1 = (gGameMode == GAME_MODE_VS)) && !(t2 = (actorID == ACTOR_SILVER_STAR)) &&
            mHomeState != STATE_WAIT_MARKER) {
            if (mStarID == 0) {
                sb = player->SetNoControlState(r4, STAR_COLLECT_MSG_FIRST_STAR, 0);
                Message::PrepareTalk();
                r5 = 1;
            } else if (IsCollectTalkLevel() != 0) {
                sb = player->SetNoControlState(r4, STAR_COLLECT_MSG_LEVEL, 0);
                Message::PrepareTalk();
                r5 = 1;
            } else {
                sb = player->SetNoControlState(r4, -1, 0);
            }
        } else {
            sb = player->SetNoControlState(r4, -1, 0);
        }
    }

    if (sb != 0) {
        {
            if (!IsVsMode()) {
                Event::SetBit(STAR_EVENT_BIT_COLLECTING);
            } else {
                GiveVsStars(player->mPlayerNo, 1);
            }
        }
        if (r4 == 0) {
            Event::SetBit(EVENT_COLLECTING_STAR);
        }

        {
            int b3;
            if (!IsVsMode() && !(b3 = (actorID == ACTOR_SILVER_STAR)) && mStarID < STAR_NUM_COURSE_STARS &&
                mHomeState != STATE_WAIT_MARKER) {
                gCollectedStarId = mStarID;
                if (IsStarCollectedInCurLevel(mStarID) != 0) {
                    gNewStarCollected = 0;
                } else {
                    gNewStarCollected = 1;
                }
                CollectStarInCurLevel(mStarID);
                if (r5 != 0) {
                    int lvl;
                    if (mBits.coinReward != 0 && found != 0) {
                        ((dActor_c *)found)->TrackInDeathTable();
                    }
                    lvl = SublevelToLevel(gCurrentSublevel);
                    if (lvl <= STAR_LAST_COIN_RECORD_LEVEL) {
                        int rec = SaveData::GetCoinRecord(lvl);
                        if (rec < NumCoins()) {
                            SaveData::SetCoinRecordIfHigher(
                                lvl, (u8)(gNumCoins[player->mPlayerNo] & STAR_NUM_COIN_RECORD_MASK));
                        }
                    }
                }
            }
        }

        if (mHomeState == STATE_WAIT_MARKER) {
            gNumVsStarsCollected++;
        }
        Sound_PlayBank2_2D(NCS_SE_SYS_GET_STAR);
        mState = STATE_COLLECT_BEGIN;
        mPlayer = player;
        {
            if (!IsVsMode()) {
                mPlayer->mFlags |= CUTSCENE_FLAG;
                mFlags |= CUTSCENE_FLAG;
                gNextActorUpdateMask |= CUTSCENE_FLAG;
            }
        }
        mdCc_c.flags |= DCC_DISABLED;
        mdCc_c.Clear();
        {
            if (IsActorID(this, ACTOR_STAR) && r4 != 0) {
                player->Heal(STAR_HEAL_AMOUNT);
            }
        }
        StopMotion();
        gMsgChoiceResult = 0;
        return 1;
    }
    return 0;
}

s32 daStar_c::OnYoshiTryEat() {
    return YOSHI_EAT_SWALLOW;
}

void daStar_c::OnTurnIntoEgg(daPly_c &player) {
    return CollectByEgg(&player);
}

void daStar_c::CollectByEgg(daPly_c *player) {
    daStarBase_c *marker = (daStarBase_c *)dActor_c::FindWithID(mMarkerID);
    if (marker != 0)
        marker->LinkSilverStarAndStarMarker(0);

    mPlayer = player;
    StopMotion();
    mFlags &= ~MFLAG_YOSHI_MOUTH_B;
    Collect(player);
}

void daStar_c::MaybeAddStarMarker() {
    signed char g1 = gCurrentSublevel;
    int t;
    if (g1 == SUBLEVEL_CASTLE_2F) {
        if (mStarID == 5) {
            return;
        }
    }
    if (g1 == SUBLEVEL_HIGH_MT) {
        if (mStarID == 4) {
            if (gCurrentEntranceId != STAR_HIGH_MT_STAR_ENTRANCE) {
                return;
            }
            AddStarMarker();
            return;
        }
    }
    if (mMarkerType == STAR_MARKER_AUTO) {
        t = mKind;
        if ((t != KIND_2) && (t != KIND_4)) {
            return;
        }
    }
    AddStarMarker();
}

void daStar_c::AddStarMarker()
{
    s8 i;
    if (mMarkerSlot >= 0) return;
    for (i = 0; i < STAR_NUM_MARKER_SLOTS; i++) {
        if (STAR_MARKERS[i] != 0)
            continue;

        if (mMarkerType == STAR_MARKER_AUTO) {
            if (mBits.collectedModel) {
                SetStarMarker(i, this, STAR_MARKER_COLLECTED);
            } else {
                SetStarMarker(i, this, STAR_MARKER_POWER);
            }
        } else {
            if (mMarkerType == STAR_MARKER_POWER) {
                int f43c;
                if (mBits.collectedModel ||
                    (((f43c = mKind) == KIND_5 || f43c == KIND_7) && IsStarCollectedInCurLevel(mStarID) != 0))
                    mMarkerType = STAR_MARKER_COLLECTED;
            }
            SetStarMarker(i, this, mMarkerType);
        }

        mMarkerSlot = i;
        if (mState == STATE_WAIT_MARKER) {
            if (gNumVsStarsCollected == 0)
                return;
        }
        ShowVsNewStarBanner();
        return;
    }
}

void daStar_c::CheckBounds() {
    int v;
    int y;
    v = mPos.x;
    y = 0;
    if (y > v) {
        v = -v;
    }
    if (v <= FX32_CONST(80000)) {
        v = mPos.z;
        if (v < y) {
            v = -v;
        }
        if (v <= FX32_CONST(80000)) {
            y = mPos.y;
            if ((y >= mMinPosY) && (y <= FX32_CONST(80000))) {
                return;
            }
        }
    }
    ReturnToHome();
}

void daStar_c::ReturnToHome() {
    daStarBase_c *a;

    a = (daStarBase_c *)dActor_c::FindWithID(mMarkerID);
    if (a == 0) {
        MarkForDestruction();
        return;
    }

    if (mHomeState == STATE_WAIT_MARKER) {
        mPos = mHomePos;
        dBgCh_Actr_SetActorPos((dBgCh_Actr *)(void *)&mWithMeshClsn, &mPos);
        mState = mHomeState;
        StopMotion();
        mdCc_c.flags |= DCC_DISABLED;
        mBits.visible = 0;
        mBits.noPickup = 1;
        mBits.water = WATER_NONE;
        if (a->param1 & STAR_BASE_PARAM_STAY_HIDDEN) {
            return;
        }
        {
            a->mBits.hold = 0;
            a->mBits.visible = 1;
        }
        a->mHitActor = 0;
        return;
    }

    {
        if (mBits.relink) {
            RelinkMarker();
            return;
        }
    }

    mPos = mHomePos;
    dBgCh_Actr_SetActorPos((dBgCh_Actr *)(void *)&mWithMeshClsn, &mPos);
    mState = mHomeState;
    mSpeed.y = FX32_CONST(32);
    SetDefaultGravity();
    mStateTimer = STAR_RETURN_TO_HOME_STATE_TIMER_FRAMES;
}

void daStar_c::OnBounceLand() {
    struct Vector3 v;
    struct Vector3 w;
    dActor_c *p;
    int r;

    if (mBits.noPickup) {
        mBits.noPickup = 0;
        mStateTimer = 0;
    }
    PlayBank3SoundAtPosition(NCS_SE_SCT_STAR_BOUND, &mCamSpacePos);
    if (mBits.water == WATER_IN) {
        mHorzSpeed = FX32_CONST(12);
        mSpeed.y = FX32_CONST(14);
    } else {
        mHorzSpeed = FX32_CONST(12);
        mSpeed.y = FX32_CONST(23);
    }
    r = mWithMeshClsn.GetFloorResult()->surface.clps.GetSurfaceType();
    if (r == SURFACE_TYPE_LAVA || r == SURFACE_TYPE_QUICKSAND_SINK) {
        w = mSafePos;
        AimArcTo(&w, FX32_CONST(200));
        return;
    }
    if (r == SURFACE_TYPE_DEATH_PIT || r == SURFACE_TYPE_SAFE_PIT) {
        ReturnToHome();
        return;
    }
    SetDefaultGravity();
    mSafePos = mPos;
    p = (dActor_c *)ClosestPlayer();
    if (p == 0) return;
    {
        int *s = &p->mPos.x;
        v.x = s[0];
        v.y = s[1];
        v.z = s[2];
    }
    if (Vec3_Dist(&mPos, &v) < FX32_CONST(1200)) {
        mPrevAngle.y = Vec3_HorzAngle(&v, &mPos);
        if (mFloorNormal.y >= FX_SinCosTable_[STAR_SLOPE_LIMIT_ANGLE_IDX * 2 + 1]) {
            if (gCurrentSublevel != SUBLEVEL_PEACH_SLIDER)
                return;
            if (mWithMeshClsn.GetFloorResult()->surface.clps.GetFloorClass() != STAR_FLOOR_CLASS_SLIDE)
                return;
        }
        mPrevAngle.y += DEG(180);
    } else {
        dActor_c *q = FarthestPlayer();
        if (q != 0) {
            mPrevAngle.y = Vec3_HorzAngle(&mPos, &q->mPos);
        }
    }
}

void daStar_c::UpdateWater() {
    struct Vector3 v;
    int tx, ty, tz, ta;

    if (mBits.water < WATER_IN) {
        if (mBits.water != WATER_TOUCH) {
            if (mWithMeshClsn.TouchesWater() == 0)
                return;
        }
        if (mBits.water == WATER_NONE) {
            mBits.water = WATER_TOUCH;
            mPos.y = mPrevPos.y;
            mWithMeshClsn.ClearGroundFlag();
            mWithMeshClsn.ClearJustHitGroundFlag();
            mWithMeshClsn.StopDetectingWater();
        }
        dBgCh_Gnd rc;
        rc.StartDetectingWater();
        ty = mPos.y;
        tz = mPos.z;
        tx = mPos.x;
        ta = ty + FX32_CONST(160);
        v.x = tx;
        v.y = ta;
        v.z = tz;
        rc.SetObjAndPos(v, this);
        if (rc.DetectClsn() != 0) {
            if (SurfaceInfo_TestFlag0x20((int *)&rc.surface) != 0) {
                mWaterHeight = rc.clsnY;
                gWaterHeight = mWaterHeight;
                if (mWaterHeight >= mPos.y + FX32_CONST(60)) {
                    mBits.water = WATER_IN;
                    mVertAccel = -FX32_CONST(0.4375);
                    mTerminalVelocity = -FX32_CONST(16);
                    mHorzSpeed = FX32_CONST(12);
                    mSpeed.y = 0;
                }
            }
        }
    } else {
        if (gWaterHeight < mPos.y + FX32_CONST(60)) {
            mBits.water = WATER_NONE;
            SetDefaultGravity();
            mWithMeshClsn.StartDetectingWater();
        }
    }
}

void daStar_c::FinishCollection() {
    if (mAnmModel1.Finished() == 0)
        return;
    StopCollectSoundObj();
    mBits.visible = 0;
    UntrackStar(mMarkerSlot);
    if (IsVsMode()) {
        MarkForDestruction();
    } else {
        KillAndTrackInDeathTable();
    }
    mPlayer->mFlags &= ~CUTSCENE_FLAG;
    mFlags &= ~CUTSCENE_FLAG;
    gNextActorUpdateMask &= ~CUTSCENE_FLAG;
    Event::ClearBit(STAR_EVENT_BIT_COLLECTING);
    Event::ClearBit(EVENT_COLLECTING_STAR);
}

void daStar_c::UpdateModelMatrix() {
    struct Vector3 v;
    s16* ang;
    int t;

    if (mKind == KIND_8) {
        Vec3_Asr(&v, &mPos, STAR_POS_SHIFT);
        Matrix4x3_FromTranslation(&mAnmModel1.mat4x3, v.x, v.y, v.z);
    } else if (mCarryMatrix != 0) {
        mAnmModel1.mat4x3 = *mCarryMatrix;
    } else if (!mBits.noSpin) {
        ang = &mAngle.y;
        t = *ang + DEG(16.875);
        *ang = t;
        Matrix4x3_FromRotationY(&mAnmModel1.mat4x3, mAngle.y);
        mAnmModel1.mat4x3.t.x = mPos.x >> 3;
        mAnmModel1.mat4x3.t.y = mPos.y >> 3;
        mAnmModel1.mat4x3.t.z = mPos.z >> 3;
    } else {
        Matrix4x3_FromRotationY(&mAnmModel1.mat4x3, mPrevAngle.y);
        mAnmModel1.mat4x3.t.x = mPos.x >> 3;
        mAnmModel1.mat4x3.t.y = (mPos.y + FX32_CONST(50)) >> 3;
        mAnmModel1.mat4x3.t.z = mPos.z >> 3;
    }

    mAnmModel2.mat4x3 = mAnmModel1.mat4x3;
    DrawShadow();
}

void daStar_c::DrawShadow() {
    int r2, rad, delta, r8, t;
    int flag2;

    if (!mBits.visible)
        return;
    flag2 = mFlags & MFLAG_YOSHI_MOUTH_B;
    flag2 = flag2 != 0;
    if (flag2 != false)
        return;
    if (mBits.noSpin)
        return;

    r2 = mScale.x;
    rad = r2 * STAR_CLSN_RADIUS_OTHER;
    flag2 = actorID;
    flag2 = flag2 == ACTOR_STAR;
    if (flag2 != false)
        rad = r2 * STAR_CLSN_RADIUS_STAR;

    delta = mPos.y - mGroundY;
    if (delta <= FX32_CONST(1))
        delta = FX32_CONST(1);

    r8 = rad - FX_MUL(delta, FX32_CONST(0.09375));
    if (r8 < FX32_CONST(10))
        r8 = FX32_CONST(10);

    t = delta + FX32_CONST(40);

    mShadowMtx = IDENTITY_MATRIX4X3;

    mShadowMtx.t.x = mPos.x >> 3;
    mShadowMtx.t.y = mPos.y >> 3;
    mShadowMtx.t.z = mPos.z >> 3;

    DropShadowRadHeight(mShadowModel, mShadowMtx, r8, t, STAR_SHADOW_ALPHA);
}

Vector3 daStar_c::ComputeStarCenter() {
    Vector3 result;
    Vector3 *out = &result;
    daStar_c *b = this;
    Matrix4x3 local;
    Vector3 zero;
    zero.x = 0;
    zero.y = 0;
    zero.z = 0;
    if (Vec3_NotEqual(&b->mCenter, &zero) != 0) {
        out->x = b->mCenter.x;
        out->y = b->mCenter.y;
        out->z = b->mCenter.z;
        return result;
    }
    Matrix4x3_FromTranslation(&gScratchMtx, b->mPos.x, b->mPos.y, b->mPos.z);
    Matrix4x3_ApplyInPlaceToRotationY(&gScratchMtx, b->mPrevAngle.y);
    local = *b->mAnmModel1.data.transforms;
    MTX_Concat43(&local, &gScratchMtx, &gScratchMtx);
    b->mCenter.x = gScratchMtx.t.x;
    b->mCenter.y = gScratchMtx.t.y;
    b->mCenter.z = gScratchMtx.t.z;
    VEC_Subtract(&b->mCenter, &b->mPos, &b->mCenter);
    Vec3_LslInPlace(&b->mCenter, STAR_CENTER_OFFSET_SHIFT);
    VEC_Add(&b->mCenter, &b->mPos, &b->mCenter);
    {
        int *p = &b->mCenter.y;
        *p = b->mAnmModel1.data.bones->scaleX * STAR_CENTER_LIFT_SCALE + *p;
    }
    out->x = b->mCenter.x;
    out->y = b->mCenter.y;
    out->z = b->mCenter.z;
    return result;
}

void daStar_c::UpdateTrailEffect() {
    Vector3 v;
    v.x = mPos.x;
    v.y = mPos.y;
    v.z = mPos.z;
    v.y += FX32_CONST(13);
    mParticle[0] = Particle::System::New(mParticle[0], kPtclStarTrail, v.x, v.y, v.z, 0, 0);
}

void daStar_c::SpawnCollectEffects() {
    Vector3 vc;
    if (mAnmModel1.Finished())
        return;
    Vector3 v = this->ComputeStarCenter();
    vc.x = v.x;
    vc.y = v.y;
    vc.z = v.z;
    if (mState != STATE_SPIN_AND_END)
        vc.y = v.y + FX32_CONST(50);
    VEC_Subtract(&vc, &mPos, &vc);
    vc.x = FX_MUL(vc.x, mScale.x);
    vc.y = FX_MUL(vc.y, mScale.y);
    vc.z = FX_MUL(vc.z, mScale.z);
    VEC_Add(&vc, &mPos, &vc);
    mParticle[0] = Particle::System::New(mParticle[0], kPtclStarCollectA, vc.x, vc.y, vc.z, 0, 0);
    mParticle[1] = Particle::System::New(mParticle[1], kPtclStarCollectB, vc.x, vc.y, vc.z, 0, 0);
}

void daStar_c::SpawnPoseEffects() {
    ModelBone *root;

    root = mAnmModel1.data.bones;

    if (!mAnmModel1.Finished() && (((u32)mAnmModel1.currFrame << 4) >> 0x10) >= STAR_POSE_FIRST_FRAME &&
        root->scaleX != 0) {
        struct Vector3 v1 = this->ComputeStarCenter();
        mParticle[0] = Particle::System::New(mParticle[0], kPtclStarPose, v1.x, v1.y, v1.z, 0, 0);
        return;
    }

    if (!mAnmModel1.WillHitFrame(0x75))
        return;
    struct Vector3 v2 = this->ComputeStarCenter();
    Particle::System::NewSimple(kPtclStarPoseEnd, v2.x, v2.y, v2.z);
}

void daStar_c::UpdateSparkleEffect() {
    if (mSparkleTimer == 0)
        return;
    mSparkleTimer--;
    if (mSparkleTimer == 0)
        mParticle[2] = 0;
    Vector3 pos = mPos;
    pos.y += FX32_CONST(13);
    mParticle[2] = Particle::System::New(mParticle[2], kPtclStarSparkle, pos.x, pos.y, pos.z, 0, 0);
}

void daStar_c::UpdateSilverTrailEffect() {
    if (!IsActorID(this, ACTOR_SILVER_STAR))
        return;
    Vector3 v = this->ComputeStarCenter();
    mParticle[3] = Particle::System::New(mParticle[3], kPtclSilverStarTrail, v.x, v.y, v.z, 0, 0);
}

void daStar_c::EmptyCollectTalkStep() {
}

void daStar_c::StopCollectSoundObj() {
    unsigned int id;
    daSoundObj_c *a;
    if (mSoundObjMode == 0) return;
    id = mSoundObjID;
    if (id == 0) return;
    a = (daSoundObj_c *)dActor_c::FindWithID(id);
    if (a != 0) {
        if (mSoundObjMode == 1) a->mCounterLimit = 0;
        else a->MarkForDestruction();
    }
    mSoundObjID = 0;
}

void daStar_c::SpawnSoundObj6() {
    if (mSoundObj6State != SOUND_OBJ6_IDLE)
        return;
    if (SpawnSoundObj(STAR_SOUND_OBJ_AMBIENT))
        mSoundObj6State = STAR_SOUND_OBJ6_SPAWNED;
}

int daStar_c::RearmSoundObj6() {
    mSoundObj6State = SOUND_OBJ6_IDLE;
    return 1;
}

void daStarBase_c::Collect()
{
    PlayBank3SoundAtPosition(NCS_SE_SCT_GLASS_BROKEN, &mCamSpacePos);
    {
        mBits.hold = 1;
        mBits.visible = 0;
    }
    mdCcAcPos_c.Clear();
    Particle::System::NewSimple(kPtclStarMarkerCollectA, mPos.x, mPos.y, mPos.z);
    Particle::System::NewSimple(kPtclStarMarkerCollectB, mPos.x, mPos.y, mPos.z);
    Particle::System::NewSimple(kPtclStarMarkerCollectC, mPos.x, mPos.y, mPos.z);
}

void daStar_c::ProbeGround() {
    dBgCh_Gnd rc;
    Vector3 v;
    v.x = mPos.x;
    v.y = mPos.y;
    v.z = mPos.z;
    v.y += FX32_CONST(50);
    rc.SetObjAndPos(v, 0);
    rc.mProbeHeight = FX32_CONST(1000);
    if (rc.DetectClsn())
        mGroundY = rc.clsnY;
    else
        mGroundY = STAR_GROUND_Y_NONE;
}

int daStar_c::PlaceCameraAtStarCamera(dCamera_c *cam) {
    dActor_c *a = 0;
    for (;;) {
        a = dActor_c::FindWithActorID(ACTOR_CAMERA_MARKER, a);
        if (a == 0) break;
        if (mStarID == (a->param1 & STAR_PARAM_ID_MASK)) {
            cam->SetLookAt(mPos);
            cam->SetPos(a->mPos);
            return 1;
        }
    }
    return 0;
}

void daStar_c::PlaceCameraOnRing(dCamera_c *cam) {
    Vector3 vec[2];
    int flag;
    int dist;
    unsigned int r6 = 0;

    vec[0].x = mPos.x;
    vec[0].y = mPos.y;
    vec[0].z = mPos.z;
    cam->SetLookAt(vec[0]);

    vec[0].y += FX32_CONST(200);
    vec[1] = vec[0];
    dist = Vec3_Dist(&vec[0], &mCamPos);

    unsigned short mode = mCamSeq;
    flag = ((mode == STAR_CAM_SEQ_APPEAR_START && (dist > FX32_CONST(1000) || dist < FX32_CONST(500))) ||
            (mode != STAR_CAM_SEQ_APPEAR_START && dist > FX32_CONST(1000))) &&
           IsAreaShowing(mSavedAreaId);

    while (1) {
        if (r6 >= STAR_CAM_TRY_DROP_FAR)
            vec[0].y -= FX32_CONST(600);
        else if (r6 >= STAR_CAM_TRY_DROP_NEAR)
            vec[0].y -= FX32_CONST(300);
        else if (r6 >= STAR_CAM_TRY_RISE_FAR)
            vec[0].y += FX32_CONST(600);
        else if (r6 >= STAR_CAM_TRY_RISE_NEAR)
            vec[0].y += FX32_CONST(300);

        if (flag) {
            short ang = Vec3_HorzAngle(&vec[0], &mCamPos);
            vec[0].x = FX_SinIdx((u16)(s16)(ang + STAR_CAM_TRY_YAW(r6)) >> 4) * STAR_CAM_PUSH_DISTANCE + vec[0].x;
            vec[0].z = FX_CosIdx((u16)(s16)(ang + STAR_CAM_TRY_YAW(r6)) >> 4) * STAR_CAM_PUSH_DISTANCE + vec[0].z;
            cam->SetPos(vec[0]);
        } else {
            if (!IsAreaShowing(mAreaId))
                return;
            short ang = Vec3_HorzAngle(&vec[0], &mCamPos);
            vec[0].x += FX_MUL(dist, FX_SinIdx((u16)(s16)(ang + STAR_CAM_TRY_YAW(r6)) >> 4));
            vec[0].z += FX_MUL(dist, FX_CosIdx((u16)(s16)(ang + STAR_CAM_TRY_YAW(r6)) >> 4));
            cam->SetPos(vec[0]);
        }

        if (!IsAreaShowing(mAreaId))
            return;

        {
            dBgCh_Lin rl;
            Vector3 a;
            Vector3 b;
            a.x = mPos.x;
            a.y = mPos.y;
            a.z = mPos.z;
            b.x = vec[0].x;
            b.y = vec[0].y;
            b.z = vec[0].z;
            rl.SetObjAndLine(a, b, this);
            if (rl.DetectClsn()) {
                r6 = (r6 + 1) & STAR_CAM_TRY_MASK;
                vec[0] = vec[1];
                if (r6 >= STAR_CAM_MAX_TRIES) {
                    cam->SetPos(mCamPos);
                    return;
                }
                continue;
            }
            return;
        }
    }
}

void daStar_c::StepCameraCutscene() {
    Vector3 v;
    dCamera_c *cam;

    if ((gNextActorUpdateMask & CUTSCENE_FLAG) == 0)
        return;

    if (mCamSeq == STAR_CAM_SEQ_NONE)
        return;

    v.x = mPos.x;
    cam = gCamera;
    v.y = mPos.y;
    v.z = mPos.z;

    switch (mCamSeq) {
    case STAR_CAM_SEQ_FLY_START:
    {
        Vector3 *s1 = &cam->lookAt;
        Vector3 *s2 = &cam->pos;
        mCamLookAt.x = s1->x;
        mCamLookAt.y = s1->y;
        mCamLookAt.z = s1->z;
        mCamPos.x = s2->x;
        mCamPos.y = s2->y;
        mCamPos.z = s2->z;
    }
        PlaceCameraAtStarCamera(cam);
        cam->SetFlag_3();
        if (PlaceCameraAtStarCamera(cam) == 0)
            PlaceCameraOnRing(cam);
        mCamSeq += 1;
        break;
    case STAR_CAM_SEQ_FLY:
        if (mState != STATE_FLY_TO_MARKER)
            return;
        cam->SetLookAt(v);
        break;
    case STAR_CAM_SEQ_APPEAR_START:
    {
        Vector3 *s1 = &cam->lookAt;
        Vector3 *s2 = &cam->pos;
        mCamLookAt.x = s1->x;
        mCamLookAt.y = s1->y;
        mCamLookAt.z = s1->z;
        mCamPos.x = s2->x;
        mCamPos.y = s2->y;
        mCamPos.z = s2->z;
    }
        cam->SetFlag_3();
        if (PlaceCameraAtStarCamera(cam) == 0)
            PlaceCameraOnRing(cam);
        mCamSeq += 1;
        break;
    case STAR_CAM_SEQ_APPEAR:
        cam->SetLookAt(v);
        if (mScale.x == FX32_ONE || mScale.x == 0)
            mCamSeq = STAR_CAM_SEQ_APPEAR_WAIT;
        break;
    case STAR_CAM_SEQ_RESTORE:
        cam->SetLookAt(mCamLookAt);
        cam->SetPos(mCamPos);
        mCamSeq += 1;
        break;
    case STAR_CAM_SEQ_END:
        cam->mFlags &= ~CAMERA_FLAG_SCRIPT_HOLD;
        mFlags &= ~CUTSCENE_FLAG;
        gNextActorUpdateMask &= ~CUTSCENE_FLAG;
        mCamSeq = STAR_CAM_SEQ_NONE;
        mAreaId = mSavedAreaId;
        break;
    default:
        mCamSeq += 1;
        break;
    }
}

void daStar_c::LinkRandomFreeMarker() {
    daStarBase_c *found;
    daStarBase_c *arr[STAR_NUM_FREE_MARKERS] = {0};
    int cnt;
    unsigned int idx;

    found = 0;
    cnt = 0;
    do {
        found = (daStarBase_c *)dActor_c::FindWithActorID(ACTOR_STAR_MARKER, found);
        if (found == 0) break;
        if ((found->mState == STATE_LAND && dActor_c::FindWithID(found->mLinkedStarID) == 0) ||
            (found->mState != STATE_LAUNCH && found->mBits.hold &&
             dActor_c::FindWithID(found->mLinkedStarID) == 0)) {
            arr[cnt] = found;
            cnt++;
        }
    } while (cnt < STAR_NUM_FREE_MARKERS);

    idx = ((unsigned int)RandomIntInternal(&gActorRng.value) >> 16) % (unsigned int)cnt;
    found = arr[idx];
    if (found == 0) return;
    mMarkerID = found->uniqueID;
    found->LinkSilverStarAndStarMarker(this);
}

void daStar_c::RelinkMarker() {
    daStarBase_c *a = (daStarBase_c *)dActor_c::FindWithID(mMarkerID);
    int* s;
    mBits.water = WATER_NONE;
    s = &a->mPos.x;
    mPos.x = s[0];
    mPos.y = s[1];
    mPos.z = s[2];
    dBgCh_Actr_SetActorPos((dBgCh_Actr *)(void *)&mWithMeshClsn, &mPos);
    if (a->mState == STATE_LAND) {
        mHomeState = a->mLinkedStarState;
        mState = mHomeState;
        if (mState != STATE_IDLE) return;
        StopMotion();
    } else {
        a->mBits.hold = 0;
        a->mBits.visible = 1;
        mState = STATE_WAIT_MARKER;
        mdCc_c.flags |= DCC_DISABLED;
        mBits.visible = 0;
        mBits.noPickup = 1;
    }
}

u8 daStar_c::PickTalkState() {
    int c, a, b;
    unsigned char r2 = mStarID;
    if (r2 == STAR_ID_UNRECORDED)
        return STAR_TALK_UNRECORDED;

    a = gGameMode == GAME_MODE_VS;
    if (a != false || (b = (actorID == ACTOR_SILVER_STAR)) != false || (c = mHomeState) == STATE_WAIT_MARKER)
        return STAR_TALK_VS_OR_MARKER;

    if (r2 == 0 || IsCollectTalkLevel() != 0)
        return STAR_TALK_COLLECT_LEVEL;
    return 0;
}

void daStarBase_c::SpawnRedCoinStarIfNecessary()
{
    Vector3 v;
    daStar_c *star;
    int y;
    if (mBits.spawned) return;
    if (NumRedCoins() != STAR_NUM_RED_COINS) return;
    v.x = mPos.x;
    y = mPos.y;
    v.y = y;
    v.z = mPos.z;
    v.y = y + FX32_CONST(120);
    star = (daStar_c *)dActor_c::Spawn(ACTOR_STAR, mStarID, v, 0, mAreaId, -1);
    if (star == 0) return;
    star->AddStarMarker();
    star->mBits.coinReward = 1;
    star->mMarkerID = uniqueID;
    mBits.spawned = 1;
}

void daStar_c::SeekNewMarker(daPly_c *player, int gate) {
    if (gate == 0) {
        struct Vector3 pos[2];
        bool b;
        int* v;
        v = &player->mPos.x;
        pos[0].x = v[0];
        pos[0].y = v[1];
        pos[0].z = v[2];
        b = (actorID != ACTOR_STAR);
        b = (b != 0);
        pos[0].y = pos[0].y + FX32_CONST(200);
        pos[1].x = pos[0].x;
        pos[1].z = pos[0].z;
        pos[1].y = pos[0].y;
        SpawnNumber(pos[1], gNumStageStars[player->mPlayerNo], b, STAR_NUMBER_DELAY_FRAMES, player);
    }
    mBits.relink = 1;
    LinkRandomFreeMarker();
}

void daStarBase_c::LinkSilverStarAndStarMarker(daStar_c *star) {
    if (star != 0) {
        mLinkedStarID = star->uniqueID;
        mLinkedStarState = star->mState;
        short s = star->mDeathTableID;
        if (s >= 0) mLinkedStarDeathTableID = s;
    } else {
        mLinkedStarDeathTableID = -1;
        mLinkedStarID = 0;
    }
}

void LoadSilverStarAndNumber(void)
{
    dExtSimpleModel_c::LoadFile(gSilverNumberModelFile);
    dExtSimpleModel_c::LoadFile(gSilverStarModelFile);
}

void UnloadSilverStarAndNumber(void)
{
    gSilverNumberModelFile.Release();
    gSilverStarModelFile.Release();
}

void daStar_c::SetSwitchState(int r1) {
    if (r1 == 0) {
        mBits.switchOn = 0;
        if (gNextActorUpdateMask & CUTSCENE_FLAG)
            return;
        mFlags |= CUTSCENE_FLAG;
        gNextActorUpdateMask |= CUTSCENE_FLAG;
        mCamSeq = STAR_CAM_SEQ_APPEAR_START;
        return;
    }
    mBits.switchOn = 1;
}

void daStar_c::CollectNoPose(daPly_c *arg) {
    mPlayer = arg;
    mPlayer->mFlags |= CUTSCENE_FLAG;
    mFlags |= CUTSCENE_FLAG;
    gNextActorUpdateMask |= CUTSCENE_FLAG;
    SpawnCollectSoundObj(0);
    mSoundObjMode = 1;
    StopMotion();
    CollectStarInCurLevel(mStarID);
    Sound_PlayBank2_2D(NCS_SE_SYS_GET_STAR);
}

void daStar_c::CheckIceBlock() {
    dActor_c *o;
    if (mIceChecked)
        return;
    o = dActor_c::FindWithActorID(ACTOR_ICE_BLOCK_LL, 0);
    while (o) {
        if (Vec3_Dist(&mPos, &o->mPos) < FX32_CONST(200)) {
            mInIceBlock = 1;
            ((daObjIceBlock_c *)o)->mContainedActor = this;
            break;
        }
        o = dActor_c::FindWithActorID(ACTOR_ICE_BLOCK_LL, o);
    }
    mIceChecked = 1;
}

void daStar_c::SpawnCollectSoundObj(int arg) {
    if (mSoundObjID != 0)
        return;
    daSoundObj_c *s = (daSoundObj_c *)SpawnSoundObj(STAR_SOUND_OBJ_COLLECT);
    if (s == 0)
        return;
    mSoundObjID = s->uniqueID;
    s->mSoundID = PickCollectSoundID();
    s->mVolume = arg;
}

void daStar_c::InitKind8() {
    struct Vector3 v;
    mKind = KIND_8;
    mAnmModel1.SetAnim((struct BCA_File *)gPowerStarOpenAnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
    mAnmModel2.SetAnim((struct BCA_File *)gPowerStarOpenAnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
    v.x = gStarClsnOffset[0];
    v.y = gStarClsnOffset[1];
    v.z = gStarClsnOffset[2];
    mdCc_c.Init(this, v, FX32_CONST(100), FX32_CONST(150), DCC_DISABLED, 0);
    mState = STATE_PLAY_AND_END;
    mBits.noSpin = 1;
    mBits.visible = 1;
}

void daStar_c::InitKind9() {
    mKind = KIND_9;
    mAnmModel1.SetAnim((BCA_File *)gPowerStarGetAnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
    mAnmModel2.SetAnim((BCA_File *)gPowerStarGetAnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
    {
        Vector3 v;
        v.x = gStarClsnOffset[0];
        v.y = gStarClsnOffset[1];
        v.z = gStarClsnOffset[2];
        mdCc_c.Init(this, v, FX32_CONST(100), FX32_CONST(150), DCC_DISABLED, 0);
    }
    mBits.noSpin = 1;
    mBits.visible = 1;
    mStarID = STAR_ID_KIND9;
    mState = STATE_COLLECT_HOLD;
}

void daStar_c::ResetAppearance() {
    mScale.x = 0;
    mScale.y = 0;
    mScale.z = 0;
    mBits.switchOn = 0;
    UntrackStar(mMarkerSlot);
    mBits.appeared = 0;
    mAppearTimer = 0;
    mStateTimer = 0;
}

void force_daStarBase_c_dtor_order() {
    daStarBase_c *p = 0;
    delete p;
    p->~daStarBase_c();
    Sound_PlayBank2_2D(NCS_SE_SYS_CURSOR);
}

ModelFile gPowerStarModelFile(ASSET_OBJ_STAR_BMD);
ModelFile gTransparentStarModelFile(ASSET_OBJ_STAR_KARA_BMD);
ModelFile gSilverStarModelFile(ASSET_OBJ_STAR_SILVER_BMD);
ModelFile gStarBaseModelFile(ASSET_STAR_BASE_BMD);
ModelFile gStarBoxModelFile(ASSET_STAR_BOX_BMD);
AnimFile gPowerStarGetAnimationFile(ASSET_OBJ_STAR_GET_BCA);
AnimFile gPowerStarSwimGetAnimationFile(ASSET_OBJ_STAR_SWIM_GET_BCA);
AnimFile gPowerStarWaitAnimationFile(ASSET_OBJ_STAR_WAIT_BCA);
AnimFile gPowerStarOpenAnimationFile(ASSET_OBJ_STAR_OPEN_BCA);

StateHandler sPowerStarStates[14] = {
    &daStar_c::StateLaunch,
    &daStar_c::StateRise,
    &daStar_c::StateFlyToMarker,
    &daStar_c::StateLand,
    &daStar_c::StateIdle,
    &daStar_c::StateCollectBegin,
    &daStar_c::StateCollectHold,
    &daStar_c::StateCollectTalk,
    &daStar_c::StateBounce,
    &daStar_c::StateWaitMarker,
    &daStar_c::StateTouched,
    &daStar_c::StateSaveMessage,
    &daStar_c::StatePlayAndEnd,
    &daStar_c::StateSpinAndEnd,
};
