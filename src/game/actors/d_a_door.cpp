//cpp
/* daDoor_c -- the plain warp door (registry profile DOOR).
 *
 *   sCharIntroState  none                      / St_CharIntro_Main
 *               -- the exit sequence of UpdateCharIntro
 *   sStayClosedState  none                      / St_StayClosed_Main
 *               -- the closed door
 *   sTalkingToPlayerState  St_TalkingToPlayer_Init   / St_TalkingToPlayer_Main
 *               -- a message was shown
 *   sUnlockingWithStarState  St_UnlockingWithStar_Init / St_UnlockingWithStar_Main
 *               -- star door: TryTalkToDoor took
 *   sUnlockingWithKeyState  St_UnlockingWithKey_Init  / St_UnlockingWithKey_Main
 *               -- key door: TryTalkToKeyDoor took
 *   sOpenCloseState  St_OpenClose_Init         / St_OpenClose_Main
 *               -- the swing
 *   sCharChangeState  St_CharChange_Init        / St_CharChange_Main
 *               -- animation, character switch, then on into the swing
 *   sOpenCloseNearEndState  St_OpenClose_InitNearEnd  / St_OpenClose_Main
 *               -- the swing, starting 0x18 frames from its end
 *   sWaitState  none                      / St_Wait_Main
 *               -- wait for the countdown, then back to the closed door
 *
 *
 * It replaces the one-function sources for _ZN8daDoor_cD1Ev,
 * _ZN8daDoor_cD0Ev, the 24 helpers (each of those sources was named for the
 * address it held; config/tu_manifest.d/ov100/daDoor_c.json still lists them
 * under legacy_source),
 * _ZN8daDoor_c16CleanupResourcesEv, _ZN8daDoor_c16OnPendingDestroyEv,
 * _ZN8daDoor_c6RenderEv, _ZN8daDoor_c8BehaviorEv,
 * _ZN8daDoor_c13InitResourcesEv and daDoor_c_classInit. Each member keeps
 * the provenance notes its source carried.
 *
 * `#pragma defer_codegen off` keeps this file in ROM order.
 *
 * The helpers are real daDoor_c members now: every state-table entry is a
 * pointer-to-member into this class, and the rest are called on the door.
 *
 * comment leftovers:
 * - IsKuppaMsgBgmOver / FadeOutKuppaMsgBgm / UpdateKuppaMsgBgm /
 *   StartKuppaMsgBgm are static: they take no door.
 * - the callees with Fix12<int> parameters (Sound, dExtAnmModel_c::SetAnim),
 *   the SaveData, Sound::PlayCharVoice and dExtFrameCtrl_c::LoadFile calls, and the
 *   dExtSimpleModel_c loaders InitResources calls stay spelled as mangled extern-C free
 *   functions.
 * - dActor_c's mScale and mAngle.x/.z carry other things for a door
 *   (the player's position in the door's frame, and two area ids), and
 *   mSpeed holds the message position; the base name cannot change on
 *   one derived class's evidence, so the functions that read it describe
 *   it in their own comments.
 * - the sound ids other than the two swing pairs, the message ids, camera
 *   flag bits 0xc00 (not in include/dCamera_c.h) and SaveData flags2 bit 16 stay
 *   numbers; their meanings are not recovered here.
 * - the six door offsets are function-local static Vector3s: the player's
 *   front and back, the key spawn, the two enter offsets, and the spawn nudge.
 * - the state tables and the helpers that take one are declared
 *   daDoor_StateRecord; mState stays void * because daDoor_c::SetState
 *   installs the record by address.
 */

/* Runtime asset handles. IDs below 0x8000 index overlay 0's file table;
   0x9c00 + n is file n of ARCHIVE/ar1.narc. */
enum daDoor_c_AssetId {
    ASSET_OBJ_DOOR0_STAR_BMD = 0x043e,
    ASSET_OBJ_DOOR0_STAR1_BMD = 0x043f,
    ASSET_OBJ_DOOR0_STAR10_BMD = 0x0440,
    ASSET_OBJ_DOOR0_STAR3_BMD = 0x0441,
    ASSET_OBJ_DOOR1_BMD = 0x0443,
    ASSET_OBJ_DOOR2_BORO_BMD = 0x0444,
    ASSET_OBJ_DOOR4_YAMI_BMD = 0x0445,
    ASSET_OBJ_DOOR5_HORROR_BMD = 0x0446,
    ASSET_DOOR_OPEN_BCA = 0x9c08,
    ASSET_OBJ_DOOR0_BMD = 0x9c09,
    ASSET_OBJ_DOOR0_KEYHOLE_BMD = 0x9c0a,
    ASSET_OBJ_DOOR3_TETSU_BMD = 0x9c0b
};

#pragma defer_codegen off

#include "daDoor_c.h"
#include "daPly_c.h"
#include "SaveData.h"
#include "types.h"
#include "common.h"
#include "SharedFilePtr.h"
#include "dCamera_c.h"
#include "daObjKey_c.h"
#include "dExtSimpleModel_c.h"
#include "dExtFrameCtrl_c.h"
#include "dActor_c.h"
#include "Sound.h"
#include "nitro/fx/fx.h"
#include "math/CalcLib.h"
#include "math/MtxStack.h"
#include "sound_data.h"
#include "player_talk_ids.h"

/* The vector temps below are VecFx32: a stack Vector3 would run its destructor. */
/* One entry of gDoorVariantTable, indexed by param1 (the variant). */
struct DoorVariantInfo {
    ModelFile *file;        /* 0x0: the door model */
    ModelFile *keyFile;     /* 0x4: a decoration model hung on the door, or
                                null (see mKeyModel) */
    s8 starsNeeded;         /* 0x8: >= 0: a star door, the star count it needs */
    s8 keyIndex;            /* 0x9: >= 0: a key door, the key's index */
    s8 flagShift;           /* 0xa: the door's bit position in the save flags
                                (DoorSaveFlag below); -1 for the variants that
                                carry no star or key */
    s8 pad_b;
    s16 msg; /* 0xc: the message shown when it stays shut */
    s16 pad_e;
};

/* Variants of the door (param1 once InitResources has shifted it down). */
enum DoorVariant {
    DOOR_FIRST_KEY_MODEL = 9,  /* 9..0xd: InitResources loads key models for
                                   these, and mKeyModelIdx is param1 - 8
                                   (zeroed again for 0xc) */
    DOOR_LAST_KEY_MODEL = 0xd, /* the upper bound of that range; also the one
                                   variant that skips the character switch and
                                   uses TryExitWhiteDoorWithStar */
    DOOR_ALT_SOUND = 0x10      /* plays the _ALT swing sounds below */
};

