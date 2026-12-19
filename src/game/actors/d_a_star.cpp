//cpp
/* daStar_c / daStarBase_c -- the Power Star, the silver star, and the marker
 * that spawns one.
 *
 * READABILITY PASS (byte-neutral): daStar_c's fields, State, Kind and flag
 * bits are named in daStar_c.h and daStarBase_c.h (layout unchanged, sizeof
 * 0x4c4 and 0x1dc asserted); the handlers read through members, dCamera_c,
 * daSoundObj_c, dBgCh_Gnd and dBgCh_Actr instead of offset arithmetic, and each
 * function says what it does.
 *
 * Units: positions, speeds and scales are fx32 (0x1000 = 1.0; the comments
 * give decimal values); angles are s16 (0x10000 = a full turn); a model or
 * shadow matrix takes the position >> 3. Hit-flag bits and sound ids stay
 * numbers; the sound calls are PlayBank3SoundAtPosition (positional, bank 3) and
 * Sound_PlayBank2_2D (2D, bank 2).
 *
 * Leftover. The first three items were tried in their clean form and moved
 * the bytes; the rest are names or types the evidence does not give:
 * - StateCollectTalk keeps the LA label, and stores mStarFlags through a
 *   local u16 pointer; a plain mBits.answer store loses the address
 *   rematerialization.
 * - Render keeps its gotos, and mStateTimer keeps its (u16) casts.
 * - ComputeStarCenter stays a free function; its first parameter is the
 *   output vector, not the star.
 * - Still unnamed: the dActor_c word at +0xc8. The landing test compares the
 *   floor normal with FX_CosIdx(341), the cosine of 30 degrees.
 * - The Kind names are numbers (KIND_n): only what the code evidences is
 *   said about each one.
 * Methods are named for what their bodies do (and, for the State handlers and the
 * launch/arc/land sequence, the N64 star_spawn behaviour); the two whose job is
 * unclear keep their address.
 */

#include "Particle__System.h"
#include "GameMode.h"
#include "ParticleIds.h"

#define STAR_GROUND_Y_NONE 0x7fffffff /* mGroundY when the ground probe hits nothing */

/* The last argument of each model's SetFile. */
#define STAR_TRANSPARENT_STAR_POLYGON_ID 0x18 /* SetFile: the model's polygon ID */
#define STAR_BASE_POLYGON_ID 0x18 /* SetFile: the model's polygon ID */
#define STAR_BOX_POLYGON_ID 0x19 /* SetFile: the model's polygon ID */

/* Timer lengths and thresholds, named after the function and the timer member they belong to. */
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

/* Fields of the spawn parameters (param1 etc.), named after the member each one fills. */
#define STAR_RAW_PARAM_SHIFT 4
#define STAR_RAW_PARAM_MASK 0xf

/* Positions are shifted right by this to build a model or shadow matrix translation. */
#define STAR_POS_SHIFT 3

/* Runtime asset handles. IDs below 0x8000 index overlay 0's file table;
   0x8000 + n is file n of ARCHIVE/arc0.narc. */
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

#include "daStar_c.h"
#include "daStarBase_c.h"
#include "daObjIceBlock_c.h"
#include "types.h"
#include "nitro/fx/fx.h"
#include "common.h"
#include "dBgCh_Lin.h"
#include "dBgCh_Gnd.h"
#include "decl_Actor.h"
#include "daPly_c.h"
#include "Message.h"
#include "SaveData.h"
#include "SharedFilePtr.h"
#include "dExtFrameCtrl_c.h"
#include "dCamera_c.h"
#include "fBase_c.h"
#include "daSoundObj_c.h"
#include "dExtSimpleModel_c.h"
#include "Sound.h"
#include "cstd.h"
#include "Event.h"
#include "math/Approach.h"
#include "math/CalcLib.h"
#include "math/MtxStack.h"
#include "LevelRng.h"
#include "nitro/fx/fx_trig.h"
#include "KuppaScript.h"
#include "sound_data.h"
#include "Sublevel.h"
#include "player_talk_ids.h"

#define STAR_SOUND_OBJ6_SPAWNED 0x78 /* mSoundObj6State once sound object 6 exists */
#define STAR_SPIN_VS_STAR_FRAME 30   /* mSeqTimer frame of the end spin at which the VS star is given */
#define STAR_LAST_COIN_RECORD_LEVEL 0xe /* highest level with a stored coin record */
#define STAR_SILVER_SOUND_BASE 0x19  /* collect sound of a silver star is this plus the stars already collected */
#define STAR_COLLECT_SOUND_VS 0x4f   /* collect sound object sound in VS mode */
#define STAR_COLLECT_SOUND 0x22      /* collect sound object sound otherwise */

#define STAR_EVENT_BIT_COLLECTING 0x1e    /* Event bit set while a star is being collected, cleared when the collection ends */
#define STAR_NUM_RED_COINS 8              /* NumRedCoins() that makes the red-coin star appear */
#define STAR_NUM_VS_STARS 5               /* NumVsStarsObtained() that triggers the VS finish */
#define STAR_NUM_MARKER_SLOTS 12          /* star markers AddStarMarker walks */
#define STAR_NUM_FREE_MARKERS 5           /* daStarBase_c pointers LinkRandomFreeMarker gathers */
#define STAR_AIM_FRAMES 50               /* AimArcTo's flight time, frames */

/* Opacity (0..31) of the drop shadow. */
#define STAR_SHADOW_ALPHA 15