/* Sound ids the swing plays through PlayBank3SoundAtPosition (the sound is placed at the
   door's camera-space position). Named by when they play; what the
   cartridge called them is not recovered. */
enum DoorSound {
    SND_SWING_START = 4,     /* St_OpenClose_Init: the swing is starting */
    SND_SWING_END = 5,       /* the door animation has finished (also in
                                   St_OpenClose_Main, as the area changes) */
    SND_SWING_START_ALT = 6, /* the same two for DOOR_ALT_SOUND */
    SND_SWING_END_ALT = 7
};

/* Bits of the save flags (gSaveBlock.file.flags1) the door uses. The shift is
   DoorVariantInfo::flagShift, except for the key bit, which is shifted by
   DoorVariantInfo::keyIndex. */
enum DoorSaveFlag {
    DOOR_SAVE_HAVE_KEY = 2,          /* << keyIndex: with it set the door offers
                                        TryTalkToKeyDoor; read here as "the
                                        player holds that key" */
    DOOR_SAVE_KEY_UNLOCKED = 0x100,  /* << flagShift: set by the key door's
                                        execute state; St_StayClosed_Main
                                        then lets the player straight through */
    DOOR_SAVE_STAR_UNLOCKED = 0x8000 /* << flagShift: set by the star door's
                                        execute state, with the same effect */
};

/* dCamera_c::mFlags bits the door sets when a swing starts (St_OpenClose_Init)
   and clears near and at its end. Not documented in include/dCamera_c.h. */
#define DOOR_CAMERA_FLAGS 0xc00

/* ov089's OBJ_KEY (symbols/actor_debug_names.tsv: 282), which a key door
   spawns beside the player. */
enum { ACTOR_OBJ_KEY = 0x11a };

#define DOOR_POS_SHIFT 3
#define DOOR_CHAR_ROOM_FRAMES 64
#define DOOR_VOLUME_RESTORE_FRAME 10 /* mTimer value at which the music volume comes back */
#define DOOR_DEBUT_FRAMES 120
#define DOOR_INTRO_BEFORE_END 0x28 /* the character intro starts this many frames before the animation ends */
#define DOOR_KEY_VOICE_BEFORE_END 0x1c
#define DOOR_END_BEFORE_END 0x18
#define DOOR_KEY_COLLECT_ANIM 2 /* SetCollectAnim's argument for the key beside the player */
#define DOOR_KUPPA_MSG 0x87 /* StartKuppaMsgBgm's argument */
#define DOOR_MSG_ARG 2 /* ShowMessage's last argument */
#define DOOR_RABBIT_KEY_INDEX 6 /* the door whose message depends on the glowing rabbits */
#define DOOR_STAR_KEY_INDEX 5
#define DOOR_MSG_RABBITS_FOUND 0x28
#define DOOR_MSG_RABBITS_MISSING 0x23
#define DOOR_MSG_NEED_KEY 0x17
#define DOOR_ANY_KEY_BITS 0xbe /* flags1 bits 1 to 5 and 7: DOOR_SAVE_HAVE_KEY << key index */
#define DOOR_LAST_PLAIN_KEY_MODEL 0xb /* with DOOR_FIRST_KEY_MODEL, the variants checked against the key bits */
#define DOOR_KEY_MODEL_BIAS 7 /* UnloadKeyModels takes the variant minus this */
#define DOOR_KEY_IDX_BIAS 8 /* mKeyModelIdx is the variant minus this */
#define DOOR_KEY_MODEL_SKIPPED 0xc /* the variant whose mKeyModelIdx is reset to 0 */

/* One state: the 16-byte {enter, execute} pointer-to-member pair
   sCharIntroState .. sWaitState are built from. The player is
   handed over as an int. */
typedef int (daDoor_c::*daDoor_StatePmf)(int);
struct daDoor_StateRecord {
    daDoor_StatePmf enter;   /* 0x0 -- called by SetState */
    daDoor_StatePmf execute; /* 0x8 -- called by Behavior every frame */
};

struct Vector3_16;

/* Defined below, called before their definitions. These four are the shared
   countdown helpers -- free functions, not members: d_a_ply_methods.cpp, daMugenBGM_c
   and d_a_star_gate.cpp call them too, and none takes the door. */
extern "C" unsigned int Sound_PlayBank3_2D(unsigned int a);
void PlayBank3SoundAtPosition(unsigned int a, const Vector3 *b);
unsigned char NumStars(void);
extern "C" void ChangeArea(int areaID);
void ShowArea(int idx);
unsigned char IsAreaShowing(int idx);
void SetTouchScreenDelay(void);
void LoadKeyModels(int idx);
void UnloadKeyModels(int idx);
extern "C" {
int TryStartCharacterIntro(void *p);
int AngleDiff(int a, int b);
}

extern DoorVariantInfo gDoorVariantTable[19];
/* Latch: set (St_UnlockingWithKey_Init) when the door being opened has a nonzero
   mKeyModelIdx, cleared by St_CharIntro_Main; the swing and exit states
   branch on it. */
extern unsigned char gDoorCharacterIntroActive;
/* The shared countdown: ticked by UpdateKuppaMsgBgm, started by
   StartKuppaMsgBgm. */
extern unsigned short sKuppaMsgBgmCountdown[];
/* The null member the initializer copies for the states that have no enter
   member. */
extern daDoor_StatePmf __ptmf_null;

/* Indexed by mKeyModelIdx - 1: the character daDoor_c::St_CharChange_Main switches the
   player to. */
unsigned char sKeyModelCharacters[4] = {0x00, 0x01, 0x02, 0x00};

/* The camera, and the player array indexed by the current player id. */
extern dCamera_c *gCamera;
extern unsigned char gLocalPlayerId;
extern daPly_c *gPlayers[];
/* The current game mode. */
extern unsigned char gGameMode;
/* The next-level id (signed byte). */
extern signed char gNextSublevel;
/* The music and sub-channel volumes, both in fx32 (0x7f000 = 127.0). */
extern int gMusicVolume;
extern int gSubVolume;
extern Vector3 gZeroVector3;
extern ModelFile gPowerStarModelFile;
extern ModelFile gKoopaKeyModelFile;
/* ov089's key-model file table: eight ModelFile pointers in that overlay's
   .data, the table LoadKeyModels loads from (bounds-checked `idx >= 8`).
   src/game/actors/d_a_obj_key.cpp, home of LoadKeyModels and
   UnloadKeyModels, defines it. */
extern ModelFile *gKeyModelFiles[];