#define STAR_PARAM_LOW_BITS_MASK 0x7f /* param1 bits InitResources compares against the two special kinds */
#define STAR_PARAM_KIND8 0x7f         /* param1 low bits that make InitKind8 */
#define STAR_PARAM_KIND9 0x6f         /* param1 low bits that make InitKind9 */
#define STAR_FLAG_CHOICE_MASK 0xc00   /* mStarFlags: the save prompt's answer */
#define STAR_FLAG_CHOICE_SHIFT 10
#define STAR_VS_APPEAR_FRAMES 20      /* base of mAppearTimer when the VS star appears */
#define STAR_VS_APPEAR_SCALE_STEP FX32_CONST(0.0625)
#define STAR_SWITCH_APPEAR_FRAMES 5   /* base of mAppearTimer when the switch star appears */
#define STAR_SWITCH_APPEAR_SCALE_STEP FX32_CONST(0.125)
#define STAR_APPEAR_START_OFFSET 11   /* mAppearTimer starts this many frames past the base */
#define STAR_APPEAR_END_OFFSET 10     /* ... and the star finishes appearing this many frames past it */
#define STAR_DISAPPEAR_SCALE_STEP FX32_CONST(0.0625) /* scale lost per frame while the star shrinks away */
#define STAR_SLOPE_LIMIT_ANGLE_IDX 341 /* sin/cos table index of 30 degrees: steeper floors are not stood on */
#define STAR_CLSN_RADIUS_STAR 160     /* units, times mScale */
#define STAR_CLSN_RADIUS_OTHER 100
#define STAR_CAM_PUSH_DISTANCE 1000   /* units the intro camera is pushed along each try */
#define STAR_CAM_MAX_TRIES 0x14       /* tries before the intro camera gives up and keeps mCamPos */
#define STAR_CAM_TRY_DROP_FAR 0x10    /* from this try on the intro camera is 600 below the star... */
#define STAR_CAM_TRY_DROP_NEAR 0xc    /* ...300 below from this one... */
#define STAR_CAM_TRY_RISE_FAR 8       /* ...600 above... */
#define STAR_CAM_TRY_RISE_NEAR 4      /* ...300 above */
#define STAR_CAM_TRY_YAW(r) (((r) & 3) << 14) /* each try turns the camera another quarter turn around the star */
#define STAR_HIGH_MT_STAR_ENTRANCE 4  /* entrance that has to be used for High Mt star 4's marker */
#define STAR_CAM_TRIES_PER_RING 4     /* intro camera tries: four quarter turns around the star, then the next ring up or down */
#define STAR_CAM_TRY_MASK 0xff        /* the try counter is a byte */
#define STAR_NUM_COURSE_STARS 8       /* star ids 0..7 are a course's stars */
#define STAR_ID_UNRECORDED 8          /* not one of the course's stars: never saved, PickTalkState says 3 */
#define STAR_ID_SNOW_SLIDER_SHORT_ARC 3 /* the snow slider star that AimArcTo throws a shorter arc */
#define STAR_ID_KIND9 6               /* the star id the kind-9 star gives itself */
#define STAR_TALK_COLLECT_LEVEL 1     /* PickTalkState: star 0 or a level whose collect talk plays */
#define STAR_TALK_VS_OR_MARKER 2      /* PickTalkState: VS mode, silver star, or a star placed by its marker */
#define STAR_TALK_UNRECORDED 3        /* PickTalkState: star id 8 */
#define STAR_COLLECT_VOLUME 0x14      /* SpawnCollectSoundObj's volume for the star's own collect sound */
#define STAR_SOUND_OBJ_COLLECT 4      /* SpawnSoundObj kind of the collect sound object */
#define STAR_SOUND_OBJ_AMBIENT 6      /* SpawnSoundObj kind of the object SpawnSoundObj6 keeps */
#define STAR_SOUND_MODE_STOP_COUNTER 1 /* mSoundObjMode: StopCollectSoundObj zeroes the object's mCounterLimit */
#define STAR_SOUND_MODE_DESTROY 2     /* mSoundObjMode: StopCollectSoundObj destroys the object */
#define STAR_BASE_PARAM_PLAIN 0x40    /* param1 of the daStarBase_c marker a plain star spawns */
#define STAR_BASE_PARAM_VS_OR_SILVER 0x50 /* ... and in VS mode or for a silver star */
#define STAR_BASE_PARAM_STAY_HIDDEN 0x20 /* marker param1 bit: ReturnToHome leaves the marker hidden */
#define STAR_PARAM_COIN_STAR 0x20     /* star param1: the star that 100 coins give (see d_a_coin.cpp) */
#define STAR_PARAM_NO_MARKER 0x40     /* star param1: the star a set of red coins gives, without a marker */
#define STAR_MFLAGS_YOSHI_MOUTH 0xe0000 /* the mFlags bits StateIdle clears when Yoshi lets go of the star (MFLAG_YOSHI_MOUTH_B among them) */
#define STAR_HEAL_AMOUNT 0x880        /* Heal amount of a collected power star: 8.5 coins' worth (a coin heals 0x100) */
#define STAR_KIND_BIT_HOLD 2          /* kinds with this bit set start held (mBits.hold) */
#define STAR_ANSWER_YES 1             /* mBits.answer once the save prompt is answered yes */
#define STAR_ANSWER_NO 2              /* ... and no */
#define STAR_CHOICE_MASK 3            /* gMsgChoiceResult's low bits are the prompt's choice */
#define STAR_PROMPT_KIND9_TALK_STATE 0x11 /* st2 handed to the collect prompt by the kind-9 star */
#define STAR_VS_FOURTH_STAR_FRAME 1   /* mSeqTimer frame at which the VS winner's fifth star is given */
#define STAR_VS_NORMAL_STAR_FRAME 5   /* mSeqTimer frame at which an ordinary VS star is given */
#define STAR_POSE_FIRST_FRAME 2       /* SpawnPoseEffects waits for this whole frame of the pose animation */
#define STAR_COLLECT_MSG_FIRST_STAR 0x186 /* message of the collect talk for star 0 */
#define STAR_COLLECT_MSG_LEVEL 0x187  /* message of the collect talk in IsCollectTalkLevel levels */
#define STAR_NUM_COIN_RECORD_MASK 0xff /* the coin record is a byte */
#define STAR_CENTER_LIFT_SCALE 13     /* ComputeStarCenter raises the centre by the root bone's scaleX times this */
#define STAR_CENTER_OFFSET_SHIFT 3    /* ... after scaling the bone-to-position offset by 8 */
#define STAR_FLOOR_CLASS_SLIDE 5      /* mFloorClass of the slipperiest floors: the star bounces off them instead of stopping */
#define STAR_NUMBER_DELAY_FRAMES 0x15 /* SpawnNumber delay of the star-count popup over the player */