/* -------------------------------------------------------------------------- */
/* The eleven model handles and the animation handle, in static-initializer
   order: the initializer constructs each and registers its destructor.
   gDoorOpenAnimationFile is the one the helpers release and hand to
   dExtFrameCtrl_c::LoadFile. */
/* -------------------------------------------------------------------------- */
ModelFile gRegularDoorModelFile(ASSET_OBJ_DOOR0_BMD);
ModelFile gDoorKeyHoleModelFile(ASSET_OBJ_DOOR0_KEYHOLE_BMD);
ModelFile gObjDoor0StarModelFile(ASSET_OBJ_DOOR0_STAR_BMD);
ModelFile gObjDoor0Star1ModelFile(ASSET_OBJ_DOOR0_STAR1_BMD);
ModelFile gObjDoor0Star3ModelFile(ASSET_OBJ_DOOR0_STAR3_BMD);
ModelFile gObjDoor0Star10ModelFile(ASSET_OBJ_DOOR0_STAR10_BMD);
ModelFile gObjDoor1ModelFile(ASSET_OBJ_DOOR1_BMD);
ModelFile gObjDoor2BoroModelFile(ASSET_OBJ_DOOR2_BORO_BMD);
ModelFile gRustedMetalDoorModelFile(ASSET_OBJ_DOOR3_TETSU_BMD);
ModelFile gObjDoor4YamiModelFile(ASSET_OBJ_DOOR4_YAMI_BMD);
ModelFile gObjDoor5HorrorModelFile(ASSET_OBJ_DOOR5_HORROR_BMD);
AnimFile gDoorOpenAnimationFile(ASSET_DOOR_OPEN_BCA);

DoorVariantInfo gDoorVariantTable[19] = {
    {&gRegularDoorModelFile, 0, -1, -1, -1, 0, -1, 0},
    {&gRegularDoorModelFile, &gObjDoor0StarModelFile, -1, -1, -1, 0, -1, 0},
    {&gRegularDoorModelFile, &gObjDoor0Star1ModelFile, 1, -1, 0, 0, 25, 0},
    {&gRegularDoorModelFile, &gObjDoor0Star1ModelFile, 1, -1, 1, 0, 25, 0},
    {&gRegularDoorModelFile, &gObjDoor0Star3ModelFile, 3, -1, 2, 0, 26, 0},
    {&gRegularDoorModelFile, &gObjDoor0Star3ModelFile, 3, -1, 3, 0, 26, 0},
    {&gRegularDoorModelFile, &gObjDoor0Star10ModelFile, 8, -1, 4, 0, 27, 0},
    {&gRegularDoorModelFile, &gDoorKeyHoleModelFile, -1, 0, 0, 0, 24, 0},
    {&gRegularDoorModelFile, &gDoorKeyHoleModelFile, -1, 1, 1, 0, 24, 0},
    {&gRegularDoorModelFile, &gDoorKeyHoleModelFile, -1, 2, 2, 0, 32, 0},
    {&gRegularDoorModelFile, &gDoorKeyHoleModelFile, -1, 3, 3, 0, 33, 0},
    {&gRegularDoorModelFile, &gDoorKeyHoleModelFile, -1, 4, 4, 0, 34, 0},
    {&gRegularDoorModelFile, &gDoorKeyHoleModelFile, -1, 5, 5, 0, 24, 0},
    {&gRegularDoorModelFile, &gDoorKeyHoleModelFile, -1, 6, 6, 0, 24, 0},
    {&gObjDoor1ModelFile, 0, -1, -1, -1, 0, -1, 0},
    {&gObjDoor2BoroModelFile, 0, -1, -1, -1, 0, -1, 0},
    {&gRustedMetalDoorModelFile, 0, -1, -1, -1, 0, -1, 0},
    {&gObjDoor4YamiModelFile, 0, -1, -1, -1, 0, -1, 0},
    {&gObjDoor5HorrorModelFile, 0, -1, -1, -1, 0, -1, 0},
};

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
daDoor_StateRecord sStayClosedState = {__ptmf_null,
                                          (daDoor_StatePmf)&daDoor_c::St_StayClosed_Main};
daDoor_StateRecord sTalkingToPlayerState = {(daDoor_StatePmf)&daDoor_c::St_TalkingToPlayer_Init,
                                          (daDoor_StatePmf)&daDoor_c::St_TalkingToPlayer_Main};
daDoor_StateRecord sUnlockingWithStarState = {(daDoor_StatePmf)&daDoor_c::St_UnlockingWithStar_Init,
                                          (daDoor_StatePmf)&daDoor_c::St_UnlockingWithStar_Main};
daDoor_StateRecord sUnlockingWithKeyState = {(daDoor_StatePmf)&daDoor_c::St_UnlockingWithKey_Init,
                                          (daDoor_StatePmf)&daDoor_c::St_UnlockingWithKey_Main};
daDoor_StateRecord sOpenCloseState = {(daDoor_StatePmf)&daDoor_c::St_OpenClose_Init,
                                          (daDoor_StatePmf)&daDoor_c::St_OpenClose_Main};
daDoor_StateRecord sCharChangeState = {(daDoor_StatePmf)&daDoor_c::St_CharChange_Init,
                                          (daDoor_StatePmf)&daDoor_c::St_CharChange_Main};
daDoor_StateRecord sOpenCloseNearEndState = {(daDoor_StatePmf)&daDoor_c::St_OpenClose_InitNearEnd,
                                          (daDoor_StatePmf)&daDoor_c::St_OpenClose_Main};
daDoor_StateRecord sWaitState = {__ptmf_null, (daDoor_StatePmf)&daDoor_c::St_Wait_Main};
daDoor_StateRecord sCharIntroState = {__ptmf_null,
                                          (daDoor_StatePmf)&daDoor_c::St_CharIntro_Main};

/* recovered: real C++ destructor -- the compiler emits the whole body.
 *
 * Store this class's vtable over the one the base constructor left, destroy
 * mModel, then run dActor_c's destructor; D0 adds the inline operator
 * delete. All of it follows from `struct daDoor_c : dActor_c` and the member
 * types in the header. */
daDoor_c::~daDoor_c() {}

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* State sCharIntroState, execute member. Once UpdateCharIntro lets the player
   out (it returns 0), clear the gDoorCharacterIntroActive latch, call
   SaveData::SetCharacterIntro(mKeyModelIdx - 1) (or, for variant 0xd,
   Sound::ChangeMusicVolume(0x7f, 0xcb33 = 12.7 as fx32)) and go to state
   sStayClosedState. The player is taken as the int the member-pointer call
   passes. Was a C source. */
int daDoor_c::St_CharIntro_Main(int p) {
    if (!UpdateCharIntro((daPly_c *)p)) {
        gDoorCharacterIntroActive = 0;
        if (param1 != DOOR_LAST_KEY_MODEL) {
            SaveData::SetCharacterIntro(mKeyModelIdx - 1);
        } else {
            Sound::ChangeMusicVolume(SOUND_VOLUME_MAX, FX32_CONST(12.7));
        }
        SetState(&sStayClosedState, p);
    }
    return 1;
}

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* State sWaitState, execute member. Go to state sStayClosedState once
   FadeOutKuppaMsgBgm reports the shared countdown done. Was a C source. */
int daDoor_c::St_Wait_Main(int a1) {
    if (daDoor_c::FadeOutKuppaMsgBgm()) {
        SetState(&sStayClosedState, a1);
    }
    return 1;
}

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* State sCharChangeState, execute member. Run the door animation; once it has
   finished, and while mTimer is zero:
     - variants other than 0xd switch the player to
       sKeyModelCharacters[mKeyModelIdx - 1] (character 3 when that is already
       the current character), daPly_c::SetRealCharacter. With the
       gDoorCharacterIntroActive latch set they also set the player's mHasNoCap,
       play sound 0x7e, set mTimer to 0x40 (64) and call
       Sound::ChangeMusicVolume(0, 0x19666 = 25.4 as fx32); with it clear
       they play sound 0x7f;
     - variant 0xd sets mTimer to 0x40, plays sound 0xa1 (latch set) or 0xa2
       and calls the same ChangeMusicVolume(0, ...);
   then play the swing-end sound. Next count mTimer down: at zero, send the
   player through with TryOpenDoor (given no state when the latch is
   set, which makes it skip CanEnterDoor) and, when that succeeds under the
   latch, open the big door; when it refuses, mTimer is left at 1. While it
   is still counting, variant 0xd with the latch clear calls
   ChangeMusicVolume(0x7f, 0xcb33) as mTimer reaches 0xa. Was a C source. */
int daDoor_c::St_CharChange_Main(daPly_c *pl) {
    mModel.Advance();
    if (mModel.Finished() != 0) {
        if (mTimer == 0) {
            if (param1 != DOOR_LAST_KEY_MODEL) {
                unsigned int ch = sKeyModelCharacters[mKeyModelIdx - 1];
                if (ch == gSaveBlock.file.mCharacter)
                    ch = SAVE_CHAR_YOSHI;
                pl->SetRealCharacter(ch);
                if (gDoorCharacterIntroActive != 0) {
                    pl->mHasNoCap = 1;
                    Sound_PlayBank3_2D(NCS_SE_SCT_ENTER_CHARROOM);
                    mTimer = DOOR_CHAR_ROOM_FRAMES;
                    Sound::ChangeMusicVolume(0, FX32_CONST(25.4)); /* 25.4 as fx32 */
                } else {
                    Sound_PlayBank3_2D(NCS_SE_SCT_ENTER_CHARROOM_1);
                }
            } else {
                mTimer = DOOR_CHAR_ROOM_FRAMES;
                if (gDoorCharacterIntroActive != 0)
                    Sound_PlayBank2_2D(NCS_SE_SYS_EMPTY_ROOM);
                else
                    Sound_PlayBank2_2D(NCS_SE_SYS_EMPTY_ROOM_1);
                Sound::ChangeMusicVolume(0, FX32_CONST(25.4));
            }
            PlayBank3SoundAtPosition(param1 == DOOR_ALT_SOUND ? SND_SWING_END_ALT : SND_SWING_END,
                          &mCamSpacePos);
        }
        if (DecIfAbove0_Byte(&mTimer) == 0) {
            void *r1 = gDoorCharacterIntroActive != 0 ? 0 : &sOpenCloseState;
            if (TryOpenDoor(r1, pl) != 0) {
                if (gDoorCharacterIntroActive != 0)
                    pl->OpenBigDoor();
            } else {
                mTimer += 1;
            }
        } else {
            if (gDoorCharacterIntroActive == 0 && mTimer == DOOR_VOLUME_RESTORE_FRAME && param1 == DOOR_LAST_KEY_MODEL) {
                Sound::ChangeMusicVolume(SOUND_VOLUME_MAX, FX32_CONST(12.7));
            }
        }
    }
    return 1;
}

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* State sCharChangeState, enter member. Open the big door, zero mTimer and carry on
   through St_OpenClose_Init. Was a C source. */