/* daStar_c::mTalkStep in STATE_SAVE_MESSAGE (it starts at 2). */
#define SAVE_STEP_WAIT_ANSWER 2
#define SAVE_STEP_WAIT_SAVED 3
#define SAVE_STEP_STAR_COUNT 4
#define SAVE_STEP_WAIT_COUNT_CLOSED 5
#define SAVE_STEP_FINISH 6

/* mCamSeq, StepCameraCutscene's step: the named ones act, every other step
   counts up (APPEAR_WAIT and LAND_WAIT reach RESTORE after 62 and 30 frames). */
#define STAR_CAM_SEQ_FLY_START 0
#define STAR_CAM_SEQ_FLY 1
#define STAR_CAM_SEQ_APPEAR_START 0x64
#define STAR_CAM_SEQ_APPEAR 0x65
#define STAR_CAM_SEQ_APPEAR_WAIT 0x1b6
#define STAR_CAM_SEQ_LAND_WAIT 0x1d6
#define STAR_CAM_SEQ_RESTORE 0x1f4
#define STAR_CAM_SEQ_END 0x1f5
#define STAR_CAM_SEQ_NONE 0xffff

/* mMarkerType, SetStarMarker's type. */
#define STAR_MARKER_AUTO 0       /* decided by mStarFlags */
#define STAR_MARKER_SILVER 1
#define STAR_MARKER_POWER 2
#define STAR_MARKER_COLLECTED 3

/* The star id in param1's low nibble. */
#define STAR_PARAM_ID_MASK 0xf

/* mSoundObj6State before SpawnSoundObj6 has spawned sound object 6. */
#define SOUND_OBJ6_IDLE 0xff


/* dActor_c::mFlags bits, after the bit table in include/dActor_c.h. */
#define MFLAG_YOSHI_MOUTH_B 0x40000

/* A state handler: sPowerStarStates holds one pointer-to-member per
   daStar_c::State. */
typedef void (daStar_c::*StateHandler)();

extern AnimFile gPowerStarGetAnimationFile;

/* Actor IDs this file spawns or searches for. */
enum {
    ACTOR_ICE_BLOCK_LL   = 0x12,
    ACTOR_CAMERA_MARKER  = 0xb1,  /* StarCamera: where the camera stands for this star id */
    ACTOR_STAR           = 0xb2,  /* daStar_c, the Power Star */
    ACTOR_SILVER_STAR    = 0xb3,  /* daStar_c, the silver star */
    ACTOR_STAR_MARKER    = 0xb4   /* daStarBase_c */
};

/* Set in an actor's mFlags, in the touching player's mFlags and in the global
   word gNextActorUpdateMask for as long as a star's collection cutscene runs. */
enum { CUTSCENE_FLAG = ACTOR_UPDATE_MASK_STAR_CUTSCENE };