void daDoor_c::St_CharChange_Init(daPly_c *r1) {
    r1->OpenBigDoor();
    mTimer = 0;
    St_OpenClose_Init(r1, 0);
}

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* States sOpenCloseState and sOpenCloseNearEndState, execute member: the door swinging. Under the
   gDoorCharacterIntroActive latch, once the current frame is past the animation's
   frame count minus 0x28 (40) it runs UpdateCharIntro every frame. When
   the animation finishes it goes to state sCharIntroState (latch set) or
   sStayClosedState, stores the area id on the far side (the low byte of
   mAngle.x when mScale.z is negative, else of mAngle.z -- see Render) as the
   player's mAreaId and ChangeArea's it, clears the DOOR_CAMERA_FLAGS camera
   bits and plays the swing-end sound. Before the end: with a nonzero
   mKeyModelIdx, on the frame 0x1c (28) from the end it clears the camera
   bits and plays the character voice (or, for variant 0xd with the latch
   clear, the player's Mamma Mia sound); otherwise, on the frame 0x18 (24)
   from the end, it sends the camera behind the player (dCamera_c::GoBehindPlayer
   with the current player id) and, when the next-level id is not negative,
   zeroes the animation's speed. */
int daDoor_c::St_OpenClose_Main(daPly_c *player) {
    mModel.Advance();
    if (gDoorCharacterIntroActive != 0) {
        int f = mModel.currFrame;
        if ((unsigned)(f << 4) >> 16 > (u16)(mModel.GetFrameCount() - DOOR_INTRO_BEFORE_END))
            UpdateCharIntro(player);
    }

    if (mModel.Finished() != 0) {
        int t;
        if (gDoorCharacterIntroActive != 0)
            SetState(&sCharIntroState, (int)player);
        else
            SetState(&sStayClosedState, (int)player);
        if (mScale.z < 0)
            t = mAngle.x;
        else
            t = mAngle.z;
        t = (s8)t;
        player->mAreaId = t;
        ChangeArea(t);
        {
            gCamera->mFlags &= ~DOOR_CAMERA_FLAGS;
        }
        PlayBank3SoundAtPosition(param1 == DOOR_ALT_SOUND ? SND_SWING_END_ALT : SND_SWING_END, &mCamSpacePos);
    } else if (mKeyModelIdx != 0) {
        if (mModel.WillHitFrame((u16)(mModel.GetFrameCount() - DOOR_KEY_VOICE_BEFORE_END)) != 0) {
            gCamera->mFlags &= ~DOOR_CAMERA_FLAGS;
            if (param1 != DOOR_LAST_KEY_MODEL) {
                Sound::PlayCharVoice(gSaveBlock.file.mCharacter, NCS_SE_VO_AFTER_CHG, mCamSpacePos);
            } else if (gDoorCharacterIntroActive == 0) {
                player->PlayMammaMiaSound();
            }
        }
    } else {
        if (mModel.WillHitFrame((u16)(mModel.GetFrameCount() - DOOR_END_BEFORE_END)) != 0) {
            if (gNextSublevel >= 0)
                mModel.speed = 0;
            gCamera->GoBehindPlayer(gLocalPlayerId);
        }
    }
    return 1;
}

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* State sOpenCloseNearEndState, enter member: start the door animation 0x18 (24) frames
   from its end (the current frame is 20.12, hence the << 12) and zero mTimer.
   Was a C source. */
int daDoor_c::St_OpenClose_InitNearEnd() {
    int n = mModel.GetFrameCount();
    int f = ((unsigned short)(n - DOOR_END_BEFORE_END)) << 12;
    mModel.currFrame = f;
    mTimer = 0;
    return 1;
}

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* State sOpenCloseState, enter member (and what St_CharChange_Init carries on
   with): rewind the door animation, show both areas the door joins (the low
   bytes of mAngle.x and mAngle.z), set the camera flag bits DOOR_CAMERA_FLAGS,
   play the swing-start sound and zero mTimer. Was a C source, which read the
   two area halfwords through an inline helper; St_CharChange_Init calls it
   with the player and a third argument it never reads. */
int daDoor_c::St_OpenClose_Init(daPly_c *pl, int unused) {
    mModel.currFrame = 0;
    ShowArea((signed char)mAngle.x);
    ShowArea((signed char)mAngle.z);
    gCamera->mFlags |= DOOR_CAMERA_FLAGS;
    PlayBank3SoundAtPosition((param1 == DOOR_ALT_SOUND) ? SND_SWING_START_ALT : SND_SWING_START,
                  &mCamSpacePos);
    mTimer = 0;
    return 1;
}

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* State sUnlockingWithKeyState, execute member. Once daPly_c::IsUnlockingKeyDoor returns 0, set
   this door's DOOR_SAVE_KEY_UNLOCKED save-flag bit and go to state
   sStayClosedState. */
int daDoor_c::St_UnlockingWithKey_Main(daPly_c *a2) {
    if (!a2->IsUnlockingKeyDoor()) {
        signed char sh =
            (((signed char *)gDoorVariantTable) +
             (param1
              << 4))[0xa]; /* flagShift; the array-indexed spelling compiles to a different load */
        gSaveBlock.file.flags1 |= DOOR_SAVE_KEY_UNLOCKED << sh;
        SetState(&sStayClosedState, (int)a2);
    }
    return 1;
}

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* State sUnlockingWithKeyState, enter member. Open the big door, place the player at the
   door's front or back (PlacePlayer, offsets (75, 0, 110) and
   (75, 0, -110) units from the door), and spawn an OBJ_KEY (param1 = the
   door's key index) at (-76, 0, 109) units from the player, rotated by the
   player's facing, then start the key's animation 2 through
   SetCollectAnim. A nonzero mKeyModelIdx sets the
   gDoorCharacterIntroActive latch. Was a C source. */
int daDoor_c::St_UnlockingWithKey_Init(daPly_c *p) {
    Vector3 pos;
    DoorVariantInfo *e;

    p->OpenBigDoor();

    /* 75 units forward and 110 to the side, or 110 the other way. */
    static Vector3 sFrontOff(FX32_CONST(75), 0, FX32_CONST(110));
    static Vector3 sBackOff(FX32_CONST(75), 0, -FX32_CONST(110));

    PlacePlayer(p, &sFrontOff, &sBackOff);

    /* Key sits 76 units back and 109 to the side of the player. */
    static Vector3 sKeyOff(-FX32_CONST(76), 0, FX32_CONST(109));

    e = &gDoorVariantTable[param1];

    Vec3_RotateYAndTranslate(&pos, &p->mPos, p->mAngle.y, &sKeyOff);

    {
        void *actor = dActor_c::Spawn(ACTOR_OBJ_KEY, e->keyIndex, pos, &p->mAngle, p->mAreaId, -1);
        if (actor != 0) {
            ((daObjKey_c *)actor)->SetCollectAnim(DOOR_KEY_COLLECT_ANIM);
        }
    }

    if (mKeyModelIdx != 0) {
        gDoorCharacterIntroActive = 1;
    }

    return 1;
}

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* State sUnlockingWithStarState, execute member. Unless the player is opening the door
   with a star, set this door's DOOR_SAVE_STAR_UNLOCKED save-flag bit and
   send the player through (state sOpenCloseState). */
int daDoor_c::St_UnlockingWithStar_Main(daPly_c *a2) {
    if (!a2->IsOpeningDoorWithStar()) {
        signed char sh =
            (((signed char *)gDoorVariantTable) +
             (param1
              << 4))[0xa]; /* flagShift; the array-indexed spelling compiles to a different load */
        gSaveBlock.file.flags1 |= DOOR_SAVE_STAR_UNLOCKED << sh;
        TryOpenDoor(&sOpenCloseState, a2);
    }
    return 1;
}

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* State sUnlockingWithStarState, enter member: does nothing. Was a C source. */
int daDoor_c::St_UnlockingWithStar_Init() {
    return 1;
}

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* State sTalkingToPlayerState, execute member. Tick the shared countdown; once
   daPly_c::GetTalkState() returns -1 and the player has left the door's box,
   go to state sWaitState. Was a C source. */
int daDoor_c::St_TalkingToPlayer_Main(daPly_c *r1) {
    daDoor_c::UpdateKuppaMsgBgm();
    if (r1->GetTalkState() == PLAYER_TALK_NONE) {
        if (IsInFrontOfPlayer(r1) == 0) {
            SetState(&sWaitState, (int)r1);
        }
    }
    return 1;
}

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* State sTalkingToPlayerState, enter member. Play sound 0xb8 at the door and start the
   shared countdown at 0x87 (135). Was a C source. */
int daDoor_c::St_TalkingToPlayer_Init() {
    PlayBank3SoundAtPosition(NCS_SE_SCT_KPP_MESSAGE_MUTE, &mCamSpacePos);
    daDoor_c::StartKuppaMsgBgm(DOOR_KUPPA_MSG);
    return 1;
}

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* State sStayClosedState, execute member: the closed door. When the player is in its
   box (IsInFrontOfPlayer), decide:
     - a star door (starsNeeded >= 0) that is not yet unlocked, with fewer
       stars than it needs: show its message (when IsKuppaMsgBgmOver
       allows one) and go to state sTalkingToPlayerState; with enough stars,
       call TryTalkToDoor(0) and go to sUnlockingWithStarState;
     - a key door (keyIndex >= 0) that is not yet unlocked: with
       DOOR_SAVE_HAVE_KEY << keyIndex set, call TryTalkToKeyDoor and go to
       sUnlockingWithKeyState; without it, show a message and go to
       sTalkingToPlayerState. The message is 0x28 or 0x23 for key index 6 (by
       whether NumGlowingRabbitsFound is nonzero); otherwise the entry's
       message when the variant is 9..0xb or any of the flags1 bits 0xbe is
       set, else message 0x17. After the message for key index 5, flags2 bit
       16 is also set;
     - anything else: the player goes through (TryOpenDoor), into
       sCharChangeState for a nonzero mKeyModelIdx, else
       sOpenCloseState.
   Where ShowMessage, TryTalkToDoor or TryTalkToKeyDoor returns 0, control
   goes to the last case. The message position is mSpeed (see
   InitResources). Was a C source. */
int daDoor_c::St_StayClosed_Main(daPly_c *b) {
    DoorVariantInfo *entry;

    if (IsInFrontOfPlayer(b)) {
        entry = &gDoorVariantTable[param1];
        if (entry->starsNeeded >= 0) {
            if ((gSaveBlock.file.flags1 & (DOOR_SAVE_STAR_UNLOCKED << entry->flagShift)) == 0) {
                if (NumStars() < entry->starsNeeded) {
                    if (daDoor_c::IsKuppaMsgBgmOver() == 0)
                        return 1;
                    if (b->ShowMessage(*this, entry->msg, &mSpeed, 0, DOOR_MSG_ARG) != 0) {
                        SetState(&sTalkingToPlayerState, (int)b);
                        return 1;
                    }
                } else if (b->TryTalkToDoor(0) != 0) {
                    SetState(&sUnlockingWithStarState, (int)b);
                    return 1;
                }
            }
        } else {
            int e9 = entry->keyIndex;
            if (e9 >= 0) {
                int val = gSaveBlock.file.flags1;
                if ((val & (DOOR_SAVE_KEY_UNLOCKED << entry->flagShift)) == 0) {
                    if ((val & (DOOR_SAVE_HAVE_KEY << e9)) == 0) {
                        if (daDoor_c::IsKuppaMsgBgmOver() == 0)
                            return 1;
                        {
                            int msg;
                            if (entry->keyIndex == DOOR_RABBIT_KEY_INDEX) {
                                msg = SaveData::NumGlowingRabbitsFound() ? DOOR_MSG_RABBITS_FOUND : DOOR_MSG_RABBITS_MISSING;
                            } else {
                                int idx2 = param1;
                                int sel = 1;
                                int inRange =
                                    (unsigned)idx2 >= DOOR_FIRST_KEY_MODEL && (unsigned)idx2 <= DOOR_LAST_PLAIN_KEY_MODEL;
                                if (!inRange) {
                                    if (!(gSaveBlock.file.flags1 & DOOR_ANY_KEY_BITS))
                                        sel = 0;
                                }
                                msg = sel ? entry->msg : DOOR_MSG_NEED_KEY;
                            }
                            if (b->ShowMessage(*this, (short)msg, &mSpeed, 0, DOOR_MSG_ARG) != 0) {
                                SetState(&sTalkingToPlayerState, (int)b);
                                if (entry->keyIndex == DOOR_STAR_KEY_INDEX)
                                    gSaveBlock.file.flags2 |= FILE_FLAGS2_KEY_DOOR_5_MESSAGE_SHOWN;
                                return 1;
                            }
                        }
                    } else if (b->TryTalkToKeyDoor() != 0) {
                        SetState(&sUnlockingWithKeyState, (int)b);
                        return 1;
                    }
                }
            }
        }
        TryOpenDoor((mKeyModelIdx != 0) ? &sCharChangeState : &sOpenCloseState, b);
    }
    return 1;
}

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* 1 when the shared countdown is zero, the music volume gMusicVolume is at
   0x7f000 (127.0 as fx32) and the sub-channel volume gSubVolume is
   zero. Was a C source. */
int daDoor_c::IsKuppaMsgBgmOver() {
    return *sKuppaMsgBgmCountdown == 0 && gMusicVolume == (SOUND_VOLUME_MAX << 12) && gSubVolume == 0;
}

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* Tick the shared countdown (UpdateKuppaMsgBgm); when it is done, call
   Sound::PlaySub(NCS_BGM_KUPPAMSG, 0x7f, 0, 0x7222 = 7.13 as fx32, 0) and return its
   result, else 0. */
int daDoor_c::FadeOutKuppaMsgBgm() {
    int r = daDoor_c::UpdateKuppaMsgBgm();
    if (r == 0)
        return 0;
    return Sound::PlaySub(NCS_BGM_KUPPAMSG, SOUND_VOLUME_MAX, 0, FX32_CONST(7.1333), 0);
}

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* Tick the shared countdown sKuppaMsgBgmCountdown (DecIfAbove0_Short); while
   the ticked value is still nonzero, call Sound::PlaySub(NCS_BGM_KUPPAMSG, 0x14, 0x7f,
   0x15666 = 21.4 as fx32, 0). Returns 1 once the countdown is zero. Was a C
   source. */
int daDoor_c::UpdateKuppaMsgBgm() {
    int r = DecIfAbove0_Short(sKuppaMsgBgmCountdown);
    if (r) {
        Sound::PlaySub(NCS_BGM_KUPPAMSG, SOUND_VOLUME_DUCKED, SOUND_VOLUME_MAX, FX32_CONST(21.4), 0);
    }
    return sKuppaMsgBgmCountdown[0] == 0;
}

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* Start the shared countdown at v. Was a C source. */
void daDoor_c::StartKuppaMsgBgm(int v) {
    sKuppaMsgBgmCountdown[0] = v;
}

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* The exit timing, branching on the variant. Variant 0xd stores the 0/1
   result of daPly_c::TryExitWhiteDoorWithStar in mTimer. Every other variant
   is timed on mTimer: while it is zero it waits for TryStartCharacterIntro(player) to
   report the player ready, then plays sound 0x2b through Sound::PlaySub and
   sets mTimer to 0x78 (120); it then counts that down, plays sound 0x2b again
   and bumps mTimer to 1 on the frame the player is let out. Returns 0 on that
   frame (and, for variant 0xd, while mTimer is nonzero); 1 otherwise. Was a C
   source. */
int daDoor_c::UpdateCharIntro(daPly_c *player) {
    if (param1 != DOOR_LAST_KEY_MODEL) {
        if (mTimer == 0) {
            if ((player)->TryStartCharacterIntro() != 0) {
                Sound::PlaySub(NCS_BGM_DEBUT, 0, SOUND_VOLUME_MAX, FX32_CONST(21.4), 0);
                mTimer = DOOR_DEBUT_FRAMES;
            }
        } else if (DecIfAbove0_Byte(&mTimer) == 0) {
            Sound::PlaySub(NCS_BGM_DEBUT, SOUND_VOLUME_MAX, 0, FX32_CONST(7.1333), 0);
            mTimer += 1;
            return 0;
        }
    } else if (mTimer == 0) {
        mTimer = player->TryExitWhiteDoorWithStar();
    } else {
        return 0;
    }
    return 1;
}

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* Place the player at the door: offset a, facing the door's mAngle.y turned
   half round, when mScale.z > 0; offset b, facing mAngle.y, otherwise -- the new facing also copied to the player's
   mPrevAngle.y, and either offset rotated by mAngle.y about the door's
   position. Was a C source taking the door and the player as char *. */
void daDoor_c::PlacePlayer(daPly_c *pl, Vector3 *a, Vector3 *b) {
    Vector3 *v;
    if (mScale.z > 0) {
        pl->mAngle.y = mAngle.y + DEG(180);
        v = a;
    } else {
        pl->mAngle.y = mAngle.y;
        v = b;
    }
    pl->mPrevAngle.y = pl->mAngle.y;
    Vec3_RotateYAndTranslate(&pl->mPos, &mPos, mAngle.y, v);
}

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* Send the player through: unless no state was given (then
   sOpenCloseState is used without asking), the player must be able to
   enter from its side (daPly_c::CanEnterDoor, told whether mScale.z <= 0);
   place it through PlacePlayer with the offsets (0, 0, 100) and
   (0, 0, -100) units, go to the given state and call SetTouchScreenDelay.
   Returns 0 when the player cannot enter. */
int daDoor_c::TryOpenDoor(void *r5, daPly_c *r4) {
    if (r5 == 0) {
        r5 = &sOpenCloseState;
    } else if (r4->CanEnterDoor(mScale.z <= 0) == 0) {
        return 0;
    }
    /* 100 units to either side of the door. */
    static Vector3 sEnterPos(0, 0, FX32_CONST(100));
    static Vector3 sEnterNeg(0, 0, -FX32_CONST(100));
    PlacePlayer(r4, &sEnterPos, &sEnterNeg);
    SetState(r5, (int)r4);
    SetTouchScreenDelay();
    return 1;
}

static inline int Abs(int v) {
    return v < 0 ? -v : v;
}

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* 1 when the player is inside the door's box (the player's door-relative
   offset in mScale within 75, 50 and 110 units, bounds inclusive) and
   AngleDiff between the player's mAngle.y and the door's is below 0x2000 (45
   degrees) -- the door's mAngle.y when mScale.z is negative, half a turn from
   it otherwise. Was a C source. */
int daDoor_c::IsInFrontOfPlayer(daPly_c *r1) {
    int a;
    if (Abs(mScale.x) <= FX32_CONST(75) && Abs(mScale.y) <= FX32_CONST(50) && Abs(mScale.z) <= FX32_CONST(110)) {
        if (mScale.z < 0)
            a = mAngle.y;
        else
            a = mAngle.y + DEG(180);
        a = (short)a;
        if (AngleDiff(a, r1->mAngle.y) < DEG(45))
            return 1;
    }
    return 0;
}

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* The player's position in the door's frame (the offset from the door,
   rotated by minus mAngle.y), stored into the door's
   mScale, which a door does not use as a scale; returns the player
   (gPlayers[gLocalPlayerId], the current one). Was a C source. */
daPly_c *daDoor_c::CalculateRelativePlayerPos() {
    Vector3 v;
    daPly_c *r5 = gPlayers[gLocalPlayerId];
    Vec3_Sub(&v, &r5->mPos, &mPos);
    Vec3_RotateYAndTranslate(&mScale, &gZeroVector3, (-mAngle.y), &v);
    return r5;
}

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* Enter a state: store the address of the state table at +0x140 (mState) and
   call its enter member with the player, if it has one. */
int daDoor_c::SetState(void *p, int a2) {
    mState = p;
    daDoor_StateRecord *q = (daDoor_StateRecord *)mState;
    if (q->enter == 0)
        return 1;
    return (this->*q->enter)(a2);
}