extern "C" {
/* dExtAnmModel_c::SetAnim, called with a scalar speed. */
extern int Vec3_NotEqual(struct Vector3*, struct Vector3*);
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

/* gGameMode is 1 in VS mode: PrepareVsMode stores it. These int-returning
   predicates are what make the ROM materialize 0/1 before testing it. */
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

/* The two destructor bodies are defined first so their D1/D0 groups lead the
 * object in ROM order. Under defer_codegen off each out-of-line destructor
 * emits its D1, D0 and a homeless D2 at the definition. With the deferred
 * queue still empty here both groups land before every deferred function;
 * placed later, the second class's group instead rides the deferred flush and
 * ends the object. (d_a_kpa.cpp precedent.) */
#pragma defer_codegen off

/* recovered: real C++ destructor -- the compiler emits the whole body
 *
 * One vtable store and 6 destructor calls, every one a consequence of
 * `struct daStar_c : dEnemyBase_c` and the members that declaration now types:
 * its own vptr, then dExtShadowModel_c (0x3d4), dExtAnmModel_c (0x370), dExtAnmModel_c (0x30c),
 * dBgCh_Actr (0x150),
 * dCcAcPos_c (0x110)
 * in reverse declaration order, then dEnemyBase_c::~dEnemyBase_c.
 *
 * This body is the evidence for the header. It was the hand-written C that
 * named those offsets in the first place, and `daStar_c_classInit_STAR` constructs the
 * same types at the same offsets.
 *
 * D0 is the DELETING destructor: destroy through this class and its bases, then
 * return the object to its heap. Nobody writes that; declaring `~daStar_c()`
 * is enough, because mwcc emits D2, D0 and D1 together and objisolate keeps the
 * one this file is bound to. The deallocation is an inline operator delete --
 * dEnemyBase_c's, reached because dEnemyBase_c is this class's IMMEDIATE base.
 */
daStar_c::~daStar_c()
{
}

#pragma defer_codegen on

/* The four actor-profile factories. They end the object, so under
 * defer_codegen they are defined first, in reverse ROM order. */

/* `new` alone reproduces the body: the fBase_c::operator new(1220) call, the
 * dEnemyBase_c C2, the vptr store and the member constructors (dCcAcPos_c,
 * dBgCh_Actr, two dExtAnmModel_c, dExtShadowModel_c). */
daStar_c *daStar_c_classInit_STAR() {
    return new daStar_c();
}

/* `new` alone reproduces the body: the fBase_c::operator new(1220) call, the
 * dEnemyBase_c C2, the vptr store and the member constructors (dCcAcPos_c,
 * dBgCh_Actr, two dExtAnmModel_c, dExtShadowModel_c). */
daStar_c *daStar_c_classInit_SILVER_STAR() {
    return new daStar_c();
}

/* `new` alone reproduces the body: the fBase_c::operator new(476) call, the
 * dActor_c C2, the vptr store and the member constructors (dCcAcPos_c,
 * dExtSimpleModel_c, dExtShadowModel_c). */
daStarBase_c *daStarBase_c_classInit() {
    return new daStarBase_c();
}

/* StarCamera_Spawn -- the factory the STAR_CAMERA actor profile registers. It allocates 0xd4 bytes, exactly
 * sizeof(dActor_c), runs dActor_c's constructor on the allocation and hands
 * it back: the surviving vptr is dActor_c's. No most-derived vptr is
 * installed and the ROM keeps no identifying RTTI record for it, so this is
 * a bare dActor_c. StarCamera is the profile-derived label, not a recovered
 * class name. */
void *StarCamera_Spawn(void) {
    return new dActor_c;
}

/* Spawn-time set-up for the Power Star (actor 0xb2) and the silver star
 * (0xb3). Loads the shared animation files and the star models, then picks the
 * first State from the Kind in param1 bits 4..7: kinds 0, 5, 6 and 7 idle,
 * kind 1 bounces out (32.0 up), kinds 2 and 4 launch, anything else waits for
 * a marker. Kind 6 spawns its own marker (param 0x40) 10.0 above itself and
 * starts at full size only when NumVsStarsObtained() is 5. In a VS match
 * (gGameMode == 1) and for the silver star, a marker with param 0x50 is
 * spawned at the star's own position instead. Returns 0 to cancel the spawn
 * when a model, a marker or the shadow fails; a few level rules (level 0x1d
 * with the star already collected, sublevel 8 star 7, sublevel 7 star 2)
 * destroy the star here. */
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
    if (gCurrentSublevel == SUBLEVEL_KAIZOKU_IRIE && mStarID == 7) { /* star 7 is hidden until star 1 is collected */
        if (IsStarCollected(SublevelToLevel(SUBLEVEL_KAIZOKU_IRIE), 1) == 0 || gCurrentStarId == 1) {
            MarkForDestruction();
            return ret;
        }
    }
    if (gCurrentSublevel == SUBLEVEL_BATTAN_KING_MAP && mStarID == 2) { /* star 2 needs star 1 first */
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

/* Spawn-time set-up for the marker that shows where a star will appear. param1
 * bits 4..7 pick the flavour: kind 6 only spawns the switch star (actor 0xb2,
 * kind 6, mBits.switchStar) and returns 0; kind 4 starts in state 2, kind 5 in
 * state 3, odd kinds in state 1 (kind & 2 also sets hold) and even kinds in
 * state 0 (kind 0 visible, kind 2 hidden). It probes the floor from 30.0 above
 * itself for the shadow, and destroys itself when the star is already
 * collected on level 0x1d or its death-table bit is set. */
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

/* Per-frame update. Looks once for an ice block, clears the cached centre, and
 * while a Yoshi has the star in its mouth only rebuilds the matrices.
 * Otherwise it steps the camera cutscene (StepCameraCutscene), runs the
 * handler for mState from sPowerStarStates, moves with UpdatePos, rebuilds
 * the model matrix and refreshes the touch volume (not while an ice block
 * holds the star). */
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

/* Per-frame update of the marker. mAppearTimer counts down while this marker's
 * star id is the next one in gVsStarSpawnOrder[gNumVsStarsCollected], and the marker
 * shows itself at 0 unless hold is set. It builds the model and shadow
 * matrices (the model position is mPos >> 3), and when something with hit bits
 * 0x408000 touches a visible marker that is not in state 2, it records the
 * toucher and calls Collect(). */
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
            /* Both are fields of the dCcAcPos_c at 0x0d4, which the cartridge's own
               ~daStarBase_c names (tools/dtor_members.py): 0x0f8 is +0x24,
               dCc_c::otherOwner, and 0x0f4 is +0x20, dCc_c::hitFlags. */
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

/* Draws mAnmModel2 (collected, translucent) or mAnmModel1, unless the star
 * is scaled to nothing, hidden by mFlags & 0x40000, or not visible. */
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

/* Draws the marker's model while it is visible. */
int daStarBase_c::Render()
{
    if (mBits.visible)
        mModel.Render(0);
    return 1;
}

static inline int IsActorID(dActor_c *actor, int id) {
    return actor->actorID == id;
}

/* Gives up the map marker slot (kind 8 never had one), unloads the silver star
 * and number models when InitResources loaded them (silver star, or kind 6),
 * and releases the four animation files it loaded. */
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

/* Releases the model files that InitResources loaded for this marker's
 * flavour. */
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

/* If the linked star exists but has no death-table slot of its own
 * (mDeathTableID < 0), clears the death-table bit this marker remembered for
 * it. */
void daStarBase_c::OnPendingDestroy()
{
    dActor_c *star = dActor_c::FindWithID(mLinkedStarID);
    if (star == 0) return;
    if (star->mDeathTableID >= 0) return;
    DeathTable_ClearBit(mLinkedStarDeathTableID);
}

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* STATE_LAUNCH: starts the pop-out. A star with a non-zero id first looks for
 * its marker and destroys itself without one. It then starts the cutscene
 * (mFlags and gNextActorUpdateMask get CUTSCENE_FLAG, mCamSeq 0, sound 3/0x57), jumps
 * at 32.0 with the default gravity and picks the next State: kind 4 aims a hop
 * at 200.0 above its marker (AimArcTo; arc value 100.0 on sublevel
 * 0x11, 70.0 for star id 3 on sublevel 0xb, 400.0 otherwise) and flies there,
 * or lands at once when no marker is set or it is already above it; every
 * other kind rises. */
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

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* STATE_RISE: once the vertical speed has reached -32.0 or lower it looks for its
 * marker. With no marker, or one directly below, it becomes STATE_LAND with an
 * upward speed of 24.0; otherwise it aims a hop at 200.0 above the marker
 * (AimArcTo, arc value 400.0) and becomes STATE_FLY_TO_MARKER. The
 * trail effect, sound object 6 and the ground probe run every frame. */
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
            /* The ROM copies v word by word into a second vector and passes
             * that one's address (r1 = sp+0xc at the bl). */
            Vector3 w = v;
            AimArcTo(&w, FX32_CONST(400));
            mState = STATE_FLY_TO_MARKER;
        }
    }
    UpdateTrailEffect();
    SpawnSoundObj6();
    ProbeGround();
}

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* STATE_FLY_TO_MARKER: without a marker the star destroys itself. Once the
 * marker is closer than one frame of horizontal travel (mHorzSpeed) it snaps
 * to 200.0 above it, stops horizontally, bounces up at 16.0 (star id 3 on
 * sublevel 0xb) or 24.0 and becomes STATE_LAND. */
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

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* STATE_LAND: while it is falling at 24.0 per frame or faster the motion
 * is zeroed and the touch volume is enabled. When gravity is zero it becomes
 * STATE_IDLE and sets mCamSeq to 0x1d6; the cutscene camera then counts up and
 * restores the saved view at step 0x1f4. */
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

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* STATE_IDLE: the star waits to be collected. Kind 6 is the star that appears
 * and disappears. While it is enabled (five VS stars taken, or its switch on
 * for the switch star) it grows back to full scale, with the camera cutscene,
 * sound 0x41 and a map marker; otherwise it shrinks to nothing with sound 0x42
 * and gives the map marker up. Other kinds: the silver star bounces back up
 * (16.0) whenever it falls to its home height, and the Power Star re-arms
 * sound object 6. The pickup test (CheckPickup) runs last. */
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

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* STATE_TOUCHED: hands mPlayer to Collect. */
/* StateTouched -- veneer: ldr r1,[r0,#0x438]; b Collect. */
void daStar_c::StateTouched() {
    Collect(mPlayer);
}

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* Picks the sound id for the collection sound object into mSoundObjSoundID and
 * returns it: for the silver star gNumStageStars[player number] + 0x19, in a VS
 * match 0x4f, otherwise 0x22. */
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

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* STATE_COLLECT_BEGIN: the player has touched the star. PickTalkState
 * gives the talk state and daPly_c::IsInNoControlKind asks whether the player is in
 * the no-control state of that kind. If it is, the sound object is spawned (mode 1 for talk states 1 and 2,
 * mode 2 for 0), the star jumps to 30.0 above the player, is shown at scale
 * 1.0 (3.0 for a mega player), and plays the pose animation (another one under
 * water); it becomes STATE_COLLECT_HOLD. If the player refuses and
 * IsStateNoControl says so, the star hovers 200.0 above the player;
 * otherwise, in a VS match, it takes one star off the player's VS count
 * (GiveVsStars -1, when the count is not zero) and bounces away. */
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
            /* Kept: mPos = mHomePos, or storing through cache, moves
               the bytes. */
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

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* STATE_COLLECT_HOLD: copies the player's position and facing, starts the pose
 * animation and becomes STATE_COLLECT_TALK. */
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

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* STATE_COLLECT_TALK: the pose animation plays while the star follows the
 * player (kind 9 keeps adjusting the music volume for 0x78 frames). In a VS
 * match and for the silver star it counts mSeqTimer once the animation has
 * finished. At frame 1 (silver star outside VS, player's star count 4) or
 * frame 5 it gives out VS stars, spawns the score popup at the centre
 * (ComputeStarCenter) and finishes the collection. For the Power Star
 * outside VS, star id 0, kind 9 and the levels IsCollectTalkLevel accepts
 * read the answer to the message into mBits.answer (sound 0x57 for answer 1,
 * 0x5c for 2) and, once daPly_c::IsInNoControlKind no longer reports the player in
 * that no-control state, move to STATE_SAVE_MESSAGE. Other stars only keep
 * advancing the animation here, except a marker-placed star (home state 9) and
 * star id 8, which call FinishCollection (it finishes once the animation
 * has ended). */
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
        /* Kept: the ROM places the save prompt once, after the kind-9
         * test, and the star-id test jumps back into it. `else if (kind 9 ||
         * id 0 || IsCollectTalkLevel())` passing `mKind == KIND_9 ? 0x11 : 1`
         * is 0x340 against 0x354; the prompt as an inline helper called from
         * two early-return ifs is 0x42c (mwcc does not merge the copies). */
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

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* STATE_SAVE_MESSAGE: walks the save prompt one mTalkStep at a time. Step 2
 * waits for the talk to end (answer 1 shows saving message 0x295 and goes to
 * 3, answer 2 ends the talk and skips to 4), 3 and 5 wait for the message box
 * to close (gMsgBoxOpen), 4 asks ShowStarCountMessage whether there is more
 * to say, and 6 hides the star and finishes the collection. Kind 9 keeps
 * adjusting the music. */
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

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* STATE_BOUNCE: the star hops about on the ground. Checks the bounds, moves
 * against the mesh collider, reflects off walls, handles water, and bounces at
 * 14.0 in water or 23.0 on land after each ground contact. The pickup test
 * runs once mStateTimer has counted out, unless the no-pickup flag is set. */
void daStar_c::StateBounce() {
    CheckBounds();
    mPrevPos.y = mPos.y;
    UpdateWMClsn(mWithMeshClsn, 2); /* the wall-clsn mode StateBounce uses */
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

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* STATE_WAIT_MARKER: the star sits hidden until its marker says so. With no
 * marker it looks for one. Once it is this star's turn
 * (gVsStarSpawnOrder[gNumVsStarsCollected] == mStarID) and the marker's mAppearTimer has
 * run out it appears (sound 3/0x54, map marker). When the marker is on hold
 * the star pops out (32.0 up) into STATE_BOUNCE; in a VS match with a toucher
 * recorded it also leaves at 12.0, facing away from that player's camera. */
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

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* STATE_PLAY_AND_END: plays the animation with its effects, then destroys the
 * star. */
void daStar_c::StatePlayAndEnd() {
    mAnmModel1.Advance();
    SpawnPoseEffects();
    if (!mAnmModel1.Finished())
        return;
    MarkForDestruction();
}

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* STATE_SPIN_AND_END: the silver star taken on a shell. Spins by 0x800 per
 * frame. For 30 frames it hovers 260.0 above the player; at frame 30 it awards
 * the VS star, spawns the score popup and gives its map marker up, then hides;
 * at frame 100 it stops the sound object and destroys itself (VS match) or
 * records itself in the death table. */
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

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* True on levels 0xf-0x14 and 0x1d, where a collected Power Star starts a
 * talk. */
int daStar_c::IsCollectTalkLevel() {
    int lv = SublevelToLevel(gCurrentSublevel);
    if (lv == COURSE_KOOPA1 || lv == COURSE_KOOPA2 || lv == COURSE_KOOPA3 || lv == COURSE_EX_MARIO ||
        lv == COURSE_EX_LUIGI || lv == COURSE_EX_WARIO || lv == COURSE_CASTLE)
        return STAR_TALK_COLLECT_LEVEL;
    return 0;
}

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* Finds a marker for the star when it has none: the first STAR_MARKER with the
 * same star id that is in state 0 (or, for a star placed by a marker, in a
 * non-zero state). Links both ways. */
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

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* Aims a hop at *p: derives mVertAccel and mSpeed.y from the height
 * difference to p and the arc value n, spreads the horizontal distance over 50
 * frames (mHorzSpeed), sets the terminal speed to -50.0 and turns the star
 * toward p. */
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

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* Stops the star: vertical speed, gravity, terminal speed and horizontal speed
 * all zero. */
void daStar_c::StopMotion() {
    mSpeed.y = 0;
    mVertAccel = 0;
    mTerminalVelocity = 0;
    mHorzSpeed = 0;
}

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* Default gravity: -1.375 per frame squared, terminal speed -32.0. */
void daStar_c::SetDefaultGravity() {
    mVertAccel = -FX32_CONST(1.375);
    mTerminalVelocity = -FX32_CONST(32);
}

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* The pickup test. Reads the touch volume's toucher; hit bit 0x400000 needs a
 * player that is not in a no-control state, event bit 0x1e clear, and
 * Collect accepting the collection, bit 0x8000 only the first two.
 * A kind 6 star with a live marker then calls the marker's Collect. */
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

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* Collects the star for player. Unlinks the marker and moves to
 * STATE_TOUCHED. A silver star taken on a shell goes to STATE_SPIN_AND_END.
 * Otherwise the player is put in the no-control state for the talk state
 * PickTalkState gives (with message 0x186 for star id 0 or 0x187 for the
 * levels IsCollectTalkLevel accepts), and a Power Star outside VS records the
 * collection (event bits 0x1e and 0x1d, CollectStarInCurLevel, the coin
 * record). The star plays sound 0x2d, enters STATE_COLLECT_BEGIN with the
 * cutscene bits set, and a Power Star with a non-zero talk state heals the
 * player (0x880). Returns 0 when the player cannot be put in the state. */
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

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* A Yoshi egg took the star (OnTurnIntoEgg): unlinks the marker, stops the
 * motion, clears the hidden flag and collects the star for player. */
void daStar_c::CollectByEgg(daPly_c *player) {
    daStarBase_c *marker = (daStarBase_c *)dActor_c::FindWithID(mMarkerID);
    if (marker != 0)
        marker->LinkSilverStarAndStarMarker(0);

    mPlayer = player;
    StopMotion();
    mFlags &= ~MFLAG_YOSHI_MOUTH_B;
    Collect(player);
}

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* Adds the star's map marker unless the level hides it: sublevel 5 hides star
 * id 5, and sublevel 0x16 shows star id 4 only once gCurrentEntranceId is 4. Marker
 * type 0 is added only for kinds 2 and 4. */
void daStar_c::MaybeAddStarMarker() {
    signed char g1 = gCurrentSublevel;
    int t;
    if (g1 == SUBLEVEL_CASTLE_2F) {
        if (mStarID == 5) { /* star 5 of the castle 2F gets no marker */
            return;
        }
    }
    if (g1 == SUBLEVEL_HIGH_MT) {
        if (mStarID == 4) { /* star 4 of High Mt gets its marker only when entered through entrance 4 */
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

/* Claims a free slot of the map-marker table (STAR_MARKERS, 12 entries) for
 * this star. The marker type is 1 for the silver star, 2 for the Power Star
 * and 3 once collected; type 0 uses 3 or 2 from the collected-model flag. A
 * star waiting for its marker does not show it until gNumVsStarsCollected is non-
 * zero. */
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

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* Bounds test: a star more than 80000.0 from the origin on X or Z, higher than
 * 80000.0, or below mMinPosY goes to ReturnToHome. */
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

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* Out of bounds or on a bad floor: puts the star back. Without a marker it
 * destroys itself. A marker-placed star (home state 9) returns to its home
 * position, hides, waits for the marker again and puts the marker back on show
 * (unless the marker's param1 has bit 0x20). With the relink flag it re-links
 * to a marker; any other star returns to its home position and hops out again
 * (32.0 up). */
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

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* The bounce hit the ground. Clears the no-pickup flag, plays sound 3/0x55 and
 * sets the next bounce (14.0 up in water, 23.0 on land, 12.0 forward). On
 * floor types 1 and 9 it aims back at the last safe position
 * (AimArcTo, arc 200.0); on 4 and 5 it goes home
 * (ReturnToHome); on any other floor it saves the spot as safe and sets
 * mPrevAngle.y from the closest player when one is within 1200.0 (away from it
 * on a flat floor, toward it on a steep one), or toward the farthest player
 * when none is near. */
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

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* Water handling for the bounce; mBits.water is a WaterState. On first contact
 * it stops the collider watching for water and probes the surface with a
 * dBgCh_Gnd from 160.0 above the star. A surface at least 60.0 above the star
 * puts it in WATER_IN (weak gravity, slow fall). WATER_IN ends once the saved
 * surface (gWaterHeight) is less than 60.0 above the star. */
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

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* End of a collection, once the pose animation has finished: stops the sound
 * object, hides the star, gives up the map marker, destroys it (VS match) or
 * records it in the death table, and ends the cutscene (CUTSCENE_FLAG cleared
 * everywhere, event bits 0x1e and 0x1d cleared). */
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

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* Builds the model matrix for this frame. Kind 8 sits at its position. A
 * matrix pointer in the unnamed dActor_c word at +0xc8 is copied as it is.
 * Otherwise the star spins about Y by 0xc00 per frame, or, with the no-spin
 * flag, faces mPrevAngle.y and hangs 50.0 higher. The translucent model takes a
 * copy, then DrawShadow draws the shadow. */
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

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* Draws the star's shadow on the ground below it. Skipped while hidden,
 * flagged hidden or no-spin. The radius is 100.0 (160.0 for the Power Star)
 * times the scale, less 0.09375 per unit of height above mGroundY (at least
 * 1.0), never below 10.0; the shadow is 40.0 deeper than that height. */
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

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* The star's centre, written to *out. Cached in mCenter (Behavior zeroes
 * the cache each frame). Otherwise it multiplies the first bone's matrix with
 * a translation and Y rotation of the star, scales the result about the star's
 * position (<< 3) and raises Y by 13 times a word of the bone data at +0xc. */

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

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* Keeps trail effect 0x113 (mParticle[0]) 13.0 above the star. */
void daStar_c::UpdateTrailEffect() {
    Vector3 v;
    v.x = mPos.x;
    v.y = mPos.y;
    v.z = mPos.z;
    v.y += FX32_CONST(13);
    mParticle[0] = Particle::System::New(mParticle[0], kPtclStarTrail, v.x, v.y, v.z, 0, 0);
}

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* Collection effects: while the animation runs, effects 0x115 and 0x116
 * (mParticle[0], [1]) at the centre, raised 50.0 (except in
 * STATE_SPIN_AND_END), with the offset from the star scaled by the star's
 * scale. */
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

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* Pose effects: effect 0x2f (mParticle[0]) at the centre while the animation
 * plays from frame 2 on, and a one-shot effect 0x30 when frame 0x75 is
 * reached. */
void daStar_c::SpawnPoseEffects() {
    ModelBone *root;

    root = mAnmModel1.data.bones;

    if (!mAnmModel1.Finished() && (((u32)mAnmModel1.currFrame << 4) >> 0x10) >= STAR_POSE_FIRST_FRAME &&
        root->scaleX != 0) {
        struct Vector3 v1 = this->ComputeStarCenter();
        mParticle[0] = Particle::System::New(mParticle[0], kPtclStarPose, v1.x, v1.y, v1.z, 0, 0);
        return;
    }

    if (!mAnmModel1.WillHitFrame(0x75)) /* frame of the pose animation after which the star flies off */
        return;
    struct Vector3 v2 = this->ComputeStarCenter();
    Particle::System::NewSimple(kPtclStarPoseEnd, v2.x, v2.y, v2.z);
}

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* Keeps effect 0x114 (mParticle[2]) 13.0 above the star until mSparkleTimer
 * runs out. */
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

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* Silver star only: keeps trail effect 0x10e (mParticle[3]) at the centre. */
void daStar_c::UpdateSilverTrailEffect() {
    if (!IsActorID(this, ACTOR_SILVER_STAR))
        return;
    Vector3 v = this->ComputeStarCenter();
    mParticle[3] = Particle::System::New(mParticle[3], kPtclSilverStarTrail, v.x, v.y, v.z, 0, 0);
}

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* Does nothing (STATE_COLLECT_TALK calls it while the pose animation runs). */
void daStar_c::EmptyCollectTalkStep() {
}

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* Stops the sound object SpawnCollectSoundObj spawned: mode 1 zeroes its
 * mCounterLimit, mode 2 destroys it. mSoundObjID is cleared. */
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

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* Spawns sound object 6 once; mSoundObj6State records that it exists. */
void daStar_c::SpawnSoundObj6() {
    if (mSoundObj6State != SOUND_OBJ6_IDLE)
        return;
    if (SpawnSoundObj(STAR_SOUND_OBJ_AMBIENT))
        mSoundObj6State = STAR_SOUND_OBJ6_SPAWNED;
}

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* Re-arms SpawnSoundObj6 by setting mSoundObj6State back to 0xff. */
int daStar_c::RearmSoundObj6() {
    mSoundObj6State = SOUND_OBJ6_IDLE;
    return 1;
}

/* The marker was touched: plays sound 3/0x53, puts the marker on hold and
 * hides it, clears its touch volume and bursts effects 0x12c, 0x12d and 0x12e. */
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

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* Ground probe: casts down from 50.0 above the star and stores the floor
 * height in mGroundY (0x7fffffff when there is none). */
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

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* Camera placement from a StarCamera marker (actor 0xb1): looks at the star
 * from the position of the marker whose star id matches. Returns 1 when one
 * was found. */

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

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* Camera placement when no StarCamera marker exists: looks at the star and
 * tries up to 20 spots on a ring round it (a quarter turn per attempt,
 * stepping up or down by 300.0 or 600.0 every four) until the line from the
 * star to the spot is not blocked (dBgCh_Lin). After 20 failures the saved
 * camera position is used. */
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

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* Steps the camera cutscene (mCamSeq) while CUTSCENE_FLAG is set; 0xffff means
 * none. Step 0 saves the camera's look-at and position, then points it at the
 * star (StarCamera first, PlaceCameraOnRing as the fallback) and goes to 1.
 * Step 1 keeps looking at the star while it flies to its marker. Step 0x64 is
 * step 0 for the appearing star and goes to 0x65, which looks at the star
 * until it is fully shown or hidden, then jumps to 0x1b6. Every other step
 * counts up, so 0x1d6 (set by STATE_LAND) and 0x1b6 reach 0x1f4 after 30 and
 * 62 frames: that restores the saved view, and 0x1f5 ends the cutscene. */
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

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* Picks one of up to five free markers at random and links to it. A marker is
 * free when it is in state 3, or is in any state but 0 with hold set, and its
 * star no longer exists. */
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

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* Re-links the star to its marker: takes the marker's position. A marker in
 * state 3 hands over the star state it remembered (STATE_IDLE also stops the
 * motion). Any other marker is put back on show and the star waits hidden and
 * unpickable in STATE_WAIT_MARKER. */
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

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* The talk state the player is put in when it takes this star: 3 for star id
 * 8; 2 in a VS match, for the silver star and for a marker-placed star; 1 for
 * star id 0 and the levels IsCollectTalkLevel accepts; 0 otherwise. */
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

/* Once the eighth red coin is in (NumRedCoins() == 8) spawns this marker's
 * Power Star 120.0 above it. The star takes the map marker, remembers this
 * marker and gets the coin-reward flag. */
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

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* Sends the star looking for a new marker. With gate 0 it first spawns a score
 * popup 200.0 above the player. Sets the relink flag and picks a marker with
 * LinkRandomFreeMarker. */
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

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* Links the marker to star, copying its uniqueID, State and (when it has
 * one) death-table id; with 0 it forgets the star. */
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

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* Loads the silver star and score-number model files. */

void LoadSilverStarAndNumber(void)
{
    dExtSimpleModel_c::LoadFile(gSilverNumberModelFile);
    dExtSimpleModel_c::LoadFile(gSilverStarModelFile);
}

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* Releases the silver star and score-number model files. */

void UnloadSilverStarAndNumber(void)
{
    gSilverNumberModelFile.Release();
    gSilverStarModelFile.Release();
}

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* Called by the switch with its new state: 0 clears mBits.switchOn and, when
 * no cutscene is running, starts one (mCamSeq 0x64); anything else sets
 * switchOn. */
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

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* Collects the star for player arg without the pose: starts the cutscene bits,
 * spawns the sound object, stops the star, records the star as collected and
 * plays sound 0x2d. */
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

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* Once per star: looks for an ice block (actor 0x12) within 200.0 and, if one
 * is there, marks the star as inside it and tells the block. */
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

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* Spawns sound object 4 once and remembers it in mSoundObjID. It plays the
 * sound id PickCollectSoundID picks at volume arg. */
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

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* Kind 8 set-up (param1 & 0x7f == 0x7f): visible, no spin, plays its own
 * animation and goes straight to STATE_PLAY_AND_END. */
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

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* Kind 9 set-up (param1 & 0x7f == 0x6f): visible, no spin, star id 6, starts
 * in STATE_COLLECT_HOLD. */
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

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* Puts the appearing star back to nothing: scale 0, switch off, map marker
 * given up, appear and state timers cleared. */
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

/* The nine file-scope resource handles, in retail initializer order: five
   model files, then four animation files. */
ModelFile gPowerStarModelFile(ASSET_OBJ_STAR_BMD);
ModelFile gTransparentStarModelFile(ASSET_OBJ_STAR_KARA_BMD);
ModelFile gSilverStarModelFile(ASSET_OBJ_STAR_SILVER_BMD);
ModelFile gStarBaseModelFile(ASSET_STAR_BASE_BMD);
ModelFile gStarBoxModelFile(ASSET_STAR_BOX_BMD);
AnimFile gPowerStarGetAnimationFile(ASSET_OBJ_STAR_GET_BCA);
AnimFile gPowerStarSwimGetAnimationFile(ASSET_OBJ_STAR_SWIM_GET_BCA);
AnimFile gPowerStarWaitAnimationFile(ASSET_OBJ_STAR_WAIT_BCA);
AnimFile gPowerStarOpenAnimationFile(ASSET_OBJ_STAR_OPEN_BCA);

/* One pointer-to-member per State. mwcc cannot link-time-initialize them, so
   the initializer copies fourteen descriptor records in. */
StateHandler sPowerStarStates[14] = {
    &daStar_c::StateLaunch,       /* STATE_LAUNCH */
    &daStar_c::StateRise,         /* STATE_RISE */
    &daStar_c::StateFlyToMarker,  /* STATE_FLY_TO_MARKER */
    &daStar_c::StateLand,         /* STATE_LAND */
    &daStar_c::StateIdle,         /* STATE_IDLE */
    &daStar_c::StateCollectBegin, /* STATE_COLLECT_BEGIN */
    &daStar_c::StateCollectHold,  /* STATE_COLLECT_HOLD */
    &daStar_c::StateCollectTalk,  /* STATE_COLLECT_TALK */
    &daStar_c::StateBounce,       /* STATE_BOUNCE */
    &daStar_c::StateWaitMarker,   /* STATE_WAIT_MARKER */
    &daStar_c::StateTouched,      /* STATE_TOUCHED */
    &daStar_c::StateSaveMessage,  /* STATE_SAVE_MESSAGE */
    &daStar_c::StatePlayAndEnd,   /* STATE_PLAY_AND_END */
    &daStar_c::StateSpinAndEnd,   /* STATE_SPIN_AND_END */
};