/* vtable slot 3. `delete key` IS the ROM's `ldr r1,[r0]; ldr r1,[r1,#4];
 * blx r1` -- vtable slot 1, dExtSimpleModel_c's deleting destructor -- and it is also
 * where the doubled null check comes from: the explicit `if` emits one and
 * `delete` emits its own. */
s32 daDoor_c::CleanupResources() {
    DoorVariantInfo *e = &gDoorVariantTable[param1];
    dExtSimpleModel_c *key;
    e->file->Release();
    gDoorOpenAnimationFile.Release();
    key = mKeyModel;
    if (key != 0) {
        delete key;
        e->keyFile->Release();
    }
    if (mKeyFile != 0) {
        unsigned int v = param1;
        if (v >= DOOR_FIRST_KEY_MODEL && v <= DOOR_LAST_KEY_MODEL)
            UnloadKeyModels(v - DOOR_KEY_MODEL_BIAS);
        mKeyFile->Release();
    }
    return 1;
}

/* vtable slot 12. The ROM body is empty: the override exists only to
   occupy the slot. */
void daDoor_c::OnPendingDestroy() {}

/* vtable slot 9. Draw the door if either area it joins is showing, then
 * hand the door's bone transforms to the key model hanging off 0x138
 * (mKeyModel) and draw that too.
 *
 *   0x08c / 0x090   dActor_c::mAngle.x / mAngle.z, which a daDoor_c does NOT
 *                   use as angles: each holds a signed BYTE area id, one
 *                   per side (`ldrsh`, then sign-extended through byte
 *                   width before IsAreaShowing sees it). Only mAngle.y is a
 *                   real angle for this class.
 *   0x0e8           mModel.data.transforms, the door's own bone transform
 *                   array (dExtModel_c::data at +0x08, ModelComponents::
 *                   transforms at +0x0c).
 *
 * The two virtual calls are dExtSimpleModel_c's slot 4 Virtual10(Matrix4x3&) and slot
 * 5 Render(const VecFx32*), exactly what the ROM dispatches. */
s32 daDoor_c::Render() {
    if (IsAreaShowing((char)mAngle.x) != 0 || IsAreaShowing((char)mAngle.z) != 0) {
        dExtSimpleModel_c *key;
        mModel.Render(0);
        key = mKeyModel;
        if (key != 0) {
            key->Virtual10(*mModel.data.transforms);
            mKeyModel->Render(0);
        }
    }
    return 1;
}

/* vtable slot 6. Run the current state's execute member with the player.
 *
 * THE CALLBACK IS A daDoor_c MEMBER FUNCTION, and that is measured rather
 * than assumed: spelt as `void (daDoor_c::*)(int)` and called on the
 * daDoor_c directly, mwcc emits the ROM's full member-pointer dispatch --
 * `asr #1` on the stored offset, bit 0 tested for "this is a vtable index
 * rather than a direct address", both arms present. A cheaper
 * representation would have collapsed that sequence. */
s32 daDoor_c::Behavior() {
    int res = (int)CalculateRelativePlayerPos();
    daDoor_StateRecord *node = (daDoor_StateRecord *)mState;
    if (*&node->execute != 0) {
        (this->*(node->execute))(res);
    }
    return 1;
}

/* InitResources shifts param1 down in place with a read through this
   accessor. Spelt plainly (`param1 = param1 >> 0x10;`), 2004/b56
   value-numbers both sides together and materialises the address once --
   one instruction longer than the ROM, which keeps the offset folded into
   both accesses. */
inline u32 daDoor_c::GetParam1() const {
    return param1;
}

/* vtable slot 0. Was a C source taking the object explicitly.
 *
 * Shift param1 down to the variant; offset the door by (75, 0, 0) units
 * (0x4b000, rotated by mAngle.y); load the door model; in game
 * mode 0, pick and load the key-model file (mKeyFile, see the header); start
 * the door animation (speed 0x1000 = 1.0); build the model matrix from the
 * position >> 3 and mAngle.y and give it to the door model and, when the entry
 * has a second file, a freshly built key model; then choose the starting
 * state: sOpenCloseNearEndState if the player stands inside |mScale.x| <= 75,
 * |mScale.y| <= 50, |mScale.z| <= 500 units of the door (mScale is the
 * player's offset, set by CalculateRelativePlayerPos), else sStayClosedState.
 *
 * 0x05c/0x060/0x064 are mPos.x/.y/.z and 0x08e mAngle.y, so the opening call
 * moves the door by (75, 0, 0) units rotated by its own facing angle; the two
 * matrix stores are the same store to the door model and the key model.
 *
 * The block near the end writes mPos.x, mPos.y + 0xb4000 (180 units up) and
 * mPos.z into mSpeed. That vector is the one St_StayClosed_Main hands to
 * daPly_c::ShowMessage: a door reuses the velocity it never moves by as
 * the message position. Left spelt as dActor_c has it, because renaming
 * a base field on one derived class's evidence is a dActor_c change, not
 * a daDoor_c one. */
s32 daDoor_c::InitResources() {
    unsigned int idx;
    DoorVariantInfo *e;
    void *f;
    void *an;
    Vector3 scaledPos;
    int r4;
    int b;
    int x;
    int y;
    int z;

    /* The spawn word arrives packed: this door's variant index is param1's
       high halfword, and every later read of param1 is that index. */
    param1 = GetParam1() >> 0x10;

    /* 75 units along the door's facing. */
    static Vector3 sDoorOff(FX32_CONST(75), 0, 0);

    Vec3_RotateYAndTranslate(&mPos, &mPos, mAngle.y, &sDoorOff);

    idx = param1;
    e = &gDoorVariantTable[idx];
    f = dExtSimpleModel_c::LoadFile(*e->file);
    mModel.SetFile((BMD_File *)f, 1, 1);

    /* Only in game mode 0: pick the key-model file (mKeyFile) and load it. */
    b = gGameMode;
    b = b == 0;
    if (b != 0) {
        if (e->starsNeeded > 0) {
            mKeyFile = &gPowerStarModelFile;
        } else if (e->keyIndex >= 0) {
            unsigned int t = param1;
            if (t >= DOOR_FIRST_KEY_MODEL && t <= DOOR_LAST_KEY_MODEL) {
                mKeyModelIdx = (t - DOOR_KEY_IDX_BIAS);
                LoadKeyModels(mKeyModelIdx + 1);
                mKeyFile = gKeyModelFiles[mKeyModelIdx + 1];
                if (param1 == DOOR_KEY_MODEL_SKIPPED)
                    mKeyModelIdx = 0;
            } else {
                mKeyFile = &gKoopaKeyModelFile;
            }
        }
        if (mKeyFile != 0) {
            dExtSimpleModel_c::LoadFile(*mKeyFile);
        }
    }

    an = dExtFrameCtrl_c::LoadFile(gDoorOpenAnimationFile);
    mModel.SetAnim((BCA_File *)an, ANIM_PLAY_ONCE, FX32_ONE, 0);

    /* The model matrix takes the position >> 3. */
    Vec3_Asr(&scaledPos, &mPos, DOOR_POS_SHIFT);
    MtxStack::transS(scaledPos.x, scaledPos.y, scaledPos.z);
    MtxStack::YrotM(mAngle.y);
    mModel.mat4x3 = gScratchMtx;

    if (e->keyFile != 0) {
        mKeyModel = new dExtSimpleModel_c;
        f = dExtSimpleModel_c::LoadFile(*e->keyFile);
        mKeyModel->SetFile((BMD_File *)f, 1, -1);
        mKeyModel->mat4x3 = gScratchMtx;
    }

    {
        int w;
        y = mPos.y;
        z = mPos.z;
        x = mPos.x;
        w = y + FX32_CONST(180); /* 180 units up */
        mSpeed.x = x;
        mSpeed.y = w;
        {
            unsigned char bi = gLocalPlayerId;
            mSpeed.z = z;
            r4 = (int)gPlayers[bi];
        }
    }
    CalculateRelativePlayerPos();

    if (Abs(mScale.x) <= FX32_CONST(75) && Abs(mScale.y) <= FX32_CONST(50) && Abs(mScale.z) <= FX32_CONST(500))
        SetState(&sOpenCloseNearEndState, r4);
    else
        SetState(&sStayClosedState, r4);
    return 1;
}

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
daDoor_c *daDoor_c_classInit() {
    return new daDoor_c;
}
