//cpp
/* Mario, Luigi, Wario and Yoshi: the player actor in ov002, plus its static
 * initializer. ~daPly_c() is the key function, so this file
 * emits daPly_c's vtable, typeinfo and type name.
 * defer_codegen stays off, keeping .text in source order.
 * Local optimization pragmas and some copy/reload forms are load-bearing.
 * Evidence: config/tu_manifest.d/ov002/daPly_c.json, notes/data/class-facts/daPly_c.json; measured limits: notes/experiments/player-readability-1014.json.
 *
 * Leftover:
 * - Sound::PlayBank0(NCS_SE_PT_GO_UP, c + 0x74) still passes the camera-space vector
 *   as a raw pointer. The following mStateArg store is an int-cast of the
 *   address; the member spelling of that store is short.
 * - One ChangeState passes (int)St_Fall.
 * - __register_global_object is the C++ runtime's
 *   destructor registration. Five function-local Vector3 offsets are real statics;
 *   mwcc emits their guards, stores and ~Vector3() registration.
 * - Helpers whose r0 is the player are daPly_c members, still named by
 *   address, including the five other classes also call (the stage, the
 *   signs, the camera, the 1-up and Yoshi egg, Lakitu and Luigi).
 *   Player_StartCollect, Player_UpdateLuigiScuttle and Player_UpdateJumpGravity stay
 *   free: each address is a static {ptr,0} slot, and the member form emits
 *   a dynamic initializer. Player_RenderMirrorReflection takes a model, not the player.
 *   Player_RotateToonTable rotates
 *   sRainbowToonTable, which has no recovered name.
 * - pad_6da is a byte InitResources writes and nothing reads; it has no
 *   honest name.
 * - The eight `MTX_MultVec43(&bone->t, ...)` calls read a bone matrix's
 *   translation row t, which is the SDK's POD VecFx32 (math/Matrix.h), and
 *   write a Vector3 local. The file's own MTX_MultVec43 declaration takes
 *   the SDK's VecFx32 for both vectors, so the row passes as it is and the
 *   Vector3 destination converts to its VecFx32 base.
 * - daPly_c:: methods with no body-local externs carry no extern "C"
 *   wrapper (288 definitions); the remaining 212 keep it: the block gives C
 *   linkage to body-local externs. Externs declared once at file scope below
 *   take their definition's own prototype where src/ defines them, else the
 *   spelling every body copy agreed on. The ones left in bodies reproduce
 *   under no single declaration, or a header this file does not include
 *   declares them (S42 spelling drift); settling each is matching work.
 *   The wrapper never reaches the method itself -- [dcl.link]/4 makes a C
 *   language linkage ignored for a class member's name and for the function
 *   type of a member function -- so on a method that declares nothing in its
 *   body it is inert, and mwccarm 2.0/b56 emits the identical object without
 *   it (measured: whole-object SHA-256 unchanged over all 44 removals).
 */

#pragma defer_codegen off

#define VECTOR3_DECLARE_STRUCTORS
#include "KuppaScript.h"
#include "GameMode.h"
#include "sound_data.h"
#include "types.h"
#include "Vector3s.h"
#include "ParticleIds.h"
#include "common.h"
#include "daPly_c.h"
#include "EndingFlyPoint.h"
#include "SpawnInfo.h"
#include "dExtAnm2Model_c.h"
#include "PlayerInput.h"
#include "private/controller_input.h"
#include "dFdColor_c.h"
#include "SharedFilePtr.h"
#include "LevelRng.h"
#include "PathPtr.h"
#include "Particle__System.h"
#include "SurfaceInfo.h"
#include "dBgCh_Gnd.h"
#include "dBgCh_Lin.h"
#include "dBgCh_Actr.h"
#include "Sound.h"
#include "math/CalcLib.h"
#include "dCamera_c.h"
#include "SaveData.h"
#include "Timer.h"
#include "daObj1UpLogo_c.h"
#include "daOwl_c.h"
#include "daShl_c.h"
#include "daSoundObj_c.h"
#include "daTor_c.h"
#include "daYegg_c.h"
#include "daObjKey_c.h"
#include "daStar_c.h"
#include "dScene_c.h"
#include "nitro/fx/fx.h"
#include "nitro/gx/g2.h"
#include "nitro/gx/g3x.h"
#include "Memory.h"
#include "cstd.h"
#include "math/Approach.h"
#include "nitro/fx/fx_cp.h"
#include "nitro/fx/fx_trig.h"
#include "nitro/pad/pad_keys.h"

/* dActor_c::mFlags bits, after the bit table in include/dActor_c.h. */
#define MFLAG_FAR_AWAY 0x10
#define MFLAG_YOSHI_MOUTH_A 0x20000
#define MFLAG_YOSHI_MOUTH_B 0x40000
#define CURRENT_FLOW_NUM_SPEEDS 4 /* sCurrentFlowScales entries */


/* mwccarm rejects a block-scope extern "C" (declarator expected). These six
 * stay at file scope so the calls emit the plain ROM names. The macro is
 * what the compiler sees as extern "C"; writing that keyword here would
 * raise MtxStack.h's src/ redeclaration count. Including the header fights
 * this TU's local gScratchMtx views. */
#define MTX_C_DECL extern "C"
MTX_C_DECL void MTX_Concat43(const Matrix4x3 *, const Matrix4x3 *, Matrix4x3 *);
MTX_C_DECL void MTX_MultVec43(VecFx32 *, Matrix4x3 *, VecFx32 *);
MTX_C_DECL void Matrix4x3_FromTranslation(Matrix4x3 *, int, int, int);
MTX_C_DECL void Matrix4x3_ApplyInPlaceToRotationX(Matrix4x3 *, short);
MTX_C_DECL void Matrix4x3_ApplyInPlaceToRotationY(Matrix4x3 *, short);
MTX_C_DECL void Matrix4x3_ApplyInPlaceToRotationZ(Matrix4x3 *, short);
#undef MTX_C_DECL

extern "C" {
int _ffix(int, int);
void UpdateMegaWaterSurfaceEffect(daPly_c *);
int TryGrabbedByWario(daPly_c *, daPly_c *, int);
void PlayLandVoice(daPly_c *);
void Player_RenderMirrorReflection(dExtSimpleModel_c *, Vector3 *, unsigned int);
void PlayYoshiWakeUpEffect(daPly_c *);
}

/* Engine and overlay symbols used here that no header declares yet. Each
 * used to be repeated inside every body that needed it; C linkage keeps
 * the names unmangled, as those body-local copies had it. */
extern "C" {
extern ControllerInput gControllerInputs[];
extern PadData gPadData[];
extern dFdColor_c gSceneColorFader;
extern int gSubSoundID;
extern signed char gNextSublevel;
extern signed char gCurrentAreaId;
extern signed char gLastCourseSublevel;
extern u8 gPlayerCharacters[];
extern int gLevelMaxY;
extern short gPlayerHealth[];
extern int gSubVolume;
extern Timer gRaceTimer;
extern unsigned char gMsgBoxOpen;
extern u8 gReturnEntranceId;
extern u8 gLevelClearScreenActive;
extern unsigned char gGameMode;
extern unsigned char gNumPlayers;
extern u8 gLocalPlayerId;
extern u8 gCarriedYoshiEggParams;
extern u8 gCurrentEntranceId;
extern unsigned char gCameraZoomUnusedFlag;
extern unsigned char gNewStarCollected;
extern ControllerInput gControllerInputs[];
extern u8 gControllerInputsCnt[];
extern u8 gSessionSlotPresent[];
extern s32 gSessionState;
extern const u8 sStuckInGroundPopOutFrames[4] = {40, 30, 36, 0};
extern const unsigned char sCharacterSoundGroups[4] = {0x30, 0x31, 0x32, 0x33};
extern const unsigned char sCharacterVoiceGroups[4] = {0x34, 0x35, 0x36, 0x37};
extern const u8 sEatSuccessStartFrames[8] = {11, 10, 9, 8, 7, 0, 0, 0};
extern const int sDiveVoices[2] = {NCS_SE_VO_JUMP_SL0, NCS_SE_VO_JUMP_SL1};
extern const s16 sFirstChangeMessages[4] = {383, 384, 385, 383};
extern const u16 sFirstChangeMessageFrames[4] = {40, 44, 55, 40};
extern const unsigned int sEnterDoorAnims[2] = {PLAYER_ANIM_DOOR_PUSH, PLAYER_ANIM_DOOR_PULL};
extern const int sHurtVoices[2] = {NCS_SE_VO_DAMAGE_S, NCS_SE_VO_DAMAGE_H};
extern const u16 sCharacterDamagePercents[4] = {150, 150, 80, 200};
extern const int sSlideKickVoices[2] = {NCS_SE_VO_JUMP_SL0, NCS_SE_VO_JUMP_SL1};
extern const u16 sFirstChangeCapOffFrames[2] = {17, 11};
extern const u16 sFirstChangeCapOnFrames[2] = {70, 34};
extern const unsigned short sCharacterVertSpeedFactors[6] = {0x1000, 0x1000, 0xd1e, 0xe66, 0x1000, 0x0};
extern const u8 sCharacterChangeTimes[12] = {20, 10, 30, 15, 15, 31, 21, 21, 21, 10, 0, 0};
extern const unsigned short sCharacterSwimSpeedFactors[6] = {0x1000, 0x1800, 0xa66, 0xe66, 0x1000, 0x0};
extern const int sOnWallAnims[3] = {PLAYER_ANIM_WALL_WALK_L, PLAYER_ANIM_WALL_WALK_R, PLAYER_ANIM_PUSH};
extern const unsigned short sCharacterSpeedFactors[6] = {0xe66, 0xccc, 0xc00, 0xccc, 0xe66, 0x1333};
extern const int sCrazedCrateBounceVertSpeeds[3] = {0x2d000, 0x3c000, 0x6e000};
extern const int sCrazedCrateBounceHorzSpeeds[3] = {0x24000, 0x36000, 0x44000};
extern const int sPunchKickVoices[3] = {NCS_SE_VO_PUNCH, NCS_SE_VO_PUNCH2, NCS_SE_VO_KICK};
extern const short sStarCountMessages[8] = {376, 377, 378, 379, 380, 381, 382, 0};
extern const int sDashVoices[4] = {NCS_SE_VO_DASH0, NCS_SE_VO_DASH1, NCS_SE_VO_DASH2, NCS_SE_VO_DASH1};
extern const int sCharacterHoldLightSpeeds[4] = {0x11000, 0xc000, 0x1e000, 0x11000};
extern const int sCharacterHoldHeavySpeeds[4] = {0x4000, 0x2000, 0x18000, 0x4000};
extern const int sCharacterWaterSinkSpeeds[4] = {0x1000, 0xccc, 0x1800, 0xb33};
extern const int sCharacterSwimTurnSpeeds[4] = {0x1000, 0x1333, 0xb33, 0x1333};
extern const s32 sFloorPushSpeeds[4] = {4, 8, 12, 28};
extern const s32 sCurrentFlowScales[CURRENT_FLOW_NUM_SPEEDS] = {0x400, 0x800, 0xc00, 0x1400};
extern const int sScaleAnimRates[4] = {0x100, 0x200, 0x180, 0x300};
extern const unsigned char sLevelEnterKindByEntrance[20] = {0,  1,  2,  3,  4, 4, 4, 4,  8, 8,
                                                      10, 11, 11, 13, 0, 4, 8, 17, 0, 0};
extern const int sHoldHeavyAnims[6] = {
    PLAYER_ANIM_H_CARRY_START,
    PLAYER_ANIM_CARRY_START,
    PLAYER_ANIM_H_CARRY_WAIT,
    PLAYER_ANIM_CARRY_WAIT,
    PLAYER_ANIM_H_CARRY_WALK,
    PLAYER_ANIM_WALK,
};
extern const short sEventMessages[12] = {397, 398, 399, 400, 401, 403,
                                              352, 353, 355, 360, 369, 371};
extern const unsigned int sJumpVoices[6] = {NCS_SE_VO_JUMP_S0, NCS_SE_VO_JUMP_S1, NCS_SE_VO_JUMP_M0, NCS_SE_VO_JUMP_M1, NCS_SE_VO_JUMP_B0, NCS_SE_VO_JUMP_B1};
extern const unsigned short sPlayerVsPlayerKnockback[18] = {
    0x0,    0x1800, 0xccc,  0x2000, 0x1800, 0x0,   0xccc, 0x2000, 0x4000,
    0x4000, 0x0,    0x4000, 0xccc,  0xccc,  0xccc, 0x0,   0x4000, 0xa66};
extern const int sScaleAnimTargets[12] = {0x800, 0xd00, 0x880, 0xf00, 0x900, 0x1000,
                                            0x400, 0xc00, 0x600, 0xe00, 0x800, 0x1000};
extern TexSeqFile gTxEdKissWaitTexSeqFile;
extern TexSeqFile gLTxWaitTexSeqFile;
extern TexSeqFile gWTxWaitTexSeqFile;
extern TexSeqFile gYTxWaitTexSeqFile;
extern TexSeqFile gTxEdKissToPoseTexSeqFile;
extern TexSeqFile gLTxEdAmazedTexSeqFile;
extern TexSeqFile gWTxEdAmazedTexSeqFile;
extern TexSeqFile gTxFirejmpTexSeqFile;
extern TexSeqFile gLTxFirejmpTexSeqFile;
extern TexSeqFile gWTxFirejmpTexSeqFile;
extern TexSeqFile gYTxFirejmpTexSeqFile;
extern TexSeqFile gTxGasWaitTexSeqFile;
extern TexSeqFile gLTxGasWaitTexSeqFile;
extern TexSeqFile gWTxGasWaitTexSeqFile;
extern TexSeqFile gYTxGasWaitTexSeqFile;
extern TexSeqFile gTxLieEndTexSeqFile;
extern TexSeqFile gLTxLieEndTexSeqFile;
extern TexSeqFile gWTxLieEndTexSeqFile;
extern TexSeqFile gYTxLieEndTexSeqFile;
extern TexSeqFile gTxLieWaitTexSeqFile;
extern TexSeqFile gLTxLieWaitTexSeqFile;
extern TexSeqFile gWTxLieWaitTexSeqFile;
extern TexSeqFile gYTxLieWaitTexSeqFile;
extern TexSeqFile gTxSleepToLieTexSeqFile;
extern TexSeqFile gLTxSleepToLieTexSeqFile;
extern TexSeqFile gWTxSleepToLieTexSeqFile;
extern TexSeqFile gYTxSleepToLieTexSeqFile;
extern TexSeqFile gTxSleepEndTexSeqFile;
extern TexSeqFile gLTxSleepEndTexSeqFile;
extern TexSeqFile gWTxSleepEndTexSeqFile;
extern TexSeqFile gYTxSleepEndTexSeqFile;
extern TexSeqFile gTxSleepWaitTexSeqFile;
extern TexSeqFile gLTxSleepWaitTexSeqFile;
extern TexSeqFile gWTxSleepWaitTexSeqFile;
extern TexSeqFile gYTxSleepWaitTexSeqFile;
extern TexSeqFile gTxSleepStartTexSeqFile;
extern TexSeqFile gLTxSleepStartTexSeqFile;
extern TexSeqFile gWTxSleepStartTexSeqFile;
extern TexSeqFile gYTxSleepStartTexSeqFile;
extern TexSeqFile gTxDamageStartTexSeqFile;
extern TexSeqFile gLTxDamageStartTexSeqFile;
extern TexSeqFile gWTxDamageStartTexSeqFile;
extern TexSeqFile gYTxDamageStartTexSeqFile;
extern TexSeqFile gTxDamageWaitTexSeqFile;
extern TexSeqFile gLTxDamageWaitTexSeqFile;
extern TexSeqFile gWTxDamageWaitTexSeqFile;
extern TexSeqFile gYTxDamageWaitTexSeqFile;
extern TexSeqFile gTxReturnDownTexSeqFile;
extern TexSeqFile gLTxReturnDownTexSeqFile;
extern TexSeqFile gWTxReturnDownTexSeqFile;
extern TexSeqFile gYTxReturnDownTexSeqFile;
extern TexSeqFile gTxSdownTexSeqFile;
extern TexSeqFile gLTxSdownTexSeqFile;
extern TexSeqFile gWTxSdownTexSeqFile;
extern TexSeqFile gYTxSdownTexSeqFile;
extern TexSeqFile gTxBkdwnTexSeqFile;
extern TexSeqFile gLTxBkdwnTexSeqFile;
extern TexSeqFile gWTxBkdwnTexSeqFile;
extern TexSeqFile gYTxBkdwnTexSeqFile;
extern TexSeqFile gTxJfdwnTexSeqFile;
extern TexSeqFile gLTxJfdwnTexSeqFile;
extern TexSeqFile gWTxJfdwnTexSeqFile;
extern TexSeqFile gYTxJfdwnTexSeqFile;
extern TexSeqFile gTxFjpendTexSeqFile;
extern TexSeqFile gLTxFjpendTexSeqFile;
extern TexSeqFile gWTxFjpendTexSeqFile;
extern TexSeqFile gYTxFjpendTexSeqFile;
extern TexSeqFile gTxWaitTexSeqFile;
extern AnimFile gCarryPoseAnimationFile;
extern AnimFile gWCarryPoseAnimationFile;
extern AnimFile gCarryWalkAnimationFile;
extern AnimFile gCarryWaitAnimationFile;
extern AnimFile gWCarryWaitAnimationFile;
extern AnimFile gRideAnimationFile;
extern AnimFile gRideStartAnimationFile;
extern AnimFile gBrakeAnimationFile;
extern AnimFile gBrendAnimationFile;
extern AnimFile gAttack1AnimationFile;
extern AnimFile gAttack2AnimationFile;
extern AnimFile gAttack3AnimationFile;
extern AnimFile gHipsrAnimationFile;
extern AnimFile gHipatAnimationFile;
extern AnimFile gHipedAnimationFile;
extern AnimFile gLostAnimationFile;
extern AnimFile gRunAnimationFile;
extern AnimFile gLRunAnimationFile;
extern AnimFile gWRunAnimationFile;
extern AnimFile gYRunAnimationFile;
extern AnimFile gSldctAnimationFile;
extern AnimFile gSlipAnimationFile;
extern AnimFile gSlipedAnimationFile;
extern AnimFile gSlpbkAnimationFile;
extern AnimFile gSlplaAnimationFile;
extern AnimFile gTrnedAnimationFile;
extern AnimFile gTurnAnimationFile;
extern AnimFile gWaitAnimationFile;
extern AnimFile gLWaitAnimationFile;
extern AnimFile gWWaitAnimationFile;
extern AnimFile gYWaitAnimationFile;
extern AnimFile gWalkAnimationFile;
extern AnimFile gLWalkAnimationFile;
extern AnimFile gWWalkAnimationFile;
extern AnimFile gYWalkAnimationFile;
extern AnimFile gFlyPoseAnimationFile;
extern AnimFile gJumpToFlyAnimationFile;
extern AnimFile gRollJumpAnimationFile;
extern AnimFile gRollJumpEndAnimationFile;
extern AnimFile gTjmp1AnimationFile;
extern AnimFile gTjmp2AnimationFile;
extern AnimFile g2jmp1AnimationFile;
extern AnimFile g2jmp2AnimationFile;
extern AnimFile g2jmpedAnimationFile;
extern AnimFile gJmpedAnimationFile;
extern AnimFile gJumpAnimationFile;
extern AnimFile gLandAnimationFile;
extern AnimFile gLaendAnimationFile;
extern AnimFile gRollAnimationFile;
extern AnimFile gMonkeyWaitLAnimationFile;
extern AnimFile gMonkeyWaitRAnimationFile;
extern AnimFile gMonkeyLToRAnimationFile;
extern AnimFile gMonkeyRToLAnimationFile;
extern AnimFile gMonkeyStartAnimationFile;
extern AnimFile gWallWalkLAnimationFile;
extern AnimFile gWallWalkRAnimationFile;
extern AnimFile gWallWaitAnimationFile;
extern AnimFile gSpinJumpAnimationFile;
extern AnimFile gSpinJumpEndAnimationFile;
extern AnimFile gSoftStepAnimationFile;
extern AnimFile gCrawlEndAnimationFile;
extern AnimFile gCrawlAnimationFile;
extern AnimFile gCrawlStartAnimationFile;
extern AnimFile gPushAnimationFile;
extern AnimFile gSlidingKickEndAnimationFile;
extern AnimFile gSlidingKickAnimationFile;
extern AnimFile gRollKickAnimationFile;
extern AnimFile gSfbdnAnimationFile;
extern AnimFile gSffdnAnimationFile;
extern AnimFile gPutonCapAnimationFile;
extern AnimFile gYEatAnimationFile;
extern AnimFile gWGswingStartAnimationFile;
extern AnimFile gYEatOutAnimationFile;
extern AnimFile gWGswingPoseAnimationFile;
extern AnimFile gYEatFailAnimationFile;
extern AnimFile gWGswingThrowAnimationFile;
extern AnimFile gYEatSuccessAnimationFile;
extern AnimFile gWGswingEndAnimationFile;
extern AnimFile gYLayEggAnimationFile;
extern AnimFile gStruggleAnimationFile;
extern AnimFile gShootToFlyAnimationFile;
extern AnimFile gShootAnimationFile;
extern AnimFile gSdropLegAnimationFile;
extern AnimFile gSdropLegWaitAnimationFile;
extern AnimFile gSdropLegEndAnimationFile;
extern AnimFile gSdropHipEndAnimationFile;
extern AnimFile gSdropHipAnimationFile;
extern AnimFile gSdropHipWaitAnimationFile;
extern AnimFile gSdropHeadEndAnimationFile;
extern AnimFile gSdropHeadWaitAnimationFile;
extern AnimFile gSdropHeadAnimationFile;
extern AnimFile gSdropWaitAnimationFile;
extern AnimFile gSdropWalkAnimationFile;
extern AnimFile gPKoopaThrowAnimationFile;
extern AnimFile gPKoopaHWaitAnimationFile;
extern AnimFile gPKoopaHoldAnimationFile;
extern AnimFile gFallSandAnimationFile;
extern AnimFile gSwimDieAnimationFile;
extern AnimFile gDrownDieAnimationFile;
extern AnimFile gReturnStarAnimationFile;
extern AnimFile gNCarryStartAnimationFile;
extern AnimFile gNCarryWaitAnimationFile;
extern AnimFile gNCarryWalkAnimationFile;
extern AnimFile gNCarryPoseAnimationFile;
extern AnimFile gNCarryPutAnimationFile;
extern AnimFile gNCarryLostAnimationFile;
extern AnimFile gDoorPushAnimationFile;
extern AnimFile gDoorPullAnimationFile;
extern AnimFile gHCarryStartAnimationFile;
extern AnimFile gHCarryWalkAnimationFile;
extern AnimFile gHCarryWaitAnimationFile;
extern AnimFile gHCarryThrowAnimationFile;
extern AnimFile gStarOpenAnimationFile;
extern AnimFile gKeyOpenAnimationFile;
extern AnimFile gKeyGetAnimationFile;
extern AnimFile gWKeyGetAnimationFile;
extern AnimFile gColdWaitStartAnimationFile;
extern AnimFile gColdWaitAnimationFile;
extern AnimFile gColdWaitEndAnimationFile;
extern AnimFile gPutonTCapAnimationFile;
extern AnimFile gFirstChangeAnimationFile;
extern AnimFile gLFirstChangeAnimationFile;
extern AnimFile gWFirstChangeAnimationFile;
extern AnimFile gScaleUpAnimationFile;
extern AnimFile gSuJumpEndAnimationFile;
extern AnimFile gSuJumpAnimationFile;
extern AnimFile gSuWalkEndAnimationFile;
extern AnimFile gSuWalkAnimationFile;
extern AnimFile gSuWalkStartAnimationFile;
extern AnimFile gSuWaitAnimationFile;
extern AnimFile gSuHipedAnimationFile;
extern AnimFile gSuHipatAnimationFile;
extern AnimFile gSuHipsrAnimationFile;
extern AnimFile gSuRunAnimationFile;
extern AnimFile gReturnNocapAnimationFile;
extern AnimFile gSwimAnimationFile;
extern AnimFile gSwimInAnimationFile;
extern AnimFile gSwimWaitAnimationFile;
extern AnimFile gPaddle1AnimationFile;
extern AnimFile gPaddle2AnimationFile;
extern AnimFile gPaddleEndAnimationFile;
extern AnimFile gSwimStarGetAnimationFile;
extern AnimFile gSwimDamageAnimationFile;
extern AnimFile gSwimAttackAnimationFile;
extern AnimFile gSwimCarryAnimationFile;
extern AnimFile gPaddleCarryAnimationFile;
extern AnimFile gSwimThrowAnimationFile;
extern AnimFile gOpGoAnimationFile;
extern AnimFile gLOpNodAnimationFile;
extern AnimFile gWOpNodAnimationFile;
extern AnimFile gYOpLieToSitAnimationFile;
extern AnimFile gOpWaitAnimationFile;
extern AnimFile gYOpSitToStandAnimationFile;
extern AnimFile gYOpSitWaitAnimationFile;
extern AnimFile gLOpTurnAnimationFile;
extern AnimFile gWOpTurnAnimationFile;
extern AnimFile gYOpStandWaitAnimationFile;
extern AnimFile gLOpLookWarioAnimationFile;
extern AnimFile gWOpLookLuigiAnimationFile;
extern AnimFile gWOpPointAnimationFile;
extern AnimFile gEdWaitAnimationFile;
extern AnimFile gLEdWaitAnimationFile;
extern AnimFile gWEdWaitAnimationFile;
extern AnimFile gYEdWaitAnimationFile;
extern AnimFile gEdKissWaitAnimationFile;
extern AnimFile gEdKissToPoseAnimationFile;
extern AnimFile gLEdAmazedAnimationFile;
extern AnimFile gWEdAmazedWairAnimationFile;
extern AnimFile gYEdShyWaitAnimationFile;
extern AnimFile gEDownAnimationFile;
extern AnimFile gShfDieAnimationFile;
extern AnimFile gSDieAnimationFile;
extern AnimFile gGasWaitAnimationFile;
extern AnimFile gGasDieAnimationFile;
extern AnimFile gFallDieAnimationFile;
extern AnimFile gLieEndAnimationFile;
extern AnimFile gLLieEndAnimationFile;
extern AnimFile gWLieEndAnimationFile;
extern AnimFile gYLieEndAnimationFile;
extern AnimFile gLieWaitAnimationFile;
extern AnimFile gLLieWaitAnimationFile;
extern AnimFile gWLieWaitAnimationFile;
extern AnimFile gYLieWaitAnimationFile;
extern AnimFile gSleepToLieAnimationFile;
extern AnimFile gLSleepToLieAnimationFile;
extern AnimFile gWSleepToLieAnimationFile;
extern AnimFile gYSleepToLieAnimationFile;
extern AnimFile gSleepEndAnimationFile;
extern AnimFile gLSleepEndAnimationFile;
extern AnimFile gWSleepEndAnimationFile;
extern AnimFile gYSleepEndAnimationFile;
extern AnimFile gSleepWaitAnimationFile;
extern AnimFile gLSleepWaitAnimationFile;
extern AnimFile gWSleepWaitAnimationFile;
extern AnimFile gYSleepWaitAnimationFile;
extern AnimFile gSleepStartAnimationFile;
extern AnimFile gLSleepStartAnimationFile;
extern AnimFile gWSleepStartAnimationFile;
extern AnimFile gYSleepStartAnimationFile;
extern AnimFile gDamageStartAnimationFile;
extern AnimFile gDamageWaitAnimationFile;
extern AnimFile gReturnDownAnimationFile;
extern AnimFile gEShockAnimationFile;
extern AnimFile gSdownAnimationFile;
extern AnimFile gBkdwnAnimationFile;
extern AnimFile gShfdnAnimationFile;
extern AnimFile gJfdwnAnimationFile;
extern AnimFile gFirejmpAnimationFile;
extern AnimFile gFjpendAnimationFile;
extern AnimFile gCarryLostAnimationFile;
extern AnimFile gWCarryLostAnimationFile;
extern AnimFile gStarGetAnimationFile;
extern AnimFile gBroadJumpAnimationFile;
extern AnimFile gBroadJumpEndAnimationFile;
extern AnimFile gHandstandJumpAnimationFile;
extern AnimFile gHandstandWaitAnimationFile;
extern AnimFile gHandstandStartAnimationFile;
extern AnimFile gHandstandEndAnimationFile;
extern AnimFile gHangJumpUpAnimationFile;
extern AnimFile gHangWaitAnimationFile;
extern AnimFile gHangStartAnimationFile;
extern AnimFile gHangUpAnimationFile;
extern AnimFile gTreeClimbAnimationFile;
extern AnimFile gTreePoseAnimationFile;
extern AnimFile gTreeWaitAnimationFile;
extern AnimFile gTreeStartAnimationFile;
extern AnimFile gWjmpAnimationFile;
extern AnimFile gWsldAnimationFile;
extern AnimFile gBackJumpAnimationFile;
extern AnimFile gBackJumpEndAnimationFile;
extern AnimFile gSquatWaitAnimationFile;
extern AnimFile gSquatStartAnimationFile;
extern AnimFile gSquatEndAnimationFile;
extern AnimFile gCarryStartAnimationFile;
extern AnimFile gWCarryStartAnimationFile;
extern AnimFile gCarryThrowAnimationFile;
extern AnimFile gWCarryThrowAnimationFile;
extern SharedFilePtr *const gPlayerTexSeqFiles[100] = {
    &gTxEdKissWaitTexSeqFile, &gLTxWaitTexSeqFile, &gWTxWaitTexSeqFile, &gYTxWaitTexSeqFile,
    &gTxEdKissToPoseTexSeqFile, &gLTxEdAmazedTexSeqFile, &gWTxEdAmazedTexSeqFile, &gYTxWaitTexSeqFile,
    &gTxFirejmpTexSeqFile, &gLTxFirejmpTexSeqFile, &gWTxFirejmpTexSeqFile, &gYTxFirejmpTexSeqFile,
    &gTxFirejmpTexSeqFile, &gLTxFirejmpTexSeqFile, &gWTxFirejmpTexSeqFile, &gYTxFirejmpTexSeqFile,
    &gTxFirejmpTexSeqFile, &gLTxFirejmpTexSeqFile, &gWTxFirejmpTexSeqFile, &gYTxFirejmpTexSeqFile,
    &gTxGasWaitTexSeqFile, &gLTxGasWaitTexSeqFile, &gWTxGasWaitTexSeqFile, &gYTxGasWaitTexSeqFile,
    &gTxFirejmpTexSeqFile, &gLTxFirejmpTexSeqFile, &gWTxFirejmpTexSeqFile, &gYTxFirejmpTexSeqFile,
    &gTxFirejmpTexSeqFile, &gLTxFirejmpTexSeqFile, &gWTxFirejmpTexSeqFile, &gYTxFirejmpTexSeqFile,
    &gTxLieEndTexSeqFile, &gLTxLieEndTexSeqFile, &gWTxLieEndTexSeqFile, &gYTxLieEndTexSeqFile,
    &gTxLieWaitTexSeqFile, &gLTxLieWaitTexSeqFile, &gWTxLieWaitTexSeqFile, &gYTxLieWaitTexSeqFile,
    &gTxSleepToLieTexSeqFile, &gLTxSleepToLieTexSeqFile, &gWTxSleepToLieTexSeqFile, &gYTxSleepToLieTexSeqFile,
    &gTxSleepEndTexSeqFile, &gLTxSleepEndTexSeqFile, &gWTxSleepEndTexSeqFile, &gYTxSleepEndTexSeqFile,
    &gTxSleepWaitTexSeqFile, &gLTxSleepWaitTexSeqFile, &gWTxSleepWaitTexSeqFile, &gYTxSleepWaitTexSeqFile,
    &gTxSleepStartTexSeqFile, &gLTxSleepStartTexSeqFile, &gWTxSleepStartTexSeqFile, &gYTxSleepStartTexSeqFile,
    &gTxDamageStartTexSeqFile, &gLTxDamageStartTexSeqFile, &gWTxDamageStartTexSeqFile, &gYTxDamageStartTexSeqFile,
    &gTxDamageWaitTexSeqFile, &gLTxDamageWaitTexSeqFile, &gWTxDamageWaitTexSeqFile, &gYTxDamageWaitTexSeqFile,
    &gTxReturnDownTexSeqFile, &gLTxReturnDownTexSeqFile, &gWTxReturnDownTexSeqFile, &gYTxReturnDownTexSeqFile,
    &gTxFirejmpTexSeqFile, &gLTxFirejmpTexSeqFile, &gWTxFirejmpTexSeqFile, &gYTxFirejmpTexSeqFile,
    &gTxSdownTexSeqFile, &gLTxSdownTexSeqFile, &gWTxSdownTexSeqFile, &gYTxSdownTexSeqFile,
    &gTxBkdwnTexSeqFile, &gLTxBkdwnTexSeqFile, &gWTxBkdwnTexSeqFile, &gYTxBkdwnTexSeqFile,
    &gTxSdownTexSeqFile, &gLTxSdownTexSeqFile, &gWTxSdownTexSeqFile, &gYTxSdownTexSeqFile,
    &gTxJfdwnTexSeqFile, &gLTxJfdwnTexSeqFile, &gWTxJfdwnTexSeqFile, &gYTxJfdwnTexSeqFile,
    &gTxFirejmpTexSeqFile, &gLTxFirejmpTexSeqFile, &gWTxFirejmpTexSeqFile, &gYTxFirejmpTexSeqFile,
    &gTxFjpendTexSeqFile, &gLTxFjpendTexSeqFile, &gWTxFjpendTexSeqFile, &gYTxFjpendTexSeqFile,
    &gTxWaitTexSeqFile, &gLTxWaitTexSeqFile, &gWTxWaitTexSeqFile, &gYTxWaitTexSeqFile};
extern AnimFile *const gPlayerAnimFilesPart2[540] = {
    &gCarryPoseAnimationFile,         &gCarryPoseAnimationFile,         &gWCarryPoseAnimationFile,
    &gCarryPoseAnimationFile,         &gCarryWalkAnimationFile,         &gCarryWalkAnimationFile,
    &gCarryWalkAnimationFile,         &gCarryWalkAnimationFile,         &gCarryWaitAnimationFile,
    &gCarryWaitAnimationFile,         &gWCarryWaitAnimationFile,         &gCarryWaitAnimationFile,
    &gRideAnimationFile,         &gRideAnimationFile,         &gRideAnimationFile,
    &gRideAnimationFile,         &gRideStartAnimationFile,         &gRideStartAnimationFile,
    &gRideStartAnimationFile,         &gRideStartAnimationFile,         &gBrakeAnimationFile,
    &gBrakeAnimationFile,         &gBrakeAnimationFile,         &gBrakeAnimationFile,
    &gBrendAnimationFile,         &gBrendAnimationFile,         &gBrendAnimationFile,
    &gBrendAnimationFile,         &gAttack1AnimationFile,         &gAttack1AnimationFile,
    &gAttack1AnimationFile,         &gAttack1AnimationFile,         &gAttack2AnimationFile,
    &gAttack2AnimationFile,         &gAttack2AnimationFile,         &gAttack2AnimationFile,
    &gAttack3AnimationFile,         &gAttack3AnimationFile,         &gAttack3AnimationFile,
    &gAttack3AnimationFile,         &gHipsrAnimationFile,         &gHipsrAnimationFile,
    &gHipsrAnimationFile,         &gHipsrAnimationFile,         &gHipatAnimationFile,
    &gHipatAnimationFile,         &gHipatAnimationFile,         &gHipatAnimationFile,
    &gHipedAnimationFile,         &gHipedAnimationFile,         &gHipedAnimationFile,
    &gHipedAnimationFile,         &gLostAnimationFile,         &gLostAnimationFile,
    &gLostAnimationFile,         &gLostAnimationFile,         &gRunAnimationFile,
    &gLRunAnimationFile,         &gWRunAnimationFile,         &gYRunAnimationFile,
    &gSldctAnimationFile,         &gSldctAnimationFile,         &gSldctAnimationFile,
    &gSldctAnimationFile,         &gSlipAnimationFile,         &gSlipAnimationFile,
    &gSlipAnimationFile,         &gSlipAnimationFile,         &gSlipedAnimationFile,
    &gSlipedAnimationFile,         &gSlipedAnimationFile,         &gSlipedAnimationFile,
    &gSlpbkAnimationFile,         &gSlpbkAnimationFile,         &gSlpbkAnimationFile,
    &gSlpbkAnimationFile,         &gSlplaAnimationFile,         &gSlplaAnimationFile,
    &gSlplaAnimationFile,         &gSlplaAnimationFile,         &gTrnedAnimationFile,
    &gTrnedAnimationFile,         &gTrnedAnimationFile,         &gTrnedAnimationFile,
    &gTurnAnimationFile,         &gTurnAnimationFile,         &gTurnAnimationFile,
    &gTurnAnimationFile,         &gWaitAnimationFile,         &gLWaitAnimationFile,
    &gWWaitAnimationFile,         &gYWaitAnimationFile,         &gWalkAnimationFile,
    &gLWalkAnimationFile,         &gWWalkAnimationFile,         &gYWalkAnimationFile,
    &gFlyPoseAnimationFile,         &gFlyPoseAnimationFile,         &gFlyPoseAnimationFile,
    &gFlyPoseAnimationFile,         &gJumpToFlyAnimationFile,         &gJumpToFlyAnimationFile,
    &gJumpToFlyAnimationFile,         &gJumpToFlyAnimationFile,         &gRollJumpAnimationFile,
    &gRollJumpAnimationFile,         &gRollJumpAnimationFile,         &gRollJumpAnimationFile,
    &gRollJumpEndAnimationFile,         &gRollJumpEndAnimationFile,         &gRollJumpEndAnimationFile,
    &gRollJumpEndAnimationFile,         &gTjmp1AnimationFile,         &gTjmp1AnimationFile,
    &gTjmp1AnimationFile,         &gTjmp1AnimationFile,         &gTjmp2AnimationFile,
    &gTjmp2AnimationFile,         &gTjmp2AnimationFile,         &gTjmp2AnimationFile,
    &g2jmp1AnimationFile,         &g2jmp1AnimationFile,         &g2jmp1AnimationFile,
    &g2jmp1AnimationFile,         &g2jmp2AnimationFile,         &g2jmp2AnimationFile,
    &g2jmp2AnimationFile,         &g2jmp2AnimationFile,         &g2jmpedAnimationFile,
    &g2jmpedAnimationFile,         &g2jmpedAnimationFile,         &g2jmpedAnimationFile,
    &gJmpedAnimationFile,         &gJmpedAnimationFile,         &gJmpedAnimationFile,
    &gJmpedAnimationFile,         &gJumpAnimationFile,         &gJumpAnimationFile,
    &gJumpAnimationFile,         &gJumpAnimationFile,         &gLandAnimationFile,
    &gLandAnimationFile,         &gLandAnimationFile,         &gLandAnimationFile,
    &gLaendAnimationFile,         &gLaendAnimationFile,         &gLaendAnimationFile,
    &gLaendAnimationFile,         &gRollAnimationFile,         &gRollAnimationFile,
    &gRollAnimationFile,         &gRollAnimationFile,         &gMonkeyWaitLAnimationFile,
    &gMonkeyWaitLAnimationFile,         &gMonkeyWaitLAnimationFile,         &gMonkeyWaitLAnimationFile,
    &gMonkeyWaitRAnimationFile,         &gMonkeyWaitRAnimationFile,         &gMonkeyWaitRAnimationFile,
    &gMonkeyWaitRAnimationFile,         &gMonkeyLToRAnimationFile,         &gMonkeyLToRAnimationFile,
    &gMonkeyLToRAnimationFile,         &gMonkeyLToRAnimationFile,         &gMonkeyRToLAnimationFile,
    &gMonkeyRToLAnimationFile,         &gMonkeyRToLAnimationFile,         &gMonkeyRToLAnimationFile,
    &gMonkeyStartAnimationFile,         &gMonkeyStartAnimationFile,         &gMonkeyStartAnimationFile,
    &gMonkeyStartAnimationFile,         &gWallWalkLAnimationFile,         &gWallWalkLAnimationFile,
    &gWallWalkLAnimationFile,         &gWallWalkLAnimationFile,         &gWallWalkRAnimationFile,
    &gWallWalkRAnimationFile,         &gWallWalkRAnimationFile,         &gWallWalkRAnimationFile,
    &gWallWaitAnimationFile,         &gWallWaitAnimationFile,         &gWallWaitAnimationFile,
    &gWallWaitAnimationFile,         &gSpinJumpAnimationFile,         &gSpinJumpAnimationFile,
    &gSpinJumpAnimationFile,         &gSpinJumpAnimationFile,         &gSpinJumpEndAnimationFile,
    &gSpinJumpEndAnimationFile,         &gSpinJumpEndAnimationFile,         &gSpinJumpEndAnimationFile,
    &gSoftStepAnimationFile,         &gSoftStepAnimationFile,         &gSoftStepAnimationFile,
    &gSoftStepAnimationFile,         &gCrawlEndAnimationFile,         &gCrawlEndAnimationFile,
    &gCrawlEndAnimationFile,         &gCrawlEndAnimationFile,         &gCrawlAnimationFile,
    &gCrawlAnimationFile,         &gCrawlAnimationFile,         &gCrawlAnimationFile,
    &gCrawlStartAnimationFile,         &gCrawlStartAnimationFile,         &gCrawlStartAnimationFile,
    &gCrawlStartAnimationFile,         &gPushAnimationFile,         &gPushAnimationFile,
    &gPushAnimationFile,         &gPushAnimationFile,         &gSlidingKickEndAnimationFile,
    &gSlidingKickEndAnimationFile,         &gSlidingKickEndAnimationFile,         &gSlidingKickEndAnimationFile,
    &gSlidingKickAnimationFile,         &gSlidingKickAnimationFile,         &gSlidingKickAnimationFile,
    &gSlidingKickAnimationFile,         &gRollKickAnimationFile,         &gRollKickAnimationFile,
    &gRollKickAnimationFile,         &gRollKickAnimationFile,         &gSfbdnAnimationFile,
    &gSfbdnAnimationFile,         &gSfbdnAnimationFile,         &gSfbdnAnimationFile,
    &gSffdnAnimationFile,         &gSffdnAnimationFile,         &gSffdnAnimationFile,
    &gSffdnAnimationFile,         &gPutonCapAnimationFile,         &gPutonCapAnimationFile,
    &gPutonCapAnimationFile,         &gPutonCapAnimationFile,         &gYEatAnimationFile,
    &gYEatAnimationFile,         &gWGswingStartAnimationFile,         &gYEatAnimationFile,
    &gYEatOutAnimationFile,         &gYEatOutAnimationFile,         &gWGswingPoseAnimationFile,
    &gYEatOutAnimationFile,         &gYEatFailAnimationFile,         &gYEatFailAnimationFile,
    &gWGswingThrowAnimationFile,         &gYEatFailAnimationFile,         &gYEatSuccessAnimationFile,
    &gYEatSuccessAnimationFile,         &gWGswingEndAnimationFile,         &gYEatSuccessAnimationFile,
    &gYLayEggAnimationFile,         &gYLayEggAnimationFile,         &gYLayEggAnimationFile,
    &gYLayEggAnimationFile,         &gStruggleAnimationFile,         &gStruggleAnimationFile,
    &gStruggleAnimationFile,         &gStruggleAnimationFile,         &gShootToFlyAnimationFile,
    &gShootToFlyAnimationFile,    &gShootToFlyAnimationFile,    &gShootToFlyAnimationFile,
    &gShootAnimationFile,         &gShootAnimationFile,         &gShootAnimationFile,
    &gShootAnimationFile,         &gSdropLegAnimationFile,      &gSdropLegAnimationFile,
    &gSdropLegAnimationFile,      &gSdropLegAnimationFile,      &gSdropLegWaitAnimationFile,
    &gSdropLegWaitAnimationFile,  &gSdropLegWaitAnimationFile,  &gSdropLegWaitAnimationFile,
    &gSdropLegEndAnimationFile,   &gSdropLegEndAnimationFile,   &gSdropLegEndAnimationFile,
    &gSdropLegEndAnimationFile,   &gSdropHipEndAnimationFile,   &gSdropHipEndAnimationFile,
    &gSdropHipEndAnimationFile,   &gSdropHipEndAnimationFile,   &gSdropHipAnimationFile,
    &gSdropHipAnimationFile,      &gSdropHipAnimationFile,      &gSdropHipAnimationFile,
    &gSdropHipWaitAnimationFile,  &gSdropHipWaitAnimationFile,  &gSdropHipWaitAnimationFile,
    &gSdropHipWaitAnimationFile,  &gSdropHeadEndAnimationFile,  &gSdropHeadEndAnimationFile,
    &gSdropHeadEndAnimationFile,  &gSdropHeadEndAnimationFile,  &gSdropHeadWaitAnimationFile,
    &gSdropHeadWaitAnimationFile, &gSdropHeadWaitAnimationFile, &gSdropHeadWaitAnimationFile,
    &gSdropHeadAnimationFile,     &gSdropHeadAnimationFile,     &gSdropHeadAnimationFile,
    &gSdropHeadAnimationFile,     &gSdropWaitAnimationFile,     &gSdropWaitAnimationFile,
    &gSdropWaitAnimationFile,     &gSdropWaitAnimationFile,     &gSdropWalkAnimationFile,
    &gSdropWalkAnimationFile,     &gSdropWalkAnimationFile,     &gSdropWalkAnimationFile,
    &gPKoopaThrowAnimationFile,   &gPKoopaThrowAnimationFile,   &gPKoopaThrowAnimationFile,
    &gPKoopaThrowAnimationFile,   &gPKoopaHWaitAnimationFile,   &gPKoopaHWaitAnimationFile,
    &gPKoopaHWaitAnimationFile,   &gPKoopaHWaitAnimationFile,   &gPKoopaHoldAnimationFile,
    &gPKoopaHoldAnimationFile,    &gPKoopaHoldAnimationFile,    &gPKoopaHoldAnimationFile,
    &gFallSandAnimationFile,      &gFallSandAnimationFile,      &gFallSandAnimationFile,
    &gFallSandAnimationFile,      &gSwimDieAnimationFile,       &gSwimDieAnimationFile,
    &gSwimDieAnimationFile,       &gSwimDieAnimationFile,       &gDrownDieAnimationFile,
    &gDrownDieAnimationFile,      &gDrownDieAnimationFile,      &gDrownDieAnimationFile,
    &gReturnStarAnimationFile,    &gReturnStarAnimationFile,    &gReturnStarAnimationFile,
    &gReturnStarAnimationFile,    &gNCarryStartAnimationFile,   &gNCarryStartAnimationFile,
    &gNCarryStartAnimationFile,   &gNCarryStartAnimationFile,   &gNCarryWaitAnimationFile,
    &gNCarryWaitAnimationFile,    &gNCarryWaitAnimationFile,    &gNCarryWaitAnimationFile,
    &gNCarryWalkAnimationFile,    &gNCarryWalkAnimationFile,    &gNCarryWalkAnimationFile,
    &gNCarryWalkAnimationFile,    &gNCarryPoseAnimationFile,    &gNCarryPoseAnimationFile,
    &gNCarryPoseAnimationFile,    &gNCarryPoseAnimationFile,    &gNCarryPutAnimationFile,
    &gNCarryPutAnimationFile,     &gNCarryPutAnimationFile,     &gNCarryPutAnimationFile,
    &gNCarryLostAnimationFile,    &gNCarryLostAnimationFile,    &gNCarryLostAnimationFile,
    &gNCarryLostAnimationFile,    &gDoorPushAnimationFile,      &gDoorPushAnimationFile,
    &gDoorPushAnimationFile,      &gDoorPushAnimationFile,      &gDoorPullAnimationFile,
    &gDoorPullAnimationFile,      &gDoorPullAnimationFile,      &gDoorPullAnimationFile,
    &gHCarryStartAnimationFile,   &gHCarryStartAnimationFile,   &gHCarryStartAnimationFile,
    &gHCarryStartAnimationFile,   &gHCarryWalkAnimationFile,    &gHCarryWalkAnimationFile,
    &gHCarryWalkAnimationFile,    &gHCarryWalkAnimationFile,    &gHCarryWaitAnimationFile,
    &gHCarryWaitAnimationFile,    &gHCarryWaitAnimationFile,    &gHCarryWaitAnimationFile,
    &gHCarryThrowAnimationFile,   &gHCarryThrowAnimationFile,   &gHCarryThrowAnimationFile,
    &gHCarryThrowAnimationFile,   &gStarOpenAnimationFile,      &gStarOpenAnimationFile,
    &gStarOpenAnimationFile,      &gStarOpenAnimationFile,      &gKeyOpenAnimationFile,
    &gKeyOpenAnimationFile,       &gKeyOpenAnimationFile,       &gKeyOpenAnimationFile,
    &gKeyGetAnimationFile,        &gKeyGetAnimationFile,        &gKeyGetAnimationFile,
    &gWKeyGetAnimationFile,       &gColdWaitStartAnimationFile, &gColdWaitStartAnimationFile,
    &gColdWaitStartAnimationFile, &gColdWaitStartAnimationFile, &gColdWaitAnimationFile,
    &gColdWaitAnimationFile,      &gColdWaitAnimationFile,      &gColdWaitAnimationFile,
    &gColdWaitEndAnimationFile,   &gColdWaitEndAnimationFile,   &gColdWaitEndAnimationFile,
    &gColdWaitEndAnimationFile,   &gPutonTCapAnimationFile,     &gPutonTCapAnimationFile,
    &gPutonTCapAnimationFile,     &gPutonTCapAnimationFile,     &gFirstChangeAnimationFile,
    &gLFirstChangeAnimationFile,  &gWFirstChangeAnimationFile,  &gFirstChangeAnimationFile,
    &gScaleUpAnimationFile,       &gScaleUpAnimationFile,       &gScaleUpAnimationFile,
    &gScaleUpAnimationFile,       &gSuJumpEndAnimationFile,     &gSuJumpEndAnimationFile,
    &gSuJumpEndAnimationFile,     &gSuJumpEndAnimationFile,     &gSuJumpAnimationFile,
    &gSuJumpAnimationFile,        &gSuJumpAnimationFile,        &gSuJumpAnimationFile,
    &gSuWalkEndAnimationFile,     &gSuWalkEndAnimationFile,     &gSuWalkEndAnimationFile,
    &gSuWalkEndAnimationFile,     &gSuWalkAnimationFile,        &gSuWalkAnimationFile,
    &gSuWalkAnimationFile,        &gSuWalkAnimationFile,        &gSuWalkStartAnimationFile,
    &gSuWalkStartAnimationFile,   &gSuWalkStartAnimationFile,   &gSuWalkStartAnimationFile,
    &gSuWaitAnimationFile,        &gSuWaitAnimationFile,        &gSuWaitAnimationFile,
    &gSuWaitAnimationFile,        &gSuHipedAnimationFile,       &gSuHipedAnimationFile,
    &gSuHipedAnimationFile,       &gSuHipedAnimationFile,       &gSuHipatAnimationFile,
    &gSuHipatAnimationFile,       &gSuHipatAnimationFile,       &gSuHipatAnimationFile,
    &gSuHipsrAnimationFile,       &gSuHipsrAnimationFile,       &gSuHipsrAnimationFile,
    &gSuHipsrAnimationFile,       &gSuRunAnimationFile,         &gSuRunAnimationFile,
    &gSuRunAnimationFile,         &gSuRunAnimationFile,         &gReturnNocapAnimationFile,
    &gReturnNocapAnimationFile,   &gReturnNocapAnimationFile,   &gReturnNocapAnimationFile,
    &gSwimAnimationFile,          &gSwimAnimationFile,          &gSwimAnimationFile,
    &gSwimAnimationFile,          &gSwimInAnimationFile,        &gSwimInAnimationFile,
    &gSwimInAnimationFile,        &gSwimInAnimationFile,        &gSwimWaitAnimationFile,
    &gSwimWaitAnimationFile,      &gSwimWaitAnimationFile,      &gSwimWaitAnimationFile,
    &gPaddle1AnimationFile,       &gPaddle1AnimationFile,       &gPaddle1AnimationFile,
    &gPaddle1AnimationFile,       &gPaddle2AnimationFile,       &gPaddle2AnimationFile,
    &gPaddle2AnimationFile,       &gPaddle2AnimationFile,       &gPaddleEndAnimationFile,
    &gPaddleEndAnimationFile,     &gPaddleEndAnimationFile,     &gPaddleEndAnimationFile,
    &gSwimStarGetAnimationFile,   &gSwimStarGetAnimationFile,   &gSwimStarGetAnimationFile,
    &gSwimStarGetAnimationFile,   &gSwimDamageAnimationFile,    &gSwimDamageAnimationFile,
    &gSwimDamageAnimationFile,    &gSwimDamageAnimationFile,    &gSwimAttackAnimationFile,
    &gSwimAttackAnimationFile,    &gSwimAttackAnimationFile,    &gSwimAttackAnimationFile,
    &gSwimCarryAnimationFile,     &gSwimCarryAnimationFile,     &gSwimCarryAnimationFile,
    &gSwimCarryAnimationFile,     &gPaddleCarryAnimationFile,   &gPaddleCarryAnimationFile,
    &gPaddleCarryAnimationFile,   &gPaddleCarryAnimationFile,   &gSwimThrowAnimationFile,
    &gSwimThrowAnimationFile,     &gSwimThrowAnimationFile,     &gSwimThrowAnimationFile,
    &gOpGoAnimationFile,          &gLOpNodAnimationFile,        &gWOpNodAnimationFile,
    &gYOpLieToSitAnimationFile,   &gOpWaitAnimationFile,        &gOpWaitAnimationFile,
    &gOpWaitAnimationFile,        &gYOpSitToStandAnimationFile, &gYOpSitWaitAnimationFile,
    &gLOpTurnAnimationFile,       &gWOpTurnAnimationFile,       &gYOpSitWaitAnimationFile,
    &gYOpStandWaitAnimationFile,  &gLOpLookWarioAnimationFile,  &gWOpLookLuigiAnimationFile,
    &gYOpStandWaitAnimationFile,  &gWOpPointAnimationFile,      &gWOpPointAnimationFile,
    &gWOpPointAnimationFile,      &gWOpPointAnimationFile,      &gEdWaitAnimationFile,
    &gLEdWaitAnimationFile,       &gWEdWaitAnimationFile,       &gYEdWaitAnimationFile};
/* Frame windows ahead of the handler PMF band. */
u8 sDeadHitFallFrames[] = {46, 20, 0, 0};
u16 sPunchKickCooldowns[] = {6, 9, 15, 0};
u8 sHurtLandFrames[] = {24, 24, 9, 10, 46, 18, 0, 0};
u8 sHurtFallStartFrames[] = {9, 10, 0, 0, 0, 0, 0, 0};
extern int sHurtWaterAnims[];
extern u32 sDeadHitDieAnims[];
int sStuckInGroundStartAnims[3] = {PLAYER_ANIM_SDROP_LEG, PLAYER_ANIM_SDROP_HEAD, PLAYER_ANIM_SDROP_HIP};
u32 sStuckInGroundWaitAnims[3] = {PLAYER_ANIM_SDROP_LEG_WAIT, PLAYER_ANIM_SDROP_HEAD_WAIT, PLAYER_ANIM_SDROP_HIP_WAIT};
u32 sStuckInGroundEndAnims[3] = {PLAYER_ANIM_SDROP_LEG_END, PLAYER_ANIM_SDROP_HEAD_END, PLAYER_ANIM_SDROP_HIP_END};
}

static inline int IsHoldingObject(daPly_c *player) {
    return player->mHeldObj != 0;
}

static inline int IsRidingShell(daPly_c *player) {
    return player->mRidingShell != 0;
}

static inline int HasObjInMouth(daPly_c *player) {
    return player->mObjInMouth != 0;
}

/* The actors the player tests for or spawns, by the actor id the profile
   table gives them; the names are the game's own debug names. */
enum PlayerActorId {
    daPly_ACTOR_YOSHI_EGG     = 0x009,
    daPly_ACTOR_HATENA_BLOCK  = 0x014, /* the yellow "?" block */
    daPly_ACTOR_ITEM_BLOCK    = 0x015,
    daPly_ACTOR_DOSUN         = 0x0a1, /* Thwomp */
    daPly_ACTOR_BATAN         = 0x0a4, /* Whomp */
    daPly_ACTOR_BATANKING     = 0x0a5, /* Whomp King */
    daPly_ACTOR_STAR          = 0x0b2,
    daPly_ACTOR_SILVER_STAR   = 0x0b3,
    daPly_ACTOR_BOMBKING      = 0x0bd, /* King Bob-omb */
    daPly_ACTOR_HOLHEI        = 0x0be,
    daPly_ACTOR_PLAYER        = 0x0bf,
    daPly_ACTOR_BATTA_BLOCK   = 0x0c1,
    daPly_ACTOR_BLOCK_S       = 0x0c2,
    daPly_ACTOR_BOMBHEI       = 0x0ce, /* Bob-omb */
    daPly_ACTOR_MONKEY_THIEF  = 0x10b, /* Ukiki, the cap thief */
    daPly_ACTOR_MONKEY_STAR   = 0x10c, /* Ukiki, the one with a star */
    daPly_ACTOR_OBJ_MARIO_CAP = 0x10d, /* a cap lying on the ground */
    daPly_ACTOR_KOOPATAIL     = 0x116, /* Bowser's tail */
    daPly_ACTOR_OBJ_KEY       = 0x11a,
    daPly_ACTOR_DOKAN         = 0x12a, /* a warp pipe */
    daPly_ACTOR_POWER_UP_ITEM = 0x132,
    daPly_ACTOR_OBJ_1UPLOGO   = 0x14b
};

static inline int IsPlayerActor(dActor_c *actor) {
    return actor->actorID == daPly_ACTOR_PLAYER;
}

static inline int IsVsMode(void) {
    return gGameMode == GAME_MODE_VS;
}

static inline int IsCastleFallCutsceneRunning(void) {
    return gGameMode == GAME_MODE_CASTLE_FALL;
}

static inline int IsFlagSet(dActor_c *actor, u32 bit) {
    return (actor->mFlags & bit) != 0;
}

static inline int IsActorID(dActor_c *actor, int id) {
    return actor->actorID == id;
}

static inline int IsBeingEaten(dActor_c *actor) {
    return (actor->mFlags & MFLAG_YOSHI_MOUTH_A) != 0;
}

/* 20.12 offset added before the camera update: (0, -205.0, 410.0). The SDK's
 * POD VecFx32 keeps the literal in .data; Vector3's constructors would make
 * it dynamic. Kept (#821 r77): so LoopEndlessStairs's VEC_Add, whose
 * CalcLib.h overload takes the game's Vector3, casts it at the call. */
VecFx32 sEndlessStairsOffset = {0, -0xcd000, 0x19a000};
extern "C" {
extern ModelFile gLuigiCapModelFile;
extern ModelFile gNumberModelFile;
extern ModelFile gWarioCapModelFile;
extern ModelFile gAbukuModelFile;
extern ModelFile gMarioCapModelFile;
extern int sBodyClsnOffset[];
extern int gMirrorLuigiFadeDither;
extern int gMirrorLuigiFade;
}

extern void EnterBigBoosHaunt(void);
extern void ExitLevel(void);
extern "C" void ReleaseTransitionFaderIfIdle(void);
extern "C" void OpenCircleWipe(void);
extern void CloseCircleWipe(void);
extern "C" {
extern int _fls(int a, int b);
extern int _fgr(int a, int b);
extern int _fflt(int a);
}

#include "Message.h"
#include "BgChEvt.h"
#include "LinkSettings.h"

extern "C" int dBgCh_Actr_IsOnCeiling(dBgCh_Actr *);
extern "C" void *dBgCh_Actr_GetUnderResult(void *);
extern void dBgCh_Actr_SetMaxNormalY(dBgCh_Actr *, int);
extern "C" int CLPS_IsToxic(int *);
extern "C" void Link_SetPlayerInputYaw(int idx, unsigned short val);
extern int Slope_IsSteep(unsigned int sel, int r1);
#include "daDoor_c.h"
#include "Sublevel.h"
#include "Link.h"

/* daPly_c::mStateStep in St_Squish (CrushFromAbove starts at SQUISH_STEP_CRUSHED). */
#define SQUISH_STEP_PRESSING 0
#define SQUISH_STEP_RECOVER 1
#define SQUISH_STEP_FLAT 2
#define SQUISH_STEP_HURT 3
#define SQUISH_STEP_CRUSHED 4

/* daPly_c::mStateStep in St_Cannon. */
#define CANNON_STEP_ENTER 0
#define CANNON_STEP_AIM 1
#define CANNON_STEP_SHOT 2
#define CANNON_STEP_TO_FLY 3

/* daPly_c::mJumpComboStage, the jump of the single/double/triple chain. */
#define JUMP_COMBO_SINGLE 0
#define JUMP_COMBO_DOUBLE 1
#define JUMP_COMBO_TRIPLE 2

/* Die kinds, kept in daPly_c::mStateStep during St_DeadPit (see Die). */
#define PLAYER_DEATH_FELL_OUT 1
#define PLAYER_DEATH_KNOCKED_DOWN 2
#define PLAYER_DEATH_QUICKSAND 3
#define PLAYER_DEATH_ELECTROCUTED 4
#define PLAYER_DEATH_TOXIC_GAS 5
#define PLAYER_DEATH_EATEN 6
#define PLAYER_DEATH_OUT_OF_AIR 7
#define PLAYER_DEATH_DROWNED 8
#define PLAYER_DEATH_WHIRLPOOL 9

/* daPly_c::mPunchKickStep, the index into sPunchKickAnims. */
#define PUNCH_KICK_STEP_PUNCH 0
#define PUNCH_KICK_STEP_KICK 2

/* daPly_c::mHeadRotMode, how UpdateBoneRotations applies mHeadRot. */
#define HEAD_ROT_OFF 0
#define HEAD_ROT_ADD 1
#define HEAD_ROT_SET 2
#define HEAD_ROT_SET_SWIZZLED 3
#define HEAD_ROT_EASE_BACK 4

/* daPly_c::mRootMotionMode: an odd value latches the bone translation, the even one after it applies it. */
#define ROOT_MOTION_OFF 0
#define ROOT_MOTION_HORZ_LATCH 1
#define ROOT_MOTION_WITH_Y_LATCH 3

/* daPly_c::mStatePhase values, named after the function each one runs. */
#define PHASE_JUMBO_STAR_CUTSCENE_FALLING 0
#define PHASE_JUMBO_STAR_CUTSCENE_FLYING 2

/* StartEvent ids (mEventId): the once-per-file explanation messages of the
   power-ups and of the first cap; 7 and up are the level events. */
#define PLAYER_EVENT_NONE 0
#define PLAYER_EVENT_WING_CAP 1
#define PLAYER_EVENT_BALLOON 2
#define PLAYER_EVENT_VANISH 3
#define PLAYER_EVENT_METAL 4
#define PLAYER_EVENT_FIRE 5
#define PLAYER_EVENT_FIRST_CAP 6
#define PLAYER_EVENT_FIRST_LEVEL_EVENT 7

/* UpdateEvent's mEventStep: aim the camera, freeze the other actors, open
   the explanation, wait for it to close, then for the camera to come back. */
#define PLAYER_EVENT_STEP_AIM_CAMERA 0
#define PLAYER_EVENT_STEP_FREEZE 1
#define PLAYER_EVENT_STEP_OPEN_MESSAGE 2
#define PLAYER_EVENT_STEP_WAIT_MESSAGE 3
#define PLAYER_EVENT_STEP_WAIT_CAMERA 4

/* St_LevelEnter's mStateStep: the entry kind, from sLevelEnterKindByEntrance by
   entrance; StartLevelEntry moves it to the LOST_LIFE / WITH_STAR variant on a
   course return (gPrevReturnState 2 / 1) and St_LevelEnter_Init to WITH_KEY when
   a key comes back. 6, 7 and 14 are never produced by the table. */
#define LEVEL_ENTER_STAND 0
#define LEVEL_ENTER_SWIM 1
#define LEVEL_ENTER_FLY 2               /* Mario only; the others get FLY_ROLL */
#define LEVEL_ENTER_ROLL 3
#define LEVEL_ENTER_FALL 4
#define LEVEL_ENTER_FALL_LOST_LIFE 5
#define LEVEL_ENTER_RETURN 8
#define LEVEL_ENTER_RETURN_LOST_LIFE 9
#define LEVEL_ENTER_FLY_ROLL 0xa
#define LEVEL_ENTER_PAINTING 0xb        /* jumps out of the painting */
#define LEVEL_ENTER_PAINTING_LOST_LIFE 0xc
#define LEVEL_ENTER_JUMP_OUT 0xd
#define LEVEL_ENTER_FALL_WITH_STAR 0xf
#define LEVEL_ENTER_RETURN_WITH_KEY 0x10
#define LEVEL_ENTER_JUMP_OUT_SHORT 0x11 /* JUMP_OUT with a 2-frame launch wait */
#define LEVEL_ENTER_PAINTING_WITH_KEY 0x12

/* St_LevelEnter's mStateWork: the sLevelEnterSteps slot that runs. */
#define LEVEL_ENTER_PHASE_FALL 0
#define LEVEL_ENTER_PHASE_LANDING 1
#define LEVEL_ENTER_PHASE_FINISH 2
#define LEVEL_ENTER_PHASE_FLY_IN 3
#define LEVEL_ENTER_PHASE_FIND_WATER 4
#define LEVEL_ENTER_PHASE_LAUNCH 5
#define LEVEL_ENTER_PHASE_SHOW_KEY 6

/* daPly_c::mLoadedResourceFlags: what InitResources and the character change
   loaded beyond the player's own files, so CleanupResources releases it. */
#define PLAYER_RES_SILVER_STARS     0x1   /* the silver stars and their number */
#define PLAYER_RES_MARIO_CAP        0x2
#define PLAYER_RES_LUIGI_CAP        0x4
#define PLAYER_RES_WARIO_CAP        0x8
#define PLAYER_RES_KEY_MODELS       0x10
#define PLAYER_RES_POWERUP_MODELS   0x20  /* mega Mario, the wings, metal Wario */
#define PLAYER_RES_OTHER_CHAR_ANIMS 0x40  /* the animations of the character it turned into */

/* daPly_c::mCapFlags: the phase of a cap (character) change, each lasting
   mCapTimer frames, plus OTHER_CHAR when the new cap is not the player's own
   character (it flickers faster). StartCapChange starts at SETTLE. */
#define CAP_PHASE_MASK 7
#define CAP_PHASE_NONE 0
#define CAP_PHASE_TOON_ON 1
#define CAP_PHASE_WAIT 2
#define CAP_PHASE_LOAD_ANIMS 3
#define CAP_PHASE_FLICKER 4
#define CAP_PHASE_SETTLE 5
#define CAP_PHASE_FADE 6
#define CAP_PHASE_TOON_OFF 7
#define CAP_FLAG_OTHER_CHAR 0x8000

/* daPly_c::mAnimScriptId: 1 + the index of the script in sAnimScripts (OP_ for
 * the opening, ED_ for the ending), 0 for none. */
#define ANIM_SCRIPT_NONE 0
#define ANIM_SCRIPT_OP_WAIT 1
#define ANIM_SCRIPT_OP_GO 2
#define ANIM_SCRIPT_OP_STAND_UP 3
#define ANIM_SCRIPT_OP_POINT 4
#define ANIM_SCRIPT_ED_WAIT 5
#define ANIM_SCRIPT_ED_LOOK_LEFT 6
#define ANIM_SCRIPT_ED_NOD 7
#define ANIM_SCRIPT_ED_CAP_OFF 8
#define ANIM_SCRIPT_ED_KISS_WAIT 9
#define ANIM_SCRIPT_ED_KISS_TO_POSE 10
#define ANIM_SCRIPT_ED_WAVE 11
#define ANIM_SCRIPT_ED_PUT_UP_WAIT 12
#define ANIM_SCRIPT_ED_KISS_POSE 13
#define ANIM_SCRIPT_ED_FLY_START 14
#define ANIM_SCRIPT_ED_FLY 15
#define ANIM_SCRIPT_ED_LOOK_LEFT2 16
#define ANIM_SCRIPT_ED_BRAKE 17
#define ANIM_SCRIPT_ED_CAP_OFF_WAIT 18

/* daPly_c::mQuicksandRunFlags: Luigi stood on quicksand this frame (ON_SAND),
   and ArmQuicksandRunTimer already ran for this stay (LATCHED). */
#define QUICKSAND_RUN_ON_SAND 0x1
#define QUICKSAND_RUN_LATCHED 0x80

/* Durations, in frames. */
#define POWERUP_DURATION 600          /* metal, vanish, fire, balloon, mega */
#define WING_CAP_DURATION 1800
#define POWERUP_BLINK_FRAMES 63       /* PrepareDraw flickers the last ones */
#define HURT_INVINCIBLE_FRAMES 36
#define SLEEP_IDLE_FRAMES 900         /* St_Wait: idle time before the yawn */
#define DIZZY_FRAMES 300
#define TELEPORT_FADE_FRAMES 0x10     /* St_Teleport: frames at zero opacity */
#define TELEPORT_COOLDOWN_FRAMES 60
#define YOSHI_MOUTH_HOLD_FRAMES 90
#define YOSHI_EGG_FRAMES 210

/* St_OnWall's mStateStep, the index into sOnWallAnims. */
#define ON_WALL_STEP_SIDLE_LEFT 0
#define ON_WALL_STEP_SIDLE_RIGHT 1
#define ON_WALL_STEP_PUSH 2

/* St_DeadHit's mStateWork: falling, landed, the dying animation, dead. */
#define DEAD_HIT_WORK_FALL 0
#define DEAD_HIT_WORK_LAND 1
#define DEAD_HIT_WORK_DIE 2
#define DEAD_HIT_WORK_DEAD 3

/* mStateStep of the smaller states, by state. */
/* St_CeilingGrate */
#define CEILING_GRATE_STEP_GRAB 0
#define CEILING_GRATE_STEP_HANG 1
#define CEILING_GRATE_STEP_MOVE 2
/* St_Crouch */
#define CROUCH_STEP_START 0
#define CROUCH_STEP_WAIT 1
#define CROUCH_STEP_END 2
#define CRAWL_STEP_START 3
#define CRAWL_STEP_MOVE 4
#define CRAWL_STEP_END 5
/* St_BurnFire */
#define BURN_STEP_JUMP 0
#define BURN_STEP_RUN 1
/* St_OpeningWakeUp */
#define OPENING_STEP_SIT_DOWN 0
#define OPENING_STEP_SITTING 1
#define OPENING_STEP_STAND_UP 2
#define OPENING_STEP_STANDING 3
/* St_Respawn */
#define RESPAWN_STEP_FALL 0
#define RESPAWN_STEP_LAND 1
#define RESPAWN_STEP_STAND 2
/* St_SwingPlayer */
#define SWING_STEP_EAT_OUT 0
#define SWING_STEP_PULL 1
#define SWING_STEP_SUCCESS 2
#define SWING_STEP_FAIL 3
/* St_Teleport */
#define TELEPORT_STEP_FADE_OUT 0
#define TELEPORT_STEP_FADE_IN 1
/* St_Headstand */
#define HEADSTAND_STEP_START 2
#define HEADSTAND_STEP_WAIT 3
#define HEADSTAND_STEP_END 4
/* St_Owl */
#define OWL_STEP_RISE 0
#define OWL_STEP_CARRIED 1
#define OWL_STEP_MESSAGE 2
#define OWL_STEP_CAMERA_BACK 3
#define OWL_STEP_CARRIED_TIMED 4

#define PLY_NO_FLOOR_Y 0x80000000 /* floor/water/toxic height probe sentinel: the probe hit nothing */

#define ENDLESS_STAIRS_STAR_COUNT              80 /* stars from which the endless stairs stop looping */
#define GROUND_SOUND_SUBMUSIC_A                0xa /* mGroundSoundType whose sub music UpdateGroundSubSound mixes in */
#define GROUND_SOUND_SUBMUSIC_B                0xb /* mGroundSoundType whose sub music UpdateGroundSubSound mixes in */


#define DASH_CHARGE_FRAMES                     30 /* frames of dash held before the full-speed run anim */
#define DASH_ANIM_SPEED_STEP                   0x111 /* run anim speed gained per charge frame (about 2.0 / DASH_CHARGE_FRAMES) */


#define CLIMB_WALK_TIMER_FRAMES                3 /* mWalkTimer set when a climb starts */
#define CROUCH_TIMER_FRAMES                    10 /* mCrouchTimer */
#define HOLD_HEAVY_TIMER_FRAMES                10 /* mHoldHeavyTimer */
#define DASH_BOOST_TIMER_FRAMES                30 /* mDashBoostTimer */
#define STICK_GRACE_TIMER_FRAMES               4 /* mStickGraceTimer */
#define SCALE_ANIM_HOLD_FRAMES                 10 /* mScaleAnimTimer: pause between the squash and the recovery */
#define SLIDE_STOPPED_FRAMES                   30 /* mSlideStoppedTimer value at which a slide counts as over */


#define MARIO_CAP_KIND_ED_CAP_OFF              0x14 /* daObjMarioCap param (low byte): cap of ANIM_SCRIPT_ED_CAP_OFF */
#define MARIO_CAP_KIND_ED_KISS_WAIT            0x15 /* daObjMarioCap param (low byte): cap of ANIM_SCRIPT_ED_KISS_WAIT */
#define MARIO_CAP_KIND_ED_KISS_TO_POSE         0x16 /* daObjMarioCap param (low byte): cap of ANIM_SCRIPT_ED_KISS_TO_POSE */
#define MARIO_CAP_KIND_CHANGE                  0xa /* daObjMarioCap param (low byte): the cap of a cap change */
#define MARIO_CAP_KIND_DOOR_REWARD             0xf /* daObjMarioCap param (low byte): the cap UpdateDoorReward shows */
#define MARIO_CAP_KIND_DROPPED                 5 /* daObjMarioCap param (low byte): a cap blown off or spat out */


#define PLAYER_HEALTH_FULL                     0x880 /* gPlayerHealth with the meter full (eight wedges) */
#define TALK_ARG_FIELD_MASK                    3 /* mStateArg of St_Talk: two 2-bit fields */
#define TALK_ARG_CAMERA_SHIFT                  2 /* mStateArg of St_Talk: camera mode field position (the low field is the after-message action) */
#define TALK_AFTER_END                         0 /* after the message: end the talk */
#define TALK_AFTER_HELD_BY_ACTOR               1 /* after the message: stay held by the actor */
#define TALK_AFTER_FADE_MUSIC                  2 /* after the message: fade out the Kuppa message music first */
#define TALK_CAMERA_LOOK_TARGET                0 /* camera: look at mStateTarget */
#define TALK_CAMERA_TALK                       1 /* camera: talk state */
#define TALK_CAMERA_FLAG_3                     2 /* camera: SetFlag_3 */


#define PLAYER_TEXSEQ_VS_FIRST                 0x11 /* first tex seq anim prepared in VS mode (otherwise all from 0) */
#define PLAYER_TEXSEQ_END                      0x19 /* tex seq anim past the last prepared; the one before it also starts on mTexSeqBody */


#define PLY_BONE_SPINE                         8 /* body model bone posed by mSpineRot */
#define PLY_BONE_HEAD                          15 /* body model bone posed by mHeadRot */
#define GROUND_SOUND_WATER                     3 /* mGroundSoundType */
#define RGB555_R_MASK                          0x1f /* BGR555 red field */
#define RGB555_G_MASK                          0x3e0 /* BGR555 green field */
#define RGB555_B_MASK                          0x7c00 /* BGR555 blue field */


#define CONTROLLER_INPUT_STRIDE                0x18 /* sizeof one gControllerInputs entry */
#define STICK_LOW_SINGLE                       0x471 /* stick magnitude threshold (fixed point), single-hand controls */
#define STICK_LOW_DUAL                         0x555 /* same threshold, dual-hand controls */
#define STICK_HIGH_SINGLE                      0x955 /* higher stick magnitude threshold, single-hand controls */
#define STICK_HIGH_DUAL                        0xaaa /* same threshold, dual-hand controls */
#define STICK_SCALE_SINGLE                     0x24 /* stick scale, single-hand controls */
#define STICK_SCALE_DUAL                       0x30 /* stick scale, dual-hand controls */
#define STICK_LOSPD_SINGLE                     0xa /* low-stick speed step, single-hand controls */
#define STICK_LOSPD_DUAL                       0x10 /* low-stick speed step, dual-hand controls */
#define STICK_HISPD_SINGLE                     0x15 /* high-stick speed step, single-hand controls */
#define STICK_HISPD_DUAL                       0x20 /* high-stick speed step, dual-hand controls */
#define STICK_FULL_SINGLE                      0xdc7 /* stick magnitude counted as full, single-hand controls */
#define STICK_FULL_DUAL                        0xe00 /* same, dual-hand controls */
#define PLAYER_OPACITY_MAX                     0x1f /* mOpacity when fully visible */
#define EGG_PARAM_COUNT_MASK                   0xf /* mEggParams: coin count field */
#define EGG_PARAM_COUNT_SHIFT                  2 /* mEggParams: coin count field position */


#define FLOOR_CLASS_NORMAL                     0 /* mFloorClass: default slipperiness */
#define FLOOR_CLASS_GRIPPY_A                   1 /* mFloorClass: no slope acceleration; the class SetFloorSurfaceInfo latches on */
#define FLOOR_CLASS_GRIPPY_B                   2 /* mFloorClass: no slope acceleration (a crawling player on a flat floor counts as this) */
#define FLOOR_CLASS_SLIPPERY                   3 /* mFloorClass: slippery */
#define FLOOR_CLASS_VERY_SLIPPERY_A            4 /* mFloorClass: very slippery, same tables as B */
#define FLOOR_CLASS_VERY_SLIPPERY_B            5 /* mFloorClass: very slippery; ShouldBeginSliding slides at once */
#define QUICKSAND_JUMP_TIMER_FRAMES            2 /* mQuicksandJumpTimer after landing in quicksand */
#define WATER_ENTRY_WALK_TIMER_FRAMES          15 /* mWalkTimer set when entering water */
#define SWIM_ENTRY_JUMP_COMBO_FRAMES           20 /* mJumpComboTimer set when entering water to swim */
#define RACE_TIMER_CLOCK_HZ                    33514000 /* the bus clock, which gRaceTimer's ticks are a 1/64th of */
#define RACE_STAR_TIME_LIMIT_SECONDS           20 /* the race reward star only appears within this time */
#define LOW_HEALTH_ALARM_MAX                   2 /* health at or below which the alarm loop plays */
#define PLAYER_HEALTH_UNIT                     0x100 /* one unit of gPlayerHealth (GetHealth reads it shifted right by 8) */
#define TOXIC_DAMAGE_INTERVAL_FRAMES           64 /* mDamageTickTimer between toxic gas hurts */
#define QUICKSAND_RUN_TIMER_FRAMES             30 /* mQuicksandRunTimer */
#define WATER_RUN_TIMER_FAST_FRAMES            60 /* mWaterRunTimer when entering fast enough */
#define WATER_RUN_TIMER_SLOW_FRAMES            30 /* mWaterRunTimer when entering slower, and the cap once slow */
#define SPLINE_NUM_CONTROL_POINTS              4 /* keyframes blended by AnimSplinePoll */
#define SPLINE_SPEED_DIVISOR                   1000 /* keyframe speed is in thousandths of a keyframe per frame */
#define JUMBO_STAR_DUST_FRAME_A                0x6d /* jumbo star fly anim: first frame with a dust puff */
#define JUMBO_STAR_DUST_FRAME_B                0x8d /* jumbo star fly anim: second frame with a dust puff */
#define JUMBO_STAR_VOICE_FRAME_A               0x77 /* jumbo star fly anim: frame of NCS_SE_VO_JUMP_M0 */
#define JUMBO_STAR_VOICE_FRAME_B               0x97 /* jumbo star fly anim: frame of NCS_SE_VO_JUMP_B0 */
#define OPENING_WIPE_WAIT_FRAMES               38 /* mStateWaitTimer after OpenCircleWipe in the opening */
#define RESPAWN_TIMER_FRAMES                   10 /* mStateTimer when a respawn starts */
#define PLAYER_EVENT_FREEZE_FRAMES             10 /* mEventWait before the event message opens */
#define FIRST_CAP_SOUND_OBJ_TYPE               5 /* SpawnSoundObj argument for the first-cap event */
#define FIRST_CAP_SOUND_ID                     0x2a /* sound object id the first-cap event watches */
#define KUPPA_MSG_BGM_FRAMES                   30 /* StartKuppaMsgBgm duration */
#define PLAYER_EVENT_BOMBHEI_MAP               7 /* event of SUBLEVEL_BOMBHEI_MAP */
#define PLAYER_EVENT_BATTAN_KING_MAP           8 /* event of SUBLEVEL_BATTAN_KING_MAP */
#define PLAYER_EVENT_SNOW_MT                   9 /* event of SUBLEVEL_SNOW_MT (entrance 0) */
#define PLAYER_EVENT_FIRE_LAND                 10 /* event of SUBLEVEL_FIRE_LAND (entrance 0) */
#define PLAYER_EVENT_KOOPA1_MAP                11 /* event of SUBLEVEL_KOOPA1_MAP (entrance 0) */
#define PLAYER_EVENT_HABATAKE                  12 /* event of SUBLEVEL_HABATAKE */


#define ANIM_ED_NOD_PARTICLE_FRAME             0x1e /* PLAYER_ANIM_ED_NOD: frame from which the particle shows */
#define SCRIPT_WINGS_FRAMES                    408 /* wing cap time given by the Kuppa script command */
#define SCRIPT_POS_Y_OFFSET                    2 /* script position record: u16 y, in whole units (shifted by 12) */
#define SCRIPT_POS_Z_OFFSET                    4 /* script position record: u16 z */
#define SCRIPT_POS_ANGLE_OFFSET                6 /* script position record: u16 yaw */
#define SCRIPT_RECORD_CMD_OFFSET               6 /* script command record: command index */
#define SCRIPT_RECORD_ARGS_OFFSET              7 /* script command record: first argument byte */
#define SCRIPT_CMD_SET_POSE                    0
#define SCRIPT_CMD_WALK_TO_POS                 1
#define SCRIPT_CMD_SET_ACTOR_FLAGS             2
#define SCRIPT_CMD_FALL_ASLEEP                 3
#define SCRIPT_CMD_PLAY_VOICE                  4
#define SCRIPT_CMD_PLAY_BANK0_SOUND            5
#define SCRIPT_CMD_PLAY_BANK3_SOUND            6
#define SCRIPT_CMD_PRESS_BUTTONS               7
#define SCRIPT_CMD_GIVE_WINGS                  8
#define SCRIPT_CMD_KNOCK_AWAY                  9
#define SCRIPT_CMD_SET_ANIM_SCRIPT             10
#define SCRIPT_CMD_TURN_TO_ANGLE               11
#define SCRIPT_CMD_SET_WALK_SPEED              12
#define SCRIPT_CMD_DESPAWN                     13
#define HELD_OBJ_QUEUE_SIZE                    5 /* mHeldObjQueue entries (queued Yoshi eggs) */
#define MEGA_KILLS_FOR_1UP                     8 /* mega stomps counted before the 1-up */
#define SCALE_ANIM_SHRINK_FROM_MEGA            3 /* StartScaleAnim kind: scale.y back to 1.0 when mega ends */
#define PLY_BODY_MODEL_METAL                   4 /* mBodyModels slot of the metal body */
#define PLY_HEAD_MODEL_ALT_OFFSET              4 /* mHeadModels: alternate head (capless, or Yoshi's open mouth) at +4 */
#define PLY_HEAD_MODEL_BALLOON                 8 /* head model id of the balloon form */
#define PLY_HEAD_MODEL_METAL                   9 /* head model id of the metal form */
#define PLY_HEAD_MODEL_FIRST_SPECIAL           4 /* head model ids from here are not a character */
#define PLAYER_CHAR_INDEX_MASK                 3 /* character index within a group of PLAYER_ANIM_FILES_PER_ANIM files */
#define PLAYER_ANIM_FILES_PER_ANIM             4 /* gPlayerAnimFiles: one file per character for each anim */
#define PLAYER_ANIM_VS_FIRST                   0x11 /* first anim whose files the VS mode loads (PLAYER_ANIM_E_SHOCK) */
#define PLAYER_ANIM_VS_END                     0x72 /* anim past the last VS file (PLAYER_ANIM_SHOOT_TO_FLY) */
#define PLY_POLYGON_MODE_TOON                  2 /* SetPolygonMode: toon shading (TurnOffToonShading sets 0) */
#define CAP_FLICKER_PERIOD_SAME_CHAR           3 /* cap change flicker: frames per body switch */
#define CAP_FLICKER_PERIOD_OTHER_CHAR          2 /* cap change flicker: frames per body switch when the cap is another character's */
#define CAP_TIME_ROW_LEN                       5 /* sCharacterChangeTimes: entries per row (same character, other character) */
#define CAP_TIME(phase)                        ((phase) - CAP_PHASE_WAIT) /* sCharacterChangeTimes entry holding a phase's duration */
#define CAP_CHANGE_SETTLE_FRAMES               47 /* StartCapChange: first mCapTimer */
#define GROUND_SOUND_SNOW                      6 /* mGroundSoundType */
#define GROUND_SOUND_SAND                      8 /* mGroundSoundType */
#define GROUND_SOUND_FLOWER                    9 /* mGroundSoundType */
#define CURRENT_FLOW_PARTICLE_BACK_OFFSET      0x2bc /* fixed-point distance behind the player */


#define ANIM_ED_CAP_OFF_CAP_REMOVED_FRAME      0xc /* frame of the ending cap-off anim where the cap leaves Mario's head */
#define ANIM_ED_KISS_CAP_BACK_FRAME            0x5d /* frame of the ending kiss anim where the cap is back on */
#define ANIM_ED_KISS_THROW_FRAME               0x45 /* frame of the ending kiss anim with the sparkle and the throw voice */
#define PLY_CRAWL_STEP_FRAME_A                 0xe /* crawl/walk-under cycle: frame where one hand or foot lands */
#define PLY_CRAWL_STEP_FRAME_B                 0x1c /* crawl/walk-under cycle: frame where the other lands */
#define PLY_FOOTSTEP_FRAME_A                   4 /* run cycle: frame of the first footfall */
#define PLY_FOOTSTEP_FRAME_B                   0x13 /* run cycle: frame of the second footfall */
#define PLY_LIFT_GRAB_FRAME                    6 /* pick-up anim: frame at which the held object is flagged as carried */
#define ANIM_RETURN_VOICE_FRAME                0x58 /* frame of the return voice */
#define ANIM_RETURN_CLEAR_SCREEN_FRAME         0x75 /* frame that raises gLevelClearScreenActive */
#define ANIM_RETURN_DOWN_MAMMAMIA_FRAME        0x52 /* PLAYER_ANIM_RETURN_DOWN: frame of the "mamma mia" voice */
#define ANIM_RETURN_STAR_VOICE_FRAME           0x20 /* PLAYER_ANIM_RETURN_STAR: frame of the return voice */
#define ANIM_RETURN_NOCAP_VOICE_FRAME          0x23 /* PLAYER_ANIM_RETURN_NOCAP: frame of the capless voice */
#define ANIM_RETURN_NOCAP_CLEAR_SCREEN_FRAME   0x8e /* PLAYER_ANIM_RETURN_NOCAP: frame that raises gLevelClearScreenActive */
#define ANIM_PUT_CAP_ON_FRAME                  0x1c /* frame where the cap is back on (mHasNoCap cleared) */
#define ANIM_DOOR_UNLOCK_SOUND_FRAME           0x5f /* key door anim: frame of the unlock sound */
#define ANIM_DOOR_KEY_SET_SOUND_FRAME          0x3c /* key door anim: frame of the key-set sound */
#define ANIM_STAR_DOOR_UNLOCK_SOUND_FRAME      0x40 /* star door anim: frame of the unlock sound */
#define ANIM_MEGA_GROW_PARTICLE_A_FRAME        4 /* mega grow anim: frame of kPtclMegaGrowA */
#define ANIM_MEGA_GROW_PARTICLE_B_FRAME        2 /* mega grow anim: frame of kPtclMegaGrowB */
#define ANIM_MEGA_GROW_END_FRAME               0x2f /* mega grow anim: frame where control returns and the mega timer starts */
#define ANIM_STAR_DOOR_TIMER_START_FRAME       0x20 /* frame that sets the 60-frame mStateTimer */
#define ANIM_HANG_JUMP_UP_LAND_SOUND_FRAME     0x1e /* PLAYER_ANIM_HANG_JUMP_UP: frame of the landing sound */
#define ANIM_MARIO_YAWN_VOICE_FRAME            0x5a /* Mario idle fidget: frame of the yawn voice */
#define ANIM_MARIO_TAPWAIST_FRAME_A            0x3a /* Mario idle fidget: first waist tap */
#define ANIM_MARIO_TAPWAIST_FRAME_B            0x44 /* Mario idle fidget: second waist tap */
#define ANIM_LUIGI_YAWN_VOICE_FRAME            0x6e /* Luigi idle fidget: frame of the yawn voice */
#define ANIM_LUIGI_HANDRUB_FRAME               0x32 /* Luigi idle fidget: frame of the hand-rub sound */
#define ANIM_WARIO_NECK_FRAME                  0x20 /* Wario idle fidget: frame of the neck sound */
#define ANIM_WARIO_SHOULDER_FRAME_A            0x47 /* Wario idle fidget: first shoulder sound */
#define ANIM_WARIO_SHOULDER_FRAME_B            0x60 /* Wario idle fidget: second shoulder sound */
#define ANIM_YOSHI_BOUND_FRAME                 0xad /* Yoshi idle fidget: frame of the bound sound */
#define YOSHI_MOUTH_ANIM_RESET_FRAME           3 /* Yoshi egg anim: frame that resets the mouth anim */
#define YOSHI_EGG_LAY_FRAME                    7 /* Yoshi egg anim: frame where the mouth object becomes an egg */
#define YOSHI_EAT_OBJ_TO_BODY_FRAME            0xa /* Yoshi eat anim: frame where the mouth object is moved onto Yoshi */
#define YOSHI_EAT_TRY_FRAME                    0xc /* Yoshi eat anim: frame of the OnYoshiTryEat check */
#define YOSHI_SPIT_START_FRAME                 3 /* Yoshi spit anim: frame where the head eat-out anim starts */
#define YOSHI_SPIT_RELEASE_FRAME               4 /* Yoshi spit anim: frame where the object leaves the mouth */
#define YOSHI_EGG_THROW_FRAME                  6 /* Yoshi egg throw anim: frame where the egg is thrown */
#define SQUISH_SCAN_NONE_ABOVE -64         /* GetCeilingHeight probe result when no ceiling line is hit */
#define SQUISH_SCAN_MAX 0xa0               /* ceiling probe result cap (160 units) */
#define SQUISH_FLATTEN_START 0x20          /* squish: ceiling gap below which the player is flattened */
#define SQUISH_HURT_UNITS 3                /* health units lost when flattened without metal */
#define HURT_VARIANT_DIZZY 2               /* mStateWork >> 4 of St_Hurt: dizzy stars */
#define WAKE_UP_AIRBORNE 2                 /* CheckWakeUpInput result: airborne, St_Fall entered */
#define BLEND_BRIGHTNESS_ALL_PLANES 0x3f   /* G2_SetBlendBrightness plane mask: both layers and the backdrop */
#define PLAYER_MODEL_SETS 4                  /* per character: one body model, one capped head model, one cap-less head model (at +PLAYER_HEAD_NOCAP_BASE) */
#define PLAYER_HEAD_NOCAP_BASE 4             /* mHeadModels index of the first cap-less head */
#define PLAYER_MODEL_INDEX_YOSHI 3           /* index of Yoshi's body and head models (PLAYER_CHAR_YOSHI) */
#define PLAYER_ID_SHIFT 6                    /* param1 >> 6 & 3: mPlayerNo */
#define PLAYER_SUB_SHIFT 3                   /* param1 >> 3 & 7: cap/costume sub-index */
#define SLIDE_FLAT_NORMAL_Y_SLIPPERY 0xf04   /* mFloorNormal.y above this on a slippery floor: slide stops (cos of the slope, 20.12) */
#define SLIDE_FLAT_NORMAL_Y_VERY_SLIPPERY 0xf74
#define SLIDE_FLAT_NORMAL_Y_DEFAULT 0xddb
#define PLAYER_FALL_DAMAGE_BIG 4             /* health units lost, fall above FX32_CONST(3000) */
#define PLAYER_FALL_DAMAGE_MEDIUM 2          /* health units lost, fall above FX32_CONST(1150) */
#define PLAYER_INVINCIBLE_BLINK_BIT 2        /* mInvincibleTimer bit tested while electrocuted (St_Electrocute); other states test bit 0 */
#define PLY_SHADOW_ALPHA 0xf                 /* DropShadowRadHeight last argument */
#define PLY_BONE_FLY_TRAIL_A 14                /* body model bone that emits kPtclFlyJoint while flying */
#define PLY_BONE_FLY_TRAIL_B 11                /* the other bone that emits kPtclFlyJoint */
#define FLY_LOOP_PITCH_MAX 0x100               /* St_Fly: cap of the looping sound pitch */
#define LAND_TIMER_FRAMES 2                    /* St_Land: mStateTimer after the landing checks */
#define LAND_COMBO_FRAMES 8                    /* GetLandingAnim: mJumpComboTimer set on a fresh landing */
#define CRAZED_CRATE_BOUNCE_LARGE 2            /* sCrazedCrateBounceHorzSpeeds index of the bounce with the large box sound */
#define PUNCH_KICK_COOLDOWN_FRAMES 16          /* mPunchKickCooldown after a punch or kick ends */
#define PUNCH_KICK_INIT_TIMER_FRAMES 2          /* St_PunchKick_Init: mStateTimer */
#define DCC_STUN_HIT 0x10000                    /* mdCcAcPos_c.hitFlags bit that sends the other player into St_DizzyStars */
#define GROUND_POUND_STEP_START 2               /* St_GroundPound mStateStep at the start: the player is lifted by 10 units a frame */
#define GROUND_POUND_LAND_TIMER_FRAMES 6        /* mStateTimer after the pound lands */
#define BALLOON_WOBBLE_LIMIT 0x100              /* UpdateBalloonWobble: speed beyond which it is damped */
#define BALLOON_WOBBLE_DAMP 0x20                /* damping step beyond the limit */
#define BALLOON_WOBBLE_PULL 0x10                /* pull back against the angle's sign */
#define BALLOON_BOUNCE_SOUND_FRAMES 30          /* PlayBalloonBounceSound: mStateArg cooldown */
#define BALLOON_JUMP_TIMER_FRAMES 8             /* St_Balloon_Main: mStateTimer after the balloon jump sound */
#define BALLOON_BOUNCE_WAIT_FRAMES 30           /* St_Balloon_Main: mStateWaitTimer after a ceiling bounce */
#define QUICKSAND_JUMP_FRAMES 6                 /* St_JumpQuicksand_Main: frames spent climbing out */
#define OWL_CARRIED_TIMED_FRAMES 60             /* mStateTimer of OWL_STEP_CARRIED_TIMED */
#define OWL_MESSAGE_ID 0xa3                     /* message opened when the owl carries the player high enough */
#define HURT_ARG_INVINCIBLE 2                  /* St_Hurt mStateArg bit: the hurt grants HURT_INVINCIBLE_FRAMES afterwards */
#define HURT_JUMP_COMBO_FRAMES 5                /* St_Hurt_Init: mJumpComboTimer */
#define FALL_CHECK_NONE 0                       /* CheckFallDamage: no fall damage */
#define FALL_CHECK_HURT 1                       /* CheckFallDamage: hurt or dead state entered */
#define FALL_CHECK_BIG_LANDING 2                /* CheckFallDamage: TryEnterBigFallLanding took over */
#define SWING_START_QUARTER_TURNS 5             /* TryStartSwingPlayer: quarter turns of the stick needed */
#define SWING_START_FRAMES 60                   /* TryStartSwingPlayer: mStateTimer window for the turns */
#define SWING_SPIN_TIMER_FRAMES 10              /* St_SwingPlayer: mStateTimer kept while the spin speed is nonzero */
#define SWING_FAST_SPIN_SPEED 0xf99             /* St_SwingPlayer: |mAngleYSpeed| from which the swing effects play */
#define SWING_SLOW_SPIN_SPEED 0x800             /* |mAngleYSpeed| below which the stick turns it faster */
#define BOWSER_TAIL_FAST_SPIN_SPEED 0xe00       /* St_GrabBowserTail: |mAngleYSpeed| above which the harder throw voice plays */
#define BOWSER_TAIL_IDLE_FRAMES 0x78            /* St_GrabBowserTail: idle frames (stick released) before the throw */
#define THROW_RELEASE_FRAME 5                   /* St_Throw: anim frame where the held object leaves the hands */
#define THROW_HEAVY_RELEASE_FRAME 7             /* the same for King Bob-omb and Holhei */
#define THROW_PUT_DOWN_FRAME 0xd                /* the same when the object is put down instead (not throwable) */
#define GRABBED_MASH_TIMER_FRAMES 6             /* St_Grabbed_Main: mStateTimer after a mash input */
#define THROWN_TIMER_FRAMES 4                   /* St_Thrown_Init: mStateTimer when the player was thrown */
#define SLIDE_PHASE_STOPPED 2                   /* St_ButtSlide and St_StomachSlide mStatePhase: the slide ended */
#define BUTT_SLIDE_WAIT_FRAMES 6                /* St_ButtSlide_Init: mStateWaitTimer */
#define SLIDE_BOUNCE_MIN_NORMAL_Y 0xfc1         /* St_ButtSlide: floor normal.y from which a landing bounces */
#define SLIDE_FALL_STEPS 0x1e                   /* mStateStep frames of a slide before a drop turns into St_Fall */
#define PLAYER_ANIM_CARRY_POSE_FILE (PLAYER_ANIM_CARRY_POSE * PLAYER_ANIM_FILES_PER_ANIM)    /* gPlayerAnimFiles base of the carry pose */
#define PLAYER_ANIM_N_CARRY_POSE_FILE (PLAYER_ANIM_N_CARRY_POSE * PLAYER_ANIM_FILES_PER_ANIM) /* gPlayerAnimFiles base of the high carry pose */
#define TONGUE_END_PLAIN 0                     /* EndTongue: index into sTongueEndAnims, the tongue returns empty */
#define TONGUE_END_CATCH 1                     /* EndTongue: the tongue returns with a catch */
#define TONGUE_END_REWIND 2                    /* EndTongue: no anim, the tongue rewinds */
#define FIND_EAT_TARGET_ANGLE DEG(50)           /* FindEatTarget: half-width of the cone in front of Yoshi */
#define YOSHI_TONGUE_REWIND_FRAMES 10           /* mStateTimer of the tongue rewind step */
#define YOSHI_SWALLOW_FRAMES 8                  /* mStateTimer of the swallow step */
#define YOSHI_SWALLOW_CAP_FRAMES 12             /* mStateTimer of the swallow step when the mouthful is a Mario cap */
#define FIRE_BREATH_FIRST_FRAME 4               /* the fire breath anim spawns the flame from this frame on */
#define YOSHI_FIRE_BREATHS 2                    /* mFireBreaths given while mFireTimer runs */
#define FIRE_BREATH_FRAMES 30                   /* mStateTimer of one fire breath */
#define PUNCH_KICK_ATTACK_FIRST_PUNCH 0         /* UpdatePunchKickAttack: which attack */
#define PUNCH_KICK_ATTACK_SECOND_PUNCH 1
#define PUNCH_KICK_ATTACK_KICK 2
#define PUNCH_KICK_ATTACK_SWEEP_KICK 3
#define PLAYER_ATTACK_HIT_MASK 0x27fe0          /* hitFlags bits another player can strike with: DCC_GROUND_POUND to DCC_YOSHI_TONGUE and bit 0x20000 */
#define BOUNCE_JUMP_COMBO_FRAMES 10             /* BounceOffPlayer: mJumpComboTimer when already jumping */
#define DROP_STAR_SOUND_OBJ_TYPE 3              /* SpawnSoundObj argument of DropStar */
#define STAR_DROP_SPAWN_PARAM 0x10              /* spawn parameter of the star (or silver star) DropStar throws out */
#define HURT_PHASE_LAND 0                       /* St_Hurt_Main mStatePhase: lands the hit */
#define HURT_PHASE_SLOW_DOWN 1                  /* waits for the horizontal speed to bleed off */
#define HURT_PHASE_TIMER 2                      /* runs out the dizzy timer, then hands back */
#define HURT_WORK_ANIM_MASK 0xf                 /* St_Hurt mStateWork low nibble: nonzero holds the animation */
#define HURT_WORK_VARIANT_MASK 0xf0             /* high nibble: the hurt variant (2: dizzy stars) */
#define HURT_DIZZY_FRAMES 90                    /* mStateTimer of the dizzy-stars variant */
#define SLEEP_BUBBLE_SHRINK_FIRST_FRAME 6      /* Yoshi sleep anim: frames in which the bubble scale shrinks */
#define SLEEP_BUBBLE_SHRINK_LAST_FRAME 0x1c
#define SLEEP_BUBBLE_GROW_FIRST_FRAME 0x24      /* Yoshi sleep anim: frames in which the bubble scale grows */
#define SLEEP_BUBBLE_GROW_LAST_FRAME 0x3a
#define SLEEP_BUBBLE_POP_FRAME 0x3b             /* Yoshi sleep anim: frame that nudges the scale up when mStateArg is set */
#define SLEEP_BUBBLE_STEP 0x180                 /* bubble scale change a frame while shrinking or growing slowly */
#define SLEEP_BUBBLE_FAST_STEP 0x300            /* growth a frame once the scale has reached SLEEP_BUBBLE_FAST_FROM */
#define SLEEP_BUBBLE_FAST_FROM 0x2800
#define SLEEP_BUBBLE_POP_STEP 0x10              /* growth at the pop frame */
#define LOW_HEALTH_TIRED_MAX 2                  /* health at or below which the idle player starts the tired anim */
#define TURN_RAMP_MAX 24                        /* St_Walk: mTurnRamp ceiling */
#define TURN_RAMP_DECAY 2                       /* St_Walk: mTurnRamp lost a frame when the turn is not sharp */
#define TURN_DIVISOR_MIN 4                      /* St_Walk: smallest turn divisor (fastest turn) */
#define TURN_DIVISOR_MAX 16                     /* St_Walk: largest turn divisor (slowest turn) */
#define WALK_TIMER_FRAMES 60                    /* St_Walk: mStateTimer set at rest and while slower than 10 units a frame */
#define WALK_START_TIMER_FRAMES 16              /* St_Walk_Init: mWalkTimer when coming from the wait state */
#define WALK_FAST_WAIT_FRAMES 16                /* St_Walk: mStateWaitTimer once faster than 38 units a frame */
#define NUM_DASH_VOICES 4                       /* sDashVoices entries */
#define WALK_SOFT_STEP_FRAMES 0x17              /* St_Walk: mStateStep counts frames; from here on the soft step anim plays */
#define WALK_SLOW_SOUND_FRAMES 0x1e             /* from here on the slow-walk step sound plays */
#define BONK_TIMER_FRAMES 16                    /* St_Bonk_Init: mStateTimer */
#define BURN_TIMER_FRAMES 81                    /* burning: mStateTimer */
#define BURN_WORK_STEP 2                        /* burning: mStateWork grows by this each frame */
#define BURN_WORK_END 0xa0                      /* burning ends once mStateWork reaches this */
#define ELECTROCUTE_WORK_UNDERWATER 2           /* St_Electrocute mStateWork bit: shocked while underwater */
#define ELECTROCUTE_FRAMES 30                   /* St_Electrocute_Init: mStateTimer */
#define ELECTROCUTE_INVINCIBLE_FRAMES 30        /* St_Electrocute_Init: mInvincibleTimer */
#define SPAT_OUT_FRAMES 4                       /* mStateTimer of a player spat out of Yoshi's mouth */
#define LEDGE_REACH 64                        /* FindLedge: units ahead of the player where the probe looks */
#define LEDGE_REACH_MEGA 208                    /* the same when Mega */
#define LEDGE_PROBE_HEIGHT 200                  /* FindLedge: units above the player the probe starts */
#define LEDGE_PROBE_HEIGHT_MEGA 500             /* the same when Mega */
#define LEDGE_TOP_MIN_HEIGHT 100                /* FindLedge: lowest ledge top accepted, units above the player */
#define LEDGE_TOP_MIN_HEIGHT_MEGA 400           /* the same when Mega */
#define LEDGE_TOP_WINDOW 100                    /* FindLedge: accepted ledge tops span this many units from the minimum */
#define LEDGE_HANG_WAIT_FRAMES 2                /* St_LedgeHang_Main: mStateWaitTimer once the hang starts */
#define WALL_SLIDE_TIMER_FRAMES 7               /* St_WallSlide init: mStateTimer */
#define CROUCH_ENTER_TIMER_FRAMES 30            /* St_Crouch_Main: mStateTimer */
#define WAIT_SLEEP_TIMER_FRAMES 1800            /* UpdateWaitAnim: mStateTimer of the sleeping idle */
#define SLEEP_VOICE_FRAME 0xd                   /* St_Wait_Main (Yoshi asleep): anim frame of the sleep voice */
#define HEAVY_CARRY_ANIM_WALK_OFFSET 4          /* sHoldHeavyAnims entry of the walk anim: mStateWork + 4 */
#define HEAVY_CARRY_ANIM_WAIT_OFFSET 2          /* sHoldHeavyAnims entry of the wait anim: mStateWork + 2 */
#define SWIM_TURN_ACCEL 0x40                  /* mAngleYSpeed change a frame while swimming turns */
#define DEBUG_SETTING_EGG_FLAG 0x238            /* gDebugSettings: nonzero makes every egg Yoshi lays carry flag 1, as a block egg does */
#define DEBUG_SETTING_SLOPE_PUSH 0x244          /* gDebugSettings: an int, in units; the swim slope push distance, and nonzero relaunches the stomach slide */
#define DEBUG_SETTING_NO_DAMAGE 0x248           /* gDebugSettings: nonzero keeps TakeDamage from removing health */
#define DEBUG_SETTING_RESET_STATE_WORK 0x24c    /* gDebugSettings: nonzero resets mStateWork each frame in the Bowser-throw wait */
#define SWIM_IDLE_GRACE_FRAMES 30               /* mStateTimer after the dive brake ends */
#define SWIM_CARRY_FRAMES 240                   /* mStateTimer of the swim-with-object step */
#define SWIM_ATTACK_CLSN_FIRST_FRAME 5          /* the swim attack collider is live from this anim frame */
#define SWIM_ATTACK_CLSN_LAST_FRAME 7           /* ... to this one */
#define SWIM_THROW_RELEASE_FRAME 13             /* anim frame where the swimming throw lets go */
#define BUBBLE_SOUND_COOLDOWN_FRAMES 10         /* mStateWaitTimer between big bubble sounds */
#define WATER_CAMERA_UNDERWATER 2               /* mStateWork bit: the camera is in its underwater state */
#define AIR_REFILL_TIMER_FRAMES 15              /* mWalkTimer between heals while the head is out of the water */
#define AIR_DRAIN_PERIOD_FRAMES 240             /* frames between air drains underwater */
#define AIR_DRAIN_PERIOD_SNOW_WATER_FRAMES 80   /* the same in snow water */
#define YOSHI_SLEEP_STAGE_BUBBLE 2              /* mSleepStage with the sleep bubble out */
#define CAMERA_VIEW_NEAR 0                      /* mUseFarCamera: the normal view */
#define CAMERA_VIEW_FAR 1                       /* mUseFarCamera: zoomed out */
#define CAMERA_VIEW_ZOOM 2                      /* mUseFarCamera: the first-person zoom (PLAYER_SF_CAMERA_ZOOM, St_CameraZoom) */
#define CAMERA_ZOOM_STATE_ZOOM 1                /* GetCameraZoomState: in St_CameraZoom */
#define CAMERA_ZOOM_STATE_NULL 2                /* GetCameraZoomState: in St_Null */
#define LIGHT_BEAM_MIN_STARS 14                 /* stars needed for the light beam to open SUBLEVEL_HABATAKE */
#define HABATAKE_RETURN_ENTRANCE 0xe            /* LoadLevel returnEntranceId of that trip */
#define CLIMB_COOLDOWN_FRAMES 8                 /* mClimbCooldown after leaving a climb */
#define CLIMB_TIMER_FRAMES 30                   /* St_Climb: mStateTimer reloaded while the player slides or rests on the pole */
#define SWIM_ATTACK_FRAMES 16                   /* mStateTimer of the swim attack step */
#define SWIM_ATTACK_START_FRAMES 2              /* mStateTimer of the step before the swim attack */
#define SWIM_STROKE2_FRAMES 7                   /* mStateTimer of the second paddle stroke */
#define SWIM_STROKE1_FRAMES 15                  /* mStateTimer of the first paddle stroke */
#define COLLECT_MESSAGE_DELAY_FRAMES 20       /* UpdateCollectEnd: mStateTimer before the collect message opens */
#define STAR_EXIT_DELAY_FRAMES 60               /* UpdateStarExit: frames after the dance before the level exits */
#define PREV_RETURN_EXIT 1                      /* gPrevReturnState: left the previous course alive (LEVEL_RETURN_EXIT, dScStage_c.h) */
#define PREV_RETURN_DEATH 2                     /* gPrevReturnState: the player died there (LEVEL_RETURN_DEATH) */
#define LEVEL_ENTER_BOUNCE_BACK_A 6             /* kind that lands bouncing back with the BKDWN anim; no entrance produces it */
#define LEVEL_ENTER_BOUNCE_BACK_B 7             /* the same landing as BOUNCE_BACK_A */
#define LEVEL_ENTER_UNUSED_E 0xe                /* listed in St_LevelEnter_Main but no entrance produces it */
#define LEVEL_ENTER_PAINTING_WAIT_FRAMES 6      /* mStateWaitTimer of the painting exits */
#define LEVEL_ENTER_STAND_WAIT_FRAMES 30        /* mStateWaitTimer of the standing entry (0 during the castle fall cutscene) */
#define LEVEL_ENTER_LAUNCH_WAIT_FRAMES 32       /* mStateTimer before the launch out of a pipe or painting */
#define LEVEL_ENTER_SHORT_LAUNCH_WAIT_FRAMES 2  /* the same wait for RETURN_LOST_LIFE and JUMP_OUT_SHORT */
#define KEY_MODEL_KOOPA1 0                      /* mKeyModelId after SUBLEVEL_KOOPA1_BOSS */
#define KEY_MODEL_KOOPA2 1                      /* mKeyModelId after SUBLEVEL_KOOPA2_BOSS */
#define KEY_MODEL_EX_MARIO 2                    /* mKeyModelId after SUBLEVEL_EX_MARIO */
#define KEY_MODEL_EX_LUIGI 3                    /* mKeyModelId after SUBLEVEL_EX_LUIGI */
#define KEY_MODEL_EX_WARIO 4                    /* mKeyModelId after SUBLEVEL_EX_WARIO */
#define RETURN_ENTRANCE_METAL_SWITCH_B1 7       /* gReturnEntranceId in SUBLEVEL_CASTLE_B1 after the metal switch course */
#define RETURN_ENTRANCE_KOOPA1_1F 0xa           /* gReturnEntranceId in SUBLEVEL_CASTLE_1F after the first Bowser fight */
#define RETURN_ENTRANCE_KOOPA2_B1 9             /* gReturnEntranceId in SUBLEVEL_CASTLE_B1 after the second Bowser fight */
#define RETURN_ENTRANCE_EX_MARIO_PLAYROOM 3     /* gReturnEntranceId in SUBLEVEL_PLAYROOM after the Mario extra course */
#define RETURN_ENTRANCE_EX_WARIO_2F 0xb         /* gReturnEntranceId in SUBLEVEL_CASTLE_2F after the Wario extra course */
#define DOOR_REWARD_DELAY_FRAMES 2              /* mStateTimer when the door reward step starts */
#define WAIT_BEFORE_WALK_FRAMES 20              /* StartWaitBeforeWalk: mStateTimer */
#define WARP_WAIT_FRAMES 3                      /* StartWarp: mStateWaitTimer */
#define DOOR_REWARD_STAR_MESSAGE 0x187          /* mAttachOffsetY: message the door-reward star shows */
#define DOOR_REWARD_STAR_SPAWN_PARAM 0x6f       /* spawn parameter of the star given by the white door */
#define STAR_DOOR_UNLOCK_MESSAGE 0x188          /* message shown once the star door is unlocked */
#define STAR_DOOR_UNLOCK_MESSAGE_ALT 0x29       /* shown instead when mStateArg is set */
#define JUMBO_STAR_FLY_WORK_START 0              /* JumboStarCutsceneFlying mStateWork: set the fly anim, init the spline */
#define JUMBO_STAR_FLY_WORK_FOLLOW 1             /* mStateWork: follow the spline */
#define JUMBO_STAR_FLY_WORK_DONE 2               /* mStateWork: spline finished, nothing left to do */
#define STUCK_WORK_STRUGGLE 0                    /* St_StuckInGround mStateWork: start anim running */
#define STUCK_WORK_WAIT 1                        /* waiting for the wait anim to end or a jump press */
#define STUCK_WORK_POP_OUT 2                     /* exit anim: dust and sound at the pop-out frame, then St_Walk */
#define PLAYER_TALK_STATE_TURNING 0              /* GetTalkState: still turning toward the target */
#define PLAYER_TALK_STATE_READING 1              /* GetTalkState: the message is open (any other step) */
#define PLAYER_TALK_STATE_HELD_BY_ACTOR 2        /* GetTalkState: the actor keeps the player held after the message */
#define PLAYER_TALK_STATE_ENDING 3               /* GetTalkState: the delayed end or release step */
#define BOWSER_QUAKE_WAIT_FRAMES 48              /* St_BowserEarthquake_Init: mStateTimer of the standing wait */
#define HIT_DEATH_PLANE_NONE 0                   /* HitDeathPlane returnState (LEVEL_RETURN_NONE, dScStage_c.h): a safe pit, no life lost */
#define HIT_DEATH_PLANE_DEATH 2                  /* HitDeathPlane returnState (LEVEL_RETURN_DEATH): the player died */
/* The ROM tests "x is first or first + 1" as (u8)(x + 0x100 - first) <= 1; the add is kept (a subtract compiles differently). */
#define U8_BIAS(first) (0x100 - (first))
#define DEATH_SHOCK_FRAMES 100                   /* PLAYER_DEATH_ELECTROCUTED: mStateTimer */
#define DEATH_EATEN_FRAMES 60                    /* PLAYER_DEATH_EATEN: mStateTimer */
#define DEATH_EATEN_INVISIBLE_FRAMES 30          /* PLAYER_DEATH_EATEN: invisible once the timer is below this */
#define DEATH_VS_RESPAWN_WAIT_FRAMES 30          /* PLAYER_DEATH_FELL_OUT in VS: mStateWaitTimer before the respawn */
#define LINE_CLSN_ACTOR_FLAG_KIND_1 0x1000000    /* an actor with this mFlags bit makes CastVerticalLine return 1 */
#define LINE_CLSN_ACTOR_FLAG_KIND_2 0x2000000    /* an actor with this mFlags bit makes CastVerticalLine return 2 */
#define SQUISH_WORK_ABOVE 1                      /* St_Squish mStateWork: squished by the actor found above (the first line cast) */
#define SQUISH_WORK_BELOW 2                      /* St_Squish mStateWork: squished against the actor found below (the second line cast) */
#define SQUISH_RELEASE_WAIT_FRAMES 10            /* St_Squish: mStateTimer once nothing presses from above any more */
#define SQUISH_CRUSHED_FRAMES 30                 /* St_Squish: mStateTimer of the crushed step */
#define PLY_BLEND_ALL_PLANES (GX_WND_PLANEMASK_BG0 | GX_WND_PLANEMASK_BG1 | GX_WND_PLANEMASK_BG2 | GX_WND_PLANEMASK_BG3 | GX_WND_PLANEMASK_OBJ | GX_BLEND_PLANEMASK_BD)
#define LEVEL_ENTRY_EVENT_MESSAGE 0x177          /* the one-time message of TryStartLevelEntryEvent (Kuppa message music follows) */
#define SLIDE_BUTT 1                        /* BeginSliding argument: bit 0 set starts the butt slide, clear the stomach slide */
#define SLIDE_STOMACH 2                     /* BeginSliding argument: the stomach slide */
#define SLIDE_BY_FACING 3                   /* BeginSliding argument: butt slide when facing within 90 degrees of the floor angle, stomach slide otherwise */
#define YOSHI_TRAIL_FLAG_AIRBORNE 0x80      /* mTrailFlags byte: Yoshi is airborne */
#define YOSHI_TRAIL_FLAG_MOVING 0x40        /* mTrailFlags byte: horizontal speed is not zero */
#define SUBMUSIC_A_MUSIC_VOLUME 0x2d        /* UpdateGroundSubSound: music volume on ground type A */
#define SUBMUSIC_A_SUB_VOLUME 0x28          /* UpdateGroundSubSound: sub channel volume on ground type A */


extern "C" int GiveHealth(int, int);
extern "C" void GiveLives(int);
extern "C" {
extern u16 gKuppaScriptFrame;
extern s32 gRunningKuppaScript;
}

static inline int IsKuppaScriptRunning() {
    return gRunningKuppaScript != 0;
}

extern void HitDeathPlane(int arg);
extern "C" void KillPlayer(void);
extern void LoadKeyModels(int idx);
extern void LoadSilverStarAndNumber(void);
extern "C" {
extern int ApproachAsymptoticMinStep(void *, int a, int b, int c, int d);
}

extern "C" int SublevelToLevel(int);
extern int SurfaceInfo_TestFlag0x20(int *);
extern "C" {
extern signed char gCurrentSublevel;
extern const unsigned int sSignAnims[4] = {
    PLAYER_ANIM_WAIT,
    PLAYER_ANIM_WALK,
    PLAYER_ANIM_SQUAT_START,
    PLAYER_ANIM_CRAWL_START,
};
extern SharedFilePtr *const gPlayerAnimFiles[196] = {
    &gEdKissWaitAnimationFile,    &gEdKissWaitAnimationFile,   &gEdKissWaitAnimationFile,
    &gEdKissWaitAnimationFile,    &gEdKissToPoseAnimationFile, &gLEdAmazedAnimationFile,
    &gWEdAmazedWairAnimationFile, &gYEdShyWaitAnimationFile,   &gEDownAnimationFile,
    &gEDownAnimationFile,         &gEDownAnimationFile,        &gEDownAnimationFile,
    &gShfDieAnimationFile,        &gShfDieAnimationFile,       &gShfDieAnimationFile,
    &gShfDieAnimationFile,        &gSDieAnimationFile,         &gSDieAnimationFile,
    &gSDieAnimationFile,          &gSDieAnimationFile,         &gGasWaitAnimationFile,
    &gGasWaitAnimationFile,       &gGasWaitAnimationFile,      &gGasWaitAnimationFile,
    &gGasDieAnimationFile,        &gGasDieAnimationFile,       &gGasDieAnimationFile,
    &gGasDieAnimationFile,        &gFallDieAnimationFile,      &gFallDieAnimationFile,
    &gFallDieAnimationFile,       &gFallDieAnimationFile,      &gLieEndAnimationFile,
    &gLLieEndAnimationFile,       &gWLieEndAnimationFile,      &gYLieEndAnimationFile,
    &gLieWaitAnimationFile,       &gLLieWaitAnimationFile,     &gWLieWaitAnimationFile,
    &gYLieWaitAnimationFile,      &gSleepToLieAnimationFile,   &gLSleepToLieAnimationFile,
    &gWSleepToLieAnimationFile,   &gYSleepToLieAnimationFile,  &gSleepEndAnimationFile,
    &gLSleepEndAnimationFile,     &gWSleepEndAnimationFile,    &gYSleepEndAnimationFile,
    &gSleepWaitAnimationFile,     &gLSleepWaitAnimationFile,   &gWSleepWaitAnimationFile,
    &gYSleepWaitAnimationFile,    &gSleepStartAnimationFile,   &gLSleepStartAnimationFile,
    &gWSleepStartAnimationFile,   &gYSleepStartAnimationFile,  &gDamageStartAnimationFile,
    &gDamageStartAnimationFile,   &gDamageStartAnimationFile,  &gDamageStartAnimationFile,
    &gDamageWaitAnimationFile,    &gDamageWaitAnimationFile,   &gDamageWaitAnimationFile,
    &gDamageWaitAnimationFile,    &gReturnDownAnimationFile,   &gReturnDownAnimationFile,
    &gReturnDownAnimationFile,    &gReturnDownAnimationFile,   &gEShockAnimationFile,
    &gEShockAnimationFile,         &gEShockAnimationFile,        &gEShockAnimationFile,
    &gSdownAnimationFile,         &gSdownAnimationFile,        &gSdownAnimationFile,
    &gSdownAnimationFile,         &gBkdwnAnimationFile,        &gBkdwnAnimationFile,
    &gBkdwnAnimationFile,         &gBkdwnAnimationFile,        &gShfdnAnimationFile,
    &gShfdnAnimationFile,         &gShfdnAnimationFile,        &gShfdnAnimationFile,
    &gJfdwnAnimationFile,         &gJfdwnAnimationFile,        &gJfdwnAnimationFile,
    &gJfdwnAnimationFile,         &gFirejmpAnimationFile,        &gFirejmpAnimationFile,
    &gFirejmpAnimationFile,         &gFirejmpAnimationFile,        &gFjpendAnimationFile,
    &gFjpendAnimationFile,         &gFjpendAnimationFile,        &gFjpendAnimationFile,
    &gCarryLostAnimationFile,         &gCarryLostAnimationFile,        &gWCarryLostAnimationFile,
    &gCarryLostAnimationFile,         &gStarGetAnimationFile,        &gStarGetAnimationFile,
    &gStarGetAnimationFile,         &gStarGetAnimationFile,        &gBroadJumpAnimationFile,
    &gBroadJumpAnimationFile,         &gBroadJumpAnimationFile,        &gBroadJumpAnimationFile,
    &gBroadJumpEndAnimationFile,         &gBroadJumpEndAnimationFile,        &gBroadJumpEndAnimationFile,
    &gBroadJumpEndAnimationFile,         &gHandstandJumpAnimationFile,        &gHandstandJumpAnimationFile,
    &gHandstandJumpAnimationFile,         &gHandstandJumpAnimationFile,        &gHandstandWaitAnimationFile,
    &gHandstandWaitAnimationFile,         &gHandstandWaitAnimationFile,        &gHandstandWaitAnimationFile,
    &gHandstandStartAnimationFile,         &gHandstandStartAnimationFile,        &gHandstandStartAnimationFile,
    &gHandstandStartAnimationFile,         &gHandstandEndAnimationFile,        &gHandstandEndAnimationFile,
    &gHandstandEndAnimationFile,         &gHandstandEndAnimationFile,        &gHangJumpUpAnimationFile,
    &gHangJumpUpAnimationFile,         &gHangJumpUpAnimationFile,        &gHangJumpUpAnimationFile,
    &gHangWaitAnimationFile,         &gHangWaitAnimationFile,        &gHangWaitAnimationFile,
    &gHangWaitAnimationFile,         &gHangStartAnimationFile,        &gHangStartAnimationFile,
    &gHangStartAnimationFile,         &gHangStartAnimationFile,        &gHangUpAnimationFile,
    &gHangUpAnimationFile,         &gHangUpAnimationFile,        &gHangUpAnimationFile,
    &gTreeClimbAnimationFile,         &gTreeClimbAnimationFile,        &gTreeClimbAnimationFile,
    &gTreeClimbAnimationFile,         &gTreePoseAnimationFile,        &gTreePoseAnimationFile,
    &gTreePoseAnimationFile,         &gTreePoseAnimationFile,        &gTreeWaitAnimationFile,
    &gTreeWaitAnimationFile,         &gTreeWaitAnimationFile,        &gTreeWaitAnimationFile,
    &gTreeStartAnimationFile,         &gTreeStartAnimationFile,        &gTreeStartAnimationFile,
    &gTreeStartAnimationFile,         &gWjmpAnimationFile,        &gWjmpAnimationFile,
    &gWjmpAnimationFile,         &gWjmpAnimationFile,        &gWsldAnimationFile,
    &gWsldAnimationFile,         &gWsldAnimationFile,        &gWsldAnimationFile,
    &gBackJumpAnimationFile,         &gBackJumpAnimationFile,        &gBackJumpAnimationFile,
    &gBackJumpAnimationFile,         &gBackJumpEndAnimationFile,        &gBackJumpEndAnimationFile,
    &gBackJumpEndAnimationFile,         &gBackJumpEndAnimationFile,        &gSquatWaitAnimationFile,
    &gSquatWaitAnimationFile,         &gSquatWaitAnimationFile,        &gSquatWaitAnimationFile,
    &gSquatStartAnimationFile,         &gSquatStartAnimationFile,        &gSquatStartAnimationFile,
    &gSquatStartAnimationFile,         &gSquatEndAnimationFile,        &gSquatEndAnimationFile,
    &gSquatEndAnimationFile,         &gSquatEndAnimationFile,        &gCarryStartAnimationFile,
    &gCarryStartAnimationFile,         &gWCarryStartAnimationFile,        &gCarryStartAnimationFile,
    &gCarryThrowAnimationFile,         &gCarryThrowAnimationFile,        &gWCarryThrowAnimationFile,
    &gCarryThrowAnimationFile};
extern unsigned int sScriptCommandsReady;
extern TexSeqFile gTxSdownTexSeqFile;
extern TexSeqFile gTxLieWaitTexSeqFile;
extern TexSeqFile gTxSleepStartTexSeqFile;
extern TexSeqFile gTxSleepWaitTexSeqFile;
extern TexSeqFile gTxJfdwnTexSeqFile;
extern TexSeqFile gYTxSleepToLieTexSeqFile;
extern TexSeqFile gTxEdKissToPoseTexSeqFile;
extern TexSeqFile gTxFirejmpTexSeqFile;
extern TexSeqFile gLTxReturnDownTexSeqFile;
extern TexSeqFile gYTxSdownTexSeqFile;
extern TexSeqFile gYTxBkdwnTexSeqFile;
extern TexSeqFile gWTxReturnDownTexSeqFile;
extern TexSeqFile gWTxSleepWaitTexSeqFile;
extern TexSeqFile gYTxFirejmpTexSeqFile;
extern TexSeqFile gYTxJfdwnTexSeqFile;
extern TexSeqFile gYTxSleepWaitTexSeqFile;
extern TexSeqFile gYTxWaitTexSeqFile;
extern TexSeqFile gTxDamageWaitTexSeqFile;
extern TexSeqFile gTxEdKissWaitTexSeqFile;
extern TexSeqFile gLTxLieEndTexSeqFile;
extern TexSeqFile gTxFjpendTexSeqFile;
extern TexSeqFile gTxReturnDownTexSeqFile;
extern AnimFile gWingFlutterAnimationFile;
extern TexSeqFile gTxSleepEndTexSeqFile;
extern TexSeqFile gTxSleepToLieTexSeqFile;
extern AnimFile gWCarryPoseAnimationFile;
extern TexSeqFile gTxWaitTexSeqFile;
extern TexSeqFile gLTxBkdwnTexSeqFile;
extern TexSeqFile gLTxDamageWaitTexSeqFile;
extern AnimFile gNCarryPoseAnimationFile;
extern TexSeqFile gLTxSleepEndTexSeqFile;
extern TexSeqFile gWTxSleepToLieTexSeqFile;
extern TexSeqFile gWTxJfdwnTexSeqFile;
extern TexSeqFile gWTxDamageWaitTexSeqFile;
extern TexSeqFile gWTxFirejmpTexSeqFile;
extern TexSeqFile gWTxFjpendTexSeqFile;
extern TexSeqFile gWTxLieWaitTexSeqFile;
extern TexSeqFile gWTxSleepEndTexSeqFile;
extern AnimFile gYHeadEatFailAnimationFile;
extern TexSeqFile gYTxDamageStartTexSeqFile;
extern ModelFile gBMarioAllModelFile;
extern TexSeqFile gYTxGasWaitTexSeqFile;
extern TexSeqFile gYTxReturnDownTexSeqFile;
extern TexSeqFile gYTxSleepEndTexSeqFile;
extern TexSeqFile gTxBkdwnTexSeqFile;
extern ModelFile gWarioMetalModelFile;
extern TexSeqFile gTxDamageStartTexSeqFile;
extern AnimFile gCarryPoseAnimationFile;
extern ModelFile gWingModelFile;
extern TexSeqFile gTxGasWaitTexSeqFile;
extern TexSeqFile gTxLieEndTexSeqFile;
extern TexSeqFile gLTxFirejmpTexSeqFile;
extern TexSeqFile gLTxBodytransTexSeqFile;
extern TexSeqFile gLTxDamageStartTexSeqFile;
extern TexSeqFile gLTxLieWaitTexSeqFile;
extern TexSeqFile gLTxEdAmazedTexSeqFile;
extern TexSeqFile gLTxWaitTexSeqFile;
extern TexSeqFile gLTxFjpendTexSeqFile;
extern TexSeqFile gLTxSdownTexSeqFile;
extern TexSeqFile gWTxDamageStartTexSeqFile;
extern TexSeqFile gLTxGasWaitTexSeqFile;
extern TexSeqFile gLTxSleepToLieTexSeqFile;
extern TexSeqFile gLTxJfdwnTexSeqFile;
extern TexSeqFile gWTxBkdwnTexSeqFile;
extern TexSeqFile gWTxEdAmazedTexSeqFile;
extern TexSeqFile gWTxGasWaitTexSeqFile;
extern TexSeqFile gWTxLieEndTexSeqFile;
extern TexSeqFile gWTxSdownTexSeqFile;
extern TexSeqFile gWTxSleepStartTexSeqFile;
extern AnimFile gYHeadEatSuccessAnimationFile;
extern TexSeqFile gWTxWaitTexSeqFile;
extern TexSeqFile gYTxDamageWaitTexSeqFile;
extern TexSeqFile gLTxHeadtransTexSeqFile;
extern TexSeqFile gYTxLieEndTexSeqFile;
extern TexSeqFile gYTxLieWaitTexSeqFile;
extern TexSeqFile gYTxSleepStartTexSeqFile;
extern TexSeqFile gLTxSleepStartTexSeqFile;
extern TexSeqFile gLTxSleepWaitTexSeqFile;
extern TexSeqFile gYTxFjpendTexSeqFile;
}

extern int Slope_GetSlideLossFactor(int sel);
extern "C" {
extern void Player_TurnMouthfulIntoEgg(daPly_c &player);
extern void Player_RestoreTexImageParams(void *model, int *saved);
extern int *Player_SaveTexImageParams(void *model);
}

extern "C" short GetAngleToCamera(int i);
extern struct ObjTeleport *GetTeleportDestObj(int i);
extern "C" {
extern u8 gShowTouchScreenArrows;
}

extern void LoadLevel(int levelID, u32 entranceID, int starID, u32 arg3, s8 returnState);
extern u8 NumStars(void);

extern int Slope_GetSlideAccel(int sel);
extern "C" {
extern int AngleDiff(int a, int b);
extern struct S18a gControllerInputsNy[];
extern void SetFireBreathAttackClsn(daPly_c *player);
extern void Player_RotateToonTable(void *unused);
extern void Player_BlendToonTable(void *ramp, int blend);
extern void Player_ClearTexImageParams(void *model);
extern signed char gStarSelectPickedCharacter;
extern unsigned char gVsCountdownNumber;
extern int gWaterHeight;
}

extern void dBgCh_Actr_SetActorPos(dBgCh_Actr *, const Vector3 *);
extern "C" {
extern u8 gMeterShownHealth;
extern unsigned char gShowRaceTimer;
extern struct P2 sTongueEndHeadAnims;
extern struct P2 sTongueEndAnims;
extern daPly_c *gPlayers[];
}

extern int PlayCharVoiceLong(unsigned int p0, unsigned int p1, unsigned int p2, const Vector3 *p3,
                         short p4);
extern "C" {
extern ModelFile gBig1upNumberModelFile;
/* local extern: MtxStack's named parameters take an @NNN in every includer. */
extern void Matrix4x3_ApplyInPlaceToTranslation(union Matrix4x3 *mF, fx32 x, fx32 y, fx32 z);
/* local extern: MtxStack's named parameters take an @NNN in every includer. */
extern void Matrix4x3_ApplyInPlaceToRotationXYZExt(Matrix4x3 *m, int x, int y, int z);
extern s8 gReturnSublevel;
}

extern void Sound_LoadVoiceGroup(void *a);
extern int Sound_LoadGroupAboveVoices(void *x);


class dFdColor_c;
extern dFdColor_c gSceneColorFader;

/* ---------------------------------------------------------------------------
 * Shadow types and ABI stand-ins that cannot live inside a function body.
 *
 * Everything here is either hoisted for the C++ rule spelled out further down
 * or load-bearing for codegen.  It is NOT a parking lot for POD twins of real
 * types: Vector3 is usable directly, including its (x, y, z) constructor, as
 * long as the locals keep the ROM's declaration order.  The exception is the
 * one include/types.h records at Vector3's constructors: a whole-struct copy
 * can lower memberwise instead of as a block move, and there a twin can still
 * be load-bearing.
 * ------------------------------------------------------------------------- */
namespace Sound { void PlayBank0(unsigned int, const Vector3 &); }
/* Only ever an opaque pointer: the camera's extern, and UpdateWaterCamera's
 * parameter, which is a daPly_c (it reads mPos.y, mPlayerNo and mStateWork). */
struct CameraRaw;
/* The rest of this block is a hoist, and the tags are unique.  A body may not declare `extern` with a
 * function-local class type: a local class has no linkage, so the declaration
 * names an entity the type cannot describe.  mwccarm accepts it; the C++ rule
 * ([basic.link]) does not, and neither does the host front end.  Each shape
 * below is the body's own, moved out unchanged, and the body keeps its own
 * declaration of the object. */
struct Entry18 { s16 val; /* 0x0 */ char _pad[0x16]; };
extern EndingFlyPoint gJumboStarKeyframes[];
struct ObjTeleport { s16 x, y, z; u16 param; };
struct State2i { int a; int b; };
struct S18a { short f0; char pad[0x16]; };
struct S18b { u16 f0; char pad[0x16]; };
struct S18b2 { short a; short b; int c[5]; };
/* The Kuppa-script command table at the head of the file holds pointers to
 * members of one signature. */
typedef int (daPly_c::*ScriptCommand)(unsigned char *, int, int);

/* The player states: init, main and cleanup handlers, declared once. */
extern "C" {
extern daPly_c::State St_LedgeHang;
extern daPly_c::State St_LedgeGrab;
extern daPly_c::State St_CeilingGrate;
extern daPly_c::State St_YoshiPower;
extern daPly_c::State St_Swallow;
extern daPly_c::State St_InYoshiMouth;
extern daPly_c::State St_SmallLaunchUp;
extern daPly_c::State St_Hurt;
extern daPly_c::State St_HurtWater;
extern daPly_c::State St_Electrocute;
extern daPly_c::State St_BurnFire;
extern daPly_c::State St_BurnLava;
extern daPly_c::State St_DeadHit;
extern daPly_c::State St_DeadPit;
extern daPly_c::State St_Walk;
extern daPly_c::State St_Grabbed;
extern daPly_c::State St_TurnAround;
extern daPly_c::State St_Jump;
extern daPly_c::State St_Fall;
extern daPly_c::State St_Thrown;
extern daPly_c::State St_SideFlip;
extern daPly_c::State St_SlideKickRecover;
extern daPly_c::State St_Fly;
extern daPly_c::State St_NoControl;
extern daPly_c::State St_DebugFly;
extern daPly_c::State St_WindCarry;
extern daPly_c::State St_Balloon;
extern daPly_c::State St_Teleport;
extern daPly_c::State St_TornadoSpin;
extern daPly_c::State St_Cannon;
extern daPly_c::State St_Squish;
extern daPly_c::State St_Shell;
extern daPly_c::State St_StomachSlide;
extern daPly_c::State St_ButtSlide;
extern daPly_c::State St_DizzyStars;
extern daPly_c::State St_HoldLight;
extern daPly_c::State St_Bonk;
extern daPly_c::State St_HoldHeavy;
extern daPly_c::State St_WallSlide;
extern daPly_c::State St_BowserEarthquake;
extern daPly_c::State St_WallJump;
extern daPly_c::State St_SlopeJump;
extern daPly_c::State St_StuckInGround;
extern daPly_c::State St_Land;
extern daPly_c::State St_OnWall;
extern daPly_c::State St_Spin;
extern daPly_c::State St_Talk;
extern daPly_c::State St_CrazedCrate;
extern daPly_c::State St_WaitQuicksand;
extern daPly_c::State St_LevelEnter;
extern daPly_c::State St_JumpQuicksand;
extern daPly_c::State St_Crouch;
extern daPly_c::State St_Respawn;
extern daPly_c::State St_Crawl;
extern daPly_c::State St_BackFlip;
extern daPly_c::State St_OpeningWakeUp;
extern daPly_c::State St_LongJump;
extern daPly_c::State St_PunchKick;
extern daPly_c::State St_EndingFly;
extern daPly_c::State St_GroundPound;
extern daPly_c::State St_Dive;
extern daPly_c::State St_Throw;
extern daPly_c::State St_GrabBowserTail;
extern daPly_c::State St_SwingPlayer;
extern daPly_c::State St_SweepKick;
extern daPly_c::State St_SlideKick;
extern daPly_c::State St_CameraZoom;
extern daPly_c::State St_Null;
extern daPly_c::State St_Swim;
extern daPly_c::State St_WaterJump;
extern daPly_c::State St_MetalWaterGround;
extern daPly_c::State St_MetalWaterWater;
extern daPly_c::State St_Climb;
extern daPly_c::State St_Headstand;
extern daPly_c::State St_ClimbJump;
extern daPly_c::State St_HeadstandJump;
extern ScriptCommand pmf_Player_SetActorFlagsCommand;
extern ScriptCommand pmf_Player_SetWalkSpeed;
extern ScriptCommand pmf_Player_PlayBank3Sound;
extern ScriptCommand pmf_Player_PlayBank0Sound;
extern ScriptCommand pmf_Player_FallAsleepCommand;
extern ScriptCommand pmf_Player_WalkToPos;
extern ScriptCommand pmf_Player_SetPoseFromRecord;
extern ScriptCommand pmf_Player_Despawn;
extern ScriptCommand pmf_Player_TurnToAngle;
extern ScriptCommand pmf_Player_SetAnimScript;
extern ScriptCommand pmf_Player_PressButtons;
extern ScriptCommand pmf_Player_KnockAway;
extern ScriptCommand pmf_Player_GiveWingsCommand;
extern ScriptCommand pmf_Player_PlayVoice;
extern ScriptCommand sScriptCommands[14];
}

int daPly_c::Despawn(unsigned char *params, int beginFrame, int endFrame) {
    this->MarkForDestruction();
    return 1;
}

/* Kuppa-script command 12 (RunCommand table): sets mHorzSpeed to
 * ScaleByCharFactor(0xa000), the per-frame step WalkToPos (command 1) advances by. */
int daPly_c::SetWalkSpeed(unsigned char *params, int beginFrame, int endFrame) {
    mHorzSpeed = ScaleByCharFactor(FX32_CONST(10));
    return 1;
}

int daPly_c::TurnToAngle(unsigned char *params, int beginFrame, int endFrame) {
    s16 cur;

    if (beginFrame == gKuppaScriptFrame) {
        int dt = endFrame - beginFrame;
        this->mAngleYSpeed = (short)AngleDiff(this->mAngle.y, ReadUnalignedShort(params)) / dt;
        this->mStateWork = (u8)dt;
        this->mAnimScriptId = ANIM_SCRIPT_NONE;
        this->mAnimScriptStep = 0;
        this->SetAnim(PLAYER_ANIM_WALK, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
    }

    cur = this->mAngleYSpeed;
    ApproachAngle(&this->mAngle.y, ReadUnalignedShort(params), this->mStateWork, cur, cur);
    this->mPrevAngle.y = this->mAngle.y;
    return 1;
}

/* Free C-linkage script-animation update on a daPly_c. The array-backed
 * AnimScriptStep retains the retail two-word stack snapshot under 2004/b56 C++.
 * Scalar SetAnim/particle ABI calls and the raw spawned-prop view remain. */

/* One step of a Player animation script: w[0] is the SetAnim id (0 ends the
 * script), w[1] its PlayerAnimFlags. An array, not two named
 * fields: named fields move UpdateAnimScript's stack copy of the step. */
extern "C" {
typedef struct {
    int w[2];
} AnimScriptStep;

/* The data records between the state-handler literals: animation steps,
 * two-id tables and the two-word P2 records. */
int sHurtWaterAnims[2] = {PLAYER_ANIM_SWIM_DAMAGE, PLAYER_ANIM_SWIM_DAMAGE};
AnimScriptStep sAnimScriptOpWait[1] = {{PLAYER_ANIM_OP_WAIT, PLAYER_ANIM_FLAG_LOOP}};
u32 sDeadHitDieAnims[2] = {PLAYER_ANIM_S_DIE, PLAYER_ANIM_SHF_DIE};
}

struct P2 {
    void *w[2];
};
extern "C" {
extern AnimFile gYHeadEatFailAnimationFile;
extern AnimFile gYHeadEatSuccessAnimationFile;
}

struct P2 sTongueEndHeadAnims = {{&gYHeadEatFailAnimationFile, &gYHeadEatSuccessAnimationFile}};
extern "C" {
AnimScriptStep sAnimScriptEdWait[1] = {{PLAYER_ANIM_ED_WAIT, PLAYER_ANIM_FLAG_LOOP}};
}

struct P2 sTongueEndAnims = {{(void *)PLAYER_ANIM_Y_EAT_FAIL, (void *)PLAYER_ANIM_Y_EAT_SUCCESS}};

/* A 32-entry RGB555 ramp and the blended copy Player_BlendToonTable builds
 * behind it. */
struct ColorRamp {
    unsigned short base[32];
    unsigned short blended[32]; /* 0x40 */

    ColorRamp();
};

/* Free handlers are stored as their actual function pointers; the union gives
 * them the PMF spelling the descriptor tables use. */
extern "C" void Player_StartCollect(daPly_c *);
extern "C" void Player_UpdateJumpGravity(daPly_c *);
extern "C" void Player_LevelEnterFindWater(daPly_c *);
union PlayerFreePmf {
    void (*free)(daPly_c *);
    void (daPly_c::*pmf)();
};
extern "C" {
PlayerFreePmf pmf_Player_StartCollect = {Player_StartCollect};
PlayerFreePmf pmf_Player_UpdateJumpGravity = {Player_UpdateJumpGravity};
PlayerFreePmf pmf_Player_UpdateJumpGravity_2 = {Player_UpdateJumpGravity};
PlayerFreePmf pmf_Player_StartCollect_4 = {Player_StartCollect};
PlayerFreePmf pmf_Player_StartCollect_3 = {Player_StartCollect};
PlayerFreePmf pmf_Player_StartCollect_2 = {Player_StartCollect};
PlayerFreePmf pmf_Player_LevelEnterFindWater = {Player_LevelEnterFindWater};
}

/* Player_UpdateLuigiScuttle stays a free C-linkage body; the table slot is a PMF. */
extern "C" {
/* Non-PMF records in the descriptor band and the free cleanup handler's PMF
 * record. */
AnimScriptStep sAnimScriptEdKissPose[] = {{PLAYER_ANIM_ED_KISS_TO_POSE, PLAYER_ANIM_FLAG_LOOP}};
int sDeadHitFallAnims[] = {PLAYER_ANIM_BKDWN, PLAYER_ANIM_JFDWN};
AnimScriptStep sAnimScriptEdPutUpWait[] = {{PLAYER_ANIM_ED_PUTUP_WAIT, PLAYER_ANIM_FLAG_LOOP}};
void Player_UpdateLuigiScuttle(daPly_c *);
PlayerFreePmf pmf_Player_UpdateLuigiScuttle = {Player_UpdateLuigiScuttle};
AnimScriptStep sAnimScriptEdWave[] = {{PLAYER_ANIM_ED_WAVE, PLAYER_ANIM_FLAG_LOOP}};

/* Player animation scripts, frame windows, hurt tables, and body-model
 * pointer tables. All values and pointer targets are read by the state
 * handlers below; the three SharedFilePtr* arrays feed LoadModelsAndAnims. */
extern ModelFile gMarioModelFile;
extern ModelFile gLuigiModelFile;
extern ModelFile gWarioModelFile;
extern ModelFile gYoshiModelFile;
extern ModelFile gMarioHeadCapModelFile;
extern ModelFile gLuigiHeadCapModelFile;
extern ModelFile gWarioHeadCapModelFile;
extern ModelFile gYoshiHeadModelFile;
extern ModelFile gMarioHeadNocapModelFile;
extern ModelFile gLuigiHeadNocapModelFile;
extern ModelFile gWarioHeadNocapModelFile;
extern ModelFile gYoshiHeadFillModelFile;

int sJumpComboSpeeds[3] = {0x2a000, 0x34000, 0x45000};
int sJumpComboAnims[3] = {PLAYER_ANIM_JUMP, PLAYER_ANIM_2JMP1, PLAYER_ANIM_ROLL_JUMP};
int sJumpComboLandAnims[3] = {PLAYER_ANIM_JMPED, PLAYER_ANIM_2JMPED, PLAYER_ANIM_ROLL_JUMP_END};
int sPunchKickAnims[3] = {PLAYER_ANIM_ATTACK1, PLAYER_ANIM_ATTACK2, PLAYER_ANIM_ATTACK3};
u16 sPunchKickHitFrames[8] = {5, 7, 6, 8, 2, 6, 3, 13};
u16 sPunchKickGuardFrames[8] = {5, 9, 6, 10, 2, 8, 0, 0};
AnimScriptStep sAnimScriptEdFlyStart[2] = {
    {PLAYER_ANIM_ED_FLY_START, PLAYER_ANIM_FLAG_ONCE},
    {0, 0},
};
AnimScriptStep sAnimScriptEdFly[2] = {
    {PLAYER_ANIM_ED_FLY, PLAYER_ANIM_FLAG_ONCE},
    {0, 0},
};
u32 sCeilingGrateAnims[4] = {PLAYER_ANIM_MONKEY_WAIT_R, PLAYER_ANIM_MONKEY_WAIT_L, PLAYER_ANIM_MONKEY_L_TO_R, PLAYER_ANIM_MONKEY_R_TO_L};
AnimScriptStep sAnimScriptOpGo[2] = {
    {PLAYER_ANIM_OP_GO, PLAYER_ANIM_FLAG_ONCE},
    {0, 0},
};
AnimScriptStep sAnimScriptEdLookLeft2[2] = {
    {PLAYER_ANIM_ED_LOOK_LEFT, PLAYER_ANIM_FLAG_ONCE},
    {PLAYER_ANIM_ED_LOOK_LEFT_WAIT, PLAYER_ANIM_FLAG_LOOP},
};
AnimScriptStep sAnimScriptOpPoint[2] = {
    {PLAYER_ANIM_W_OP_POINT, PLAYER_ANIM_FLAG_ONCE},
    {0, 0},
};
AnimScriptStep sAnimScriptEdLookLeft[2] = {
    {PLAYER_ANIM_ED_LOOK_LEFT, PLAYER_ANIM_FLAG_ONCE},
    {PLAYER_ANIM_ED_LOOK_LEFT_WAIT, PLAYER_ANIM_FLAG_LOOP},
};
AnimScriptStep sAnimScriptEdCapOffWait[2] = {
    {PLAYER_ANIM_ED_CAP_OFF_WAIT, PLAYER_ANIM_FLAG_ONCE},
    {PLAYER_ANIM_ED_PUTUP_WAIT, PLAYER_ANIM_FLAG_LOOP},
};
AnimScriptStep sAnimScriptEdCapOff[2] = {
    {PLAYER_ANIM_ED_CAP_OFF, PLAYER_ANIM_FLAG_ONCE},
    {PLAYER_ANIM_ED_CAP_OFF_WAIT, PLAYER_ANIM_FLAG_LOOP},
};
AnimScriptStep sAnimScriptEdKissToPose[2] = {
    {PLAYER_ANIM_ED_KISS_TO_POSE, PLAYER_ANIM_FLAG_ONCE},
    {0, 0},
};
SharedFilePtr *sBodyModelFiles[4] = {
    &gMarioModelFile,
    &gLuigiModelFile,
    &gWarioModelFile,
    &gYoshiModelFile,
};
SharedFilePtr *sHeadCapModelFiles[4] = {
    &gMarioHeadCapModelFile,
    &gLuigiHeadCapModelFile,
    &gWarioHeadCapModelFile,
    &gYoshiHeadModelFile,
};
SharedFilePtr *sHeadNoCapModelFiles[4] = {
    &gMarioHeadNocapModelFile,
    &gLuigiHeadNocapModelFile,
    &gWarioHeadNocapModelFile,
    &gYoshiHeadFillModelFile,
};
AnimScriptStep sAnimScriptEdBrake[3] = {
    {PLAYER_ANIM_BRAKE, PLAYER_ANIM_FLAG_ONCE},
    {PLAYER_ANIM_BREND, PLAYER_ANIM_FLAG_ONCE},
    {PLAYER_ANIM_ED_WAIT, PLAYER_ANIM_FLAG_LOOP},
};
u32 sHurtAnims[6] = {PLAYER_ANIM_SFBDN, PLAYER_ANIM_SFFDN, PLAYER_ANIM_SDOWN, PLAYER_ANIM_SHFDN, PLAYER_ANIM_BKDWN, PLAYER_ANIM_JFDWN};
int sHurtFallAnims[6] = {PLAYER_ANIM_SDOWN, PLAYER_ANIM_SHFDN, 0, 0, 0, 0};

/* PLAYER's registry descriptor: the factory and the draw/update priorities
 * the actor framework reads from gActorInfoTable[PLAYER]. */
SpawnInfo<daPly_c> g_profile_PLAYER = {
    daPly_c_classInit,
    191,        /* behavior priority */
    18,         /* render priority */
    0x00000002, /* actorFlags */
    0x000fa000,
    0x000fa000,
    0x02ee0000,
    0x02ee0000,
};

extern AnimScriptStep sAnimScriptEdKissWait[];

AnimScriptStep sAnimScriptOpStandUp[4] = {
    {PLAYER_ANIM_Y_OP_STAND_WAIT, PLAYER_ANIM_FLAG_ONCE},
    {PLAYER_ANIM_Y_OP_SIT_WAIT, PLAYER_ANIM_FLAG_ONCE},
    {PLAYER_ANIM_OP_GO, PLAYER_ANIM_FLAG_ONCE},
    {PLAYER_ANIM_OP_WAIT, PLAYER_ANIM_FLAG_LOOP},
};
AnimScriptStep sAnimScriptEdNod[4] = {
    {PLAYER_ANIM_ED_LOOK_LEFT_END, PLAYER_ANIM_FLAG_ONCE},
    {PLAYER_ANIM_WAIT, PLAYER_ANIM_FLAG_ONCE},
    {PLAYER_ANIM_ED_NOD, PLAYER_ANIM_FLAG_ONCE},
    {PLAYER_ANIM_ED_PUTUP_WAIT, PLAYER_ANIM_FLAG_LOOP},
};
/* The 32-colour RGB555 toon table: Player_RotateToonTable rotates it two
 * entries per call and Player_BlendToonTable blends the player ramp toward it
 * before passing it to G3X_SetToonTable. */
u16 sRainbowToonTable[32] = {
    0x3e1f, 0x3e1f, 0x3e1f, 0x3e1f, 0x3f1f, 0x3f1f, 0x3f1f, 0x3f1f, 0x43ff, 0x43ff, 0x43ff,
    0x43ff, 0x4bef, 0x4bef, 0x4bef, 0x4bef, 0x7fef, 0x7fef, 0x7fef, 0x7fef, 0x7df0, 0x7df0,
    0x7df0, 0x7df0, 0x7df8, 0x7df8, 0x7df8, 0x7df8, 0x69ff, 0x69ff, 0x69ff, 0x69ff,
};

AnimScriptStep *sAnimScripts[] = {
    sAnimScriptOpWait, sAnimScriptOpGo, sAnimScriptOpStandUp, sAnimScriptOpPoint,
    sAnimScriptEdWait, sAnimScriptEdLookLeft, sAnimScriptEdNod, sAnimScriptEdCapOff,
    sAnimScriptEdKissWait, sAnimScriptEdKissToPose, sAnimScriptEdWave, sAnimScriptEdPutUpWait,
    sAnimScriptEdKissPose, sAnimScriptEdFlyStart, sAnimScriptEdFly, sAnimScriptEdLookLeft2,
    sAnimScriptEdBrake, sAnimScriptEdCapOffWait,
};

/* Level-enter SetAnim ids, indexed by mStateStep. St_LevelEnter_Init
 * rewrites PLAYER_ANIM_RETURN_STAR to PLAYER_ANIM_RETURN_NOCAP when the cap is lost. The vtable storage begins
 * at the next word. */
u32 sLevelEnterAnims[] = {
    PLAYER_ANIM_WAIT,
    PLAYER_ANIM_SWIM_WAIT,
    PLAYER_ANIM_JUMP_TO_FLY,
    PLAYER_ANIM_ROLL,
    PLAYER_ANIM_LAND,
    PLAYER_ANIM_RETURN_DOWN,
    PLAYER_ANIM_LAND,
    PLAYER_ANIM_LAND,
    PLAYER_ANIM_RETURN_STAR,
    PLAYER_ANIM_RETURN_DOWN,
    PLAYER_ANIM_ROLL,
    PLAYER_ANIM_RETURN_STAR,
    PLAYER_ANIM_RETURN_DOWN,
    PLAYER_ANIM_JUMP,
    PLAYER_ANIM_JUMP,
    PLAYER_ANIM_RETURN_STAR,
    PLAYER_ANIM_RETURN_STAR,
    PLAYER_ANIM_JUMP,
    PLAYER_ANIM_RETURN_STAR,
};
}
void daPly_c::UpdateAnimScript() {
    AnimScriptStep *base;
    AnimScriptStep cur;
    int id;
    dExtFrameCtrl_c *anim;
    unsigned int frame;

    if (this->mAnimScriptId == ANIM_SCRIPT_NONE)
        return;

    base = sAnimScripts[this->mAnimScriptId - 1];
    cur = base[this->mAnimScriptStep];

    this->SetAnim(cur.w[0], cur.w[1], FX32_ONE, 0);

    if (cur.w[0] == PLAYER_ANIM_ED_CAP_OFF) {
        id = this->GetBodyModelID(this->param1 & PLAYER_PARAM_CHAR_MASK, 0);
        anim = &static_cast<dExtFrameCtrl_c &>(*this->mModels.mBodyModels[id]);
        if (anim->WillHitFrame(ANIM_ED_CAP_OFF_CAP_REMOVED_FRAME)) {
            this->mHasNoCap = 1;
        }
    } else if (cur.w[0] == PLAYER_ANIM_ED_KISS_TO_POSE) {
        id = this->GetBodyModelID(this->param1 & PLAYER_PARAM_CHAR_MASK, 0);
        anim = &static_cast<dExtFrameCtrl_c &>(*this->mModels.mBodyModels[id]);
        if (anim->WillHitFrame(ANIM_ED_KISS_CAP_BACK_FRAME)) {
            this->mHasNoCap = 0;
        } else {
            id = this->GetBodyModelID(this->param1 & PLAYER_PARAM_CHAR_MASK, 0);
            anim = &static_cast<dExtFrameCtrl_c &>(*this->mModels.mBodyModels[id]);
            if (anim->WillHitFrame(ANIM_ED_KISS_THROW_FRAME)) {
                Vector3 ptclPos(this->mPos.x, this->mPos.y + FX32_CONST(80), this->mPos.z);
                Particle::System::NewSimple(kPtclEdKissThrow, ptclPos.x, ptclPos.y, ptclPos.z);

                Sound::PlayCharVoice(this->mCharacter, NCS_SE_VO_KP_THROW_1, this->mCamSpacePos);
            }
        }
    }

    if (this->param1 == PLAYER_CHAR_MARIO) {
        if (cur.w[0] == PLAYER_ANIM_ED_NOD) {
            anim = &static_cast<dExtFrameCtrl_c &>(
                *this->mModels.mBodyModels[this->GetBodyModelID(this->param1 & PLAYER_PARAM_CHAR_MASK, 0)]);
            frame = (unsigned int)(anim->currFrame << 4) >> 0x10;
            // a spawn flag grows the function 0x27c -> 0x288. Kept (#821 r93): the
            // frame test folded into one `(0xbb && frame >= 0x1e) || 0xbc` is 0x278.
            if (frame >= ANIM_ED_NOD_PARTICLE_FRAME)
                goto particle;
        }
        if (cur.w[0] == PLAYER_ANIM_ED_PUTUP_WAIT) {
        particle:
            Vector3 ptclPos(this->mPos.x, this->mPos.y + FX32_CONST(75), this->mPos.z);
            this->mParticle1 = Particle::System::New(this->mParticle1, kPtclEdPutupWait, ptclPos.x, ptclPos.y,
                                                     ptclPos.z, 0, 0);
        }
    }

    if (this->mCapActor != 0) {
        dActor_c *actor = this->mCapActor;
        actor->mAngle.x = this->mAngle.x;
        actor->mAngle.y = this->mAngle.y;
        actor->mAngle.z = this->mAngle.z;
        actor = this->mCapActor;
        actor->mPos.x = this->mPos.x;
        actor->mPos.y = this->mPos.y;
        actor->mPos.z = this->mPos.z;
    }

    if (!this->FinishedAnim())
        return;

    cur.w[0] = base[this->mAnimScriptStep + 1].w[0];
    cur.w[1] = base[this->mAnimScriptStep + 1].w[1];
    if (cur.w[0] != 0) {
        this->mAnimScriptStep += 1;
    }
}

void daPly_c::ChangeAnimScript(unsigned int state2) {
    int flag;

    flag = 0;

    switch (this->mAnimScriptId) {
    case ANIM_SCRIPT_ED_CAP_OFF:
        if (this->param1 != PLAYER_CHAR_MARIO) {
            this->mHasNoCap = 0;
        }
        /* fallthrough */
    case ANIM_SCRIPT_ED_KISS_WAIT:
    case ANIM_SCRIPT_ED_KISS_TO_POSE:
        if (this->mCapActor != 0) {
            this->mCapActor->MarkForDestruction();
            this->mCapActor = 0;
        }
        break;
    case ANIM_SCRIPT_ED_FLY:
        this->mRootMotionMode = ROOT_MOTION_OFF;
        break;
    default:
        break;
    }

    switch (state2) {
    case ANIM_SCRIPT_ED_CAP_OFF:
        flag = MARIO_CAP_KIND_ED_CAP_OFF;
        break;
    case ANIM_SCRIPT_ED_KISS_WAIT:
        flag = MARIO_CAP_KIND_ED_KISS_WAIT;
        break;
    case ANIM_SCRIPT_ED_KISS_TO_POSE:
        flag = MARIO_CAP_KIND_ED_KISS_TO_POSE;
        break;
    case ANIM_SCRIPT_ED_WAIT:
        if (!this->IsState(daPly_c::ST_WAIT)) {
            this->ChangeState(daPly_c::ST_WAIT);
        }
        break;
    case ANIM_SCRIPT_ED_FLY_START:
        this->mRootMotionMode = ROOT_MOTION_HORZ_LATCH;
        break;
    case ANIM_SCRIPT_OP_GO:
        Sound::PlayBank0(NCS_SE_PT_OP_LETSGO_M, mCamSpacePos);
        break;
    case ANIM_SCRIPT_OP_POINT:
        Sound::PlayBank0(NCS_SE_PT_OP_CASTLE_W, mCamSpacePos);
        break;
    default:
        break;
    }

    if (flag == 0) return;
    if (this->mCapActor != 0)
        return;

    flag |= this->param1 << 8;
    this->mCapActor = Spawn(daPly_ACTOR_OBJ_MARIO_CAP, flag, mPos, 0, this->mAreaId, -1);

    {
        dActor_c *p2 = this->mCapActor;
        p2->mAngle.x = this->mAngle.x;
        p2->mAngle.y = this->mAngle.y;
        p2->mAngle.z = this->mAngle.z;
    }
}

int daPly_c::SetAnimScript(unsigned char *params, int beginFrame, int endFrame) {
    if (mAnimScriptId != *params) {
        ChangeAnimScript(*params);
        mAnimScriptId = *params;
        mAnimScriptStep = 0;
    }
    return 1;
}

/* Kuppa-script command 9: faces the record's angle and Hurt()s the player from 0x50000 ahead,
 * kicking him up (mSpeed.y 0x20000). Luigi also spawns kPtclKnockAwayA/B. */
int daPly_c::KnockAway(unsigned char *params, int beginFrame, int endFrame) {
    Vector3 out1, off1, out2, off2, v;
    this->mAngle.y = ReadUnalignedShort(params);
    off1.x = 0;
    off1.y = 0;
    off1.z = FX32_CONST(80);
    Vec3_RotateYAndTranslate(&out1, &mPos, this->mAngle.y, &off1);
    this->mIsAirborne = 1;
    this->mLandSoundPlayed = 0;
    v.x = out1.x;
    v.y = out1.y;
    v.z = out1.z;
    this->Hurt(v, 0, FX32_CONST(12), 1, 0, 1);
    this->mSpeed.y = FX32_CONST(32);
    this->mHorzSpeed = FX32_CONST(12);
    if (param1 == PLAYER_CHAR_LUIGI) {
        off2.x = 0;
        off2.y = FX32_CONST(100);
        off2.z = FX32_CONST(50);
        Vec3_RotateYAndTranslate(&out2, &mPos, this->mAngle.y, &off2);
        Particle::System::NewSimple(kPtclKnockAwayA, out2.x, out2.y, out2.z);
        Particle::System::NewSimple(kPtclKnockAwayB, out2.x, out2.y, out2.z);
    }
    return 1;
}

/* Kuppa script command 8: gives the player wings (with a 408-frame powerup timer when none
 * runs) and starts the fall at -2.0. */
int daPly_c::GiveWingsCommand(unsigned char *params, int beginFrame, int endFrame) {

    if (beginFrame == gKuppaScriptFrame) {
        this->mHasWings = 1;
        if (this->mPowerupTimer == 0)
            this->mPowerupTimer = SCRIPT_WINGS_FRAMES;
    }
    this->mSpeed.y = -FX32_CONST(32);
    this->mPeakY = this->mPos.y;
    return 1;
}

int daPly_c::PressButtons(unsigned char *params, int beginFrame, int endFrame) {
    extern ControllerInput gControllerInputs[];

    u16 val = ReadUnalignedUshort(params);
    if (beginFrame == gKuppaScriptFrame) {
        gControllerInputs[this->mPlayerNo].pressed = val | gControllerInputs[gActivePlayerSlot].pressed;
    }
    val |= gControllerInputs[gActivePlayerSlot].held;
    gControllerInputs[this->mPlayerNo].held = val;
    return 1;
}

int daPly_c::PlayBank3Sound(unsigned char *params, int beginFrame, int endFrame) {
    extern void PlayBank3SoundAtPosition(unsigned int, const Vector3 *);
    unsigned int v = ReadUnalignedInt(params);
    PlayBank3SoundAtPosition(v, &mCamSpacePos);
    return 1;
}

int daPly_c::PlayBank0Sound(unsigned char *params, int beginFrame, int endFrame) {
    unsigned int v = ReadUnalignedInt(params);
    Sound::PlayBank0(v, mCamSpacePos);
    return 1;
}

int daPly_c::PlayVoice(unsigned char *params, int beginFrame, int endFrame) {
    unsigned int v = ReadUnalignedInt(params);
    Sound::PlayCharVoice(mCharacter, v, mCamSpacePos);
    return 1;
}

/* Kuppa-script command 3: the whole body is FallAsleep(). */
int daPly_c::FallAsleepCommand(unsigned char *params, int beginFrame, int endFrame) {
    FallAsleep();
    return 1;
}

/* Kuppa script command 2: sets two mFlags bits and nothing else. */
int daPly_c::SetActorFlagsCommand(unsigned char *params, int beginFrame, int endFrame) {
    mFlags |= (ACTOR_UPDATE_MASK_KUPPA_SCRIPT | ACTOR_UPDATE_MASK_STAR_CUTSCENE);
    return 1;
}

int daPly_c::WalkToPos(unsigned char *data, int beginFrame, int endFrame) {
    extern char gControllerInputsAng[];
    extern char gControllerInputsMag[];
    extern char gControllerInputsTouching[];
    extern char gControllerInputsHeld[];
    Vector3 v;
    int y, z;
    int idx;

    Link_SetPlayerInputYaw(0, 0);
    z = ReadUnalignedShort(data + SCRIPT_POS_Z_OFFSET) << 12;
    y = ReadUnalignedShort(data + SCRIPT_POS_Y_OFFSET) << 12;
    v.x = ReadUnalignedShort(data) << 12;
    v.y = y;
    v.z = z;

    if (Vec3_HorzDist(&mPos, &v) <= this->mHorzSpeed) {
        this->mPos.x = v.x;
        this->mPos.z = v.z;
        this->mHorzSpeed = 0;
        return 1;
    } else {
        s16 ang = Vec3_HorzAngle(&mPos, &v);
        idx = this->mPlayerNo;
        gControllerInputs[idx].ang = ang;
        s16 v6 = ReadUnalignedShort(data + SCRIPT_POS_ANGLE_OFFSET);
        gControllerInputs[this->mPlayerNo].mag = v6;
        gControllerInputs[this->mPlayerNo].touching = 1;
        gControllerInputs[this->mPlayerNo].held = gControllerInputs[gActivePlayerSlot].held | PLAYER_INPUT_DASH;
        return 1;
    }
}

int daPly_c::SetPoseFromRecord(unsigned char *data, int beginFrame, int endFrame) {

    s32 x, y, z;
    z = ReadUnalignedShort(data + SCRIPT_POS_Z_OFFSET) << 12;
    y = ReadUnalignedShort(data + SCRIPT_POS_Y_OFFSET) << 12;
    x = ReadUnalignedShort(data) << 12;
    this->mPos.x = x;
    this->mPos.y = y;
    this->mPos.z = z;
    this->mAngle.y = ReadUnalignedShort(data + SCRIPT_POS_ANGLE_OFFSET);
    this->mPrevAngle.y = this->mAngle.y;
    return 1;
}

int daPly_c::RunCommand(unsigned char *cmd, int beginFrame, int endFrame) {
    if (!(sScriptCommandsReady & 1)) {
        sScriptCommandsReady |= 1;
        sScriptCommands[SCRIPT_CMD_SET_POSE] = &daPly_c::SetPoseFromRecord;
        sScriptCommands[SCRIPT_CMD_WALK_TO_POS] = &daPly_c::WalkToPos;
        sScriptCommands[SCRIPT_CMD_SET_ACTOR_FLAGS] = &daPly_c::SetActorFlagsCommand;
        sScriptCommands[SCRIPT_CMD_FALL_ASLEEP] = &daPly_c::FallAsleepCommand;
        sScriptCommands[SCRIPT_CMD_PLAY_VOICE] = &daPly_c::PlayVoice;
        sScriptCommands[SCRIPT_CMD_PLAY_BANK0_SOUND] = &daPly_c::PlayBank0Sound;
        sScriptCommands[SCRIPT_CMD_PLAY_BANK3_SOUND] = &daPly_c::PlayBank3Sound;
        sScriptCommands[SCRIPT_CMD_PRESS_BUTTONS] = &daPly_c::PressButtons;
        sScriptCommands[SCRIPT_CMD_GIVE_WINGS] = &daPly_c::GiveWingsCommand;
        sScriptCommands[SCRIPT_CMD_KNOCK_AWAY] = &daPly_c::KnockAway;
        sScriptCommands[SCRIPT_CMD_SET_ANIM_SCRIPT] = &daPly_c::SetAnimScript;
        sScriptCommands[SCRIPT_CMD_TURN_TO_ANGLE] = &daPly_c::TurnToAngle;
        sScriptCommands[SCRIPT_CMD_SET_WALK_SPEED] = &daPly_c::SetWalkSpeed;
        sScriptCommands[SCRIPT_CMD_DESPAWN] = &daPly_c::Despawn;
    }
    return (this->*sScriptCommands[cmd[SCRIPT_RECORD_CMD_OFFSET]])(cmd + SCRIPT_RECORD_ARGS_OFFSET, beginFrame, endFrame);
}

extern "C" {
extern daPly_c::State St_Swim;
extern daPly_c::State St_MetalWaterGround;
}

int daPly_c::CanPause() {

    if (mIsUnderwater) {
        if (this->IsState(St_Swim) || this->IsState(St_MetalWaterGround))
            return 1;
    } else if (!mIsAirborne && !mIsTakingDamage && !mIsNoControl) {
        return 1;
    }
    return 0;
}

int daPly_c::HasControl() {
    return mIsNoControl == 0;
}

void daPly_c::EndStateMusic(u32 music) {
    u32 other = mPowerupMusic;
    if (other == 0) {
        Sound::EndMusic(mPlayerNo);
        mPlayingMusic = 0;
    } else if (mPlayingMusic == music && other != music) {
        Sound::EndMusic(mPlayerNo);
        Sound::SetMusic(mPlayerNo, mPowerupMusic);
        mPlayingMusic = mPowerupMusic;
    }
    mStateMusic = 0;
}

void daPly_c::StartStateMusic(u32 music) {
    u32 other = mPowerupMusic;
    if (other == music) {
        mStateMusic = music;
        return;
    }
    if ((other | mStateMusic) != 0) {
        Sound::EndMusic(mPlayerNo);
    }
    mStateMusic = music;
    mPlayingMusic = music;
    Sound::SetMusic(mPlayerNo, music);
}

void daPly_c::EndPowerupMusic(u32 music) {
    u32 other = mStateMusic;
    if (other == 0) {
        Sound::EndMusic(mPlayerNo);
        mPlayingMusic = 0;
    } else if (mPlayingMusic == music && other != music) {
        Sound::EndMusic(mPlayerNo);
        Sound::SetMusic(mPlayerNo, mStateMusic);
        mPlayingMusic = mStateMusic;
    }
    mPowerupMusic = 0;
}

void daPly_c::StartPowerupMusic(u32 music) {
    u32 other = mStateMusic;
    if (other == music) {
        mPowerupMusic = music;
        return;
    }
    if ((mPowerupMusic | other) != 0) {
        Sound::EndMusic(mPlayerNo);
    }
    mPowerupMusic = music;
    mPlayingMusic = music;
    Sound::SetMusic(mPlayerNo, music);
}

void daPly_c::EndAllPowerups() {
    mPowerupTimer = 0;
    EndWings();
    EndVanish();
    EndMetal();
    EndFire();
    EndMega();
    LeaveShellRide();
    EndBalloon();
}

int daPly_c::HasNoCap() {
    if (gCurrentSublevel == SUBLEVEL_HABATAKE)
        return 0;
    if (!IsCastleFallCutsceneRunning() && !this->IsState(St_EndingFly) && !IsVsMode() &&
        SaveData::HasPlayerLostCap())
        return 1;
    if (param1 == PLAYER_CHAR_YOSHI)
        return 0;
    return mHasNoCap != 0;
}

/* Empties both hands: drops the held object (ClearHeldObjQueue, ReleaseHeldActor) and, with arg
 * 0, clears Yoshi's mouth: resets the mouth anim, spits a swallowed player out through
 * BeSpitOut, or hands any other object OnTurnIntoEgg (code 0 from OnYoshiTryEat leaves it in
 * place). Callers: SetNewHatCharacter, St_InYoshiMouth_Init, UpdateCharacterChange. */
void daPly_c::ReleaseHeldAndMouthObjs(int arg) {
    this->ClearHeldObjQueue();
    ReleaseHeldActor();
    if (arg != 0) return;
    if (this->mObjInMouth == 0) return;
    this->ResetYoshiMouthAnim();
    {
        int r = mObjInMouth->OnYoshiTryEat();
        if (r == YOSHI_EAT_NONE) return;
    }
    {
        dActor_c *obj = mObjInMouth;
        if (IsPlayerActor(obj)) {
            ((daPly_c *)obj)->BeSpitOut();
            (this->mStateFlags) &= ~PLAYER_SF_MOUTHFUL;
        } else {
            obj->OnTurnIntoEgg(*this);
        }
    }
    this->mObjInMouth = 0;
}

void daPly_c::ClearHeldObjQueue() {
    int i;
    for (i = 0; i < HELD_OBJ_QUEUE_SIZE; i++) {
        dActor_c **a = mHeldObjQueue;
        if (a[i] != 0) {
            ((daYegg_c *)a[i])->BurstAndPayOut();
            a = mHeldObjQueue;
            a[i] = 0;
        }
    }
}

void daPly_c::IncMegaKillCount() {
    Vector3 v;
    daObj1UpLogo_c *logo;
    int y;
    if ((mIsMega) == 0) {
        return;
    }
    ++mMegaKillCount;
    if (mMegaKillCount >= MEGA_KILLS_FOR_1UP) {
        mMegaKillCount = MEGA_KILLS_FOR_1UP;
        Sound::PlayBank3(NCS_SE_SCT_1UP, mCamSpacePos);
        GiveLives(1);
    }
    v.x = mPos.x;
    y = mPos.y;
    v.y = y;
    v.z = mPos.z;
    v.y = y + FX32_CONST(400);
    logo = (daObj1UpLogo_c *)Spawn(daPly_ACTOR_OBJ_1UPLOGO, mMegaKillCount, v, 0, mAreaId, -1);
    if (logo == 0) {
        return;
    }
    logo->mDelay = 0;
    logo->SetFollowTarget(0);
}

void daPly_c::EndMega() {
    extern dCamera_c *gCamera;
    if (this->mIsMega == 1) {
        StartScaleAnim(SCALE_ANIM_SHRINK_FROM_MEGA);
        {
            gCamera->mFlags &= ~CAMERA_FLAG_MEGA;
        }
        this->EndPowerupMusic(NCS_BGM_BIG);
        this->mWaterStillParticle = 0;
        this->mWaterMoveParticle = this->mWaterStillParticle;
        this->mParticle1 = 0;
        mMegaKillCount = 0;
    }
    this->mIsMega = 0;
}

void daPly_c::EndMetal() {
    if (mIsMetal != 1)
        return;
    mIsMetal = 0;
    unsigned int v = this->param1;
    int id = this->GetBodyModelID(v & PLAYER_PARAM_CHAR_MASK, 0);
    SharedFilePtr *t = gPlayerAnimFiles[mCharFileBase + v];
    mModels.mBodyModels[id]->Copy(*mModels.mBodyModels[PLY_BODY_MODEL_METAL], (char *)t->filePtr, 0);
    EndPowerupMusic(NCS_BGM_METAL);
}

void daPly_c::InitMetalWario() {
    u32 v;
    u32 id;

    EndAllPowerups();
    if (IsChangingCap() != 0) {
        u32 b = mHatCharacter;
        if (b != PLAYER_CHAR_WARIO)
            return;
        this->TurnOffToonShading(b);
        this->TurnOffToonShading(mPrevCharacter);
        mCapFlags = 0;
        param1 = mHatCharacter;
        mHasNoCap = 0;
    }

    mIsMetal = 1;

    v = param1;
    id = this->GetBodyModelID(v & PLAYER_PARAM_CHAR_MASK, 0);
    mModels.mBodyModels[id]->Copy(*mModels.mBodyModels[v],
                                  (char *)gPlayerAnimFiles[mCharFileBase + v]->filePtr, 0);

    mPowerupTimer = POWERUP_DURATION;
    StartPowerupMusic(NCS_BGM_METAL);
    StartEvent(PLAYER_EVENT_METAL);
}

void daPly_c::EndVanish() {
    if (mIsVanish == 0)
        return;
    mModels.mTexSeqPlayer[0].Update(mModels.mBodyModels[1]->data);
    mModels.mTexSeqPlayer[1].Update(mModels.mHeadModels[1]->data);
    mModels.mTexSeqPlayer[0].currFrame = 0;
    mModels.mTexSeqPlayer[1].currFrame = 0;
    mIsVanish = 0;
    EndPowerupMusic(NCS_BGM_MUTEKI);
}

/* Starts the vanish cap: sets the flag, arms mPowerupTimer to 0x258 (the same 600
 * frames mBalloonTimer uses), then the sound and effect calls.
 *
 * Note the original wrote mPowerupTimer as `c + 0x600 + 0xae` rather than 0x6ae --
 * the split is how the compiler addressed it, not a second field.
 */
void daPly_c::InitVanishLuigi() {
    EndAllPowerups();
    mIsVanish = 1;
    mPowerupTimer = POWERUP_DURATION;
    StartPowerupMusic(NCS_BGM_MUTEKI);
    StartEvent(PLAYER_EVENT_VANISH);
}

void daPly_c::InitMega() {
    extern dCamera_c *gCamera;
    EndAllPowerups();
    mScaleAnimStep = 0;
    if (mIsMega == 0) {
        this->SetNoControlState(PLAYER_NOCTRL_MEGA_GROW, -1, 0);
        Sound_PlayBank2_2D(NCS_SE_SYS_BIG);
    }
    mIsMega = 1;
    mMegaTimer = POWERUP_DURATION;
    gCamera->mFlags |= CAMERA_FLAG_MEGA;
    StartPowerupMusic(NCS_BGM_BIG);
}

/* Applies the character picked on the star-select screen: gStarSelectPickedCharacter is written when a cap is
 * chosen there and cleared in InitResources. Outside VS, after leaving St_LevelEnter with a
 * different character than param1, it runs SetNewHatCharacter, SetNoControlState(8) and spawns
 * actor 0x10d for the cap, then clears the pick. Callers: CheckWaterEntry, FinishLevelEnter. */
void daPly_c::ApplyPendingHatCharacter() {
    if (IsVsMode())
        return;
    if (WasState(&St_LevelEnter) == 0)
        return;
    {
        int r5 = gStarSelectPickedCharacter;
        if (r5 < 0)
            return;
        if (r5 == param1)
            return;
        SetNewHatCharacter(r5 & PLAYER_PARAM_CHAR_MASK, 0, 0);
        SetNoControlState(PLAYER_NOCTRL_CHANGE_CAP, -1, 0);
        dActor_c::Spawn(daPly_ACTOR_OBJ_MARIO_CAP, (r5 << 8) | MARIO_CAP_KIND_CHANGE, mPos, 0, mAreaId, -1);
        gStarSelectPickedCharacter = -1;
    }
}

void daPly_c::SetNewHatCharacter(unsigned int p1, unsigned int p2, bool p3) {

  unsigned int old = param1;
  if (p1 == old) return;
  mPrevCharacter = (unsigned char)old;
  mHatCharacter = (unsigned char)p1;
  mCapFlags = CAP_PHASE_TOON_ON;
  if (p1 != mCharacter) {
    this->mCapFlags |= CAP_FLAG_OTHER_CHAR;
  }
  ReleaseHeldAndMouthObjs(p2);
  EndAllPowerups();
  if (this->IsState(St_SwingPlayer)) {
      ThrowSwungObj();
      DropHeldObject();
      this->ChangeState(St_Walk);
  }
  if (p3 == 0) {
    if (p1 != mCharacter) Sound_PlayBank2_2D(NCS_SE_SYS_CHANGE_CHAR);
    else Sound_PlayBank2_2D(NCS_SE_SYS_RETURN_CHAR);
  }
  param1 = mHatCharacter;
  LoadCharacterVoices();
  param1 = mPrevCharacter;
}

void daPly_c::SetRealCharacter(unsigned int chr_) {
    u32 chr = chr_;

    u32 cur = param1;
    u32 base = mCharFileBase;
    u32 m1, m2;

    ((gPlayerAnimFiles[base + (cur & PLAYER_CHAR_INDEX_MASK)]))->Release();
    this->SetNewHatCharacter(chr, 0, 1);
    param1 = chr;
    mCharacter = (u8)chr;
    gPlayerCharacters[mPlayerNo] = (u8)param1;
    gSaveBlock.file.mCharacter = (u8)param1;
    dExtFrameCtrl_c::LoadFile(*gPlayerAnimFiles[mCharFileBase + (param1 & PLAYER_CHAR_INDEX_MASK)]);
    PlayCharacterSound();
    this->Heal(PLAYER_HEALTH_FULL);
    mCapFlags = 0;

    m1 = this->GetBodyModelID(chr, 0);
    m2 = this->GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0);
    mModels.mBodyModels[m1]->Copy(*mModels.mBodyModels[m2],
                                  (char *)gPlayerAnimFiles[mCharFileBase + chr]->filePtr, 0);
    m1 = this->GetBodyModelID(chr, 0);
    mModels.mBodyModels[m1]->SetOtherAnim((BCA_File *)gPlayerAnimFiles[chr + PLAYER_ANIM_CARRY_POSE * PLAYER_ANIM_FILES_PER_ANIM]->filePtr, 0,
                                           FX32_ONE, 0);
}

void daPly_c::TurnOffToonShading(unsigned int j) {
    dExtSimpleModel_c *m;
    m = mModels.mBodyModels[this->GetBodyModelID(j, 0)];
    m->SetPolygonMode(0);
    Player_RestoreTexImageParams(m, mModels.mBodyTexParams[j]);
    m = mModels.mHeadModels[j];
    m->SetPolygonMode(0);
    Player_RestoreTexImageParams(m, mModels.mHeadTexParams[j]);
    m = mModels.mHeadModels[j + PLY_HEAD_MODEL_ALT_OFFSET];
    m->SetPolygonMode(0);
    Player_RestoreTexImageParams(m, mModels.mHeadTexParams[j + PLY_HEAD_MODEL_ALT_OFFSET]);
}

void daPly_c::UpdateCharacterChange() {
    extern ColorRamp sCapToonRamp;
    void *bodyModel;
    void *headModel;
    int flickerPeriod;
    int timerRow;
    u16 capFlags;
    int phase;

    capFlags = mCapFlags;
    flickerPeriod = CAP_FLICKER_PERIOD_SAME_CHAR;
    timerRow = 0;
    if (capFlags & CAP_FLAG_OTHER_CHAR) {
        flickerPeriod = CAP_FLICKER_PERIOD_OTHER_CHAR;
        timerRow = CAP_TIME_ROW_LEN;
    }
    phase = capFlags & CAP_PHASE_MASK;

    switch (phase) {
    case CAP_PHASE_NONE:
        return;
    case CAP_PHASE_TOON_ON: {
        dExtSimpleModel_c *m1 = mModels.mBodyModels[this->GetBodyModelID((u8)(this->param1), 0)];
        m1->SetPolygonMode(PLY_POLYGON_MODE_TOON);
        {
            dExtSimpleModel_c *m2 = mModels.mHeadModels[GetHeadModelID((u8)(this->param1), 0)];
            m2->SetPolygonMode(PLY_POLYGON_MODE_TOON);
        }
        mCapPaletteBlend = 0;
        mCapTimer = sCharacterChangeTimes[timerRow];
        mCapFlags++;
        this->param1 = mPrevCharacter;
        break;
    }
    case CAP_PHASE_WAIT:
        mCapPaletteBlend += 0x199; // about 1/10 of FX32_CONST(1) per frame
        if ((u32)mCapPaletteBlend >= FX32_CONST(1)) {
            mCapPaletteBlend = FX32_CONST(1);
        }
        if (mCapTimer == 0) {
            mCapFlags++;
            mCapTimer = sCharacterChangeTimes[timerRow + 1];
        }
        this->param1 = mPrevCharacter;
        break;
    case CAP_PHASE_LOAD_ANIMS: {
        if ((mCapTimer % flickerPeriod) == 0) {
            bodyModel = mModels.mBodyModels[this->GetBodyModelID((u8)(this->param1), 0)];
            headModel = mModels.mHeadModels[GetHeadModelID((u8)(this->param1), 0)];
            if ((mCapTimer % (flickerPeriod * 2)) == 0) {
                Player_RestoreTexImageParams(bodyModel, mModels.mBodyTexParams[this->param1]);
                Player_RestoreTexImageParams(headModel,
                                    mModels.mHeadTexParams[GetHeadModelID((u8)(this->param1), 0)]);
            } else {
                Player_ClearTexImageParams(bodyModel);
                Player_ClearTexImageParams(headModel);
            }
        }
        if (mCapTimer == 0) {
            dExtSimpleModel_c *t1;
            dExtSimpleModel_c *t2;
            Player_ClearTexImageParams(bodyModel);
            Player_ClearTexImageParams(headModel);
            mCapFlags++;
            mCapTimer = sCharacterChangeTimes[timerRow + CAP_TIME(CAP_PHASE_FLICKER)];
            t1 = mModels.mBodyModels[this->GetBodyModelID(mHatCharacter, 0)];
            t1->SetPolygonMode(PLY_POLYGON_MODE_TOON);
            Player_ClearTexImageParams(t1);
            t2 = mModels.mHeadModels[GetHeadModelID(mHatCharacter, 0)];
            t2->SetPolygonMode(PLY_POLYGON_MODE_TOON);
            Player_ClearTexImageParams(t2);
            mQuicksandRunFlags = 0;
            mWaterRunLatch = mQuicksandRunFlags;
            mWaterRunTimer = mWaterRunLatch;
            mDetectWater = 0;
            EndFire();
            mFireBreaths = 0;
            mUseAltBodyModel = 0;
            dExtFrameCtrl_c::LoadFile(*gPlayerAnimFiles[mCharFileBase + mHatCharacter]);
            {
                u32 mm1 = this->GetBodyModelID(mHatCharacter, 0);
                mModels.mBodyModels[mm1]->Copy(
                    *mModels.mBodyModels[this->GetBodyModelID(mPrevCharacter, 0)],
                    (char *)gPlayerAnimFiles[mCharFileBase + mHatCharacter]->filePtr, 0);
            }
            mLoadedResourceFlags |= PLAYER_RES_OTHER_CHAR_ANIMS;
        }
        this->param1 = mPrevCharacter;
        break;
    }
    case CAP_PHASE_FLICKER:
        if ((mCapTimer % flickerPeriod) == 0) {
            if ((mCapTimer % (flickerPeriod * 2)) == 0) {
                this->param1 = mPrevCharacter;
            } else {
                this->param1 = mHatCharacter;
            }
        }
        if (mCapTimer == 0) {
            u32 mm;
            mCapFlags++;
            mCapTimer = sCharacterChangeTimes[timerRow + CAP_TIME(CAP_PHASE_SETTLE)];
            this->param1 = mHatCharacter;
            gPlayerCharacters[mPlayerNo] = (u8)(this->param1);
            if (mHatCharacter == mCharacter) {
                mHasNoCap = 0;
            }
            {
                unsigned int hatId = this->GetBodyModelID(mHatCharacter, 0);
                Player_RestoreTexImageParams(mModels.mBodyModels[hatId],
                                    mModels.mBodyTexParams[this->mHatCharacter]);
            }
            {
                unsigned int prevId = this->GetBodyModelID(mPrevCharacter, 0);
                Player_RestoreTexImageParams(mModels.mBodyModels[prevId],
                                    mModels.mBodyTexParams[this->mPrevCharacter]);
            }
            {
                int h1 = GetHeadModelID(mHatCharacter, 0);
                Player_RestoreTexImageParams(mModels.mHeadModels[h1], mModels.mHeadTexParams[h1]);
            }
            {
                int h2 = GetHeadModelID(mPrevCharacter, 0);
                Player_RestoreTexImageParams(mModels.mHeadModels[h2], mModels.mHeadTexParams[h2]);
            }
            mm = this->param1;
            mModels.mBodyModels[this->GetBodyModelID((u8)mm, 0)]->SetOtherAnim(
                (BCA_File *)gPlayerAnimFilesPart2[mm]->filePtr, 0, FX32_ONE, 0);
            gPlayerAnimFiles[mCharFileBase + mPrevCharacter]->Release();
            mLoadedResourceFlags &= ~PLAYER_RES_OTHER_CHAR_ANIMS;
            ReleaseHeldAndMouthObjs(0);
        } else {
            u8 a, b;
            u32 idxA;
            b = mPrevCharacter;
            if (b == this->param1) {
                a = mHatCharacter;
            } else {
                a = b;
                b = mHatCharacter;
            }
            idxA = this->GetBodyModelID(a, 0);
            mModels.mBodyModels[idxA]->Copy(*mModels.mBodyModels[this->GetBodyModelID(b, 0)],
                                            (char *)gPlayerAnimFiles[mCharFileBase + a]->filePtr,
                                            0);
        }
        break;
    case CAP_PHASE_SETTLE:
        if (mCapTimer == 0) {
            mCapFlags++;
            mCapTimer = sCharacterChangeTimes[timerRow + CAP_TIME(CAP_PHASE_FADE)];
            if (mHatCharacter != mCharacter && this->IsState(St_LevelEnter) == 0) {
                Sound::PlayCharVoice(mCharacter, NCS_SE_VO_AFTER_CHG, mCamSpacePos);
            }
        }
        break;
    case CAP_PHASE_FADE: {
        int divv = sCharacterChangeTimes[timerRow + CAP_TIME(CAP_PHASE_FADE)];
        mCapPaletteBlend -= FX32_CONST(1) / divv;
        if ((s16)mCapPaletteBlend < 0) {
            mCapPaletteBlend = 0;
        }
        if (mCapTimer == 0) {
            mCapFlags++;
        }
        break;
    }
    case CAP_PHASE_TOON_OFF:
        this->TurnOffToonShading(mHatCharacter);
        this->TurnOffToonShading(mPrevCharacter);
        mCapFlags = CAP_PHASE_NONE;
        break;
    }

    if (mCapTimer != 0) {
        mCapTimer--;
    }
    Player_RotateToonTable(&sCapToonRamp);
    Player_BlendToonTable(&sCapToonRamp, mCapPaletteBlend);
}

int daPly_c::IsChangingCap() {
    return mCapFlags != 0;
}

int daPly_c::IsCollectingCap() {
    unsigned short v = mCapFlags;
    if (v != 0 && (v & CAP_PHASE_MASK) < CAP_PHASE_SETTLE)
        return 1;
    return 0;
}

/* Starts a cap change: sets mCapFlags 5, mCapTimer 47 and the palette blend, then puts the
 * body and head models into blink polygon mode (IsChangingCap is true while mCapFlags is
 * nonzero). Called from InitResources when the cap changed. */
void daPly_c::StartCapChange() {
    mCapFlags = CAP_PHASE_SETTLE;
    mCapTimer = CAP_CHANGE_SETTLE_FRAMES;
    mCapPaletteBlend = FX32_CONST(1);
    this->mPrevCharacter = this->mCharacter;
    this->mHatCharacter = this->mPrevCharacter;
    unsigned int id = GetBodyModelID(this->mCharacter, 0);
    mModels.mBodyModels[id]->SetPolygonMode(PLY_POLYGON_MODE_TOON);
    unsigned int id2 = GetHeadModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0);
    mModels.mHeadModels[id2]->SetPolygonMode(PLY_POLYGON_MODE_TOON);
}

int daPly_c::CountMashInputs() {
    extern unsigned short gControllerInputsPressed;
    extern unsigned short gPadDataPressed;
  unsigned char idx = gActivePlayerSlot;
  unsigned char count = 0;
  unsigned short f = gControllerInputs[idx].pressed;
  if (f & PLAYER_SF_ON_SLIPPERY_FLOOR) count++;
  if (f & PLAYER_INPUT_JUMP) count++;
  if (f & PLAYER_INPUT_CROUCH) count++;
  if (f & PLAYER_INPUT_DASH) count++;
  if (gPadData[idx].pressed & PAD_PLUS_KEY_MASK)
      count++;
  if (AngleDiff(mPrevDesiredAngleY, mDesiredAngleY) >= DEG(90)) count += 8; // a turn of 90 degrees or more counts as 8 inputs
  return count;
}

void daPly_c::ReleaseVsAnimFiles() {
    int i;
    for (i = PLAYER_ANIM_VS_FIRST * PLAYER_ANIM_FILES_PER_ANIM; i < PLAYER_ANIM_VS_END * PLAYER_ANIM_FILES_PER_ANIM; i += PLAYER_ANIM_FILES_PER_ANIM) {
        ((gPlayerAnimFiles[i]))->Release();
        ((gPlayerAnimFiles[i + 1]))->Release();
        ((gPlayerAnimFiles[i + PLAYER_CHAR_WARIO]))->Release();
        ((gPlayerAnimFiles[i + PLAYER_CHAR_YOSHI]))->Release();
    }
}

void daPly_c::LoadVsAnimFiles() {
    int i;
    for (i = PLAYER_ANIM_VS_FIRST * PLAYER_ANIM_FILES_PER_ANIM; i < PLAYER_ANIM_VS_END * PLAYER_ANIM_FILES_PER_ANIM; i += PLAYER_ANIM_FILES_PER_ANIM) {
        dExtFrameCtrl_c::LoadFile(*gPlayerAnimFiles[i]);
        dExtFrameCtrl_c::LoadFile(*gPlayerAnimFiles[i + 1]);
        dExtFrameCtrl_c::LoadFile(*gPlayerAnimFiles[i + PLAYER_CHAR_WARIO]);
        dExtFrameCtrl_c::LoadFile(*gPlayerAnimFiles[i + PLAYER_CHAR_YOSHI]);
    }
}

/* IsAnim on one of the four sign anims in sSignAnims. Its only
 * caller is daObjTatefuda_c; SetSignAnim starts the same anims. */
int daPly_c::IsSignAnim(unsigned int i) {
    return this->IsAnim(sSignAnims[i]);
}

/* SetAnim on one of the four sign anims in sSignAnims; called by daObjKanban_c
 * and daObjTatefuda_c. */
void daPly_c::SetSignAnim(unsigned int a, int b, fx32 d, u16 e) {
    SetAnim(sSignAnims[a], b, d, e);
}

/* Metal cap overrides whichever body model the caller asked for. Which metal
 * flag is consulted depends on the second argument -- mIsMetal for the live
 * state, mDrawnIsMetal (PrepareDraw's blinked copy) for drawing.
 *
 * const, and the K in the mangled name is what says so: declared without it
 * the compiler emits the non-const name, which names a symbol that does not
 * exist.
 */
unsigned int daPly_c::GetBodyModelID(unsigned int a, bool b_) const {
    if (b_ == 0) {
        if (mIsMetal) a = PLY_BODY_MODEL_METAL;
    } else {
        if (mDrawnIsMetal)
            a = PLY_BODY_MODEL_METAL;
    }
    return a;
}

int daPly_c::GetHeadModelID(int v, int arg2) {
    int cond;
    int r1;
    if (arg2 == 0) {
        if (this->mIsMetal) v = PLY_HEAD_MODEL_METAL;
        if (this->mIsBalloon) v = PLY_HEAD_MODEL_BALLOON;
        cond = this->HasNoCap();
    } else {
        if (this->mDrawnIsMetal)
            v = PLY_HEAD_MODEL_METAL;
        if (this->mDrawnIsBalloon)
            v = PLY_HEAD_MODEL_BALLOON;
        cond = this->mDrawnHasNoCap;
    }
    r1 = 0;
    if ((unsigned int)v >= PLY_HEAD_MODEL_FIRST_SPECIAL) {
        if (cond) r1 = 1;
    } else if (v == PLAYER_CHAR_YOSHI) {
        if (this->mUseAltBodyModel) r1 = PLY_HEAD_MODEL_ALT_OFFSET;
    } else {
        if (cond) r1 = PLY_HEAD_MODEL_ALT_OFFSET;
    }
    return (r1 + v) & 0xff; // head model ids are stored in a byte
}

int daPly_c::FinishedAnim() {
    unsigned int modelID = GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0);
    // GetBodyModelID can return 4; the shared array currently declares four slots.
    dExtAnmModel_c *model = mModels.mBodyModels[modelID];
    return model->Finished() != 0;
}

void daPly_c::AdvanceAnims() {
    unsigned int modelID = GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0);
    dExtAnmModel_c *model = mModels.mBodyModels[modelID];
    model->Advance();

    if (IsAnim(PLAYER_ANIM_SCALE_UP) || IsAnim(PLAYER_ANIM_STAR_GET) || IsAnim(PLAYER_ANIM_SWIM_STAR_GET) || IsAnim(PLAYER_ANIM_PUTON_CAP) || IsAnim(PLAYER_ANIM_RETURN_STAR) ||
        IsAnim(PLAYER_ANIM_KEY_GET) || IsAnim(PLAYER_ANIM_PUTON_T_CAP) || IsAnim(PLAYER_ANIM_FIRST_CHANGE)) {
        mModels.mTexSeqBody[param1].currFrame = 0;
    }
    mModels.mTexSeqBody[param1].Advance();
}

int daPly_c::IsAnim(unsigned int a) {
  int ip = param1;
  SharedFilePtr *p = gPlayerAnimFiles[ip + a * 4];
  BCA_File *v = (BCA_File *)p->filePtr;
  unsigned int id = this->GetBodyModelID(ip & PLAYER_PARAM_CHAR_MASK, 0);
  dExtAnmModel_c *model = mModels.mBodyModels[id];
  /* Kept (#821 r93): the ROM materializes the compare twice. `return model->file == v;`
     and if/return forms are 0x54 of 0x60; a file-local int predicate on the compare,
     returned `!= 0`, matches, but no name in the tree or the ROM backs one. */
  int matches = (model->file == v);
  return matches ? 1 : 0;
}

void daPly_c::SetAnim(u32 animId, int flags, fx32 speed, u16 startFrame) {
    u32 capChar;
    SharedFilePtr *capFile;
    s32 texIdx;
    int character;
    u32 fileBase;
    int texFlags;
    dExtAnmModel_c *body;

    if (IsVsMode()) {
        if ((int)animId < PLAYER_ANIM_VS_FIRST || (int)animId >= PLAYER_ANIM_VS_END) {
            mStateFlags |= PLAYER_SF_ANIM_CHANGED;
            return;
        }
    }

    fileBase = animId << 2;
    if (fileBase != mCharFileBase) {
        gPlayerAnimFiles[mCharFileBase + (param1 & PLAYER_CHAR_INDEX_MASK)]->Release();
        dExtFrameCtrl_c::LoadFile(*gPlayerAnimFiles[fileBase + (param1 & PLAYER_CHAR_INDEX_MASK)]);

        body = mModels.mBodyModels[GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0)];
        body->file = 0;

        if ((mCapFlags & CAP_PHASE_MASK) == CAP_PHASE_FLICKER) {
            capChar = mHatCharacter;
            if (capChar == param1)
                capChar = mPrevCharacter;

            gPlayerAnimFiles[mCharFileBase + capChar]->Release();
            capFile = gPlayerAnimFiles[fileBase + capChar];
            dExtFrameCtrl_c::LoadFile(*capFile);
            mModels.mBodyModels[GetBodyModelID(capChar & PLAYER_PARAM_CHAR_MASK, 0)]->SetAnim(
                (BCA_File *)capFile->filePtr, flags, speed, startFrame);
            mCapTimer++;
        }
    }

    character = param1;
    texIdx = animId * 4;
    mModels.mBodyModels[GetBodyModelID(character & PLAYER_PARAM_CHAR_MASK, 0)]->SetAnim(
        (BCA_File *)gPlayerAnimFiles[(character & PLAYER_CHAR_INDEX_MASK) + animId * PLAYER_ANIM_FILES_PER_ANIM]->filePtr, flags, speed,
        startFrame);

    character = param1;
    if (texIdx >= 0x60) // texture sequence index is clamped to 0x60 (24 animations of 4 characters)
        texIdx = 0x60; // the clamp value
    texIdx += character & PLAYER_CHAR_INDEX_MASK;
    texFlags = PLAYER_ANIM_FLAG_LOOP;
    if ((texIdx >> 2) == 1)
        texFlags = PLAYER_ANIM_FLAG_ONCE;
    mModels.mTexSeqBody[character].SetFile(*(BTP_File *)gPlayerTexSeqFiles[texIdx]->filePtr,
                                           texFlags, FX32_ONE, 0);

    mCharFileBase = fileBase;
}

/* matched pure C — was HAND-ASM regperm floor; y-early preload cracks r4/r5 */
void daPly_c::UpdateYoshiTrail() {
    /* v is a Vector3: the ROM keeps all three components in registers, and
       the 0x10 frame it still reserves is v's stack home (Vector3 declares a
       destructor, so the object keeps an address it never uses). */
    int vel; int* dst; short s, cs; int ang; int r6, flags;
    Vector3 v;
    if (param1 != PLAYER_CHAR_YOSHI)
        return;
    dst = (int *)mTrailPos;
    if (dst == 0) return;
    vel = this->mHorzSpeed;
    ang = this->mAngle.y;
    {
        int idx = (unsigned short)(short)(ang + DEG(180)) >> 4;
        s = FX_SinCosTable_[idx * 2];
        cs = FX_SinCosTable_[idx * 2 + 1];
    }
    v.x = this->mPos.x;
    v.y = this->mPos.y;
    v.z = this->mPos.z;
    v.x = s * 0x78 + v.x; // the trail anchor sits 120 units behind Yoshi
    v.z = cs * 0x78 + v.z; // the trail anchor sits 120 units behind Yoshi
    r6 = vel >> 5;
    if (r6 > FX32_CONST(1)) r6 = FX32_CONST(1);
    if (r6 < 0) r6 = 0;
    {
        unsigned char f6de = mIsAirborne;
        int ip = (r6 + FX32_CONST(1)) >> 8;
        flags = ip & 0xff; // the low byte of the trail flags holds the speed scale
        if (f6de != 0)
            flags = (flags | YOSHI_TRAIL_FLAG_AIRBORNE) & 0xff; // mTrailFlags is a byte
        if (vel != 0)
            flags = (flags | YOSHI_TRAIL_FLAG_MOVING) & 0xff; // mTrailFlags is a byte
        dst[0] = v.x;
        dst[1] = v.y + FX32_CONST(12);
        dst[2] = v.z;
        *mTrailFlags = (unsigned char)flags;
    }
}

/* Scale speed by how far the stick is pushed, never below minSpeed.
 * gControllerInputsMag is the mag field (+8) of the active player's ControllerInput
 * record at gControllerInputs, read here through its own symbol.
 */
int daPly_c::ScaleByStickMag(int speed, int minSpeed) {
    extern struct Entry18 gControllerInputsMag[];
    speed = FX_MUL(speed, gControllerInputsMag[gActivePlayerSlot].val);
    if (speed < minSpeed)
        speed = minSpeed;
    return speed;
}

/* Scales a gravity value per character: unchanged while Mega, Yoshi x0.9, Luigi
 * a quarter. Its callers store the result in mVertAccel. */
int daPly_c::ScaleGravityByCharFactor(int value) {
    int character = param1;
    int isYoshi;
    if (mIsMega != 0)
        return value;
    isYoshi = (character == PLAYER_CHAR_YOSHI);
    if (isYoshi != 0)
        return value * 0x5a / 100; // Yoshi gets 90 percent of the gravity
    if (character == PLAYER_CHAR_LUIGI)
        value >>= 2;
    return value;
}

void daPly_c::SetVertSpeedByCharFactor(fx32 speed) {
    void *c = this;
    fx32 factor = sCharacterVertSpeedFactors[param1];
    this->mSpeed.y = FX_MUL(speed, factor);
}

fx32 daPly_c::ScaleByCharFactor(fx32 a) {
    int idx = param1 & PLAYER_PARAM_CHAR_MASK;
    fx32 t = sCharacterSpeedFactors[idx];
    return FX_MUL(a, t);
}

/* Add delta to *p and clamp it to [-limit, limit]. Does not read the player. */
void daPly_c::AddClamped(int *p, int delta, int limit) {
    int neg = -limit;
    *p = *p + delta;
    if (*p < neg) {
        *p = neg;
        return;
    }
    if (*p > limit) {
        *p = limit;
    }
}

/* Per-frame position update: runs ApplyCurrentFlow (unless no-control) and
 * ApplyFloorPathPush (on the floor or underwater), then UpdatePos(clsn) with the horizontal
 * speed scaled by the floor normal's y while on the floor. Called from Behavior. */
void daPly_c::UpdatePosWithSurfaceForces(dCc_c *clsn) {
    fx32 saved;
    unsigned char f = this->mIsNoControl;
    if (f == 0)
        this->ApplyCurrentFlow();
    if ((this->mClsnFlags & PLAYER_CLSN_GROUND) || this->mIsUnderwater)
        this->ApplyFloorPathPush(1);
    if (mClimbClsn != 0)
        return;
    saved = this->mHorzSpeed;
    if (this->mClsnFlags & PLAYER_CLSN_GROUND)
        this->mHorzSpeed = FX_MUL(saved, this->mFloorNormal.y);
    UpdatePos(clsn);
    this->mHorzSpeed = saved;
    ClampSwimHeight();
}

/* Surface type 18, tested from CheckGroundEvents: with fewer than 80 stars (or any character
 * but Mario) shifts the player and the camera (dCamera_c::Warp, whose only caller this is)
 * by the constant sEndlessStairsOffset, then re-probes the ground below. */
int daPly_c::LoopEndlessStairs() {
    extern dCamera_c *gCamera;
    Vector3 pos;
    Vector3 off;
    if (NumStars() < ENDLESS_STAIRS_STAR_COUNT || param1 != PLAYER_CHAR_MARIO) {
        VEC_Add(&mPos, &sEndlessStairsOffset, &mPos);
        off.x = sEndlessStairsOffset.x;
        off.y = sEndlessStairsOffset.y;
        off.z = sEndlessStairsOffset.z;
        gCamera->Warp(&off);
        dBgCh_Gnd rg;
        {
            int py = this->mPos.y;
            int pz = this->mPos.z;
            pos.x = this->mPos.x;
            pos.y = py + FX32_CONST(160);
            pos.z = pz;
        }
        rg.SetObjAndPos(pos, this);
        if (rg.DetectClsn()) {
            mGroundY = rg.clsnY;
        }
        return 1;
    }
    return 0;
}

int daPly_c::Heal(int amt) {

  int r = this->IsState(St_DeadHit);
  if(r) return r;
  r = this->IsState(St_DeadPit);
  if(r) return r;
  return GiveHealth(mPlayerNo, amt);
}

int daPly_c::GetHealth() {
  unsigned char i = mPlayerNo;
  return (signed char)(gPlayerHealth[i] >> 8);
}

int daPly_c::GetSlopeDecel(int decelCoef) {
    int factor;
    switch (GetFloorClass()) {
    case FLOOR_CLASS_VERY_SLIPPERY_A:
    case FLOOR_CLASS_VERY_SLIPPERY_B:
        factor = 0x199; // slope decel factor, very slippery floors
        break;
    case FLOOR_CLASS_SLIPPERY:
        factor = 0x599; // slope decel factor, slippery floors
        break;
    default:
    case FLOOR_CLASS_NORMAL:
        factor = FX32_CONST(1);
        break;
    case FLOOR_CLASS_GRIPPY_A:
    case FLOOR_CLASS_GRIPPY_B:
        factor = FX32_CONST(1);
        break;
    }
    return FX_MUL(decelCoef, factor);
}

/* While Mega on the walk anims 0x9e/0xa4, spawns the kPtclHeavyStep family at frames
 * 0xe/0x1c. Called from UpdateWalkAnim and St_MetalWaterGround_Main. */
void daPly_c::SpawnMegaFootstep() {
    int flag;
    int id;
    Vector3 out;
    Vector3 src;
    int target;
    int newId;
    int state;

    if (mIsMega == 0)
        return;

    flag = 0;
    if (this->IsAnim(PLAYER_ANIM_SU_WALK) || this->IsAnim(PLAYER_ANIM_SU_RUN)) {
        id = this->GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0);
        if (mModels.mBodyModels[id]->WillHitFrame(PLY_CRAWL_STEP_FRAME_A) ||
            mModels.mBodyModels[this->GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0)]->WillHitFrame(PLY_CRAWL_STEP_FRAME_B))
            flag = 1;
    }
    if (!flag)
        return;

    id = this->GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0);
    if (mModels.mBodyModels[id]->WillHitFrame(PLY_CRAWL_STEP_FRAME_B)) {
        src.x = FX32_CONST(64);
    } else {
        src.x = -FX32_CONST(64);
    }
    src.y = FX32_CONST(27);
    src.z = FX32_CONST(64);

    Vec3_RotateYAndTranslate(&out, &mPos, this->mAngle.y, &src);

    if (mIsInShallowWater != 0 || mIsUnderwater != 0) {
        Particle::System::NewSimple(kPtclHeavyStepWater, out.x, out.y, out.z);
    } else {
        Particle::System::NewSimple(kPtclHeavyStep, out.x, out.y, out.z);
    }

    Sound::PlayBank0(NCS_SE_PT_BIG_WALK, mCamSpacePos);

    if (mIsInShallowWater != 0 && mIsUnderwater == 0) {
        newId = Particle::System::NewCheckWaterRipple(mParticle1, kPtclHeavyStepRipple,
                                                      this->mPos.x, gWaterHeight, this->mPos.z, 0);
        mParticle1 = newId;
    }

    state = mGroundSoundType;
    target = -1;
    if (state != GROUND_SOUND_SNOW) {
        if (state != GROUND_SOUND_SAND) {
            if (state == GROUND_SOUND_FLOWER)
                target = kPtclMegaFootstepFlower;
        } else {
            target = kPtclMegaFootstepSand;
        }
    } else {
        target = kPtclMegaFootstepSnow;
    }

    if (target == -1)
        return;

    src.y = 0;
    Particle::System::NewSimple(target, out.x, out.y, out.z);
}

/* Starts kPtclCurrentFlow 0x2bc behind the player along the flow direction. Called from
 * ApplyCurrentFlow and TryEnterWindCarry. */
void daPly_c::SpawnCurrentFlowParticle(Vector3_16f v) {
    Vector3 pos(mPos.x - v.x * CURRENT_FLOW_PARTICLE_BACK_OFFSET, mPos.y - v.y * CURRENT_FLOW_PARTICLE_BACK_OFFSET, mPos.z - v.z * CURRENT_FLOW_PARTICLE_BACK_OFFSET);
    mParticle1 = Particle::System::New(mParticle1, kPtclCurrentFlow, pos.x, pos.y, pos.z, &v, 0);
}

void daPly_c::SpawnGroundDust() {
    if (mIsInShallowWater) return;
    if (gSubSoundID == NCS_BGM_MUGEN)
        return;
    if (mIsMega)
        Particle::MegaRunningSlidingDustAt(this->mPos.x, this->mPos.y, this->mPos.z);
    else
        Particle::RunningSlidingDustAt(this->mPos.x, this->mPos.y, this->mPos.z);
}

void daPly_c::PlaySlideSoundAndDust() {
    if (this->mHorzSpeed == 0) return;
    if (mIsAirborne != 0) return;
    if (mIsInShallowWater != 0) return;
    if (gSubSoundID == NCS_BGM_MUGEN)
        return;

    if (mIsMega != 0)
        Particle::MegaRunningSlidingDustAt(this->mPos.x, this->mPos.y, this->mPos.z);
    else
        Particle::RunningSlidingDustAt(this->mPos.x, this->mPos.y, this->mPos.z);

    mLoopingSoundHandle = Sound_KeepLoopingAtScaled(mLoopingSoundHandle, NCS_SEQARC_PLAYER, mGroundSoundType + NCS_SE_PL_SLIP_NOCODE,
                                        &mCamSpacePos, this->mHorzSpeed, 0);
}

/* Mega: spawns kPtclMegaGroundPuff, or its water variant, at the feet; otherwise calls
 * dActor_c::SpawnGroundPuffHere(0). Called from St_Land_Init, St_Hurt_Main, St_Thrown_Main and
 * St_PunchKick_Main. */
void daPly_c::SpawnMegaLandingPuff() {
    Vector3 v;
    if (gSubSoundID == NCS_BGM_MUGEN)
        return;
    if (mIsMega == 0) {
        SpawnGroundPuffHere(0);
        return;
    }
    v.x = this->mPos.x;
    v.y = this->mPos.y;
    v.z = this->mPos.z;
    if (mIsInShallowWater != 0) {
        v.y += FX32_CONST(25);
        Particle::System::NewSimple(kPtclMegaGroundPuffWater, v.x, v.y, v.z);
    } else {
        v.y += FX32_CONST(35);
        Particle::System::NewSimple(kPtclMegaGroundPuff, v.x, v.y, v.z);
    }
}

#define SIN(a) FX_SinCosTable_[((u16)(a) >> 4) * 2]
#define COS(a) FX_SinCosTable_[((u16)(a) >> 4) * 2 + 1]

/* daPly_c on a CLPS surface of type 0xb (a current/conveyor tile): the tile's
 * CLPS word names a two-node path whose direction is the push vector. Spawns the
 * flow particle (SpawnCurrentFlowParticle), keeps the surface loop sound alive, and
 * unless the player is metal, uncontrolled or in a blocked state, pushes the
 * player along the path: grounded states get a position nudge scaled by
 * sCurrentFlowScales[def->param], airborne states get their horizontal
 * velocity bent toward the path direction. Returns 1 when the push applied.
 * Called from UpdatePosWithSurfaceForces. */
int daPly_c::ApplyCurrentFlow() {
    s32 n;
    s32 i;
    u32 idx;
    s16 horz;
    s16 vert;
    s32 k;
    s32 scale;

    if (mSurfaceType != SURFACE_TYPE_CURRENT) return 0;
    if (mFloorPathID != CLPS_NO_PATH) {
        PathPtr path;
        Vector3_16f dir;
        Vector3 nodes[2];
        Vector3 vel;
        path.FromID(mFloorPathID);
        n = path.NumNodes();
        for (i = 0; i < n; i++) {
            path.GetNode(nodes[i], i);
        }
        idx = (u8)path.GetUnk004();
        if (idx >= CURRENT_FLOW_NUM_SPEEDS) idx = 1;
        horz = Vec3_HorzAngle(&nodes[0], &nodes[1]);
        vert = Vec3_VertAngle(&nodes[0], &nodes[1]);
        dir.y = SIN(vert);
        dir.x = FX_MUL(COS(vert), SIN(horz));
        dir.z = FX_MUL(COS(vert), COS(horz));
        SpawnCurrentFlowParticle(dir);
        mSurfaceSoundHandle = Sound::PlayLong(mSurfaceSoundHandle, NCS_SEQARC_SCENE, NCS_SE_SCL_BLOWUP_WIND, mCamSpacePos, 0);
        if (mIsMetal != 0 || mIsNoControl != 0 || IsFlying() != 0)
            return 0;
        if (mIsAirborne == 0) {
            if (this->IsState(St_Walk) || this->IsState(daPly_c::ST_WAIT) ||
                this->IsState(St_PunchKick) || this->IsState(St_TurnAround) ||
                this->IsState(St_Crawl) || this->IsState(St_Crouch) ||
                this->IsState(St_HoldLight) || this->IsState(St_CameraZoom)) {
                if (mHorzSpeed <= 0) {
                    k = FX32_CONST(8);
                } else {
                    scale = sCurrentFlowScales[idx];
                    k = FX_MUL(scale, mHorzSpeed);
                }
                mPos.x += FX_MUL(k, dir.x);
                mPos.z += FX_MUL(k, dir.z);
            }
        } else {
            if (this->IsState(St_Fall) || this->IsState(St_Cannon)) return 1;
            vel.x = FX_MUL(mHorzSpeed, SIN(mPrevAngle.y));
            vel.x += FX_MUL(dir.x, FX32_CONST(2.5));
            vel.z = FX_MUL(mHorzSpeed, COS(mPrevAngle.y));
            vel.z += FX_MUL(dir.z, FX32_CONST(2.5));
            mPrevAngle.y = cstd::atan2(vel.x, vel.z);
            mHorzSpeed = Vec3_HorzLen(&vel);
        }
        return 1;
    }
    return 0;
}

#undef SIN
#undef COS

int daPly_c::UpdateQuicksand() {
    int state = mSurfaceType;
    int inc;

    if (state == SURFACE_TYPE_LAVA) {
        if (mIsMetal != 0) state = SURFACE_TYPE_QUICKSAND_DEEP;
    }

    if (state < SURFACE_TYPE_QUICKSAND_SHALLOW || state > SURFACE_TYPE_QUICKSAND_SINK) {
        if (!this->IsState(St_DeadPit)) {
            mSinkDepth = 0;
        }
        return 0;
    }

    if (mIsAirborne != 0 || this->IsInAir() || mClimbClsn != 0 || mIsMega != 0 ||
        mIsNoControl != 0) {
        return 0;
    }

    mQuicksandRunFlags |= QUICKSAND_RUN_ON_SAND;

    if (IsRidingShell(this) || mQuicksandRunTimer != 0) {
        mSinkDepth = 0;
        return 0;
    }

    inc = FX32_CONST(0.25);
    if (this->IsState(daPly_c::ST_WAIT) || this->IsState(St_WaitQuicksand)) {
        inc = FX32_CONST(0.5);
    }

    if (this->IsState(St_Land)) {
        if (WasState(&St_JumpQuicksand) == 0) {
            mQuicksandJumpTimer = QUICKSAND_JUMP_TIMER_FRAMES;
        }
    }

    if (mSinkDepth < FX32_CONST(1.0625)) mSinkDepth = FX32_CONST(1.0625);

    switch (state) {
    case SURFACE_TYPE_QUICKSAND_SHALLOW:
        mSinkDepth += inc;
        if (mSinkDepth >= FX32_CONST(10)) mSinkDepth = FX32_CONST(10);
        break;
    case SURFACE_TYPE_QUICKSAND_MEDIUM:
        mSinkDepth += inc;
        if (mSinkDepth >= FX32_CONST(60)) mSinkDepth = FX32_CONST(60);
        break;
    case SURFACE_TYPE_QUICKSAND_DEEP:
        mSinkDepth += inc;
        if (mSinkDepth < FX32_CONST(160))
            break;
        /* fallthrough */
    case SURFACE_TYPE_QUICKSAND_SINK:
        Die(PLAYER_DEATH_QUICKSAND);
        return 1;
    default:
        mSinkDepth = 0;
        break;
    }
    return 0;
}

/* Any other floor that carries a path id: the same direction-from-path push as
 * ApplyCurrentFlow (speed class table sFloorPushSpeeds). Skipped for metal, for no-control
 * when p1 is set, for two states and on surface type 0xb. Called from
 * UpdatePosWithSurfaceForces and St_DeadPit_Main. */
int daPly_c::ApplyFloorPathPush(int p1) {
    typedef unsigned char u8;
    typedef unsigned short u16;
    typedef short s16;
    typedef unsigned int u32;
    typedef int s32;
    if (this->mIsMetal != 0 || (this->mIsNoControl != 0 && p1 != 0) || this->IsState(St_Shell) || this->IsState(St_DebugFly))
        return 0;

    if (this->mSurfaceType == SURFACE_TYPE_CURRENT)
        return 0;

    if (mFloorPathID != CLPS_NO_PATH) {
        s32 s;
        s32 iX, iY;
        s32 w;
        u32 idx;
        int numNodes;
        int i;
        int aH, aV;
        Vector3 nodes[3];
        PathPtr path;

        path.FromID(mFloorPathID);
        numNodes = path.NumNodes();

        for (i = 0; i < numNodes; i++) {
            path.GetNode(nodes[i], i);
        }

        idx = path.GetUnk004() & 0xff; // the path property selects the flow speed, a byte
        if (idx >= CURRENT_FLOW_NUM_SPEEDS)
            idx = 1;

        aH = Vec3_HorzAngle(&nodes[0], &nodes[1]);
        aV = Vec3_VertAngle(&nodes[0], &nodes[1]);

        iY = (u16)aV >> 4;
        iX = (u16)aH >> 4;

        w = sFloorPushSpeeds[idx] << 12;

        this->mPos.y += FX_MUL(w, FX_SinCosTable_[iY * 2]);
        s = FX_MUL(w, FX_SinCosTable_[iY * 2 + 1]);
        this->mPos.x += FX_MUL(s, FX_SinCosTable_[iX * 2]);
        this->mPos.z += FX_MUL(s, FX_SinCosTable_[iX * 2 + 1]);

        return 1;
    }

    return 0;
}

#undef AT

extern "C" {
extern daPly_c::State St_Crawl;
}

int daPly_c::GetFloorClass() {

    int r4 = this->mFloorClass;
    if (this->IsState(St_Crawl) && this->mFloorNormal.y > FX32_CONST(0.5)) {
        if (r4 == 0)
            r4 = FLOOR_CLASS_GRIPPY_B;
    }
    return r4;
}

void daPly_c::BeginSliding(u32 arg) {
    int buttSlide;

    if (this->IsState(St_ButtSlide)) return;
    if (this->IsState(St_StomachSlide)) return;

    buttSlide = 0;
    if (arg == SLIDE_BY_FACING) {
        if (AngleDiff(this->mFloorAngle, this->mAngle.y) < DEG(90))
            buttSlide = 1;
    } else {
        if (arg & 1)
            buttSlide = 1;
    }

    if (buttSlide) {
        this->ChangeState(St_ButtSlide);
    } else {
        this->ChangeState(St_StomachSlide);
        this->SetAnim(PLAYER_ANIM_SLPBK, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    }
}

int daPly_c::ShouldBeginSliding() {
    unsigned short aboveSlide = mStateFlags & PLAYER_SF_ON_SLIPPERY_FLOOR;
    if (aboveSlide) {
        if (mFloorClass == FLOOR_CLASS_VERY_SLIPPERY_B)
            return 1;
        if (this->mHorzSpeed < 0)
            return 1;
        if (IsFacingDownhill())
            return 1;
    }
    return 0;
}

int daPly_c::IsFacingDownhill() {
    return AngleDiff(mFloorAngle, this->mAngle.y) <= DEG(90);
}

int daPly_c::ApplySlopeAccel() {
    int horzLen;
    int angDiff;
    int sel;
    int slopeAccel;
    int speed;
    int accel;
    int ret;

    horzLen = Vec3_HorzLen(&mFloorNormal);
    angDiff = AngleDiff(mFloorAngle, this->mPrevAngle.y);

    if (mWalkTimer != 0) {
        if (mFloorClass == FLOOR_CLASS_NORMAL)
            return mFloorClass;
    }

    sel = GetFloorClass();
    ret = Slope_IsSteep(sel, mFloorNormal.y);
    if (ret == 0)
        return ret;

    sel = 0;
    if (!this->IsState(St_DeadHit))
        sel = GetFloorClass();
    if (this->IsState(St_Shell)) {
        if (sel == FLOOR_CLASS_VERY_SLIPPERY_A)
            sel = 0;
    }

    switch (sel) {
    case FLOOR_CLASS_VERY_SLIPPERY_A:
    case FLOOR_CLASS_VERY_SLIPPERY_B:
        slopeAccel = 0x54cc; // slope accel, very slippery floors
        break;
    case FLOOR_CLASS_SLIPPERY:
        slopeAccel = 0x2b33; // slope accel, slippery floors
        break;
    case FLOOR_CLASS_NORMAL:
    default:
        slopeAccel = 0x1b33; // slope accel, normal floors
        break;
    case FLOOR_CLASS_GRIPPY_A:
    case FLOOR_CLASS_GRIPPY_B:
        slopeAccel = 0;
        break;
    }

    speed = this->mHorzSpeed - FX32_CONST(19);
    if (speed < FX32_CONST(1.0))
        speed = FX32_CONST(1.0);
    if (speed >= FX32_CONST(1.5))
        speed = FX32_CONST(1.5);

    accel = FX_MUL(slopeAccel, speed);

    if (angDiff < DEG(90)) {
        int *p = &this->mHorzSpeed;
        int v = *p + FX_MUL(accel, horzLen);
        *p = v;
        return v;
    } else {
        int *p = &this->mHorzSpeed;
        int v = *p - FX_MUL(accel, horzLen);
        *p = v;
        return v;
    }
}

/* Called each frame by the slide states (St_SlideKick, St_ButtSlide, St_StomachSlide): when
 * the player is within 0xb4000 of the floor (0x28000 while sliding on the ground) snaps mPos.y
 * to mGroundY and reports success. */
int daPly_c::SnapToSlideGround() {
    if (mIsAirborne == 0)
        return 1;
    if (mSlideType != 0) {
        int d = this->mPos.y - mGroundY;
        if (d < FX32_CONST(180) && d >= 0) {
            this->mPos.y = mGroundY;
            return 1;
        }
    } else if (mIsSlidingOnGround != 0) {
        int d = this->mPos.y - mGroundY;
        if (d < FX32_CONST(40)) {
            this->mPos.y = mGroundY;
            return 1;
        }
    }
    return 0;
}

/* Ground slide: the floor's slope push plus stick steering. Returns 0 once the player is below
 * the stop speed on a floor that is not slippery. */
int daPly_c::UpdateSliding(int arg) {
    extern ControllerInput gControllerInputs[];
    Vector3 slide;
    Vector3 rayStart;
    Vector3 rayEnd;
    Vector3 vel;
    int a;
    int t;
    int b;
    int v;
    int spd;
    int r5v;
    int r4v;
    int ang;

    if (this->mIsAirborne != 0)
        return 0;
    if ((this->mFloorNormal.y | this->mHorzSpeed) == 0)
        return 0;

    a = 0;
    b = a;
    if (gControllerInputs[gActivePlayerSlot].mag >= FX32_CONST(0.125)) {
        s16 d = (s16)(this->mDesiredAngleY - this->mPrevAngle.y);
        int j = ((u16)d >> 4) * 2;
        a = FX_SinCosTable_[j + 1];
        b = FX_SinCosTable_[j];
    }

    t = Slope_GetSlideLossFactor(this->GetFloorClass());
    t = t + FX_MUL(gControllerInputs[gActivePlayerSlot].mag, FX_MUL(a, 0x52)); // sideways stick push added to the slide loss factor

    v = Slope_GetSlideAccel(this->GetFloorClass());
    {
        int j = ((u16)mPrevAngle.y >> 4) * 2;
        spd = this->mHorzSpeed;
        r5v = FX_MUL(spd, FX_SinCosTable_[j]);
        r4v = FX_MUL(spd, FX_SinCosTable_[j + 1]);
    }

    if (this->mSlideType != 0) {
        if (gControllerInputs[gActivePlayerSlot].touching != 0) {
            int m = (b < 0) ? -b : b;
            s16 s2;
            if (m < FX32_CONST(0.0625))
                b = 0;
            s2 = gControllerInputs[gActivePlayerSlot].mag;
            if (s2 < FX32_CONST(0.25))
                mAngleYSpeed = FX_MUL(b, 0x64); // turn rate while sliding, stick below 1/4
            else if (s2 < FX32_CONST(0.5))
                mAngleYSpeed = FX_MUL(b, 0xC8); // turn rate while sliding, stick below 1/2
            else if (s2 < FX32_CONST(0.75))
                mAngleYSpeed = FX_MUL(b, 0x190); // turn rate while sliding, stick below 3/4
            else
                mAngleYSpeed = FX_MUL(b, 0x300); // turn rate while sliding, stick over 3/4
        } else {
            mAngleYSpeed = FX_MUL(b, 0x220); // turn rate while sliding without the stick touched
        }
    } else {
        mAngleYSpeed = (int)((((long long)b << 8) + 0x800) >> 12); // b / 16, rounded
    }

    slide.x = FX_MUL(v, FX_SinCosTable_[((u16)mFloorAngle >> 4) * 2]);
    slide.z = FX_MUL(v, FX_SinCosTable_[((u16)mFloorAngle >> 4) * 2 + 1]);
    {
        int len = Vec3_HorzLen(&mFloorNormal);
        slide.x = FX_MUL(slide.x, len);
        slide.z = FX_MUL(slide.z, len);
    }

    if ((this->mClsnFlags & PLAYER_CLSN_WALL) != 0 && (u16)(this->mStateFlags & PLAYER_SF_ON_SLIPPERY_FLOOR) == 0 && this->mHorzSpeed <= FX32_CONST(16)) {
        int r6b = cstd::atan2(slide.x, slide.z);
        dBgCh_Lin ray;
        {
            int tz, ty, tx;
            int p5c = this->mPos.x;
            int p64 = this->mPos.z;
            int j = ((u16)r6b >> 4) * 2;
            int p60 = this->mPos.y;
            VecFx32 t;
            t.x = p5c;
            t.y = p60 + FX32_CONST(50);
            t.z = p64;
            rayStart.x = t.x;
            rayStart.y = t.y;
            rayStart.z = t.z;
            tx = FX_SinCosTable_[j] * 0x46 + this->mPos.x; // 70 units ahead
            tz = FX_SinCosTable_[j + 1] * 0x46 + this->mPos.z; // 70 units ahead
            ty = this->mPos.y + FX32_CONST(50);
            rayEnd.x = tx;
            rayEnd.y = ty;
            rayEnd.z = tz;
        }
        ray.SetObjAndLine(rayStart, rayEnd, this);
        if (ray.DetectClsn() != 0) {
            slide.x = 0;
            slide.z = 0;
        }
    }

    {
        int s1 = r5v + slide.x;
        int s2 = r4v + slide.z;
        int fx = FX_MUL(s1, t);
        int fz = FX_MUL(s2, t);
        vel.x = fx;
        vel.z = fz;
        ang = cstd::atan2(fx, fz);
    }
    this->mHorzSpeed = Vec3_HorzLen(&vel);
    if (this->mHorzSpeed > FX32_CONST(100))
        this->mHorzSpeed = FX32_CONST(100);
    this->mPrevAngle.y = (s16)(ang + this->mAngleYSpeed);
    {
        s16 cur = this->mPrevAngle.y;
        if (AngleDiff(cur, this->mAngle.y) >= DEG(90))
            cur = (s16)(this->mPrevAngle.y + DEG(180));
        ApproachAngle(&this->mAngle.y, cur, 8, DEG(90), 0x10); // turn 1/8 of the gap each frame, at most 90 degrees, at least 16 units
    }
    {
        int s = this->mHorzSpeed;
        if (s < 0)
            s = -s;
        if (s < arg) {
            if (Slope_IsSteep(this->GetFloorClass(), this->mFloorNormal.y) == 0) {
                this->mHorzSpeed = 0;
                return 0;
            }
            if (this->mSlideType != 0)
                this->mHorzSpeed = arg;
        }
    }
    return 1;
}

int daPly_c::FloorIsSlippery() {
    int t;
    int floorDist;
    if ((mClsnFlags & PLAYER_CLSN_GROUND) == 0)
        return 0;
    floorDist = mGroundY - this->mPos.y;
    if (floorDist < 0)
        floorDist = -floorDist;
    if (floorDist >= FX32_CONST(80))
        return 0;
    switch (GetFloorClass()) {
    case FLOOR_CLASS_VERY_SLIPPERY_A: t = 0xfc1; break; // floor normal.y at or below which a very slippery floor A is slippery
    case FLOOR_CLASS_VERY_SLIPPERY_B: t = 0xfff; break; // same threshold, very slippery floor B
    case FLOOR_CLASS_SLIPPERY: t = 0xf04; break; // same threshold, slippery floor
    default:
    case FLOOR_CLASS_NORMAL: t = 0xc9b; break; // same threshold, normal floor
    case FLOOR_CLASS_GRIPPY_A:
    case FLOOR_CLASS_GRIPPY_B: t = 0; break;
    }
    if (mFloorNormal.y <= t) {
        (this->mStateFlags) |= PLAYER_SF_ON_SLIPPERY_FLOOR;
        return 1;
    }
  return 0;
}

/* Sets mIsInShallowWater from the water surface height y, splashes (or the Mega ripple) when
 * that changes while airborne, and once the player is 0x64000 below the surface enters
 * St_Swim (St_MetalWaterGround for metal or Mega). Called from CheckGroundEvents. */
int daPly_c::CheckWaterEntry(int y) {
    int flag = (this->mIsInShallowWater != 0);

    this->mIsInShallowWater = 0;
    if (y == (int)PLY_NO_FLOOR_Y) return 0;

    if (this->mIsUnderwater != 0) flag = 1;
    if (y >= this->mPos.y + FX32_CONST(10)) {
        this->mIsInShallowWater = 1;
    }

    if (flag != (this->mIsInShallowWater != 0)) {
        if (this->mIsAirborne != 0) {
            if (this->mIsMega == 0) {
                Particle::System::NewSplash(this->mPos.x, y, this->mPos.z);
            } else {
                this->mParticle1 = Particle::System::NewCheckWaterRipple(
                    this->mParticle1, kPtclMegaSplash, this->mPos.x, gWaterHeight, this->mPos.z, 0);
            }
        }
    }

    if (((y - FX32_CONST(100)) >> 12) < (this->mPos.y >> 12))
        return 0;
    if (this->mSpeed.y > 0)
        return 0;

    if (this->mIsBalloon != 0 || (this->IsState(St_Cannon) && this->mStateStep < CANNON_STEP_SHOT) || this->mIsUnderwater != 0 || this->IsState(St_MetalWaterGround) || this->IsState(St_MetalWaterWater) || this->IsState(St_Teleport)) {
        return 0;
    }

    if (this->TryNoControlSplash()) return 1;

    this->mWalkTimer = WATER_ENTRY_WALK_TIMER_FRAMES;
    if (this->mIsMetal != 0 || this->mIsMega != 0) {
        this->ChangeState(St_MetalWaterGround);
    } else {
        this->ChangeState(St_Swim);
        this->mJumpComboTimer = SWIM_ENTRY_JUMP_COMBO_FRAMES;
    }

    SpawnWaterSplash();
    ApplyPendingHatCharacter();
    return 1;
}

/* The per-frame floor check, called from UpdateGroundCollision: death barrier, endless
 * stairs, race timer start and finish lines, lava burn, quicksand, CheckWaterEntry, ledge
 * grab behind and slippery floor, each able to change the state. */
int daPly_c::CheckGroundEvents() {
    int r;
    switch (this->mSurfaceType) {
    case SURFACE_TYPE_DEATH_PIT:

    case SURFACE_TYPE_SAFE_PIT:
        if ((r = this->CheckDeathBarrier()) != 0) {
            return r;
        }
        break;

    case SURFACE_TYPE_WIND:
        if ((r = TryEnterWindCarry()) != 0) {
            return r;
        }
        if ((r = this->CheckDeathBarrier()) != 0) {
            return r;
        }
        break;

    case SURFACE_TYPE_ENDLESS_STAIRS:
        if ((r = this->LoopEndlessStairs()) != 0) {
            return r;
        }
        break;

    case SURFACE_TYPE_RACE_START:
        if (gShowRaceTimer != 0) {
            break;
        }
        gRaceTimer.ResetTimer();
        gShowRaceTimer = 1;
        gRaceTimer.StartTimer();
        break;

    case SURFACE_TYPE_RACE_GOAL:
        if (gRaceTimer.mIsRunning == 0) {
            break;
        }
        gRaceTimer.StopTimer();
        {
            unsigned long long t = gRaceTimer.GetTime();
            if (((t << 6) / RACE_TIMER_CLOCK_HZ) > RACE_STAR_TIME_LIMIT_SECONDS) {
                break;
            }
        }
        {
            Vector3 pos(mPos.x, mPos.y + FX32_CONST(130), mPos.z);
            Spawn(daPly_ACTOR_STAR, 0x42, pos, 0, this->mAreaId, -1); // param of the race reward star
        }
        break;
    }

    if (gCurrentSublevel == SUBLEVEL_KOOPA2_BOSS) {
        if ((this->mPos.y) < (-FX32_CONST(1000))) {
            this->mPos.y = -FX32_CONST(1000);
            if ((r = this->TryEnterBurnLavaState()) != 0) {
                return r;
            }
        }
    }
    if (this->mMeshClsn.IsOnGround()) {
        if (this->mProbedSurfaceType == SURFACE_TYPE_LAVA) {
            int d = (this->mPos.y) - (this->mProbedGroundY);
            if (d < 0) {
                d = -d;
            }
            if (d < FX32_CONST(2)) {
                if ((r = this->TryEnterBurnLavaState()) != 0) {
                    return r;
                }
            }
        }
        if ((r = this->UpdateQuicksand()) != 0) {
            return r;
        }
    }
    if ((r = this->CheckWaterEntry(this->mWaterSurfaceY)) != 0) {
        return r;
    }
    if ((r = TryGrabLedgeBehind()) != 0) {
        return r;
    }
    return this->FloorIsSlippery();
}

/* In sublevels 0xc and 0x2e switches the sub sound by mGroundSoundType and sets
 * mGroundSubSoundActive. Called from UpdateGroundCollision. */
void daPly_c::UpdateGroundSubSound() {
    unsigned int a1, a2;
    int fx;
    if (gCurrentSublevel != SUBLEVEL_TERESA_HOUSE && gCurrentSublevel != SUBLEVEL_EX_L_MAP)
        return;
    switch (mGroundSoundType) {
    case GROUND_SOUND_SUBMUSIC_A:
        a1 = SUBMUSIC_A_MUSIC_VOLUME;
        a2 = SUBMUSIC_A_SUB_VOLUME;
        fx = (gSubVolume >> 12 > SUBMUSIC_A_SUB_VOLUME) ? FX32_CONST(8.7) : FX32_CONST(0.8198); // PlaySub fade rate: slow while the sub channel is already loud, fast otherwise
        mGroundSubSoundActive = 1;
        break;
    case GROUND_SOUND_SUBMUSIC_B:
        mGroundSubSoundActive = 1;
        a1 = 0;
        a2 = SOUND_VOLUME_MAX;
        fx = FX32_CONST(8.7); // PlaySub fade rate, as above
        break;
    default:
        fx = FX32_CONST(1.2698); // PlaySub fade rate when the sub music stops
        a1 = SOUND_VOLUME_MAX;
        a2 = 0;
        break;
    }
    if (mGroundSubSoundActive == 0)
        return;
    if (Sound::PlaySub(NCS_BGM_MERRY, a1, a2, fx, 0) == 0)
        return;
    if (mGroundSoundType == GROUND_SOUND_SUBMUSIC_A) return;
    if (mGroundSoundType != GROUND_SOUND_SUBMUSIC_B)
        mGroundSubSoundActive = 0;
}

/* While more than 0x64000 below mToxicSurfaceY, hurts the player on a timer and plays the
 * low-health warning loop at health 2 or less. Called from ProbeSurfaces. */
void daPly_c::UpdateToxicDamage() {
    typedef unsigned char u8;
    if (mIsMetal != 0) return;
    {
        int lim = mToxicSurfaceY;
        if (lim != (int)PLY_NO_FLOOR_Y && this->mPos.y < lim - FX32_CONST(100)) {
            if (!IsVulnerable())
                return;
            if (mIsAirborne != 0)
                return;
            if (this->GetHealth() <= LOW_HEALTH_ALARM_MAX)
                mSurfaceSoundHandle =
                    Sound::PlayLong(mSurfaceSoundHandle, NCS_SEQARC_SYSTEM, NCS_SE_SYS_ALARM_LV, mCamSpacePos, 0);
            if (mDamageTickTimer != 0) {
                mDamageTickTimer--;
                return;
            }
            {
                Vector3 v;
                v.x = this->mPos.x;
                v.y = this->mPos.y;
                v.z = this->mPos.z;
                if (!this->Hurt(v, 0, 0, 1, 0, 0))
                    return;
            }
            Sound::PlayCharVoice(mCharacter, NCS_SE_VO_DAMAGE_S, mCamSpacePos);
            if (TakeDamage(PLAYER_HEALTH_UNIT, 0) != 0 && this->GetHealth() == 0)
                Die(PLAYER_DEATH_TOXIC_GAS);
            mDamageTickTimer = TOXIC_DAMAGE_INTERVAL_FRAMES;
            return;
        }
    }
    mDamageTickTimer = 0;
}

/* Resets mProbedGroundY, mGroundY and mWaterSurfaceY, casts the ground probe from 0xa0000
 * above the player and the water and toxic probe from 0x12c000 above, then runs
 * UpdateToxicDamage. Called from UpdateGroundCollision and SnapToFloor. */
void daPly_c::ProbeSurfaces() {
    dBgCh_Gnd rg;
    Vector3 pos;
    int savedY;

    savedY = PLY_NO_FLOOR_Y;
    if (IsInNoControlKind(PLAYER_NOCTRL_ENTER_DOOR) || IsInNoControlKind(PLAYER_NOCTRL_ENTER_STAR_DOOR) || IsInNoControlKind(PLAYER_NOCTRL_UNLOCK_KEY_DOOR) || IsInNoControlKind(PLAYER_NOCTRL_UNLOCK_STAR_DOOR))
        savedY = mPos.y;
    mProbedGroundY = PLY_NO_FLOOR_Y;
    mGroundY = mProbedGroundY;
    mWaterSurfaceY = PLY_NO_FLOOR_Y;
    {
        int t = mPos.y + FX32_CONST(160);
        if (t >= mToxicSurfaceY)
            mToxicSurfaceY = PLY_NO_FLOOR_Y;
    }
    mProbedSurfaceType = 0;
    mSurfaceType = mProbedSurfaceType;
    mFloorClass = 0;
    {
        int z = mPos.z;
        int y = mPos.y + FX32_CONST(160);
        int x = mPos.x;
        pos.x = x;
        pos.y = y;
        pos.z = z;
    }
    rg.SetObjAndPos(pos, this);
    if (rg.DetectClsn()) {
        {
            dBgPi floor(rg);
            SetFloorSurfaceInfo(floor);
        }
        mProbedGroundY = rg.clsnY;
        mGroundY = mProbedGroundY;
        mProbedSurfaceType = mSurfaceType;
    }

    pos.y = mPos.y + FX32_CONST(300);
    rg.StartDetectingWater();
    rg.StartDetectingToxic();
    rg.StopDetectingOrdinary();
    rg.SetObjAndPos(pos, this);
    if (rg.DetectClsn()) {
        if (SurfaceInfo_TestFlag0x20((int *)&rg.surface) != 0) {
            mWaterSurfaceY = rg.clsnY;
            gWaterHeight = mWaterSurfaceY;
        }
        if (CLPS_IsToxic((int *)&rg.surface) != 0) {
            mToxicSurfaceY = rg.clsnY;
        }
    }

    mStateFlags &= ~PLAYER_SF_ON_SLIPPERY_FLOOR;
    mStateFlags &= ~0x10; // bit 0x10 of mStateFlags is cleared every frame here; nothing in this file sets it
    UpdateToxicDamage();

    if (savedY != (int)PLY_NO_FLOOR_Y)
        mGroundY = savedY;
}

void daPly_c::SetFloorSurfaceInfo(const dBgPi &hit) {
    Vector3 v;
    mFloorPathID = hit.surface.clps.GetPathID();
    mSurfaceType = hit.surface.clps.GetSurfaceType();
    mFloorCameraBehavior = hit.surface.clps.GetCameraBehavior();
    mFloorViewID = hit.surface.clps.GetViewID();
    mGroundSoundType = hit.surface.clps.GetSoundType();
    if (mFloorClass == FLOOR_CLASS_GRIPPY_A)
        return;
    mFloorClass = hit.surface.clps.GetFloorClass();
    hit.surface.CopyNormalTo(v);
    mFloorNormal.x = v.x;
    mFloorNormal.y = v.y;
    mFloorNormal.z = v.z;
    mFloorAngle = cstd::atan2(mFloorNormal.x, mFloorNormal.z);
}

/* Samples the ground 5 units ahead of and behind the player along mPrevAngle.y + angle and
 * returns the atan2 of the height difference over 0xa000. Called from TiltToFloor. */
int daPly_c::GetSlopeAngle(int angle) {
    Vector3 v1;
    Vector3 v2;
    int idx = (unsigned short)(short)(mPrevAngle.y + angle);
    int y1 = mPos.y;
    int y2 = y1;
    idx >>= 4;
    short dx = FX_SinCosTable_[idx * 2];
    short dy = FX_SinCosTable_[idx * 2 + 1];
    int ox = dx * 5; // probe 5 units ahead
    int oy = dy * 5; // probe 5 units ahead
    dBgCh_Gnd rg;
    {
        int z = mPos.z + oy;
        int y = mPos.y + FX32_CONST(100);
        int x = mPos.x + ox;
        v1.x = x;
        v1.y = y;
        v1.z = z;
    }
    rg.SetObjAndPos(v1, this);
    if (rg.DetectClsn()) y1 = rg.clsnY;
    {
        int z = mPos.z - oy;
        int x = mPos.x - ox;
        int y = mPos.y + FX32_CONST(100);
        v2.x = x;
        v2.y = y;
        v2.z = z;
    }
    rg.SetObjAndPos(v2, this);
    if (rg.DetectClsn()) y2 = rg.clsnY;
    {
        int r = cstd::atan2(y1 - y2, DEG(225));
        return r;
    }
}

/* On the ground, tilts mAngle.x/z to the floor normal through GetSlopeAngle, scaled by
 * speed when p1 is set. */
void daPly_c::TiltToFloor(int p1) {
    if (mIsAirborne != 0)
        return;
    if (mFloorNormal.y == 0)
        return;
    {
        int a = GetSlopeAngle(0);
        int idx = (unsigned short)a >> 4;
        int sinv = FX_SinCosTable_[idx * 2 + 1];
        int nx = mFloorNormal.x;
        int nz = mFloorNormal.z;
        Vector3 v;
        v.x = nx;
        v.y = sinv;
        v.z = nz;
        mAngle.x = GetPitchAlongHeading(&v, mAngle.y);
        mAngle.z = GetPitchAlongHeading(&v, (short)(mAngle.y - DEG(90)));
    }
    if (p1 == 0) return;
    {
        int r0v = ScaleByCharFactor(FX32_CONST(40));
        int divr = (mHorzSpeed << 12) / r0v;
        mAngle.x = (short)FX_MUL(mAngle.x, divr);
        mAngle.z = (short)FX_MUL(mAngle.z, divr);
    }
}

/* Casts a line dist ahead at the given height and returns 1 only for a vertical wall (normal
 * y 0). Called from TryEnterOnWall, TryEnterWallSlide, St_Jump_Init and St_Throw_Main. */
int daPly_c::IsWallAhead(int dist, int height) {
    int angle = (unsigned short)mAngle.y;
    dBgCh_Lin line;
    int k = angle >> 4;
    int cs = FX_SinCosTable_[k * 2];
    int sn = FX_SinCosTable_[k * 2 + 1];
    Vector3 v1(this->mPos.x, this->mPos.y + (height << 12), this->mPos.z);
    Vector3 v2(dist * cs + this->mPos.x, this->mPos.y + (height << 12), dist * sn + this->mPos.z);
    Vector3 nrm;
    line.SetObjAndLine(v1, v2, this);
    if (!line.DetectClsn()) {
        return 0;
    }
    line.surface.CopyNormalTo(nrm);
    if (nrm.y != 0) {
        return 0;
    }
    return 1;
}

/* On the ground, facing a wall within AngleDiff 0x4000, from St_Walk or St_OnWall: sets the
 * step from the angle and enters St_OnWall. Called from CheckWallHit. */
int daPly_c::TryEnterOnWall(int ang) {
    extern ControllerInput gControllerInputs[];
    int d;
    int a = ang;

    if (this->mIsAirborne != 0) return 0;
    if (this->ShouldBeginSliding() != 0) {
        this->BeginSliding(SLIDE_BY_FACING);
        return 0;
    }
    if (!this->IsState(St_Walk)) {
        if (!this->IsState(St_OnWall)) return 0;
    }
    if (this->IsWallAhead(0x50, 0x32) == 0) // wall probe: 80 units ahead, 50 units up
        return 0;

    a = (int)(a + DEG(180));
    d = AngleDiff(this->mDesiredAngleY, (s16)a);
    if (d < DEG(90)) {
        if (d < DEG(30)) {
            if (this->IsState(St_OnWall)) {
                if (this->mStateStep == ON_WALL_STEP_PUSH) return 0;
            }
            if (gControllerInputs[gActivePlayerSlot].mag == 0)
                return 0;
            this->mStateStep = ON_WALL_STEP_PUSH;
        } else {
            if (this->IsState(St_OnWall)) {
                if (this->mStateStep != ON_WALL_STEP_PUSH) return 0;
            }
            this->mStateStep = ON_WALL_STEP_SIDLE_LEFT;
            if ((s16)a == (s16)(this->mAngle.y + d)) {
                this->mStateStep = ON_WALL_STEP_SIDLE_RIGHT;
            }
        }
        mAngle.y = a;
        this->ChangeState(St_OnWall);
        return 1;
    }
    return 0;
}

/* Airborne and moving horizontally at 0x3000 or more without rising: Mario enters
 * St_WallSlide when a wall is ahead, other characters bounce back into St_Fall. Called from
 * CheckWallHit. */
int daPly_c::TryEnterWallSlide(int arg) {
    int a;
    int p;

    if ((u16)(this->mStateFlags & PLAYER_SF_NO_WALL_SLIDE) || !this->mIsAirborne || (this)->IsHangingFromCeiling() ||
        this->mIsMega || IsFlying() || this->mEatingPlayer || this->mIsUnderwater)
        return 0;

    if (AngleDiff(arg, this->mPrevAngle.y) < DEG(135))
        return 0;

    if (this->IsState(St_WaterJump) || mIsTakingDamage || this->mIsNoControl)
        return 0;

    if (this->mHorzSpeed < FX32_CONST(3))
        return 0;

    if (this->mSpeed.y > 0)
        return 0;

    a = arg + DEG(180);
    p = this->mPrevAngle.y;
    this->mAngleYSpeed = (s16)(p - (s16)(p - a) * 2);
    this->mAngle.y = (s16)a;
    this->mPrevAngle.y = this->mAngle.y;

    if (param1 == PLAYER_CHAR_MARIO) {
        if (this->IsWallAhead(0x3c, 0x78)) // wall probe: 60 units ahead, 120 units up
            this->ChangeState(St_WallSlide);
    } else {
        if (this->IsWallAhead(0x64, 0x96)) { // wall probe: 100 units ahead, 150 units up
            this->mHorzSpeed = -FX32_CONST(18);
            this->ChangeState(St_Fall);
        } else {
            this->mHorzSpeed = 0;
        }
    }
    return 1;
}

extern "C" {
/* Bounces the move angle off the wall (mirrored about the wall angle) and keeps 7/8 of the
 * speed, at least 4.0. */
int Player_ReflectOffWall(daPly_c *p, int x) {
    p->mPrevAngle.y = (short)((x << 1) - p->mPrevAngle.y + DEG(180));
    p->mHorzSpeed = FX_MUL(p->mHorzSpeed, FX32_CONST(0.875));
    if (p->mHorzSpeed < FX32_CONST(4))
        p->mHorzSpeed = FX32_CONST(4);
    return 1;
}
}

/* Flips the heading away from the wall, enters St_Hurt with no damage and spawns
 * kPtclWallBonk. Called from TryWallBonk, St_Shell_Main and St_Cannon_Main. */
void daPly_c::StartWallBonk(int dmg) {
    typedef int Fx12;
    Vector3 out;
    Vector3 offset;
    Vector3_16 vec;

    Sound::PlayBank0(NCS_SE_PT_WALL_HIT, mCamSpacePos);
    mAngle.y = mPrevAngle.y;
    mAngle.z = 0;
    mAngle.x = mAngle.z;
    mStateStep = 0;
    if (mIsAirborne) {
        mStateStep += 2; // an airborne wall hit starts at step 2
    }
    mAngle.y = (short)(dmg * 2 - mAngle.y);
    mPrevAngle.y = (short)(mAngle.y + DEG(180));
    mHorzSpeed = FX32_CONST(10);
    mStateStep |= 0x20; // bit 5 of the hurt step, on top of the airborne bit chosen above
    mHurtDamage = 0;
    this->ChangeState(St_Hurt);

    offset.x = 0;
    offset.y = FX32_CONST(50);
    offset.z = FX32_CONST(40);
    Vec3_RotateYAndTranslate(&out, &mPos, (short)(dmg + DEG(180)), &offset);

    {
        int idx = ((unsigned short)dmg >> 4);
        vec.x = FX_SinCosTable_[idx * 2];
        vec.z = FX_SinCosTable_[idx * 2 + 1];
        vec.y = 0;
        Particle::System::New(0, kPtclWallBonk, out.x, out.y, out.z, (const Vector3_16f *)(&vec),
                              0);
    }
    TakeDamage(0, 1);
}

/* Dive, stomach slide, butt slide, long jump, fly and cannon-launch states hitting a wall
 * above speed 0x10000 call StartWallBonk; on a slide-type 1 floor it reflects the heading
 * instead (Player_ReflectOffWall). Called from CheckWallHit. */
int daPly_c::TryWallBonk(int arg) {
    if (this->mSlideType == 1)
        return Player_ReflectOffWall(this, arg);

    if (this->mIsNoControl)
        return 0;

    if (this->IsState(St_Dive) || this->IsState(St_StomachSlide) ||
        this->IsState(St_ButtSlide) || this->IsState(St_LongJump) ||
        this->IsBeingShotOutOfCannon() || this->IsState(St_Fly)) {
        if (this->mHorzSpeed <= FX32_CONST(16))
            return 0;

        if (this->IsBeingShotOutOfCannon())
            ((BgChEvt *)&mMeshClsn)->NotifyWallHitByCannonBlastedChar(this);
    } else {
        return 0;
    }

    this->StartWallBonk(arg);
    return 1;
}

/* The wall-contact dispatcher: TryWallBonk, then TryEnterWallSlide, then TryEnterOnWall.
 * Called from UpdateMeshCollision. */
int daPly_c::CheckWallHit() {
    int ang;
    if (this->mIsUnderwater || this->mIsBalloon)
        return 0;
    if (this->mWallNormal.y)
        return 0;
    if (mClimbClsn || mIsTakingDamage)
        return 0;
    ang = cstd::atan2(this->mWallNormal.x, this->mWallNormal.z);
    if (AngleDiff(ang, this->mPrevAngle.y) < DEG(135))
        return 0;
    if (this->TryWallBonk(ang))
        return 1;
    if (IsHoldingObject(this) || IsRidingShell(this))
        return 0;
    if (this->TryEnterWallSlide(ang))
        return 1;
    return this->TryEnterOnWall(ang);
}

/* Casts a line between the two points and, when it hits a floor of class 1, moves the player
 * to the hit and sets mSnapToFloor. Called from SnapToFloor. */
int daPly_c::SnapToFloorAlongLine(Vector3 *p1, Vector3 *p2) {
    dBgCh_Lin line;
    line.SetObjAndLine(*p1, *p2, this);
    if (line.DetectClsn()) {
        if (line.surface.clps.GetFloorClass() == FLOOR_CLASS_GRIPPY_A) {
            ::Vector3 clsnPos = line.GetClsnPos();
            mPos.x = clsnPos.x;
            mPos.y = clsnPos.y;
            mPos.z = clsnPos.z;
            mSnapToFloor = 1;
            return 1;
        }
    }
    return 0;
}

/* Keeps the player glued to a class-1 floor as he walks over its edge: snaps within 0xc8000,
 * otherwise probes behind him with SnapToFloorAlongLine. Called from UpdateGroundCollision. */
int daPly_c::SnapToFloor() {
    Vector3 halfStep;
    Vector3 pos;
    u8 f70f;
    s32 p60;
    s32 d;
    s32 p644;
    s32 xx;
    s32 zz;
    int idx;

    f70f = mSnapToFloor;

    if (mGroundY == (s32)PLY_NO_FLOOR_Y) {
        if (f70f == 0)
            return 0;

        VEC_Subtract(&mPos, &mPreClsnPos, &halfStep);
        halfStep.x >>= 1;
        halfStep.y >>= 1;
        halfStep.z >>= 1;
        VEC_Add(&mPreClsnPos, &halfStep, &mPos);
        ProbeSurfaces();

        if (mGroundY == (s32)PLY_NO_FLOOR_Y)
            return 0;
    }

    if (mWaterSurfaceY != (s32)PLY_NO_FLOOR_Y)
        return 0;

    if (this->IsState(St_Walk) || this->IsState(St_TurnAround) || this->IsState(St_Shell) || (this->IsState(St_HoldLight) && (this->IsAnim(PLAYER_ANIM_CARRY_WAIT) | this->IsAnim(PLAYER_ANIM_N_CARRY_WAIT)) == 0) || this->IsState(St_Crouch) || this->IsState(St_Crawl) || this->IsState(St_BurnFire))
    {
        if (mFloorClass == FLOOR_CLASS_GRIPPY_A && mFloorNormal.y < 0xfff) { // the floor is not exactly flat (normal.y below 0xfff)
            p644 = mGroundY;
            p60 = this->mPos.y;
            d = p60 - p644;
            if (d < 0) d = -d;
            if (d < FX32_CONST(200)) {
                this->mPos.y = p644;
                mSnapToFloor = 1;
                return 1;
            }

            if (f70f == 0) {
                idx = (u16)(s16)(this->mPrevAngle.y + DEG(180)) >> 4;
                zz = FX_SinCosTable_[idx * 2 + 1] * 0x50 + this->mPos.z; // 80 units behind the previous heading
                xx = FX_SinCosTable_[idx * 2] * 0x50 + this->mPos.x; // 80 units behind the previous heading
                pos.x = xx;
                pos.y = p60;
                pos.z = zz;
                if (SnapToFloorAlongLine(&mPos, &pos))
                    return 1;
            }
        }

        if (f70f == 1) {
            d = this->mPos.y - mGroundY;
            if (d < 0) d = -d;
            if (d < FX32_CONST(200))
                this->mPos.y = mGroundY;
        }
    }

    mSnapToFloor = 0;
    return 0;
}

/* Runs the player's mMeshClsn (water detection, vanish-surface handling, floor results),
 * then TryGrabLedge and CheckWallHit. Called from UpdateGroundCollision. */
void daPly_c::UpdateMeshCollision(int arg1) {
    int ret;
    Vector3 v;
    Vector3 wn;
    dBgPi *fr;

    dBgCh_Actr_LatchGroundNormal(&mMeshClsn);
    mMeshClsn.StopDetectingWater();

    if (IsRidingShell(this) || mDetectWater || mIsBalloon)
        mMeshClsn.StartDetectingWater();

    mMeshClsn.StopIgnoringVanishSurfaces();

    if (mIsVanish)
        mMeshClsn.StartIgnoringVanishSurfaces();

    mMeshClsn.ClearFlag200();

    if (mIsMega)
        mMeshClsn.SetFlag200();

    mMeshClsn.StopIgnoringType14Walls();

    if (IsState(St_Crawl))
        mMeshClsn.StartIgnoringType14Walls();

    mMeshClsn.ClearFlag400();

    if (IsRidingShell(this))
        mMeshClsn.SetFlag400();

    mMeshClsn.ClearLimMovFlag();

    if (IsState(St_BurnLava) && mSpeed.y > 0)
        mMeshClsn.SetLimMovFlag();

    mMeshClsn.ClearFlag800();

    if (IsState(St_Squish))
        mMeshClsn.SetFlag800();

    dBgCh_Actr_UpdateExtraContinous_Veneer(&mMeshClsn);

    if (mIsMega)
        ((BgChEvt *)&mMeshClsn)->NotifyHitByMegaChar(this);

    if (mSpeed.y > FX32_CONST(30))
        mMeshClsn.ClearGroundFlag();

    if (mMeshClsn.IsOnGround())
        mClsnFlags |= PLAYER_CLSN_GROUND;

    if (mMeshClsn.IsOnWall())
        mClsnFlags |= PLAYER_CLSN_WALL;

    if (dBgCh_Actr_IsOnCeiling(&mMeshClsn))
        mClsnFlags |= PLAYER_CLSN_CEILING;

    if (mIsUnderwater == 0)
        mMeshClsn.SnapToGroundOnLanding();

    if (mClsnFlags & PLAYER_CLSN_GROUND) {
        fr = mMeshClsn.GetFloorResult();
        {
            dBgPi floor(*fr);
            SetFloorSurfaceInfo(floor);
        }

        mGroundY = mPos.y;
        ret = fr->surface.clps.GetFloorClass();

        if (mIsUnderwater == 0 && ret != 1) {
            fr->surface.CopyNormalTo(v);
            if (v.y != 0) {
                int t = FX_Div(FX_MUL(v.x, mSpeed.x) + FX_MUL(v.z, mSpeed.z), v.y);
                t = -(t + DEG(180));
                if (t < 0)
                    mSpeed.y = t;
            }
        }
        mIsAirborne = 0;
        mIsInAirState = 0;
    } else {
        if (mMeshClsn.TestLeftGroundFlag())
            mPeakY = mPos.y;
        mIsAirborne = 1;
        mLandSoundPlayed = 0;
        if (dBgCh_Actr_IsOnCeiling(&mMeshClsn) && mSpeed.y > 0)
            mSpeed.y = -FX32_ONE;
        CheckCeilingHit();
    }

    if (arg1 != 0) {
        mClsnFlags |= PLAYER_CLSN_GROUND;
        mIsAirborne = 0;
        mIsInAirState = 0;
    }

    if ((mClsnFlags & PLAYER_CLSN_WALL) == 0)
        return;

    mMeshClsn.GetWallResult()->surface.CopyNormalTo(wn);
    mWallNormal.x = wn.x;
    mWallNormal.y = wn.y;
    mWallNormal.z = wn.z;

    if (mIsUnderwater == 0) {
        mPos.x -= mWallNormal.x * 2;
        mPos.z -= mWallNormal.z * 2;
    }

    if (TryGrabLedge() != 0)
        return;
    if (CheckWallHit() != 0)
        return;
}

/* Luigi, not Mega: at run speed in St_Walk, or in St_Fall within 0x64000 of the
 * peak, arms mQuicksandRunTimer 30, which makes UpdateQuicksand skip sinking. */
void daPly_c::ArmQuicksandRunTimer() {
    if (param1 != PLAYER_CHAR_LUIGI)
        return;
    if (this->mIsMega != 0) return;
    unsigned char flags = mQuicksandRunFlags;
    if ((flags & QUICKSAND_RUN_ON_SAND) && !(flags & QUICKSAND_RUN_LATCHED)) {
        if (this->mHorzSpeed >= ScaleByCharFactor(FX32_CONST(40))) {
            if (this->IsState(St_Walk)) {
                mQuicksandRunTimer = QUICKSAND_RUN_TIMER_FRAMES;
            } else if (this->IsState(St_Fall) && this->mSpeed.y < 0 &&
                       (this->mPeakY - this->mPos.y) < FX32_CONST(100)) {
                mQuicksandRunTimer = QUICKSAND_RUN_TIMER_FRAMES;
            }
        }
        mQuicksandRunFlags = QUICKSAND_RUN_LATCHED;
    } else if (flags & QUICKSAND_RUN_LATCHED) {
        if (mMeshClsn.IsOnGround()) {
            int r = mMeshClsn.GetFloorResult()->surface.clps.GetSurfaceType();
            if (r >= SURFACE_TYPE_QUICKSAND_SHALLOW && r <= SURFACE_TYPE_QUICKSAND_SINK) return;
            mQuicksandRunFlags = 0;
            mQuicksandRunTimer = 0;
        } else {
            mQuicksandRunFlags = 0;
            mQuicksandRunTimer = 0;
        }
    }
}

/* Luigi, not Mega: arms mWaterRunTimer (0x3c or 0x1e) while he runs on a water
 * floor and latches mWaterRunLatch. */
void daPly_c::ArmWaterRunTimer() {
    Vector3 v;

    if (param1 != PLAYER_CHAR_LUIGI)
        return;
    if (mIsMega != 0)
        return;

    if (mWaterRunLatch == 0) {
        int limit;

        if (!mMeshClsn.IsOnGround())
            return;
        if (!SurfaceInfo_TestFlag0x20((int *)&mMeshClsn.GetFloorResult()->surface.clps))
            return;

        limit = ScaleByCharFactor(FX32_CONST(32));
        if (mHorzSpeed >= limit)
            mWaterRunTimer = WATER_RUN_TIMER_FAST_FRAMES;
        else
            mWaterRunTimer = WATER_RUN_TIMER_SLOW_FRAMES;
        mWaterRunLatch = 1;
        return;
    }

    if (mWaterRunTimer != 0) {
        // kept as separate ifs: combining the ground tests with || does not match
        if (!mMeshClsn.IsOnGround())
            goto clear_timer;
        if (!SurfaceInfo_TestFlag0x20((int *)&mMeshClsn.GetFloorResult()->surface.clps))
            goto clear_timer;

        mIsInShallowWater = 1;

        if (mWaterRunTimer == 0 || mHorzSpeed < FX32_CONST(1.0)) {
            mWaterRunTimer = 0;
            mPos.y += mModelOffsetY;
            if (mPos.y < mGroundY)
                mPos.y = mGroundY;
            return;
        }

        int limit2 = ScaleByCharFactor(FX32_CONST(40));

        if (mHorzSpeed < limit2) {
            if (mWaterRunTimer >= WATER_RUN_TIMER_SLOW_FRAMES)
                mWaterRunTimer = WATER_RUN_TIMER_SLOW_FRAMES;
        }

        mFloorNormal.z = 0;
        {
            int t = mFloorNormal.z;
            mFloorNormal.x = t;
            mFloorNormal.y = FX32_ONE;
        }

        {
            int yy = mPos.y;
            int zz = mPos.z;
            int xx = mPos.x;
            int yy2 = yy + FX32_CONST(100);
            v.x = xx;
            v.y = yy2;
            v.z = zz;
        }

        {
            dBgCh_Gnd rg;
            rg.SetObjAndPos(v, this);

            if (rg.DetectClsn() != 0) {
                mGroundY = rg.clsnY;
                if (mPos.y + mModelOffsetY < rg.clsnY)
                    mWaterRunTimer = 0;
            }
        }
        return;

    clear_timer:
        mWaterRunTimer = 0;
        return;
    }

    mDetectWater = 0;
    if (!mMeshClsn.IsOnGround())
        return;
    if (SurfaceInfo_TestFlag0x20((int *)&mMeshClsn.GetFloorResult()->surface.clps) != 0)
        return;
    if (mIsInShallowWater != 0)
        return;

    if (IsState(St_Walk)) {
        mWaterRunLatch = 0;
        mDetectWater = 1;
    }
    return;
}

/* The whole ground step: ProbeSurfaces, slide type, SnapToFloor, UpdateMeshCollision,
 * UpdateGroundSubSound, CheckGroundEvents, CheckFellOutOfWorld, TryEnterSquishState,
 * CheckHazardSurfaces and the two run timers. */
void daPly_c::UpdateGroundCollision() {
    ProbeSurfaces();
    mClsnFlags = 0;
    if (mSkipGroundUpdate != 0)
        return;
    mSlideType = 0;
    if (mFloorClass == FLOOR_CLASS_VERY_SLIPPERY_B)
        mSlideType = 1;
    if (SnapToFloor() == 0) {
        dBgCh_Actr_SetMaxNormalY(&mMeshClsn, FX32_CONST(1));
        UpdateMeshCollision(0);
    } else {
        dBgCh_Actr_SetMaxNormalY(&mMeshClsn, 0);
        UpdateMeshCollision(1);
    }
    UpdateGroundSubSound();
    CheckGroundEvents();
    CheckFellOutOfWorld();
    TryEnterSquishState();
    ((BgChEvt *)&mMeshClsn)->CheckHazardSurfaces(this);
    ArmWaterRunTimer();
    ArmQuicksandRunTimer();
}

void daPly_c::CheckWarpRequest() {
    unsigned char w = IsPlayerWarping(mPlayerNo);
    if (w == 0)
        return;
    if (!this->IsState(daPly_c::ST_WAIT)) {
        ClearPlayerWarp(mPlayerNo);
        return;
    }
  mTeleportId = w;
  unsigned short *p = &this->mStateFlags;
  *p |= PLAYER_SF_TELEPORT_REQUEST;
}

/* Warping is allowed from exactly two states. One of them is now spelt as the
 * static member it is -- daPly_c::ST_WAIT, which the compiler mangles for us --
 * instead of a hand-written extern. The other is
 * still reached by its ov002 address; it has no recovered name yet.
 *
 * The file's own `struct State;` stand-in is gone with it: IsState really
 * takes a daPly_c::State&, which is what its mangling says, and the local
 * forward declaration only ever existed to give the extern something to point
 * at.
 */
extern "C" {
extern daPly_c::State St_Teleport;
}

int daPly_c::CanWarp() {

    if (this->IsState(ST_WAIT) || this->IsState(St_Teleport))
        return 1;
    return 0;
}

int daPly_c::IsInAir() {
    if (mIsAirborne)
        return mIsInAirState != 0;
    return 0;
}

void daPly_c::PlayLandingSoundOnce() {
    if (this->mLandSoundPlayed)
        return;
    this->mLandSoundPlayed = 1;
    if (this->mIsMetal) {
        Sound::PlayBank0(NCS_SE_PT_METAL_LAND, mCamSpacePos);
        return;
    }
    if (this->mIsMega) {
        Sound::PlayBank0(NCS_SE_PT_BIG_LAND, mCamSpacePos);
        return;
    }
    Sound::PlayBank0(this->mGroundSoundType + NCS_SE_PT_LAND_NOCODE, mCamSpacePos);
}

/* The states of Super Mario 64's spline animation. The ends of a path
   take clamped variants of the B-spline basis. */
#define CURVE_BEGIN_1 1
#define CURVE_BEGIN_2 2
#define CURVE_MIDDLE 3
#define CURVE_END_1 4
#define CURVE_END_2 5

/* SM64's anim_spline_poll: blend the current four keyframes into out,
   advance, and return 1 once the path has run out. */
int daPly_c::AnimSplinePoll(int *out) {
    fx32 weights[SPLINE_NUM_CONTROL_POINTS];
    int i;
    int ret;
    EndingFlyPoint *row;

    ret = 0;
    out[0] = 0;
    out[1] = 0;
    out[2] = 0;
    SplineGetWeights(weights);

    row = &gJumboStarKeyframes[mSplineKeyframe];
    for (i = 0; i < SPLINE_NUM_CONTROL_POINTS; i++) {
        out[0] += weights[i] * row[i].x;
        out[1] += weights[i] * row[i].y;
        out[2] += weights[i] * row[i].z;
    }

    mSplineKeyframeFraction += (row[0].speed << 12) / SPLINE_SPEED_DIVISOR;
    if (mSplineKeyframeFraction >= FX32_CONST(1)) {
        mSplineKeyframe++;
        mSplineKeyframeFraction -= FX32_CONST(1);
        switch (mSplineState) {
        case CURVE_END_2:
            ret = 1;
            break;
        case CURVE_MIDDLE:
            if (gJumboStarKeyframes[mSplineKeyframe + 2].speed == 0) { // the path ends when the keyframe two ahead has speed 0
                mSplineState = CURVE_END_1;
            }
            break;
        default:
            mSplineState++;
            break;
        }
    }
    return ret;
}

/* SM64's anim_spline_init. The keyframes are always gJumboStarKeyframes. */
void daPly_c::AnimSplineInit() {
    mSplineKeyframe = 0;
    mSplineKeyframeFraction = 0;
    mSplineState = CURVE_BEGIN_1;
}

extern "C" {
static inline int FX(int a, int b) {
    return FX_MUL((a), (b));
}
}

/* SM64's spline_get_weights: the uniform cubic B-spline basis at
   mSplineKeyframeFraction, four weights for the four keyframes
   AnimSplinePoll blends; mSplineState picks the clamped-end variant. The
   caller passes a fx32[4]. */
void daPly_c::SplineGetWeights(fx32 *out) {
    int t = mSplineKeyframeFraction;
    int u = FX32_CONST(1) - t;
    int u2 = FX(u, u);
    int u3 = FX(u2, u);
    int t2 = FX(t, t);
    int t3 = FX(t2, t);

    switch (mSplineState) {
    case 0: break;
    case CURVE_BEGIN_1: {
        int a = FX(t, 0x3000); // cubic spline basis weight
        int b = FX(t3, 0x1c00); // cubic spline basis weight
        int c = FX(t2, 0x4800); // cubic spline basis weight
        out[0] = u3;
        out[1] = a + (b - c);
        out[2] = FX(t2, 0x1800) - FX(t3, 0xeaa); // cubic spline basis weight
        out[3] = FX(t3, 0x2aa); // cubic spline basis weight
        break;
    }
    case CURVE_BEGIN_2: {
        out[0] = FX(u3, 0x400); // cubic spline basis weight
        out[1] = FX(t, 0x400) + (FX(t3, 0x955) - FX(t2, 0x1400)) + 0x955; // cubic spline basis weight
        out[2] = FX(t, 0x800) + (FX(t2, 0x800) - FX(t3, 0x800)) + 0x2aa; // cubic spline basis weight
        out[3] = FX(t3, 0x2aa); // cubic spline basis weight
        break;
    }
    case CURVE_MIDDLE: {
        out[0] = FX(u3, 0x2aa); // cubic spline basis weight
        out[1] = FX(t3, 0x800) - t2 + 0xaaa; // cubic spline basis weight
        out[2] = FX(t, 0x800) + (FX(t2, 0x800) - FX(t3, 0x800)) + 0x2aa; // cubic spline basis weight
        out[3] = FX(t3, 0x2aa); // cubic spline basis weight
        break;
    }
    case CURVE_END_1: {
        out[0] = FX(u3, 0x2aa); // cubic spline basis weight
        out[1] = FX(u, 0x800) + (FX(u2, 0x800) - FX(u3, 0x800)) + 0x2aa; // cubic spline basis weight
        out[2] = FX(u, 0x400) + (FX(u3, 0x955) - FX(u2, 0x1400)) + 0x955; // cubic spline basis weight
        out[3] = FX(t3, 0x400); // cubic spline basis weight
        break;
    }
    case CURVE_END_2: {
        out[0] = FX(u3, 0x2aa); // cubic spline basis weight
        out[1] = FX(u2, 0x1800) - FX(u3, 0xeaa); // cubic spline basis weight
        out[2] = FX(u, 0x3000) + (FX(u3, 0x1c00) - FX(u2, 0x4800)); // cubic spline basis weight
        out[3] = t3;
        break;
    }
    }
}

/* Transforms body bone 8 by the offset and starts kPtclJumboStarFlyA/B there. Called from
 * JumboStarCutsceneFlying and JumboStarCutsceneTakingOff. */
void daPly_c::SpawnJumboStarFlyParticles(const Vector3 *offset) {
    unsigned int id = this->GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0);
    Matrix4x3 *bone = &mModels.mBodyModels[id]->data.transforms[PLY_BONE_SPINE];
    unsigned int id2 = this->GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0);
    Vector3 v;
    Vector3 s;
    MTX_MultVec43(&bone->t, &mModels.mBodyModels[id2]->mat4x3, &v);
    Vec3_MulScalar(&s, &v, FX32_CONST(8));
    v = s;
    Vec3_RotateYAndTranslate(&v, &v, this->mAngle.y, offset);
    mParticle1 = Particle::System::New(mParticle1, kPtclJumboStarFlyA, v.x, v.y, v.z, 0, 0);
    mParticle2 = Particle::System::New(mParticle2, kPtclJumboStarFlyB, v.x, v.y, v.z, 0, 0);
}

void daPly_c::JumboStarCutsceneFlying() {
    Vector3 startOffset, splinePos, delta, particleOffset;
    int hlen;
    int ang;
    unsigned char *p;

    startOffset.x = 0;
    startOffset.y = 0;
    startOffset.z = FX32_CONST(96);
    particleOffset.x = 0;
    particleOffset.y = 0;
    particleOffset.z = FX32_CONST(96);
    SpawnJumboStarFlyParticles(&particleOffset);
    splinePos.x = 0;
    splinePos.y = 0;
    splinePos.z = 0;
    switch (mStateWork) {
    case JUMBO_STAR_FLY_WORK_START:
        this->SetAnim(PLAYER_ANIM_ED_FLY, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
        mRootMotionMode = ROOT_MOTION_OFF;
        AnimSplineInit();
        mModelOffsetY = -FX32_CONST(32);
        p = &this->mStateWork;
        *p = *p + 1;
        /* fallthrough */
    case JUMBO_STAR_FLY_WORK_FOLLOW:
        if (AnimSplinePoll((int *)&splinePos) != 0) {
            p = &this->mStateWork;
            *p = *p + 1;
            return;
        }
        delta.x = splinePos.x - this->mPos.x;
        delta.y = splinePos.y - this->mPos.y;
        delta.z = splinePos.z - this->mPos.z;
        hlen = Vec3_HorzLen(&delta);
        ang = cstd::atan2(delta.x, delta.z);
        this->mPos.x = splinePos.x;
        this->mPos.y = splinePos.y;
        this->mPos.z = splinePos.z;
        if ((delta.x | delta.z) == 0) {
            this->mAngle.x = 0;
            this->mAngle.y = 0x7fff; // no horizontal motion: face one unit short of 180 degrees
            return;
        }
        this->mAngle.x = -cstd::atan2(delta.y, hlen);
        ApproachLinear2(this->mAngle.z, DEG(45), 0x10); // roll toward 45 degrees, 16 units a frame
        this->mAngle.y = ang;
        break;
    case JUMBO_STAR_FLY_WORK_DONE:
        break;
    }
}

#undef LA

int daPly_c::JumboStarCutsceneTakingOff() {
    unsigned int r5;
    int id;

    if (mStateWork == 0) {
        mAttachOffsetY = 0;
        id = this->GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0);
        if (mModels.mBodyModels[id]->WillHitFrame(0x5a)) { // frame of the dust puff and the jump voice
            Particle::RunningSlidingDustAt(this->mPos.x, this->mPos.y, this->mPos.z);
            Sound::PlayCharVoice(mCharacter, NCS_SE_VO_JUMP_S0, mCamSpacePos);
            mStateWork += 1;
        }
    } else {
        Vector3 startOffset, particleOffset;
        startOffset.x = 0;
        startOffset.y = 0;
        startOffset.z = 0;
        particleOffset.x = 0;
        particleOffset.y = 0;
        particleOffset.z = 0;
        SpawnJumboStarFlyParticles(&particleOffset);
        dExtFrameCtrl_c &anim = *mModels.mBodyModels[GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0)];
        r5 = (unsigned int)(anim.currFrame << 4) >> 0x10;
        if (r5 == JUMBO_STAR_DUST_FRAME_A || r5 == JUMBO_STAR_DUST_FRAME_B) {
            Particle::RunningSlidingDustAt(this->mPos.x, this->mPos.y, this->mPos.z);
        }
        switch (r5) {
        case JUMBO_STAR_VOICE_FRAME_A:
            Sound::PlayCharVoice(mCharacter, NCS_SE_VO_JUMP_M0, mCamSpacePos);
            break;
        case JUMBO_STAR_VOICE_FRAME_B:
            Sound::PlayCharVoice(mCharacter, NCS_SE_VO_JUMP_B0, mCamSpacePos);
            break;
        }
        mAttachOffsetY -= FX32_CONST(33);
        if (this->FinishedAnim()) {
            AdvanceCutsceneStep();
            return 1;
        }
    }

    this->mPos.x = 0;
    this->mPos.z = mAttachOffsetY;
    AdvanceAnims();
    return 0;
}

void daPly_c::JumboStarCutsceneFalling() {
  if (mStateWork == 0){
    mHasWings = 1;
    mPowerupTimer = WING_CAP_DURATION;
    this->mPrevAngle.y = -DEG(180);
    this->mAngle.y = this->mPrevAngle.y;
    this->mPos.z = 0;
    this->mPos.x = this->mPos.z;
    this->mHorzSpeed = 0;
    this->mVertAccel = -FX32_CONST(2);
    if (mIsAirborne == 0){
        this->SetAnim(PLAYER_ANIM_LAEND, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
        this->mStateWork += 1;
    }
  } else {
    if (this->FinishedAnim()){
        KuppaScript::StartEndingCutscene();
        AdvanceCutsceneStep();
        this->SetAnim(PLAYER_ANIM_ED_FLY_START, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
        mRootMotionMode = ROOT_MOTION_WITH_Y_LATCH;
        mSkipGroundUpdate = 1;
        mIsBodyClsnEnabled = 0;
        this->mSpeed.y = 0;
        this->mVertAccel = 0;
        this->mPos.y = FX32_CONST(350);
    }
  }
  AdvanceAnims();
}

void daPly_c::AdvanceCutsceneStep() {
    mStateStep = 0;
    mStateWork = mStateStep;
    (this->mStatePhase)++;
}

/* The per-tick handler for the ending flight,
 * dispatching on a phase counter to one of three workers.
 *
 * THE FALLTHROUGH IS DELIBERATE. Phase 1 runs its worker and, when that
 * returns non-zero, falls into phase 2's -- so the frame that finishes phase 1
 * also starts phase 2 rather than idling. Written as a `case 1:` with no
 * `break` on the non-zero path, which is what the ROM's branch structure does.
 *
 * St_EndingFly is Super Mario 64's ACT_JUMBO_STAR_CUTSCENE: the three
 * workers are the N64 decomp's jumbo_star_cutscene_falling, _taking_off and
 * _flying, and AdvanceCutsceneStep is its advance_cutscene_step. Their
 * bodies match statement for statement, in fixed point.
 */
int daPly_c::St_EndingFly_Main() {
    switch (mStatePhase) {
    case PHASE_JUMBO_STAR_CUTSCENE_FALLING:
        JumboStarCutsceneFalling();
        break;
    case 1:
        if (JumboStarCutsceneTakingOff() == 0)
            break;
    case PHASE_JUMBO_STAR_CUTSCENE_FLYING:
        JumboStarCutsceneFlying();
        break;
    }
    return 1;
}

int daPly_c::St_EndingFly_Init() {
    DisableInteraction();
    mIsControlDisabled = 1;
    mStatePhase = PHASE_JUMBO_STAR_CUTSCENE_FALLING;
    mStateWork = mStatePhase;
    this->SetAnim(PLAYER_ANIM_LAND, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    return 1;
}

void daPly_c::StartEndingFly() {
    this->ChangeState(St_EndingFly);
}

int daPly_c::St_OpeningWakeUp_Main() {
    switch (mStateStep) {
    case OPENING_STEP_SIT_DOWN:
        if (this->FinishedAnim()) {
            this->SetAnim(PLAYER_ANIM_Y_OP_SIT_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
            mStateStep += 1;
        }
        break;
    case OPENING_STEP_SITTING:
        break;
    case OPENING_STEP_STAND_UP:
        if (this->FinishedAnim()) {
            this->SetAnim(PLAYER_ANIM_Y_OP_STAND_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
            mStateStep += 1;
        }
        break;
    case OPENING_STEP_STANDING:
        break;
    }
    AdvanceAnims();
    return 1;
}

void daPly_c::StartWalk() {
    this->ChangeState(St_Walk);
}

/* The opening Lakitu (daC_Jugem_c) calls it at its frame 50: plays op_wait. */
int daPly_c::StartOpeningWait() {
    this->SetAnim(PLAYER_ANIM_OP_WAIT, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    mStateStep = OPENING_STEP_STAND_UP;
    return OPENING_STEP_STAND_UP; // the step it just set; the only caller ignores it
}

int daPly_c::St_OpeningWakeUp_Init() {
    mSleepStage = 0;
    this->SetAnim(PLAYER_ANIM_OP_GO, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    mStateStep = OPENING_STEP_SIT_DOWN;
    return 1;
}

extern "C" {
/* The opening Lakitu calls it at its frame 90: wakes the player (Yoshi's wake-up effect). */
void Player_WakeUpForOpening(daPly_c *player) {
    player->mStatePhase = 1;
    (player)->PlayYoshiWakeUpEffect();
}
}

void daPly_c::StartOpeningWakeUp() {
    this->ChangeState(St_OpeningWakeUp);
}

int daPly_c::St_Respawn_Main() {
    switch (mStateStep) {
    case RESPAWN_STEP_FALL: {
        u16 t = mStateTimer;
        if (t != 0) {
            if (t == 1) {
                mVertAccel = -FX32_CONST(4);
                if (mPlayerNo == gLocalPlayerId) {
                    OpenCircleWipe();
                    mStateWaitTimer = OPENING_WIPE_WAIT_FRAMES;
                }
            }
        } else {
            if (mIsAirborne == 0) {
                this->SetAnim(PLAYER_ANIM_LAEND, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
                mStateStep += 1;
            }
        }
        break;
    }
    case RESPAWN_STEP_LAND:
        if (this->FinishedAnim() != 0) {
            this->SetAnim(PLAYER_ANIM_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
            mStateStep += 1;
        }
        break;
    case RESPAWN_STEP_STAND:
        if (mStateWaitTimer == 0) {
            if (mPlayerNo == gLocalPlayerId) {
                ReleaseTransitionFaderIfIdle();
            }
            this->ChangeState(daPly_c::ST_WAIT);
        }
        break;
    }
    AdvanceAnims();
    return 1;
}

/* Restores the spawn point saved by daPly_c::InitResources, lifts the player
 * 0x3e8000 above it, re-seats the mesh collider at the new position, then
 * resets speed/angle state and starts the respawn animation.
 */

int daPly_c::St_Respawn_Init() {
    extern dCamera_c *gCamera;
    DisableInteraction();
    mPos = mSpawnPos;
    mPos.y += FX32_CONST(1000);
    dBgCh_Actr_SetActorPos(&mMeshClsn, &mPos);
    mPrevPos.x = mPos.x;
    mPrevPos.y = mPos.y;
    mPrevPos.z = mPos.z;
    mPrevAngle.y = mSpawnAngleY;
    mAngle.y = mPrevAngle.y;
    mIsBodyClsnEnabled = 1;
    mSkipGroundUpdate = 0;
    if (mPlayerNo == gLocalPlayerId) {
        gCamera->ResetCamera();
    }
    this->SetAnim(PLAYER_ANIM_LAND, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    mStateStep = RESPAWN_STEP_FALL;
    mPeakY = mPos.y;
    mHorzSpeed = 0;
    mSpeed.y = mHorzSpeed;
    mVertAccel = 0;
    mStateTimer = RESPAWN_TIMER_FRAMES;
    return 1;
}

int daPly_c::UpdateEvent() {
    extern dCamera_c *gCamera;
    extern int gNextActorUpdateMask;
    dCamera_c *p;

    if (mEventId == PLAYER_EVENT_NONE) {
        return 0;
    }

    p = gCamera;

    switch (mEventStep) {
    case PLAYER_EVENT_STEP_AIM_CAMERA:
        if (mEventId == PLAYER_EVENT_FIRST_CAP) {
            mEventStep++;
        } else {
            if (mEventId < PLAYER_EVENT_FIRST_LEVEL_EVENT) {
                p->SetLookTargetState(mPlayerNo, 0);
            } else {
                p->SetFlag_3();
            }
            mEventStep++;
            if (mEventId >= PLAYER_EVENT_FIRST_LEVEL_EVENT) {
                break;
            }
            return 0;
        }
    case PLAYER_EVENT_STEP_FREEZE:
        mFlags |= ACTOR_UPDATE_MASK_TALK;
        gNextActorUpdateMask |= ACTOR_UPDATE_MASK_TALK;
        mEventWait = PLAYER_EVENT_FREEZE_FRAMES;
        mEventStep++;
        break;
    case PLAYER_EVENT_STEP_OPEN_MESSAGE:
        if (mEventWait != 0) {
            mEventWait--;
            break;
        }
        Message::OpenMessage(sEventMessages[mEventId - 1]);
        if (mEventId == PLAYER_EVENT_FIRST_CAP) {
            mAttachedActor = SpawnSoundObj(FIRST_CAP_SOUND_OBJ_TYPE);
        }
        mEventStep++;
        break;
    case PLAYER_EVENT_STEP_WAIT_MESSAGE:
        if (gMsgBoxOpen != 0) {
            break;
        }
        mEventStep++;
        mFlags &= ~ACTOR_UPDATE_MASK_TALK;
        gNextActorUpdateMask &= ~ACTOR_UPDATE_MASK_TALK;
        if (mEventId >= PLAYER_EVENT_FIRST_LEVEL_EVENT) {
            p->mFlags &= ~CAMERA_FLAG_SCRIPT_HOLD;
        }
        p->SetDefaultState(mPlayerNo);
        if (mEventId == PLAYER_EVENT_FIRST_CAP) {
            daSoundObj_c *obj = (daSoundObj_c *)mAttachedActor;
            if (obj->mSoundID == FIRST_CAP_SOUND_ID) {
                obj->mCounterLimit = 0;
            }
        }
        break;
    case PLAYER_EVENT_STEP_WAIT_CAMERA:
        if (p->mFlags & CAMERA_FLAG_TALK_RESTORE) {
            break;
        }
        mEventId = PLAYER_EVENT_NONE;
        mEventStep = PLAYER_EVENT_STEP_AIM_CAMERA;
        mFlags &= ~ACTOR_UPDATE_MASK_TALK;
        gNextActorUpdateMask &= ~ACTOR_UPDATE_MASK_TALK;
        break;
    }

    UpdatePlayerMatrices();
    return 1;
}

void daPly_c::StartEvent(unsigned int idx) {
    if (IsVsMode())
        return;
    switch (idx) {
    case PLAYER_EVENT_WING_CAP:
        if (gSaveBlock.file.flags2 & FILE_FLAGS2_WING_CAP_EVENT_DONE)
            return;
        gSaveBlock.file.flags2 |= FILE_FLAGS2_WING_CAP_EVENT_DONE;
        break;
    case PLAYER_EVENT_BALLOON:
        if (gSaveBlock.file.flags2 & FILE_FLAGS2_BALLOON_EVENT_DONE)
            return;
        gSaveBlock.file.flags2 |= FILE_FLAGS2_BALLOON_EVENT_DONE;
        break;
    case PLAYER_EVENT_VANISH:
        if (gSaveBlock.file.flags2 & FILE_FLAGS2_VANISH_EVENT_DONE)
            return;
        gSaveBlock.file.flags2 |= FILE_FLAGS2_VANISH_EVENT_DONE;
        break;
    case PLAYER_EVENT_METAL:
        if (gSaveBlock.file.flags2 & FILE_FLAGS2_METAL_EVENT_DONE)
            return;
        gSaveBlock.file.flags2 |= FILE_FLAGS2_METAL_EVENT_DONE;
        break;
    case PLAYER_EVENT_FIRE:
        if (gSaveBlock.file.flags2 & FILE_FLAGS2_FIRE_EVENT_DONE)
            return;
        gSaveBlock.file.flags2 |= FILE_FLAGS2_FIRE_EVENT_DONE;
        break;
    case PLAYER_EVENT_FIRST_CAP:
        if (gSaveBlock.file.flags2 & FILE_FLAGS2_FIRST_CAP_EVENT_DONE)
            return;
        gSaveBlock.file.flags2 |= FILE_FLAGS2_FIRST_CAP_EVENT_DONE;
        break;
    case PLAYER_EVENT_NONE:
        break;
    }
    mEventId = (unsigned char)idx;
    mEventStep = PLAYER_EVENT_STEP_AIM_CAMERA;
}

/* First-entry events of a level. Nothing outside VS before the intro is done, nothing once a
 * star of this level is collected; otherwise by sublevel it shows the one-time message LEVEL_ENTRY_EVENT_MESSAGE
 * (with the Kuppa message BGM) or runs StartEvent(7..12). Returns 1 only when the message was
 * shown. Callers: FinishLevelEnter and the level-enter fly step. */
int daPly_c::TryStartLevelEntryEvent() {
    extern void PlayBank3SoundAtPosition(unsigned int id, const Vector3 *v);
    Vector3 pos;
    int state;
    int r4val;

    r4val = -1;
    if (!IsVsMode() &&
        ((gSaveBlock.file.flags2 & FILE_FLAGS2_INTRO_DONE) == 0 || IsCastleFallCutsceneRunning()))
        return 0;

    if (SaveData::CountStarsCollectedInLevel(SublevelToLevel(gCurrentSublevel)) != 0) {
        return 0;
    }

    state = gCurrentSublevel;

    switch (state) {
    case SUBLEVEL_CASTLE_1F:
        if ((gSaveBlock.file.flags2 & FILE_FLAGS2_CASTLE_1F_INTRO_DONE) == 0) {
            gSaveBlock.file.flags2 |= FILE_FLAGS2_CASTLE_1F_INTRO_DONE;
            /* First entry constructs it: guard, three stores, ~Vector3() registration. */
            static Vector3 sLevelIntroOff(0, FX32_CONST(150), FX32_CONST(100));
            Vec3_RotateYAndTranslate(&pos, &mPos, this->mAngle.y, &sLevelIntroOff);
            this->ShowMessage(*this, LEVEL_ENTRY_EVENT_MESSAGE, &pos, TALK_AFTER_FADE_MUSIC, TALK_CAMERA_FLAG_3);
            daDoor_c::StartKuppaMsgBgm(KUPPA_MSG_BGM_FRAMES);
            daDoor_c::UpdateKuppaMsgBgm();
            PlayBank3SoundAtPosition(NCS_SE_SCT_KPP_MESSAGE_MUTE, &mCamSpacePos);
            mPlayMusicAfterTalk = 1;
            return 1;
        }
        break;
    case SUBLEVEL_BOMBHEI_MAP:
        r4val = PLAYER_EVENT_BOMBHEI_MAP;
        break;
    case SUBLEVEL_BATTAN_KING_MAP:
        r4val = PLAYER_EVENT_BATTAN_KING_MAP;
        break;
    case SUBLEVEL_SNOW_MT:
        if (gCurrentEntranceId == 0) {
            r4val = PLAYER_EVENT_SNOW_MT;
        }
        break;
    case SUBLEVEL_FIRE_LAND:
        if (gCurrentEntranceId == 0) {
            r4val = PLAYER_EVENT_FIRE_LAND;
        }
        break;
    case SUBLEVEL_KOOPA1_MAP:
        if (gCurrentEntranceId == 0) {
            r4val = PLAYER_EVENT_KOOPA1_MAP;
            Sound_PlayBank2_2D(NCS_SE_SYS_KUPPA_LAUGH);
        }
        break;
    case SUBLEVEL_HABATAKE:
        if (gSaveBlock.file.flags1 & FILE_FLAGS1_QUESTION_SWITCH_PRESSED) {
            return 0;
        }
        r4val = PLAYER_EVENT_HABATAKE;
        break;
    }

    if (r4val == -1) {
        return 0;
    }

    this->SetAnim(PLAYER_ANIM_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
    StartEvent(r4val & 0xff); // event ids are bytes
    return 0;
}

/* Leaving the talk state: clear the "in conversation" bit (0x800000) on the
 * actor being talked to, on the player, and on the global at gNextActorUpdateMask;
 * clear bit 3 on gCamera+0x154; and restore music layer 1 if this state
 * had overridden it.
 *
 * mTalkActor is the actor being talked to; the bit lives in its dActor_c
 * mFlags. The field is typed fBase_c * (StartTalk's argument type), so the
 * bit is cleared through a cast, the same way daPly_c::St_Talk_Main reaches it.
 */

int daPly_c::St_Talk_Cleanup() {
    extern u32 gNextActorUpdateMask;
    extern dCamera_c *gCamera;
    dActor_c *p = (dActor_c *)mTalkActor;
    if (p) {
        p->mFlags &= ~ACTOR_UPDATE_MASK_TALK;
        mTalkActor = 0;
    }
    mFlags &= ~ACTOR_UPDATE_MASK_TALK;
    gNextActorUpdateMask &= ~ACTOR_UPDATE_MASK_TALK;
    gCamera->mFlags &= ~CAMERA_FLAG_SCRIPT_HOLD;
    if (mPlayMusicAfterTalk) {
        Sound::LoadAndSetMusic_Layer1(NCS_BGM_SHIRO);
        mPlayMusicAfterTalk = 0;
    }
    return 1;
}

/* St_Talk_Main's turn toward mStateTarget: eases the head pitch (mAngleYSpeed into mHeadRot[0],
 * mHeadRotMode 3) to the target's vertical angle and mAngle.y to its horizontal angle; returns 1
 * once both have arrived. */
int daPly_c::TurnTowardStateTarget() {
    Vector3 vec;
    int r, a;
    fx32 y;
    vec.x = this->mPos.x;
    y = this->mPos.y;
    vec.y = y;
    vec.z = this->mPos.z;
    vec.y = y + FX32_CONST(100);
    mHeadRot[0] = 0;
    mHeadRot[1] = 0;
    r = ApproachLinear2(mAngleYSpeed, (short)(-Vec3_VertAngle(&mStateTarget, &vec)), DEG(2.8125));
    mHeadRot[0] = mAngleYSpeed;
    a = ApproachAngle(&this->mAngle.y, (short)(Vec3_HorzAngle(&mStateTarget, &vec) + DEG(180)), 4, // turn 1/4 of the gap, at most 22.5 degrees, at least 2.8 degrees
                      DEG(22.5), DEG(2.8125));
    mHeadRotMode = HEAD_ROT_SET_SWIZZLED;
    if (r != 0 && a == 0)
        return 1;
    return 0;
}

int daPly_c::St_Talk_Main() {
    extern int gNextActorUpdateMask;
    extern dCamera_c *gCamera;
    if (mRestoreMusicVolume != 0) {
        if (Sound::ChangeMusicVolume(SOUND_VOLUME_MAX, 0x7222) != 0) // ramp rate back to full volume (fx32)
            mRestoreMusicVolume = 0;
    }

    if (mNoCtrlKind == 0) {
        dActor_c *p = (dActor_c *)mTalkActor;
        if (p != 0)
            p->mFlags |= ACTOR_UPDATE_MASK_TALK;
        mFlags |= ACTOR_UPDATE_MASK_TALK;
        gNextActorUpdateMask |= ACTOR_UPDATE_MASK_TALK;
        mNoCtrlKind = 1;
    }

    switch (mStateStep) {
    case PLAYER_TALK_STEP_TURN:
        if (mStateWork != 0)
            TurnTowardStateTarget();
        break;
    case PLAYER_TALK_STEP_OPEN_MESSAGE:
        if (!this->IsAnim(PLAYER_ANIM_CRAWL_START)) {
            if (!TurnTowardStateTarget())
                break;
        }
        mStateStep = PLAYER_TALK_STEP_READ;
        if (mStateWork == 0)
            Message::OpenObjectMessage(mAttachOffsetY);
        else
            Message::OpenMessage((short)mAttachOffsetY);
        {
            dCamera_c *cam = gCamera;
            switch ((mStateArg >> TALK_ARG_CAMERA_SHIFT) & TALK_ARG_FIELD_MASK) {
            case TALK_CAMERA_LOOK_TARGET:
                cam->SetLookTargetState(mPlayerNo, &mStateTarget);
                break;
            case TALK_CAMERA_TALK:
                cam->SetTalkState(mPlayerNo);
                break;
            }
        }
        break;
    case PLAYER_TALK_STEP_READ:
        if (gMsgBoxOpen != 0)
            break;
        switch (mStateArg & TALK_ARG_FIELD_MASK) {
        case TALK_AFTER_END:
            mStateStep = PLAYER_TALK_STEP_END;
            break;
        case TALK_AFTER_HELD_BY_ACTOR:
            mStateStep = PLAYER_TALK_STEP_HELD_BY_ACTOR;
            break;
        case TALK_AFTER_FADE_MUSIC:
            mStateStep = PLAYER_TALK_STEP_FADE_MUSIC;
            break;
        }
        break;
    case PLAYER_TALK_STEP_FADE_MUSIC:
        if (daDoor_c::FadeOutKuppaMsgBgm() != 0)
            mStateStep = PLAYER_TALK_STEP_END;
        break;
    case PLAYER_TALK_STEP_END:
    case PLAYER_TALK_STEP_END_DELAYED:
        if (ApproachLinear2(mHeadRot[0], 0, DEG(2.8125)) != 0) {
            if (mStateStep != PLAYER_TALK_STEP_END_DELAYED)
                mStateStep = PLAYER_TALK_STEP_RELEASE;
            else
                mStateStep = PLAYER_TALK_STEP_RELEASE_DELAYED;
            mStateWork = 0;
            mPrevAngle.y = mAngle.y;
            dCamera_c *cam = gCamera;
            cam->SetDefaultState(mPlayerNo);
            cam->mFlags &= ~CAMERA_FLAG_SCRIPT_HOLD;
            mHeadRotMode = HEAD_ROT_EASE_BACK;
        }
        break;
    case PLAYER_TALK_STEP_RELEASE_DELAYED:
        if (mStateWaitTimer != 0)
            break;
    case PLAYER_TALK_STEP_RELEASE:
        if ((gCamera->mFlags & CAMERA_FLAG_TALK_RESTORE) != 0)
            break;
        if (mIsOpeningBigDoor != 0) {
            mNoCtrlKind = PLAYER_NOCTRL_WAIT_FOR_BIG_DOOR;
            this->ChangeState(St_NoControl);
            mStateStep = PLAYER_NOCTRL_STEP_WAIT_FOR_BIG_DOOR;
        } else if (this->IsAnim(PLAYER_ANIM_CRAWL_START)) {
            this->ChangeState(St_Crawl);
        } else {
            this->ChangeState(St_Walk);
        }
        break;
    }

    AdvanceAnims();
    return 1;
}

int daPly_c::St_Talk_Init() {
    mIsControlDisabled = 1;
    DisableInteraction();
    this->SetAnim(PLAYER_ANIM_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
    mAngleYSpeed = 0;
    mHorzSpeed = 0;
    mNoCtrlKind = 0;
    mSpeed.y = 0;
    mVertAccel = mSpeed.y;
    mSkipGroundUpdate = 1;
    mIsBodyClsnEnabled = 0;
    mPos = mPreClsnPos;
    mStateWork = 0;
    mIsOpeningBigDoor = 0;
    return 1;
}

/* Starts a message. Already talking is success only at sub-step 0 or 3;
 * otherwise a short list of states may be interrupted, plus the no-control
 * state for all but a handful of mNoCtrlKind values. The last two parameters
 * are unsigned char -- the ROM reads all three of their uses with ldrb, and
 * the symbol was corrected from jj to hh two commits ago.
 */

int daPly_c::ShowMessage2(fBase_c &actor_, unsigned int msg, const Vector3 *pos, unsigned char d,
                          unsigned char e) {
    extern dCamera_c *gCamera;
    fBase_c *actor = &actor_;
    int r7;

    if (IsState(St_Talk)) {
        u8 sub = mStateStep;
        if (!(sub == PLAYER_TALK_STEP_TURN || sub == PLAYER_TALK_STEP_HELD_BY_ACTOR))
            return 0;
    } else {
        r7 = 0;
        if (IsState(St_Walk) || IsState(St_HoldLight) ||
            IsState(St_OnWall) || IsState(daPly_c::ST_WAIT) ||
            IsState(St_Land) || IsState(St_Crouch) ||
            IsState(St_Crawl)) {
            r7 = 1;
        }

        if (IsState(St_NoControl)) {
            u8 v = mNoCtrlKind;
            if (!(v == PLAYER_NOCTRL_STAR_EXIT || v == PLAYER_NOCTRL_STAR_STAY ||
                  v == PLAYER_NOCTRL_KEY_EXIT || v == PLAYER_NOCTRL_COLLECT ||
                  v == PLAYER_NOCTRL_MEGA_GROW)) {
                if (v != PLAYER_NOCTRL_CHANGE_CAP)
                    r7 = 1;
            }
        }

        if (!r7)
            return 0;

        this->ChangeState(*&St_Talk);
        mTalkActor = actor;
    }
    mStateWork = 0;
    mStateArg = d & TALK_ARG_FIELD_MASK;
    *(&mStateArg) |= (e & TALK_ARG_FIELD_MASK) << TALK_ARG_CAMERA_SHIFT;

    /* First entry constructs it: guard, three stores, ~Vector3() registration. */
    static Vector3 sTalkOff(0, FX32_CONST(100), FX32_CONST(100));

    Vec3_RotateYAndTranslate(&mStateTarget, &mPos, mAngle.y, &sTalkOff);

    if (pos) {
        mStateTarget = *pos;
    }

    mHorzSpeed = 0;
    mStateStep = 1;
    mAttachOffsetY = msg;

    if (e == TALK_CAMERA_FLAG_3) {
        gCamera->SetFlag_3();
    }

    return 1;
}

/* Thin wrapper: forwards to ShowMessage2 and, if that took, clears mStateWork
 * to 1.
 *
 * The last two parameters are unsigned char. That is what the ROM does -- both
 * are read with ldrb -- and now what the symbol says, since the preceding
 * commit corrected it from jj to hh. While it said jj this function could not
 * be a real method at all: the compiler mangles FROM the declared types.
 */
int daPly_c::ShowMessage(fBase_c &a_, unsigned int b, const Vector3 *v, unsigned char d_,
                         unsigned char e_) {
    if (this->ShowMessage2(a_, b, v, d_, e_)) {
        mStateWork = 1;
        return 1;
    }
    return 0;
}

extern "C" {
extern daPly_c::State St_Talk;
}

int daPly_c::HasFinishedTalking() {

    if (this->IsState(St_Talk) && mStateStep == PLAYER_TALK_STEP_HELD_BY_ACTOR) {
        mStateStep = PLAYER_TALK_STEP_END;
        return 1;
    }
    return 0;
}

extern "C" {
extern daPly_c::State St_Talk;
}

/* Before a race (daRNk_c, daPgRcer_c): a player held in St_Talk waits `delay` frames, then
 * leaves. */
int daPly_c::ReleaseFromTalk(unsigned short x) {

    if (this->IsState(St_Talk) && mStateStep == PLAYER_TALK_STEP_HELD_BY_ACTOR) {
        mStateWaitTimer = x;
        mStateStep = PLAYER_TALK_STEP_END_DELAYED;
        return 1;
    }
    return 0;
}

/* Entering conversation. Already talking to this actor with mStateStep 0 is
 * success; talking to anything else is refusal. Otherwise only a short list of
 * states may start a conversation, and when b_ is false the player must also
 * be pressing a button and be walking slowly, crouching or waiting.
 *
 * The third parameter is bool -- the ROM name ends in `b`, and a real method
 * is mangled FROM the declared types.
 */

int daPly_c::StartTalk(fBase_c &actor_, bool b_) {
    extern u8 gControllerInputsPressed[];
    fBase_c *actor = &actor_;
    if (IsState(St_Talk)) {
        if (actor == mTalkActor && mStateStep == PLAYER_TALK_STEP_TURN)
            return 1;
        return 0;
    }

    if (!(IsState(St_Walk) || IsState(daPly_c::ST_WAIT) ||
          IsState(St_Crouch) || IsState(St_Crawl) ||
          IsState(St_HoldLight) || IsState(St_Land) ||
          IsState(St_GroundPound) || IsState(St_OnWall)))
        return 0;

    if (b_ == 0) {
        if (((gControllerInputs[gActivePlayerSlot].pressed) & (PLAYER_INPUT_ATTACK | PLAYER_INPUT_JUMP)) &&
            ((IsState(St_Walk) && mHorzSpeed < FX32_CONST(8)) ||
             IsState(St_OnWall) || IsState(daPly_c::ST_WAIT))) {
            mStateStep = PLAYER_TALK_STEP_TURN;
            ChangeState(St_Talk);
            mTalkActor = actor;
            return 1;
        }
    } else {
        if (IsState(St_Land) || IsState(St_GroundPound)) {
            this->mStateFlags |= PLAYER_SF_TALK_PENDING;
            return 0;
        }

        mStateStep = PLAYER_TALK_STEP_TURN;
        ChangeState(St_Talk);
        mTalkActor = actor;
        return PLAYER_TALK_STATE_READING;
    }
    return PLAYER_TALK_STATE_TURNING;
}

/* While in St_Talk at step 0, stores the look-at target *st in mStateTarget and sets
 * mStateWork 1. Called from daTrs_c, which passes its own mPos with x negated and y raised
 * by 0xc8000, and from daHanachan_c, which passes mSegmentPos[0] raised by 0x8c000. */
int daPly_c::SetTalkLookTarget(Vector3 *st) {
    if (!this->IsState(St_Talk))
        return 0;
    if (this->mStateStep != PLAYER_TALK_STEP_TURN)
        return 0;
    this->mStateTarget = *st;
    this->mStateWork = 1;
    return 1;
}

/* The cancel check St_Walk, ST_WAIT, St_HoldLight and St_OnWall call first; empty in retail. */
int daPly_c::TryUnusedCancel() {
    return 0;
}

extern "C" {
extern daPly_c::State St_Talk;
}

int daPly_c::GetTalkState() {

    if (!this->IsState(St_Talk))
        return -1;
    unsigned char v = mStateStep;
    if (v == PLAYER_TALK_STEP_TURN)
        return PLAYER_TALK_STATE_TURNING;
    if (v == PLAYER_TALK_STEP_HELD_BY_ACTOR)
        return PLAYER_TALK_STATE_HELD_BY_ACTOR;
    if (v == PLAYER_TALK_STEP_END_DELAYED || v == PLAYER_TALK_STEP_RELEASE_DELAYED)
        return PLAYER_TALK_STATE_ENDING;
    return PLAYER_TALK_STATE_READING;
}

int daPly_c::St_StuckInGround_Main() {
    extern ControllerInput gControllerInputs[];
    switch (mStateWork) {
    case STUCK_WORK_STRUGGLE:
        if (this->FinishedAnim()) {
            this->SetAnim(sStuckInGroundWaitAnims[mStateStep], PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
            mStateWork++;
            return 1;
        }
        break;
    case STUCK_WORK_WAIT:
        if (this->FinishedAnim() == 0) {
            if ((gControllerInputs[gActivePlayerSlot].pressed & PLAYER_INPUT_JUMP) == 0)
                break;
        }
        this->SetAnim(sStuckInGroundEndAnims[mStateStep], PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
        mStateWork++;
        break;
    case STUCK_WORK_POP_OUT: {
        dExtAnmModel_c *anim = mModels.mBodyModels[this->GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0)];
        if (anim->WillHitFrame(sStuckInGroundPopOutFrames[mStateStep])) {
            SpawnStuckInGroundParticles();
            Sound::PlayBank0(NCS_SE_PT_OUT_OF_GROUND, mCamSpacePos);
        }
    }
        if (this->FinishedAnim()) {
            mAngle.y = mPrevAngle.y;
            this->ChangeState(St_Walk);
        }
        break;
    }

    AdvanceAnims();
    return 1;
}

/* Dust burst of St_StuckInGround, 0x14000 above the feet: mStateArg 0 and 1 pick the 0xdb/0xdc
 * and 0xd8/0xd9 effect pairs, anything else kPtclStuckInGround. */
void daPly_c::SpawnStuckInGroundParticles() {
    Vector3 v;
    v.x = this->mPos.x;
    v.y = this->mPos.y;
    v.z = this->mPos.z;
    v.y = this->mPos.y + FX32_CONST(20);
    unsigned char b = mStateArg;
    if (b == 0) {
        Particle::System::NewSimple(kPtclStuckInGroundDustA, v.x, v.y, v.z);
        Particle::System::NewSimple(kPtclStuckInGroundDustB, v.x, v.y, v.z);
        return;
    }
    if (b == 1) {
        Particle::System::NewSimple(kPtclStuckInGroundDustC, v.x, v.y, v.z);
        Particle::System::NewSimple(kPtclStuckInGroundDustD, v.x, v.y, v.z);
        return;
    }
    Particle::System::NewSimple(kPtclStuckInGround, v.x, v.y, v.z);
}

int daPly_c::St_StuckInGround_Init() {
    DisableInteraction();
    ReleaseHeldActor();
    unsigned char idx = mStateStep;
    this->SetAnim(sStuckInGroundStartAnims[idx], PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    Sound::PlayBank0(mGroundSoundType + NCS_SE_PT_SINK_NOCODE, mCamSpacePos);
    SpawnStuckInGroundParticles();
    mSpeed.y = 0;
    mHorzSpeed = 0;
    mStateWork = 0;
    return 1;
}

int daPly_c::St_BowserEarthquake_Main() {
    if (mStateStep == 0) {
        ApproachLinear(mHorzSpeed, 0, FX32_CONST(1.5));
        if (this->FinishedAnim()) {
            this->ChangeState(St_Walk);
        }
    } else {
        int t = mStateTimer;
        int m = t % 16;
        int idx = (unsigned short)(short)(m << 12) >> 4;

        mHorzSpeed = 0;

        int radius = FX32_CONST(4) + ((FX32_CONST(6) - ((t << 12) / 8)) << 3); // ring radius: 4.0 plus 8 times (6.0 minus a stepped fraction of the timer)

        mSpeed.y = 0;

        int sinVal = FX_SinCosTable_[idx * 2];

        if (sinVal >= 0) {
            mPos.y = mGroundY + FX_MUL(radius, sinVal);
        } else {
            mPos.y = mGroundY - FX_MUL(radius, sinVal);
        }

        if (mStateTimer == 0) {
            this->ChangeState(St_Walk);
        }
    }

    AdvanceAnims();
    return 1;
}

int daPly_c::St_BowserEarthquake_Init() {
    if (mStateStep == 0) {
        this->SetAnim(PLAYER_ANIM_SDOWN, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    } else {
        this->SetAnim(PLAYER_ANIM_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
        mStateTimer = BOWSER_QUAKE_WAIT_FRAMES;
    }
    return 1;
}

/* Called from Bowser's landing (daKpa_c::BowserLand) with arg set when Bowser is 850 or more
 * units away. A vulnerable player at arg 0 takes 0x300 damage and, if TakeDamage returns
 * nonzero, enters St_DeadHit; every other case enters St_BowserEarthquake. */
int daPly_c::HitByBowserLanding(unsigned char arg) {
    if (this->IsVulnerable() == 0)
        return 0;
    this->mStateStep = arg;
    if (this->mStateStep == 0 && this->TakeDamage(3 * PLAYER_HEALTH_UNIT, 1) != 0) { // the Bowser landing takes 3 wedges
        this->ChangeState(St_DeadHit);
        return 1;
    }
    this->ChangeState(St_BowserEarthquake);
    return 1;
}

/* The death state, per frame; mStateStep is Die's kind. Most kinds play
 * their animation and call KillPlayer once when it ends: knocked down (2)
 * and toxic gas (5) stop on the ground first, drowning (7, 8) sinks
 * slowly, and quicksand (3) sinks with a looping sound until 0xb4 deep.
 * Shock (4) waits out its 100-frame timer; being eaten (6) rides 0x64 in
 * front of the eater, turns invisible for the last 30 frames, then dies the
 * same way. Kind 1 in battle mode respawns after the wait timer; elsewhere
 * Init's HitDeathPlane has already handled it.
 */
int daPly_c::St_DeadPit_Main() {
    switch (mStateStep) {
    case 0:
        break;
    case PLAYER_DEATH_FELL_OUT: {
        if (IsVsMode()) {
            if (mStateWaitTimer == 0) {
                this->ChangeState(St_Respawn);
                return 1;
            }
        }
        return 1;
    }
    case PLAYER_DEATH_KNOCKED_DOWN:
    case PLAYER_DEATH_TOXIC_GAS:
        if (mIsAirborne == 0) {
            mHorzSpeed = 0;
            mSpeed.y = 0;
        }
        if (mStateWork == 0) {
            if (this->FinishedAnim() != 0) {
                mStateWork = 1;
                KillPlayer();
            }
        }
        break;
    case PLAYER_DEATH_QUICKSAND: {
        ApplyFloorPathPush(0);
        u32 snd = Sound::PlayLong(mLoopingSoundHandle, 0, NCS_SE_PL_SANDSINK, mCamSpacePos, 0);
        int *p = &mSinkDepth;
        mLoopingSoundHandle = snd;
        *p += FX32_CONST(5);
        if (mStateWork == 0) {
            if (mSinkDepth >= FX32_CONST(180)) {
                mStateWork = 1;
                KillPlayer();
            } else {
                *p += FX32_CONST(2);
                if (mStateArg == 0) {
                    if (mSinkDepth >= 0x64) { // the voice plays as soon as the depth passes 0x64 (a small raw fx32 value)
                        Sound::PlayCharVoice(mCharacter, NCS_SE_VO_ARIJIGOKU, mCamSpacePos);
                        mStateArg = 1;
                    }
                }
            }
        }
        break;
    }
    case PLAYER_DEATH_EATEN: {
        Vector3 src;
        src.x = 0;
        src.y = -FX32_CONST(30);
        src.z = FX32_CONST(100);
        dActor_c *q = mAttachedActor;
        s16 angle = q->mAngle.y;
        Vec3_RotateYAndTranslate(&mPos, &q->mPos, angle, &src);
        if (mStateTimer < DEATH_EATEN_INVISIBLE_FRAMES) {
            mOpacity = 0;
        }
    }
    /* fallthrough */
    case PLAYER_DEATH_ELECTROCUTED:
        if (mStateTimer == 1) {
            KillPlayer();
            mOpacity = 0;
        }
        break;
    case PLAYER_DEATH_OUT_OF_AIR:
    case PLAYER_DEATH_DROWNED:
        FloatToWaterSurface();
        if (mStateWork == 0) {
            if (this->FinishedAnim() != 0) {
                mStateWork = 1;
                KillPlayer();
                mIsUnderwater = 1;
            }
        }
        break;
    case PLAYER_DEATH_WHIRLPOOL:
        break;
    }

    AdvanceAnims();
    return 1;
}

int daPly_c::St_DeadPit_Init() {
    ReleaseHeldActor();
    if (mObjInMouth != 0) {
        if (IsPlayerActor(mObjInMouth)) {
            ((daPly_c *)mObjInMouth)->BeSpitOut();
            mStateFlags &= ~PLAYER_SF_MOUTHFUL;
            mObjInMouth->mEatingPlayer = 0;
        }
        mUseAltBodyModel = 0;
        mObjInMouth->mFlags |= ACTOR_FLAG_SPAT_OUT;
        mObjInMouth->mFlags &= ~MFLAG_YOSHI_MOUTH_B;
        mObjInMouth->mFlags &= ~MFLAG_YOSHI_MOUTH_A;
        mObjInMouth = 0;
    }
    DisableInteraction();
    {
        int t = 0;
        mIsBodyClsnEnabled = t;
        mStateWork = t;
        switch (mStateStep) {
        case 0:
            break;
        case PLAYER_DEATH_FELL_OUT:
            if (gGameMode == GAME_MODE_VS)
                t = 1;
            if (t == 0) {
                int a = HIT_DEATH_PLANE_DEATH;
                if (mSurfaceType == SURFACE_TYPE_SAFE_PIT) a = HIT_DEATH_PLANE_NONE;
                HitDeathPlane(a);
            } else {
                if (mPlayerNo == gLocalPlayerId)
                    CloseCircleWipe();
                mStateWaitTimer = DEATH_VS_RESPAWN_WAIT_FRAMES;
            }
            mSkipGroundUpdate = 1;
            break;
        case PLAYER_DEATH_KNOCKED_DOWN:
            this->SetAnim(PLAYER_ANIM_FALL_DIE, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, t);
            mSpeed.y = FX32_CONST(10);
            mHorzSpeed >>= 1;
            mIsAirborne = 1;
            mLandSoundPlayed = 0;
            Sound::PlayCharVoice(mCharacter, NCS_SE_VO_DOWN, mCamSpacePos);
            break;
        case PLAYER_DEATH_QUICKSAND:
            this->SetAnim(PLAYER_ANIM_FALL_SAND, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, t);
            mSpeed.y = 0;
            mHorzSpeed = 0;
            mStateArg = 0;
            break;
        case PLAYER_DEATH_ELECTROCUTED:
            this->SetAnim(PLAYER_ANIM_E_DOWN, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, t);
            mStateTimer = DEATH_SHOCK_FRAMES;
            mSpeed.y = 0;
            mHorzSpeed = 0;
            Sound::PlayCharVoice(mCharacter, NCS_SE_VO_DOWN, mCamSpacePos);
            break;
        case PLAYER_DEATH_TOXIC_GAS:
            this->SetAnim(PLAYER_ANIM_GAS_DIE, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, t);
            mSpeed.y = 0;
            mHorzSpeed = 0;
            Sound::PlayCharVoice(mCharacter, NCS_SE_VO_DOWN, mCamSpacePos);
            break;
        case PLAYER_DEATH_EATEN:
            mStateTimer = DEATH_EATEN_FRAMES;
            mSpeed.y = t;
            mHorzSpeed = t;
            mVertAccel = t;
            break;
        case PLAYER_DEATH_OUT_OF_AIR:
            this->SetAnim(PLAYER_ANIM_DROWN_DIE, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, t);
            mVertAccel = 0;
            mTerminalVelocity = -FX32_CONST(1.5);
            mSpeed.y = 0;
            mHorzSpeed = 0;
            Sound::PlayCharVoice(mCharacter, NCS_SE_VO_DROWN, mCamSpacePos);
            break;
        case PLAYER_DEATH_DROWNED:
            this->SetAnim(PLAYER_ANIM_SWIM_DIE, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, t);
            mVertAccel = 0;
            mTerminalVelocity = -FX32_CONST(1.5);
            break;
        case PLAYER_DEATH_WHIRLPOOL:
            Sound::PlayCharVoice(mCharacter, NCS_SE_VO_UZUSHIO, mCamSpacePos);
            break;
        }
    }
    return 1;
}

/* Caught in a whirlpool: death kind 9. */
void daPly_c::EnterWhirlpool() {
    ((this))->Die(PLAYER_DEATH_WHIRLPOOL);
}

/* Swallowed by Bubba: death kind 6, with Bubba kept as the attached actor. */
int daPly_c::EatenByBubba(dActor_c *bubba) {
    if (Die(PLAYER_DEATH_EATEN)) {
        mAttachedActor = bubba;
        return 1;
    }
    return 0;
}

int daPly_c::CheckDeathBarrier() {
    u16 *p;
    if (this->mPos.y - mGroundY >= FX32_CONST(256))
        return 0;
    p = &this->mStateFlags;
    *p |= PLAYER_SF_RELEASE_NO_CONTROL;
    return Die(PLAYER_DEATH_FELL_OUT);
}

extern "C" {
extern daPly_c::State St_DeadPit;
extern daPly_c::State St_InYoshiMouth;
}

void daPly_c::CheckFellOutOfWorld() {
    void *c = this;

    if (this->IsState(St_DeadPit)) {
        if (this->mStateStep == PLAYER_DEATH_FELL_OUT)
            return;
    }
    if (this->mPos.y >= -FX32_CONST(30000))
        return;
    if (this->IsState(St_InYoshiMouth))
        return;
    (this->mStateFlags) |= PLAYER_SF_RELEASE_NO_CONTROL;
    this->Die(PLAYER_DEATH_FELL_OUT);
}

extern "C" {
extern daPly_c::State St_DeadPit;
}

/* Every death goes through here: the kind becomes the death state's
 * mStateStep, which St_DeadPit_Init and St_DeadPit_Main switch on.
 *   1  fell out of the level (a death plane, or below the world)
 *   2  knocked down by a burn or a fatal fall, landing on the back
 *   3  sank into quicksand
 *   4  electrocuted
 *   5  suffocated in toxic gas (mToxicSurfaceY)
 *   6  eaten by Bubba (EatenByBubba, from d_a_bakubaku.cpp)
 *   7  ran out of air
 *   8  out of health under water
 *   9  caught in a whirlpool
 * Only a fall out of the level overrides no-control; any other kind
 * returns 0 and leaves the player alive. */
int daPly_c::Die(int kind) {

    if (kind != PLAYER_DEATH_FELL_OUT) {
        if (this->mIsNoControl != 0)
            return 0;
    }
    this->mStateStep = (unsigned char)kind;
    this->ChangeState(St_DeadPit);
    return 1;
}

int daPly_c::St_DeadHit_Main() {
    u32 t;

    if (mIsAirborne == 0) {
        if (mStateArg == 0) {
            if (mPrevVertSpeed < 0) {
                mSpeed.y = -mPrevVertSpeed / 3; // bounce back with a third of the fall speed
                if (mSpeed.y <= FX32_ONE)
                    mSpeed.y = 0;
            }
            t = mStateStep & HURT_SOURCE_MASK;
            if (t == 0 || t == HURT_SOURCE_EFFECT)
                DropStar();
            Sound::PlayBank0(mGroundSoundType + NCS_SE_PT_BOUND_NOCODE, mCamSpacePos);
            Sound::PlayCharVoice(mCharacter, NCS_SE_VO_FALL_BUT, mCamSpacePos);
            mStateArg = 1;
        }
        ApproachLinear(mHorzSpeed, 0, FX32_CONST(1.5));
    }

    switch (mStateWork) {
    case DEAD_HIT_WORK_FALL:
        if (mModels.mBodyModels[this->GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0)]->WillHitFrame(
                sDeadHitFallFrames[mStateStep & 1]) != 0)
            mStateWork = DEAD_HIT_WORK_LAND;
        break;
    case DEAD_HIT_WORK_LAND:
        if (mIsAirborne != 0) break;
        if (mStateArg == 0) break;
        if (mHorzSpeed != 0) break;
        this->SetAnim(sDeadHitDieAnims[mStateStep & 1], PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
        Sound::PlayCharVoice(mCharacter, NCS_SE_VO_DOWN, mCamSpacePos);
        mStateWork = DEAD_HIT_WORK_DIE;
        break;
    case DEAD_HIT_WORK_DIE:
        if (this->FinishedAnim() != 0) {
            if (gMeterShownHealth == 0) {
                KillPlayer();
                mStateWork = DEAD_HIT_WORK_DEAD;
            }
        }
        break;
    }

    if (mStateWork != DEAD_HIT_WORK_LAND)
        AdvanceAnims();
    mPrevVertSpeed = mSpeed.y;
    return 1;
}

int daPly_c::St_DeadHit_Init() {
    extern dCamera_c *gCamera;
    DisableInteraction();
    mIsBodyClsnEnabled = 0;
    int idx = mStateStep & 1;
    this->SetAnim(sDeadHitFallAnims[idx], PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    mStateArg = 0;
    mStateWork = DEAD_HIT_WORK_FALL;
    gCamera->StartRollShake();
    return 1;
}

/* Casts a vertical line at (x, z) from fromY to toY. Gives the hit height and actor; returns 1
 * or 2 when that actor carries one of two collision flags. */
int daPly_c::CastVerticalLine(int p1, int p2, int *outptr) {
    mLineClsnActor = 0;
    *outptr = (int)PLY_NO_FLOOR_Y;

    dBgCh_Lin rc;

    Vector3 a(this->mPos.x, p1, this->mPos.z);
    Vector3 b(this->mPos.x, p2, this->mPos.z);
    rc.SetObjAndLine(a, b, this);
    if (rc.DetectClsn() != 0) {
        Vector3 pos = rc.GetClsnPos();
        *outptr = pos.y;
        if (rc.GetClsnID() != -1) {
            dActor_c *found = dActor_c::FindWithID(rc.GetClsnID());
            mLineClsnActor = found;
            if (found != 0) {
                if (IsFlagSet(found, LINE_CLSN_ACTOR_FLAG_KIND_1)) {
                    return 1;
                }
                if (IsFlagSet(found, LINE_CLSN_ACTOR_FLAG_KIND_2)) {
                    return 2; // kind 2
                }
            }
        }
    }
    return 0;
}

int daPly_c::TryEnterSquishState() {
    int outA;
    int outB;
    Vector3 v;
    dActor_c *saved;
    int a;
    int b;

    if ((mClsnFlags & (PLAYER_CLSN_GROUND | PLAYER_CLSN_CEILING)) == 0)
        return 0;
    if (this->IsState(St_Squish) || this->IsState(St_Climb) || this->IsState(St_Headstand) || this->IsState(St_TornadoSpin) || this->IsState(St_LedgeHang) || this->IsState(St_CeilingGrate) || mIsUnderwater != 0)
        return 0;
    if ((mClsnFlags & (PLAYER_CLSN_GROUND | PLAYER_CLSN_CEILING)) == (PLAYER_CLSN_GROUND | PLAYER_CLSN_CEILING)) {
        if (mIsBalloon != 0 || mIsMega != 0) {
            int d;
            int yv, zv, xv;
            zv = this->mPos.z;
            d = FX32_CONST(200);
            if (mIsBalloon != 0)
                d = FX32_CONST(150);
            yv = this->mPos.y + d;
            xv = this->mPos.x;
            v.x = xv;
            v.y = yv;
            v.z = zv;
            dBgCh_Gnd obj;
            obj.StartDetectingWater();
            obj.SetObjAndPos(v, this);
            if (obj.DetectClsn()) {
                mGroundY = obj.clsnY;
                this->mPos.y = mGroundY;
            }
            if (mIsBalloon != 0) {
                EndBalloon();
                this->ChangeState(St_Fall);
            } else {
                EndMega();
                this->ChangeState(St_Fall);
                return 1;
            }
        }
    }
    a = CastVerticalLine(this->mPos.y - FX32_CONST(32), this->mPos.y + FX32_CONST(160), &outA);
    saved = mLineClsnActor;
    if (outA == PLY_NO_FLOOR_Y)
        return 0;
    b = CastVerticalLine(this->mPos.y + FX32_CONST(30), this->mPos.y - FX32_CONST(40), &outB);
    if (outB == PLY_NO_FLOOR_Y)
        return 0;
    if (saved == mLineClsnActor)
        return 0;
    if (outA + FX32_CONST(32) < outB)
        return 0;
    {
        int t = outA - outB;
        if (t < 0)
            t = -t;
        if (t >= FX32_CONST(160))
            return 0;
    }
    if ((a | b) == 0)
        return 0;
    this->mPos.y = outB;
    mScaleAnimStep = 0;
    this->ChangeState(St_Squish);
    if (a != 0) {
        mStateWork = SQUISH_WORK_ABOVE;
        mStatePhase = (unsigned char)a;
    } else if (b != 0) {
        mStateWork = SQUISH_WORK_BELOW;
        mStatePhase = (unsigned char)b;
    }
    return 1;
}

/* Height of the ceiling above the player in whole units (a line from 30 below to 170 above),
 * -64 when there is none. */
int daPly_c::GetCeilingHeight(int y) {
    Vector3 v1;
    Vector3 v2;
    dBgCh_Lin line;
    int z1 = this->mPos.z;
    int x1 = this->mPos.x;
    v1.x = x1;
    v1.y = y - FX32_CONST(30);
    v1.z = z1;
    int x2 = this->mPos.x;
    int z2 = this->mPos.z;
    v2.x = x2;
    v2.z = z2;
    v2.y = y + FX32_CONST(170);
    int r5 = SQUISH_SCAN_NONE_ABOVE;
    line.SetObjAndLine(v1, v2, this);
    if (line.DetectClsn()) {
        ::Vector3 clsnPos = line.GetClsnPos();
        int d = (clsnPos.y - this->mPos.y) / 0x1000;
        if (d > SQUISH_SCAN_MAX) d = SQUISH_SCAN_MAX;
        if (d < 0) d = 0;
        r5 = d;
    }
    return r5;
}

/* Probes down from 0x32000 above the feet; if the ground is within 0x64000 of the current height
 * it snaps mPos.y (and mAttachOffsetY) onto it and returns 1, else returns 0. Callers:
 * St_Squish_Main and the squish ground re-check. */
int daPly_c::TrySnapToGround() {
    dBgCh_Gnd rg;
    Vector3 v;
    int y;
    v.x = this->mPos.x;
    y = this->mPos.y;
    v.y = y;
    v.z = this->mPos.z;
    v.y = y + FX32_CONST(50);
    rg.SetObjAndPos(v, this);
    if (rg.DetectClsn() == 0) {
        return 0;
    }
    {
        int hit = rg.clsnY;
        int d = hit - this->mPos.y;
        if (d < 0) d = -d;
        if (d >= FX32_CONST(100)) {
            return 0;
        }
        this->mPos.y = hit;
        mAttachOffsetY = this->mPos.y;
        return 1;
    }
}

int daPly_c::St_Squish_Cleanup() {
    int val = FX32_CONST(1);
    if (mIsMega != 0)
        val = FX32_CONST(3);

    mScale.x = val;
    mScale.y = val;
    mScale.z = val;

    mdCcAcPos_c.flags &= ~DCC_CHAR_PROJECTILE;
    return 1;
}

int daPly_c::St_Squish_Main() {
    switch (mStateStep) {
    case SQUISH_STEP_PRESSING:
        if (CheckSquishGround() != 0)
            return 1;
        {
            int r = GetCeilingHeight(mAttachOffsetY);
            if (r >= 0) {
                mScale.y = (r << 12) / 160; // the squash ratio: the gap r over 160 units
                if (r >= SQUISH_FLATTEN_START)
                    break;
                if (mStatePhase != 2) // only the squish that was set up with phase 2 flattens
                    break;
                Sound::PlayCharVoice(mCharacter, NCS_SE_VO_DAMAGE_H, mCamSpacePos);
                mScale.y = FX32_CONST(0.0625);
                mStateStep = SQUISH_STEP_FLAT;
                mStateArg = 1;
                if (mIsMetal == 0) {
                    if (TakeDamage(SQUISH_HURT_UNITS * PLAYER_HEALTH_UNIT, 1) != 0)
                        mStateArg = 2; // the damage was taken (mStateArg 1 otherwise)
                }
                {
                    dActor_c *a = mAttachedActor;
                    if (a != 0) {
                        if (IsActorID(a, daPly_ACTOR_BATAN) || IsActorID(a, daPly_ACTOR_BATANKING))
                            /* daBtn_c::unk_407: daBtn_c.h is not included here (it would
                               renumber this file's compiler-generated names). */
                            *((u8 *)a + 0x407) = 1; // daBtn_c::unk_407
                    }
                }
            } else {
                mStateTimer = SQUISH_RELEASE_WAIT_FRAMES;
                mStateStep++;
            }
        }
        break;
    case SQUISH_STEP_RECOVER:
        if (mStateTimer != 0) {
            mScale.y += FX32_CONST(0.0625);
            if (mScale.y > FX32_ONE)
                mScale.y = FX32_ONE;
        } else {
            mScale.y = FX32_ONE;
            this->ChangeState(St_Walk);
        }
        break;
    case SQUISH_STEP_FLAT:
        if (CheckSquishGround() != 0)
            return 1;
        if (GetCeilingHeight(mAttachOffsetY) < 0) {
            if (mStateArg == 1) {
                StartScaleAnim(1);
                this->ChangeState(St_Walk);
            } else {
                mStateStep++;
                mStateArg = 0;
            }
        }
        break;
    case SQUISH_STEP_HURT:
        if (mStateWork == SQUISH_WORK_BELOW && TrySnapToGround() == 0) {
            this->ChangeState(St_Fall);
            return 1;
        }
        if (mStateArg != 0)
            break;
        if (this->GetHealth() != 0) {
            StartScaleAnim(1);
            this->ChangeState(St_Walk);
        }
        if (gMeterShownHealth != 0)
            break;
        KillPlayer();
        mStateArg++;
        break;
    case SQUISH_STEP_CRUSHED:
        if (mStateTimer != 0)
            break;
        if (mStateArg != 1) {
            mStateStep = SQUISH_STEP_HURT;
            break;
        }
        StartScaleAnim(1);
        this->ChangeState(St_Walk);
        break;
    }
    return 1;
}

/* St_Squish: snaps back to the ground, or falls when there is none. */
int daPly_c::CheckSquishGround() {

    if (mStateWork == 1) {
        int old;
        this->mPos.y = mAttachOffsetY;
        old = this->mPos.y;
        if (TrySnapToGround() == 0) {
            this->ChangeState(St_Fall);
            return 1;
        }
        this->mPos.y = old;
    } else if (mStateWork == SQUISH_WORK_BELOW) {
        if (TrySnapToGround() == 0) {
            this->ChangeState(St_Fall);
            return 1;
        }
    }
    return 0;
}

int daPly_c::St_Squish_Init() {
    ReleaseHeldActor();
    this->SetAnim(PLAYER_ANIM_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
    mStateWork = 0;
    mStatePhase = 0;
    mHorzSpeed = 0;
    mSpeed.y = 0;
    mVertAccel = 0;
    mStateStep = SQUISH_STEP_PRESSING;
    mSkipGroundUpdate = 1;
    mAttachOffsetY = mPos.y;
    mdCcAcPos_c.flags |= DCC_CHAR_PROJECTILE;
    return 1;
}

/* A boss lands on the player (King Bob-omb, King Whomp, Goomboss): damage, a voice and 30
 * frames squished. */
int daPly_c::CrushFromAbove(unsigned int arg_) {
    u32 arg = arg_;

    int flag;

    if (!(mClsnFlags & PLAYER_CLSN_GROUND)) return 0;
    if (this->IsState(St_Squish)) return 0;
    if (!IsVulnerable())
        return 0;

    flag = 1;
    if (mIsMetal == 0) {
        if (TakeDamage(arg << 8, 1))
            flag = 0;
    }

    Sound::PlayCharVoice(mCharacter, NCS_SE_VO_DAMAGE_H, mCamSpacePos);
    this->ChangeState(St_Squish);
    mScale.y = FX32_CONST(0.0625);
    mStateStep = SQUISH_STEP_CRUSHED;
    mStateTimer = SQUISH_CRUSHED_FRAMES;
    mStateArg = flag;
    mScaleAnimStep = 0;
    return 1;
}

extern "C" {
extern daPly_c::State St_Teleport;
}

int daPly_c::TryEnterTeleportState() {

    unsigned short v = (unsigned short)(mStateFlags & PLAYER_SF_TELEPORT_REQUEST);
    if (v == 0)
        return 0;
    mStateFlags &= ~PLAYER_SF_TELEPORT_REQUEST;
    this->ChangeState(St_Teleport);
    return 1;
}

/* Teleporting, per frame, in two phases.
 *   0  fade the player out, then the screen to white over 16 frames; move
 *      him to the destination teleporter (area and facing from its
 *      parameter) and re-seat the collider and camera there.
 *   1  bring the screen back and fade him in. At full opacity he swims if
 *      the water surface is at least 0x64 above him and a ground probe from
 *      there hits, otherwise he walks; the touch-screen arrows return and
 *      the next teleport waits 60 frames.
 * mStateWork is the white-out level, applied every frame.
 */
int daPly_c::St_Teleport_Main() {
    extern dCamera_c *gCamera;
    switch (mStateStep) {
    case TELEPORT_STEP_FADE_OUT:
        if (mOpacity > 1) {
            (this->mOpacity)--;
            break;
        }
        (this->mStateWork)++;
        if (mStateWork >= TELEPORT_FADE_FRAMES) {
            ObjTeleport* obj = GetTeleportDestObj((u8)(mTeleportId - 1));
            int tx = obj->x << 12;
            int tz = obj->z << 12;
            int ty = obj->y << 12;
            mPos.x = tx;
            mPos.y = ty;
            mPos.z = tz;
            mAreaId = obj->param & 0xf; // destination object param low nibble
            mAngle.y = ((obj->param >> 4) & 0xf) << 12; // param bits 4-7: facing in steps of 22.5 degrees
            mPrevAngle.y = mAngle.y;
            mGroundY = PLY_NO_FLOOR_Y;
            mWaterSurfaceY = PLY_NO_FLOOR_Y;
            dBgCh_Actr_SetActorPos(&mMeshClsn, &mPos);
            mOpacity = 0;
            gCamera->SnapToPlayer();
            Sound::PlayCharVoice(mCharacter, NCS_SE_VO_PRESSED, mCamSpacePos);
            Sound::PlayBank0(NCS_SE_PT_WARP, mCamSpacePos);
            mStateStep = TELEPORT_STEP_FADE_IN;
        }
        break;
    case TELEPORT_STEP_FADE_IN:
        if (mStateWork != 0) {
            if (mStateWork >= TELEPORT_FADE_FRAMES) {
                if (gWaterHeight > mPos.y + FX32_CONST(100))
                    mIsUnderwater = 1;
            }
            (this->mStateWork)--;
            break;
        }
        (this->mOpacity)++;
        ClearPlayerWarp(mPlayerNo);
        if (mOpacity >= PLAYER_OPACITY_MAX) {
            int hit = 0;
            mOpacity = PLAYER_OPACITY_MAX;
            if (gWaterHeight >= mPos.y + FX32_CONST(100)) {
                Vector3 v;
                dBgCh_Gnd rc;
                {
                    int vz = mPos.z;
                    int vy = gWaterHeight + FX32_CONST(100);
                    int vx = mPos.x;
                    v.x = vx;
                    v.y = vy;
                    v.z = vz;
                }
                rc.SetObjAndPos(v, this);
                if (rc.DetectClsn())
                    hit = 1;
            }
            if (hit)
                this->ChangeState(St_Swim);
            else
                this->ChangeState(St_Walk);
            gShowTouchScreenArrows = 1;
            mTeleportTimer = TELEPORT_COOLDOWN_FRAMES;
            Sound_PlayBank2_2D(NCS_SE_SYS_WATCH_LOWER);
        }
        break;
    }
    G2_SetBlendBrightness(BLEND_BRIGHTNESS_ALL_PLANES, mStateWork);
    AdvanceAnims();
    return 1;
}

int daPly_c::St_Teleport_Init() {
    DisableInteraction();
    mStateWork = 0;
    mStateStep = TELEPORT_STEP_FADE_OUT;
    mHorzSpeed = 0;
    this->SetAnim(PLAYER_ANIM_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
    Sound::PlayBank0(NCS_SE_PT_WARP, mCamSpacePos);
    return 1;
}

int daPly_c::ShowStarCountMessage() {
    extern dCamera_c *gCamera;
    int idx;

    if (gNewStarCollected != 0) {
        idx = -1;
        switch (NumStars()) {
        case 1: // star count that shows the next sStarCountMessages entry
            idx = 0;
            break;
        case 3: // star count that shows the next sStarCountMessages entry
            idx = 1;
            break;
        case 8: // star count that shows the next sStarCountMessages entry
            idx = 2; // index into sStarCountMessages
            break;
        case 12: // star count that shows the next sStarCountMessages entry
            idx = 3; // index into sStarCountMessages
            break;
        case 30: // star count that shows the next sStarCountMessages entry
            idx = 4; // index into sStarCountMessages
            break;
        case 50: // star count that shows the next sStarCountMessages entry
            idx = 5; // index into sStarCountMessages
            break;
        case 80: // star count that shows the next sStarCountMessages entry
            idx = 6; // index into sStarCountMessages
            break;
        }

        if (idx == -1)
            return 0;

        if (ShowMessage(*this, sStarCountMessages[idx], 0, TALK_AFTER_END, TALK_CAMERA_FLAG_3)) {
            gCamera->SetFlag_3();
            return 1;
        }
    }

    return 0;
}

/* Cleanup hook of the ST_LEVEL_ENTER player state-machine state; a no-op
 * that returns VS_FAIL (1). The implicit daPly_c* this is unused.
 */
s32 daPly_c::St_LevelEnter_Cleanup() {
    return 1;
}

/* Level-entry cutscene, per frame. mStateWork indexes a table of
 * POINTERS TO MEMBER FUNCTION -- the same ARM/Itanium pmf representation
 * daPly_c::State uses -- and the selected step runs against the player. Six of
 * the mStateStep values additionally make the player the camera's focus
 * actor (dCamera_c::mFocusActor, through the camera pointer gCamera).
 */

int daPly_c::St_LevelEnter_Main() {
    extern void (daPly_c::*sLevelEnterSteps[])();
    extern dCamera_c *gCamera;
    switch (mStateStep) {
    case LEVEL_ENTER_RETURN: case LEVEL_ENTER_RETURN_LOST_LIFE: case LEVEL_ENTER_PAINTING: case LEVEL_ENTER_PAINTING_LOST_LIFE: case LEVEL_ENTER_RETURN_WITH_KEY: case LEVEL_ENTER_PAINTING_WITH_KEY:
        gCamera->mFocusActor = this;
        break;
    case LEVEL_ENTER_FLY_ROLL: case LEVEL_ENTER_JUMP_OUT: case LEVEL_ENTER_UNUSED_E: case LEVEL_ENTER_FALL_WITH_STAR: case LEVEL_ENTER_JUMP_OUT_SHORT:
    default:
        break;
    }
    (this->*sLevelEnterSteps[mStateWork])();
    if (mStateArg == 0)
        AdvanceAnims();
    return 1;
}

/* Level-enter step 6, after key_get: the voice and the key flag at their frames, then the wait
 * anim. */
void daPly_c::UpdateLevelEnterShowKey() {
    int id;

    id = this->GetBodyModelID(this->param1 & PLAYER_PARAM_CHAR_MASK, 0);
    if (mModels.mBodyModels[id]->WillHitFrame(ANIM_RETURN_VOICE_FRAME))
        Sound::PlayCharVoice(mCharacter, NCS_SE_VO_RETURN, mCamSpacePos);

    id = this->GetBodyModelID(this->param1 & PLAYER_PARAM_CHAR_MASK, 0);
    if (mModels.mBodyModels[id]->WillHitFrame(ANIM_RETURN_CLEAR_SCREEN_FRAME))
        gLevelClearScreenActive = 1;

    if (this->FinishedAnim()) {
        this->SetAnim(PLAYER_ANIM_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
        mStateWork = LEVEL_ENTER_PHASE_FINISH;
    }
}

/* Level-enter step 5: once mStateTimer runs out, launches the player at the speed of his
 * entrance kind. */
void daPly_c::LaunchLevelEnter() {
    if (mStateTimer != 0) {
        this->mSpeed.y = 0;
        this->mHorzSpeed = 0;
        return;
    }
    mStateWaitTimer = 0;
    mStateWork = LEVEL_ENTER_PHASE_FALL;
    this->mVertAccel = -FX32_CONST(4);
    switch (mStateStep) {
    case LEVEL_ENTER_PAINTING_LOST_LIFE:
        this->mAngle.y = this->mAngle.y + DEG(180);
    case LEVEL_ENTER_PAINTING:
    case LEVEL_ENTER_PAINTING_WITH_KEY:
        this->mHorzSpeed = FX32_CONST(32);
        mStateWaitTimer = LEVEL_ENTER_PAINTING_WAIT_FRAMES;
        break;
    case LEVEL_ENTER_RETURN_LOST_LIFE:
        this->mAngle.y = this->mAngle.y + DEG(180);
    case LEVEL_ENTER_RETURN:
    case LEVEL_ENTER_RETURN_WITH_KEY:
        this->mSpeed.y = FX32_CONST(64);
        this->mHorzSpeed = FX32_CONST(24);
        break;
    case LEVEL_ENTER_JUMP_OUT:
        this->mSpeed.y = FX32_CONST(54);
        this->mHorzSpeed = FX32_CONST(10);
        mStateArg = 0;
        break;
    case LEVEL_ENTER_JUMP_OUT_SHORT:
        this->mSpeed.y = FX32_CONST(60);
        this->mHorzSpeed = FX32_CONST(10);
        mStateArg = 0;
        break;
    }
}

extern "C" {
extern daPly_c::State St_Fly;
}

/* Level-enter step 3 (flying in): when the anim ends, the entry event or St_Fly. */
void daPly_c::UpdateLevelEnterFlyIn() {

    if (this->FinishedAnim() == 0)
        return;
    mStateStep = 1;
    if (TryStartLevelEntryEvent() != 0)
        return;
    this->ChangeState(St_Fly);
}

/* Level-enter step 2, slot 2 of the 7-entry table St_LevelEnter_Main dispatches: sets
 * mLevelEntryDone and returns early while gVsCountdownNumber is set; when mStateWaitTimer is 0 it
 * goes to the swim state (entrance step 1) or the walk state, and for the walk state offers the
 * star-count message after a star return without a key (mKeyModelId < 0 and gPrevReturnState 1)
 * and then TryStartLevelEntryEvent; ends with ApplyPendingHatCharacter. */
void daPly_c::FinishLevelEnter() {
    extern unsigned char gPrevReturnState[];
    mLevelEntryDone = 1;
    if (gVsCountdownNumber != 0)
        return;
    if (mStateWaitTimer == 0) {
        this->mPrevAngle.y = this->mAngle.y;
        if (mStateStep == LEVEL_ENTER_SWIM) {
            this->ChangeState(St_Swim);
        } else {
            this->ChangeState(St_Walk);
            if (mKeyModelId < 0 && gPrevReturnState[0] == 1) {
                if (ShowStarCountMessage() != 0)
                    return;
            }
            if (TryStartLevelEntryEvent() != 0)
                return;
        }
    }
    ApplyPendingHatCharacter();
}

extern "C" {
/* Level-enter step 4: finds the water surface above the player, then finishes the entry. */
void Player_LevelEnterFindWater(daPly_c *player) {
    dBgCh_Gnd rg;
    Vector3 v;
    int z = player->mPos.z;
    int d = gLevelMaxY;
    int x = player->mPos.x;
    v.x = x;
    v.y = d;
    v.z = z;
    rg.mProbeHeight = d << 1;
    rg.SetObjAndPos(v, player);
    rg.StartDetectingWater();
    if (rg.DetectClsn()) {
        if (SurfaceInfo_TestFlag0x20((int *)&rg.surface) != 0) {
            player->mWaterSurfaceY = rg.clsnY;
            gWaterHeight = player->mWaterSurfaceY;
        }
    }
    rg.mProbeHeight = FX32_CONST(500);
    player->FinishLevelEnter();
}
}

/* Level-enter step 1 (mStateWork index 1 of the table St_LevelEnter_Main dispatches): once
 * grounded it plays the landing voices at their anim frames (RETURN_DOWN at frame 0x52,
 * RETURN_STAR at 0x20, RETURN_NOCAP at 0x23) and, when the anim ends, either spawns the key actor 0x11a for entrance steps
 * 0x10/0x12 (work 6) or hands over to step 2, FinishLevelEnter. */
void daPly_c::UpdateLevelEnterLanding() {
    typedef unsigned char u8;
    typedef unsigned short u16;
    typedef unsigned int u32;
    typedef signed char s8;
    int id;

    if (mIsAirborne != 0)
        return;

    if (this->IsAnim(PLAYER_ANIM_RETURN_DOWN)) {
        id = this->GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0);
        if (mModels.mBodyModels[id]->WillHitFrame(ANIM_RETURN_DOWN_MAMMAMIA_FRAME)) {
            Sound::PlayCharVoice(mCharacter, NCS_SE_VO_MAMMAMIA, mCamSpacePos);
        }
    }

    if (this->IsAnim(PLAYER_ANIM_RETURN_STAR)) {
        id = this->GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0);
        if (mModels.mBodyModels[id]->WillHitFrame(ANIM_RETURN_STAR_VOICE_FRAME)) {
            Sound::PlayCharVoice(mCharacter, NCS_SE_VO_RETURN, mCamSpacePos);
        }
    }

    if (this->IsAnim(PLAYER_ANIM_RETURN_NOCAP)) {
        id = this->GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0);
        if (mModels.mBodyModels[id]->WillHitFrame(ANIM_RETURN_NOCAP_VOICE_FRAME)) {
            Sound::PlayCharVoice(mCharacter, NCS_SE_VO_RET_NOCAP, mCamSpacePos);
        }
    }

    id = this->GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0);
    if (mModels.mBodyModels[id]->WillHitFrame(ANIM_RETURN_NOCAP_CLEAR_SCREEN_FRAME)) {
        if (this->IsAnim(PLAYER_ANIM_RETURN_NOCAP)) {
            gLevelClearScreenActive = 1;
        }
    }

    if (!this->FinishedAnim())
        return;

    {
        u8 st = mStateStep;
        if (st == LEVEL_ENTER_RETURN_WITH_KEY || st == LEVEL_ENTER_PAINTING_WITH_KEY) {
            void *actor;
            this->SetAnim(PLAYER_ANIM_KEY_GET, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
            actor = Spawn(daPly_ACTOR_OBJ_KEY, mKeyModelId, mPos, &mAngle, this->mAreaId, -1);
            if (param1 == PLAYER_CHAR_WARIO) {
                ((daObjKey_c *)actor)->SetCollectAnim(4); // key collect anim 4 is Wario's; the other characters use anim 1
            } else {
                ((daObjKey_c *)actor)->SetCollectAnim(1);
            }
            mStateWork = LEVEL_ENTER_PHASE_SHOW_KEY;
            return;
        }
    }

    if (this->IsAnim(PLAYER_ANIM_RETURN_STAR)) {
        gLevelClearScreenActive = 1;
    }

    if (IsVsMode() ||
        ((gSaveBlock.file.flags2 & FILE_FLAGS2_INTRO_DONE) && !IsCastleFallCutsceneRunning()))
        this->SetAnim(PLAYER_ANIM_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);

    mStateWork = LEVEL_ENTER_PHASE_FINISH;
}

/* Level-enter step 0: plays sound 6 at frame 0 of anim 0x56 (airborne or not); while still
 * airborne it also plays sound 0x28 (PlayBank3SoundAtPosition, at mCamSpacePos) when mStateWaitTimer hits 1
 * for entrance steps 0xb, 0xc and 0x12; on landing it plays the landing sound, heals 0x880 after
 * a course return (gPrevReturnState 1 or 2), picks the landing anim by entrance step and moves
 * to step 1. */
void daPly_c::UpdateLevelEnterFall() {
    extern void PlayBank3SoundAtPosition(unsigned int id, const Vector3 *);
    extern u8 gPrevReturnState;
    if (this->IsAnim(PLAYER_ANIM_ROLL))
    {
        int model = this->GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0);
        if (mModels.mBodyModels[model]->WillHitFrame(0)) {
            Sound::PlayBank0(NCS_SE_PT_ROLL, mCamSpacePos);
        }
    }

    if (mIsAirborne == 0)
    {
        PlayLandingSoundOnce();
        mStateArg = 0;
        mStateWork = LEVEL_ENTER_PHASE_LANDING;
        if (gPrevReturnState == PREV_RETURN_EXIT || gPrevReturnState == PREV_RETURN_DEATH) {
            this->Heal(PLAYER_HEALTH_FULL);
        }
        switch (mStateStep)
        {
        case LEVEL_ENTER_ROLL:
        case LEVEL_ENTER_FLY_ROLL:
            this->SetAnim(PLAYER_ANIM_2JMPED, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
            break;
        case LEVEL_ENTER_FALL:
            this->mHorzSpeed = 0;
            this->SetAnim(PLAYER_ANIM_LAEND, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
            break;
        case LEVEL_ENTER_BOUNCE_BACK_A:
        case LEVEL_ENTER_BOUNCE_BACK_B:
            mIsAirborne = 1;
            mLandSoundPlayed = 0;
            this->mHorzSpeed >>= 2;
            this->mSpeed.y = -(this->mSpeed.y >> 2);
            mStateArg = 0;
            this->SetAnim(PLAYER_ANIM_BKDWN, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
            break;
        case LEVEL_ENTER_FALL_LOST_LIFE:
        case LEVEL_ENTER_RETURN:
        case LEVEL_ENTER_RETURN_LOST_LIFE:
        case LEVEL_ENTER_PAINTING:
        case LEVEL_ENTER_PAINTING_LOST_LIFE:
        case LEVEL_ENTER_FALL_WITH_STAR:
            this->mHorzSpeed = 0;
            break;
        case LEVEL_ENTER_JUMP_OUT:
        case LEVEL_ENTER_RETURN_WITH_KEY:
        case LEVEL_ENTER_JUMP_OUT_SHORT:
        case LEVEL_ENTER_PAINTING_WITH_KEY:
            this->mHorzSpeed = 0;
            this->SetAnim(PLAYER_ANIM_JMPED, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
            break;
        }
        if (gPrevReturnState == PREV_RETURN_DEATH) {
            Sound::PlayCharVoice(mCharacter, NCS_SE_VO_OUT, mCamSpacePos);
        }
    }
    else
    {
        u8 t = mStateStep;
        if (t == LEVEL_ENTER_PAINTING || t == LEVEL_ENTER_PAINTING_LOST_LIFE || t == LEVEL_ENTER_PAINTING_WITH_KEY)
        {
            if (mStateWaitTimer == 1)
            {
                PlayBank3SoundAtPosition(NCS_SE_SCT_OUTOFPICTURE, &mCamSpacePos);
            }
        }
    }
}

int daPly_c::St_LevelEnter_Init() {
    extern u8 gPrevReturnState;

    u32 anim = sLevelEnterAnims[mStateStep];
    if (SaveData::HasPlayerLostCap() != 0) {
        if (anim == PLAYER_ANIM_RETURN_STAR) anim = PLAYER_ANIM_RETURN_NOCAP;
    }
    this->SetAnim(anim, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);

    u8 st = mStateStep;
    if (st != LEVEL_ENTER_ROLL && st != LEVEL_ENTER_FLY_ROLL && st != LEVEL_ENTER_STAND) {
        mModels.mBodyModels[this->GetBodyModelID((u8)param1, 0)]->SetFlags(PLAYER_ANIM_FLAG_ONCE);
        if (mStateStep == LEVEL_ENTER_FLY) {
            dExtFrameCtrl_c *p =
                &(dExtFrameCtrl_c &)*mModels.mBodyModels[this->GetBodyModelID((u8)param1, 0)];
            p->currFrame = FX32_CONST(20);
        }
    }

    mKeyModelId = -1;
    DisableInteraction();
    mJumpComboStage = JUMP_COMBO_SINGLE;
    mHorzSpeed = 0;
    mStateArg = 0;
    mPrevAngle.y = mAngle.y;
    mStateWork = LEVEL_ENTER_PHASE_FALL;
    dBgCh_Gnd rg;

    switch (mStateStep) {
    case LEVEL_ENTER_STAND: {
        Vector3 pos;
        int hit;
        int y = mPos.y;
        int z = mPos.z;
        int x = mPos.x;
        int w = y + FX32_CONST(200);
        pos.x = x;
        pos.y = w;
        pos.z = z;
        rg.SetObjAndPos(pos, this);
        hit = PLY_NO_FLOOR_Y;
        if (rg.DetectClsn() != 0)
            hit = rg.clsnY;
        mPos.y = hit;
        mStateWork = LEVEL_ENTER_PHASE_FINISH;
        {
            if (!IsCastleFallCutsceneRunning())
                mStateWaitTimer = LEVEL_ENTER_STAND_WAIT_FRAMES;
            else mStateWaitTimer = 0;
        }
        break;
    }
    case LEVEL_ENTER_SWIM:
        mVertAccel = 0;
        mStateWork = LEVEL_ENTER_PHASE_FIND_WATER;
        mIsUnderwater = 1;
        break;
    case LEVEL_ENTER_FALL_LOST_LIFE:
    case LEVEL_ENTER_FALL_WITH_STAR:
        mStateArg = 1;
        break;
    case LEVEL_ENTER_PAINTING:
    case LEVEL_ENTER_PAINTING_LOST_LIFE: {
        s32 idx;
        s16 cosv, sinv;
        if (TryLoadReturnedKeyModel() != 0)
            mStateStep = LEVEL_ENTER_PAINTING_WITH_KEY;
        mPos.y += FX32_CONST(100);
        idx = ((u16)(s16)(mAngle.y + DEG(180)) >> 4) * 2;
        cosv = FX_SinCosTable_[idx];
        sinv = FX_SinCosTable_[idx + 1];
        mPos.x += FX_MUL(FX32_CONST(160), cosv);
        mPos.z += FX_MUL(FX32_CONST(160), sinv);
        mStateTimer = LEVEL_ENTER_LAUNCH_WAIT_FRAMES;
        mStateArg = 1;
        mVertAccel = 0;
        mStateWork = LEVEL_ENTER_PHASE_LAUNCH;
        break;
    }
    case LEVEL_ENTER_RETURN:
    case LEVEL_ENTER_RETURN_LOST_LIFE:
        if (TryLoadReturnedKeyModel() != 0)
            mStateStep = LEVEL_ENTER_RETURN_WITH_KEY;
        mStateTimer = LEVEL_ENTER_SHORT_LAUNCH_WAIT_FRAMES;
        mStateArg = 1;
        mVertAccel = 0;
        mStateWork = LEVEL_ENTER_PHASE_LAUNCH;
        break;
    case LEVEL_ENTER_JUMP_OUT:
    case LEVEL_ENTER_JUMP_OUT_SHORT: {
        u8 st2 = mStateStep;
        if (st2 == LEVEL_ENTER_JUMP_OUT_SHORT) mStateTimer = LEVEL_ENTER_SHORT_LAUNCH_WAIT_FRAMES;
        else
            mStateTimer = LEVEL_ENTER_LAUNCH_WAIT_FRAMES;
        mStateArg = 1;
        mVertAccel = 0;
        mStateWork = LEVEL_ENTER_PHASE_LAUNCH;
        if (gCurrentSublevel == SUBLEVEL_TIBI_DEKA_D)
            Sound_PlayBank2_2D(NCS_SE_SYS_DOKAN_IN);
        else if (gCurrentSublevel == SUBLEVEL_TIBI_DEKA_T)
            Sound_PlayBank2_2D(NCS_SE_SYS_POWER_UP);
        break;
    }
    case LEVEL_ENTER_FLY:
        if (param1 != PLAYER_CHAR_MARIO) {
            mStateStep = LEVEL_ENTER_FLY_ROLL;
            this->SetAnim(sLevelEnterAnims[mStateStep], PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
        } else {
            this->InitWingFeathers(0);
            mStateWork = LEVEL_ENTER_PHASE_FLY_IN;
            mSpeed.y = 0;
            mVertAccel = 0;
        }
        break;
    default:
        break;
    }

    mIsAirborne = 1;
    mLandSoundPlayed = 0;
    {
        u8 c2 = gCurrentEntranceId;
        if (gCurrentSublevel == SUBLEVEL_CASTLE_1F) {
            if (c2 == 0 || (c2 == 0xe && gPrevReturnState != 1)) { // entrance 0, and entrance 14 unless the player left the last course alive
                Sound_PlayBank2_2D(NCS_SE_SYS_RETURN_CASTLE);
            }
        } else if (gCurrentSublevel == SUBLEVEL_MAIN_CASTLE && (c2 == 6 || c2 == 7 || (u32)(c2 - 9) <= 1)) { // entrances 6, 7, 9 and 10 of the main castle
            Sound_PlayBank2_2D(NCS_SE_SYS_RETURN_CASTLE);
        }
    }

    return 1;
}

/* On returning from a key course (gPrevReturnState 1) maps gLastCourseSublevel
 * 0x24/0x26/0x2d/0x2f/0x31 to mKeyModelId 0..4, loads that key's models and starts anim 0x53;
 * returns 1 if a key was loaded. Called by St_LevelEnter_Init. */
int daPly_c::TryLoadReturnedKeyModel() {
    extern u8 gPrevReturnState;
    if (gPrevReturnState == 1) {
        switch (gLastCourseSublevel) {
        case SUBLEVEL_KOOPA1_BOSS: mKeyModelId = KEY_MODEL_KOOPA1; break;
        case SUBLEVEL_KOOPA2_BOSS: mKeyModelId = KEY_MODEL_KOOPA2; break;
        case SUBLEVEL_EX_MARIO: mKeyModelId = KEY_MODEL_EX_MARIO; break;
        case SUBLEVEL_EX_LUIGI: mKeyModelId = KEY_MODEL_EX_LUIGI; break;
        case SUBLEVEL_EX_WARIO: mKeyModelId = KEY_MODEL_EX_WARIO; break;
        }

        if (mKeyModelId >= 0) {
            LoadKeyModels(mKeyModelId);
            mLoadedResourceFlags |= PLAYER_RES_KEY_MODELS;
            this->SetAnim(PLAYER_ANIM_JUMP, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
            return 1;
        }
    }
    return 0;
}

void daPly_c::StartLevelEntry(int i) {
    extern unsigned char gPrevReturnState;
    unsigned char g;
    mStateStep = sLevelEnterKindByEntrance[i];
    g = gPrevReturnState;
    if (g == PREV_RETURN_DEATH) {
        unsigned char s = mStateStep;
        switch (s) {
        case LEVEL_ENTER_FALL:
            mStateStep = LEVEL_ENTER_FALL_LOST_LIFE;
            break;
        case LEVEL_ENTER_RETURN:
            mStateStep = LEVEL_ENTER_RETURN_LOST_LIFE;
            break;
        case LEVEL_ENTER_PAINTING:
            mStateStep = LEVEL_ENTER_PAINTING_LOST_LIFE;
            break;
        }
        Heal(-PLAYER_HEALTH_FULL);
        Heal(PLAYER_HEALTH_UNIT);
    } else if (g == PREV_RETURN_EXIT) {
        if (mStateStep == LEVEL_ENTER_FALL) {
            mStateStep = LEVEL_ENTER_FALL_WITH_STAR;
        }
    }
    ChangeState(St_LevelEnter);
}

int daPly_c::IsEnteringLevel() {
    if (this->IsStateEnteringLevel() == 0)
        return 0;
    unsigned char s = mStateStep;
    if (s == LEVEL_ENTER_RETURN || s == LEVEL_ENTER_RETURN_LOST_LIFE || s == LEVEL_ENTER_RETURN_WITH_KEY)
        return 1;
    return 0;
}

int daPly_c::IsStateEnteringLevel() {

    if (this->IsState(St_LevelEnter))
        return 1;
    return this->IsState(St_DebugFly);
}

/* A no-control player landing in water: the splash, the underwater flag and the no-control
 * camera. */
int daPly_c::TryNoControlSplash() {
    unsigned char v;
    if (this->IsState(St_NoControl) && mStateStep == PLAYER_NOCTRL_STEP_LAND) {
        v = mNoCtrlKind;
        /* (u8)(v - 2) <= 1: PLAYER_NOCTRL_COLLECT or PLAYER_NOCTRL_KEY_EXIT. */
        if (v == PLAYER_NOCTRL_STAR_EXIT || v == PLAYER_NOCTRL_STAR_STAY ||
            v == PLAYER_NOCTRL_WHITE_DOOR_STAR || (unsigned char)(v + U8_BIAS(PLAYER_NOCTRL_COLLECT)) <= 1) {
            if (mStateArg == 0) {
                SpawnWaterSplash();
                this->mVertAccel = 0;
                mIsUnderwater = 1;
                mStateArg = 1;
                StartNoControlCamera();
                return 1;
            }
        } else if (v == PLAYER_NOCTRL_CHANGE_CAP) {
            SpawnWaterSplash();
            this->mVertAccel = 0;
            mIsUnderwater = 1;
            this->SetAnim(PLAYER_ANIM_PUTON_CAP, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
            mStateStep = PLAYER_NOCTRL_STEP_CHANGE_CAP;
        }
    }
    return 0;
}

/* Picks the camera for a no-control kind: StartDanceCutscene(-1) for the star dances and the
 * white-door star, StartDanceCutscene(5) for KEY_EXIT, otherwise dCamera_c::SetNoControlState. Also starts
 * anim 0x19 (0xac underwater), zeroes the vertical speed and skips the ground update.
 * Called from TryNoControlSplash, UpdateDoorReward and WaitForNoControlLanding. */
void daPly_c::StartNoControlCamera() {
    extern dCamera_c *gCamera;
    u8 s = mNoCtrlKind;
    dCamera_c *g = gCamera;
    if (s == PLAYER_NOCTRL_STAR_EXIT || s == PLAYER_NOCTRL_STAR_STAY || s == PLAYER_NOCTRL_WHITE_DOOR_STAR) {
        g->StartDanceCutscene(mPlayerNo, -1);
    } else if (s == PLAYER_NOCTRL_KEY_EXIT) {
        g->StartDanceCutscene(mPlayerNo, 5); // cutscene 5 for the key exit, as noted at PLAYER_NOCTRL_KEY_EXIT
    } else {
        g->SetNoControlState(mPlayerNo);
    }
    if (mIsUnderwater != 0) {
        this->SetAnim(PLAYER_ANIM_SWIM_STAR_GET, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
        this->mVertAccel = 0;
    } else {
        this->SetAnim(PLAYER_ANIM_STAR_GET, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    }
    {
        u8 t = mNoCtrlKind;
        if (t == PLAYER_NOCTRL_STAR_EXIT || t == PLAYER_NOCTRL_KEY_EXIT) {
            mStateStep = PLAYER_NOCTRL_STEP_STAR_EXIT;
        } else {
            mStateStep = PLAYER_NOCTRL_STEP_COLLECT_END;
        }
    }
    this->mSpeed.y = 0;
    this->mVertAccel = this->mSpeed.y;
    mSkipGroundUpdate = 1;
    mIsBodyClsnEnabled = 0;
    Sound::PlayCharVoice(mCharacter, NCS_SE_VO_JOY, mCamSpacePos);
    if (mStatePhase != 0) return;
    Sound_PlayBank2_2D(NCS_SE_SYS_GET_STAR);
}

int daPly_c::St_NoControl_Cleanup() {
    int v = FX32_CONST(1);
    if (mIsMega)
        v = FX32_CONST(3);
    mScale.x = v;
    mScale.y = v;
    mScale.z = v;
    if (mNoCtrlKind == PLAYER_NOCTRL_WHITE_DOOR_STAR)
        KuppaScript::End();
    return 1;
}

int daPly_c::St_NoControl_Main() {
    u8 mode = mNoCtrlKind;
    if (mode == PLAYER_NOCTRL_STAR_EXIT || mode == PLAYER_NOCTRL_STAR_STAY || (mode == PLAYER_NOCTRL_WHITE_DOOR_STAR && mStateStep != PLAYER_NOCTRL_STEP_DOOR_REWARD)) {
        if (KuppaScript::IsDanceRotateCutsceneRunning() == 0) {
            mAngle.y = GetAngleToCamera(mPlayerNo);
            mPrevAngle.y = mAngle.y;
        }
    }

    switch (mStateStep) {
    case PLAYER_NOCTRL_STEP_LAND:
        WaitForNoControlLanding();
        break;
    case PLAYER_NOCTRL_STEP_STAR_EXIT:
        if (UpdateStarExit() != 0)
            return 1;
        break;
    case PLAYER_NOCTRL_STEP_COLLECT_END:
    case PLAYER_NOCTRL_STEP_CHANGE_CAP:
        UpdateCollectEnd();
        break;
    case PLAYER_NOCTRL_STEP_FIRST_CAP_EVENT:
        UpdateFirstCapEvent();
        break;
    case PLAYER_NOCTRL_STEP_OPEN_MESSAGE:
        OpenNoControlMessage();
        return 1;
    case PLAYER_NOCTRL_STEP_WAIT_MESSAGE:
        if (WaitNoControlMessage() != 0)
            return 1;
        break;
    case PLAYER_NOCTRL_STEP_STAND_AFTER_LANDING:
    case PLAYER_NOCTRL_STEP_STAND:
        if (mStateWaitTimer == 0)
            mHorzSpeed = 0;
        if (mNoCtrlKind == PLAYER_NOCTRL_WARP && mIsUnderwater != 0) {
            mVertAccel = 0;
            mSpeed.y = 0;
        } else {
            FloatToWaterSurface();
        }
        if (mNoCtrlKind == PLAYER_NOCTRL_STAR_EXIT || mNoCtrlKind == PLAYER_NOCTRL_KEY_EXIT)
            return 1;
        break;
    case PLAYER_NOCTRL_STEP_HEAD_TURN:
    case PLAYER_NOCTRL_STEP_HEAD_TURN_END:
        if (UpdateNoControlHeadTurn() != 0)
            return 1;
        break;
    case PLAYER_NOCTRL_STEP_ENTER_DOOR_PUSH:
    case PLAYER_NOCTRL_STEP_ENTER_DOOR_PULL:
        UpdateEnterDoor();
        break;
    case PLAYER_NOCTRL_STEP_BOO_CAGE_RISE:
        UpdateBooCageRise();
        break;
    case PLAYER_NOCTRL_STEP_BOO_CAGE_SHRINK:
        UpdateBooCageShrink();
        break;
    case PLAYER_NOCTRL_STEP_BOO_CAGE_FALL:
        UpdateBooCageFall();
        break;
    case PLAYER_NOCTRL_STEP_WAIT_BEFORE_WALK:
        UpdateWaitBeforeWalk();
        break;
    case PLAYER_NOCTRL_STEP_WALK_INTO_STAR_DOOR:
        UpdateWalkIntoStarDoor();
        break;
    case PLAYER_NOCTRL_STEP_UNLOCK_KEY_DOOR:
        UpdateUnlockKeyDoor();
        break;
    case PLAYER_NOCTRL_STEP_MEGA_GROW:
        UpdateMegaGrow();
        break;
    case PLAYER_NOCTRL_STEP_UNLOCK_STAR_DOOR:
        UpdateUnlockStarDoor();
        break;
    case PLAYER_NOCTRL_STEP_WAIT_FOR_BIG_DOOR:
        if (mIsOpeningBigDoor == 0)
            this->ChangeState(St_Walk);
        break;
    case PLAYER_NOCTRL_STEP_PUT_CAP_ON_LAND:
        if (mIsAirborne == 0) {
            this->SetAnim(PLAYER_ANIM_PUTON_T_CAP, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
            mStateStep = PLAYER_NOCTRL_STEP_PUT_CAP_ON;
        }
        break;
    case PLAYER_NOCTRL_STEP_PUT_CAP_ON: {
        int id = this->GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0);
        if (mModels.mBodyModels[id]->WillHitFrame(ANIM_PUT_CAP_ON_FRAME))
            mHasNoCap = 0;
        if (this->FinishedAnim())
            this->ChangeState(St_Walk);
        break;
    }
    case PLAYER_NOCTRL_STEP_DOOR_REWARD:
        UpdateDoorReward();
        break;
    case PLAYER_NOCTRL_STEP_FIRST_CHANGE:
        if (UpdateFirstChange() != 0)
            return 1;
        break;
    case PLAYER_NOCTRL_STEP_HEAD_TRACK:
        if (UpdateHeadTrackTarget() != 0)
            return 1;
        break;
    }

    AdvanceAnims();
    return 1;
}

/* St_NoControl step 26: eases mAngleYSpeed toward the vertical angle to mStateTarget
 * (measured from 0x64000 above the player) and turns the head with it. */
unsigned char daPly_c::UpdateHeadTrackTarget() {
    Vector3 v;
    short ang;
    v.x = this->mPos.x;
    v.y = this->mPos.y;
    v.z = this->mPos.z;
    v.y += FX32_CONST(100);
    ang = Vec3_VertAngle(&mStateTarget, &v);
    ApproachLinear2(this->mAngleYSpeed, -ang, DEG(5.625));
    mHeadRot[0] = 0;
    mHeadRot[1] = 0;
    mHeadRot[0] = this->mAngleYSpeed;
    mHeadRotMode = HEAD_ROT_SET_SWIZZLED;
    return 0;
}

/* PLAYER_NOCTRL_STEP_FIRST_CHANGE: the first_change anim takes the cap off and puts it back
 * on, then the character's message opens. */
int daPly_c::UpdateFirstChange() {
    extern int gNextActorUpdateMask;
    u32 s8;
    int id;

    s8 = this->param1;
    if (s8 <= 1) {
        id = this->GetBodyModelID(s8 & PLAYER_PARAM_CHAR_MASK, 0);
        if (mModels.mBodyModels[id]->WillHitFrame(sFirstChangeCapOffFrames[s8])) {
            mHasNoCap = 1;
        }
        s8 = this->param1;
        id = this->GetBodyModelID(s8 & PLAYER_PARAM_CHAR_MASK, 0);
        if (mModels.mBodyModels[id]->WillHitFrame(sFirstChangeCapOnFrames[s8])) {
            mHasNoCap = 0;
        }
    }
    if (mStateArg == 0) {
        s8 = this->param1;
        id = this->GetBodyModelID(s8 & PLAYER_PARAM_CHAR_MASK, 0);
        if (mModels.mBodyModels[id]->WillHitFrame(sFirstChangeMessageFrames[s8])) {
            char* o;
            mFlags |= ACTOR_UPDATE_MASK_TALK;
            o = (char *)mTalkActor;
            if (o != 0) {
                ((dActor_c *)o)->mFlags &= ~ACTOR_UPDATE_MASK_TALK;
            }
            gNextActorUpdateMask |= ACTOR_UPDATE_MASK_TALK;
            Message::OpenMessage(sFirstChangeMessages[this->param1]);
            mStateArg = 1;
            return 1;
        }
    } else {
        char* o;
        if (gMsgBoxOpen != 0) return 1;
        gNextActorUpdateMask &= ~ACTOR_UPDATE_MASK_TALK;
        mFlags &= ~ACTOR_UPDATE_MASK_TALK;
        o = (char *)mTalkActor;
        if (o != 0) {
            ((dActor_c *)o)->mFlags |= ACTOR_UPDATE_MASK_TALK;
            mTalkActor = 0;
        }
        if (this->FinishedAnim()) {
            this->ChangeState(St_Walk);
        }
    }
    return 0;
}

/* St_NoControl step DOOR_REWARD: while active, ducks the music, damps the
 * forward speed (or launches on variant 1), and streams the sparkle trail;
 * when the anim finishes either spawns the cap-return actor with the level
 * fanfare (mode 0x10) or spawns the star and hands the player to it.
 */
int daPly_c::UpdateDoorReward() {
    if (mStateArg == 0) {
        Sound::ChangeMusicVolume(SOUND_VOLUME_DUCKED, FX32_CONST(21.4));
        if (mStateTimer == 0) {
            this->mHorzSpeed = FX_MUL(this->mHorzSpeed, FX32_CONST(0.9609));
            if (mIsAirborne == 0) {
                this->mHorzSpeed = 0;
                this->mSpeed.y = 0;
                this->SetAnim(PLAYER_ANIM_2JMPED, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
                mStateArg = 1;
            }
        } else if (mStateTimer == 1) {
            this->SetAnim(PLAYER_ANIM_ROLL, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
            this->mHorzSpeed = FX32_CONST(26);
            this->mSpeed.y = FX32_CONST(56);
            mIsAirborne = 1;
            mLandSoundPlayed = 0;
        }
        Vector3 v = mPos;
        v.y = mPos.y + FX32_CONST(60);
        mParticle1 = Particle::System::New(mParticle1, kPtclDoorRewardRoll, v.x, v.y, v.z, 0, 0);
    } else if (this->FinishedAnim() != 0) {
        if (mNoCtrlKind == PLAYER_NOCTRL_CHARACTER_INTRO) {
            mStateStep = PLAYER_NOCTRL_STEP_FIRST_CHANGE;
            this->SetAnim(PLAYER_ANIM_FIRST_CHANGE, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
            mTalkActor = 0;
            if (this->param1 <= PLAYER_CHAR_LUIGI) {
                mTalkActor = Spawn(daPly_ACTOR_OBJ_MARIO_CAP, (this->param1 << 8) | MARIO_CAP_KIND_DOOR_REWARD, mPos, 0, this->mAreaId, -1);
            }
            switch (this->param1) {
            case PLAYER_CHAR_MARIO:
                Sound::PlayBank0(NCS_SE_PT_DEBUT_MARIO, mCamSpacePos);
                break;
            case PLAYER_CHAR_LUIGI:
                Sound::PlayBank0(NCS_SE_PT_DEBUT_LUIGI, mCamSpacePos);
                break;
            case PLAYER_CHAR_WARIO:
                Sound::PlayBank0(NCS_SE_PT_DEBUT_WARIO, mCamSpacePos);
                break;
            }
        } else {
            daStar_c *st;
            this->mSpeed.y = 0;
            mAttachOffsetY = DOOR_REWARD_STAR_MESSAGE;
            StartNoControlCamera();
            st = (daStar_c *)Spawn(daPly_ACTOR_STAR, DOOR_REWARD_STAR_SPAWN_PARAM, mPos, &mAngle, this->mAreaId, -1);
            if (st != 0)
                st->CollectNoPose(this);
        }
        mStateArg = 0;
    }
    return 0;
}

/* NoControl step 0x10 of kind 0xb (TryTalkToKeyDoor, started by StartUnlockKeyDoor; daDoor_c's
 * St_UnlockingWithKey): plays sound 0x3b at frame 0x5f and 0x42 at 0x3c of the animation, and
 * when it ends runs FinishDoorSequence and goes back to anim 0x47. */
int daPly_c::UpdateUnlockKeyDoor() {
    extern void PlayBank3SoundAtPosition(unsigned int a, const Vector3 *);
    int id;

    id = this->GetBodyModelID(this->param1 & PLAYER_PARAM_CHAR_MASK, 0);
    if (mModels.mBodyModels[id]->WillHitFrame(ANIM_DOOR_UNLOCK_SOUND_FRAME)) {
        PlayBank3SoundAtPosition(NCS_SE_SCT_UNLOCK, &mCamSpacePos);
    } else {
        id = this->GetBodyModelID(this->param1 & PLAYER_PARAM_CHAR_MASK, 0);
        if (mModels.mBodyModels[id]->WillHitFrame(ANIM_DOOR_KEY_SET_SOUND_FRAME)) {
            PlayBank3SoundAtPosition(NCS_SE_SCT_KEY_SET, &mCamSpacePos);
        } else if (this->FinishedAnim()) {
            FinishDoorSequence();
            this->SetAnim(PLAYER_ANIM_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
            mRootMotionMode = ROOT_MOTION_OFF;
        }
    }
    return 0;
}

/* NoControl step 0xf of kind 0xa (TryEnterStarDoor): walks toward mStateTarget in anim 0x48; on
 * the first arrival it re-aims mStateTarget 0x12c000 past mStateAnchor along the door angle in
 * mAngleXSpeed, on the second it runs FinishDoorSequence. */
int daPly_c::UpdateWalkIntoStarDoor() {
    int spd = this->mHorzSpeed >> 3;
    if (spd < FX32_CONST(0.25)) spd = FX32_CONST(0.25);
    this->SetAnim(PLAYER_ANIM_WALK, PLAYER_ANIM_FLAG_LOOP, spd, 0);
    this->mPrevAngle.y = Vec3_HorzAngle(&mPos, &mStateTarget);
    this->mAngle.y = this->mPrevAngle.y;
    if (VEC_Distance(&mPos, &mStateTarget) < FX32_CONST(10)) {
        if (mStateArg == 0) {
            mStateArg = 1;
            /* First entry constructs it: guard, three stores, ~Vector3() registration. */
            static Vector3 sAnchorOff(0, 0, FX32_CONST(300));
            Vec3_RotateYAndTranslate(&mStateTarget, &mStateAnchor, mAngleXSpeed, &sAnchorOff);
        } else {
            FinishDoorSequence();
        }
    }
    return 0;
}

/* NoControl step 0xe: when the 20 frame mStateTimer set by StartWaitBeforeWalk runs out, sets
 * the walking speed 0xa000 and moves to step 0xf. */
int daPly_c::UpdateWaitBeforeWalk() {
    if (mStateTimer == 0) {
        this->mHorzSpeed = FX32_CONST(10);
        mStateStep = PLAYER_NOCTRL_STEP_WALK_INTO_STAR_DOOR;
    }
    return 0;
}

/* NoControl step 0x12 of kind 0xe (TryTalkToDoor, started by StartUnlockStarDoor; daDoor_c's
 * St_UnlockingWithStar): dims the music to volume 0x14, plays sound 0x3a at frame 0x40, and when
 * the anim ends shows the door message (0x188, or 0x29 when mStateArg is set) in front of the
 * player. */
int daPly_c::UpdateUnlockStarDoor() {
    Vector3 v;
    Sound::ChangeMusicVolume(SOUND_VOLUME_DUCKED, FX32_CONST(21.4));
    {
        int id = GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, false);
        dExtAnmModel_c *model = mModels.mBodyModels[id];
        dExtFrameCtrl_c *a = &static_cast<dExtFrameCtrl_c &>(*model);
        if (a->WillHitFrame(ANIM_STAR_DOOR_UNLOCK_SOUND_FRAME))
            Sound_PlayBank2_2D(NCS_SE_SYS_STARDOOR_UNLOCK);
    }
    if (FinishedAnim() != 0) {
        /* First entry constructs it: guard, three stores, ~Vector3() registration. */
        static Vector3 sDoorMsgOff(0, FX32_CONST(150), FX32_CONST(100));
        Vec3_RotateYAndTranslate(&v, &mPos, this->mAngle.y, &sDoorMsgOff);
        mRestoreMusicVolume = 1;
        {
            u16 *fl = &this->mStateFlags;
            *fl |= PLAYER_SF_RELEASE_NO_CONTROL;
        }
        {
            u8 saved = mIsOpeningBigDoor;
            unsigned int msg = STAR_DOOR_UNLOCK_MESSAGE;
            if (mStateArg)
                msg = STAR_DOOR_UNLOCK_MESSAGE_ALT;
            ShowMessage(*this, msg, &v, TALK_AFTER_END, TALK_CAMERA_FLAG_3);
            mIsOpeningBigDoor = saved;
        }
    }
    return 0;
}

/* NoControl steps 7 and 8 of kind 7 (CanEnterDoor, started by StartEnterDoor): when the door
 * anim ends, marks mIsOpeningBigDoor if a level change is queued (gNextSublevel >= 0), then
 * FinishDoorSequence and back to anim 0x47. */
int daPly_c::UpdateEnterDoor() {
    if (this->FinishedAnim()) {
        if (gNextSublevel >= 0)
            mIsOpeningBigDoor = 1;
        FinishDoorSequence();
        mRootMotionMode = ROOT_MOTION_OFF;
        this->SetAnim(PLAYER_ANIM_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
    }
    return 0;
}

/* NoControl step 0x11 (started by StartMegaGrow): grows mScale by 0xf0 a frame up to 0x3000,
 * sparkles at anim frames 4 and 2 (kPtclMegaGrowA/B) and at frame 0x2f calls ClearNoControl
 * (only mIsNoControl and collider flag 4) and starts the 600 frame Mega timer; from that frame a
 * player not underwater may leave through CheckWaitCancels, and when the anim ends it returns to
 * the walk state, or to MetalWaterGround underwater. */
int daPly_c::UpdateMegaGrow() {
    Vector3 v;
    int val;
    int id;

    val = this->mScale.y + FX32_CONST(0.0586);
    if (val >= FX32_CONST(3)) val = FX32_CONST(3);
    this->mScale.x = val;
    this->mScale.y = val;
    this->mScale.z = val;

    v.x = this->mPos.x;
    v.y = this->mPos.y;
    v.z = this->mPos.z;
    v.y = this->mPos.y + FX_MUL(this->mScale.y, FX32_CONST(80));

    id = this->GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0);
    if (mModels.mBodyModels[id]->WillHitFrame(ANIM_MEGA_GROW_PARTICLE_A_FRAME)) {
        Particle::System::NewSimple(kPtclMegaGrowA, v.x, v.y, v.z);
    } else {
        id = this->GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0);
        if (mModels.mBodyModels[id]->WillHitFrame(ANIM_MEGA_GROW_PARTICLE_B_FRAME)) {
            Particle::System::NewSimple(kPtclMegaGrowB, v.x, v.y, v.z);
        }
    }

    id = this->GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0);
    if (mModels.mBodyModels[id]->WillHitFrame(ANIM_MEGA_GROW_END_FRAME)) {
        ClearNoControl();
        mMegaTimer = POWERUP_DURATION;
    }

    dExtFrameCtrl_c &anim = *mModels.mBodyModels[GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0)];
    if ((unsigned int)(anim.currFrame << 4) >> 0x10 >= ANIM_MEGA_GROW_END_FRAME) {
        if (mIsUnderwater == 0) {
            if (CheckWaitCancels(0))
                return 0;
        }
    }

    if (this->FinishedAnim()) {
        if (mIsUnderwater != 0)
            this->ChangeState(St_MetalWaterGround);
        else
            this->ChangeState(St_Walk);
    }
    return 0;
}

/* NoControl step 0xd of kind 9 (JumpIntoBooCage): keeps shrinking mScale by 0x80 a frame (floor
 * 0) while falling; on landing it calls EnterBigBoosHaunt and moves to step 6. */
int daPly_c::UpdateBooCageFall() {
    int *p0 = &this->mScale.x;
    int *p1 = &this->mScale.y;
    int *p2 = &this->mScale.z;
    *p0 -= FX32_CONST(0.03125);
    *p1 -= FX32_CONST(0.03125);
    *p2 -= FX32_CONST(0.03125);
    if (this->mScale.x < 0) {
        this->mScale.x = 0;
        this->mScale.y = 0;
        this->mScale.z = 0;
    }
    if (mIsAirborne == 0) {
        EnterBigBoosHaunt();
        mStateStep = PLAYER_NOCTRL_STEP_STAND;
    }
    return 0;
}

/* NoControl step 0xc of kind 9: shrinks mScale by 0x80 a frame; at anim frame 1 the first pass
 * only sets mStateArg, the next starts anim 0x43 head down (mAngle.x 0x4000, falling gravity,
 * sound 0x1a) and moves to step 0xd, UpdateBooCageFall. */
int daPly_c::UpdateBooCageShrink() {

    this->mScale.x -= FX32_CONST(0.03125);
    this->mScale.y -= FX32_CONST(0.03125);
    this->mScale.z -= FX32_CONST(0.03125);

    unsigned int id = GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, false);
    if (mModels.mBodyModels[id]->WillHitFrame(1)) {
        if (this->mStateArg == 0) {
            this->mStateArg = 1;
        } else {
            this->SetAnim(PLAYER_ANIM_SLPBK, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
            this->mStateStep = PLAYER_NOCTRL_STEP_BOO_CAGE_FALL;
            this->mVertAccel = -FX32_CONST(4);
            mAngle.x = DEG(90);
            Sound::PlayBank0(NCS_SE_PT_KAGO, mCamSpacePos);
        }
    }
    return 0;
}

/* NoControl step 0xb of kind 9, after StartBooCageJump: slides x and z toward the cage in
 * mStateTarget at 0x8000 a frame and lifts y toward 0x190000 above mGroundY; when the lift
 * finishes it plays anim 0x56 and moves to step 0xc, UpdateBooCageShrink. */
int daPly_c::UpdateBooCageRise() {
    typedef unsigned int u32;
    typedef int s32;
    typedef unsigned char u8;
    int mid;
    ApproachLinear(this->mPos.x, this->mStateTarget.x, FX32_CONST(8));
    ApproachLinear(this->mPos.z, this->mStateTarget.z, FX32_CONST(8));
    if (ApproachAsymptoticMinStep(&mPos.y, (this->mGroundY) + FX32_CONST(400), FX32_CONST(0.125), FX32_CONST(100), FX32_CONST(16)) ==
        0) {
        this->mStateStep = PLAYER_NOCTRL_STEP_BOO_CAGE_SHRINK;
        this->SetAnim(PLAYER_ANIM_ROLL, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
        this->mStateArg = 0;
    }
    if (this->IsAnim(PLAYER_ANIM_ROLL) != 0) {
        mid = this->GetBodyModelID((param1) & PLAYER_PARAM_CHAR_MASK, 0);
        if (mModels.mBodyModels[mid]->WillHitFrame(0) != 0) {
            Sound::PlayBank0(NCS_SE_PT_ROLL, mCamSpacePos);
        }
    }
    return 0;
}

/* PLAYER_NOCTRL_STEP_HEAD_TURN(_END): turns the head with mAngleYSpeed; HEAD_TURN_END ends in
 * St_Walk. */
int daPly_c::UpdateNoControlHeadTurn() {

    if (mStateStep == PLAYER_NOCTRL_STEP_HEAD_TURN) {
        ApproachLinear2(mAngleYSpeed, DEG(22.5), DEG(5.625));
    } else {
        if (ApproachLinear2(mAngleYSpeed, DEG(90), DEG(1.40625))) {
            this->ChangeState(St_Walk);
            return 1;
        }
    }
    mHeadRot[0] = 0;
    mHeadRot[1] = 0;
    mHeadRot[2] = mAngleYSpeed;
    mHeadRotMode = HEAD_ROT_SET;
    return 0;
}

/* NoControl step 0x15: holds while a message is up (gMsgBoxOpen), then clears the actor-update
 * flag 0x800000 and, when the anim ends, returns to the swim or walk state. */
int daPly_c::WaitNoControlMessage() {
    extern int gNextActorUpdateMask;
    if (gMsgBoxOpen != 0) return 1;
    mFlags &= ~ACTOR_UPDATE_MASK_TALK;
    gNextActorUpdateMask &= ~ACTOR_UPDATE_MASK_TALK;
    if (this->FinishedAnim()) {
        if (mIsUnderwater != 0)
            this->ChangeState(St_Swim);
        else
            this->ChangeState(St_Walk);
    }
    return 0;
}

/* NoControl step 0x14: once mStateTimer runs out it opens the message whose id SetNoControlState
 * stored in mAttachOffsetY and moves to step 0x15, WaitNoControlMessage. */
int daPly_c::OpenNoControlMessage() {
    if (mStateTimer == 0) {
        Message::OpenMessage((short)mAttachOffsetY);
        mStateStep = PLAYER_NOCTRL_STEP_WAIT_MESSAGE;
    }
    return 0;
}

/* PLAYER_NOCTRL_STEP_FIRST_CAP_EVENT: starts event 6 once the cap change is over, then swims
 * or walks. */
int daPly_c::UpdateFirstCapEvent() {

    if (!IsChangingCap()) {
        if (mStatePhase == 0) {
            StartEvent(PLAYER_EVENT_FIRST_CAP);
            mStatePhase = 1;
        } else if (mIsUnderwater != 0) {
            this->ChangeState(St_Swim);
        } else {
            this->ChangeState(St_Walk);
        }
    }
    return 0;
}

/* PLAYER_NOCTRL_STEP_COLLECT_END and CHANGE_CAP: opens the message at frame 0x20, or
 * swims/walks when the anim ends. */
int daPly_c::UpdateCollectEnd() {
    extern int gNextActorUpdateMask;
    extern dCamera_c *gCamera;
    int flag = 0;
    this->mSpeed.y = 0;

    if (mAttachOffsetY != -1) {
        if (mIsUnderwater == 0) {
            int id = this->GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, flag);
            if (mModels.mBodyModels[id]->WillHitFrame(0x20)) // frame that sets flag (underwater waits for the anim end instead)
                flag = 1;
        } else {
            if (this->FinishedAnim()) flag = 1;
        }
    }

    if (flag != 0) {
        mStateTimer = COLLECT_MESSAGE_DELAY_FRAMES;
        mStateStep = PLAYER_NOCTRL_STEP_OPEN_MESSAGE;
        this->mSpeed.y = 0;
        mFlags |= ACTOR_UPDATE_MASK_TALK;
        gNextActorUpdateMask |= ACTOR_UPDATE_MASK_TALK;
        return 0;
    }

    if (this->FinishedAnim()) {
        if (mStateStep == PLAYER_NOCTRL_STEP_CHANGE_CAP) {
            if (!IsVsMode()) {
                if ((gSaveBlock.file.flags2 & FILE_FLAGS2_FIRST_CAP_EVENT_DONE) == 0 &&
                    SaveData::IsCharacterUnlocked(PLAYER_CHAR_MARIO) == 0 && mHatCharacter == PLAYER_CHAR_MARIO &&
                    mPrevCharacter == PLAYER_CHAR_YOSHI) {
                    mStateStep = PLAYER_NOCTRL_STEP_FIRST_CAP_EVENT;
                    mStatePhase = 0;
                    gCamera->SetLookTargetState(mPlayerNo, 0);
                    return 0;
                }
            }
        }
        if (mIsUnderwater != 0)
            this->ChangeState(St_Swim);
        else
            this->ChangeState(St_Walk);
    }
    return 0;
}

/* PLAYER_NOCTRL_STEP_STAR_EXIT: 60 frames after the dance, leaves the level (STAR_EXIT) or
 * goes back to the castle (KEY_EXIT). */
int daPly_c::UpdateStarExit() {
    extern s8 gReturnSublevel;
    unsigned short st;

    this->mSpeed.y = 0;

    st = mStateTimer;
    if (st != 0) {
        unsigned char sub;
        if (st == 1) {
            sub = mNoCtrlKind;
            if (sub == 0) {
                if (gCurrentSublevel == SUBLEVEL_METAL_SWITCH) {
                    gReturnSublevel = SUBLEVEL_CASTLE_B1;
                    gReturnEntranceId = RETURN_ENTRANCE_METAL_SWITCH_B1;
                }
                ExitLevel();
                mStateStep = PLAYER_NOCTRL_STEP_STAND;
            } else if (sub == PLAYER_NOCTRL_KEY_EXIT) {
                switch (gCurrentSublevel) {
                case SUBLEVEL_KOOPA1_BOSS:
                    gReturnSublevel = SUBLEVEL_CASTLE_1F;
                    gReturnEntranceId = RETURN_ENTRANCE_KOOPA1_1F;
                    break;
                case SUBLEVEL_KOOPA2_BOSS:
                    gReturnSublevel = SUBLEVEL_CASTLE_B1;
                    gReturnEntranceId = RETURN_ENTRANCE_KOOPA2_B1;
                    break;
                case SUBLEVEL_EX_MARIO:
                    gReturnSublevel = SUBLEVEL_PLAYROOM;
                    gReturnEntranceId = RETURN_ENTRANCE_EX_MARIO_PLAYROOM;
                    break;
                case SUBLEVEL_EX_LUIGI:
                    gReturnSublevel = SUBLEVEL_MAIN_GARDEN;
                    gReturnEntranceId = 0;
                    break;
                case SUBLEVEL_EX_WARIO:
                    gReturnSublevel = SUBLEVEL_CASTLE_2F;
                    gReturnEntranceId = RETURN_ENTRANCE_EX_WARIO_2F;
                    break;
                }
                ExitLevel();
                mStateStep = PLAYER_NOCTRL_STEP_STAND;
            }
        }
        return 1;
    }

    {
        int id = this->GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0);
        if (mModels.mBodyModels[id]->WillHitFrame(ANIM_STAR_DOOR_TIMER_START_FRAME))
            mStateTimer = STAR_EXIT_DELAY_FRAMES;
    }
    return 0;
}

/* NoControl step 0: waits until the player is on the ground or underwater, then starts the no-
 * control camera for kinds 0, 1, 2, 3 and 0x11, plays anim 0x6b at step 9 for kind 8, and for
 * every other kind stands still in anim 0x47 at step 3. */
int daPly_c::WaitForNoControlLanding() {
    u8 st;

    if (mIsAirborne == 0 || mIsUnderwater != 0) {
        this->mSpeed.y = 0;
        st = mNoCtrlKind;
        if (st == PLAYER_NOCTRL_STAR_EXIT || st == PLAYER_NOCTRL_STAR_STAY || st == PLAYER_NOCTRL_WHITE_DOOR_STAR || (u8)(st + U8_BIAS(PLAYER_NOCTRL_COLLECT)) <= 1) {
            StartNoControlCamera();
        } else if (st == PLAYER_NOCTRL_CHANGE_CAP) {
            this->SetAnim(PLAYER_ANIM_PUTON_CAP, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
            mStateStep = PLAYER_NOCTRL_STEP_CHANGE_CAP;
        } else {
            this->SetAnim(PLAYER_ANIM_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
            mStateStep = PLAYER_NOCTRL_STEP_STAND_AFTER_LANDING;
        }
    }
    return 0;
}

/* Underwater: the idle vertical speed, kept 80 below the water surface. */
void daPly_c::FloatToWaterSurface() {
    int r2;
    if (mIsUnderwater == 0)
        return;
    mSpeed.y = GetWaterIdleVertSpeed();
    r2 = gWaterHeight - FX32_CONST(80);
    if (mPos.y < r2)
        return;
    if (mSpeed.y >= 0)
        mPos.y = r2;
}

int daPly_c::St_NoControl_Init() {
    extern void (daPly_c::*sNoControlStarts[])();
    mIsControlDisabled = 1;
    mStatePhase = 0;
    DisableInteraction();
    ReleaseHeldActor();
    mRidingShell = 0;
    mHeldObj = 0;
    mGrabbedByActor = 0;
    mIsOpeningBigDoor = 0;
    (this->*sNoControlStarts[mNoCtrlKind])();
    return 1;
}

/* NoControl kind 0x13 init: step 0x13 with speed zero. CanEnterDoor and TryExitWhiteDoorWithStar
 * accept that step while mIsOpeningBigDoor is set, and St_NoControl_Main returns to the walk
 * state once the flag clears. FinishDoorSequence parks at the same step. */
void daPly_c::StartWaitForBigDoor() {
    mStateStep = PLAYER_NOCTRL_STEP_WAIT_FOR_BIG_DOOR;
    this->mHorzSpeed = 0;
    this->mSpeed.y = 0;
}

/* The no-control kind 18 init (daC_Jugem_c asks for SetNoControlState(0x12)): sets step
 * 0x1a and stands the player still in anim 0x47 so UpdateHeadTrackTarget can follow
 * mStateTarget. */
void daPly_c::StartHeadTrackTarget() {
    mStateStep = PLAYER_NOCTRL_STEP_HEAD_TRACK;
    mAngleYSpeed = 0;
    this->SetAnim(PLAYER_ANIM_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
    this->mHorzSpeed = 0;
    this->mSpeed.y = 0;
}

/* Starts PLAYER_NOCTRL_WHITE_DOOR_STAR: wait anim, a voice, then
 * PLAYER_NOCTRL_STEP_DOOR_REWARD. */
void daPly_c::StartWhiteDoorReward() {
    mHasNoCap = 0;
    mStateStep = PLAYER_NOCTRL_STEP_DOOR_REWARD;
    this->SetAnim(PLAYER_ANIM_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
    mStateTimer = DOOR_REWARD_DELAY_FRAMES;
    this->mHorzSpeed = 0;
    this->mSpeed.y = 0;
    mStateArg = 0;
    Sound::PlayCharVoice(mCharacter, NCS_SE_VO_JUMP_B0, mCamSpacePos);
}

/* Starts PLAYER_NOCTRL_CHARACTER_INTRO (daDoor_c): wait anim, camera focus, then
 * PLAYER_NOCTRL_STEP_DOOR_REWARD. */
void daPly_c::StartCharacterIntro() {
    extern dCamera_c *gCamera;
    mHasNoCap = 0;
    mStateStep = PLAYER_NOCTRL_STEP_DOOR_REWARD;
    this->SetAnim(PLAYER_ANIM_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
    mStateTimer = DOOR_REWARD_DELAY_FRAMES;
    this->mHorzSpeed = 0;
    this->mSpeed.y = 0;
    mStateArg = 0;
    gCamera->SetFocusPlayerState(mPlayerNo);
}

/* NoControl kind 0xf init: daObjMarioCap_c::Taken asks for it (SetNoControlState(0xf), then
 * SetNewHatCharacter). Sets mHasNoCap; airborne goes to step 0x16 with anim 0x54, otherwise step
 * 0x17 with anim 0x98, which clears mHasNoCap again at frame 0x1c, so the player puts the cap
 * on; plays voice 0x29. */
void daPly_c::StartPutOnCap() {
    this->mHasNoCap = 1;
    if (this->mIsAirborne) {
        this->mStateStep = PLAYER_NOCTRL_STEP_PUT_CAP_ON_LAND;
        this->SetAnim(PLAYER_ANIM_LAND, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    } else {
        this->mStateStep = PLAYER_NOCTRL_STEP_PUT_CAP_ON;
        this->SetAnim(PLAYER_ANIM_PUTON_T_CAP, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    }
    this->mHorzSpeed = 0;
    this->mSpeed.y = 0;
    Sound::PlayCharVoice(this->mCharacter, NCS_SE_VO_GET_CAP, this->mCamSpacePos);
}

/* NoControl kind 0xe init (TryTalkToDoor, daDoor_c's St_UnlockingWithStar): step 0x12, anim
 * 0x92, spawns actor 0xb2 (daStar_c) at the player and stands still; UpdateUnlockStarDoor runs
 * from there. */
void daPly_c::StartUnlockStarDoor() {
    this->mStateStep = PLAYER_NOCTRL_STEP_UNLOCK_STAR_DOOR;
    this->SetAnim(PLAYER_ANIM_STAR_OPEN, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    dActor_c::Spawn(daPly_ACTOR_STAR, 0xffff, this->mPos, &this->mAngle, this->mAreaId, -1); // spawn parameter 0xffff of the star the door unlock spawns
    this->mHorzSpeed = 0;
    this->mSpeed.y = 0;
}

/* NoControl kind 0xd init (the Mega Mushroom grab): step 0x11, anim 0x9a and the two start
 * sparkles kPtclMegaGrowStartA/B; UpdateMegaGrow does the growing. */
void daPly_c::StartMegaGrow() {
    Vector3 v;

    mStateStep = PLAYER_NOCTRL_STEP_MEGA_GROW;
    this->SetAnim(PLAYER_ANIM_SCALE_UP, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);

    this->mHorzSpeed = 0;
    this->mSpeed.y = 0;

    v.x = this->mPos.x;
    v.y = this->mPos.y;
    v.z = this->mPos.z;
    v.y = this->mPos.y + FX32_CONST(40);
    Particle::System::NewSimple(kPtclMegaGrowStartA, v.x, v.y, v.z);

    v.y = this->mPos.y + FX_MUL(this->mScale.y, FX32_CONST(80));
    Particle::System::NewSimple(kPtclMegaGrowStartB, v.x, v.y, v.z);
}

/* NoControl kind 0xb init (TryTalkToKeyDoor, daDoor_c's St_UnlockingWithKey): root motion on,
 * ground update and body collision off, no gravity, step 0x10, anim 0x93. */
void daPly_c::StartUnlockKeyDoor() {
    mRootMotionMode = ROOT_MOTION_HORZ_LATCH;
    mSkipGroundUpdate = 1;
    mIsBodyClsnEnabled = 0;
    this->mVertAccel = 0;
    this->mHorzSpeed = 0;
    this->mSpeed.y = 0;
    mStateStep = PLAYER_NOCTRL_STEP_UNLOCK_KEY_DOOR;
    this->SetAnim(PLAYER_ANIM_KEY_OPEN, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
}

/* NoControl kind 0xc init and the tail of StartEnterStarDoor: step 0xe, anim 0x47, mStateTimer
 * 20, standing still; UpdateWaitBeforeWalk starts the walk when the timer runs out. */
void daPly_c::StartWaitBeforeWalk() {
    mStateStep = PLAYER_NOCTRL_STEP_WAIT_BEFORE_WALK;
    this->SetAnim(PLAYER_ANIM_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
    mStateTimer = WAIT_BEFORE_WALK_FRAMES;
    this->mHorzSpeed=0;
    this->mSpeed.y = 0;
}

/* NoControl kind 0xa init (TryEnterStarDoor): ground update and body collision off, no gravity,
 * then StartWaitBeforeWalk. */
void daPly_c::StartEnterStarDoor() {
    mSkipGroundUpdate = 1;
    mIsBodyClsnEnabled = 0;
    this->mVertAccel = 0;
    StartWaitBeforeWalk();
}

/* NoControl kind 9 init (JumpIntoBooCage): step 0xb with body collision off; airborne it plays
 * anim 0x56 and sound 6, otherwise anim 0x4f and PlayJumpSound. */
void daPly_c::StartBooCageJump() {
    this->mStateStep = PLAYER_NOCTRL_STEP_BOO_CAGE_RISE;
    this->mIsBodyClsnEnabled = 0;
    if (this->mIsAirborne) {
        this->SetAnim(PLAYER_ANIM_ROLL, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
        Sound::PlayBank0(NCS_SE_PT_ROLL, this->mCamSpacePos);
    } else {
        this->SetAnim(PLAYER_ANIM_2JMP1, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
        this->PlayJumpSound(0);
    }
    this->mVertAccel = 0;
    this->mHorzSpeed = 0;
    this->mSpeed.y = 0;
}

/* Starts PLAYER_NOCTRL_CHANGE_CAP (daObjMarioCap_c): lands first when airborne. */
void daPly_c::StartChangeCap() {
    if(mIsAirborne!=0){
        this->SetAnim(PLAYER_ANIM_LAND, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    }
    mStateStep = PLAYER_NOCTRL_STEP_LAND;
    this->mHorzSpeed=0;
    this->mSpeed.y = 0;
}

/* NoControl kind 7 init (CanEnterDoor leaves the door side 0 or 1 in mStateStep): starts the
 * door anim sEnterDoorAnims[side] and moves to step 7 + side, UpdateEnterDoor, with root
 * motion on and ground update and body collision off. */
void daPly_c::StartEnterDoor() {
    this->SetAnim(sEnterDoorAnims[mStateStep], PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    this->mStateStep += PLAYER_NOCTRL_STEP_ENTER_DOOR_PUSH;
    mRootMotionMode = ROOT_MOTION_HORZ_LATCH;
    mSkipGroundUpdate = 1;
    mIsBodyClsnEnabled = 0;
    this->mVertAccel = 0;
    this->mHorzSpeed = 0;
    this->mSpeed.y = 0;
}

/* Starts PLAYER_NOCTRL_WARP (daChScene_c): no ground update, no body collision; hidden in two
 * sublevels. */
void daPly_c::StartWarp() {
    mStateWaitTimer = WARP_WAIT_FRAMES;
    mStateStep = PLAYER_NOCTRL_STEP_STAND;
    mSkipGroundUpdate = 1;
    mIsBodyClsnEnabled = 0;
    if (this->mSpeed.y >= FX32_CONST(20))
        this->mSpeed.y = FX32_CONST(20);
    if (gNextSublevel == SUBLEVEL_KOOPA2_BOSS || gNextSublevel == SUBLEVEL_WATER_LAND)
        mOpacity = 0;
}

/* Starts PLAYER_NOCTRL_WATCH_EVENT (daDossy_c, daIwante_c): wait anim and a fast head turn
 * toward the event. */
void daPly_c::StartWatchEvent() {
    mStateStep = PLAYER_NOCTRL_STEP_HEAD_TURN;
    mAngleYSpeed=DEG(90);
    this->SetAnim(PLAYER_ANIM_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
    this->mHorzSpeed=0;
    this->mSpeed.y = 0;
}

/* NoControl kind 4 init (daWanwan's stump asks for it; Player_StartCollect calls it too): turns
 * the player to face the camera (GetAngleToCamera), clears step and mStateArg and stands still,
 * starting anim 0x54 first if airborne or riding a shell. */
void daPly_c::StartNoControlFacingCamera() {
    if (mIsAirborne != 0 || IsRidingShell(this)) {
        this->SetAnim(PLAYER_ANIM_LAND, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    }
    this->mAngle.y = GetAngleToCamera(mPlayerNo);
    this->mPrevAngle.y = this->mAngle.y;
    mStateStep = PLAYER_NOCTRL_STEP_LAND;
    mStateArg = 0;
    this->mHorzSpeed = 0;
}

// leftover: member form DIFFs
extern "C" {
/* Starts the collect kinds (stars and keys): ends metal, vanish, mega and fire, then faces the
 * camera. */
void Player_StartCollect(daPly_c *player) {
    player->EndMetal();
    player->EndVanish();
    player->EndMega();
    player->EndFire();
    player->StartNoControlFacingCamera();
}
}

void daPly_c::ClearNoControl() {
    if (mIsNoControl != 1) return;
    mIsNoControl = 0;
    this->mdCcAcPos_c.flags &= ~DCC_CHAR_PROJECTILE;
}

void daPly_c::DisableInteraction() {

    mIsNoControl = 1;
    mdCcAcPos_c.flags |= DCC_CHAR_PROJECTILE;
}

/* Whether the player is in St_NoControl of kind `h` (a PlayerNoControlKind) and in one of that
 * kind's waiting steps. */
int daPly_c::IsInNoControlKind(unsigned char h) {
    if (!IsState(St_NoControl))
        return 0;
    if (mNoCtrlKind != h)
        return 0;
    switch (h) {
    case PLAYER_NOCTRL_STAR_EXIT:
    case PLAYER_NOCTRL_KEY_EXIT: {
        unsigned char s = mStateStep;
        if (s == PLAYER_NOCTRL_STEP_STAR_EXIT)
            return 1;
    } break;
    case PLAYER_NOCTRL_WHITE_DOOR_STAR: {
        unsigned char s = mStateStep;
        if (s == PLAYER_NOCTRL_STEP_DOOR_REWARD)
            return 1;
    }
        /* fallthrough */
    case PLAYER_NOCTRL_STAR_STAY:
    case PLAYER_NOCTRL_COLLECT: {
        unsigned char s = mStateStep;
        if (s == PLAYER_NOCTRL_STEP_COLLECT_END || (unsigned char)(s + U8_BIAS(PLAYER_NOCTRL_STEP_OPEN_MESSAGE)) <= 1)
            return 1;
    } break;
    case PLAYER_NOCTRL_FACE_CAMERA: {
        unsigned char s = mStateStep;
        if (s == PLAYER_NOCTRL_STEP_STAND_AFTER_LANDING)
            return 1;
    } break;
    case PLAYER_NOCTRL_WATCH_EVENT: {
        unsigned char s = mStateStep;
        if ((unsigned char)(s + U8_BIAS(PLAYER_NOCTRL_STEP_HEAD_TURN)) <= 1)
            return 1;
    } break;
    case PLAYER_NOCTRL_WARP: {
        unsigned char s = mStateStep;
        if (s == PLAYER_NOCTRL_STEP_STAND)
            return 1;
    } break;
    case PLAYER_NOCTRL_ENTER_DOOR: {
        unsigned char s = mStateStep;
        if ((unsigned char)(s + U8_BIAS(PLAYER_NOCTRL_STEP_ENTER_DOOR_PUSH)) <= 1)
            return 1;
    } break;
    case PLAYER_NOCTRL_CHANGE_CAP: {
        unsigned char s = mStateStep;
        if (s == PLAYER_NOCTRL_STEP_CHANGE_CAP || (unsigned char)(s + U8_BIAS(PLAYER_NOCTRL_STEP_OPEN_MESSAGE)) <= 1)
            return 1;
    } break;
    case PLAYER_NOCTRL_BOO_CAGE: {
        unsigned char s = mStateStep;
        if ((unsigned char)(s + U8_BIAS(PLAYER_NOCTRL_STEP_BOO_CAGE_RISE)) <= 2) // the three steps from BOO_CAGE_RISE
            return 1;
    } break;
    case PLAYER_NOCTRL_ENTER_STAR_DOOR:
    case PLAYER_NOCTRL_WAIT_BEFORE_WALK: {
        unsigned char s = mStateStep;
        if ((unsigned char)(s + U8_BIAS(PLAYER_NOCTRL_STEP_WAIT_BEFORE_WALK)) <= 1)
            return 1;
    } break;
    case PLAYER_NOCTRL_UNLOCK_KEY_DOOR: {
        unsigned char s = mStateStep;
        if (s == PLAYER_NOCTRL_STEP_UNLOCK_KEY_DOOR)
            return 1;
    } break;
    case PLAYER_NOCTRL_MEGA_GROW: {
        unsigned char s = mStateStep;
        if (s == PLAYER_NOCTRL_STEP_MEGA_GROW)
            return 1;
    } break;
    case PLAYER_NOCTRL_UNLOCK_STAR_DOOR: {
        unsigned char s = mStateStep;
        if (s == PLAYER_NOCTRL_STEP_UNLOCK_STAR_DOOR)
            return 1;
    } break;
    case PLAYER_NOCTRL_PUT_CAP_BACK_ON: {
        unsigned char s = mStateStep;
        if ((unsigned char)(s + U8_BIAS(PLAYER_NOCTRL_STEP_PUT_CAP_ON_LAND)) <= 1)
            return 1;
    } break;
    case PLAYER_NOCTRL_CHARACTER_INTRO: {
        unsigned char s = mStateStep;
        if ((unsigned char)(s + U8_BIAS(PLAYER_NOCTRL_STEP_DOOR_REWARD)) <= 1)
            return 1;
    } break;
    }
    return 0;
}

int daPly_c::IsStateNoControl() {
    return this->IsState(St_NoControl);
}

/* Common end of the door steps: with mIsOpeningBigDoor set it parks at step 0x13 (see
 * StartWaitForBigDoor), otherwise it returns to the walk state. */
void daPly_c::FinishDoorSequence() {

    if (mIsOpeningBigDoor) {
        mStateStep = PLAYER_NOCTRL_STEP_WAIT_FOR_BIG_DOOR;
        return;
    }
    this->ChangeState(St_Walk);
}

/* Flags the player as opening a big door. */
void daPly_c::OpenBigDoor() {
    mIsOpeningBigDoor = 1;
}

/* daWanwan_c (FACE_CAMERA: back to St_Walk) and daDossy_c (WATCH_EVENT:
 * PLAYER_NOCTRL_STEP_HEAD_TURN_END). */
int daPly_c::EndWatchEvent(unsigned char a) {
    if (IsState(St_NoControl)) {
        if (a == PLAYER_NOCTRL_FACE_CAMERA) {
            this->ChangeState(St_Walk);
            return 1;
        }
        if (a == PLAYER_NOCTRL_WATCH_EVENT)
            mStateStep = PLAYER_NOCTRL_STEP_HEAD_TURN_END;
    }
    return 0;
}

int daPly_c::SetNoControlState(unsigned char a_, int b, unsigned char c_) {

    int a = a_;
    u8 c = c_;

    u8 flag;

    if (this->IsState(St_DeadHit) || this->IsState(St_DeadPit)) return 0;

    flag = 0;
    if (a <= PLAYER_NOCTRL_KEY_EXIT) {
        if (mIsNoControl != 0) return 0;
        flag = c;
    } else {
        if (mIsNoControl != 0) {
            if (c == 0) return 0;
        }
    }

    mNoCtrlKind = a;
    mAttachOffsetY = b;
    this->ChangeState(St_NoControl);
    mStatePhase = flag;
    return 1;
}

int daPly_c::IsFallingOutOfLevel() {
    if (IsState(St_DeadPit)) {
        if (mStateStep == PLAYER_DEATH_FELL_OUT)
            return 1;
    }
    return 0;
}

/* Refuses while airborne and still rising, then takes control, records the
 * cage position in mStateTarget and turns the player to face away from it.
 */

int daPly_c::JumpIntoBooCage(Vector3 &v_) {
    Vector3 *v = &v_;
    if (mIsAirborne) {
        if (mSpeed.y < 0)
            return 0;
    }
    if (!this->SetNoControlState(PLAYER_NOCTRL_BOO_CAGE, -1, 0))
        return 0;
    mStateTarget = *v;
    mAngle.y = Vec3_HorzAngle(v, &mPos) + DEG(180);
    return 1;
}

int daPly_c::TryTalkToDoor(unsigned char a) {
    if (this->IsState(St_Walk) || this->IsState(ST_WAIT) ||
        this->IsState(St_OnWall)) {
        mStateArg = a;
        this->SetNoControlState(PLAYER_NOCTRL_UNLOCK_STAR_DOOR, -1, 0);
        return 1;
    }
    return 0;
}

int daPly_c::IsOpeningDoorWithStar() {
    return this->IsInNoControlKind(PLAYER_NOCTRL_UNLOCK_STAR_DOOR) || this->GetTalkState() > 0;
}

int daPly_c::TryTalkToKeyDoor() {
    if (this->IsState(St_Walk) || this->IsState(ST_WAIT) ||
        this->IsState(St_OnWall)) {
        this->SetNoControlState(PLAYER_NOCTRL_UNLOCK_KEY_DOOR, -1, 0);
        return 1;
    }
    return 0;
}

/* Whether the player is in St_NoControl unlocking a key door. */
int daPly_c::IsUnlockingKeyDoor() {
    return this->IsInNoControlKind(PLAYER_NOCTRL_UNLOCK_KEY_DOOR);
}

/* Only from the walking, waiting or crouching states. Takes control, records
 * the door position in mStateAnchor and derives the approach point in
 * mStateTarget from it, and turns the player to face the door.
 */

int daPly_c::TryEnterStarDoor(Vector3 &pos_, short kind) {
    if (IsState(St_Walk) || IsState(daPly_c::ST_WAIT) || IsState(St_OnWall)) {
        if (this->SetNoControlState(PLAYER_NOCTRL_ENTER_STAR_DOOR, -1, 0)) {
            mStateAnchor = pos_;
            mAngleXSpeed = kind;
            mStateArg = 0;
            /* First entry constructs it: guard, three stores, ~Vector3() registration. */
            static Vector3 sStarDoorOff(0, 0, FX32_CONST(100));
            Vec3_RotateYAndTranslate(&mStateTarget, &mStateAnchor, mAngleXSpeed, &sStarDoorOff);
            mAngle.y = Vec3_HorzAngle(&pos_, &mPos) + DEG(180);
            return 1;
        }
    }
    return 0;
}

// daPly_c::CanEnterDoor(unsigned char door)
// The virtual call on the held actor is dActor_c::OnYoshiTryEat (slot 18), and
// it must be spelled as a real C++ virtual call: the C function-pointer cast
// perturbs callee-saved homing rank to this=r4/door=r5, while virtual dispatch
// keeps the natural reverse-arg homing (door=r4, this=r5) the ROM has. See
// notes/mwccarm-codegen.md 6bc.
int daPly_c::CanEnterDoor(unsigned char door) {
    if (IsState(St_NoControl)) {
        if (!(mStateStep == PLAYER_NOCTRL_STEP_WAIT_FOR_BIG_DOOR && mIsOpeningBigDoor != 0))
            return 0;
    }
    if (IsState(St_Walk) || IsState(daPly_c::ST_WAIT) || IsState(St_NoControl) ||
        IsState(St_OnWall)) {
        /* Yoshi with something in his mouth cannot take a door. If its
           OnYoshiTryEat() code is 6 (enemies such as daKrb_c and daSpd_c,
           and the small crate daObjBlockS_c) or 1 (daBttBk_c, or another
           daPly_c), he spits it out first; any other code (4 for a coin, a
           cap, a key or a star; 5; ...) just refuses the door. */
        if (mObjInMouth != 0) {
            if (mObjInMouth->OnYoshiTryEat() == YOSHI_EAT_HOLD || mObjInMouth->OnYoshiTryEat() == YOSHI_EAT_PLAYER) {
                this->ChangeState(St_Swallow);
            }
            return 0;
        }
        mStateStep = door;
        if (this->SetNoControlState(PLAYER_NOCTRL_ENTER_DOOR, -1, 1) != 0)
            return 1;
    }
    return 0;
}

void daPly_c::PlayMammaMiaSound() {
    Sound::PlayCharVoice(mCharacter, NCS_SE_VO_MAMMAMIA, mCamSpacePos);
}

int daPly_c::TryExitWhiteDoorWithStar() {
    if (IsState(St_NoControl)) {
        if (mStateStep != PLAYER_NOCTRL_STEP_WAIT_FOR_BIG_DOOR || mIsOpeningBigDoor == 0)
            return 0;
    }
    return this->SetNoControlState(PLAYER_NOCTRL_WHITE_DOOR_STAR, -1, 1) != 0;
}

/* daDoor_c: SetNoControlState(PLAYER_NOCTRL_CHARACTER_INTRO) unless the player already waits
 * at the big door. */
int daPly_c::TryStartCharacterIntro() {
    if (this->IsState(St_NoControl)) {
        if (this->mStateStep != PLAYER_NOCTRL_STEP_WAIT_FOR_BIG_DOOR || this->mIsOpeningBigDoor == 0)
            return 0;
    }
    return this->SetNoControlState(PLAYER_NOCTRL_CHARACTER_INTRO, -1, 1) != 0;
}

int daPly_c::St_DebugFly_Main() {
    extern ControllerInput gControllerInputs[];
    extern PadData gPadData[];
    u32 idx;
    u16 flags;

    mHorzSpeed = 0;
    mSpeed.y = 0;
    mClsnFlags = 0;

    if (gControllerInputs[gActivePlayerSlot].mag != 0) {
        mPrevAngle.y = mDesiredAngleY;
        mHorzSpeed = ScaleByStickMag(FX32_CONST(80), 0);
    }

    idx = gActivePlayerSlot;
    flags = gControllerInputs[idx].held;
    if (flags & PLAYER_INPUT_JUMP) {
        mPos.y += FX32_CONST(40);
    } else if (flags & PLAYER_INPUT_ATTACK) {
        mPos.y -= FX32_CONST(40);
    }

    if (gPadData[idx].pressed & PAD_BUTTON_X) {
        this->ChangeState(St_Walk);
    }

    AdvanceAnims();
    return 1;
}

int daPly_c::St_DebugFly_Init() {
    DisableInteraction();
    mHorzSpeed = 0;
    mSpeed.y = 0;
    mVertAccel = 0;
    return 1;
}

extern "C" {
extern daPly_c::State St_CameraZoom;
extern daPly_c::State St_Null;
}

/* For dMap_c: 1 in St_CameraZoom, 2 in St_Null, otherwise 0. */
int daPly_c::GetCameraZoomState() {
    if (IsState(St_CameraZoom))
        return CAMERA_ZOOM_STATE_ZOOM;
    if (IsState(St_Null))
        return CAMERA_ZOOM_STATE_NULL;
    return 0;
}

void daPly_c::UpdateCameraMode() {
    extern u8 gControllerInputsPressed[];
    extern dCamera_c *gCamera;
    u8 old;
    dCamera_c *h;

    if (mIsNoControl != 0)
        return;

    if (!IsVsMode() && !(gSaveBlock.file.flags2 & FILE_FLAGS2_INTRO_DONE))
        return;

    if (gControllerInputs[gActivePlayerSlot].pressed & PLAYER_INPUT_CAMERA_VIEW) {
        old = mUseFarCamera;
        h = gCamera;
        (mUseFarCamera)++;

        if (mUseFarCamera > CAMERA_VIEW_ZOOM) {
            mUseFarCamera = 0;
        }

        switch (mUseFarCamera) {
        case CAMERA_VIEW_FAR:
            if (h->ZoomOut(mPlayerNo) != 0)
                break;
            mUseFarCamera = CAMERA_VIEW_ZOOM;
        case CAMERA_VIEW_ZOOM:
            if (mIsMega == 0) {
                if (!IsVsMode()) {
                    if (IsState(St_Walk) || IsState(St_OnWall) ||
                        IsState(daPly_c::ST_WAIT)) {
                        mStateFlags |= PLAYER_SF_CAMERA_ZOOM;
                        break;
                    }
                }
            }
            if (old == 0) {
                Sound_PlayBank2_2D(NCS_SE_SYS_BUZZER);
                mUseFarCamera = old;
                break;
            }
            mUseFarCamera = 0;
        case CAMERA_VIEW_NEAR:
            h->ZoomIn(mPlayerNo);
            if ((u16)(mStateFlags & PLAYER_SF_CAMERA_ZOOM) || IsState(St_CameraZoom)) {
                mUseFarCamera = CAMERA_VIEW_ZOOM;
            }
            break;
        default:
            mUseFarCamera = 0;
            h->ZoomIn(mPlayerNo);
            break;
        }
    }

    if (IsState(St_Walk))
        return;
    if (IsState(daPly_c::ST_WAIT))
        return;
    if (IsState(St_OnWall))
        return;
    if (IsState(St_CameraZoom))
        return;
    if (IsState(St_Null))
        return;

    if ((u16)(mStateFlags & PLAYER_SF_CAMERA_ZOOM)) {
        mStateFlags &= ~PLAYER_SF_CAMERA_ZOOM;
    }
}

void daPly_c::TryEnterCameraZoomState() {

    unsigned short v = (unsigned short)(mStateFlags & PLAYER_SF_CAMERA_ZOOM);
    if (v == 0)
        return;
    ChangeState(St_CameraZoom);
}

/* Cleanup hook of the ST_NULL do-nothing player state; returns VS_FAIL (1).
 * The implicit daPly_c* this is unused.
 */
s32 daPly_c::St_Null_Cleanup() {
    return 1;
}

/* Main hook of the ST_NULL do-nothing player state; returns VS_FAIL (1).
 * (All ST_NULL state functions are "return 1;" per daPly_c.h.)
 */
s32 daPly_c::St_Null_Main() {
    return 1;
}

/* `mov r0, #1; bx lr` and nothing else.
 *
 * The whole body IS the evidence for the name. daPly_c::State holds three
 * `int (daPly_c::*)()` members, ChangeState calls mInit last on the state
 * being entered, and a handler returns 1 for success. A state called Null
 * whose Init does nothing but succeed is exactly eight bytes. ov002 reaches
 * this function by a `kind:load` relocation from a word that sits in the eight-byte-stride pointer-to-member run that holds those
 * State objects.
 */
int daPly_c::St_Null_Init() {
    return 1;
}

int daPly_c::St_CameraZoom_Cleanup() {
    mStateFlags &= ~PLAYER_SF_CAMERA_ZOOM;
    mUseFarCamera = 0;
    return 1;
}

/* St_CameraZoom_Main: looking at the camera on the ending surface with enough stars loads the
 * ending with a white fade. */
int daPly_c::TryEnterEndingFromZoom() {
    short ang;
    short angle;
    if (mSurfaceType == SURFACE_TYPE_LIGHT_BEAM && NumStars() >= LIGHT_BEAM_MIN_STARS) {
        ang = mHeadRot[2];
        angle = GetAngleToCamera(mPlayerNo);
        if (ang <= DEG(39.375) && angle >= -DEG(22.5) && angle <= DEG(22.5)) {
            LoadLevel(SUBLEVEL_HABATAKE, 0, 1, 0, HABATAKE_RETURN_ENTRANCE);
            dScene_c::SetAndStopColorFader();
            gSceneColorFader.color = GX_RGB(31, 31, 31);
            Sound_PlayBank2_2D(NCS_SE_SYS_DECIDE);
            return 1;
        }
    }
    return 0;
}

/* The zoomed-in camera pose. Runs only while gNextSublevel is negative. Losing
 * the 0x4 state flag ends it: back to walking, the body model's animation
 * rewinds to frame 0, and the facing angle is latched. Landing, or
 * any of the 0x8f03 input bits, clears that flag.
 */

int daPly_c::St_CameraZoom_Main() {
    extern unsigned short gControllerInputsPressed;
    if (gNextSublevel < 0) {
        if ((unsigned short)(mStateFlags & PLAYER_SF_CAMERA_ZOOM) == 0) {
            this->ChangeState(St_Walk);
            dExtFrameCtrl_c &anim = *mModels.mBodyModels[GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0)];
            anim.currFrame = 0;
            mPrevAngle.y = mAngle.y;
            return 1;
        }
        if (mIsAirborne) {
            mStateFlags &= ~PLAYER_SF_CAMERA_ZOOM;
        }
        LookAtCamera();
        if (gControllerInputs[gActivePlayerSlot].pressed & (PLAYER_INPUT_CAMERA_VIEW | PLAYER_INPUT_DASH | PLAYER_INPUT_CROUCH | PLAYER_INPUT_CAM_LEFT | PLAYER_INPUT_CAM_RIGHT | PLAYER_INPUT_JUMP | PLAYER_INPUT_ATTACK)) {
            mStateFlags &= ~PLAYER_SF_CAMERA_ZOOM;
        }
        TryEnterEndingFromZoom();
    }
    AdvanceAnims();
    return 1;
}

void daPly_c::LookAtCamera() {
    extern dCamera_c *gCamera;
    s16 r4 = DEG(90);
    int ang;
    int r8;
    if (mPlayerNo == gLocalPlayerId) {
        r4 -= gCamera->mAngleX;
    }
    ang = (short)((mAngle.y - GetAngleToCamera(mPlayerNo)) + DEG(180));
    r8 = ang;
    if (r8 < -0x2aaa) // head yaw limit 0x2aaa, just under 60 degrees
        r8 = -0x2aaa; // head yaw limit 0x2aaa, just under 60 degrees
    if (r8 > 0x2aaa) // head yaw limit 0x2aaa, just under 60 degrees
        r8 = 0x2aaa; // head yaw limit 0x2aaa, just under 60 degrees
    mHeadRot[1] = (short)FX_MUL(r8, FX32_CONST(0.75));
    mHeadRot[2] = (short)FX_MUL(r4, FX32_CONST(0.75));
    mHeadRotMode = HEAD_ROT_SET;
}

int daPly_c::St_CameraZoom_Init() {
    extern dCamera_c *gCamera;
    mHorzSpeed = 0;
    mSpeed.y = 0;
    dCamera_c *cam = gCamera;
    int pid = mPlayerNo;
    cam->ZoomIn(pid);
    cam->SetCameraZoomState(mPlayerNo);
    this->SetAnim(PLAYER_ANIM_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
    gCameraZoomUnusedFlag = 0;
    return 1;
}

void daPly_c::ClearClimbCollider() {
    mClimbClsn = 0;
    mdCcAcPos_c.flags &= ~DCC_CHAR_PROJECTILE;
    mdCcAcPos_c.flags |= DCC_CHAR_BODY;
    InitBodyClsn();
}

/* dCc_c's player-hit callback (StartPlayerClimb) offers the player the collider
 * it touched. Refuse while the climb cooldown runs or the player is riding a
 * shell, already climbing, holding something, taking damage, out of control,
 * underwater or mega, and refuse a collider carrying flag 0x400000. Otherwise
 * store it in mClimbClsn and enter the climb state, first lifting a player
 * more than 100 units below the collider's base to 100 below it. The name is
 * coined. */

int daPly_c::StartClimb(dCc_c *clsn) {
    if (IsState(St_Walk) != 0 || mClimbCooldown != 0 || IsRidingShell(this) ||
        mClimbClsn != 0 || IsHoldingObject(this) || mIsTakingDamage != 0 || mIsNoControl != 0 ||
        mIsUnderwater != 0 || mIsMega != 0)
        return 0;

    if (IsInAir() != 0 || IsBeingShotOutOfCannon() != 0 || IsState(St_Dive) != 0 ||
        IsState(St_StomachSlide) != 0 || IsFlying() != 0) {
        if (IsState(St_Fall) != 0) {
            if (WasState(&St_Climb) != 0)
                return 0;
        }

        if (clsn->flags & DCC_PLAYER)
            return 0;

        {
            Vector3 &pos = clsn->GetPos();
            if (mPos.y - pos.y < -FX32_CONST(100))
                mPos.y = pos.y - FX32_CONST(100);
        }

        mClimbClsn = clsn;
        ChangeState(St_Climb);
        return 1;
    }
    return 0;
}

int daPly_c::St_Headstand_Main() {
    extern ControllerInput gControllerInputs[];
    Vector3 &r = mClimbClsn->GetPos();
    mPos.x = r.x;
    mPos.z = r.z;
    mPos.y = r.y + mClimbClsn->height;

    u8 st = mStateStep;
    switch (st) {
    case HEADSTAND_STEP_START:
        if (this->FinishedAnim()) {
            this->SetAnim(PLAYER_ANIM_HANDSTAND_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
            mStateStep = HEADSTAND_STEP_WAIT;
        }
        break;
    case HEADSTAND_STEP_WAIT: {
        s16 val = gControllerInputs[gActivePlayerSlot].ny;
        u16 mag = gControllerInputs[gActivePlayerSlot].held;
        if (val > FX32_CONST(0.125)) {
            this->SetAnim(PLAYER_ANIM_HANDSTAND_END, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
            mStateStep = HEADSTAND_STEP_END;
        }
        UpdateClimbTurn(mag);
        mAngle.y += mAngleYSpeed;
        if (gControllerInputs[gActivePlayerSlot].pressed & PLAYER_INPUT_JUMP) {
            mPrevAngle.y = mAngle.y;
            this->ChangeState(St_HeadstandJump);
            return 1;
        }
        break;
    }
    case HEADSTAND_STEP_END:
        if (this->FinishedAnim()) {
            this->ChangeState(St_Climb);
        }
        break;
    }

    AdvanceAnims();
    return 1;
}

int daPly_c::St_Headstand_Init() {
    extern dCamera_c *gCamera;
    this->SetAnim(PLAYER_ANIM_HANDSTAND_START, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    mStateStep = HEADSTAND_STEP_START;
    mVertAccel = 0;
    mHorzSpeed = 0;
    mSpeed.y = 0;
    gCamera->SetHeadstandState(mPlayerNo);
    mHideShadow = 1;
    return 1;
}

int daPly_c::PlayClimbStepSound() {
    int a = IsAnim(PLAYER_ANIM_TREE_CLIMB);
    if (a == 0) return a;
    dExtFrameCtrl_c &anim = *mModels.mBodyModels[GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0)];
    if ((int)((unsigned int)(anim.currFrame << 4) >> 0x10) < 8) { // the first 8 frames of the tree climb anim
        unsigned char f = mStateArg;
        if (f != 0) return f;
        if (mClimbClsn->flags & DCC_TREE) /* a tree */
            Sound::PlayBank0(NCS_SE_PT_TREE_UP, mCamSpacePos);
        else
            Sound::PlayBank0(NCS_SE_PT_POLE_UP, mCamSpacePos);
        mStateArg = 1;
        return 1;
    }
    mStateArg = 0;
    return 0;
}

int daPly_c::PlayClimbSlideSound() {
    int v = mAngleYSpeed / 16;
    if (v >= 0x100) // the looping pitch is capped at 0x100
        v = 0x100; // the looping pitch is capped at 0x100
    int code = NCS_SE_PL_POLEDOWN;
    if (mClimbClsn->flags & DCC_TREE) /* a tree */
        code = NCS_SE_PL_TREE_DOWN;
    int r = Sound_KeepLoopingAtWithPitch(mLoopingSoundHandle, 0, code, NCS_SEQARC_SCENE, v, &mCamSpacePos, 0);
    mLoopingSoundHandle = r;
    return r;
}

void daPly_c::SpawnClimbSlideParticle() {
    dCc_c *r1 = mClimbClsn;
    if ((r1->flags & DCC_TREE) == 0)
        return;
    if ((r1->height >> 2) > mAttachOffsetY)
        return;
    Vector3 v(mPos.x, mPos.y + FX32_CONST(50), mPos.z);
    unsigned int id;
    switch (gCurrentSublevel) {
    case SUBLEVEL_SNOW_LAND:
    case SUBLEVEL_SNOW_MT:
        id = kPtclClimbTreeSnow;
        break;
    case SUBLEVEL_BOMBHEI_MAP:
        id = kPtclClimbTreeBombhei;
        break;
    case SUBLEVEL_DESERT_LAND:
        return;
    default:
        id = kPtclClimbTree;
        break;
    }
    mParticle1 = Particle::System::New(mParticle1, id, v.x, v.y, v.z, 0, 0);
}

int daPly_c::St_Climb_Cleanup() {
    if (mRequestedState != &St_Climb && mRequestedState != &St_Headstand) {
        ClearClimbCollider();
        mClimbCooldown = CLIMB_COOLDOWN_FRAMES;
    }
  mJumpComboTimer = 0;
  return 1;
}

/* St_Climb_Main.
 *
 * UpdateClimbTurn takes the pad-held halfword as an argument it never
 * reads (the matched St_Headstand_Main passes it too). Dropping it recolors the whole
 * case-1/tail scratch web down one register (r2 -> r1, 9 words); passing it
 * keeps the gControllerInputsHeld load live in r1 through both call sites, which is
 * the ROM's coloring.
 *
 * The climbed object's position comes from mClimbClsn->GetPos() (dCc_c's
 * slot 2). daPly_c fields and state changes use the shared class interface
 * where their types are established.
 */

int daPly_c::St_Climb_Main() {
    extern dCamera_c *gCamera;
    extern ControllerInput gControllerInputs[];
    Vector3 pos;
    Vector3 off;

    mPeakY = mPos.y;

    {
        Vector3 &p = mClimbClsn->GetPos();
        pos.x = p.x;
        pos.y = p.y;
        pos.z = p.z;
    }
    if (param1 == PLAYER_CHAR_WARIO) {
        off.y = 0;
        off.x = 0;
        off.z = -FX32_CONST(16);
        Vec3_RotateYAndTranslate(&pos, &mClimbClsn->GetPos(), mAngle.y, &off);
    }
    mPos.x = pos.x;
    mPos.z = pos.z;

    {
        dCamera_c *cam = gCamera;
        if (mClimbClsn->flags & DCC_TREE) {
            cam->SetClimbState(mPlayerNo);
        } else {
            s32 v = FX_MUL(mClimbClsn->height, FX32_CONST(0.7));
            if (v <= mAttachOffsetY) {
                cam->SetClimbState(mPlayerNo);
            } else {
                cam->SetClimbLowState(mPlayerNo);
            }
        }
    }

    switch (mStateStep) {
    case PLAYER_CLIMB_STEP_GRAB:
        ApproachAngle(&this->mAngleYSpeed, 0, 8, DEG(45), DEG(2.8125)); // settle the spin: 1/8 of the gap, at most 45 degrees, at least 2.8 degrees
        if (FinishedAnim()) {
            this->SetAnim(PLAYER_ANIM_TREE_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
            mStateStep = PLAYER_CLIMB_STEP_HOLD;
        }
        break;

    case PLAYER_CLIMB_STEP_HOLD: {
        s16 v;
        u16 flagsE = gControllerInputs[gActivePlayerSlot].pressed;
        u16 flagsC = gControllerInputs[gActivePlayerSlot].held;
        if (flagsE & PLAYER_INPUT_CROUCH) {
            s16 ang = (s16)(mAngle.y + DEG(180));
            s32 t = (u16)ang;
            s32 ti = (t >> 4) * 2;
            s16 cosv = FX_SinCosTable_[ti];
            mPos.x += FX_MUL(cosv, FX32_CONST(100));
            s16 sinv = FX_SinCosTable_[ti + 1];
            mPos.z += FX_MUL(sinv, FX32_CONST(100));
            this->ChangeState(St_Fall);
            return 1;
        }

        {
            v = gControllerInputs[gActivePlayerSlot].ny;
            if (v < -FX32_CONST(0.25)) {
                PlayClimbStepSound();
                mAngleYSpeed = 0;
                ApproachLinear(this->mAngle.y, GetAngleToCamera(mPlayerNo), DEG(2.8125));
                if (mClimbClsn->height <= mAttachOffsetY) {
                    if ((mClimbClsn->flags & DCC_HANDSTAND) && mSpeed.y == 0 &&
                        gControllerInputs[gActivePlayerSlot].ny < -FX32_CONST(0.75) && mStateWork == 1) {
                        this->ChangeState(St_Headstand);
                    }
                    mAttachOffsetY = mClimbClsn->height;
                    mSpeed.y = 0;
                } else {
                    s32 mag;
                    if (gControllerInputs[gActivePlayerSlot].touching == 0) {
                        mag = (gControllerInputs[gActivePlayerSlot].held & PLAYER_INPUT_DASH) ? FX32_CONST(12) : FX32_CONST(6.3984);
                    } else {
                        mag = FX32_CONST(12);
                    }
                    s16 av = gControllerInputs[gActivePlayerSlot].ny;
                    if (av < 0)
                        av = -av;
                    s32 fx = FX_MUL(mag, av);
                    AddClamped(&this->mSpeed.y, FX32_CONST(0.5), fx);
                    this->SetAnim(PLAYER_ANIM_TREE_CLIMB, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
                    s32 fx2 = FX_MUL(fx, FX32_CONST(0.3125));
                    if (fx2 >= FX32_CONST(4))
                        fx2 = FX32_CONST(4);
                    {
                        dExtFrameCtrl_c &anim = *mModels.mBodyModels[GetBodyModelID((u8)param1, 0)];
                        anim.speed = fx2;
                    }
                    mStateWork = 0;
                }
            } else if (v > FX32_CONST(0.125)) {
                PlayClimbSlideSound();
                mStateTimer = CLIMB_TIMER_FRAMES;
                {
                    s32 mag;
                    if (gControllerInputs[gActivePlayerSlot].touching == 0) {
                        mag = (gControllerInputs[gActivePlayerSlot].held & PLAYER_INPUT_DASH) ? FX32_CONST(30) : FX32_CONST(15.996);
                    } else {
                        mag = FX32_CONST(30);
                    }
                    s16 val = gControllerInputs[gActivePlayerSlot].ny;
                    s32 fx = FX_MUL(mag, val);
                    AddClamped(&this->mSpeed.y, -FX32_CONST(0.5), fx);
                }
                mAngleYSpeed -= 0x40; // the spin speed drops 0x40 a frame while sliding down
                {
                    s16 av = gControllerInputs[gActivePlayerSlot].ny;
                    if (av < 0)
                        av = -av;
                    if (mAngleYSpeed <= av)
                        av = mAngleYSpeed;
                    mAngleYSpeed = av;
                }
                if (!IsAnim(PLAYER_ANIM_TREE_POSE)) {
                    this->SetAnim(PLAYER_ANIM_TREE_POSE, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
                }
                if (mAttachOffsetY < -FX32_CONST(100)) {
                    this->ChangeState(St_Fall);
                    return 1;
                }
            } else {
                mStateTimer = CLIMB_TIMER_FRAMES;
                mSpeed.y = 0;
                UpdateClimbTurn(flagsC);
                if (!IsAnim(PLAYER_ANIM_TREE_WAIT)) {
                    this->SetAnim(PLAYER_ANIM_TREE_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
                }
            }
        }
        if (mIsAirborne == 0) {
            this->ChangeState(St_Walk);
            return 1;
        }
        if (gControllerInputs[gActivePlayerSlot].pressed & PLAYER_INPUT_JUMP) {
            mPrevAngle.y = mAngle.y;
            this->ChangeState(St_ClimbJump);
            return 1;
        }
        break;
    }

    default:
        break;
    }

    {
        s32 y = mClimbClsn->GetPos().y;
        if ((mPos.y - y) < -FX32_CONST(100)) {
            mPos.y = y - FX32_CONST(100);
        }
    }
    if (mAttachOffsetY < -FX32_CONST(100)) {
        mAttachOffsetY = -FX32_CONST(100);
    }
    {
        s32 t2 = mClimbClsn->height;
        if (t2 <= mAttachOffsetY) {
            mAttachOffsetY = t2;
        }
    }
    if (mJumpComboTimer != 0 || (mSpeed.y != 0 && mStateStep == PLAYER_CLIMB_STEP_HOLD)) {
        SpawnClimbSlideParticle();
    }
    {
        s16 *p8e = &this->mAngle.y;
        *p8e = (s16)(*p8e + mAngleYSpeed);
    }
    {
        s32* p688 = &this->mAttachOffsetY;
        *p688 += mSpeed.y;
    }
    if (PushApartClimbingPlayers()) {
        return 1;
    }
    {
        mPos.y = mAttachOffsetY + mClimbClsn->GetPos().y;
    }
    if (gControllerInputs[gActivePlayerSlot].ny == 0) {
        mStateWork = 1;
    }
    AdvanceAnims();
    return 1;
}

int daPly_c::St_Climb_Init() {
    ReleaseHeldActor();

    mdCcAcPos_c.flags |= DCC_CHAR_PROJECTILE;
    mdCcAcPos_c.flags &= ~DCC_CHAR_BODY;

    if (mHorzSpeed <= FX32_CONST(10)) {
        mAngleYSpeed = 0;
        this->SetAnim(PLAYER_ANIM_TREE_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
        mStateStep = PLAYER_CLIMB_STEP_HOLD;
    } else {
        int val = mHorzSpeed / 16;
        mAngleYSpeed = (short)val;
        if (mAngleYSpeed >= DEG(67.5))
            mAngleYSpeed = DEG(67.5);
        this->SetAnim(PLAYER_ANIM_TREE_START, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
        mStateStep = PLAYER_CLIMB_STEP_GRAB;
    }

    Vector3 &res = mClimbClsn->GetPos();

    mPos.x = res.x;
    mPos.z = res.z;
    mAttachOffsetY = mPos.y - res.y;
    mVertAccel = 0;
    mHorzSpeed = 0;
    mSpeed.y = 0;

    Sound::PlayCharVoice(mCharacter, NCS_SE_VO_HOLD_TREE, mCamSpacePos);

    mStateWork = 0;
    mWalkTimer = CLIMB_WALK_TIMER_FRAMES;
    this->mdCcAcPos_c.height = FX32_CONST(90);
    mHideShadow = 1;

    {
        dCc_c *b = mClimbClsn;
        if (b->flags & DCC_TREE) {
            if ((b->height >> 2) <= this->mAttachOffsetY) {
                if (WasState(&St_Headstand) == 0) {
                    mJumpComboTimer = 15; // grace frames after grabbing a tree from the ground
                }
            }
        }
    }
    return 1;
}

#define LA(p) ((int)(p))

/* Two players on one climb collider push each other's mAttachOffsetY apart. */
int daPly_c::PushApartClimbingPlayers() {
    daPly_c *o;
    int amt;
    int ca8;
    int *p;
    int t;

    if (mdCcAcPos_c.otherOwner == 0)
        return 0;
    if ((mdCcAcPos_c.hitFlags & DCC_PLAYER) == 0)
        return 0;
    o = (daPly_c *)dActor_c::FindWithID(mdCcAcPos_c.otherOwner);
    if (o == 0 || o == this)
        return 0;
    if (!IsPlayerActor(o))
        return 0;
    if (mClimbClsn == 0 || o->mClimbClsn == 0)
        return 0;
    if (TryFallOffClimb() != 0 || o->TryFallOffClimb() != 0)
        return 1;
    ca8 = mSpeed.y;
    amt = mdCcAcPos_c.pushback.y;
    if (ca8 == 0 || o->mSpeed.y == 0)
        amt = amt * 2;
    if (ca8 != 0) {
        p = &mAttachOffsetY;
        *p += amt * 2;
        mAngleYSpeed = 0;
        mSpeed.y = 0;
    }
    if (o->mSpeed.y != 0) {
        p = (int *)LA(&o->mAttachOffsetY);
        *p -= amt * 2;
        o->mAngleYSpeed = 0;
        t = o->mSpeed.z;
        o->mSpeed.y = 0;
        o->mSpeed.z = t;
    }
    return 0;
}

#undef LA

/* While mWalkTimer still runs: St_Fall. */
int daPly_c::TryFallOffClimb() {
    if (mWalkTimer == 0)
        return 0;
    ChangeState(St_Fall);
    return 1;
}

/* Both stick reads stay byte offsets from &gControllerInputs[0].nx. The ROM
 * loads .nx twice, once on each side of the mAngleYSpeed store; mwcc reloads
 * only an indirect read. Measured (fdiff): gControllerInputs[gActivePlayerSlot].nx
 * at both reads, with or without the (int) store and with or without idx, is
 * CSE'd to one load: 0xe0 against 0xe4. A ControllerInput * or s16 * local
 * keeps both loads but adds the slot with mla and reads [p, #0xa]: 25/57 off. */
void daPly_c::UpdateClimbTurn(unsigned short) {
    int idx = gActivePlayerSlot * CONTROLLER_INPUT_STRIDE;
    /* Through (int): plain player->mAngleYSpeed reschedules the 0x69c add and moves bytes. */
    s16 curval = *(s16 *)((int)&mAngleYSpeed);
    *(s16 *)((int)&mAngleYSpeed) =
        curval + (s16)FX_MUL(*(s16 *)((char *)&gControllerInputs[0].nx + idx), FX32_CONST(0.03125));
    {
        s16 tv2 = *(s16 *)((char *)&gControllerInputs[0].nx + idx);
        {
            s16 av = tv2;
            if (av < 0)
                av = (s16)(-av);
            {
                int mag32 = FX_MUL(av, FX32_CONST(0.28125));
                s16 mag = (s16)mag32;
                s16 nmag = (s16)(-mag);
                s16 cur2 = mAngleYSpeed;
                s16 result;
                if (cur2 < nmag)
                    result = nmag;
                else {
                    if (cur2 <= mag)
                        mag = cur2;
                    result = mag;
                }
                mAngleYSpeed = result;
            }
        }
    }
}

extern "C" {
extern daPly_c::State St_Shell;
}

int daPly_c::IsOnShell() {
    if (IsState(St_Shell))
        return 1;
    mRidingShell = 0;
    return 0;
}

int daPly_c::StartShellRide(daShl_c *shell) {
    if (this->mRidingShell != 0)
        return 0;
    if (this->mIsMetal != 0 || this->mIsVanish != 0) {
        this->EndVanish();
        this->EndMetal();
    }
    if (this->mIsFire != 0)
        this->EndFire();
    this->mRidingShell = shell;
    this->ChangeState(St_Shell);
    return 1;
}

void daPly_c::LeaveShellRide() {
    if (mRidingShell == 0)
        return;
    St_Shell_Cleanup();
    ChangeState(St_Walk);
}

int daPly_c::St_Shell_Cleanup() {
    daShl_c *p = mRidingShell;
    if (p != 0) {
        p->mCarrier = 0;
        mRidingShell = 0;
        mPos.y += FX32_CONST(70);
        mIsAirborne = 1;
        mLandSoundPlayed = 0;
        EndStateMusic(NCS_BGM_MUTEKI);
    }
    return 1;
}

int daPly_c::St_Shell_Main() {
    extern ControllerInput gControllerInputs[];
    int flag = 0;
    dBgPi *res;

    if (dBgCh_Actr_IsOnCeiling(&mMeshClsn)) {
        flag = 1;
        res = (dBgPi *)dBgCh_Actr_GetUnderResult(&mMeshClsn);
        if (res->GetClsnID() != -1) {
            dActor_c *a = dActor_c::FindWithID(res->GetClsnID());
            if (a) {
                if (IsActorID(a, daPly_ACTOR_HATENA_BLOCK) || IsActorID(a, daPly_ACTOR_ITEM_BLOCK)) {
                    ((BgChEvt *)&mMeshClsn)->NotifyCeilingHitFromUnderneath(this);
                    flag = 0;
                }
            }
        }
    }

    if (mMeshClsn.IsOnWall()) {
        int ang = cstd::atan2(mWallNormal.x, mWallNormal.z);
        if (AngleDiff(ang, mPrevAngle.y) > DEG(135)) {
            if (mMeshClsn.GetWallResult()->surface.clps.GetFloorClass() != FLOOR_CLASS_GRIPPY_A) {
                flag = 1;
            }
        }
    }

    if (flag) {
        StartWallBonk((s16)(mAngle.y + DEG(180)));
        return 1;
    }

    if (mStateStep == 0) {
        s16 target;
        int accel;
        if (gControllerInputs[gActivePlayerSlot].mag != 0) {
            target = mDesiredAngleY;
            accel = FX32_CONST(64);
        } else {
            target = mAngle.y;
            accel = FX32_CONST(24);
        }
        s16 angleSave = mPrevAngle.y;
        ApproachAngle(&mPrevAngle.y, target, 8, DEG(11.25), DEG(1.40625)); // turn 1/8 of the gap, at most 11.25 degrees, at least 1.4 degrees
        mAngle.y = mPrevAngle.y;
        UpdateShellLean(angleSave);
        {
            int spd = mHorzSpeed;
            int step = FX32_CONST(1.0625);
            if (spd > 0) step = FX32_CONST(0.375);
            ApproachLinear(mHorzSpeed, accel, step);
        }
        ApplySlopeAccel();
        if (mIsAirborne != 0) {
            mStateStep++;
            mIsAirborne = 1;
            mLandSoundPlayed = 0;
        }
        {
            if (gControllerInputs[gActivePlayerSlot].pressed & PLAYER_INPUT_JUMP) {
                mStateStep++;
                mSpeed.y = (mHorzSpeed >> 2) + FX32_CONST(42);
                mIsAirborne = 1;
                mLandSoundPlayed = 0;
                PlayJumpSound(0);
                return 1;
            } else if (gControllerInputs[gActivePlayerSlot].held & PLAYER_INPUT_CROUCH) {
                if (HasSwallowableMouthObj()) {
                    this->ChangeState(St_Swallow);
                } else {
                    mStateStep = 0;
                    this->ChangeState(St_Crouch);
                }
                return 1;
            }
        }
    } else {
        if (mIsAirborne == 0) {
            mStateStep = 0;
            mHeadRot[2] = DEG(22.5);
            mSpineRot[2] = mHeadRot[2];
        } else {
            mHeadRot[2] = 0;
            mSpineRot[2] = mHeadRot[2];
            UpdateAirMovement(FX32_CONST(1.5), FX32_CONST(0.5));
            mVertAccel = -FX32_CONST(4);
            mTerminalVelocity = -FX32_CONST(75);
            if (mSpeed.y >= 0) {
                mVertAccel = -FX32_CONST(8);
                if (gControllerInputs[gActivePlayerSlot].held & PLAYER_INPUT_JUMP) {
                    mVertAccel = -FX32_CONST(3.25);
                }
            } else {
                if ((gControllerInputs[gActivePlayerSlot].held & PLAYER_INPUT_JUMP) && mHasWings != 0) {
                    mVertAccel = -FX32_CONST(2);
                    mTerminalVelocity = -FX32_CONST(37.5);
                }
            }
        }
    }

    if (this->FinishedAnim() && this->IsAnim(PLAYER_ANIM_RIDE_START)) {
        this->SetAnim(PLAYER_ANIM_RIDE, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
    }
    AdvanceAnims();
    return 1;
}

/* St_Shell_Main: spine and head lean from the turn and the speed; the model rides 70 higher. */
void daPly_c::UpdateShellLean(int angle) {
    s16 v, w;
    int delta;
    int third;
    delta = angle - mPrevAngle.y;
    third = mHorzSpeed / 12; // the lean scales with a twelfth of the speed
    v = (s16)FX_MUL(delta, third);
    if (v < -DEG(33.75))
        v = -DEG(33.75);
    else if (v > DEG(33.75))
        v = DEG(33.75);
    ApproachAngle(&mSpineRot[1], v, 8, DEG(2.8125), 0x20); // ease the lean: 1/8 of the gap, at most 2.8 degrees, at least 32 units
    mHeadRot[0] = -mSpineRot[1];
    mAngle.z = mSpineRot[1];
    w = (s16)FX_MUL(mHorzSpeed, FX32_CONST(0.0415));
    if (w < 0)
        w = 0;
    else if (w > FX32_CONST(1))
        w = FX32_CONST(1);
    ApproachAngle(&mSpineRot[2], w, 8, DEG(2.8125), 0x20); // ease the lean: 1/8 of the gap, at most 2.8 degrees, at least 32 units
    mHeadRotMode = HEAD_ROT_ADD;
    mModelOffsetY = FX32_CONST(70);
}

int daPly_c::St_Shell_Init() {
    ReleaseHeldActor();
    this->SetAnim(PLAYER_ANIM_RIDE_START, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    mStateStep = 0;
    StartStateMusic(NCS_BGM_MUTEKI);
    return 1;
}

int daPly_c::St_HurtWater_Main() {
    if (UpdateSwimHealth())
        return 1;
    ApproachLinear(mHorzSpeed, 0, FX32_CONST(0.5));
    int t = GetWaterIdleVertSpeed();
    ApproachLinear(mSpeed.y, t, FX32_CONST(0.5));
    if (this->FinishedAnim()) {
        if ((mStateStep & 1) == 0) {
            mPrevAngle.y = mPrevAngle.y + DEG(180);
            mAngle.y = mPrevAngle.y;
        }
        if (this->GetHealth()) {
            if (mIsMetal == 0)
                this->ChangeState(St_Swim);
            else
                this->ChangeState(St_MetalWaterGround);
            mIsTakingDamage = 0;
            if (mHurtDamage)
                mInvincibleTimer = HURT_INVINCIBLE_FRAMES;
        } else {
            Die(PLAYER_DEATH_DROWNED);
            return 1;
        }
    }
    int lim = gWaterHeight - FX32_CONST(80);
    if (mPos.y >= lim && (mClsnFlags & PLAYER_CLSN_GROUND) == 0) {
        if (mSpeed.y >= 0) {
            mPos.y = lim;
            mSpeed.y = 0;
        }
    }
    UpdateWaterCamera();
    AdvanceAnims();
    return 1;
}

int daPly_c::St_HurtWater_Init() {
    extern dCamera_c *gCamera;
    unsigned a = sHurtWaterAnims[mStateStep & 1];
    this->SetAnim(a, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    mStateWork = 0;
    mStateArg = 0;
    mVertAccel = 0;
    mTerminalVelocity = -FX32_CONST(12);
    mSpeed.y = FX32_CONST(16);
    mIsTakingDamage = 1;
    if (mHurtDamage) {
        int b = mStateStep & HURT_SOURCE_MASK;
        if (b == 0 || b == HURT_SOURCE_EFFECT) {
            BlowOffCap();
            DropStar();
        }
    }
    gCamera->StartRollShake();
    return 1;
}

/* Metal Mario walking along the bottom underwater. Losing both the metal and
 * mega caps drops back to the swim state. While mStateWork is 0 the player
 * walks and sinks -- gravity and terminal velocity depend on whether the water
 * surface (gWaterHeight) is more than 0x46000 above (0xd2000 when mega).
 * Landing plays a thud, spawns a splash particle, and either returns to the
 * ground state or starts the landing animation.
 */

int daPly_c::St_MetalWaterWater_Main() {
    extern struct S18b2 gControllerInputsMag[];
    u32 f;
    int v;
    int lim;
    int py;

    if (UpdateSwimHealth() != 0)
        return 1;
    f = mIsMetal;
    if (f == 0 && mIsMega == 0) {
        this->ChangeState(St_Swim);
        return 1;
    }
    if (f != 0)
        ((BgChEvt *)&mMeshClsn)->NotifyCeilingHitFromUnderneath(this);

    if (mStateWork == 0) {
        v = 0;
        if (gControllerInputsMag[gActivePlayerSlot].a != 0) {
            v = ScaleByStickMag(FX32_CONST(20), FX32_CONST(1.0));
            ApproachAngle(&mPrevAngle.y, mDesiredAngleY, 0x20, DEG(22.5), 0x10); // turn 1/32 of the gap, at most 22.5 degrees, at least 16 units
        }
        mAngle.y = mPrevAngle.y;
        ApproachLinear(mHorzSpeed, v, FX32_CONST(0.25));
        py = mPos.y;
        lim = py + FX32_CONST(70);
        if (mIsMega != 0)
            lim = py + FX32_CONST(210);
        if (gWaterHeight > lim) {
            mVertAccel = -FX32_CONST(1.5);
            mTerminalVelocity = -FX32_CONST(20);
        } else {
            mVertAccel = -FX32_CONST(4);
            mTerminalVelocity = -FX32_CONST(75);
        }
        if (mIsAirborne == 0) {
            Sound::PlayBank0(NCS_SE_PT_METAL_LAND_W, mCamSpacePos);
            Vector3 pos = mPos;
            if (mIsMega != 0) {
                pos.y += FX32_CONST(25);
                Particle::System::NewSimple(kPtclMegaGroundPuffWater, pos.x, pos.y, pos.z);
            } else {
                pos.y += FX32_CONST(50);
                Particle::System::NewSimple(kPtclMetalLandPuff, pos.x, pos.y, pos.z);
            }
            if (gControllerInputsMag[gActivePlayerSlot].a != 0) {
                this->ChangeState(St_MetalWaterGround);
            } else {
                mHorzSpeed = 0;
                if (mStateStep != 0)
                    this->SetAnim(PLAYER_ANIM_JMPED, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
                else
                    this->SetAnim(PLAYER_ANIM_LAEND, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
                mStateWork = 1;
            }
        }
    } else {
        if (FinishedAnim() != 0) {
            this->ChangeState(St_MetalWaterGround);
            return 1;
        }
    }
    AdvanceAnims();
    return 1;
}

int daPly_c::St_MetalWaterWater_Init() {
    mIsInAirState = 1;
    mIsUnderwater = 1;
    mIsAirborne = 1;
    mLandSoundPlayed = 0;
    if (mStateStep == 0) {
        SetVertSpeedByCharFactor(FX32_CONST(32));
        this->SetAnim(PLAYER_ANIM_JUMP, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    } else {
        this->SetAnim(PLAYER_ANIM_LAND, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    }
    Sound::PlayBank0(NCS_SE_PT_METAL_JUMP_W, mCamSpacePos);
    mStateWork = 0;
    return 1;
}

int daPly_c::St_MetalWaterGround_Main() {
    extern ControllerInput gControllerInputs[];
    if (UpdateSwimHealth())
        return 1;
    int u703 = mIsMega;
    if ((gWaterHeight - FX32_CONST(80)) < (mPos.y - FX32_CONST(10))) {
        mIsUnderwater = 0;
        this->ChangeState(St_Walk);
        return 1;
    }
    if (gControllerInputs[gActivePlayerSlot].pressed & PLAYER_INPUT_JUMP) {
        mStateStep = 0;
        this->ChangeState(St_MetalWaterWater);
        return 1;
    }
    if (mIsAirborne != 0 && (mPos.y - mGroundY) >= FX32_CONST(50)) {
        mStateStep = 1;
        this->ChangeState(St_MetalWaterWater);
        return 1;
    }
    if(mIsMetal == 0 && u703 == 0){
        this->ChangeState(St_Swim);
        return 1;
    }
    (this)->UpdateMegaWaterSurfaceEffect();
    int approach = 0;
    if (gControllerInputs[gActivePlayerSlot].mag != 0) {
        ApproachAngle(&mPrevAngle.y, mDesiredAngleY, 8, DEG(22.5), DEG(0.703125)); // turn 1/8 of the gap, at most 22.5 degrees, at least 0.7 degrees
        approach = ScaleByStickMag(FX32_CONST(20), FX32_CONST(1.0));
    }
    ApproachLinear(mHorzSpeed, approach, FX32_ONE);
    mAngle.y = mPrevAngle.y;
    if(mIsMega != 0){
        if(mHorzSpeed == 0){
            this->SetAnim(PLAYER_ANIM_SU_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
        }else if(this->IsAnim(PLAYER_ANIM_SU_WAIT) != 0){
            this->SetAnim(PLAYER_ANIM_SU_WALK_START, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
        }else if(this->IsAnim(PLAYER_ANIM_SU_WALK_START) != 0){
            if(this->FinishedAnim() != 0){
                this->SetAnim(PLAYER_ANIM_SU_WALK, PLAYER_ANIM_FLAG_LOOP, gControllerInputs[gActivePlayerSlot].mag * 2, 0);
            }
        }else if(this->IsAnim(PLAYER_ANIM_SU_WALK_START) == 0){
            int v = gControllerInputs[gActivePlayerSlot].mag;
            if(v != 0){
                this->SetAnim(PLAYER_ANIM_SU_WALK, PLAYER_ANIM_FLAG_LOOP, v * 2, 0);
                SpawnMegaFootstep();
            }else{
                this->SetAnim(PLAYER_ANIM_SU_WALK_END, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
            }
        }
    }else if(mHorzSpeed == 0){
        this->SetAnim(PLAYER_ANIM_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
    }else{
        this->SetAnim(PLAYER_ANIM_WALK, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
        int r5 = (int)((((long long)mHorzSpeed << 9) + 0x800) >> 12); // walk anim speed: horizontal speed / 8, rounded
        if(r5 < FX32_CONST(0.25)) r5 = FX32_CONST(0.25);
        dExtFrameCtrl_c &anim =
            *mModels.mBodyModels[this->GetBodyModelID((unsigned char)param1, 0)];
        anim.speed = r5;
        if (mModels.mBodyModels[this->GetBodyModelID((unsigned char)param1, 0)]->WillHitFrame(PLY_FOOTSTEP_FRAME_A) !=
                0 ||
            mModels.mBodyModels[this->GetBodyModelID((unsigned char)param1, 0)]->WillHitFrame(
                PLY_FOOTSTEP_FRAME_B) != 0) {
            Sound_PlayAtWithPitch(NCS_SEQARC_PLAYER, NCS_SE_PT_METAL_WALK_W, &mCamSpacePos, mHorzSpeed);
        }
    }
    AdvanceAnims();
    return 1;
}

int daPly_c::St_MetalWaterGround_Init() {
    dActor_c *p = mHeldObj;
    if (IsHoldingObject(this)) {
        if (IsActorID(p, daPly_ACTOR_MONKEY_STAR) || IsActorID(p, daPly_ACTOR_MONKEY_THIEF)) {
            p->mFlags &= ~ACTOR_FLAG_CARRIED;
            mHeldObj->mFlags &= ~ACTOR_FLAG_HELD;
            mHeldObj = 0;
        }
    }
    Sound::PlayCharVoice(mCharacter, NCS_SE_VO_STOP, mCamSpacePos);
    mVertAccel = -FX32_CONST(1.5);
    mTerminalVelocity = -FX32_CONST(20);
    if (mHorzSpeed >= FX32_CONST(20)) mHorzSpeed = FX32_CONST(20);
    mIsUnderwater = 1;
    return 1;
}

/* While Mega is less than 0x180000 below the water height, spawns the water surface effect
 * at the current speed. Called from St_MetalWaterGround_Main. */
void daPly_c::UpdateMegaWaterSurfaceEffect() {
    if (this->mIsMega == 0)
        return;
    if (this->mPos.y + FX32_CONST(384) <= gWaterHeight)
        return;
    this->SpawnWaterSurfaceEffect(this->mHorzSpeed);
}

int daPly_c::St_Swim_Cleanup() {
    if (mSwimMusicPushed != 0) {
        mSwimMusicPushed = 0;
        EndStateMusic(NCS_BGM_MUTEKI);
    }
    return 1;
}

/* Splits a speed along the swim pitch mPrevAngle.x: *out1 = v * cos, *out2 = -(v * sin), through
 * FX_SinCosTable_. Called by St_Swim_Main. */
void daPly_c::SplitSpeedByPitch(int v, int *out1, int *out2) {
    *out1 = FX_MUL(v, FX_SinCosTable_[((unsigned short)mPrevAngle.x >> 4) * 2 + 1]);
    *out2 = -FX_MUL(v, FX_SinCosTable_[((unsigned short)mPrevAngle.x >> 4) * 2]);
}

/* Starts holding an object underwater: the swim_carry anim. */
int daPly_c::StartSwimCarry() {
    this->SetAnim(PLAYER_ANIM_SWIM_CARRY, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    this->mStateStep = PLAYER_SWIM_STEP_GRAB;
    return PLAYER_SWIM_STEP_GRAB;
}

/* Back to treading water: the paddle_end anim. */
void daPly_c::StartPaddleEnd() {
    SetAnim(PLAYER_ANIM_PADDLE_END, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    mStateStep = PLAYER_SWIM_STEP_IDLE;
    mStateTimer = 0;
}

/* The swim_attack anim, for 16 frames. */
void daPly_c::StartSwimAttackAnim() {
    SetAnim(PLAYER_ANIM_SWIM_ATTACK, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    mStateStep = PLAYER_SWIM_STEP_ATTACK;
    mStateTimer = SWIM_ATTACK_FRAMES;
    mStateWork &= 0xa; // keeps mStateWork bits 1 and 3 only
}

/* St_Swim_Main: the punch collider, for 2 frames before the attack anim. */
void daPly_c::StartSwimAttack() {
    SetPunchAttackClsn();
    mAttackClsn.Clear();
    mAttackClsn.Update();
    mStateTimer = SWIM_ATTACK_START_FRAMES;
    mStateStep = PLAYER_SWIM_STEP_ATTACK_START;
}

/* The second paddle stroke. */
void daPly_c::StartPaddleStroke2() {
    SetAnim(PLAYER_ANIM_PADDLE2, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    mStateStep = PLAYER_SWIM_STEP_STROKE2;
    mStateTimer = SWIM_STROKE2_FRAMES;
}

/* The first paddle stroke and its sound. */
void daPly_c::StartPaddleStroke1() {
    SetAnim(PLAYER_ANIM_PADDLE1, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    mStateStep = PLAYER_SWIM_STEP_STROKE1;
    mStateTimer = SWIM_STROKE1_FRAMES;
    mStateWork &= 0xfe; // clears mStateWork bit 0
    Sound::PlayBank0(NCS_SE_PT_SWIM_HAND, mCamSpacePos);
}

/* Pitch against the floor or ceiling, roll from mAngleXSpeed. */
void daPly_c::UpdateSwimTilt() {
    extern ControllerInput gControllerInputs[];
    unsigned char fl;
    if (mStateStep >= PLAYER_SWIM_STEP_STROKE1) {
        fl = mClsnFlags;
        if (fl & PLAYER_CLSN_GROUND) {
            short before;
            mAngle.x = mPrevAngle.x;
            before = mAngle.x;
            TiltToFloor(0);
            if (before >= mAngle.x)
                ApproachLinear2(mPrevAngle.x, mAngle.x, DEG(2.8125));
        } else if (fl & PLAYER_CLSN_WALL) {
            if (gControllerInputs[gActivePlayerSlot].ny == 0) {
                if (mPrevAngle.x > 0) {
                    short *q = &mPrevAngle.x;
                    *q += DEG(2.8125);
                    if (mPrevAngle.x > 0x3f00) // pitch limit, just under 90 degrees
                        mPrevAngle.x = 0x3f00; // pitch limit, just under 90 degrees
                } else {
                    short *q = &mPrevAngle.x;
                    *q -= DEG(2.8125);
                    if (mPrevAngle.x < -0x3f00) // pitch limit, just under 90 degrees
                        mPrevAngle.x = -0x3f00; // pitch limit, just under 90 degrees
                }
            }
        }
    }
    ApproachLinear2(mAngleXSpeed, mAngle.z, DEG(2.8125));
    mAngle.z = mAngleXSpeed;
}

/* St_Swim_Main: eases the pitch mPrevAngle.x toward the stick-scaled target (steps of 0x100
 * while positive, 0x200 otherwise), settles it against floors and walls, then derives the body
 * tilt mAngle.x (6/10 diving, 10/8 rising) and the model offsets from it. */
void daPly_c::UpdateSwimPitch() {
    short lim, v, w, a;
    int step, idx;

    lim = (short)FX_MUL(gControllerInputsNy[gActivePlayerSlot].f0, -0x3f00); // pitch limit, just under 90 degrees
    lim &= 0xfff0; // clear the low nibble (the table lookup uses idx = angle >> 4)

    step = mPrevAngle.x > 0 ? DEG(1.40625) : DEG(2.8125);
    if (mPrevAngle.x < lim) {
        mPrevAngle.x += step;
        if (mPrevAngle.x > lim)
            mPrevAngle.x = lim;
    } else if (mPrevAngle.x > lim) {
        mPrevAngle.x -= step;
        if (mPrevAngle.x < lim)
            mPrevAngle.x = lim;
    }

    UpdateSwimTilt();

    v = mPrevAngle.x;
    if (v < 0)
        mAngle.x = v * 6 / 10; // 60 percent of the pitch when it is negative
    else
        mAngle.x = v * 10 / 8; // 125 percent of the pitch when it is positive

    mModelOffsetY = 0;
    w = mAngle.x;
    if (w >= 0)
        mModelOffsetY = FX_MUL(w, FX32_CONST(12));

    a = (short)(mAngle.x - DEG(45));
    if (a < -DEG(45)) a = -DEG(45);
    if (a > 0) a = 0;
    idx = (u16)(short)(a * 2) >> 4;
    mModelOffsetZ = FX_SinCosTable_[idx * 2 + 1] * -0x30; // 48 fx32 units per sine unit
}

void daPly_c::UpdateSwimTurn() {
    extern ControllerInput gControllerInputs[];
    typedef short s16;
    int ip = sCharacterSwimTurnSpeeds[param1];
    int a = FX_MUL(ip, 0x320); // 0.195 x the character swim turn speed
    int c = (int)((((long long)ip << 7) + 0x800) >> 12); // ip * 128 in fx32, rounded
    s16 step = (s16)((((long long)ip << 5) + 0x800) >> 12); // ip * 32 in fx32, rounded
    int b = FX_MUL(ip, 0x240); // 0.141 x the character swim turn speed
    int e = gControllerInputs[gActivePlayerSlot].nx;
    s16 target = (s16)FX_MUL(-b, e);

    if (mPrevVertSpeed == 0) {
        step = (s16)((((long long)ip << 6) + 0x800) >> 12); // ip * 64 in fx32, rounded (not pitching)
        target = (s16)FX_MUL(-a, e);
    }

    if (target > 0) {
        if (mAngleYSpeed < 0) {
            s16 *q = &mAngleYSpeed;
            *q = *q + SWIM_TURN_ACCEL;
            if (mAngleYSpeed > c)
                mAngleYSpeed = c;
        } else {
            ApproachLinear2(mAngleYSpeed, target, step);
        }
    } else if (target < 0) {
        if (mAngleYSpeed > 0) {
            s16 *q = &mAngleYSpeed;
            *q = *q - SWIM_TURN_ACCEL;
            if (mAngleYSpeed < -c)
                mAngleYSpeed = -c;
        } else {
            ApproachLinear2(mAngleYSpeed, target, step);
        }
    } else {
        ApproachLinear2(mAngleYSpeed, 0, SWIM_TURN_ACCEL);
    }

    {
        s16 *q = &mAngle.y;
        *q = *q + mAngleYSpeed;
    }
    mAngle.z = -(mAngleYSpeed << 3);
    mPrevAngle.y = mAngle.y;
}

/* Swimming, per frame. The metal cap sends the player to the metal
 * underwater state, zero health drowns him (Die(8)), and leaving the water
 * drops him into Fall. mStateStep is the stroke phase:
 *   0  just dived in: brake to a stop, then idle with a 30-frame grace
 *   1  idle paddle; the anim speeds up with pitch and turning. B starts a
 *      grab, A or the dash button (0x800) a stroke
 *   2  breaststroke toward full swim speed; let go early and it ends in a
 *      glide, hold on and it becomes a flutter kick
 *   3  flutter kick while the button stays down
 *   4  glide out of the stroke, then back to 1
 *   5  two frames, then the grab
 *   6  grab: the attack collider is live on frames 5-7; holding something
 *      when the anim ends goes to 8
 *   7  picked something up (StartSwimCarry); 8 when the anim ends
 *   8  swimming with it: faster, music 0x33, at most 240 frames; B throws
 *   9  throw: let go on frame 13
 * The stroke speed then becomes the horizontal and vertical speeds.
 */
int daPly_c::St_Swim_Main() {
    extern int *SurfaceInfo_GetNormal(int);
    extern ControllerInput gControllerInputs[];
    /* Raw on purpose: gDebugSettings (untyped arm9 .bss, 8 TUs) has no recovered layout. */
    extern char gDebugSettings[];
    int t4;
    Vector3 pos;
    int* fr;
    int ang;
    Vector3 out;
    Vector3 vec;
    short yaw;
    int speedStep;
    unsigned short a4;
    int strokeStep;
    int targetSpeed;
    s32 t5;

    if (mIsMetal != 0) {
        this->ChangeState(St_MetalWaterGround);
        return 1;
    }
    if (this->GetHealth() == 0) {
        Die(PLAYER_DEATH_DROWNED);
        return 1;
    }
    if (this->IsWaterBelowSurface() == 0) {
        mIsUnderwater = 0;
        this->ChangeState(St_Fall);
        return 1;
    }
    mPeakY = mPos.y;
    if (UpdateSwimHealth() != 0)
        return 1;

    t4 = (gControllerInputs[gActivePlayerSlot].held) & (PLAYER_INPUT_DASH | PLAYER_INPUT_JUMP);
    mAngleXSpeed = mAngle.z;
    UpdateSwimTurn();
    UpdateSwimPitch();

    if (mJumpComboTimer != 0) {
        pos = mPos;
        pos.y += FX32_CONST(50);
        mParticle3 = Particle::System::NewCheckWater(mParticle3, kPtclSwimTrail, pos.x, pos.y, pos.z, 0);
    }

    if (mPrevVertSpeed == 0 && mMeshClsn.IsOnGround() != 0) {
        fr = SurfaceInfo_GetNormal((int)&mMeshClsn.GetFloorResult()->surface);
        ang = fr[1];
        if (ang < DEG(10.02) && ang > DEG(5.625) && mPos.y >= mWaterSurfaceY - FX32_CONST(200)) {
            int at;
            mPos.y = mPreClsnPos.y - FX32_CONST(8);
            at = cstd::atan2(fr[0], fr[2]);
            vec.x = 0;
            vec.y = 0;
            at = at + DEG(180);
            yaw = (short)at;
            vec.z = (*(int *)((char *)gDebugSettings + DEBUG_SETTING_SLOPE_PUSH)) << 0xc;
            Vec3_RotateYAndTranslate(&out, &mPos, yaw, &vec);
            mPos.x = out.x;
            mPos.y = out.y;
            mPos.z = out.z;
        }
    }

    switch (mStateStep) {
    case PLAYER_SWIM_STEP_ENTER:
        mPrevAngle.x = -DEG(90);
        mPrevAngle.z = 0;
        mAngle.x = 0;
        mAngle.z = 0;
        mAngleYSpeed = 0;
        ApproachLinear(mPrevVertSpeed, 0, FX32_CONST(5));
        if (this->IsAnim(PLAYER_ANIM_SWIM_WAIT) == 0 && this->FinishedAnim() != 0) {
            this->SetAnim(PLAYER_ANIM_SWIM_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
        }
        if (mPrevVertSpeed == 0) {
            mStateStep = PLAYER_SWIM_STEP_IDLE;
            mPrevAngle.x = 0;
            mStateTimer = SWIM_IDLE_GRACE_FRAMES;
        }
        break;
    case PLAYER_SWIM_STEP_IDLE:
        speedStep = FX32_CONST(0.5);
        if (mStateTimer != 0)
            speedStep = FX32_CONST(0.125);
        ApproachLinear(mPrevVertSpeed, 0, speedStep);
        if (this->IsAnim(PLAYER_ANIM_SWIM_WAIT) == 0) {
            if (this->FinishedAnim() != 0) {
                this->SetAnim(PLAYER_ANIM_SWIM_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
            }
        } else if (mAngle.x >= DEG(22.5)) {
            dExtFrameCtrl_c &anim =
                *mModels.mBodyModels[this->GetBodyModelID((unsigned char)param1, 0)];
            if (anim.speed != FX32_CONST(3)) {
                dExtFrameCtrl_c &again =
                    *mModels.mBodyModels[this->GetBodyModelID((unsigned char)param1, 0)];
                again.speed = FX32_CONST(3);
            }
        } else if (mAngleYSpeed != 0) {
            dExtFrameCtrl_c &anim =
                *mModels.mBodyModels[this->GetBodyModelID((unsigned char)param1, 0)];
            if (anim.speed != FX32_CONST(2)) {
                dExtFrameCtrl_c &again =
                    *mModels.mBodyModels[this->GetBodyModelID((unsigned char)param1, 0)];
                again.speed = FX32_CONST(2);
            }
        } else {
            dExtFrameCtrl_c &anim =
                *mModels.mBodyModels[this->GetBodyModelID((unsigned char)param1, 0)];
            if (anim.speed != FX32_ONE) {
                dExtFrameCtrl_c &again =
                    *mModels.mBodyModels[this->GetBodyModelID((unsigned char)param1, 0)];
                again.speed = FX32_ONE;
            }
        }
        if (TryEnterWaterJumpState() != 0)
            return 1;
        if ((gControllerInputs[gActivePlayerSlot].pressed) & PLAYER_INPUT_ATTACK) {
            StartSwimAttack();
        } else if (t4 != 0) {
            StartPaddleStroke1();
        }
        break;
    case PLAYER_SWIM_STEP_STROKE1:
        a4 = mStateTimer;
        if (a4 >= 0xa) // first 5 frames of the stroke: gentle push
            strokeStep = FX32_CONST(0.5);
        else if (a4 <= 4) // last 4 frames of the stroke: strong push
            strokeStep = FX32_CONST(1.5);
        else
            strokeStep = 0;
        ApproachLinear(mPrevVertSpeed, ScaleSwimSpeed(FX32_CONST(16)), strokeStep);
        if (mStateTimer < 10 && t4 == 0) { // from the last 10 frames on, mStateWork bit 0 marks the stroke as running out
            mStateWork |= 1;
        }
        if (mStateTimer == 0 && this->IsAnim(PLAYER_ANIM_PADDLE1) != 0 && this->FinishedAnim() != 0) {
            if (!(mStateWork & 1)) {
                mStateStep = PLAYER_SWIM_STEP_KICK;
            } else {
                StartPaddleStroke2();
            }
        }
        break;
    case PLAYER_SWIM_STEP_KICK:
        ApproachLinear(mPrevVertSpeed, ScaleSwimSpeed(FX32_CONST(12)), FX32_CONST(0.125));
        if (TryEnterWaterJumpState() != 0)
            return 1;
        if (t4 != 0) {
            this->SetAnim(PLAYER_ANIM_SWIM, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
            if (mModels.mBodyModels[this->GetBodyModelID((unsigned char)param1, 0)]->WillHitFrame(
                    0) != 0) {
                Sound::PlayBank0(NCS_SE_PT_SWIM_FOOT, mCamSpacePos);
            }
        } else {
            StartPaddleStroke2();
        }
        break;
    case PLAYER_SWIM_STEP_STROKE2:
        ApproachLinear(mPrevVertSpeed, 0, FX32_CONST(0.25));
        if (TryEnterWaterJumpState() != 0)
            return 1;
        if (mStateTimer == 0 && t4 != 0) {
            StartPaddleStroke1();
        }
        if (this->FinishedAnim() != 0 && this->IsAnim(PLAYER_ANIM_PADDLE2) != 0) {
            StartPaddleEnd();
        }
        break;
    case PLAYER_SWIM_STEP_ATTACK_START:
        if (mStateTimer == 0) {
            StartSwimAttackAnim();
        }
        break;
    case PLAYER_SWIM_STEP_ATTACK:
        SetFirstPunchAttackClsn();
        targetSpeed = ScaleSwimSpeed(FX32_CONST(16));
        a4 = mStateTimer;
        if (a4 >= 5) // timer still above 4: full 1.0 speed step
            speedStep = FX32_CONST(1.0);
        else if (a4 == 0) {
            speedStep = FX32_CONST(0.5);
            targetSpeed = 0;
        } else
            speedStep = 0;
        ApproachLinear(mPrevVertSpeed, targetSpeed, speedStep);
        if (this->FinishedAnim() != 0) {
            if (IsHoldingObject(this)) {
                mStateStep = PLAYER_SWIM_STEP_CARRY;
                mStateTimer = SWIM_CARRY_FRAMES;
                mHeldObj->mFlags |= ACTOR_FLAG_CARRIED;
                this->SetAnim(PLAYER_ANIM_PADDLE_CARRY, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
            } else {
                StartPaddleEnd();
            }
        }
        mAttackClsn.Clear();
        {
            dExtFrameCtrl_c &anim =
                *mModels.mBodyModels[this->GetBodyModelID((unsigned char)param1, 0)];
            t5 = ((unsigned int)anim.currFrame << 4) >> 0x10;
        }
        if (t5 >= SWIM_ATTACK_CLSN_FIRST_FRAME && t5 <= SWIM_ATTACK_CLSN_LAST_FRAME) {
            mAttackClsn.Update();
        }
        break;
    case PLAYER_SWIM_STEP_GRAB:
        if (this->FinishedAnim() != 0) {
            mStateStep = PLAYER_SWIM_STEP_CARRY;
            mStateTimer = SWIM_CARRY_FRAMES;
            this->SetAnim(PLAYER_ANIM_PADDLE_CARRY, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
            mHeldObj->mFlags |= ACTOR_FLAG_CARRIED;
            StartStateMusic(NCS_BGM_MUTEKI);
            mSwimMusicPushed = 1;
        }
        break;
    case PLAYER_SWIM_STEP_CARRY:
        ApproachLinear(mPrevVertSpeed, ScaleSwimSpeed(FX32_CONST(30)), FX32_CONST(0.25));
        if ((gControllerInputs[gActivePlayerSlot].pressed) & PLAYER_INPUT_ATTACK) {
            this->SetAnim(PLAYER_ANIM_SWIM_THROW, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
            mStateStep = PLAYER_SWIM_STEP_THROW;
            EndStateMusic(NCS_BGM_MUTEKI);
        }
        if (mStateTimer == 0 || !IsHoldingObject(this)) {
            ReleaseHeldActor();
            StartPaddleEnd();
            EndStateMusic(NCS_BGM_MUTEKI);
            mSwimMusicPushed = 0;
        }
        if (mModels.mBodyModels[this->GetBodyModelID((unsigned char)param1, 0)]->WillHitFrame(0) !=
            0) {
            Sound::PlayBank0(NCS_SE_PT_SWIM_FOOT, mCamSpacePos);
        }
        break;
    case PLAYER_SWIM_STEP_THROW:
        if (mModels.mBodyModels[this->GetBodyModelID((unsigned char)param1, 0)]->WillHitFrame(
                SWIM_THROW_RELEASE_FRAME) != 0) {
            ThrowHeldObj();
        }
        if (this->FinishedAnim() != 0) {
            StartPaddleEnd();
        }
        break;
    }

    SplitSpeedByPitch(mPrevVertSpeed, &mHorzSpeed, &mSpeed.y);
    {
        int *pa8 = (int *)((unsigned int)(&mSpeed.y));
        *pa8 = *pa8 + GetWaterIdleVertSpeed();
    }
    if (UpdateSwimWaterSurface() != 0)
        return 1;
    AdvanceAnims();
    return 1;
}

int daPly_c::TryEnterWaterJumpState() {
    typedef unsigned char u8;
    typedef unsigned short u16;
    extern struct S18b gControllerInputsPressed[];
    Vector3 a1, a2, b1, b2, nrm;
    int ok;

    if (!(gControllerInputsPressed[gActivePlayerSlot].f0 & PLAYER_INPUT_JUMP)) return 0;
    if (IsHeadUnderwater())
        return 0;

    dBgCh_Lin rl1;
    a1.x = mPos.x;
    a1.y = mPos.y;
    a1.z = mPos.z;
    a2.x = mPos.x;
    a2.y = mPos.y;
    a2.z = mPos.z;
    a1.y += FX32_CONST(80);
    a2.y += FX32_CONST(150);
    rl1.SetObjAndLine(a1, a2, this);
    if (rl1.DetectClsn()) {
        return 0;
    }

    ok = 0;
    if (gControllerInputsNy[gActivePlayerSlot].f0 >= FX32_CONST(0.625)) {
        ok = 1;
    } else {
        int ax, bz, bx, az, by, ay;
        u16 ang = mAngle.y;

        dBgCh_Lin rl2;
        ax = mPos.x;
        az = mPos.z;
        ay = mPos.y + FX32_CONST(50);
        b1.x = ax;
        b1.y = ay;
        b1.z = az;
        bz = mPos.z + FX_SinCosTable_[(ang >> 4) * 2 + 1] * 0x64; // 100 units ahead
        bx = mPos.x + FX_SinCosTable_[(ang >> 4) * 2] * 0x64; // 100 units ahead
        by = mPos.y + FX32_CONST(50);
        b2.x = bx;
        b2.y = by;
        b2.z = bz;
        rl2.SetObjAndLine(b1, b2, this);
        if (rl2.DetectClsn()) {
            rl2.surface.CopyNormalTo(nrm);
            if (nrm.y == 0) {
                if (AngleDiff(cstd::atan2(nrm.x, nrm.z), mAngle.y) >= DEG(112.5))
                    ok = 1;
            }
        }
    }

    if (ok == 1) {
        mIsUnderwater = 0;
        ChangeState(St_WaterJump);
        return 1;
    }
    return 0;
}

int daPly_c::St_Swim_Init() {
    extern dCamera_c *gCamera;
    ReleaseHeldActor();
    Sound::PlayCharVoice(mCharacter, NCS_SE_VO_STOP, mCamSpacePos);
    this->SetAnim(PLAYER_ANIM_SWIM_IN, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    mStateStep = PLAYER_SWIM_STEP_ENTER;
    mVertAccel = 0;
    mTerminalVelocity = -FX32_CONST(12);
    mIsUnderwater = 1;
    gCamera->SetWaterSurfaceState(mPlayerNo);
    mPrevVertSpeed = mSpeed.y;
    mHorzSpeed = 0;
    mSpeed.y = 0;
    mAngleYSpeed = 0;
    mStateWork = 0;
    mStateArg = 0;
    mJumpComboTimer = 0;
    return 1;
}

/* recovered: shared common types */

inline u32 Particle::System::NewBubble(const Vector3 &pos) {
    return NewBubble(pos.x, pos.y, pos.z);
}

/* St_Swim_Main: holds the player at gWaterHeight - 0x50000 (clamps a rising player to it, and
 * leaves the water for the walk state when standing on the floor above it), plays sound 0x17 and
 * the surface effect while the head is out, and drips bubbles with sound 0xb while body
 * transform 15 is under water. */
int daPly_c::UpdateSwimWaterSurface() {
    int y, threshold;
    Vector3 pos;

    threshold = gWaterHeight - FX32_CONST(80);
    y = mPos.y;
    if (y >= threshold) {
        if ((mClsnFlags & PLAYER_CLSN_GROUND) == 0) {
            if (mSpeed.y >= 0) {
                mPos.y = threshold;
                mSpeed.y = 0;
            }
        } else {
            if (threshold < y - FX32_CONST(10)) {
                mIsUnderwater = 0;
                ChangeState(St_Walk);
                return 1;
            }
        }
    }

    if (IsHeadUnderwater() == 0) {
        if (mStateArg == 0) {
            mStateArg |= 1;
            Sound::PlayBank0(NCS_SE_PT_FACE_UP, mCamSpacePos);
            mParticle1 = 0;
        }
        SpawnWaterSurfaceEffect(mPrevVertSpeed);
    } else {
        mStateArg = 0;
    }
    UpdateWaterCamera();

    {
        u32 idx = GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0);
        dExtAnmModel_c *m1 = mModels.mBodyModels[idx];
        Matrix4x3 *base;
        u32 idx2;
        dExtAnmModel_c *m2;
        base = &m1->data.transforms[PLY_BONE_HEAD];
        idx2 = GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0);
        m2 = mModels.mBodyModels[idx2];
        MTX_MultVec43(&base->t, &m2->mat4x3, &pos);
    }
    Vec3_LslInPlace(&pos, 3); // multiplied by 8: the joint position is kept at 1/8 scale

    if (pos.y < gWaterHeight - FX32_CONST(30)) {
        Particle::System::NewBubble(pos);
        if (mStateWaitTimer == 0) {
            Sound::PlayBank3(NCS_SE_SCT_BIGBUBBLE, mCamSpacePos);
            mStateWaitTimer = BUBBLE_SOUND_COOLDOWN_FRAMES;
        }
    }
    return 0;
}

/* Swim state only: pins mPos.y to at most gWaterHeight - 0x50000 unless standing on ground, and
 * pushes the player down 0x4000 a frame when the ceiling line above (0x50000 to 0x96000) leaves
 * less than 0x82000 of headroom. Caller: UpdatePosWithSurfaceForces. */
void daPly_c::ClampSwimHeight() {
    Vector3 v1, v2;

    if (!IsState(St_Swim))
        return;

    if (mPos.y >= gWaterHeight - FX32_CONST(80)) {
        if (!mMeshClsn.IsOnGround())
            mPos.y = gWaterHeight - FX32_CONST(80);
    }

    dBgCh_Lin rl;
    v1.x = mPos.x;
    v1.y = mPos.y;
    v1.z = mPos.z;
    v2.x = mPos.x;
    v2.y = mPos.y;
    v2.z = mPos.z;
    v1.y += FX32_CONST(80);
    v2.y += FX32_CONST(150);
    rl.SetObjAndLine(v1, v2, this);
    if (rl.DetectClsn()) {
        ::Vector3 cp = rl.GetClsnPos();
        if (mPos.y >= cp.y - FX32_CONST(130)) {
            mPos.y -= FX32_CONST(4);
            if (mPos.y < cp.y - FX32_CONST(130))
                mPos.y = cp.y - FX32_CONST(130);
        }
    }
}

void daPly_c::SpawnWaterSurfaceEffect(int moving) {
    Vector3 pos(mPos.x, gWaterHeight + FX32_CONST(3), mPos.z);

    if (mIsMega != 0) {
        if (moving != 0) {
            mWaterMoveParticle = Particle::System::NewFitWater(
                mWaterMoveParticle, kPtclMegaWaterSurfaceMove, pos.x, pos.y, pos.z, 0);
        } else {
            mWaterStillParticle = Particle::System::NewFitWater(
                mWaterStillParticle, kPtclMegaWaterSurfaceStill, pos.x, pos.y, pos.z, 0);
        }
    } else {
        if (moving != 0) {
            mWaterMoveParticle = Particle::System::NewFitWater(
                mWaterMoveParticle, kPtclWaterSurfaceMove, pos.x, pos.y, pos.z, 0);
        } else {
            mWaterStillParticle = Particle::System::NewFitWater(
                mWaterStillParticle, kPtclWaterSurfaceStill, pos.x, pos.y, pos.z, 0);
        }
    }
}

void daPly_c::SpawnWaterSplash() {
    Vector3 v = mPos;
    int effectID;

    v.y = gWaterHeight + FX32_CONST(75);
    effectID = kPtclWaterEntryRaised;
    if (mIsMega)
        effectID = kPtclMegaWaterEntryRaised;
    Particle::System::NewFitWaterRaised(0, effectID, v.x, v.y, v.z, 0);

    v.y = gWaterHeight + FX32_CONST(3);
    effectID = kPtclWaterEntrySurface;
    if (mIsMega)
        effectID = kPtclMegaWaterEntrySurface;
    Particle::System::NewFitWater(0, effectID, v.x, v.y, v.z, 0);

    if (mIsMega)
        mParticle1 = Particle::System::NewCheckWaterRipple(mParticle1, kPtclMegaSplash, mPos.x,
                                                           gWaterHeight, mPos.z, 0);
    else
        Particle::System::NewBigSplash(mPos.x, gWaterHeight, mPos.z);

    if (mIsMega)
        Sound::PlayBank0(NCS_SE_PT_BIG_DIVE, mCamSpacePos);
    else
        Sound::PlayBank0(NCS_SE_PT_DIVE_WATER, mCamSpacePos);
}

/* Vertical speed while treading water: 0x1800 (up) when less than 0x1f4000 below the surface
 * level, otherwise a sink rate scaled from sCharacterWaterSinkSpeeds[param1]. Used by St_Swim_Main,
 * St_HurtWater_Main, St_Swallow_Main and the no-control underwater idle. */
int daPly_c::GetWaterIdleVertSpeed() {
    int v;
    if (gWaterHeight - FX32_CONST(80) - mPos.y < FX32_CONST(500))
        return FX32_CONST(1.5);
    v = sCharacterWaterSinkSpeeds[param1];
    return -(int)((((long long)v << 13) + 0x800) >> 12); // sink speed: twice the character's table value, rounded, negated
}

/* Deeper than 0x8c below the water surface: N64's update_mario_health
 * recovers health only above waterLevel - 140. */
int daPly_c::IsHeadUnderwater() {
    return gWaterHeight - FX32_CONST(80) >= mPos.y + FX32_CONST(60);
}

/* Hysteresis for the swim camera, toggling mStateWork bit 2: SetWaterSurfaceState when
 * less than 0x64000 below gWaterHeight - 0x50000, SetUnderwaterState past 0x12c000. */
void daPly_c::UpdateWaterCamera() {
    extern dCamera_c *gCamera;
    dCamera_c *g = gCamera;

    if (mStateWork & WATER_CAMERA_UNDERWATER) {
        if (gWaterHeight - FX32_CONST(80) - mPos.y >= FX32_CONST(100))
            return;
        g->SetWaterSurfaceState(mPlayerNo);
        mStateWork ^= WATER_CAMERA_UNDERWATER;
    } else {
        if (gWaterHeight - FX32_CONST(80) - mPos.y <= FX32_CONST(300))
            return;
        g->SetUnderwaterState(mPlayerNo);
        mStateWork |= WATER_CAMERA_UNDERWATER;
    }
}

/* Health while swimming, as N64's update_mario_health does it: near the
 * surface it comes back (0x100 every 15 frames); deeper, or anywhere in
 * sublevels 0x13, 0x14 and 0x30, the air counter runs and every 240 frames
 * costs 0x100. Those three sublevels follow N64's snow-terrain rule: no
 * recovery and a drain three times as fast (80 frames). Running out of
 * health this way drowns the player, Die(7), and returns 1. Metal, Mega,
 * no-control and an ongoing hit are exempt. */
int daPly_c::UpdateSwimHealth() {
    int snowWater;
    int drainPeriod;

    if (mIsNoControl != 0 || mIsMetal != 0 || mIsMega != 0 || mIsTakingDamage != 0)
        return 0;

    snowWater = 0;
    if (gCurrentSublevel == SUBLEVEL_SNOW_LAND || gCurrentSublevel == SUBLEVEL_SNOW_KAMA || gCurrentSublevel == SUBLEVEL_EX_W_MAP)
        snowWater = 1;

    if (IsHeadUnderwater() == 0 && snowWater == 0) {
        mAirDrainCounter = 0;
        if (mWalkTimer == 0) {
            Heal(PLAYER_HEALTH_UNIT);
            mWalkTimer = AIR_REFILL_TIMER_FRAMES;
        }
        return 0;
    }

    drainPeriod = AIR_DRAIN_PERIOD_FRAMES;
    if (snowWater != 0)
        drainPeriod = AIR_DRAIN_PERIOD_SNOW_WATER_FRAMES;

    if (GetHealth() <= LOW_HEALTH_ALARM_MAX) {
        mSurfaceSoundHandle = Sound::PlayLong(mSurfaceSoundHandle, NCS_SEQARC_SYSTEM, NCS_SE_SYS_ALARM_LV, mCamSpacePos, 0);
    }

    {
        u16 *p = &mAirDrainCounter;
        *p = *p + 1;
    }

    if (mAirDrainCounter >= drainPeriod) {
        mAirDrainCounter = 0;
        if (TakeDamage(PLAYER_HEALTH_UNIT, 0) != 0) {
            DropHeldObj();
            Die(PLAYER_DEATH_OUT_OF_AIR);
            return 1;
        }
    }
    return 0;
}

/* FX_MUL(speed, sCharacterSwimSpeedFactors[param1]), the per-character swim speed factor. Every
 * caller is a St_Swim_Main speed target. */
fx32 daPly_c::ScaleSwimSpeed(fx32 a) {
    fx32 t = sCharacterSwimSpeedFactors[param1];
    return FX_MUL(a, t);
}

/* St_Swim_Main: whether there is still water above the player; finds the surface again when it
 * is lost. */
int daPly_c::IsWaterBelowSurface() {
    Vector3 v;
    int y = mPos.y;
    int g = gWaterHeight;
    if (g < y - FX32_CONST(100))
        return 0;
    {
        int d = g - y;
        if (d < 0)
            d = -d;
        if (d >= FX32_CONST(200))
            return 1;
    }
    dBgCh_Gnd rg;
    {
        int z = mPos.z;
        int yy = gWaterHeight + FX32_CONST(200);
        int x = mPos.x;
        v.x = x;
        v.y = yy;
        v.z = z;
    }
    rg.StartDetectingWater();
    rg.StopDetectingOrdinary();
    rg.SetObjAndPos(v, this);
    if (rg.DetectClsn() != 0 && SurfaceInfo_TestFlag0x20((int *)&rg.surface) != 0) {
        return 1;
    }
    v.y = gLevelMaxY;
    rg.StartDetectingWater();
    rg.StopDetectingOrdinary();
    rg.SetObjAndPos(v, this);
    if (rg.DetectClsn() != 0 && SurfaceInfo_TestFlag0x20((int *)&rg.surface) != 0) {
        mWaterSurfaceY = rg.clsnY;
        gWaterHeight = mWaterSurfaceY;
        return 1;
    }
    if (gCurrentSublevel == SUBLEVEL_METAL_SWITCH) {
        mWaterSurfaceY = PLY_NO_FLOOR_Y;
        gWaterHeight = mWaterSurfaceY;
        return 0;
    }
    return 1;
}

/* While rising: grabs a ceiling grate (St_CeilingGrate) or bonks the actor above
 * (OnHitFromUnderneath). */
int daPly_c::CheckCeilingHit() {
    Vector3 v1, v2;
    int lim;

    dBgCh_Lin line;
    if (!IsInAir() || mIsUnderwater != 0 || mSpeed.y <= 0 || IsState(St_CeilingGrate) ||
        mIsMega != 0 || mIsTakingDamage != 0 || mIsNoControl != 0) {
        return 0;
    }

    v1.x = mPos.x;
    int y1 = mPos.y;
    v1.y = y1;
    v1.z = mPos.z;
    v2.x = mPos.x;
    int y2 = mPos.y;
    v2.y = y2;
    v2.z = mPos.z;
    v1.y = y1 + FX32_CONST(100);
    v2.y = y2 + FX32_CONST(150);
    lim = FX32_CONST(140);
    if (IsHoldingObject(this)) {
        if (param1 == PLAYER_CHAR_WARIO) {
            v2.y += FX32_CONST(50);
            lim = FX32_CONST(180);
        }
    }
    line.StopIgnoringVanishSurfaces();
    if (mIsVanish != 0)
        line.StartIgnoringVanishSurfaces();
    line.SetObjAndLine(v1, v2, this);
    if (line.DetectClsn()) {
        ::Vector3 cp = line.GetClsnPos();
        if (line.surface.clps.GetSurfaceType() == SURFACE_TYPE_HANG_CEILING) {
            if (!IsHoldingObject(this)) {
                ChangeState(St_CeilingGrate);
                mPos.y = cp.y - FX32_CONST(120);
                return 1;
            }
        }
        {
            int d = cp.y - mPos.y;
            if (d < 0) d = -d;
            if (d < lim) {
                mSpeed.y = -FX32_ONE;
                mClsnFlags |= PLAYER_CLSN_HEAD_BONK;
                dBgPi hit(line);
                dActor_c *a = dActor_c::FindWithID(hit.GetClsnID());
                if (a)
                    a->OnHitFromUnderneath(*this);
            }
        }
    }
    return 0;
}

int daPly_c::GetCeilingGrateY() {
    extern dCamera_c *gCamera;
    Vector3 v1;
    Vector3 v2;
    dBgCh_Lin line;
    v1.x = mPos.x;
    int y1 = mPos.y;
    v1.y = y1;
    v1.z = mPos.z;
    v2.x = mPos.x;
    int y2 = mPos.y;
    v2.y = y2;
    v2.z = mPos.z;
    v1.y = y1 + FX32_CONST(100);
    v2.y = y2 + FX32_CONST(180);
    line.SetObjAndLine(v1, v2, this);
    if (line.DetectClsn()) {
        if (line.surface.clps.GetSurfaceType() == SURFACE_TYPE_HANG_CEILING) {
            ::Vector3 clsnPos = line.GetClsnPos();
            dCamera_c *cam = gCamera;
            int t = line.surface.clps.GetCameraBehavior();
            cam->SetRiseSlopeFlag(mPlayerNo, t);
            int ret = clsnPos.y;
            return ret;
        }
    }
    return (int)PLY_NO_FLOOR_Y;
}

/* St_CeilingGrate_Main: while the stick is held, accelerates mHorzSpeed toward a stick-scaled
 * speed (up to 0x8000) and turns mAngle.y toward the stick direction. */
void daPly_c::UpdateCeilingGrateMove() {
    extern ControllerInput gControllerInputs[];
    if (gControllerInputs[gActivePlayerSlot].mag == 0)
        return;
    ApproachLinear(mHorzSpeed, ScaleByStickMag(FX32_CONST(8), FX32_CONST(2)), FX32_ONE);
    ApproachAngle(&mPrevAngle.y, mDesiredAngleY, 0x10, DEG(22.5), DEG(2.8125)); // turn 1/16 of the gap, at most 22.5 degrees, at least 2.8125 degrees
    mAngle.y = mPrevAngle.y;
}

void daPly_c::StopMoving() {
    mVertAccel = 0;
    mSpeed.y = 0;
    mHorzSpeed = 0;
}

int daPly_c::St_CeilingGrate_Main() {
    extern ControllerInput gControllerInputs[];
    int r4;
    int spd;

    r4 = GetCeilingGrateY();
    if (r4 == PLY_NO_FLOOR_Y) {
        mPos = mPreClsnPos;
        r4 = mPos.y + FX32_CONST(144);
    }

    {
        if ((gControllerInputs[gActivePlayerSlot].held & PLAYER_INPUT_JUMP) == 0) {
            this->ChangeState(St_Walk);
            return 1;
        }
        if (gControllerInputs[gActivePlayerSlot].pressed & PLAYER_INPUT_CROUCH) {
            if (HasSwallowableMouthObj() != 0)
                this->ChangeState(St_Swallow);
            else
                this->ChangeState(St_GroundPound);
            return 1;
        }
        if (gControllerInputs[gActivePlayerSlot].cnt != 0)
            gControllerInputs[gActivePlayerSlot].cnt = 5; // keeps the stick counter at 5 while it is running
    }

    switch (mStateStep) {
    case CEILING_GRATE_STEP_GRAB:
        StopMoving();
        if (this->FinishedAnim() != 0) {
            mStateStep = CEILING_GRATE_STEP_HANG;
            this->SetAnim(sCeilingGrateAnims[mStateWork & 1], PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
        }
        {
            dExtFrameCtrl_c &anim = *mModels.mBodyModels[this->GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0)];
            if ((u32)(anim.currFrame << 4) >> 0x10 < 0x21) // stays in the grab anim until frame 0x21
                break;
        }
    case CEILING_GRATE_STEP_HANG:
        StopMoving();
        if (gControllerInputs[gActivePlayerSlot].mag != 0) {
            mStateWork ^= 1;
            mStateStep = CEILING_GRATE_STEP_MOVE;
            spd = mHorzSpeed >> 3;
            if (spd < FX32_CONST(0.5))
                spd = FX32_CONST(0.5);
            this->SetAnim(sCeilingGrateAnims[(mStateWork & 1) + 2], PLAYER_ANIM_FLAG_ONCE, spd, 0); // anims 2 and 3 of sCeilingGrateAnims are the moving ones
        }
        break;
    case CEILING_GRATE_STEP_MOVE:
        UpdateCeilingGrateMove();
        spd = mHorzSpeed >> 3;
        if (spd < FX32_CONST(0.5))
            spd = FX32_CONST(0.5);
        {
            dExtFrameCtrl_c &anim = *mModels.mBodyModels[this->GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0)];
            anim.speed = spd;
        }
        if (this->FinishedAnim() != 0) {
            Sound::PlayBank0(NCS_SE_PT_UNTEI, mCamSpacePos);
            if (gControllerInputs[gActivePlayerSlot].mag != 0) {
                mStateWork ^= 1;
                this->SetAnim(sCeilingGrateAnims[(mStateWork & 1) + 2], PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0); // anims 2 and 3 of sCeilingGrateAnims are the moving ones
            } else {
                mStateStep = CEILING_GRATE_STEP_HANG;
                this->SetAnim(sCeilingGrateAnims[mStateWork & 1], PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
            }
        }
        break;
    }

    mPos.y = r4 - FX32_CONST(144);
    AdvanceAnims();
    return 1;
}

int daPly_c::St_CeilingGrate_Init() {
    StopMoving();
    mStateStep = CEILING_GRATE_STEP_GRAB;
    mStateWork = 0;
    this->SetAnim(PLAYER_ANIM_MONKEY_START, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    return 1;
}

int daPly_c::IsHangingFromCeiling() {
    return this->IsState(St_CeilingGrate);
}

int daPly_c::St_OnWall_Main() {
    extern ControllerInput gControllerInputs[];
    u16 f = mStateFlags;
    u16 b0 = f & PLAYER_SF_ON_SLIPPERY_FLOOR;
    if (b0 != 0) {
        BeginSliding(SLIDE_BY_FACING);
        return 1;
    }
    u16 b1 = f & PLAYER_SF_CAMERA_ZOOM;
    if (b1 != 0) {
        TryEnterCameraZoomState();
        return 1;
    }
    if (TryUnusedCancel() != 0)
        return 1;
    if (CheckGroundCancels(0) != 0) {
        mPrevAngle.y = mAngle.y;
        return 1;
    }
    if ((mClsnFlags & PLAYER_CLSN_WALL) == 0) {
        this->ChangeState(St_Walk);
        return 1;
    }
    if (mStateStep == ON_WALL_STEP_PUSH) {
        if (gControllerInputs[gActivePlayerSlot].mag == 0) {
            this->ChangeState(St_Walk);
            return 1;
        }
        int a = cstd::atan2(mWallNormal.x, mWallNormal.z) + DEG(180);
        int d = AngleDiff((s16)a, mDesiredAngleY);
        if (d >= DEG(90)) {
            this->ChangeState(St_Walk);
            return 1;
        }
        if (d >= DEG(30)) {
            mStateStep = ON_WALL_STEP_SIDLE_LEFT;
            if ((s16)a == (s16)(mDesiredAngleY + d))
                mStateStep = ON_WALL_STEP_SIDLE_RIGHT;
            this->St_OnWall_Init();
            return 1;
        }
        ApproachLinear(mAngle.y, (s16)a, DEG(11.25));
        mPrevAngle.y = a;
        mHorzSpeed = ScaleByStickMag(FX32_CONST(10), FX32_CONST(2));
        ((BgChEvt *)&mMeshClsn)->NotifyWallPushed(this);
    } else {
        if (gControllerInputs[gActivePlayerSlot].mag != 0) {
            int ang = cstd::atan2(mWallNormal.x, mWallNormal.z);
            int d = AngleDiff((s16)(ang + DEG(180)), mDesiredAngleY);
            if (d >= DEG(90)) {
                this->ChangeState(St_Walk);
                return 1;
            }
            if (d < DEG(30)) {
                mStateStep = ON_WALL_STEP_PUSH;
                this->St_OnWall_Init();
                return 1;
            }
            int a2 = ang + DEG(180);
            ApproachLinear(mAngle.y, (s16)a2, DEG(11.25));
            u32 anim;
            if ((s16)a2 == (s16)(mDesiredAngleY + d)) {
                mPrevAngle.y = ang + DEG(90);
                anim = PLAYER_ANIM_WALL_WALK_R;
            } else {
                mPrevAngle.y = ang - DEG(90);
                anim = PLAYER_ANIM_WALL_WALK_L;
            }
            fx32 spd = FX_MUL(mHorzSpeed, FX32_CONST(0.375));
            if (spd < FX32_CONST(0.25))
                spd = FX32_CONST(0.25);
            this->SetAnim(anim, PLAYER_ANIM_FLAG_LOOP, spd, 0);
            UpdateGroundSpeed(ScaleByStickMag(FX32_CONST(6), FX32_CONST(1.0)), FX32_CONST(1));
        } else {
            mHorzSpeed = 0;
            this->SetAnim(PLAYER_ANIM_WALL_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
        }
    }
    AdvanceAnims();
    return 1;
}

int daPly_c::St_OnWall_Init() {
  int r3=FX32_CONST(1);
  if(param1==PLAYER_CHAR_WARIO){
    if(mStateStep==ON_WALL_STEP_PUSH) r3=FX32_CONST(2);
  }
  this->SetAnim(sOnWallAnims[mStateStep], PLAYER_ANIM_FLAG_LOOP, r3, 0);
  mHorzSpeed=0;
  return 1;
}

/* St_LedgeHang_Main: a vertical line 32 behind the player across his height. */
int daPly_c::HasLedgeWall() {
    dBgCh_Lin line;
    Vector3 v1;
    Vector3 v2;
    {
        int ang = mAngle.y;
        int j = 2 * (((unsigned short)(short)(ang + DEG(180))) >> 4); // index of the sine of the angle behind the player
        int s = FX_SinCosTable_[j] * 32;
        int t = FX_SinCosTable_[j + 1] * 32;
        int ax = mPos.x + s;
        int az = mPos.z + t;
        int ay = mPos.y - FX32_CONST(32);
        v1.x = ax;
        v1.y = ay;
        v1.z = az;
        int bx = mPos.x + s;
        int bz = mPos.z + t;
        int by = mPos.y + FX32_CONST(32);
        v2.x = bx;
        v2.y = by;
        v2.z = bz;
    }
    line.SetObjAndLine(v1, v2, this);
    if (line.DetectClsn()) {
        return 1;
    }
    return 0;
}

/* St_LedgeHang_Main: drops off an actor's collider, or falls when the ledge ends. */
int daPly_c::CheckLedgeHangFall() {
    Vector3 pts[3];
    int idx = (unsigned short)(short)(mAngle.y + DEG(180)) >> 4;
    int r6 = FX_SinCosTable_[idx * 2];
    int r5 = FX_SinCosTable_[idx * 2 + 1];

    if (mStateWaitTimer == 0) {
        if ((mClsnFlags & PLAYER_CLSN_WALL) != 0) {
            if (mMeshClsn.IsOnGround() != 0) {
                dBgPi *fr = mMeshClsn.GetFloorResult();
                if (fr->GetClsnID() != -1) {
                    if (dActor_c::FindWithID(fr->GetClsnID()) != 0) {
                        DropFromLedge();
                        return 1;
                    }
                }
            }
        }
    }

    {
        int az = mPos.z + (r5 << 5);
        int ay = mPos.y - FX32_CONST(10);
        int ax = mPos.x + (r6 << 5);
        pts[1].x = ax;
        pts[1].y = ay;
        pts[1].z = az;
    }
    {
        int bx = mPos.x + r6 * 0x60; // 96 units
        int bz = mPos.z + r5 * 0x60; // 96 units
        int by = mPos.y - FX32_CONST(10);
        pts[2].x = bx;
        pts[2].y = by;
        pts[2].z = bz;
    }

    dBgCh_Lin line;
    line.SetObjAndLine(pts[1], pts[2], this);
    if (line.DetectClsn()) {
        mPos.x += r5 * 0x60; // r5 times 96 units
        mPos.y -= FX32_CONST(128);
        mPos.z += r5 * 0x60; // same
        ChangeState(St_Fall);
        return 1;
    }
    return 0;
}

/* Whether the line a-b hits a collider owned by an actor (other than one actor id). */
int daPly_c::LineHitsActorCollider(Vector3 *a, Vector3 *b) {
    dBgCh_Lin line;
    dBgPi result;
    line.SetObjAndLine(*a, *b, this);
    if (line.DetectClsn()) {
        result.surface = line.surface;
        result.triangleID = line.triangleID;
        result.colliderIdx = line.colliderIdx;
        result.clsnID = line.clsnID;
        result.owner = line.owner;
        result.collider = line.collider;
        if (result.GetClsnID() != -1) {
            void *act = dActor_c::FindWithID(result.GetClsnID());
            if (act != 0) {
                if (!IsActorID((dActor_c *)act, daPly_ACTOR_DOKAN)) {
                    return 1;
                }
            }
        }
    }
    return 0;
}

/* Ground/edge probe used while carrying or standing on another actor.
 *
 * With mStateWaitTimer at zero and bit 1 of mClsnFlags set, the player first
 * asks its dBgCh_Actr (mMeshClsn) whether it stands on, or presses against, a
 * collider that belongs to another actor: standing on one that faces more
 * than 90 degrees away, or touching one as a wall, ends the probe with 1.
 * Otherwise a dBgCh_Gnd is built 32 units ahead of the player along its
 * facing angle (sin/cos from FX_SinCosTable_, 1.19.12 units shifted up by 5)
 * and 0x14000 above it; ground within 0x50000 below the player's own height
 * ends the probe with 1. The remaining two checks hand LineHitsActorCollider a
 * pair of points 0xa000 below that probe: the point itself, and the point
 * moved 60 units to the player's right (angle + 0x4000), then 60 units to
 * its left. pts[] holds the eight Vector3 slots of the ROM's frame: pts[1]
 * is the ground probe, pts[2]/pts[3] the base pair, pts[4]/pts[5] and
 * pts[6]/pts[7] the copies handed to each call.
 *
 * Two spellings are load-bearing for the register colouring of the tail
 * (the 6bs/6ct receiver lever): the sideways offsets are kept in `dx`/`dz`,
 * the locals that already cross the first LineHitsActorCollider guard, as the
 * finished products tbl[t] * 60 (the ROM keeps exactly those products live
 * across the call); and the lowered y is computed before pts[1].x/.z are
 * reloaded, with the second lowered y computed after the two products. With
 * both in place 2004/b56 gives pts[1].x ip, pts[1].z r3, the lowered y lr,
 * the two sums r8/r7 and the second lowered y sb, which is the ROM's tail.
 */
int daPly_c::IsLedgeUnstable() {

    Vector3 pts[8]; // [1..3] ledge probe points; [4..7] the endpoints of the two sideways probe lines
    dBgPi *fr;
    void *other;
    int idx, dx, dz;
    if (mStateWaitTimer == 0 && (mClsnFlags & PLAYER_CLSN_WALL) != 0) {
        if (mMeshClsn.IsOnGround() != 0) {
            fr = mMeshClsn.GetFloorResult();
            if (fr->GetClsnID() != -1) {
                other = dActor_c::FindWithID(fr->GetClsnID());
                if (other != 0) {
                    if (AngleDiff(mAngle.y, ((dActor_c *)other)->mAngle.y) >= DEG(90))
                        return 1;
                }
            }
        }
        if (mMeshClsn.IsOnWall() != 0) {
            fr = mMeshClsn.GetWallResult();
            if (fr->GetClsnID() != -1) {
                other = dActor_c::FindWithID(fr->GetClsnID());
                if (other != 0)
                    return 1;
            }
        }
    }
    dBgCh_Gnd rg;
    {
        int y;
        const short *tbl;
        int ang = mAngle.y;
        tbl = FX_SinCosTable_;
        y = mPos.y;
        idx = (unsigned short)(short)(ang + DEG(180)) >> 4;
        dz = tbl[(idx << 1) + 1];
        dx = tbl[idx << 1];
        {
            int z = mPos.z;
            int x = mPos.x;
            int pz = z + (dz << 5);
            int px = x + (dx << 5);
            int py = y + FX32_CONST(20);
            pts[1].x = px;
            pts[1].y = py;
            pts[1].z = pz;
        }
    }
    rg.SetObjAndPos(pts[1], this);
    if (rg.DetectClsn() != 0) {
        if (rg.clsnY >= mPos.y - FX32_CONST(80)) {
            return 1;
        }
    }
    {
        int y = mPos.y;
        int yl = y - FX32_CONST(10);
        int px = pts[1].x;
        int pz = pts[1].z;
        pts[2].x = px;
        pts[2].y = yl;
        pts[2].z = pz;
        {
            const short *tbl;
            int y2;
            int ang = mAngle.y;
            y2 = mPos.y;
            tbl = FX_SinCosTable_;
            idx = (unsigned short)(short)(ang + DEG(90)) >> 4;
            {
                int t = idx << 1;
                int yl2;
                dx = tbl[t] * 60; // 60 units
                dz = tbl[t + 1] * 60; // 60 units
                yl2 = y2 - FX32_CONST(10);
                pts[3].x = px + dx;
                pts[3].y = yl2;
                pts[3].z = pz + dz;
            }
        }
    }
    pts[4] = pts[2]; // first sideways probe line: start under the ledge
    pts[5] = pts[3]; // its end, 60 units to one side
    if (LineHitsActorCollider(&pts[4], &pts[5]) != 0) { // probe lines 4-5
        return 1;
    }
    pts[3].x = pts[1].x - dx;
    pts[3].z = pts[1].z - dz;
    pts[6] = pts[2]; // second sideways probe line: the same start
    pts[7] = pts[3]; // its end, 60 units to the other side
    if (LineHitsActorCollider(&pts[6], &pts[7]) != 0) { // probe lines 6-7
        return 1;
    }
    return 0;
}

int daPly_c::FindLedge(int y, int flag) {

    Vector3 normal;
    Vector3 pos1;
    Vector3 lineStart;
    dBgCh_Gnd rg;
    int ang;
    int gy;
    int res;

    if (flag != 0)
        ang = (s16)(mAngle.y + DEG(180));
    else
        ang = mAngle.y;
    {
        u8 b7 = mIsMega;
        int d = LEDGE_REACH;
        int i;
        int s, csn;
        int xoff, zoff;
        int h;
        if (b7 != 0)
            d = LEDGE_REACH_MEGA;
        i = (((u16)ang) >> 4) * 2;
        d <<= 12;
        s = FX_SinCosTable_[i];
        csn = FX_SinCosTable_[i + 1];
        xoff = FX_MUL(d, s);
        zoff = FX_MUL(d, csn);
        h = LEDGE_PROBE_HEIGHT;
        if (b7 != 0)
            h = LEDGE_PROBE_HEIGHT_MEGA;
        {
            int tz = mPos.z + zoff;
            int ty = mPos.y + (h << 12);
            int tx = mPos.x + xoff;
            pos1.x = tx;
            pos1.y = ty;
            pos1.z = tz;
        }
    }
    rg.SetObjAndPos(pos1, this);
    if (!rg.DetectClsn()) {
        return 0;
    }
    gy = rg.clsnY;
    if (flag != 0) {
        if (gy > mPos.y + FX32_CONST(100) || gy < mPos.y) {
            return 0;
        }
    } else {
        int lo = LEDGE_TOP_MIN_HEIGHT;
        if (mIsMega != 0)
            lo = LEDGE_TOP_MIN_HEIGHT_MEGA;
        if (gy > mPos.y + ((lo + LEDGE_TOP_WINDOW) << 12) || gy < mPos.y + (lo << 12)) {
            return 0;
        }
    }
    rg.surface.CopyNormalTo(normal);
    if (normal.y < FX32_CONST(0.9385)) {
        return 0;
    }
    dBgCh_Lin rl;
    pos1.y = gy;
    {
        int tz = mPos.z;
        int tx = mPos.x;
        lineStart.x = tx;
        lineStart.y = y;
        lineStart.z = tz;
    }
    rl.SetObjAndLine(lineStart, pos1, this);
    if (!rl.DetectClsn()) {
        return 0;
    }
    rl.surface.CopyNormalTo(normal);
    if (normal.y >= FX32_CONST(0.1736)) {
        return 0;
    }
    res = cstd::atan2(normal.x, normal.z);
    {
        int diff = AngleDiff(res, mAngle.y);
        if (flag != 0) {
            if (diff < 0)
                diff = -diff;
            if (diff > DEG(90)) {
                return 0;
            }
        } else {
            if (diff < 0)
                diff = -diff;
            if (diff < DEG(90)) {
                return 0;
            }
        }
    }
    ::Vector3 clsnPos = rl.GetClsnPos();
    lineStart.y += FX32_CONST(100);
    pos1.y += FX32_CONST(100);
    rl.SetObjAndLine(lineStart, pos1, this);
    if (rl.DetectClsn()) {
        return 0;
    }
    lineStart.y = mPos.y;
    Vector3 line2;
    line2.x = mPos.x;
    line2.y = mPos.y;
    line2.z = mPos.z;
    line2.y = gy + FX32_CONST(10);
    rl.SetObjAndLine(lineStart, line2, this);
    if (rl.DetectClsn()) {
        return 0;
    }
    mPos.x = clsnPos.x - normal.x;
    mPos.z = clsnPos.z - normal.z;
    mPos.y = gy;
    mAngle.y = (u16)(res + DEG(180));
    return 1;
}

int daPly_c::TryGrabLedge() {
    if (GetHealth() == 0 || mIsNoControl != 0 || mIsUnderwater != 0 || IsRidingShell(this) ||
        mClimbClsn != 0 || IsHoldingObject(this) || mIsTakingDamage != 0 || mIsBalloon != 0 ||
        IsInAir() == 0 || IsHangingFromLedge() != 0)
        return 0;

    if (IsState(St_GroundPound)) {
        if (mStateStep != 0)
            return 0;
    }
    if (mIsAirborne == 0 || mSpeed.y > 0)
        return 0;
    if (FindLedge(mPos.y, 0) == 0)
        return 0;
    mStateStep = 1;
    ChangeState(St_LedgeHang);
    return 1;
}

int daPly_c::TryGrabLedgeBehind() {

    int thresh;

    if (!IsState(St_Fall))
        return 0;

    if (GetHealth() == 0 || mHoldHeavyTimer != 0 || mIsUnderwater != 0 || IsRidingShell(this) ||
        mClimbClsn != 0 || IsHoldingObject(this) || mIsTakingDamage != 0 || mIsBalloon != 0 ||
        IsState(St_CeilingGrate) != 0 || mIsAirborne == 0)
        return 0;

    if (mHorzSpeed > ScaleByCharFactor(FX32_CONST(20)))
        return 0;

    thresh = 0xa0; // the floor must be at least 160 units below (450 when Mega)
    if (mIsMega != 0)
        thresh = 0x1c2; // the floor must be at least 450 units below

    if (mGroundY > mPos.y - thresh * 0x1000)
        return 0;

    if (FindLedge(mPos.y, 1) == 0)
        return 0;

    mStateStep = 0;
    ChangeState(St_LedgeHang);
    return 1;
}

int daPly_c::St_LedgeGrab_Main() {
    if (this->FinishedAnim())
        this->ChangeState(St_Walk);
    if (this->IsAnim(PLAYER_ANIM_HANG_JUMP_UP)) {
        int id = this->GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0);
        dExtAnmModel_c *anim = mModels.mBodyModels[id];
        if (anim->WillHitFrame(ANIM_HANG_JUMP_UP_LAND_SOUND_FRAME))
            Sound::PlayBank0(mGroundSoundType + NCS_SE_PT_LAND_NOCODE, mCamSpacePos);
    }
    AdvanceAnims();
    return 1;
}

int daPly_c::St_LedgeGrab_Init() {

    if (mStateStep) {
        this->SetAnim(PLAYER_ANIM_HANG_JUMP_UP, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
        Sound::PlayCharVoice(mCharacter, NCS_SE_VO_CLIMB_S, mCamSpacePos);
    } else {
        this->SetAnim(PLAYER_ANIM_HANG_UP, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
        Sound::PlayCharVoice(mCharacter, NCS_SE_VO_CLIMB, mCamSpacePos);
    }
    return 1;
}

int daPly_c::St_LedgeHang_Cleanup() {

    InitBodyClsn();
    return 1;
}

void daPly_c::DropFromLedge() {
    int base = (short)(mAngle.y + DEG(180));
    if (mIsMega != 0) {
        int idx = (unsigned short)base >> 4;
        int *p0 = (&mPos.x);
        int *p1 = (&mPos.y);
        int *p2 = (&mPos.z);
        *p0 = FX_SinCosTable_[idx * 2] * 0x110 + *p0; // 272 units
        *p1 = *p1 - FX32_CONST(300);
        *p2 = FX_SinCosTable_[idx * 2 + 1] * 0x110 + *p2; // 272 units
    } else {
        int idx = (unsigned short)base >> 4;
        int *p0 = (&mPos.x);
        int *p1 = (&mPos.y);
        int *p2 = (&mPos.z);
        *p0 = *p0 + (FX_SinCosTable_[idx * 2] << 6);
        *p1 = *p1 - FX32_CONST(100);
        *p2 = *p2 + (FX_SinCosTable_[idx * 2 + 1] << 6);
    }
    mHorzSpeed = -FX32_CONST(8);
    ChangeState(St_Fall);
}

int daPly_c::St_LedgeHang_Main() {

    extern ControllerInput gControllerInputs[];

    int v = mGroundY;
    if (v != (int)PLY_NO_FLOOR_Y) {
        int d = v - mPos.y;
        if (d < 0) d = -d;
        if (d < FX32_CONST(40)) {
            mPos.y = v;
            mIsAirborne = 0;
            if (mFloorNormal.y < FX32_CONST(0.866)) {
                DropFromLedge();
                return 1;
            }
        }
    }

    if (mIsAirborne != 0) {
        DropFromLedge();
        return 1;
    }

    if (mStateStep == 0) {
        if (this->FinishedAnim()) {
            this->SetAnim(PLAYER_ANIM_HANG_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
            mStateStep++;
        }
    } else {
        if ((!HasLedgeWall() && (gControllerInputs[gActivePlayerSlot].pressed & PLAYER_INPUT_JUMP)) ||
            IsLedgeUnstable()) {
            mStateStep = 1;
            this->ChangeState(St_LedgeGrab);
        } else {
            if (CheckLedgeHangFall())
                return 1;
            if (gControllerInputs[gActivePlayerSlot].pressed & PLAYER_INPUT_CROUCH) {
                DropFromLedge();
                return 1;
            }
            {
                if (mStateTimer == 0 && gControllerInputs[gActivePlayerSlot].mag != 0) {
                    if (AngleDiff(mDesiredAngleY, mAngle.y) >= DEG(90)) {
                        DropFromLedge();
                    } else if (!HasLedgeWall()) {
                        mStateStep = 0;
                        this->ChangeState(St_LedgeGrab);
                    }
                }
            }
        }
    }

    AdvanceAnims();
    return 1;
}

int daPly_c::St_LedgeHang_Init() {
    /* The POD VecFx32, not Vector3, measured: `VecFx32 z3 = {0, 0, 0}` on a POD
       lowers to `add r1, sp, #4` plus three stores through that pointer and
       two reloads, which is what the ROM does. Vector3 has a constructor, so every
       non-POD spelling constant-folds the zeros into the later stores and the
       function loses 12 bytes. Tested as Vector3(0,0,0), default plus three
       stores, copy-assignment, member-wise construction, Vector3(), and stores
       through a plain and a volatile pointer -- none reproduce it. */

    mStateWaitTimer = 0;
    if (mStateStep == 0) {
        this->SetAnim(PLAYER_ANIM_HANG_START, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    } else {
        this->SetAnim(PLAYER_ANIM_HANG_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
    }
    mStateWaitTimer = LEDGE_HANG_WAIT_FRAMES;
    mPrevAngle.y = mAngle.y;
    mSpeed.y = 0;
    mHorzSpeed = 0;
    mIsAirborne = 0;
    Sound::PlayCharVoice(mCharacter, NCS_SE_VO_HOLD_GRD, mCamSpacePos);
    {
        VecFx32 z3 = {0, 0, 0};
        Vector3 off;
        z3.y = -FX32_CONST(100);
        off.x = z3.x;
        off.y = z3.y;
        off.z = z3.z;
        mdCcAcPos_c.SetPosRelativeToActor(off);
    }
    mStatePhase = 0;
    return 1;
}

int daPly_c::IsHangingFromLedge() {
    if (IsState(St_LedgeHang) || IsState(St_LedgeGrab))
        return 1;
    return 0;
}

int daPly_c::St_WallSlide_Main() {
    extern unsigned char gControllerInputsPressed[];

    mPeakY = mPos.y;
    if ((mIsAirborne) == 0) {
        PlayLandingSoundOnce();
        this->ChangeState(St_Walk);
    } else {
        if ((mIsMega) != 0) {
            Particle::MegaRunningSlidingDustAt(mPos.x, mPos.y, mPos.z);
        } else {
            Particle::RunningSlidingDustAt(mPos.x, mPos.y, mPos.z);
        }
        mLoopingSoundHandle = Sound_KeepLoopingAtScaled(mLoopingSoundHandle, NCS_SEQARC_PLAYER, mGroundSoundType + NCS_SE_PL_SLIP_NOCODE,
                                            &mCamSpacePos, mHorzSpeed, 0);
        if ((gControllerInputs[gActivePlayerSlot].pressed) & PLAYER_INPUT_JUMP) {
            if (mStateTimer) {
                mAngle.y = mAngleYSpeed;
            }
            this->ChangeState(St_WallJump);
        } else {
            if (((mClsnFlags) & PLAYER_CLSN_WALL) == 0) {
                this->ChangeState(St_Fall);
            }
        }
    }
    AdvanceAnims();
    return 1;
}

int daPly_c::St_WallSlide_Init() {

    this->SetAnim(PLAYER_ANIM_WSLD, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    mHorzSpeed = 0;
    if (mSpeed.y >= 0)
        mSpeed.y = 0;
    mStateTimer = WALL_SLIDE_TIMER_FRAMES;
    return 1;
}

int daPly_c::St_Crawl_Main() {
    extern ControllerInput gControllerInputs[];

    int a = 0;
    int b = 0;

    switch (mStateStep) {
    case CRAWL_STEP_START:
        if (this->FinishedAnim()) {
            mStateStep = CRAWL_STEP_MOVE;
            this->SetAnim(PLAYER_ANIM_CRAWL, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
        }
        break;
    case CRAWL_STEP_MOVE: {
        s16 val1 = gControllerInputs[gActivePlayerSlot].mag;
        if (val1 >= FX32_CONST(0.125) &&
            ((gControllerInputs[gActivePlayerSlot].held & PLAYER_INPUT_CROUCH) != 0 || HasLowCeiling() != 0)) {
            int id = this->GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0);
            dExtAnmModel_c *anim = mModels.mBodyModels[id];
            if (anim->WillHitFrame(PLY_CRAWL_STEP_FRAME_A) ||
                mModels.mBodyModels[this->GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0)]->WillHitFrame(PLY_CRAWL_STEP_FRAME_B)) {
                Sound::PlayBank0(mGroundSoundType + NCS_SE_PT_CRAWL_NOCODE, mCamSpacePos);
            }
            int shifted = mHorzSpeed >> 2;
            dExtFrameCtrl_c &anim3 = *mModels.mBodyModels[GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0)];
            anim3.speed = shifted;
            if (CheckGroundCancels(1))
                return 1;
            int r4v = ScaleByCharFactor(FX32_CONST(8));
            int r2v = ScaleByCharFactor(FX32_ONE);
            a = ScaleByStickMag(r4v, r2v);
            b = FX32_CONST(1);
            ApproachAngle(&mPrevAngle.y, mDesiredAngleY, 0x10, DEG(45), DEG(1.40625)); // turn 1/16 of the gap, at most 45 degrees, at least 1.40625 degrees
            mAngle.y = mPrevAngle.y;
            TiltToFloor(0);
        } else {
            mHorzSpeed = 0;
            mStateStep = CRAWL_STEP_END;
            this->SetAnim(PLAYER_ANIM_CRAWL_END, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
        }
        break;
    }
    case CRAWL_STEP_END:
        if (this->FinishedAnim()) {
            mStateStep = CROUCH_STEP_WAIT;
            this->ChangeState(St_Crouch);
        }
        break;
    }

    UpdateGroundSpeed(a, b);
    AdvanceAnims();
    return 1;
}

int daPly_c::St_Crawl_Init() {

    mStateStep = CRAWL_STEP_START;
    this->SetAnim(PLAYER_ANIM_CRAWL_START, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    return 1;
}

int daPly_c::HasLowCeiling() {
    dBgCh_Lin ray;
    Vector3 from;
    Vector3 to;
    int y;
    from.x = mPos.x;
    from.y = mPos.y;
    from.z = mPos.z;
    to.x = mPos.x;
    y = mPos.y;
    to.y = y;
    to.z = mPos.z;
    to.y = y + FX32_CONST(150);
    ray.SetObjAndLine(from, to, this);
    if (ray.DetectClsn()) {
        return 1;
    }
    return 0;
}

int daPly_c::CheckCrouchJump() {
    extern unsigned char gControllerInputsPressed[];

    if (gControllerInputs[gActivePlayerSlot].pressed & PLAYER_INPUT_JUMP) {
        int speed = mHorzSpeed;
        if (speed == 0) {
            ChangeState(St_BackFlip);
        } else if (mStateTimer != 0 && speed > FX32_CONST(10)) {
            ChangeState(St_LongJump);
            return 1;
        } else {
            ChangeState(St_Jump);
        }
        return 1;
    }
    return 0;
}

int daPly_c::TryCrouchAttack() {
    extern u8 gControllerInputsPressed[];

    if ((gControllerInputs[gActivePlayerSlot].pressed & PLAYER_INPUT_ATTACK) != 0) {
        if (mIsMega != 0) {
            mPunchKickStep = PUNCH_KICK_STEP_KICK;
            ChangeState(St_PunchKick);
        } else {
            if (mHorzSpeed >= ScaleByCharFactor(FX32_CONST(10))) {
                ChangeState(St_SlideKick);
            } else {
                ChangeState(St_SweepKick);
            }
        }
        return 1;
    }
    return 0;
}

int daPly_c::St_Crouch_Main() {
    extern ControllerInput gControllerInputs[];
    PlaySlideSoundAndDust();

    if (mIsAirborne != 0) {
        int d = mPos.y - mGroundY;
        if (d >= FX32_CONST(50)) {
            this->ChangeState(St_Fall);
            return 1;
        }
    }

    switch (mStateStep) {
    case CROUCH_STEP_START:
        if (this->IsAnim(PLAYER_ANIM_SQUAT_START) && this->FinishedAnim()) {
            this->SetAnim(PLAYER_ANIM_SQUAT_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
            mStateStep = CROUCH_STEP_WAIT;
        }
        if (TryCrouchAttack())
            return 1;
        CheckCrouchJump();
        break;
    case CROUCH_STEP_WAIT:
        if ((gControllerInputs[gActivePlayerSlot].held & PLAYER_INPUT_CROUCH) != 0 || mHorzSpeed != 0 ||
            HasLowCeiling() != 0) {
            if (mHorzSpeed != 0) {
                UpdateSliding(FX32_CONST(4));
                DeflectSlideOffWall();
            } else {
                if (mIsMega == 0) {
                    if (gControllerInputs[gActivePlayerSlot].mag >= FX32_CONST(0.125)) {
                        this->ChangeState(St_Crawl);
                        return 1;
                    }
                }
            }
            u16 bit = mStateFlags & PLAYER_SF_ON_SLIPPERY_FLOOR;
            if (bit != 0) {
                BeginSliding(1);
                return 1;
            }
        } else {
            this->SetAnim(PLAYER_ANIM_SQUAT_END, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
            mStateStep = CROUCH_STEP_END;
        }
        if (TryCrouchAttack())
            return 1;
        if (CheckCrouchJump() != 0)
            return 1;
        break;
    case CROUCH_STEP_END:
        if (this->IsAnim(PLAYER_ANIM_SQUAT_END) && this->FinishedAnim()) {
            this->ChangeState(St_Walk);
            mCrouchTimer = CROUCH_TIMER_FRAMES;
        } else {
            CheckCrouchJump();
        }
        break;
    }

    AdvanceAnims();
    return 1;
}

int daPly_c::St_Crouch_Init() {
    extern unsigned char gControllerInputsHeld[];

    if (mDashBoostTimer) {
        Sound::PlayCharVoice(mCharacter, NCS_SE_VO_STOP, mCamSpacePos);
    }
    mStateTimer = CROUCH_ENTER_TIMER_FRAMES;
    if (gControllerInputs[gActivePlayerSlot].held & PLAYER_INPUT_JUMP) {
        if (CheckCrouchJump())
            return 1;
    }
    if (mStateStep == CROUCH_STEP_START) {
        this->SetAnim(PLAYER_ANIM_SQUAT_START, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
        mPrevAngle.y = mAngle.y;
    } else if (mStateStep == CROUCH_STEP_WAIT) {
        this->SetAnim(PLAYER_ANIM_SQUAT_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
    }
    return 1;
}

int daPly_c::St_HoldHeavy_Main() {
    extern u16 gControllerInputsPressed[];
    extern s16 gControllerInputsMag[];
    extern u8 gControllerInputsTouching[];
    extern u16 gControllerInputsHeld[];

    int targetSpeed = 0;

    if (mHeldObj == 0) {
        this->ChangeState(St_Walk);
        return 1;
    }

    if (mStateStep == 0) {
        u32 anim = sHoldHeavyAnims[mStateWork];
        if (this->IsAnim(anim)) {
            if (this->FinishedAnim()) {
                mStateStep = 1;
            } else {
                u32 arg = (u8)param1;
                int modelIdx = this->GetBodyModelID(arg, 0);
                if (mModels.mBodyModels[modelIdx]->WillHitFrame(PLY_LIFT_GRAB_FRAME)) {
                    dActor_c *heavy = mHeldObj;
                    if (heavy != 0) {
                        heavy->mFlags |= ACTOR_FLAG_CARRIED;
                    }
                }
            }
        }
        ApproachLinear(mHorzSpeed, 0, FX32_ONE);
    } else {

        {
            u16 flags = gControllerInputs[gActivePlayerSlot].pressed;
            if (flags & PLAYER_INPUT_ATTACK) {
                this->ChangeState(St_Throw);
                return 1;
            }

            if (mIsAirborne != 0) {
                DropHeldObj();
                this->ChangeState(St_Fall);
                mHoldHeavyTimer = HOLD_HEAVY_TIMER_FRAMES;
                return 1;
            }

            {
                s16 t = gControllerInputs[gActivePlayerSlot].mag;
                if (t != 0) {
                    ApproachAngle(&mPrevAngle.y, mDesiredAngleY, 8, DEG(22.5), DEG(5.625)); // turn 1/8 of the gap, at most 22.5 degrees, at least 5.625 degrees
                    targetSpeed = sCharacterHoldHeavySpeeds[param1];
                }
            }
        }

        {
            if (gControllerInputs[gActivePlayerSlot].touching == 0) {
                if (!(gControllerInputs[gActivePlayerSlot].held & PLAYER_INPUT_DASH)) {
                    targetSpeed >>= 1;
                }
            } else {
                targetSpeed = ScaleByStickMag(targetSpeed, 0);
            }
            UpdateGroundSpeed(targetSpeed, FX32_CONST(1));
        }

        if (mHorzSpeed == 0) {
            mAngle.y = mPrevAngle.y;
        } else if (param1 == PLAYER_CHAR_LUIGI) {
            ApproachAngle(&mAngle.y, mPrevAngle.y, 0x10, DEG(22.5), DEG(1.40625)); // turn 1/16 of the gap, at most 22.5 degrees, at least 1.40625 degrees
        } else {
            ApproachAngle(&mAngle.y, mPrevAngle.y, 8, DEG(45), DEG(5.625)); // turn 1/8 of the gap, at most 45 degrees, at least 5.625 degrees
        }

        if (mHorzSpeed == 0) {
            if (this->FinishedAnim() ||
                !mModels.mBodyModels[this->GetBodyModelID((u8)param1, 0)]->GetFlags()) {
                this->SetAnim(sHoldHeavyAnims[mStateWork + HEAVY_CARRY_ANIM_WAIT_OFFSET], PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
            }
        } else {
            UpdateCarryWalkAnim(sHoldHeavyAnims[mStateWork + HEAVY_CARRY_ANIM_WALK_OFFSET]);
        }
    }
    AdvanceAnims();
    return 1;
}

int daPly_c::St_HoldHeavy_Init() {

  mStateWork=0;
  this->SetAnim(sHoldHeavyAnims[mStateWork], PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
  Sound::PlayCharVoice(mCharacter, NCS_SE_VO_GRASP, mCamSpacePos);
  return 1;
}

int daPly_c::St_HoldLight_Cleanup() {
    if (mHeldObj) {
        mHeldObj->mFlags |= ACTOR_FLAG_CARRIED;
    }
    return 1;
}

/* Carrying a light object, per frame. Losing it goes to Walk and a steep
 * floor starts a slide.
 *   0  picking it up: slow to a stop; frame 6 of the pick-up anim sets
 *      the object's 0x4000 flag, and step 1 starts when the anim ends.
 *   1  walking with it. Sinking 0x19 into quicksand drops it; speed comes
 *      from the per-character table, slowed to 0.625 without the dash
 *      button. B throws, A jumps, Z puts it down; leaving the ground falls.
 */
int daPly_c::St_HoldLight_Main() {
    extern s16 gControllerInputsMag[];
    extern u8 gControllerInputsTouching[];
    extern u16 gControllerInputsHeld[];
    extern u16 gControllerInputsPressed[];

    if (mHeldObj == 0) {
        this->ChangeState(St_Walk);
        return 1;
    }
    if (ShouldBeginSliding()) {
        BeginSliding(SLIDE_BY_FACING);
        return 1;
    }

    if (mStateStep == 0) {
        ApproachLinear(mHorzSpeed, 0, FX32_CONST(0.5));
        if (this->IsAnim(PLAYER_ANIM_CARRY_START) || this->IsAnim(PLAYER_ANIM_N_CARRY_START)) {
            if (this->FinishedAnim()) {
                if (TryEnterCrazedCrateState(mHeldObj)) {
                    return 1;
                }
                mPrevAngle.y = mAngle.y;
                mHorzSpeed = 0;
                mStateStep = 1;
            } else {
                u32 arg = (u8)param1;
                int modelIdx = this->GetBodyModelID(arg, 0);
                if (mModels.mBodyModels[modelIdx]->WillHitFrame(PLY_LIFT_GRAB_FRAME)) {
                    dActor_c *light = mHeldObj;
                    if (light != 0) {
                        u32 *p = &light->mFlags;
                        *p |= ACTOR_FLAG_CARRIED;
                    }
                }
            }
        }
    } else {

        if (TryUnusedCancel()) {
            return 1;
        }

        if (mSinkDepth > FX32_CONST(25)) {
            ReleaseHeldActor();
            this->ChangeState(St_Walk);
            return 1;
        }

        int targetSpeed = 0;
        if (gControllerInputs[gActivePlayerSlot].mag != 0) {
            s16 t = mDesiredAngleY;
            if (mStateArg != 0) {
                mPrevAngle.y = t;
                mStateArg = 0;
            }
            ApproachAngle(&mPrevAngle.y, t, 4, DEG(45), DEG(11.25)); // turn 1/4 of the gap, at most 45 degrees, at least 11.25 degrees
            targetSpeed = sCharacterHoldLightSpeeds[param1];
        }

        if (gControllerInputs[gActivePlayerSlot].touching == 0) {
            if (!(gControllerInputs[gActivePlayerSlot].held & PLAYER_INPUT_DASH)) {
                targetSpeed = FX_MUL(targetSpeed, FX32_CONST(0.625));
            }
        } else {
            targetSpeed = ScaleByStickMag(targetSpeed, 0);
        }

        mStateArg = 0;
        if (mHorzSpeed == 0) {
            mStateArg = 1;
            mAngle.y = mPrevAngle.y;
        } else {
            ApproachAngle(&mAngle.y, mPrevAngle.y, 8, DEG(45), DEG(11.25)); // turn 1/8 of the gap, at most 45 degrees, at least 11.25 degrees
        }

        UpdateGroundSpeed(targetSpeed, FX32_CONST(1));

        {
            u16 flags = gControllerInputs[gActivePlayerSlot].pressed;
            if (flags & PLAYER_INPUT_ATTACK) {
                this->ChangeState(St_Throw);
                return 1;
            }
            if (flags & PLAYER_INPUT_JUMP) {
                mJumpComboTimer = 0;
                this->ChangeState(St_Jump);
                return 1;
            }
            if (flags & PLAYER_INPUT_CROUCH) {
                if (ReleaseHeldActor()) {
                    this->ChangeState(St_Walk);
                }
                return 1;
            }
        }

        if (mIsAirborne != 0) {
            this->ChangeState(St_Fall);
            return 1;
        }
        if (TryStartSwingPlayer()) {
            return 1;
        }

        if (mHorzSpeed == 0) {
            if (this->FinishedAnim() ||
                !mModels.mBodyModels[this->GetBodyModelID((u8)param1, 0)]->GetFlags()) {
                dActor_c *light = mHeldObj;
                u32 animId = PLAYER_ANIM_CARRY_WAIT;
                if (light != 0) {
                    if (IsFlagSet(light, ACTOR_FLAG_CARRY_HIGH)) {
                        animId = PLAYER_ANIM_N_CARRY_WAIT;
                        if (param1 == PLAYER_CHAR_WARIO) {
                            if (IsActorID(light, daPly_ACTOR_BOMBHEI)) {
                                animId = PLAYER_ANIM_CARRY_WAIT;
                            }
                        }
                    }
                }
                this->SetAnim(animId, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
            }
        } else {
            UpdateCarryWalkAnim(0x48); // 0x48 is the light carry walk anim id
        }
    }
    AdvanceAnims();
    return 1;
}

int daPly_c::St_HoldLight_Init() {

    if (mHorzSpeed >= ScaleByCharFactor(FX32_CONST(28))) {
        mHorzSpeed = ScaleByCharFactor(FX32_CONST(28));
    }
    if (mStateStep == 0) {
        dActor_c *held = mHeldObj;
        unsigned int anim = PLAYER_ANIM_CARRY_START;
        if (held != 0) {
            if (IsFlagSet(held, ACTOR_FLAG_CARRY_HIGH)) {
                anim = PLAYER_ANIM_N_CARRY_START;
                if (param1 == PLAYER_CHAR_WARIO) {
                    if (IsActorID(held, daPly_ACTOR_BOMBHEI))
                        anim = PLAYER_ANIM_CARRY_START;
                }
            }
        }
        this->SetAnim(anim, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
        Sound::PlayCharVoice(mCharacter, NCS_SE_VO_GRASP, mCamSpacePos);
    }
    mStateWork = 0;
    mAngleYSpeed = 0;
    mStateArg = 0;
    return 1;
}

void daPly_c::UpdateCarryWalkAnim(u32 param) {
    typedef struct { u8 pad[CONTROLLER_INPUT_STRIDE]; } Rec18;
    extern Rec18 gControllerInputsTouching[];
    extern Rec18 gControllerInputsHeld[];
    extern Rec18 gControllerInputsMag[];

    int idx;
    int flag;
    int id;
    u32 w;
    int state;
    int target;

    idx = gActivePlayerSlot;
    flag = 0;
    if (gControllerInputs[idx].touching == 0) {
        if ((gControllerInputs[idx].held & PLAYER_INPUT_DASH) == 0)
            flag = 1;
    } else {
        if (gControllerInputs[idx].mag < FX32_CONST(0.7))
            flag = 1;
    }

    if (param1 == PLAYER_CHAR_WARIO && flag == 0) {
        dExtFrameCtrl_c &anim = *mModels.mBodyModels[GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0)];
        w = anim.currFrame;
        /* The whole frame of the 20.12 counter; the u16 parameter's narrowing
           folds with the shift into the ROM's lsl #4 / lsr #16. */
        SetAnim(PLAYER_ANIM_RUN, PLAYER_ANIM_FLAG_LOOP, FX32_CONST(2.5), w >> 12);
    } else {
        int v = mHorzSpeed;
        int shift = v >> 3;
        if (shift < FX32_CONST(0.25))
            shift = FX32_CONST(0.25);
        SetAnim(param, PLAYER_ANIM_FLAG_LOOP, shift, 0);
    }

    id = GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0);
    if (!mModels.mBodyModels[id]->WillHitFrame(PLY_FOOTSTEP_FRAME_A)) {
        id = GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0);
        if (!mModels.mBodyModels[id]->WillHitFrame(PLY_FOOTSTEP_FRAME_B))
            return;
    }

    if (mIsInShallowWater != 0) {
        u32 newId = Particle::System::NewCheckWaterRipple(mParticle1, kPtclShallowWaterLand, mPos.x,
                                                          gWaterHeight, mPos.z, 0);
        mParticle1 = newId;
        return;
    }

    Sound_PlayAtWithPitch(NCS_SEQARC_PLAYER, mGroundSoundType + NCS_SE_PT_WALK_NOCODE, &mCamSpacePos, mHorzSpeed);

    state = mGroundSoundType;
    target = -1;
    if (state != GROUND_SOUND_SNOW) {
        if (state != GROUND_SOUND_SAND) {
            if (state == GROUND_SOUND_FLOWER)
                target = kPtclMegaFootstepFlower;
        } else
            target = kPtclMegaFootstepSand;
    } else
        target = kPtclMegaFootstepSnow;
    if (target == -1)
        return;

    Particle::System::NewSimple(target, mPos.x, mPos.y, mPos.z);
}

int daPly_c::St_WaitQuicksand_Main() {

    int v = mSinkDepth;
    if (v < FX32_CONST(30)) {
        this->ChangeState(ST_WAIT);
        return 1;
    }
    if (v >= FX32_CONST(70)) {
        this->SetAnim(PLAYER_ANIM_FALL_SAND, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
    }
    if (mSinkDepth >= FX32_CONST(180)) {
        if (Die(PLAYER_DEATH_QUICKSAND))
            return 1;
    }
    CheckWaitCancels(0);
    AdvanceAnims();
    return 1;
}

int daPly_c::St_WaitQuicksand_Init() {

    this->SetAnim(PLAYER_ANIM_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
    mStateWork = 0;
    return 1;
}

/* True for Yoshi in sleep stage 2 with mStatePhase 0. Render draws the sleep
 * bubble on it and UpdatePlayerMatrices positions the bubble model. */
int daPly_c::HasSleepBubble() {

    if (param1 == PLAYER_CHAR_YOSHI && mSleepStage == YOSHI_SLEEP_STAGE_BUBBLE && mStatePhase == 0)
        return 1;
    return 0;
}

void daPly_c::FallAsleep() {

    ChangeState(daPly_c::ST_WAIT);
    SetAnim(PLAYER_ANIM_LIE_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
    mStateStep = PLAYER_WAIT_STEP_LYING;
    mSleepBubbleScale.x = 0;
    mSleepBubbleScale.y = 0;
    mSleepBubbleScale.z = 0;
    mSleepStage = YOSHI_SLEEP_STAGE_BUBBLE;
    mStateArg = 0;
}

int daPly_c::CheckWaitCancels(int arg) {
    extern char gControllerInputsMag[];

    if (gControllerInputs[gActivePlayerSlot].mag > arg) {
        ChangeState(St_Walk);
        return 1;
    }
    if ((unsigned short)(mStateFlags & PLAYER_SF_CAMERA_ZOOM)) {
        TryEnterCameraZoomState();
        return 1;
    }
    return CheckGroundCancels(0);
}

int daPly_c::St_Wait_Cleanup() {
    extern dCamera_c *gCamera;

    dCamera_c *r4 = gCamera;
    r4->mFlags &= ~ACTOR_FLAG_DROPPED;
    mSleepStage = 0;
    if (!IsVsMode() &&
        ((gSaveBlock.file.flags2 & FILE_FLAGS2_INTRO_DONE) == 0 || IsCastleFallCutsceneRunning())) {
        if (mAnimScriptId == ANIM_SCRIPT_ED_FLY)
            mRootMotionMode = ROOT_MOTION_OFF;
        mAnimScriptId = ANIM_SCRIPT_NONE;
        mAnimScriptStep = 0;
    }
    return 1;
}

int daPly_c::St_Wait_Main() {

    extern dCamera_c *gCamera;
    extern unsigned char gControllerInputsHeld[];
    extern unsigned char gControllerInputsPressed[];
    if ((unsigned short)(mStateFlags & PLAYER_SF_ON_SLIPPERY_FLOOR)) {
        BeginSliding(SLIDE_BY_FACING);
        return 1;
    }
    if (TryUnusedCancel()) {
        return 1;
    }
    if (TryEnterTeleportState()) {
        return 1;
    }
    if (mSinkDepth >= FX32_CONST(30)) {
        this->ChangeState(St_WaitQuicksand);
        return 1;
    }

    {
        unsigned char st = mStateStep;
        dCamera_c *r4 = gCamera;
        switch (st) {
        default:
            break;

        case PLAYER_WAIT_STEP_TIRED: {
            if (!(gControllerInputs[gActivePlayerSlot].held & PLAYER_INPUT_DASH) &&
                mModels.mBodyModels[this->GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0)]->WillHitFrame(0)) {
                Sound::PlayCharVoice(mCharacter, NCS_SE_VO_TIRED, mCamSpacePos);
            }
        }
        case PLAYER_WAIT_STEP_STAND: {
            if (!IsVsMode() && (!(gSaveBlock.file.flags2 & FILE_FLAGS2_INTRO_DONE) ||
                                IsCastleFallCutsceneRunning()))
                (this)->UpdateAnimScript();
            else if (UpdateWaitAnim() != 0)
                break;
            {
                short lvl0 = gControllerInputs[gActivePlayerSlot].mag;
                if (lvl0 != 0) {
                    int thr0 = (gControllerInputs[gActivePlayerSlot].mode != CONTROLLER_MODE_DUAL_HAND) ? STICK_LOW_SINGLE : STICK_LOW_DUAL;
                    if (lvl0 < thr0) {
                        mPrevAngle.y = mDesiredAngleY;
                        mAngle.y = mPrevAngle.y;
                    }
                }
                {
                    int thr0b = (gControllerInputs[gActivePlayerSlot].mode != CONTROLLER_MODE_DUAL_HAND) ? STICK_LOW_SINGLE : STICK_LOW_DUAL;
                    CheckWaitCancels(thr0b);
                }
            }
            break;
        }

        case PLAYER_WAIT_STEP_IN_GAS: {
            if (mIsMetal != 0 || mIsVanish != 0) {
                mStateStep = PLAYER_WAIT_STEP_STAND;
                this->SetAnim(PLAYER_ANIM_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
                mStateTimer = SLEEP_IDLE_FRAMES;
            }
            {
                short lvl10 = gControllerInputs[gActivePlayerSlot].mag;
                if (lvl10 != 0) {
                    int thr10 = (gControllerInputs[gActivePlayerSlot].mode != CONTROLLER_MODE_DUAL_HAND) ? STICK_LOW_SINGLE : STICK_LOW_DUAL;
                    if (lvl10 < thr10) {
                        mPrevAngle.y = mDesiredAngleY;
                        mAngle.y = mPrevAngle.y;
                    }
                }
                {
                    int thr10b = (gControllerInputs[gActivePlayerSlot].mode != CONTROLLER_MODE_DUAL_HAND) ? STICK_LOW_SINGLE : STICK_LOW_DUAL;
                    CheckWaitCancels(thr10b);
                }
            }
            break;
        }

        case PLAYER_WAIT_STEP_FALL_ASLEEP: {
            if (this->FinishedAnim()) {
                this->SetAnim(PLAYER_ANIM_SLEEP_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
                mStateStep = PLAYER_WAIT_STEP_ASLEEP;
            }
            {
                unsigned int x1 = param1;
                switch (x1) {
                default:
                    break;
                case PLAYER_CHAR_MARIO: {
                    int idA = this->GetBodyModelID(x1 & PLAYER_PARAM_CHAR_MASK, 0);
                    dExtAnmModel_c *animA = mModels.mBodyModels[idA];
                    if (animA->WillHitFrame(ANIM_MARIO_YAWN_VOICE_FRAME)) {
                        Sound::PlayCharVoice(mCharacter, NCS_SE_VO_AKUBI, mCamSpacePos);
                    } else if (mModels.mBodyModels[this->GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0)]
                                   ->WillHitFrame(ANIM_MARIO_TAPWAIST_FRAME_A) ||
                               mModels.mBodyModels[this->GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0)]
                                   ->WillHitFrame(ANIM_MARIO_TAPWAIST_FRAME_B)) {
                        Sound::PlayBank0(NCS_SE_PT_MARIO_TAPWAIST, mCamSpacePos);
                    }
                    break;
                }
                case PLAYER_CHAR_LUIGI: {
                    int idD = this->GetBodyModelID(x1 & PLAYER_PARAM_CHAR_MASK, 0);
                    dExtAnmModel_c *animD = mModels.mBodyModels[idD];
                    if (animD->WillHitFrame(ANIM_LUIGI_YAWN_VOICE_FRAME)) {
                        Sound::PlayCharVoice(mCharacter, NCS_SE_VO_AKUBI, mCamSpacePos);
                    } else {
                        int idE = this->GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0);
                        dExtAnmModel_c *animE = mModels.mBodyModels[idE];
                        if (animE->WillHitFrame(ANIM_LUIGI_HANDRUB_FRAME)) {
                            Sound::PlayBank0(NCS_SE_PT_HANDRUB, mCamSpacePos);
                        }
                    }
                    break;
                }
                case PLAYER_CHAR_WARIO: {
                    int idF = this->GetBodyModelID(x1 & PLAYER_PARAM_CHAR_MASK, 0);
                    dExtAnmModel_c *animF = mModels.mBodyModels[idF];
                    if (animF->WillHitFrame(ANIM_WARIO_NECK_FRAME)) {
                        Sound::PlayBank0(NCS_SE_PT_WARIO_NECK, mCamSpacePos);
                    } else if (mModels.mBodyModels[this->GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0)]
                                   ->WillHitFrame(ANIM_WARIO_SHOULDER_FRAME_A) ||
                               mModels.mBodyModels[this->GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0)]
                                   ->WillHitFrame(ANIM_WARIO_SHOULDER_FRAME_B)) {
                        Sound::PlayBank0(NCS_SE_PT_WARIO_SHOULDER, mCamSpacePos);
                    }
                    break;
                }
                case PLAYER_CHAR_YOSHI: {
                    int idI = this->GetBodyModelID(x1 & PLAYER_PARAM_CHAR_MASK, 0);
                    dExtAnmModel_c *animI = mModels.mBodyModels[idI];
                    if (animI->WillHitFrame(ANIM_YOSHI_BOUND_FRAME)) {
                        Sound::PlayBank0(NCS_SE_PT_BOUND_NOCODE, mCamSpacePos);
                    }
                    break;
                }
                }
            }
            if (CheckWaitCancels(0)) {
                r4->mFlags &= ~ACTOR_FLAG_DROPPED;
                Sound::PlayCharVoice(mCharacter, NCS_SE_VO_STOP, mCamSpacePos);
            }
            break;
        }

        case PLAYER_WAIT_STEP_ASLEEP: {
            if (mMuteSleepVoice == 0 &&
                mModels.mBodyModels[this->GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0)]->WillHitFrame(1)) {
                Sound::PlayCharVoice(mCharacter, NCS_SE_VO_SLEEP0, mCamSpacePos);
            }
            if (!IsVsMode() && ((gSaveBlock.file.flags2 & FILE_FLAGS2_INTRO_DONE) == 0 ||
                                IsCastleFallCutsceneRunning()))
                break;
            if (mStateTimer == 0) {
                Sound::PlayCharVoice(mCharacter, NCS_SE_VO_STOP, mCamSpacePos);
                this->SetAnim(PLAYER_ANIM_SLEEP_TO_LIE, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
                mStateStep = PLAYER_WAIT_STEP_LIE_DOWN;
                mSleepStage = 1;
            }
            if (gControllerInputs[gActivePlayerSlot].pressed & PLAYER_INPUT_JUMP) {
                this->ChangeState(St_Jump);
                r4->mFlags &= ~ACTOR_FLAG_DROPPED;
                Sound::PlayCharVoice(mCharacter, NCS_SE_VO_STOP, mCamSpacePos);
                return 1;
            }
            if (CheckWakeUpInput() == 1 || (unsigned short)(mStateFlags & PLAYER_SF_CAMERA_ZOOM) != 0) {
                this->SetAnim(PLAYER_ANIM_SLEEP_END, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
                mStateStep = PLAYER_WAIT_STEP_END;
            }
            break;
        }

        case PLAYER_WAIT_STEP_LIE_DOWN: {
            if (this->FinishedAnim()) {
                this->SetAnim(PLAYER_ANIM_LIE_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
                mStateStep = PLAYER_WAIT_STEP_LYING;
                mSleepBubbleScale.x = 0;
                mSleepBubbleScale.y = 0;
                mSleepBubbleScale.z = 0;
                mSleepStage = YOSHI_SLEEP_STAGE_BUBBLE;
                mStateArg = 1;
            }
            if ((unsigned short)(mStateFlags & PLAYER_SF_CAMERA_ZOOM) != 0) {
                TryEnterCameraZoomState();
                return 1;
            }
            break;
        }

        case PLAYER_WAIT_STEP_SHIVER_START: {
            if (this->FinishedAnim()) {
                mStateStep = PLAYER_WAIT_STEP_SHIVER;
                this->SetAnim(PLAYER_ANIM_COLD_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
            }
            CheckWaitCancels(0);
            break;
        }

        case PLAYER_WAIT_STEP_LYING: {
            if (mStatePhase == 0) {
                UpdateSleepBubble();
                if (mMuteSleepVoice == 0 &&
                    mModels.mBodyModels[this->GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0)]->WillHitFrame(
                        SLEEP_VOICE_FRAME)) {
                    Sound::PlayCharVoice(mCharacter, NCS_SE_VO_SLEEP1, mCamSpacePos);
                }
            }
            {
                if (!IsVsMode() && ((gSaveBlock.file.flags2 & FILE_FLAGS2_INTRO_DONE) == 0 ||
                                    IsCastleFallCutsceneRunning()))
                    break;
                if (CheckWakeUpInput() == 1 || mSleepBubbleScale.x >= FX32_CONST(3) ||
                    mIsInShallowWater != 0 || (unsigned short)(mStateFlags & PLAYER_SF_CAMERA_ZOOM)) {
                    (this)->PlayYoshiWakeUpEffect();
                    mSleepStage = 0;
                    this->SetAnim(PLAYER_ANIM_LIE_END, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
                    mStateStep = PLAYER_WAIT_STEP_END;
                }
            }
            break;
        }

        case PLAYER_WAIT_STEP_SHIVER: {
            if (CheckWakeUpInput() == 1) {
                this->SetAnim(PLAYER_ANIM_COLD_WAIT_END, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
                mStateStep = PLAYER_WAIT_STEP_END;
            }
            break;
        }

        case PLAYER_WAIT_STEP_TIRED_START: {
            if (this->FinishedAnim()) {
                this->SetAnim(PLAYER_ANIM_DAMAGE_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
                mStateStep = PLAYER_WAIT_STEP_TIRED;
            }
            if ((unsigned short)(mStateFlags & PLAYER_SF_HELD_BY_MESSAGE) == 0) {
                CheckWaitCancels(0);
            }
            break;
        }

        case PLAYER_WAIT_STEP_END: {
            if (this->FinishedAnim()) {
                this->ChangeState(St_Walk);
            }
            break;
        }
        }
    }

    AdvanceAnims();
    return 1;
}

/* Asleep in ST_WAIT: returns 1 when the stick or a button wakes the player, 2 when he is
 * airborne (St_Fall). */
int daPly_c::CheckWakeUpInput() {
    struct E18 {
        short v;
        char pad[CONTROLLER_INPUT_STRIDE - sizeof(short)];
    };
    extern struct E18 gControllerInputsMag[];
    extern struct E18 gControllerInputsPressed[];
    extern dCamera_c *gCamera;

    unsigned char idx = gActivePlayerSlot;
    dCamera_c *p = gCamera;
    int cond = (gControllerInputsMag[idx].v >= FX32_CONST(0.125));
    if (cond | (((unsigned short)gControllerInputsPressed[idx].v) & (PLAYER_INPUT_ATTACK | PLAYER_INPUT_JUMP | PLAYER_INPUT_CROUCH | PLAYER_INPUT_DASH))) {
        p->mFlags &= ~ACTOR_FLAG_DROPPED;
        Sound::PlayCharVoice(mCharacter, NCS_SE_VO_STOP, mCamSpacePos);
        return 1;
    }
    if (mIsAirborne == 0)
        return 0;
    p->mFlags &= ~ACTOR_FLAG_DROPPED;
    ChangeState(St_Fall);
    return WAKE_UP_AIRBORNE;
}

void daPly_c::PlayYoshiWakeUpEffect() {

    Vector3 v;
    Vector3 off;
    if (this->mIsInShallowWater != 0)
        return;
    if (this->param1 != PLAYER_CHAR_YOSHI)
        return;
    Sound::PlayBank0(NCS_SE_PT_YOSSY_BUBBLE, this->mCamSpacePos);
    Sound::PlayCharVoice(this->mCharacter, NCS_SE_VO_SLEEP_STOP, this->mCamSpacePos);
    off.x = 0;
    off.y = FX32_CONST(30);
    off.z = FX32_CONST(100);
    Vec3_RotateYAndTranslate(&v, &this->mPos, this->mAngle.y, &off);
    Particle::System::NewSimple(kPtclPiranhaWakeA, v.x, v.y, v.z);
    Particle::System::NewSimple(kPtclPiranhaWakeB, v.x, v.y, v.z);
}

void daPly_c::UpdateSleepBubble() {

    int v;
    int r4;
    u32 id;

    id = param1;
    if (id != PLAYER_CHAR_YOSHI) return;

    r4 = mSleepBubbleScale.x;
    {
        dExtFrameCtrl_c &anim = *mModels.mBodyModels[GetBodyModelID(id & PLAYER_PARAM_CHAR_MASK, 0)];
        v = (u32)(anim.currFrame << 4) >> 0x10;
    }

    if (v >= SLEEP_BUBBLE_SHRINK_FIRST_FRAME && v <= SLEEP_BUBBLE_SHRINK_LAST_FRAME) {
        r4 -= SLEEP_BUBBLE_STEP;
    } else if (v >= SLEEP_BUBBLE_GROW_FIRST_FRAME && v <= SLEEP_BUBBLE_GROW_LAST_FRAME) {
        if (r4 < SLEEP_BUBBLE_FAST_FROM) r4 += SLEEP_BUBBLE_STEP;
        else r4 += SLEEP_BUBBLE_FAST_STEP;
    } else if (v == SLEEP_BUBBLE_POP_FRAME) {
        if (mStateArg != 0)
            r4 += SLEEP_BUBBLE_POP_STEP;
    }

    if (r4 < DEG(5.625)) r4 = DEG(5.625);
    if (r4 > DEG(90)) r4 = DEG(90);
    mSleepBubbleScale.x = r4;
    mSleepBubbleScale.y = r4;
    mSleepBubbleScale.z = r4;
}

/* ST_WAIT: the Y-button dash charge, or the idle anims (cold, then asleep after 1800 frames). */
int daPly_c::UpdateWaitAnim() {
    typedef struct { u16 flags; char pad[CONTROLLER_INPUT_STRIDE - sizeof(u16)]; } Entry24;
    extern Entry24 gControllerInputsHeld[];
    extern dCamera_c *gCamera;

    int r5;
    int id;

    mDashBoostTimer = 0;
    if (mIsMega != 0) {
        return 0;
    }

    if ((unsigned short)(mStateFlags & PLAYER_SF_HELD_BY_MESSAGE)) {
        return 1;
    }

    if (gControllerInputsHeld[gActivePlayerSlot].flags & PLAYER_INPUT_DASH) {
        if (mStateWork < DASH_CHARGE_FRAMES) {
            mStateWork += 1;
            r5 = mStateWork * DASH_ANIM_SPEED_STEP + FX32_CONST(1); // anim speed ramps up to FX32_CONST(3)
        } else {
            mDashBoostTimer = DASH_BOOST_TIMER_FRAMES;
            r5 = FX32_CONST(3);
            if (mIsInShallowWater == 0) {
                Particle::RunningSlidingDustAt(mPos.x, mPos.y, mPos.z);
            }
        }

        SetAnim(PLAYER_ANIM_RUN, PLAYER_ANIM_FLAG_LOOP, r5, 0);

        id = GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0);
        if (mModels.mBodyModels[id]->WillHitFrame(PLY_FOOTSTEP_FRAME_A) ||
            (id = GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0), mModels.mBodyModels[id]->WillHitFrame(PLY_FOOTSTEP_FRAME_B))) {
            PlayLandingEffects();
        }
        return 0;
    }

    mStateWork = 0;
    {
        int flag = 0;
        if (gGameMode == GAME_MODE_VS)
            flag = 1;
        if (flag != 0) {
            SetAnim(PLAYER_ANIM_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
            return 0;
        }
    }

    if (mSinkDepth > FX32_CONST(50)) {
        SetAnim(PLAYER_ANIM_SDROP_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
        return 0;
    }

    if (mStateStep == PLAYER_WAIT_STEP_STAND) {
        SetAnim(PLAYER_ANIM_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
        if (mStateTimer == 0) {
            char v = gCurrentSublevel;
            if (v == SUBLEVEL_SNOW_LAND || v == SUBLEVEL_SNOW_MT || (unsigned)(v - SUBLEVEL_EX_W_MAP) <= 1) {
                SetAnim(PLAYER_ANIM_COLD_WAIT_START, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
                mStateStep = PLAYER_WAIT_STEP_SHIVER_START;
            } else {
                mStateTimer = WAIT_SLEEP_TIMER_FRAMES;
                SetAnim(PLAYER_ANIM_SLEEP_START, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
                mStateStep = PLAYER_WAIT_STEP_FALL_ASLEEP;
            }
            gCamera->mFlags |= CAMERA_FLAG_FOV_BLEND;
        }
    } else {
        SetAnim(PLAYER_ANIM_DAMAGE_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
    }
    return 0;
}

int daPly_c::St_Wait_Init() {
    mStatePhase = 0;
    if (!IsVsMode() &&
        ((gSaveBlock.file.flags2 & FILE_FLAGS2_INTRO_DONE) == 0 || IsCastleFallCutsceneRunning())) {
        this->SetAnim(PLAYER_ANIM_OP_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
        mStateStep = PLAYER_WAIT_STEP_STAND;
        return 1;
    }

    if (mIsMega != 0) {
        if (!IsVsMode() && !(gSaveBlock.file.flags2 & FILE_FLAGS2_INTRO_DONE))
            this->SetAnim(PLAYER_ANIM_SU_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
        mStateTimer = SLEEP_IDLE_FRAMES;
        return 1;
    }

    if (mToxicSurfaceY != PLY_NO_FLOOR_Y && mPos.y < mToxicSurfaceY - FX32_CONST(100) && mIsMetal == 0 &&
        mIsVanish == 0) {
        mStateStep = PLAYER_WAIT_STEP_IN_GAS;
        this->SetAnim(PLAYER_ANIM_GAS_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
        return 1;
    }

    mStateStep = PLAYER_WAIT_STEP_STAND;
    if (mSinkDepth > FX32_CONST(50)) {
        this->SetAnim(PLAYER_ANIM_SDROP_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
    } else if (this->GetHealth() <= LOW_HEALTH_TIRED_MAX) {
        mStateStep = PLAYER_WAIT_STEP_TIRED_START;
        this->SetAnim(PLAYER_ANIM_DAMAGE_START, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    } else {
        this->SetAnim(PLAYER_ANIM_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
    }
    mStateTimer = SLEEP_IDLE_FRAMES;
    return 1;
}

void daPly_c::TurnAround() {

    mHorzSpeed = -mHorzSpeed;
    mAngle.y = mAngle.y + DEG(180);
    mPrevAngle.y = mAngle.y;
}

int daPly_c::St_TurnAround_Main() {

    extern u16 gControllerInputsPressed[];
    extern s16 gControllerInputsMag[];
    int r5v;
    s16 angle;
    int sel;
    int raw;
    int speed;

    raw = mDesiredAngleY;
    if (gControllerInputs[gActivePlayerSlot].mag != 0) {
        angle = (s16)(raw + DEG(180));
        sel = (mHorzSpeed < 0) ? FX32_CONST(1.5) : FX32_CONST(8); // the slope decel coefficient passed to GetSlopeDecel
        r5v = GetSlopeDecel(sel);
        ApproachAngle(&mPrevAngle.y, angle, 0x10, DEG(22.5), DEG(2.8125)); // turn 1/16 of the gap, at most 22.5 degrees, at least 2.8125 degrees
        speed = ScaleByCharFactor(FX32_CONST(40));
        ApproachLinear(mHorzSpeed, -speed, r5v);
    } else {
        this->ChangeState(St_Walk);
        return 1;
    }

    ApproachAngle(&mAngle.y, mPrevAngle.y, 8, DEG(45), DEG(11.25)); // turn 1/8 of the gap, at most 45 degrees, at least 11.25 degrees

    if ((gControllerInputs[gActivePlayerSlot].pressed & PLAYER_INPUT_JUMP) != 0) {
        this->ChangeState(St_SideFlip);
    } else if (mIsAirborne != 0) {
        this->ChangeState(St_Fall);
    } else if (mHorzSpeed <= FX32_CONST(18)) {
        if (!this->IsAnim(PLAYER_ANIM_TRNED))
            this->SetAnim(PLAYER_ANIM_TRNED, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
        if (this->FinishedAnim()) {
            TurnAround();
            this->ChangeState(St_Walk);
        }
    } else {
        SpawnGroundDust();
        mLoopingSoundHandle = Sound_KeepLoopingAtScaled(mLoopingSoundHandle, NCS_SEQARC_PLAYER, mGroundSoundType + NCS_SE_PL_SLIP_NOCODE,
                                            &mCamSpacePos, mHorzSpeed, 0);
    }

    AdvanceAnims();
    return 1;
}

int daPly_c::St_TurnAround_Init() {

    this->SetAnim(PLAYER_ANIM_TURN, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    mStateStep = 0;
    return 1;
}

int daPly_c::CheckGroundCancels(int arg) {
    extern unsigned char gControllerInputsPressed[];
    extern unsigned char gControllerInputsHeld[];

    if ((unsigned short)(mStateFlags & PLAYER_SF_TALK_PENDING))
        return 0;

    if (ShouldBeginSliding() != 0) {
        BeginSliding(SLIDE_BY_FACING);
        return 1;
    }
    if (TryEnterDizzyStarsState() != 0)
        return 1;
    if (TryResumeMouthful() != 0)
        return 1;

    {
        unsigned short buttons = gControllerInputs[gActivePlayerSlot].pressed;
        if (buttons & PLAYER_INPUT_ATTACK) {
            return BeginAttack() != 0;
        }
        if ((gControllerInputs[gActivePlayerSlot].held & PLAYER_INPUT_CROUCH) && (arg & 1) == 0) {
            if (HasSwallowableMouthObj() != 0) {
                ChangeState(St_Swallow);
            } else {
                mStateStep = 0;
                ChangeState(St_Crouch);
            }
            return 1;
        }
        if (buttons & PLAYER_INPUT_JUMP) {
            if (mCrouchTimer == 0) {
                ChangeState(St_Jump);
                return 1;
            }
            if (CheckCrouchJump() != 0)
                return 1;
        }
    }

    if (mIsAirborne != 0) {
        if (mPos.y - mGroundY >= FX32_CONST(40)) {
            ChangeState(St_Fall);
            return 1;
        }
    }
    return 0;
}

int daPly_c::St_Walk_Main() {

    if ((u16)(mStateFlags & PLAYER_SF_HELD_BY_MESSAGE)) {
        this->ChangeState(daPly_c::ST_WAIT);
        return 1;
    }
    if (TryUnusedCancel()) return 1;
    if (CheckGroundCancels(0))
        return 1;

    UpdateRunDust();
    short startYaw = mPrevAngle.y;
    if (UpdateWalkingSpeed())
        return 1;

    TiltBodyWalking(startYaw);

    if (mHorzSpeed == 0) {
        mAngle.y = mPrevAngle.y;
    } else {
        ApproachAngle(&mAngle.y, mPrevAngle.y, 4, DEG(45), DEG(11.25)); // turn 1/4 of the gap, at most 45 degrees, at least 11.25 degrees
    }

    if (mIsBraking != 0) {
        if (!this->IsAnim(PLAYER_ANIM_BREND)) {
            int result = Sound_KeepLoopingAtScaled(mLoopingSoundHandle, NCS_SEQARC_PLAYER, mGroundSoundType + NCS_SE_PL_SLIP_NOCODE,
                                       &mCamSpacePos, mHorzSpeed, 0);
            mLoopingSoundHandle = result;
        }
        if (this->FinishedAnim()) {
            if (this->IsAnim(PLAYER_ANIM_BRAKE)) {
                if (mHorzSpeed == 0) {
                    this->SetAnim(PLAYER_ANIM_BREND, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
                }
            } else {
                if (this->IsAnim(PLAYER_ANIM_BREND)) {
                    ClearBraking();
                }
            }
        }
    } else if (mHorzSpeed == 0 &&
               (gControllerInputs[gActivePlayerSlot].mag <
                    ((gControllerInputs[gActivePlayerSlot].mode != CONTROLLER_MODE_DUAL_HAND) ? STICK_LOW_SINGLE : STICK_LOW_DUAL) -
                        (mIsWalkPace << 7) ||
                (u16)(mStateFlags & (PLAYER_SF_CAMERA_ZOOM | PLAYER_SF_TELEPORT_REQUEST)) != 0)) {
        if (mIsMega != 0) {
            if (this->FinishedAnim() && this->IsAnim(PLAYER_ANIM_SU_WALK_END)) {
                this->ChangeState(daPly_c::ST_WAIT);
                mStateWork = 1;
                TryEnterCameraZoomState();
            }
        } else if (this->FinishedAnim() ||
                   !mModels.mBodyModels[this->GetBodyModelID((u8)param1, 0)]->GetFlags()) {
            this->ChangeState(daPly_c::ST_WAIT);
            mStateWork = 1;
            TryEnterCameraZoomState();
        }
    } else {
        UpdateWalkAnim();
        mStateWork = 1;
    }
    AdvanceAnims();
    return 1;
}

extern "C" {
static inline s16 GetStick(void)
{
    extern short gControllerInputsMag[];
    return *((s16 *) (((char *) gControllerInputsMag) + gActivePlayerSlot * CONTROLLER_INPUT_STRIDE));
}
static inline u8 GetMode(void)
{
    return gControllerInputs[gActivePlayerSlot].mode;
}
static inline u8 GetB14(void)
{
    extern unsigned char gControllerInputsTouching[];
    return gControllerInputs[gActivePlayerSlot].touching;
}
static inline int StickLo(void) { return (GetMode() != CONTROLLER_MODE_DUAL_HAND) ? STICK_LOW_SINGLE : STICK_LOW_DUAL; }
static inline int StickHi(void) { return (GetMode() != CONTROLLER_MODE_DUAL_HAND) ? STICK_HIGH_SINGLE : STICK_HIGH_DUAL; }
static inline int StickScale(void) { return (GetMode() != CONTROLLER_MODE_DUAL_HAND) ? STICK_SCALE_SINGLE : STICK_SCALE_DUAL; }
static inline int StickLoSpd(void) { return (GetMode() != CONTROLLER_MODE_DUAL_HAND) ? STICK_LOSPD_SINGLE : STICK_LOSPD_DUAL; }
static inline int StickHiSpd(void) { return (GetMode() != CONTROLLER_MODE_DUAL_HAND) ? STICK_HISPD_SINGLE : STICK_HISPD_DUAL; }
}

int daPly_c::UpdateWalkingSpeed() {
    extern short gControllerInputsMag[];
    extern char gControllerInputsHeld[];
    extern unsigned char gControllerInputsTouching[];
    int targetSpeed;
    int acc;
    s16 stick;
    s16 targetYaw;
    int yawDiff;
    targetSpeed = 0;
    stick = *((s16 *)(((char *)gControllerInputsMag) + (gActivePlayerSlot * CONTROLLER_INPUT_STRIDE)));
    acc = targetSpeed;
    if ((stick != 0) && (((u16)(mStateFlags & (PLAYER_SF_CAMERA_ZOOM | PLAYER_SF_TELEPORT_REQUEST))) == 0)) {
        mStickGraceTimer = STICK_GRACE_TIMER_FRAMES;
        if ((*((u8 *)(gControllerInputsTouching + (gActivePlayerSlot * CONTROLLER_INPUT_STRIDE)))) == 0) {
            targetSpeed = ScaleByCharFactor(FX32_CONST(20));
            acc = FX32_CONST(1);
            if (((gControllerInputs[gActivePlayerSlot].held) & PLAYER_INPUT_DASH) == 0) {
                if (mStateTimer != 0) {
                    targetSpeed = ScaleByCharFactor(FX32_CONST(10));
                }
            } else {
                targetSpeed = ScaleByCharFactor(FX32_CONST(40));
            }
        } else {
            if (GetStick() <= StickLo()) {
                targetSpeed = 0;
            } else if (GetStick() <= StickHi()) {
                int t = (GetStick() * StickScale()) >> 12;
                targetSpeed = (t - StickLoSpd()) << 15;
                targetSpeed = targetSpeed / (StickHiSpd() - StickLoSpd());
            } else {
                int a = ScaleByCharFactor(FX32_CONST(40));
                int b = ScaleByCharFactor(FX32_CONST(10));
                targetSpeed = ScaleByStickMag(a, b);
            }
            acc = FX32_CONST(1);
            if ((*((s16 *)(((char *)gControllerInputsMag) + (gActivePlayerSlot * CONTROLLER_INPUT_STRIDE)))) >= FX32_CONST(0.9375)) {
                acc = FX32_CONST(1);
            }
        }
        if (mDashBoostTimer != 0) {
            if (((gControllerInputs[gActivePlayerSlot].held) & PLAYER_INPUT_DASH) != 0) {
                u8 *p = &mDashBoostTimer;
                *p = (u8)((*p) - 1);
                targetSpeed = FX_MUL(targetSpeed, FX32_CONST(1.2));
                acc = FX32_CONST(30);
                SpawnGroundDust();
            } else {
                mDashBoostTimer = 0;
            }
        }
        {
            int v = mSinkDepth;
            if (v > FX32_CONST(10)) {
                int q = FX32_CONST(6.25) / (v >> 12);
                targetSpeed = FX_MUL(targetSpeed, q);
            }
        }
        mModelOffsetY = 0;
        if ((param1) == PLAYER_CHAR_LUIGI) {
            u16 h = mWaterRunTimer;
            if (((h != 0) && (mWaterRunLatch != 0)) && (h < WATER_RUN_TIMER_SLOW_FRAMES)) {
                int a = ScaleByCharFactor(FX32_CONST(40));
                int prod = h * a;
                {
                    int cap = prod / WATER_RUN_TIMER_SLOW_FRAMES;
                    if (targetSpeed > cap) {
                        targetSpeed = cap;
                    }
                }
                {
                    int offsetY = -((WATER_RUN_TIMER_SLOW_FRAMES - h) << 12);
                    offsetY = offsetY * 2;
                    mModelOffsetY = offsetY;
                }
            }
        }
        if (Slope_IsSteep(GetFloorClass(), mFloorNormal.y) != 0) {
            acc = FX32_CONST(1);
        }
        targetYaw = mDesiredAngleY;
        yawDiff = AngleDiff(mPrevAngle.y, targetYaw);
        if (yawDiff < 0) {
            yawDiff = -yawDiff;
        }
        if (yawDiff > DEG(135)) {
            int cur = mHorzSpeed;
            if ((cur >= ScaleByCharFactor(FX32_CONST(28))) && (mIsMega == 0)) {
                ChangeState(St_TurnAround);
                AdvanceAnims();
                return 1;
            }
            if (cur == 0) {
                mPrevAngle.y = targetYaw;
            } else {
                ApproachAngle(&mPrevAngle.y, targetYaw, 4, DEG(45), DEG(11.25)); // turn 1/4 of the gap, at most 45 degrees, at least 11.25 degrees
            }
        } else {
            int turnDivisor;
            int maxTurnStep;
            int slot;
            maxTurnStep = DEG(11.25);
            slot = gActivePlayerSlot * CONTROLLER_INPUT_STRIDE;
            turnDivisor = TURN_DIVISOR_MIN;
            if ((*((gControllerInputsTouching + slot))) == 0) {
                if ((*((s16 *)(((char *)gControllerInputsMag) + slot))) >= FX32_CONST(0.625)) {
                    if (AngleDiff(mPrevAngle.y, targetYaw) >= DEG(22.5)) {
                        if (mTurnRamp < TURN_RAMP_MAX) {
                            mTurnRamp++;
                            turnDivisor = (s16)(TURN_DIVISOR_MAX - (mTurnRamp >> 1));
                        }
                    } else {
                        turnDivisor = TURN_DIVISOR_MAX;
                        if (mTurnRamp >= TURN_RAMP_DECAY) {
                            mTurnRamp -= TURN_RAMP_DECAY;
                        }
                    }
                    maxTurnStep = (s16)((TURN_DIVISOR_MAX - (turnDivisor - TURN_DIVISOR_MIN)) << 3);
                } else if (mTurnRamp >= TURN_RAMP_DECAY) {
                    mTurnRamp -= TURN_RAMP_DECAY;
                }
            }
            ApproachAngle(&mPrevAngle.y, targetYaw, turnDivisor, DEG(45), maxTurnStep);
        }
        if (mIsBraking != 0) {
            ClearBraking();
        }
    } else {
        mDashBoostTimer = 0;
        if (mIsBraking != 0) {
            acc = GetSlopeDecel(FX32_CONST(2));
            SpawnGroundDust();
        } else if (mStickGraceTimer == 0) {
            if (mIsMega == 0)
                acc = FX32_CONST(1);
            else
                acc = FX32_CONST(4);
            if (mHorzSpeed < (-FX32_CONST(10))) {
                mHorzSpeed = -FX32_CONST(10);
            }
            if (mIsMega == 0) {
                if (mHorzSpeed > ScaleByCharFactor(FX32_CONST(16))) {
                    StartBraking();
                }
            }
        }
        if (mHorzSpeed < ScaleByCharFactor(FX32_CONST(10))) {
            mStateTimer = WALK_TIMER_FRAMES;
        }
    }
    UpdateGroundSpeed(targetSpeed, acc);
    TiltToFloor(1);
    mAngle.z = 0;
    return 0;
}

void daPly_c::TiltBodyWalking(int startYaw) {
    int threshold;
    int speed;
    short pitch;
    if (mIsMega)
        return;
    threshold = ScaleByCharFactor(FX32_CONST(28));
    speed = mHorzSpeed;
    if (speed < threshold) {
        mSpineRot[1] = 0;
        mSpineRot[2] = mSpineRot[1];
        return;
    }
    pitch = (short)(FX_MUL(((speed - threshold) / 12), 0x1c71)); // 0x1c71 is 40 degrees as an angle: the lean grows with the speed over the threshold
    {
        short t = pitch;
        if (t >= FX32_CONST(2)) t = FX32_CONST(2);
        ApproachAngle(&mSpineRot[2], t, 4, DEG(45), DEG(1.40625)); // turn 1/4 of the gap, at most 45 degrees, at least 1.40625 degrees
    }
    {
        short t = (short)((startYaw - mPrevAngle.y) * 6); // the turn lean is six times the yaw change
        if (t < -DEG(30)) t = -DEG(30);
        else if (t > DEG(30)) t = DEG(30);
        ApproachAngle(&mSpineRot[1], t, 8, DEG(1.40625), 0x10); // turn 1/8 of the gap, at most 1.40625 degrees, at least 0x10 units
    }
}

int daPly_c::St_Walk_Init() {
    extern short gControllerInputsMag;
    extern unsigned char gControllerInputsTouching;
    extern LevelRng sPlayerRng;
    if (this->GetHealth() == 0) {
        mStateStep = 1;
        this->ChangeState(St_DeadHit);
        return 1;
    }

    if (mHorzSpeed > ScaleByCharFactor(FX32_CONST(40))) {
        mHorzSpeed = ScaleByCharFactor(FX32_CONST(40));
    }
    if (mHorzSpeed < -FX32_CONST(14)) {
        mHorzSpeed = -FX32_CONST(14);
    }

    if (gControllerInputs[gActivePlayerSlot].mag == 0) {
        if (IsVsMode() ||
            ((gSaveBlock.file.flags2 & FILE_FLAGS2_INTRO_DONE) && !IsCastleFallCutsceneRunning())) {
            if (mIsMega != 0) {
                this->SetAnim(PLAYER_ANIM_SU_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
            } else {
                this->SetAnim(PLAYER_ANIM_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
            }
        }
    } else {
        UpdateWalkAnim();
    }
    mStateTimer = 0;
    if (gControllerInputs[gActivePlayerSlot].touching == 0) {
        if (mHorzSpeed == 0) {
            mStateTimer = WALK_TIMER_FRAMES;
        }
    }

    mPeakY = mPos.y;
    mStateWork = 0;
    mStateArg = 0;
    if (mHorzSpeed > ScaleByCharFactor(FX32_CONST(36))) {
        mStateArg = 1;
    }
    mStateFlags &= ~PLAYER_SF_JUMP_BUFFERED;
    mIsUnderwater = 0;
    ClearBraking();

    ClearClimbCollider();

    mRidingShell = 0;
    mHeldObj = 0;
    mGrabbedByActor = 0;
    mStateStep = 0;
    mEatingPlayer = 0;
    if (WasState(&daPly_c::ST_WAIT) != 0) {
        mWalkTimer = WALK_START_TIMER_FRAMES;
        if (gControllerInputs[gActivePlayerSlot].mag != 0) {
            mPrevAngle.y = mDesiredAngleY;
            mAngle.y = mPrevAngle.y;
        }
        if (mDashBoostTimer != 0) {
            unsigned int rnd = RandomIntInternal(&sPlayerRng.value);
            int idx = (rnd >> 6) & (NUM_DASH_VOICES - 1);
            int voiceId = sDashVoices[idx];
            Sound::PlayCharVoice(mCharacter, voiceId, mCamSpacePos);
        }
    }

    if (param1 == PLAYER_CHAR_LUIGI) {
        if (mIsInShallowWater == 0) {
            mDetectWater = 1;
        }
    }

    if (mIsMega != 0 && mScale.x != FX32_CONST(3)) {
        this->SetNoControlState(PLAYER_NOCTRL_MEGA_GROW, -1, 0);
    }
    return 1;
}

void daPly_c::ClearBraking() {
    mIsBraking = 0;
}

void daPly_c::StartBraking() {
    if (mIsAirborne != 0)
        return;
    if (mHorzSpeed > ScaleByCharFactor(FX32_CONST(16)))
        mHorzSpeed = ScaleByCharFactor(FX32_CONST(16));
    mIsBraking = 1;
    SetAnim(PLAYER_ANIM_BRAKE, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
}

void daPly_c::UpdateRunDust() {
    extern s16 gControllerInputsMag[];
    extern u8 gControllerInputsTouching[];
    extern u16 gControllerInputsHeld[];
    if (mIsInShallowWater != 0)
        return;
    if (gSubSoundID == NCS_BGM_MUGEN)
        return;

    if (mHorzSpeed < ScaleByCharFactor(FX32_CONST(36))) {
        if (gControllerInputs[gActivePlayerSlot].mag >= FX32_CONST(0.875)) {
            if (gControllerInputs[gActivePlayerSlot].touching != 0 ||
                (gControllerInputs[gActivePlayerSlot].held & PLAYER_INPUT_DASH)) {
                if (mIsMega != 0)
                    Particle::MegaRunningSlidingDustAt(mPos.x, mPos.y, mPos.z);
                else
                    Particle::RunningSlidingDustAt(mPos.x, mPos.y, mPos.z);
            }
        }
    }

    if (gControllerInputs[gActivePlayerSlot].touching == 0)
        return;

    if (mStateArg != 0) {
        if (mStateWaitTimer != 0) {
            if (mIsMega != 0)
                Particle::MegaRunningSlidingDustAt(mPos.x, mPos.y, mPos.z);
            else
                Particle::RunningSlidingDustAt(mPos.x, mPos.y, mPos.z);
        }
        if (mHorzSpeed < ScaleByCharFactor(FX32_CONST(28)))
            mStateArg = 0;
    } else {
        if (mHorzSpeed > ScaleByCharFactor(FX32_CONST(38))) {
            mStateWaitTimer = WALK_FAST_WAIT_FRAMES;
            mStateArg = 1;
        }
    }
}

/* The body model's frame controller: dExtAnm2Model_c's dExtFrameCtrl_c base. */
static inline dExtFrameCtrl_c &BodyAnim(daPly_c *player) {
    return *player->mModels.mBodyModels[player->GetBodyModelID((unsigned char)player->param1, 0)];
}
static inline u16 BodyAnimFrame(daPly_c *player) {
    return BodyAnim(player).currFrame >> 12;
}

void daPly_c::UpdateWalkAnim() {
    int flag = 0;

    if (gControllerInputs[gActivePlayerSlot].touching == 0) {
        if (!(gControllerInputs[gActivePlayerSlot].held & PLAYER_INPUT_DASH))
            flag = 1;
    } else {
        int k = (gControllerInputs[gActivePlayerSlot].mode != CONTROLLER_MODE_DUAL_HAND) ? STICK_FULL_SINGLE : STICK_FULL_DUAL;
        if (gControllerInputs[gActivePlayerSlot].mag < k + (this->mIsWalkPace << 7))
            flag = 1;
    }
    this->mIsWalkPace = flag;

    if (this->mIsMega != 0) {
        short v;
        this->SpawnMegaFootstep();
        if (this->IsAnim(PLAYER_ANIM_SU_WALK_START) != 0)
            return;
        v = gControllerInputs[gActivePlayerSlot].mag;
        if (v != 0) {
            if (flag != 0) {
                int spd;
                if (gControllerInputs[gActivePlayerSlot].touching == 0) {
                    spd = (this->mStateTimer != 0) ? FX32_CONST(1) : FX32_CONST(2);
                } else {
                    spd = v * 3; // the anim speed is three times the stick magnitude
                }
                SetAnim(PLAYER_ANIM_SU_WALK, PLAYER_ANIM_FLAG_LOOP, spd, 0);
                return;
            } else {
                SetAnim(PLAYER_ANIM_SU_RUN, PLAYER_ANIM_FLAG_LOOP, FX32_CONST(2), 0);
                return;
            }
        } else {
            SetAnim(PLAYER_ANIM_SU_WALK_END, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
            return;
        }
    } else {
        if (gControllerInputs[gActivePlayerSlot].touching != 0) {
            int thr;
            mStateStep++;
            thr = (gControllerInputs[gActivePlayerSlot].mode != CONTROLLER_MODE_DUAL_HAND) ? STICK_HIGH_SINGLE : STICK_HIGH_DUAL;
            if (gControllerInputs[gActivePlayerSlot].mag > thr)
                this->mStateStep = 0;
            if (!IsVsMode() && (!(gSaveBlock.file.flags2 & FILE_FLAGS2_INTRO_DONE) ||
                                IsCastleFallCutsceneRunning()))
                this->mStateStep = 0;
        } else {
            this->mStateStep = 0;
        }

        if (this->mSinkDepth > FX32_CONST(50)) {
            SetAnim(PLAYER_ANIM_SDROP_WALK, PLAYER_ANIM_FLAG_LOOP, gControllerInputs[gActivePlayerSlot].mag, BodyAnimFrame(this));
        } else if (this->mStateStep >= WALK_SOFT_STEP_FRAMES) {
            this->mStateStep = WALK_SOFT_STEP_FRAMES;
            SetAnim(PLAYER_ANIM_SOFT_STEP, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, BodyAnimFrame(this));
        } else if (this->mFloorClass == FLOOR_CLASS_VERY_SLIPPERY_A && gControllerInputs[gActivePlayerSlot].mag == 0) {
            Particle::RunningSlidingDustAt(this->mPos.x, this->mPos.y, this->mPos.z);
            SetAnim(PLAYER_ANIM_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
        } else if (this->mIsWalkPace != 0) {
            u16 s5 = BodyAnimFrame(this);
            int spd = this->mHorzSpeed >> 3;
            if (spd < FX32_CONST(0.25))
                spd = FX32_CONST(0.25);
            SetAnim(PLAYER_ANIM_WALK, PLAYER_ANIM_FLAG_LOOP, spd, s5);
        } else {
            int t = FX32_ONE - this->mFloorNormal.y;
            int f = (int)((((long long)t << 10) + 0x800) >> 12); // a quarter of (1 - normal.y), rounded
            int v;
            int diff = ScaleByCharFactor(FX32_CONST(28)) - this->mHorzSpeed;
            v = FX_MUL(diff, f);
            if (v < 0)
                v = 0;
            SetAnim(PLAYER_ANIM_RUN, PLAYER_ANIM_FLAG_LOOP, v + FX32_CONST(2.5), BodyAnimFrame(this));
        }

        if (BodyAnim(this).WillHitFrame(PLY_FOOTSTEP_FRAME_A) != 0 || BodyAnim(this).WillHitFrame(PLY_FOOTSTEP_FRAME_B) != 0) {
            PlayLandingEffects();
        }
    }
}

void daPly_c::PlayLandingEffects() {
    int id;
    if (mIsInShallowWater) {
        mParticle1 = Particle::System::NewCheckWaterRipple(mParticle1, kPtclShallowWaterLand,
                                                           mPos.x, gWaterHeight, mPos.z, 0);
    }
    if (mSinkDepth > FX32_CONST(50)) {
        Sound::PlayBank0(NCS_SE_PT_DEEPSANDWALK, mCamSpacePos);
    } else if (mStateStep >= WALK_SLOW_SOUND_FRAMES) {
        if (mIsMetal == 0) {
            Sound::PlayBank0(mGroundSoundType + NCS_SE_PT_SLOWWALK_NOCODE, mCamSpacePos);
        } else {
            Sound::PlayBank0(NCS_SE_PT_METAL_SLOWWALK, mCamSpacePos);
        }
    } else {
        if (mIsMetal == 0) {
            Sound_PlayAtWithPitch(NCS_SEQARC_PLAYER, mGroundSoundType + NCS_SE_PT_WALK_NOCODE, &mCamSpacePos, mHorzSpeed);
        } else {
            Sound_PlayAtWithPitch(NCS_SEQARC_PLAYER, NCS_SE_PT_METAL_WALK_W, &mCamSpacePos, mHorzSpeed);
        }
    }
    if (gSubSoundID == NCS_BGM_MUGEN)
        return;
    id = -1;
    if (mGroundSoundType != GROUND_SOUND_SNOW) {
        if (mGroundSoundType != GROUND_SOUND_SAND) {
            if (mGroundSoundType == GROUND_SOUND_FLOWER)
                id = kPtclMegaFootstepFlower;
        } else
            id = kPtclMegaFootstepSand;
    } else
        id = kPtclMegaFootstepSnow;
    if (id == -1) return;
    Particle::System::NewSimple(id, mPos.x, mPos.y, mPos.z);
}

/* Step the ground speed toward targetSpeed, then let the slope pull on it
 * while targetSpeed is nonzero or FloorIsSlippery has flagged the floor
 * (state flag bit 0). Returns 1 when the slope was applied. */
int daPly_c::UpdateGroundSpeed(int targetSpeed, int accel) {
    ApproachLinear(mHorzSpeed, targetSpeed, accel);
    if (targetSpeed != 0 || (unsigned short)(mStateFlags & PLAYER_SF_ON_SLIPPERY_FLOOR)) {
        ApplySlopeAccel();
        return 1;
    }
    return 0;
}

int daPly_c::St_Bonk_Main() {
    extern dCamera_c *gCamera;
    int rate;

    if (mStateTimer != 0) {
        mHorzSpeed = FX32_CONST(64);
        mSpeed.y = FX32_CONST(8);
    } else {
        rate = FX32_CONST(1);
        if (mIsAirborne == 0) {
            int v = mPrevVertSpeed;
            if (v < 0) {
                mSpeed.y = (-v) / 3; // bounce back with a third of the fall speed
                if (mSpeed.y <= FX32_ONE) {
                    mSpeed.y = 0;
                }
            }

            if (mStateArg == 0) {
                Sound::PlayBank0(mGroundSoundType + NCS_SE_PT_BOUND_NOCODE, mCamSpacePos);
                Sound::PlayCharVoice(mCharacter, NCS_SE_VO_FALL_BUT, mCamSpacePos);
                mStateArg = 1;
            }

            if (mPeakY - mPos.y > FX32_CONST(3000)) {
                gCamera->ShakeFromPoint(&mPos, FX32_CONST(2000));
            }

            rate = FX32_CONST(1.5);
        }

        ApproachLinear(mHorzSpeed, 0, rate);

        if (mHorzSpeed != 0 || mIsAirborne != 0) {
            u32 arg = (u8)param1;
            int modelIdx = this->GetBodyModelID(arg, 0);
            if (mModels.mBodyModels[modelIdx]->WillHitFrame(0x2e) != 0) { // frame from which mStateWork is 1
                mStateWork = 1;
            }
        } else {
            mStateWork = 0;
            if (this->FinishedAnim() != 0) {
                mPrevAngle.y = mPrevAngle.y + DEG(180);
                mAngle.y = mPrevAngle.y;
                this->ChangeState(St_Walk);
                return 1;
            }
        }
        if (mStateWork == 0) {
            AdvanceAnims();
        }
        mPrevVertSpeed = mSpeed.y;
    }
    return 1;
}

int daPly_c::St_Bonk_Init() {
    this->SetAnim(PLAYER_ANIM_BKDWN, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    mStateTimer = BONK_TIMER_FRAMES;
    mHorzSpeed = FX32_CONST(0.015625);
    mSpeed.y = FX32_CONST(10);
    mStateWork = 0;
    return 1;
}

extern "C" {
extern daPly_c::State St_Bonk;
}

void daPly_c::BlowAway(short v) {

    if (mIsMetal)
        return;
    if (mIsBalloon)
        return;
    mPrevAngle.y = v;
    mAngle.y = (short)(v + DEG(180));
    this->ChangeState(St_Bonk);
}

/* Burn-in-lava, per frame: kills the player once outside battle levels, spawns
 * smoke/steam particles with the burn SFX, then runs the three-hop bounce
 * (halving horizontal speed each hop, hop height 0x14000 then 0xa000) until
 * the burnt animation finishes, and leaves via state change or death.
 */
/* current level id */
/* sin/cos pair table, indexed by angle >> 4 */
/* the walk state */
int daPly_c::St_BurnLava_Main() {
    if (gMeterShownHealth == 0 && mStateArg == 0) {
        KillPlayer();
        mStateArg = 1;
        mIsBodyClsnEnabled = 0;
    }

    {
        s8 lv = gCurrentSublevel;
        if (lv != SUBLEVEL_SNOW_LAND && lv != SUBLEVEL_EX_WARIO && mSpeed.y >= 0) {
            Vector3_16f dir;
            Vector3 pos(mPos.x, mPos.y, mPos.z - FX32_CONST(30));
            /* The u16 cast is the semantics, not a missing type fix. mAngle.y
               really is signed -- AngleDiff takes it signed and mPrevAngle.y is
               assigned from it directly -- but indexing this table wants the
               angle to WRAP, so the shift must be logical. Spelling it
               `mAngle.y >> 4` costs 2 words and changes the meaning for
               negative angles. */
            dir.x = FX_SinCosTable_[((u16)mAngle.y >> 4) * 2];
            dir.y = 0;
            dir.z = FX_SinCosTable_[((u16)mAngle.y >> 4) * 2 + 1];
            mParticle1 =
                Particle::System::New(mParticle1, kPtclPlayerBurnA, pos.x, pos.y, pos.z, &dir, 0);
            mParticle2 =
                Particle::System::New(mParticle2, kPtclPlayerBurnB, pos.x, pos.y, pos.z, &dir, 0);
            mLoopingSoundHandle = Sound::PlayLong(mLoopingSoundHandle, 0, NCS_SE_PL_SMOKE, mCamSpacePos, 0);
        }
    }

    if (mStateStep == 0) {
        UpdateAirMovement(FX32_CONST(1), FX32_CONST(1));
        if (mIsAirborne == 0) {
            mStateWork++;
            if (mStateWork >= 3) { // third landing
                this->SetAnim(PLAYER_ANIM_FJPEND, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
                mHorzSpeed = 0;
                mStateStep++;
            } else {
                mHorzSpeed >>= 1;
                mIsAirborne = 1;
                mLandSoundPlayed = 0;
                if (mStateWork == 1)
                    mSpeed.y = FX32_CONST(20);
                else
                    mSpeed.y = FX32_CONST(10);
            }
        }
    } else {
        if (FinishedAnim() != 0) {
            mPrevAngle.y = mAngle.y;
            if (GetHealth() == 0)
                Die(PLAYER_DEATH_KNOCKED_DOWN);
            else
                this->ChangeState(St_Walk);
        }
    }

    AdvanceAnims();
    return 1;
}

int daPly_c::St_BurnLava_Init() {
    mIsInAirState = 1;
    mJumpComboStage = JUMP_COMBO_SINGLE;
    mIsAirborne = 1;
    mLandSoundPlayed = 0;
    mIsTakingDamage = 1;
    this->SetAnim(PLAYER_ANIM_FIREJMP, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
    mHorzSpeed = 0;
    mSpeed.y = FX32_CONST(100);
    mStateWork = 0;
    mStateStep = 0;
    if (WasState(&St_BurnLava) == 0) {
        mStateArg = 0;
    }
    TakeDamage(3 * PLAYER_HEALTH_UNIT, 1); // burning costs 3 wedges
    Sound::PlayCharVoice(mCharacter, NCS_SE_VO_FIRE, mCamSpacePos);
    return 1;
}

int daPly_c::TryEnterBurnLavaState() {

    if (this->IsState(St_Shell) || this->IsState(St_CrazedCrate) ||
        this->mIsMetal != 0 || this->mIsNoControl != 0)
        return 0;
    this->ChangeState(St_BurnLava);
    return 1;
}

/* daPly_c burn-in-fire state: early-exits via ChangeState on a couple of
 * flag checks, then (unless blocked by a hazard-level check) spawns two
 * fire/smoke particles plus a burn sound at the player's position offset
 * upward, then runs a small state machine (0/1) driving the burn anim and
 * a homing turn+speed approach before handing off to the common per-frame
 * tail function.
 */

int daPly_c::St_BurnFire_Main() {

    extern u16 gControllerInputsPressed[];
    extern s16 gControllerInputsMag[];
    extern void PlayBank3SoundAtPosition(unsigned int id, const Vector3 *v);
    int speed = 0;

    if (mStateWork >= BURN_WORK_END || mIsMetal != 0) {
        this->ChangeState(St_Walk);
        return 1;
    }

    if (mIsInShallowWater != 0) {
        PlayBank3SoundAtPosition(NCS_SE_SCT_FIRE_GO_OUT, &mCamSpacePos);
        this->ChangeState(St_Walk);
        return 1;
    }

    {
        u16 lvl = mStateTimer;
        if (lvl == 80 || lvl == 50 || lvl == 20) { // one health unit is lost when the timer reads 80, 50 and 20
            if (TakeDamage(PLAYER_HEALTH_UNIT, 1) != 0) {
                Die(PLAYER_DEATH_KNOCKED_DOWN);
                return 1;
            }
        }
    }

    *(&mStateWork) += BURN_WORK_STEP;

    {
        Vector3_16f dir;
        Vector3 pos(mPos.x, mPos.y + FX32_CONST(50), mPos.z - FX32_CONST(30));

        dir.x = FX_SinCosTable_[((u16)mAngle.y >> 4) * 2];
        dir.y = 0;
        dir.z = FX_SinCosTable_[((u16)mAngle.y >> 4) * 2 + 1];

        mParticle1 =
            Particle::System::New(mParticle1, kPtclPlayerBurnA, pos.x, pos.y, pos.z, &dir, 0);
        mParticle2 =
            Particle::System::New(mParticle2, kPtclPlayerBurnB, pos.x, pos.y, pos.z, &dir, 0);
        mLoopingSoundHandle = Sound::PlayLong(mLoopingSoundHandle, 0, NCS_SE_PL_SMOKE, mCamSpacePos, 0);
    }

    switch (mStateStep) {
    case BURN_STEP_JUMP:
        if (this->IsAnim(PLAYER_ANIM_JUMP) != 0) {
            this->mStateWork += 1;
        }
        if (mIsAirborne == 0) {
            mStateStep = BURN_STEP_RUN;
            this->SetAnim(PLAYER_ANIM_RUN, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
            dExtFrameCtrl_c &anim = *mModels.mBodyModels[this->GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0)];
            anim.speed = FX32_CONST(4);
        }
        break;
    case BURN_STEP_RUN:
        {
        if ((gControllerInputs[gActivePlayerSlot].pressed & PLAYER_INPUT_JUMP) != 0) {
            mStateStep = BURN_STEP_JUMP;
            this->SetAnim(PLAYER_ANIM_JUMP, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
            mIsAirborne = 1;
            mLandSoundPlayed = 0;
            mSpeed.y = FX32_CONST(30);
            break;
        }
        }
        if (mIsAirborne != 0) {
            mStateStep = BURN_STEP_JUMP;
            this->SetAnim(PLAYER_ANIM_LAND, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
            mIsAirborne = 1;
            mLandSoundPlayed = 0;
            break;
        }
        this->SetAnim(PLAYER_ANIM_RUN, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
        {
            dExtFrameCtrl_c &anim = *mModels.mBodyModels[this->GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0)];
            anim.speed = FX32_CONST(4);
        }
        {
            speed = FX32_CONST(40);
            if (gControllerInputs[gActivePlayerSlot].mag != 0) {
                ApproachAngle(&mAngle.y, mDesiredAngleY, 8, DEG(90), 0x10); // turn 1/8 of the gap, at most 90 degrees, at least 0x10 units
            }
            mPrevAngle.y = mAngle.y;
        }
        break;
    }

    ApproachLinear(mHorzSpeed, speed, FX32_ONE);
    AdvanceAnims();
    return 1;
}

int daPly_c::St_BurnFire_Init() {
    mIsTakingDamage = 1;
    mIsAirborne = 1;
    mLandSoundPlayed = 0;
    this->SetAnim(PLAYER_ANIM_FIREJMP, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
    mStateStep = BURN_STEP_JUMP;
    mStateTimer = BURN_TIMER_FRAMES;
    /* mFloorClass == 1 is the class SetFloorSurfaceInfo latches on (see the
       CLPS block in daPly_c.h): on it the player is planted on the ground
       instead of being popped upward by the burn. */
    if (mFloorClass != FLOOR_CLASS_GRIPPY_A) {
        mSpeed.y = FX32_CONST(30);
    } else {
        mPos.y = mGroundY;
    }
    mHorzSpeed = 0;
    mStateWork = 0;
    Sound::PlayCharVoice(mCharacter, NCS_SE_VO_FIRE, mCamSpacePos);
    return 1;
}

int daPly_c::Burn() {

    if (IsVulnerable() == 0)
        return 0;
    if (mIsMetal || mIsUnderwater)
        return 0;
    this->ChangeState(St_BurnFire);
    return 1;
}

/* Electrocution, per frame: a looping shock sound and three stacked particle
 * systems at the player's position raised 0x32000, then when the state timer
 * expires the two low bits of mStateWork decide where to go -- bit 0 selects
 * the "took damage" path over a plain exit, bit 1 selects the swimming exit
 * over the walking one.
 *
 * The particle point is a Vector3 declared up front and filled after the
 * sound call; constructing it at the declaration is 23 words off.
 */
/* the walk state */
/* the swim state */
int daPly_c::St_Electrocute_Main() {
    Vector3 pos;

    mLoopingSoundHandle = Sound::PlayLong(mLoopingSoundHandle, 0, NCS_SE_PL_SPARK, mCamSpacePos, 0);

    pos = mPos;
    pos.y += FX32_CONST(50);
    mParticle1 = Particle::System::New(mParticle1, kPtclElectrocuteA, pos.x, pos.y, pos.z, 0, 0);
    mParticle2 = Particle::System::New(mParticle2, kPtclElectrocuteB, pos.x, pos.y, pos.z, 0, 0);
    mParticle3 = Particle::System::New(mParticle3, kPtclElectrocuteC, pos.x, pos.y, pos.z, 0, 0);

    if (mStateTimer == 0) {
        u8 flags = mStateWork;
        if ((flags & 1) == 0) {
            mInvincibleTimer = HURT_INVINCIBLE_FRAMES;
            flags = mStateWork;
            if ((flags & ELECTROCUTE_WORK_UNDERWATER) == 0) {
                this->ChangeState(St_Walk);
            } else {
                this->ChangeState(St_Swim);
            }
        } else {
            if ((flags & ELECTROCUTE_WORK_UNDERWATER) != 0) {
                Die(PLAYER_DEATH_DROWNED);
            } else {
                mInvincibleTimer = HURT_INVINCIBLE_FRAMES;
                if (Die(PLAYER_DEATH_ELECTROCUTED) == 0) {
                    this->ChangeState(St_Walk);
                }
            }
        }
    }

    AdvanceAnims();
    return 1;
}

int daPly_c::St_Electrocute_Init() {
    DropHeldObj();
    mIsTakingDamage = 1;
    mStateTimer = ELECTROCUTE_FRAMES;
    mInvincibleTimer = ELECTROCUTE_INVINCIBLE_FRAMES;
    mHorzSpeed = 0;
    mSpeed.y = 0;
    mVertAccel = 0;
    this->SetAnim(PLAYER_ANIM_E_SHOCK, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
    Sound::PlayCharVoice(mCharacter, NCS_SE_VO_DAMAGE_H, mCamSpacePos);
    return 1;
}

int daPly_c::Shock(unsigned int j) {

    if (IsVulnerable() == 0)
        return 0;
    if (mIsMetal)
        j = 0;
    mStateWork = 0;
    if (TakeDamage(j << 8, 1))
        mStateWork = 1;
    if (mIsUnderwater) {
        unsigned char *p = &this->mStateWork;
        *p |= ELECTROCUTE_WORK_UNDERWATER;
    }
    this->ChangeState(St_Electrocute);
    return 1;
}

/* Called on the player inside Yoshi's mouth when Yoshi swallows: copies Yoshi's angles, puts the
 * player 0x64000 behind him, spawns a daYegg_c (actor 9, param 2) that points back at the
 * player, hides the player (mOpacity 0), starts the 210 frame egg timer at step 3 and clears the
 * eater link. */
int daPly_c::TurnIntoYoshiEgg() {
    typedef long long s64;
    Vector3 pos;
    void *spawned;
    short *rp;
    int *pp;
    int a;

    if (this->IsState(St_InYoshiMouth) == 0) {
        return 0;
    }

    rp = &this->mEatingPlayer->mAngle.x;
    this->mAngle.x = rp[0];
    this->mAngle.y = rp[1];
    this->mAngle.z = rp[2];
    this->mPrevAngle.x = this->mAngle.x;
    this->mPrevAngle.y = this->mAngle.y;
    this->mPrevAngle.z = this->mAngle.z;

    pp = &this->mEatingPlayer->mPos.x;
    pos.x = pp[0];
    pos.y = pp[1];
    pos.z = pp[2];

    a = (unsigned short)(short)(this->mAngle.y + DEG(180)) >> 4;
    pos.x = pos.x + FX_MUL(FX_SinCosTable_[a * 2], FX32_CONST(100));
    a = (unsigned short)(short)(this->mAngle.y + DEG(180)) >> 4;
    pos.z = pos.z + FX_MUL(FX_SinCosTable_[a * 2 + 1], FX32_CONST(100));

    this->mPos.x = pos.x;
    this->mPos.y = pos.y;
    this->mPos.z = pos.z;

    spawned = dActor_c::Spawn(daPly_ACTOR_YOSHI_EGG, 2, pos, 0, this->mAreaId, -1); // spawn parameter 2 of the egg that carries a player
    ((daYegg_c *)spawned)->mPlayer = this;
    this->mOpacity = 0;
    this->mStateTimer = YOSHI_EGG_FRAMES;
    this->mdCcAcPos_c.flags &= ~DCC_CHAR_MOVEMENT;
    this->mStateStep = PLAYER_MOUTH_STEP_IN_EGG;
    this->mPrevVertSpeed = 0;
    this->mEatingPlayer = 0;
    return 1;
}

/* Back to St_YoshiPower while a hidden player is still in Yoshi's mouth. */
int daPly_c::TryResumeMouthful() {
    void* p;
    u16 f = mStateFlags & PLAYER_SF_MOUTHFUL;
    if (f == 0)
        return 0;
    p = (void *)mObjInMouth;
    if (p == 0 || ((daPly_c *)p)->IsHiddenInYoshiMouth() == 0) {
        *(u16 *)(void *)(int)(&mStateFlags) &= ~PLAYER_SF_MOUTHFUL;
        return 0;
    }
    ChangeState(St_YoshiPower);
    return 1;
}

/* Spits a player out of Yoshi's mouth (only from St_InYoshiMouth): copies Yoshi's angles,
 * launches at 0x18000 horizontally and vertically in anim 0x56, places the player 0x50000 ahead
 * of Yoshi (or at him if a wall is in the way), shows him again (mOpacity 0x1f) and goes to step
 * 2 with a 4 frame timer and mIsTakingDamage set. */
int daPly_c::BeSpitOut() {
    daPly_c *player = (daPly_c *)this;
    Vector3 v1;
    Vector3 v2;
    daPly_c *d0;
    short* m;
    Vector3 *p;
    int y1;
    int shifted;

    if (player->IsState(St_InYoshiMouth) == 0)
        return 0;
    player->SetAnim(PLAYER_ANIM_ROLL, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);

    d0 = player->mEatingPlayer;
    m = &d0->mAngle.x;
    player->mPrevAngle.x = m[0];
    player->mPrevAngle.y = m[1];
    player->mPrevAngle.z = m[2];
    player->mAngle.y = player->mPrevAngle.y;
    player->mHorzSpeed = FX32_CONST(24);
    player->mSpeed.y = FX32_CONST(24);

    p = &player->mEatingPlayer->mPos;
    v1.x = p->x;
    y1 = p->y;
    v1.y = y1;
    v1.z = p->z;
    v1.y = y1 + FX32_CONST(50);

    shifted = (unsigned short)player->mAngle.y >> 4;
    v2.x = v1.x + FX_MUL(FX_SinCosTable_[shifted * 2], FX32_CONST(80));
    v2.y = v1.y;
    v2.z = v1.z + FX_MUL(FX_SinCosTable_[shifted * 2 + 1], FX32_CONST(80));

    dBgCh_Lin line;
    line.SetObjAndLine(v1, v2, player);
    if (line.DetectClsn()) {
        player->mPos.x = v1.x;
        player->mPos.y = v1.y;
        player->mPos.z = v1.z;
        player->mHorzSpeed = FX32_CONST(8);
    } else {
        player->mPos.x = v2.x;
        player->mPos.y = v2.y;
        player->mPos.z = v2.z;
    }
    player->mOpacity = PLAYER_OPACITY_MAX;
    player->mdCcAcPos_c.flags &= ~DCC_CHAR_MOVEMENT;
    player->mStateStep = PLAYER_MOUTH_STEP_SPAT_OUT;
    player->mStateTimer = SPAT_OUT_FRAMES;
    player->mIsTakingDamage = 1;
    player->mEatingPlayer = 0;
    return 1;
}

/* Called on a player Yoshi has just taken into his mouth: if he is not in St_InYoshiMouth the
 * eater link is dropped and he returns to the walk state; otherwise PLAYER_MOUTH_STEP_HIDDEN with a 90 frame timer
 * and mOpacity 0 (see IsHiddenInYoshiMouth). */
int daPly_c::HideInYoshiMouth() {

    if (!this->IsState(St_InYoshiMouth)) {
        this->mEatingPlayer = 0;
        this->ChangeState(St_Walk);
        return 0;
    }
    this->mStateStep = PLAYER_MOUTH_STEP_HIDDEN;
    this->mStateTimer = YOSHI_MOUTH_HOLD_FRAMES;
    this->mOpacity = 0;
    return 1;
}

/* Swallowed by a Yoshi player: unless one already holds this player, remember
 * the Yoshi and enter the in-Yoshi's-mouth state. */
int daPly_c::EatenByYoshi(daPly_c *yoshi) {
    if (mEatingPlayer != 0)
        return 0;
    mEatingPlayer = yoshi;
    SetAnim(PLAYER_ANIM_RUN, PLAYER_ANIM_FLAG_LOOP, FX32_CONST(3), 0);
    mStateStep = PLAYER_MOUTH_STEP_EATEN;
    ChangeState(St_InYoshiMouth);
    return 1;
}

/* daYegg_c asks its player each frame: while the player is inside the egg (St_InYoshiMouth,
 * PLAYER_MOUTH_STEP_IN_EGG) and mStateWork is non-zero it returns 1 with a random 0..3 in *a (which tilt pair to use)
 * and mStateWork in *b (the tilt scale). */
int daPly_c::GetEggWobble(unsigned char *a, unsigned char *b) {
    extern LevelRng sPlayerRng;

    if (this->IsState(St_InYoshiMouth) && this->mStateStep == PLAYER_MOUTH_STEP_IN_EGG && this->mStateWork != 0) {
        *a = ((unsigned)RandomIntInternal(&sPlayerRng.value) >> 4) & 3; // a random value from 0 to 3
        *b = this->mStateWork;
        return 1;
    }
    return 0;
}

/* 1 while the player is hidden in St_InYoshiMouth (PLAYER_MOUTH_STEP_HIDDEN), the stage HideInYoshiMouth starts.
 * Asked by TryResumeMouthful. */
int daPly_c::IsHiddenInYoshiMouth() {
    if (this->IsState(St_InYoshiMouth)) {
        if (this->mStateStep == PLAYER_MOUTH_STEP_HIDDEN)
            return 1;
    }
    return 0;
}

extern "C" {
extern daPly_c::State St_InYoshiMouth;
}

int daPly_c::IsInsideEgg() {

    if (this->IsState(St_InYoshiMouth)) {
        if (this->mStateStep == PLAYER_MOUTH_STEP_IN_EGG)
            return 1;
    }
    return 0;
}

/* Leaving the state Yoshi has you in: two body
 * collision bits are cleared and two markers set, then it returns 1.
 *
 * `return 1` is not decoration here. ChangeState calls mCleanup FIRST, on the
 * state being left, and TESTS the result -- a 0 vetoes the transition. So this
 * handler's return value is what lets the player leave Yoshi's mouth at all.
 *
 * The flags cleared here are the body collider's own `flags` (dCc_c's),
 * reached through mdCcAcPos_c. Clearing 0x2000 and 0x2 in it is what a
 * cleanup of a carried state looks like; the collider is then re-enabled and
 * the player made fully opaque again.
 *
 * THE TWO CLEARS DO NOT MERGE. `*p &= ~0x2002` is one instruction shorter and
 * changes the size, so the ROM really does mask twice; measured, not assumed.
 * The `(long long)` round-trip the placeholder body carried was free, and is
 * gone.
 */
int daPly_c::St_InYoshiMouth_Cleanup() {
    unsigned int *p = &mdCcAcPos_c.flags;
    *p &= ~DCC_EGG;
    *p &= ~DCC_CHAR_MOVEMENT;
    mIsBodyClsnEnabled = 1;
    mOpacity = PLAYER_OPACITY_MAX;
    return 1;
}

int daPly_c::St_InYoshiMouth_Main() {
    switch (mStateStep) {
    case PLAYER_MOUTH_STEP_EATEN:
        break;
    case PLAYER_MOUTH_STEP_HIDDEN:
        {
        daPly_c *r4 = mEatingPlayer;
        daPly_c *eater = r4;
        u32 t;
        int d;
        if (r4 != 0 && eater->mObjInMouth != this) {
            if ((this)->BeSpitOut())
                return 1;
        }
            {
                int *p = &eater->mPos.x;
                mPos.x = p[0];
                mPos.y = p[1];
                mPos.z = p[2];
            }
            d = CountMashInputs();
            t = eater->mMouthHoldTimer;
            if (eater->mIsNoControl == 0 && eater->mIsTakingDamage == 0) {
                t = (u16)(t - d);
                mStatePhase += d;
                if ((s16)t < 0)
                    t = 0;
            }
            if (t <= 1 && mStatePhase >= 0x1e) { // mStatePhase counts the frames spent in the mouth: 30 must pass first
                Vector3 res;
                Vector3 addv;
                Vector3 hv;
                addv.x = 0;
                addv.y = FX32_CONST(100);
                addv.z = FX32_CONST(100);
                Vec3_RotateYAndTranslate(&res, &eater->mPos, eater->mAngle.y, &addv);
                hv.x = res.x;
                hv.y = res.y;
                hv.z = res.z;
                r4->Hurt(hv, 1, 0, 0, (eater->param1 + 1) & 0xff, 1); // the eater's character plus 1, as a byte
                this->ChangeState(St_Jump);
                eater->mObjInMouth = 0;
                mEatingPlayer = 0;
                return 1;
            }
            eater->mMouthHoldTimer = (s16)t;
            break;
        }
    case PLAYER_MOUTH_STEP_SPAT_OUT:
        if (mStateTimer == 0)
            mdCcAcPos_c.flags |= DCC_EGG;
        if (this->FinishedAnim()) {
            mStateStep = 3; // hurt kind 3, one above HURT_KIND_BIG
            mHurtDamage = 1;
            this->ChangeState(St_Hurt);
        }
        break;
    case PLAYER_MOUTH_STEP_IN_EGG: {
        int d = CountMashInputs();
        mStateTimer -= (d << 2);
        mStateWork = d;
        if ((s16)mStateTimer <= 0) {
            mStateTimer = 0;
            mOpacity = PLAYER_OPACITY_MAX;
            this->ChangeState(St_SmallLaunchUp);
        }
    } break;
    }
    AdvanceAnims();
    return 1;
}

int daPly_c::St_InYoshiMouth_Init() {
    unsigned int r3;

    ReleaseHeldAndMouthObjs(0);
    r3 = 0;
    mStateWork = (unsigned char)r3;
    mStatePhase = (unsigned char)r3;
    mdCcAcPos_c.flags |= DCC_CHAR_MOVEMENT;
    mIsBodyClsnEnabled = (unsigned char)r3;
    return 1;
}

int daPly_c::AddToHeldObjQueue(dActor_c *val) {
    int i;
    dActor_c **arr;
    arr = mHeldObjQueue;
    for (i = 0; i < HELD_OBJ_QUEUE_SIZE; i++) {
        if (arr[i] == 0) {
            arr[i] = val;
            return 1;
        }
    }
    return 0;
}

void daPly_c::SpawnEgg() {
    Vector3_16 rot;
    Vector3 pos;

    pos = mPos;
    pos.x -= FX_MUL(FX_SinIdx((u16)mAngle.y >> 4), FX32_CONST(20));
    pos.y -= FX_MUL(FX_CosIdx((u16)mAngle.y >> 4), FX32_CONST(20));

    short rotY = mAngle.y;
    rot.x = 0;
    rot.z = 0;
    rot.y = rotY;

    daYegg_c *spawned = (daYegg_c *)dActor_c::Spawn(daPly_ACTOR_YOSHI_EGG, mEggParams << 4, pos, &rot, mAreaId, -1);
    spawned->mPlayer = this;
    AddToHeldObjQueue(spawned);
    mEggParams = 0;
}

int daPly_c::St_Swallow_Main() {
    /* Raw on purpose: gDebugSettings (untyped arm9 .bss, 8 TUs) has no recovered layout. */
    extern int gDebugSettings[];
    dActor_c *p360;

    if (mModels.mBodyModels[this->GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0)]->WillHitFrame(YOSHI_MOUTH_ANIM_RESET_FRAME)) {
        ResetYoshiMouthAnim();
    } else if (mModels.mBodyModels[this->GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0)]->WillHitFrame(YOSHI_EGG_LAY_FRAME) != 0) {
        p360 = mObjInMouth;
        if (p360 != 0) {
            if (IsPlayerActor(p360)) {
                p360->mAngle.x = mAngle.x;
                p360->mAngle.y = mAngle.y;
                p360->mAngle.z = mAngle.z;
                ((daPly_c *)(void *)mObjInMouth)->TurnIntoYoshiEgg();
                Sound::PlayCharVoice(0, NCS_SE_PT_YOSSY_EGG, mCamSpacePos);
            } else {
                p360->OnTurnIntoEgg(*this);
                void *q = mObjInMouth;
                if (((dActor_c *)q)->OnYoshiTryEat() != YOSHI_EAT_PLAYER &&
                    (unsigned short)(mStateFlags & PLAYER_SF_FIRE_IN_MOUTH) == 0) {
                    unsigned char flag = 0;
                    if (IsActorID(mObjInMouth, daPly_ACTOR_BLOCK_S) ||
                        *(int *)((char *)gDebugSettings + DEBUG_SETTING_EGG_FLAG) != 0) {
                        flag |= 1;
                    }
                    mEggParams |= (flag + 1);
                    SpawnEgg();
                    Sound::PlayCharVoice(0, NCS_SE_PT_YOSSY_EGG, mCamSpacePos);
                }
            }
        }
        mObjInMouth = 0;
    }
    if (mIsUnderwater != 0) {
        mSpeed.y += GetWaterIdleVertSpeed();
    }
    if (this->FinishedAnim()) {
        if (mIsUnderwater != 0) {
            this->ChangeState(St_Swim);
        } else {
            this->ChangeState(St_Walk);
        }
    }
    AdvanceAnims();
    return 1;
}

int daPly_c::St_Swallow_Init() {
    if (mObjInMouth) {
        void *o = mObjInMouth;
        if (((dActor_c *)o)->OnYoshiTryEat() == YOSHI_EAT_SWALLOW) {
            DisableInteraction();
        }
        if (IsPlayerActor(mObjInMouth)) {
            this->ChangeState(St_YoshiPower);
            return 1;
        }
    }
    this->SetAnim(PLAYER_ANIM_Y_LAY_EGG, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    return 1;
}

void daPly_c::RegisterEggCoinCount(unsigned int count, bool b2, bool b3) {
    mEggParams = (count & EGG_PARAM_COUNT_MASK) << EGG_PARAM_COUNT_SHIFT;
    if (b3)
        mEggParams |= 0x40; // set by the third argument
    if (b2)
        mEggParams |= 0x80; // set by the second argument
}

/* True when the object in Yoshi's mouth answers OnYoshiTryEat() with 6, so the 0x400 button
 * swallows instead of the usual action. Used by CheckAirCancels and the Fly and CeilingGrate
 * mains (pressed 0x400, otherwise St_GroundPound) and by St_Shell_Main and CheckGroundCancels
 * (held 0x400, otherwise St_Crouch). */
int daPly_c::HasSwallowableMouthObj() {
    dActor_c *o = mObjInMouth;
    if (o == 0)
        return 0;
    return o->OnYoshiTryEat() == YOSHI_EAT_HOLD;
}

/* When mMouthHoldTimer runs out: eats, lays an egg, breathes fire, swallows or spits, as the
 * mouthful allows. */
int daPly_c::ReleaseMouthful() {
    if (mMouthHoldTimer != 0)
        return 0;

    dActor_c *o = mObjInMouth;
    if (o == 0) return 0;

    if (IsPlayerActor(o)) {
        if (mIsNoControl == 0 && mIsTakingDamage == 0) {
            ChangeState(St_YoshiPower);
            DisableInteraction();
            return 1;
        }
        return 0;
    }

    if (!IsState(St_Walk)) {
        if (!IsState(daPly_c::ST_WAIT)) {
            if (!IsState(St_Swim))
                return 0;
        }
    }

    o = mObjInMouth;
    switch (o->OnYoshiTryEat()) {
    case YOSHI_EAT_HURTS:
    case YOSHI_EAT_SWALLOW:
        Player_TurnMouthfulIntoEgg(*this);
        break;
    case YOSHI_EAT_FIRE: {
        if (IsActorID(mObjInMouth, daPly_ACTOR_POWER_UP_ITEM)) {
            InitFire();
        }
        mObjInMouth->OnTurnIntoEgg(*this);
        mObjInMouth = 0;
        mFireBreaths = 1;
        break;
    }
    case YOSHI_EAT_POWER:
        ChangeState(St_YoshiPower);
        return 1;
    case YOSHI_EAT_PLAYER:
    case YOSHI_EAT_HOLD:
        ChangeState(St_Swallow);
        return 1;
    case YOSHI_EAT_CARRY:
        if (mUseAltBodyModel == 0) {
            mObjInMouth->mFlags |= MFLAG_YOSHI_MOUTH_B;
            mObjInMouth->mFlags &= ~MFLAG_YOSHI_MOUTH_A;
            mUseAltBodyModel = 1;
        }
        return 1;
    }
    return 0;
}

/* St_YoshiPower_Main: what the tongue hit (a wall, a player or an edible actor). */
int daPly_c::CheckTongueHit() {
    typedef int (*VFunc)(void*);
    s16 saved;
    dActor_c *other;
    u32 id;

    if (IsChangingCap()) {
        if (IsCollectingCap() != 0) return 0;
        if (this->mHatCharacter != PLAYER_CHAR_YOSHI) return 0;
    }
    {
        u16 flag = (u16)(this->mStateFlags & PLAYER_SF_FIRE_IN_MOUTH);
        if (flag) return 0;
    }
    {
        s16 *p = &this->mAngle.y;
        s16 diff = *p - mHeadRot[1];
        saved = this->mAngle.y;
        *p = diff;
    }
    if (TongueWallProbe() != 0) {
        EndTongue(TONGUE_END_REWIND);
        this->mAngle.y = saved;
        return 1;
    }
    this->mAngle.y = saved;

    if (mObjInMouth == 0) {
        id = this->mAttackClsn.otherOwner;
        if (id != 0) {
            other = dActor_c::FindWithID(id);
            if (other != 0 && other != this) {
                if (IsCollectingCap() == 0 && other->OnYoshiTryEat() != YOSHI_EAT_NONE) {
                    if (IsPlayerActor(other)) {
                        if (other->param1 == PLAYER_CHAR_YOSHI) {
                            if (TrySwallowPlayer((daPly_c *)other) != 0)
                                return 1;
                        } else {
                            Vector3 out;
                            Vector3_16 pos16;
                            Vector3 rotSrc;
                            s16 angle;
                            int idx;

                            angle = Vec3_HorzAngle(&other->mPos, &mPos);
                            idx = ((u16)angle >> 4) * 2;

                            pos16.x = FX_SinCosTable_[idx];
                            pos16.y = 0;
                            pos16.z = FX_SinCosTable_[idx + 1];

                            rotSrc.x = 0;
                            rotSrc.y = FX32_CONST(50);
                            rotSrc.z = FX32_CONST(50);

                            Vec3_RotateYAndTranslate(&out, &other->mPos, angle, &rotSrc);

                            Particle::System::New(0, kPtclTongueHitA, out.x, out.y, out.z,
                                                  (const Vector3_16f *)(&pos16), 0);
                            Particle::System::New(0, kPtclTongueHitB, out.x, out.y, out.z,
                                                  (const Vector3_16f *)(&pos16), 0);
                        }
                    } else {
                        int r;
                        if (TakeIntoMouth(other) != 0) {
                            r = other->OnYoshiTryEat();
                            if (r == YOSHI_EAT_SWALLOW)
                                DisableInteraction();
                            return 1;
                        }
                    }
                }
                if ((this->mAttackClsn.hitFlags & DCC_CHAR_MOVEMENT) == 0) {
                    EndTongue(TONGUE_END_REWIND);
                    Sound::PlayCharVoice(0, NCS_SE_PT_YOSSY_PACHIN, mCamSpacePos);
                    return 1;
                }
            }
        }
    }
    SetTongueAttackClsn();
    mAttackClsn.Clear();
    mAttackClsn.Update();
    return 0;
}

/* Yoshi (this) tries to swallow another player that his attack hit (called from
 * CheckTongueHit for a player actor playing Yoshi): needs it vulnerable and nobody in
 * the mouth, then either swallows a spawned cap actor, OBJ_MARIO_CAP (when its mCharacter differs
 * from its param1) or calls EatenByYoshi. */
int daPly_c::TrySwallowPlayer(daPly_c *other) {
    Vector3 v;
    int b;
    int y;
    dActor_c *sp;
    if (other->IsVulnerable() == 0 || HasObjInMouth(other))
        return 0;
    b = (other->mCharacter != other->param1);
    if (b != 0) {
        v.x = mPos.x;
        y = mPos.y;
        v.y = y;
        v.z = mPos.z;
        v.y = y + FX32_CONST(100);
        sp = dActor_c::Spawn(daPly_ACTOR_OBJ_MARIO_CAP, (other->param1 << 8) | MARIO_CAP_KIND_DROPPED, v, &mAngle, mAreaId, -1);
        if (sp != 0) {
            TakeIntoMouth(sp);
            other->SetNewHatCharacter(mCharacter, 0, 0);
            DisableInteraction();
            return 1;
        }
    } else if (other->EatenByYoshi(this) != 0) {
        mObjInMouth = other;
        other->mFlags = other->mFlags | MFLAG_YOSHI_MOUTH_A;
        EndTongue(TONGUE_END_CATCH);
        DisableInteraction();
        return 1;
    }
    return 0;
}

/* The line hit is copied into a local dBgPi (its implicit copy
 * constructor) before the collider owner is looked up. */

int daPly_c::TongueWallProbe() {
    Vector3_16f dir;
    Vector3 p1;
    Vector3 p2;
    dBgCh_Lin rl;
    dActor_c *actor;
    s16 ang;
    int idx;

    {
        u8 b = mUseAltBodyModel;
        int model;
        Matrix4x3 *m1 = mModels.mHeadModels[(b << 2) + PLAYER_CHAR_YOSHI]->data.transforms;
        model = GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0);
        MTX_MultVec43(&m1->t, &mModels.mBodyModels[model]->mat4x3, &p1);
        Vec3_MulScalarInPlace(&p1, FX32_CONST(8));
    }

    {
        u8 b2 = mUseAltBodyModel;
        Matrix4x3 *m2i = &mModels.mHeadModels[(b2 << 2) + PLAYER_CHAR_YOSHI]->data.transforms[3]; // bone 3 of the head model
        int model2 = GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0);
        void *a0, *a1, *a2;
        a1 = mModels.mBodyModels[model2];
        a0 = &m2i->t;
        a1 = &((dExtAnmModel_c *)a1)->mat4x3;
        a2 = &p2;
        MTX_MultVec43((Vector3 *)a0, (Matrix4x3 *)a1, (Vector3 *)a2);
        Vec3_MulScalarInPlace(&p2, FX32_CONST(8));
    }

    rl.SetObjAndLine(p1, p2, this);

    if (rl.DetectClsn() == 0) {
        return 0;
    }

    dBgPi res(rl);
    actor = dActor_c::FindWithID(res.GetClsnID());
    if (actor != 0 && IsActorID(actor, daPly_ACTOR_BLOCK_S)) {
        return 0;
    }

    ::Vector3 clsnPos = rl.GetClsnPos();
    mTongueHitDist = VEC_Distance(&p1, &clsnPos);
    Vector3 normal;
    rl.surface.CopyNormalTo(normal);
    ang = cstd::atan2(normal.x, normal.z);
    idx = (u16)ang >> 4;
    dir.x = FX_SinCosTable_[idx * 2];
    dir.y = 0;
    dir.z = FX_SinCosTable_[idx * 2 + 1];
    Particle::System::New(0, kPtclTongueHitA, clsnPos.x, clsnPos.y, clsnPos.z, &dir, 0);
    Particle::System::New(0, kPtclTongueHitB, clsnPos.x, clsnPos.y, clsnPos.z, &dir, 0);

    return 1;
}

/* Refuses actors with flags 0x60000; otherwise sets the Yoshi-mouth flag 0x20000 on the
 * actor, stores mEatingPlayer and mObjInMouth and calls EndTongue(1). Called from
 * CheckTongueHit and TrySwallowPlayer. */
int daPly_c::TakeIntoMouth(dActor_c *b) {
    if (IsFlagSet(b, (MFLAG_YOSHI_MOUTH_A | MFLAG_YOSHI_MOUTH_B)))
        return 0;
    b->mFlags |= MFLAG_YOSHI_MOUTH_A;
    b->mEatingPlayer = this;
    mObjInMouth = b;
    EndTongue(TONGUE_END_CATCH);
    return 1;
}

dActor_c *daPly_c::FindEatTarget() {
    dActor_c *a;
    dActor_c *best = 0;
    int bestAng = FIND_EAT_TARGET_ANGLE;
    a = Next(best);
    if (a) {
        int thresh = bestAng;
        do {
            if (a != this) {
                if (a->OnYoshiTryEat()) {
                    if (Vec3_Dist(&mPos, &a->mPos) < FX32_CONST(350)) {
                        int diff = (short)(this->mAngle.y - Vec3_HorzAngle(&mPos, &a->mPos));
                        int ad = diff < 0 ? -diff : diff;
                        if (ad <= thresh) {
                            int ad2 = diff < 0 ? (short)(-diff) : diff;
                            if (ad2 < bestAng) {
                                bestAng = diff;
                                best = a;
                            }
                        }
                    }
                }
            }
            a = Next(a);
        } while (a);
    }
    if (best) {
        short v = Vec3_VertAngle(&mPos, &best->mPos);
        this->mHeadRot[0] = 0;
        this->mHeadRot[1] = (short)bestAng;
        this->mHeadRot[2] = v;
        this->mHeadRotMode = HEAD_ROT_ADD;
    }
    return best;
}

/* Zeroes mObjInMouth and calls ResetYoshiMouthAnim to reset head model 3's anim. Called from
 * daBmb_c::Explode, daStar_c::Behavior, St_YoshiPower_Cleanup, St_YoshiPower_Main,
 * St_CrazedCrate_Main and Player_TurnMouthfulIntoEgg. */
void daPly_c::ClearMouthObject() {

    this->mObjInMouth = 0;
    ResetYoshiMouthAnim();
}

/* Puts Yoshi's mouth back to rest: clears mUseAltBodyModel and restarts head model 3's animation
 * from gYHeadEatAnimationFile at frame 0. Callers: ClearMouthObject, St_Swallow_Main,
 * St_YoshiPower_Init and Cleanup, ReleaseHeldAndMouthObjs. */
void daPly_c::ResetYoshiMouthAnim() {
    struct G {
        int w[2];
    };
    extern struct G gYHeadEatAnimationFile;
    this->mUseAltBodyModel = 0;
    ((dExtAnmModel_c *)mModels.mHeadModels[3])
        ->SetAnim((BCA_File *)((void *)gYHeadEatAnimationFile.w[1]), PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    ((dExtAnmModel_c *)mModels.mHeadModels[3])->currFrame = 0;
}

/* P2's only member is an array. With named members, C++ copies each
 * table into arr[] member by member, and the arr base and the zero for
 * the stack argument take their registers in the other order (5 words
 * differ, measured); a copy of an array member is one block move, as C
 * made it. */

void daPly_c::EndTongue(int animIdx) {
    extern struct P2 gYHeadEatAnimationFile;
    P2 slot[2];
    u32 shifted;
    u32 val;

    if (animIdx != TONGUE_END_REWIND) {
        dExtFrameCtrl_c &anim = *mModels.mBodyModels[GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0)];
        shifted = ((u32)anim.currFrame << 4) >> 0x10;
        slot[0] = sTongueEndAnims;
        slot[1] = sTongueEndHeadAnims;
        SetAnim((int)slot[0].w[animIdx], PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);

        if (mUseAltBodyModel == 0) {
            SharedFilePtr *file = (SharedFilePtr *)slot[1].w[animIdx];
            ((dExtAnmModel_c *)mModels.mHeadModels[3])
                ->SetAnim((BCA_File *)file->filePtr, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
        }

        if (animIdx == TONGUE_END_CATCH) {
            val = sEatSuccessStartFrames[shifted];
            dExtFrameCtrl_c &body = *mModels.mBodyModels[GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0)];
            val = (val << 0x10) >> 4;
            body.currFrame = val;
            ((dExtAnmModel_c *)mModels.mHeadModels[3])->currFrame = val;
        }

        mStateStep = PLAYER_YOSHI_STEP_TONGUE_BACK;
        return;
    }

    SetAnim(PLAYER_ANIM_Y_EAT, PLAYER_ANIM_FLAG_ONCE, -FX32_ONE, 0);
    ((dExtAnmModel_c *)mModels.mHeadModels[3])
        ->SetAnim((BCA_File *)gYHeadEatAnimationFile.w[1], PLAYER_ANIM_FLAG_ONCE, -FX32_ONE, 0);
    mStateStep = PLAYER_YOSHI_STEP_TONGUE_REWIND;
    mStateTimer = YOSHI_TONGUE_REWIND_FRAMES;
}

int daPly_c::St_YoshiPower_Cleanup() {
    dActor_c *eaten = mObjInMouth;
    if (eaten != 0) {
        if (IsBeingEaten(eaten)) {
            eaten->mFlags &= ~(MFLAG_YOSHI_MOUTH_A | MFLAG_YOSHI_MOUTH_B | ACTOR_FLAG_SPAT_OUT);
            ClearMouthObject();
            return 1;
        }
        eaten->mFlags &= ~MFLAG_YOSHI_MOUTH_A;
    }
    if (mUseAltBodyModel == 0) {
        if (mObjInMouth != 0 && !IsPlayerActor(mObjInMouth)) {
            ReleaseMouthful();
        } else {
            ClearMouthObject();
        }
    } else {
        if (mObjInMouth == 0 && mFireBreaths == 0)
            ResetYoshiMouthAnim();
    }
    return 1;
}

// State globals still have incompatible declarations across the legacy callers.
extern "C" {
/* Hurts Yoshi when the mouthful says so, otherwise turns it into an egg. */
void Player_TurnMouthfulIntoEgg(daPly_c &player) {
    dActor_c *mouthActor = player.mObjInMouth;
    if (mouthActor->OnYoshiTryEat() == YOSHI_EAT_HURTS) {
        Vector3 pos;
        pos.x = player.mPos.x;
        pos.y = player.mPos.y;
        pos.z = player.mPos.z;
        player.Hurt(pos, 1, FX32_CONST(12), 1, 0, 0);
        return;
    }
    player.ClearNoControl();
    mouthActor = player.mObjInMouth;
    mouthActor->OnTurnIntoEgg(player);
    if (player.IsState(St_YoshiPower)) {
        player.ChangeState(St_Walk);
    }
    player.ClearMouthObject();
    Sound::PlayCharVoice(0, NCS_SE_PT_YOSSY_GOKUN, player.mCamSpacePos);
}
}

/* Yoshi swallowing and spitting, per frame. mStateStep walks the sequence, and
 * most transitions are gated on the body model's dExtFrameCtrl_c reaching a specific
 * frame -- which is why GetBodyModelID is re-fetched at each one rather than
 * hoisted; the original does that too.
 */
/* local extern: the call passes an untyped this, so it cannot use the header method. */
/* local extern: the call passes an untyped this, so it cannot use the header method. */

int daPly_c::St_YoshiPower_Main() {
    extern int gYHeadEatOutAnimationFile[];
    Vector3_16f dir;
    Vector3 jointPos;
    Vector3 pos;
    dActor_c *obj0;
    dActor_c *dp;

    if (mIsAirborne == 0) {
        ApproachLinear(mHorzSpeed, 0, FX32_ONE);
        this->PlayLandingSoundOnce();
    }

    switch (mStateStep) {
    case PLAYER_YOSHI_STEP_TONGUE_OUT: {
        if (mStateArg == 0) {
            u32 t4 = (((dExtAnmModel_c *)mModels.mHeadModels[3])->currFrame >> 0xc) << 0x10;
            dExtFrameCtrl_c &anim0 = *mModels.mBodyModels[GetBodyModelID(this->param1 & PLAYER_PARAM_CHAR_MASK, 0)];
            anim0.currFrame = t4 >> 4;
            mStateArg = 1;
        }
        if (this->CheckTongueHit() != 0) {
            return 1;
        }
        if (this->FinishedAnim() != 0) {
            EndTongue(TONGUE_END_PLAIN);
        }
        break;
    }

    case PLAYER_YOSHI_STEP_TONGUE_BACK: {
        ApproachLinear2(mHeadRot[1], 0, DEG(2.8125));
        ApproachLinear2(mHeadRot[2], 0, DEG(2.8125));
        int flag = HEAD_ROT_ADD;
        mHeadRotMode = flag;
        if (mObjInMouth != 0) {
            int b = mUseAltBodyModel;
            Matrix4x3 *t4 = &mModels.mHeadModels[(b << 2) + PLAYER_CHAR_YOSHI]->data.transforms[3]; // bone 3 of the head model
            if (mObjInMouth != 0) {
                if (!(mObjInMouth->mFlags & MFLAG_YOSHI_MOUTH_A))
                    flag = 0;
                if (flag != 0) {
                    int id1 = this->GetBodyModelID(this->param1 & PLAYER_PARAM_CHAR_MASK, 0);
                    MTX_MultVec43(&t4->t, &mModels.mBodyModels[id1]->mat4x3, &jointPos);
                    Vec3_MulScalarInPlace(&jointPos, FX32_CONST(8));
                    dp = mObjInMouth;
                    dp->mPos.x = jointPos.x;
                    dp->mPos.y = jointPos.y;
                    dp->mPos.z = jointPos.z;
                }
            }
            int id2 = this->GetBodyModelID(this->param1 & PLAYER_PARAM_CHAR_MASK, 0);
            if (mModels.mBodyModels[id2]->WillHitFrame(YOSHI_EAT_OBJ_TO_BODY_FRAME) != 0) {
                Vector3 *src = &mPos;
                dp = mObjInMouth;
                dp->mPos.x = src->x;
                dp->mPos.y = src->y;
                dp->mPos.z = src->z;
                dActor_c *o = mObjInMouth;
                if (IsPlayerActor(o)) {
                    o->mFlags &= ~MFLAG_YOSHI_MOUTH_A;
                    if (((daPly_c *)mObjInMouth)->HideInYoshiMouth() == 0) {
                        ClearMouthObject();
                    }
                } else {
                    (o)->mFlags |= MFLAG_YOSHI_MOUTH_B;
                    mObjInMouth->mFlags &= ~MFLAG_YOSHI_MOUTH_A;
                    if (mObjInMouth->OnYoshiTryEat() == YOSHI_EAT_SWALLOW || mObjInMouth->OnYoshiTryEat() == YOSHI_EAT_HURTS) {
                        mStateStep = PLAYER_YOSHI_STEP_SWALLOW;
                        int f2 = 1;
                        mUseAltBodyModel = f2;
                        mStateTimer = YOSHI_SWALLOW_FRAMES;
                        if (mObjInMouth->actorID != daPly_ACTOR_OBJ_MARIO_CAP)
                            f2 = 0;
                        if (f2 != 0)
                            mStateTimer = YOSHI_SWALLOW_CAP_FRAMES;
                        mUnusedYoshiPowerFlag = 1;
                        break;
                    }
                }
            } else {
                int id3 = this->GetBodyModelID(this->param1 & PLAYER_PARAM_CHAR_MASK, 0);
                if (mModels.mBodyModels[id3]->WillHitFrame(YOSHI_EAT_TRY_FRAME) != 0) {
                    mUseAltBodyModel = 1;
                    if (mObjInMouth->OnYoshiTryEat() == YOSHI_EAT_FIRE) {
                        if (IsActorID(mObjInMouth, daPly_ACTOR_POWER_UP_ITEM)) {
                            InitFire();
                        }
                        mObjInMouth->OnTurnIntoEgg(*this);
                        mObjInMouth = 0;
                        mFireBreaths = 1;
                    }
                }
            }
        }
        if (this->FinishedAnim() != 0) {
            obj0 = mObjInMouth;
            if (obj0 != 0) {
                if (obj0->OnYoshiTryEat() == YOSHI_EAT_POWER) {
                    this->ChangeState(St_YoshiPower);
                    return 1;
                }
                if (TryEnterCrazedCrateState(mObjInMouth) != 0) {
                    return 1;
                }
                mMouthHoldTimer = YOSHI_MOUTH_HOLD_FRAMES;
            }
            if (mIsAirborne != 0) {
                this->ChangeState(St_Fall);
            } else {
                this->ChangeState(St_Walk);
            }
            return 1;
        }
        break;
    }

    case PLAYER_YOSHI_STEP_TONGUE_REWIND: {
        ApproachLinear2(mHeadRot[1], 0, DEG(2.8125));
        ApproachLinear2(mHeadRot[2], 0, DEG(2.8125));
        mHeadRotMode = HEAD_ROT_ADD;
        if (mStateTimer != 0) {
            return 1;
        }
        dExtFrameCtrl_c &anim4 = *mModels.mBodyModels[GetBodyModelID(this->param1 & PLAYER_PARAM_CHAR_MASK, 0)];
        if ((unsigned short)(anim4.currFrame >> 0xc) == 0) {
            if (mIsAirborne != 0) {
                this->ChangeState(St_Fall);
            } else {
                this->ChangeState(St_Walk);
            }
            return 1;
        }
        break;
    }

    case PLAYER_YOSHI_STEP_SWALLOW:
        if (mStateTimer == 0) {
            if (mObjInMouth == 0) {
                if (mIsUnderwater != 0) {
                    this->ChangeState(St_Swim);
                } else {
                    this->ChangeState(St_Walk);
                }
            } else {
                Player_TurnMouthfulIntoEgg(*this);
            }
            return 1;
        }
        break;

    case PLAYER_YOSHI_STEP_SPIT: {
        int id5 = this->GetBodyModelID(this->param1 & PLAYER_PARAM_CHAR_MASK, 0);
        if (mModels.mBodyModels[id5]->WillHitFrame(YOSHI_SPIT_START_FRAME) != 0) {
            int z = 0;
            mUseAltBodyModel = z;
            if (mUseAltBodyModel == 0) {
                dExtFrameCtrl_c &anim6 =
                    *mModels.mBodyModels[GetBodyModelID(this->param1 & PLAYER_PARAM_CHAR_MASK, z)];
                /* The u16 startFrame takes the whole frame, currFrame >> 12;
                   its narrowing folds into the ROM's lsl #4 / lsr #16. */
                ((dExtAnmModel_c *)mModels.mHeadModels[3])
                    ->SetAnim((BCA_File *)gYHeadEatOutAnimationFile[1], PLAYER_ANIM_FLAG_ONCE, FX32_ONE,
                              anim6.currFrame >> 12);
            }
        }
        int id7 = this->GetBodyModelID(this->param1 & PLAYER_PARAM_CHAR_MASK, 0);
        if (mModels.mBodyModels[id7]->WillHitFrame(YOSHI_SPIT_RELEASE_FRAME) != 0) {
            obj0 = mObjInMouth;
            if (obj0 != 0) {
                if (IsPlayerActor(obj0)) {
                    ((daPly_c *)obj0)->BeSpitOut();
                    mStateFlags &= ~PLAYER_SF_MOUTHFUL;
                } else {
                    (obj0)->mFlags |= ACTOR_FLAG_SPAT_OUT;
                    mObjInMouth->mFlags &= ~MFLAG_YOSHI_MOUTH_B;
                }
            }
            mObjInMouth = 0;
            Sound::PlayCharVoice(0, NCS_SE_PT_YOSSY_HAKU, mCamSpacePos);
        }
        if (this->FinishedAnim() != 0) {
            this->ChangeState(St_Walk);
            return 1;
        }
        break;
    }

    case PLAYER_YOSHI_STEP_BREATHE_FIRE: {
        if (mStateTimer != 0) {
            dExtFrameCtrl_c &anim8 = *mModels.mBodyModels[GetBodyModelID(this->param1 & PLAYER_PARAM_CHAR_MASK, 0)];
            if (((unsigned int)(anim8.currFrame << 4) >> 0x10) >= FIRE_BREATH_FIRST_FRAME) {
                int i2 = ((u16)mAngle.y >> 4) * 2;
                const short *tbl = FX_SinCosTable_;
                int zv = mPos.z + (int)(((((long long)tbl[i2 + 1]) << 18) + 0x800) >> 12); // 64 units ahead of Yoshi, rounded
                int yv = mPos.y + FX32_CONST(55);
                pos.x = mPos.x + (int)(((((long long)tbl[i2]) << 18) + 0x800) >> 12); // 64 units ahead of Yoshi, rounded
                pos.z = zv;
                pos.y = yv;
                dir.x = FX_SinCosTable_[((u16)mAngle.y >> 4) * 2];
                dir.y = 0;
                dir.z = FX_SinCosTable_[((u16)mAngle.y >> 4) * 2 + 1];
                mParticle1 = Particle::System::New(mParticle1, kPtclYoshiFireA, pos.x, pos.y, pos.z,
                                                   &dir, 0);
                mParticle2 = Particle::System::New(mParticle2, kPtclYoshiFireB, pos.x, pos.y, pos.z,
                                                   &dir, 0);
                (this)->SetFireBreathAttackClsn();
                mAttackClsn.Clear();
                mAttackClsn.Update();
                if (mStateTimer == 1 && mFireBreaths == 0) {
                    mUseAltBodyModel = 0;
                    dExtFrameCtrl_c &anim9 =
                        *mModels.mBodyModels[GetBodyModelID(this->param1 & PLAYER_PARAM_CHAR_MASK, 0)];
                    ((dExtAnmModel_c *)mModels.mHeadModels[3])
                        ->SetAnim((BCA_File *)gYHeadEatOutAnimationFile[1], PLAYER_ANIM_FLAG_ONCE, FX32_ONE,
                                  anim9.currFrame >> 12);
                }
                return 1;
            }
        }
        if (this->FinishedAnim() != 0) {
            this->ChangeState(St_Walk);
            return 1;
        }
        break;
    }

    case PLAYER_YOSHI_STEP_THROW_EGG: {
        dActor_c *p = mHeldObj;
        if (p != 0) {
            ApproachAngle(&mAngle.y, p->mAngle.y, 4, DEG(45), 0x10); // turn 1/4 of the gap, at most 45 degrees, at least 0x10 units
        }
        mPrevAngle.y = mAngle.y;
        int id10 = this->GetBodyModelID(this->param1 & PLAYER_PARAM_CHAR_MASK, 0);
        if (mModels.mBodyModels[id10]->WillHitFrame(YOSHI_EGG_THROW_FRAME) != 0) {
            this->ThrowHeldObj();
            Sound::PlayCharVoice(0, NCS_SE_PT_YOSSY_THROW_EGG, mCamSpacePos);
            break;
        }
        if (this->FinishedAnim() != 0) {
            this->ChangeState(St_Walk);
            return 1;
        }
        break;
    }

    default:
        break;
    }

    AdvanceAnims();
    if (mUseAltBodyModel == 0 && mStateStep != PLAYER_YOSHI_STEP_THROW_EGG) {
        ((dExtAnmModel_c *)mModels.mHeadModels[3])->Advance();
    }
    return 1;
}

int daPly_c::St_YoshiPower_Init() {
    mStateFlags |= PLAYER_SF_NO_WALL_SLIDE;
    mUnusedYoshiPowerFlag = 0;
    mEggParams = 0;
    if (mFireTimer != 0) {
        mFireBreaths = YOSHI_FIRE_BREATHS;
    }
    if (mHorzSpeed >= FX32_CONST(28)) {
        mHorzSpeed = FX32_CONST(28);
    }
    if (mHeldObjQueue[0] == 0) {
        if (mFireBreaths != 0) {
            this->SetAnim(PLAYER_ANIM_Y_EAT_OUT, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
            mStateStep = PLAYER_YOSHI_STEP_BREATHE_FIRE;
            mStateTimer = FIRE_BREATH_FRAMES;
            mFireBreaths -= 1;
            Sound::PlayCharVoice(0, NCS_SE_PT_YOSSY_FIRE, mCamSpacePos);
        } else if (mObjInMouth == 0) {
            this->SetAnim(PLAYER_ANIM_Y_EAT, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
            if (mUseAltBodyModel != 0) {
                ResetYoshiMouthAnim();
            }
            mStateStep = PLAYER_YOSHI_STEP_TONGUE_OUT;
            mStateArg = 0;
            mAttackClsn.Clear();
            FindEatTarget();
            Sound::PlayCharVoice(0, NCS_SE_PT_YOSSY_PERON, mCamSpacePos);
        } else {
            this->SetAnim(PLAYER_ANIM_Y_EAT_OUT, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
            mStateStep = PLAYER_YOSHI_STEP_SPIT;
        }
    } else {
        int i;
        this->SetAnim(PLAYER_ANIM_CARRY_THROW, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
        mStateStep = PLAYER_YOSHI_STEP_THROW_EGG;
        mHeldObj = mHeldObjQueue[0];
        mHeldObj->mFlags |= ACTOR_FLAG_HELD;
        ((daYegg_c *)mHeldObj)->ChangeYeggState(1);
        mHeldObjQueue[0] = 0;
        for (i = 1; i < HELD_OBJ_QUEUE_SIZE; i++) {
            dActor_c **p = mHeldObjQueue;
            dActor_c *v = p[i];
            if (v != 0) {
                (p + i)[-1] = v;
                mHeldObjQueue[i] = 0;
            }
        }
    }
    return 1;
}

void daPly_c::EndFire() {
    if (mIsFire != 1)
        return;
    mFireTimer = 0;
    mIsFire = 0;
    mFireBreaths = 0;
    mUseAltBodyModel = 0;
    EndPowerupMusic(NCS_BGM_FIRE);
}

void daPly_c::InitFire() {
    EndAllPowerups();
    mFireTimer = POWERUP_DURATION;
    StartPowerupMusic(NCS_BGM_FIRE);
    StartEvent(PLAYER_EVENT_FIRE);
    mIsFire = 1;
}

/* Per-frame fire check of Behavior, only for character 3 (any other clears mStateFlags bit
 * 0x1000): when that bit is set outside St_YoshiPower, St_Swallow and no-control it runs
 * InitFire, sets mFireBreaths to 1, clears the held queue and switches to the alternate body
 * model. */
void daPly_c::TryBecomeFireYoshi() {
    if (param1 != PLAYER_CHAR_YOSHI) {
        mStateFlags &= ~PLAYER_SF_FIRE_IN_MOUTH;
        return;
    }
    if (IsState(St_YoshiPower))
        return;
    if (IsState(St_Swallow))
        return;
    if (mIsNoControl != 0)
        return;
    if ((u16)(mStateFlags & PLAYER_SF_FIRE_IN_MOUTH) == 0)
        return;
    InitFire();
    mFireBreaths = 1;
    ClearHeldObjQueue();
    mStateFlags &= ~PLAYER_SF_FIRE_IN_MOUTH;
    mUseAltBodyModel = 1;
}

extern "C" {
extern daPly_c::State St_Swallow;
}

void daPly_c::InitFireYoshi() {

    u16 *p = &this->mStateFlags;
    *p |= PLAYER_SF_FIRE_IN_MOUTH;
    if (mObjInMouth == 0)
        return;
    this->ChangeState(St_Swallow);
}

int daPly_c::St_DizzyStars_Cleanup() {

    mFlags &= ~ACTOR_FLAG_GRABBABLE;
    return 1;
}

/* the walk state */
int daPly_c::St_DizzyStars_Main() {

    UpdateDizzyStars();
    /* Read SIGNED on purpose. mStateTimer is u16 and every other user treats
       it that way, but this test is `> 0` against a signed short, which is a
       bgt rather than a bhi. Spelling it unsigned changes the instruction. */
    if ((s16)mStateTimer > 0)
        return 1;
    this->ChangeState(St_Walk);
    return 1;
}

int daPly_c::St_DizzyStars_Init() {
    mStateTimer = DIZZY_FRAMES;
    mFlags |= ACTOR_FLAG_GRABBABLE;
    return 1;
}

int daPly_c::IsVulnerable() {
    if (mInvincibleTimer != 0)
        return 0;
    if (mIsMega != 0)
        return 0;
    if (mCapFlags != 0)
        return 0;
    if (mIsVanish != 0)
        return 0;
    if (mIsTakingDamage != 0 || mIsNoControl != 0)
        return 0;
    return 1;
}

/* Hit by another player's attack: a clash, or hurt and knocked back by
 * sPlayerVsPlayerKnockback. */
int daPly_c::TakePlayerAttack(daPly_c *other, unsigned int flags) {

    {
        int r = IsVulnerable();
        if (!r) return r;
    }

    {
        unsigned char t = other->mAttackClashed;
        if (t) return t;
    }

    if (IsOpenToAttackFrom(other) == 0) {
        unsigned int m = mdCcAcPos_c.hitFlags & (DCC_PUNCH | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK);
        if (m == 0) return m;

        {
            int r = ClashAttacks(other, this);
            if (r != 0) {
                r = 1;
                other->mAttackClashed = r;
                mAttackClashed = r;
            }
            return r;
        }
    }

    {
        int flag = flags & (DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK);
        if (flag != 0) {
            mIsAirborne = 1;
            mLandSoundPlayed = 0;
        }
        {
            Vector3 out, tr, v, cp;
            int *p = &other->mPos.x;
            v.x = p[0];
            v.y = p[1];
            v.z = p[2];
            {
                int hr = Hurt(v, 1, 0, 0, (other->param1 + 1) & 0xff, 1); // the attacker's character plus 1, as a byte
                if (!hr) return hr;
            }
            tr.x = 0;
            tr.y = FX32_CONST(80);
            tr.z = FX32_CONST(100);
            Vec3_RotateYAndTranslate(&out, &mPos, mAngle.y, &tr);
            cp.x = out.x;
            cp.y = out.y;
            cp.z = out.z;
            SpawnAttackHitEffect(&cp);
        }
        PlayLandingSound(flags);
        {
            unsigned char b6f9 = mIsMetal;
            unsigned short idx = (unsigned short)(param1 + (other->param1 << 2));
            int t98;
            if (b6f9 != 0) idx = 0x11; // a metal player always uses row 0x11 of the knockback table
            t98 = sPlayerVsPlayerKnockback[idx] << 3;
            mHorzSpeed = t98;
            mIsAirborne = 1;
            mLandSoundPlayed = 0;
            if (flag != 0) {
                mSpeed.y = t98 + FX32_CONST(32);
                {
                    int *hp = (int *)(int)(&mHorzSpeed);
                    int half = *hp >> 1;
                    *hp = half;
                    return half;
                }
            }
            mSpeed.y = FX32_CONST(24);
            return FX32_CONST(24);
        }
    }
}

/* Returns 0 only while this player's punch or kick guards the side facing the attacker. */
int daPly_c::IsOpenToAttackFrom(dActor_c *o) {
    if (IsState(St_PunchKick)) {
        int j = (mPunchKickStep << 1) & 0xff; // two table entries per step, as a byte
        dExtFrameCtrl_c &anim = *mModels.mBodyModels[GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0)];
        int v = anim.currFrame;
        int k = (unsigned short)(v >> 12);
        if (k < sPunchKickGuardFrames[j] || k > sPunchKickGuardFrames[j + 1])
            return 1;
        if (AngleDiff(Vec3_HorzAngle(&mPos, &o->mPos), mAngle.y) < DEG(90))
            return 0;
    }
    return 1;
}

/* A dizzy or hurt player touched by Wario's grab gets carried. */
int daPly_c::TryGrabbedByWario(daPly_c *arg, int flags) {
    if ((flags & DCC_GRAB) && arg->param1 == PLAYER_CHAR_WARIO &&
        (this->IsState(St_DizzyStars) ||
         (this->IsState(St_Hurt) && this->mStateTimer != 0)) &&
        arg->TryGrab(*this)) {
        (this)->GrabbedBy(arg);
        return 1;
    }
    return 0;
}

/* Behavior: player against player (attacks, Wario's grab, head bounces). */
int daPly_c::UpdatePlayerContact() {
    daPly_c *other;
    u32 flags;
    u32 f2;
    Vector3 p;
    s32 x;
    s32 y;
    s32 z;

    if (mEatingPlayer != 0 || mIsBodyClsnEnabled == 0)
        return 0;
    if (mdCcAcPos_c.otherOwner == 0)
        return 0;
    other = (daPly_c *)dActor_c::FindWithID(mdCcAcPos_c.otherOwner);
    if (other == 0 || other == this)
        return 0;
    if (!IsPlayerActor(other))
        return 0;

    flags = mdCcAcPos_c.hitFlags & PLAYER_ATTACK_HIT_MASK;
    if (flags != 0) {
        if ((this)->TryGrabbedByWario(other, flags) == 1)
            return 0;
        f2 = flags & ~DCC_GRAB;
        if (f2 != 0)
            TakePlayerAttack(other, f2);
    } else {
        if (mIsNoControl != 0)
            return 0;
        if (JumpedOnByPlayer(mdCcAcPos_c, *other) != 0) {
            if (other->IsInAir() == 0)
                return 0;
            if ((other)->BounceOffPlayer() != 0) {
                StartScaleAnim(0);
                x = mPos.x;
                y = mPos.y + FX32_CONST(130);
                z = mPos.z;
                p.x = x;
                p.y = y;
                p.z = z;
                Particle::System::NewSimple(kPtclLandingDust, p.x, p.y, p.z);
                Sound::PlayBank0(NCS_SE_PT_PRESSED_PLAYER, mCamSpacePos);
                Sound::PlayCharVoice(mCharacter, NCS_SE_VO_PRESSED, mCamSpacePos);
            }
        }
    }
    return 1;
}

// Set bit 0x20 in mStateFlags. d_bg_actor.cpp calls it when a ray from the player
// hits a level object.
void daPly_c::MarkHitLevelObject() {
    this->mStateFlags |= PLAYER_SF_HIT_LEVEL_OBJECT;
}

/* UpdatePunchKickAttack: a clash with another player's attack, or the hit effect. */
void daPly_c::HandleAttackHit() {
    daPly_c *other = (daPly_c *)dActor_c::FindWithID(mAttackClsn.otherOwner);
    if (other == 0)
        return;
    {
        if (IsPlayerActor(other)) {
            if (other->mPlayerNo <= mPlayerNo)
                return;
            if ((mAttackClsn.hitFlags & (DCC_PUNCH | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK)) == 0)
                return;
            if (ClashAttacks(this, other) != 0) {
                other->mAttackClashed = 1;
                mAttackClashed = 1;
            }
            return;
        }
    }
    {
        Vector3 out;
        Vector3 tr;
        Vector3 cp;
        tr.x = 0;
        tr.y = FX32_CONST(80);
        tr.z = FX32_CONST(100);
        Vec3_RotateYAndTranslate(&out, &mPos, mAngle.y, &tr);
        cp = out;
        SpawnAttackHitEffect(&cp);
    }
}

// Vector3's declared destructor keeps the particle-spawn vector on the stack (no SROA)

int daPly_c::ClashAttacks(daPly_c *enemy, daPly_c *v1) {
    Vector3 p;
    Vector3 sum;
    Vector3 asr;
    if (IsPlayerActor(v1)) {
        s16 ang = Vec3_HorzAngle(&(enemy)->mPos, &(v1)->mPos);
        if (AngleDiff(ang, (enemy)->mAngle.y) >= DEG(90))
            return 0;
        (enemy)->mHorzSpeed = FX32_CONST(10);
        (v1)->mHorzSpeed = FX32_CONST(10);
        (enemy)->mPrevAngle.x = 0;
        (enemy)->mPrevAngle.y = ang + DEG(180);
        (enemy)->mPrevAngle.z = 0;
        (v1)->mPrevAngle.x = 0;
        (v1)->mPrevAngle.y = ang;
        (v1)->mPrevAngle.z = 0;
        Vec3_Add(&sum, &(enemy)->mPos, &(v1)->mPos);
        Vec3_Asr(&asr, &sum, 1);
        p.x = asr.x;
        p.y = asr.y;
        p.z = asr.z;
        p.y += FX32_CONST(80);
        Particle::System::NewSimple(kPtclAttackClashA, p.x, p.y, p.z);
        Particle::System::NewSimple(kPtclAttackClashB, p.x, p.y, p.z);
        enemy->mAttackClashed = 1;
        v1->mAttackClashed = 1;
        return 1;
    }
    return 0;
}

void daPly_c::UpdatePunchKickAttack(int which) {
    int flag = 1;
    u32 i2 = (u8)(which << 1);
    dExtAnmModel_c *model;
    int frame;

    dExtFrameCtrl_c &anim = *mModels.mBodyModels[GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0)];
    frame = (u16)(anim.currFrame >> 12);
    if (frame < sPunchKickHitFrames[i2] || frame > sPunchKickHitFrames[i2 + 1]) {
        flag = 0;
        mAttackClsn.Clear();
    }

    if (mAttackClashed != 0)
        return;

    switch (which) {
    case 0:
        SetFirstPunchAttackClsn();
        break;
    case 1:
        SetSecondPunchAttackClsn();
        break;
    case PUNCH_KICK_ATTACK_KICK:
        SetKickAttackClsn();
        break;
    case PUNCH_KICK_ATTACK_SWEEP_KICK:
        SetSweepKickAttackClsn();
        break;
    }

    if (mAttackClsn.otherOwner != 0) {
        mHorzSpeed = FX32_CONST(10);
        mPrevAngle.y = mAngle.y + DEG(180);
        HandleAttackHit();
    }

    mAttackClsn.Clear();
    if (flag == 1)
        mAttackClsn.Update();

    model = mModels.mBodyModels[GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0)];
    if (!model->WillHitFrame(sPunchKickHitFrames[i2]))
        return;

    switch (which) {
    case 0:
    case 1:
        ((BgChEvt *)&mMeshClsn)->NotifyFrontAttacked2(this);
        break;
    case PUNCH_KICK_ATTACK_KICK:
    case PUNCH_KICK_ATTACK_SWEEP_KICK:
        ((BgChEvt *)&mMeshClsn)->NotifyFrontKicked(this);
        break;
    }

    {
        u16 t = mStateFlags & PLAYER_SF_HIT_LEVEL_OBJECT;
        if (t == 0)
            return;
    }

    mStateFlags &= ~PLAYER_SF_HIT_LEVEL_OBJECT;
    Sound::PlayBank0(NCS_SE_PT_ENEMY_HIT, mCamSpacePos);

    {
        u16 ang = mAngle.y;
        dBgCh_Lin ray;
        Vector3 v1;
        Vector3 v2;
        Vector3 normal;
        int idx;

        idx = ang >> 4;
        v1.x = mPos.x;
        v1.y = mPos.y;
        v1.z = mPos.z;
        v1.y += FX32_CONST(50);
        v2.x = v1.x;
        v2.y = v1.y;
        v2.z = v1.z;
        v2.x += FX_SinCosTable_[idx * 2] * 0x64; // 100 units
        v2.z += FX_SinCosTable_[idx * 2 + 1] * 0x64; // 100 units
        ray.SetObjAndLine(v1, v2, this);
        if (ray.DetectClsn()) {
            ray.surface.CopyNormalTo(normal);
            if (normal.y == 0) {
                mHorzSpeed = FX32_CONST(10);
                mPrevAngle.y = mAngle.y + DEG(180);
                ::Vector3 clsnPos = ray.GetClsnPos();
                SpawnAttackHitEffect(&clsnPos);
            }
        }
    }
}

void daPly_c::SpawnAttackHitEffect(Vector3 *pos) {
    struct Callback;
    Vector3_16 vec;

    vec.x = FX_SinCosTable_[((unsigned short)(short)(mAngle.y + DEG(180)) >> 4) * 2];
    vec.y = 0;
    vec.z = FX_SinCosTable_[(((unsigned short)(short)(mAngle.y + DEG(180)) >> 4) * 2) + 1];

    if (param1 != PLAYER_CHAR_WARIO) {
        Particle::System::New(0, kPtclAttackHitA, pos->x, pos->y, pos->z,
                              (const Vector3_16f *)(&vec), 0);
        Particle::System::New(0, kPtclAttackHitB, pos->x, pos->y, pos->z, 0, 0);
    } else {
        Particle::System::New(0, kPtclWarioAttackHitA, pos->x, pos->y, pos->z,
                              (const Vector3_16f *)(&vec), 0);
        Particle::System::New(0, kPtclWarioAttackHitB, pos->x, pos->y, pos->z,
                              (const Vector3_16f *)(&vec), 0);
        Particle::System::New(0, kPtclWarioAttackHitC, pos->x, pos->y, pos->z, 0, 0);
    }
}

int daPly_c::Hurt(const Vector3 &a, u32 b, fx32 dmg, u8 scaleByChar, u8 arg5, u8 spawnParticles) {
    s16 ang;
    dActor_c *eaten;
    int hasCap;

    if (IsVulnerable() == 0) {
        return 0;
    }

    if (arg5 != 0) {
        if ((int)b < HURT_KIND_BIG) {
            b += HURT_KIND_BIG;
        }
    }

    hasCap = this->HasNoCap();
    if (hasCap == 0 && this->mCharacter != this->param1 && this->mIsMetal == 0 && b != 0) {
        Sound::PlayCharVoice(this->mCharacter, NCS_SE_VO_DAMAGE_CHG, this->mCamSpacePos);
    } else {
        int t = 0;
        if ((int)b > 1) t = 1;
        PlayHurtVoice(t);
    }

    if (this->mIsMetal != 0) {
        b = 0;
    }
    eaten = this->mObjInMouth;
    if (eaten != 0) {
        if (IsPlayerActor(eaten)) {
            ((daPly_c *)eaten)->BeSpitOut();
            this->mStateFlags &= ~PLAYER_SF_MOUTHFUL;
        }
        this->mUseAltBodyModel = 0;
        {
            this->mObjInMouth->mFlags |= ACTOR_FLAG_SPAT_OUT;
        }
        {
            this->mObjInMouth->mFlags &= ~MFLAG_YOSHI_MOUTH_B;
        }
        {
            this->mObjInMouth->mFlags &= ~MFLAG_YOSHI_MOUTH_A;
        }
        this->mObjInMouth = 0;
    }

    this->mStateStep = HURT_KIND_SMALL;

    if (b != 0) {
        int neq = 0;
        if (this->mCharacter != this->param1)
            neq = 1;
        if (neq)
            this->mStateStep = HURT_KIND_BIG;
    }
    if ((int)b > 1) {
        this->mStateStep = HURT_KIND_BIG;
    }
    if (this->mIsAirborne != 0) {
        this->mStateStep = HURT_KIND_AIR;
    }

    ang = Vec3_HorzAngle(&this->mPos, &a);
    if (AngleDiff(this->mAngle.y, ang) > DEG(90)) {
        this->mStateStep += 1;
    }
    this->mPrevAngle.y = ang + DEG(180);
    if (this->mStateStep & 1) {
        this->mAngle.y = this->mPrevAngle.y;
    } else {
        this->mAngle.y = ang;
    }

    if (scaleByChar == 1) {
        u16 tv = sCharacterDamagePercents[this->param1];
        dmg = (dmg * tv) / 100; // the damage percent of the character
    }
    this->mHorzSpeed = dmg;

    if (arg5 != 0) {
        u8 t = arg5 - 1;
        this->mStateStep |= HURT_SOURCE_EFFECT;
        this->mStateWork = t;
    }

    this->mAttackClsn.Unlink();
    this->mHurtDamage = b;

    if (this->mIsUnderwater == 0) {
        if (this->mHurtDamage != 0) {
            if (spawnParticles != 0) {
                Vector3 v(this->mPos.x, this->mPos.y + FX32_CONST(80), this->mPos.z);
                if (this->mHurtDamage == 1) {
                    Particle::System::NewSimple(kPtclPlayerHurtOneA, v.x, v.y, v.z);
                    Particle::System::NewSimple(kPtclPlayerHurtOneB, v.x, v.y, v.z);
                } else {
                    Particle::System::NewSimple(kPtclPlayerHurtA, v.x, v.y, v.z);
                    Particle::System::NewSimple(kPtclPlayerHurtB, v.x, v.y, v.z);
                }
            }
        }

        this->ChangeState(St_Hurt);
        if (TakeDamage(b << 8, 1) != 0) {
            this->mStateStep &= 1;
            this->ChangeState(St_DeadHit);
        }
    } else {
        this->ChangeState(St_HurtWater);
        TakeDamage(b << 8, 1);
    }

    return 1;
}

void daPly_c::PlayHurtVoice(int a) {
    Sound::PlayCharVoice(mCharacter, sHurtVoices[a & 1], mCamSpacePos);
}

int daPly_c::TakeDamage(int damage, int doPre) {
    /* Raw on purpose: gDebugSettings (untyped arm9 .bss, 8 TUs) has no recovered layout. */
    extern char gDebugSettings[];
    if (doPre != 0)
        DropHeldObj();

    if (SaveData::HasPlayerLostCap()) {
        if (mHasWings == 0)
            damage = damage + (damage >> 1);
    }

    {
        if (IsVsMode())
            return 0;
    }

    if (*(int*)(gDebugSettings + DEBUG_SETTING_NO_DAMAGE) == 0) {
        Heal(-damage);
    }
    if (GetHealth() != 0)
        return 0;

    Heal(-PLAYER_HEALTH_UNIT);
    return 1;
}

int daPly_c::BounceOffPlayer() {
    if (this->IsState(St_GroundPound))
        return 0;
    Sound::PlayCharVoice(this->mCharacter, NCS_SE_VO_STEP, this->mCamSpacePos);
    if (this->IsState(St_BurnLava)) {
        this->mSpeed.y = FX32_CONST(64);
        return 1;
    }
    if (this->IsState(St_Jump)) {
        this->mJumpComboTimer = BOUNCE_JUMP_COMBO_FRAMES;
    }
    this->ChangeState(St_Jump);
    return 1;
}

void daPly_c::Bounce(fx32 f) {
    if (this->IsState(St_GroundPound))
        return;
    if (this->GetHealth() == 0)
        return;
    this->ChangeState(St_Jump);
    this->mSpeed.y = f;
    Sound::PlayCharVoice(this->mCharacter, NCS_SE_VO_STEP, this->mCamSpacePos);
    Sound::PlayBank0(NCS_SE_PT_STEP_HIT, this->mCamSpacePos);
}

int daPly_c::BlowOffCap() {
    Vector3 pos;
    dActor_c *spawned;
    u32 chr;
    int xv, yv, sum, zv;
    int ang, xx, zz;

    if (!this->HasNoCap()) {
        chr = this->param1 & PLAYER_PARAM_CHAR_MASK;
        if (this->mCharacter != chr && chr != PLAYER_CHAR_YOSHI) {
            this->SetNewHatCharacter(this->mCharacter, 0, false);
            this->mHasNoCap = 1;

            yv = this->mPos.y;
            zv = this->mPos.z;
            xv = this->mPos.x;
            sum = yv + FX32_CONST(130);
            pos.x = xv;
            pos.y = sum;
            pos.z = zv;
            spawned = Spawn(daPly_ACTOR_OBJ_MARIO_CAP, (chr << 8) | MARIO_CAP_KIND_DROPPED, pos, 0, this->mAreaId, -1);
            if (spawned != 0) {
                if (!IsVsMode()) {
                    ang = GetAngleToCamera(this->mPlayerNo);
                    zz = this->mPrevAngle.z;
                    xx = this->mPrevAngle.x;
                    ang += DEG(180);
                    spawned->mPrevAngle.x = xx;
                    spawned->mPrevAngle.y = ang;
                    spawned->mPrevAngle.z = zz;
                } else {
                    spawned->mPrevAngle.x = this->mPrevAngle.x;
                    spawned->mPrevAngle.y = this->mPrevAngle.y;
                    spawned->mPrevAngle.z = this->mPrevAngle.z;
                }
                spawned->mHorzSpeed = FX32_CONST(11);
                return 1;
            }
        }
    }
    return 0;
}

int daPly_c::DropStar() {
    void GiveVsStars(int idx, int delta);
    extern s8 gNumStageStars;
    Vector3 pos;
    dActor_c *sndobj;
    dActor_c *spawned;
    int ang, xx, zz;
    int xv, yv, sum, zv;

    if ((&gNumStageStars)[this->mPlayerNo] > 0) {
        sndobj = SpawnSoundObj(DROP_STAR_SOUND_OBJ_TYPE);
        if (IsVsMode()) {
            if (sndobj != 0)
                ((daSoundObj_c *)sndobj)->mSoundID = NCS_BGM_VSDROPSTAR;
        }

        GiveVsStars(this->mPlayerNo, -1);

        yv = this->mPos.y;
        zv = this->mPos.z;
        xv = this->mPos.x;
        sum = yv + FX32_CONST(130);
        pos.x = xv;
        pos.y = sum;
        pos.z = zv;

        if (IsVsMode())
            spawned = Spawn(daPly_ACTOR_STAR, STAR_DROP_SPAWN_PARAM, pos, 0, this->mAreaId, -1);
        else
            spawned = Spawn(daPly_ACTOR_SILVER_STAR, STAR_DROP_SPAWN_PARAM, pos, 0, this->mAreaId, -1);

        if (spawned != 0) {
            ((daStar_c *)spawned)->SeekNewMarker(this, 0);

            if (!IsVsMode()) {
                ang = GetAngleToCamera(this->mPlayerNo);
                zz = this->mPrevAngle.z;
                xx = this->mPrevAngle.x;
                ang += DEG(180);
                spawned->mPrevAngle.x = xx;
                spawned->mPrevAngle.y = ang;
                spawned->mPrevAngle.z = zz;
            } else {
                spawned->mPrevAngle.x = this->mPrevAngle.x;
                spawned->mPrevAngle.y = this->mPrevAngle.y;
                spawned->mPrevAngle.z = this->mPrevAngle.z;
            }
            spawned->mHorzSpeed = this->mHorzSpeed;
            return 1;
        }
    }
    return 0;
}

/* Leaving the hurt state clears bit 0x80 of the actor flags. */
int daPly_c::St_Hurt_Cleanup() {
    mFlags &= ~ACTOR_FLAG_GRABBABLE;
    return 1;
}

/* Three-phase hurt state, sequenced by mStatePhase: 0 lands the hit (sound, voice,
 * knockback), 1 waits for horizontal speed to bleed off, 2 runs out the timer
 * and then hands back to the swimming or walking state depending on
 * mIsUnderwater. mStateWork is used as two nibbles here -- the high one
 * selects the hurt variant, the low one gates animation advance.
 */
/* the swim state */
/* the walk state */
int daPly_c::St_Hurt_Main() {
    mIsBodyClsnEnabled = 1;
    if (mJumpComboTimer != 0) {
        mIsBodyClsnEnabled = 0;
    }

    switch (mStatePhase) {
    case HURT_PHASE_LAND:
        CheckHurtLandFrame();
        StartHurtFallAnim();
        if (mIsAirborne != 0) break;
        UpdateHurtKnockback();
        mStateTimer = 0;
        if ((mStateStep & HURT_KIND_MASK) >= HURT_KIND_BIG) {
            Sound::PlayBank0((u32)mGroundSoundType + NCS_SE_PT_BOUND_NOCODE, mCamSpacePos);
            Sound::PlayCharVoice(mCharacter, NCS_SE_VO_FALL_BUT, mCamSpacePos);
        }
        if (mHurtDamage != 0) {
            u32 masked = mStateStep & HURT_SOURCE_MASK;
            if (masked == 0 || masked == HURT_SOURCE_EFFECT) {
                DropStar();
            }
            mHurtDamage = 0;
        }
        if (mIsInShallowWater == 0) {
            SpawnMegaLandingPuff();
        }
        mStatePhase = HURT_PHASE_SLOW_DOWN;
        break;

    case HURT_PHASE_SLOW_DOWN:
        CheckHurtLandFrame();
        StartHurtFallAnim();
        if (mIsAirborne != 0) break;
        UpdateHurtKnockback();
        if (mHorzSpeed != 0) break;
        mStatePhase = HURT_PHASE_TIMER;
        if ((mStateWork >> 4) == HURT_VARIANT_DIZZY) {
            mStateTimer = HURT_DIZZY_FRAMES;
        }
        break;

    case HURT_PHASE_TIMER:
        if (mStateTimer != 0) {
            UpdateDizzyStars();
            return 1;
        }
        mFlags &= ~ACTOR_FLAG_GRABBABLE;
        mStateWork &= HURT_WORK_VARIANT_MASK;
        if (FinishedAnim()) {
            if ((mStateStep & 1) == 0) {
                mPrevAngle.y = mPrevAngle.y + DEG(180);
                mAngle.y = mPrevAngle.y;
            }
            mIsTakingDamage = 0;
            if (mStateArg & HURT_ARG_INVINCIBLE) {
                mInvincibleTimer = HURT_INVINCIBLE_FRAMES;
            }
            if (mIsUnderwater != 0) {
                this->ChangeState(St_Swim);
            } else {
                this->ChangeState(St_Walk);
            }
        }
        break;

    default:
        break;
    }

    if ((mStateWork & HURT_WORK_ANIM_MASK) == 0) {
        AdvanceAnims();
    }
    mPrevVertSpeed = mSpeed.y;
    if (mIsAirborne == 0) {
        CheckFallDamage();
    }
    return 1;
}

/* St_DizzyStars_Main and St_Hurt_Main: takes CountMashInputs() off mStateTimer (floor 0) and
 * keeps a kPtclDizzyStars effect over the head joint. */
void daPly_c::UpdateDizzyStars() {
    int t = this->CountMashInputs();
    this->mStateTimer -= t;
    {
        if ((s16)mStateTimer < 0)
            mStateTimer = 0;
    }
    {
        unsigned int id = this->GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0);
        Matrix4x3 *bone = &mModels.mBodyModels[id]->data.transforms[PLY_BONE_HEAD];
        unsigned int id2 = this->GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0);
        Vector3 v;
        Vector3 s;
        MTX_MultVec43(&bone->t, &mModels.mBodyModels[id2]->mat4x3, &v);
        Vec3_MulScalar(&s, &v, FX32_CONST(8));
        s.y += FX32_CONST(80);
        mParticle1 = (s32)Particle::System::New(mParticle1, kPtclDizzyStars, s.x, s.y, s.z, 0, 0);
    }
    mFlags |= ACTOR_FLAG_GRABBABLE;
}

void daPly_c::StartHurtFallAnim() {
    u8 idx;
    if (mIsAirborne == 0)
        return;
    idx = mStateStep;
    if (idx > 1) return;
    SetAnim(sHurtFallAnims[idx & HURT_KIND_MASK], PLAYER_ANIM_FLAG_ONCE, FX32_ONE, (u16)(sHurtFallStartFrames[idx] + 1));
    mStateStep += HURT_KIND_BIG;
    mStateWork |= 1;
}

/* St_Hurt_Main: marks mStateWork at the hurt anim's landing frame. */
void daPly_c::CheckHurtLandFrame() {
    int idx = GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0);
    dExtAnmModel_c *anim = mModels.mBodyModels[idx];
    if (anim->WillHitFrame(sHurtLandFrames[mStateStep & HURT_KIND_MASK]) != 0)
        mStateWork |= 1;
}

void daPly_c::UpdateHurtKnockback() {
    int v;

    if ((mStateStep & HURT_KIND_MASK) >= HURT_KIND_BIG) {
        if (mPrevVertSpeed < 0) {
            mSpeed.y = -(mPrevVertSpeed >> 2);
            v = mSpeed.y;
            if (v <= FX32_CONST(1)) {
                mSpeed.y = 0;
            } else if (v >= FX32_CONST(10)) {
                mSpeed.y = FX32_CONST(10);
            }
            if (mHorzSpeed >= FX32_CONST(10))
                mHorzSpeed = FX32_CONST(10);
        }
    } else {
        if (mHorzSpeed >= FX32_CONST(18))
            mHorzSpeed = FX32_CONST(18);
    }

    if ((mStateStep & HURT_KIND_MASK) < HURT_KIND_BIG) {
        ApproachLinear(mHorzSpeed, 0, FX32_CONST(0.5));
    } else {
        ApproachLinear(mHorzSpeed, 0, FX32_CONST(1.5));
    }
}

int daPly_c::St_Hurt_Init() {
    extern dCamera_c *gCamera;
    int mid;
    char *m;
    u8 old;
    this->SetAnim(sHurtAnims[mStateStep & HURT_KIND_MASK], PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    mid = this->GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0);
    m = (char *)mModels.mBodyModels[mid];
    /* r19: the ROM forms the dExtFrameCtrl_c base (+0x50) in a register and
     * stores currFrame at +8 from it. Every typed form folds that to one
     * store at +0x58, 0xdc -> 0xd8: the St_CameraZoom_Main reference,
     * a dExtAnmModel_c * local, a dExtFrameCtrl_c * from the reference
     * cast, mBodyModels[mid]->currFrame and a reference-then-address
     * split. An implicitly converted dExtFrameCtrl_c * adds the null test
     * (0xe0). The masked round trip is what keeps the add. */
    m = (char *)((unsigned int)&(dExtFrameCtrl_c &)*(dExtAnmModel_c *)m & 0xFFFFFFFFU); // see the note above: the masked round trip keeps the add
    ((dExtFrameCtrl_c *)m)->currFrame = 0;
    mStatePhase = 0;
    old = mStateWork;
    mStateWork = 0;
    if ((mStateStep & HURT_SOURCE_MASK) == HURT_SOURCE_EFFECT)
        mStateWork = old << 4;
    mStateArg = 0;
    if (mHurtDamage != 0) {
        mStateArg = HURT_ARG_INVINCIBLE;
        BlowOffCap();
    }
    mIsTakingDamage = 1;
    mPrevVertSpeed = mSpeed.y;
    gCamera->StartRollShake();
    mJumpComboTimer = HURT_JUMP_COMBO_FRAMES;
    return 1;
}

extern "C" {
extern daPly_c::State St_Hurt;
}

int daPly_c::GetHurtState() {
    if (this->IsState(St_Hurt))
        return mStateStep & HURT_KIND_MASK;
    return -1;
}

/* Releases the object swung in St_SwingPlayer: horizontal speed scaled from |mAngleYSpeed|,
 * launch angle mAngle.y plus or minus |mAngleYSpeed| * 0x1c71 by spin direction, vertical speed
 * 0x20000. A player is thrown with BeThrown, anything else gets the angle and speeds written
 * directly. Callers: St_SwingPlayer_Main, SetNewHatCharacter. */
void daPly_c::ThrowSwungObj() {
    short v = mAngleYSpeed;
    int absv;
    int A, Braw;
    short Bnarrow, Bresult;
    dActor_c *p;

    absv = (v < 0) ? (short)(-v) : v;
    A = FX_MUL(absv, FX32_CONST(40));

    absv = (v < 0) ? (short)(-v) : v;
    Braw = FX_MUL(absv, 0x1c71); // 0x1c71 is 40 degrees as an angle
    Bnarrow = (short)Braw;

    Bresult = (v < 0) ? (short)(mAngle.y - Bnarrow) : (short)(mAngle.y + Bnarrow);

    p = mHeldObj;
    if (p == 0)
        return;

    if (IsPlayerActor(p)) {
        ((daPly_c *)p)->BeThrown(A, FX32_CONST(32), Bresult);
        return;
    }

    p->mPrevAngle.x = 0;
    p->mPrevAngle.y = Bresult;
    p->mPrevAngle.z = 0;
    {
        dActor_c *q = mHeldObj;
        Vector3_16 *prev = &q->mPrevAngle;
        q->mAngle.x = prev->x;
        q->mAngle.y = prev->y;
        q->mAngle.z = prev->z;
    }
    mHeldObj->mHorzSpeed = A;
    {
        dActor_c *q = mHeldObj;
        q->mSpeed.x = 0;
        q->mSpeed.y = FX32_CONST(32);
        q->mSpeed.z = 0;
    }
}

/* Swing pickup for character 2 holding another player: counts quarter turns of
 * mAngle.y around the stick (mStateWork, signed) and once |mStateWork| reaches 5
 * enters St_SwingPlayer; the count resets when the stick stops, the player leaves
 * the ground or the direction reverses. The held-actor test goes through
 * IsPlayerActor, whose int result keeps the 0/1. In C++ the comparison is a bool:
 * tested directly, the 0/1 is folded into the branch (12 bytes short), and
 * widened to long long, as the C shard spelled it, the early return's 0 is loaded
 * ahead of the branch and reused below it (29 words differ). The int view keeps
 * the 0/1 and gives the return 0 its own path. */
int daPly_c::TryStartSwingPlayer() {
    extern s16 gControllerInputsMag[];
    dActor_c *p;

    if (param1 != PLAYER_CHAR_WARIO)
        return 0;

    p = mHeldObj;
    if (p == 0 || !IsPlayerActor(p))
        return 0;

    if (gControllerInputs[gActivePlayerSlot].mag == 0 || mIsAirborne != 0) {
        mStateTimer = 0;
        return 0;
    }

    if (mStateTimer == 0) {
        mStateTimer = SWING_START_FRAMES;
        mAngleYSpeed = mAngle.y;
        mStateWork = 0;
        return 0;
    }

    if (mStateWork == 0) {
        if (mAngle.y < mAngleYSpeed)
            mStateWork = 0xff; // the byte form of -1: turning the other way
        else
            mStateWork = 1;
    }

    s16 diff = mAngle.y - mPreClsnAngleY;
    if ((s8)mStateWork >= 0) {
        if (diff < 0) {
            mStateTimer = 0;
            return 0;
        }
        if (AngleDiff(mAngle.y, mAngleYSpeed) >= DEG(90)) {
            mStateWork += 1;
            mAngleYSpeed += DEG(90);
        }
    } else {
        if (diff > 0) {
            mStateTimer = 0;
            return 0;
        }
        if (AngleDiff(mAngle.y, mAngleYSpeed) >= DEG(90)) {
            mStateWork -= 1;
            mAngleYSpeed -= DEG(90);
        }
    }

    s8 v = mStateWork;
    if (v < 0)
        v = -v;
    if (v < SWING_START_QUARTER_TURNS)
        return 0;

    ChangeState(St_SwingPlayer);
    return 1;
}

int daPly_c::St_SwingPlayer_Cleanup() {
    if (mHeldObj) {
        mHeldObj->mFlags &= ~ACTOR_FLAG_SWUNG;
    }
    mPrevAngle.y = mAngle.y;
    return 1;
}

// Provenance: first drafted from nearmiss/db.jsonl (divergence 8) and kept on main as a
// decompiled-not-matched draft; matched 2026-10-12 under mwccarm 2004/b56. The swing step
// is the s16 angle difference shifted IN PLACE (`diff >>= 6` / `diff >>= 7`), which keeps
// the difference and the step in one register across both if-converted arms, and the
// angular speed is declared before the difference, which gives it ip and the step r3.

int daPly_c::St_SwingPlayer_Main() {
    extern u16 gControllerInputsPressed[];
    extern s16 gControllerInputsMag[];
    switch (this->mStateStep) {
    case SWING_STEP_EAT_OUT:
        if (this->FinishedAnim()) {
            SetAnim(PLAYER_ANIM_Y_EAT_OUT, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
            this->mStateStep = SWING_STEP_PULL;
        }
        this->mAngle.y += this->mAngleYSpeed;
        break;
    case SWING_STEP_PULL: {
        Vector3 offset;
        Vector3 v;
        if ((gControllerInputs[gActivePlayerSlot].pressed & PLAYER_INPUT_ATTACK) != 0) {
            dActor_c *p = mHeldObj;
            if (p != 0) {
                if (!IsFlagSet(p, ACTOR_FLAG_NOT_THROWABLE)) {
                    ThrowSwungObj();
                    DropHeldObject();
                    SetAnim(PLAYER_ANIM_Y_EAT_FAIL, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
                    this->mStateStep = SWING_STEP_FAIL;
                } else {
                    DropHeldObj();
                }
            }
            return 1;
        }
        if (gControllerInputs[gActivePlayerSlot].mag != 0) {
            s16 av = this->mAngleYSpeed;
            s16 diff = this->mDesiredAngleY - this->mPrevDesiredAngleY;
            if (av < 0) av = -av;
            if (av < SWING_SLOW_SPIN_SPEED) diff >>= 6; else diff >>= 7; // the stick steers by 1/64 of the angle change when slow, 1/128 when fast
            if (diff != 0) {
                this->mAngleYSpeed += diff;
                if (this->mAngleYSpeed >= DEG(33.75))
                    this->mAngleYSpeed = DEG(33.75);
                else if (this->mAngleYSpeed <= -DEG(33.75))
                    this->mAngleYSpeed = -DEG(33.75);
            } else {
                ApproachLinear2(this->mAngleYSpeed, 0, 0x20); // the spin decays 0x20 a frame while the stick is held
            }
        } else {
            ApproachLinear2(this->mAngleYSpeed, 0, 0x80); // the spin decays 0x80 a frame without the stick
        }
        {
            s16 a2 = this->mAngleYSpeed;
            if (a2 < 0) a2 = -a2;
            if (a2 >= SWING_FAST_SPIN_SPEED) {
                u32 id = kPtclSwingSpinNeg;
                v.x = this->mPos.x;
                v.y = this->mPos.y;
                v.z = this->mPos.z;
                v.y = this->mPos.y + FX32_CONST(60);
                if (this->mAngleYSpeed > 0)
                    id = kPtclSwingSpinPos;
                mParticle1 = Particle::System::New(mParticle1, id, *&v.x, *&v.y, *&v.z, 0, 0);
                mLoopingSoundHandle =
                    Sound::PlayLong(mLoopingSoundHandle, 0, NCS_SE_PT_WARIO_SWING_LV, mCamSpacePos, 0);
            }
            if (this->mAngleYSpeed != 0)
                this->mStateTimer = SWING_SPIN_TIMER_FRAMES;
        }
        if (this->mStateTimer == 0) {
            SetAnim(PLAYER_ANIM_Y_EAT_SUCCESS, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
            this->mStateStep = SWING_STEP_SUCCESS;
        }
        {
            s16 before = this->mAngle.y;
            this->mAngle.y += this->mAngleYSpeed;
            if ((this->mAngleYSpeed <= -DEG(1.40625) && before < this->mAngle.y) ||
                (this->mAngleYSpeed >= DEG(1.40625) && before > this->mAngle.y))
                Sound::PlayBank0(NCS_SE_PT_WARIO_SWING, mCamSpacePos);
        }
        offset.x = 0;
        offset.y = FX32_CONST(50);
        offset.z = FX32_CONST(100);
        SetAttackClsn(&offset, FX32_CONST(50), FX32_CONST(50), DCC_KICK, 0);
        mAttackClsn.Clear();
        mAttackClsn.Update();
        break;
    }
    case SWING_STEP_SUCCESS:
        if (this->FinishedAnim())
            this->ChangeState(St_Walk);
        break;
    case SWING_STEP_FAIL:
        if (this->FinishedAnim())
            this->ChangeState(St_Walk);
        break;
    }

    AdvanceAnims();
    return 1;
}

int daPly_c::St_SwingPlayer_Init() {
    mHorzSpeed = 0;
    this->SetAnim(PLAYER_ANIM_Y_EAT, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    mStateStep = SWING_STEP_EAT_OUT;
    mAngleYSpeed = mAngle.y - mPreClsnAngleY;
    {
        dActor_c *obj = mHeldObj;
        if (obj != 0)
            obj->mFlags |= ACTOR_FLAG_SWUNG;
    }
    return 1;
}

int daPly_c::St_GrabBowserTail_Cleanup() {
    ThrowHeldObj();
    return 1;
}

int daPly_c::St_GrabBowserTail_Main() {
    extern void PlayBank3SoundAtPosition(unsigned int id, const Vector3 *v);
    extern u16 gControllerInputsPressed[];
    extern s16 gControllerInputsMag[];
    /* Raw on purpose: gDebugSettings (untyped arm9 .bss, 8 TUs) has no recovered layout. */
    extern char gDebugSettings[];
    switch (mStateStep) {
    case PLAYER_KOOPA_STEP_GRAB:
        if (this->FinishedAnim()) {
            mStateStep = PLAYER_KOOPA_STEP_SWING;
            this->SetAnim(PLAYER_ANIM_P_KOOPA_H_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
        }
        break;
    case PLAYER_KOOPA_STEP_SWING:
        if ((gControllerInputs[gActivePlayerSlot].pressed & PLAYER_INPUT_ATTACK) != 0) {
            s16 x = mAngleYSpeed;
            if (x < 0) x = -x;
            if (x > BOWSER_TAIL_FAST_SPIN_SPEED)
                Sound::PlayCharVoice(mCharacter, NCS_SE_VO_KP_THROW_0, mCamSpacePos);
            else
                Sound::PlayCharVoice(mCharacter, NCS_SE_VO_KP_THROW_1, mCamSpacePos);
            mStateStep = PLAYER_KOOPA_STEP_THROW;
            this->SetAnim(PLAYER_ANIM_P_KOOPA_THROW, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
            ThrowHeldObj();
            return 1;
        }
        if (*(int*)(gDebugSettings + DEBUG_SETTING_RESET_STATE_WORK) != 0)
            mStateWork = 0;
        if (gControllerInputs[gActivePlayerSlot].mag == 0) {
            u8 v = mStateWork;
            (this->mStateWork)++;
            if (v > BOWSER_TAIL_IDLE_FRAMES) {
                mStateStep = PLAYER_KOOPA_STEP_THROW;
                this->SetAnim(PLAYER_ANIM_P_KOOPA_THROW, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
                ThrowHeldObj();
                return 1;
            }
        } else {
            mStateWork = 0;
        }
        if (gControllerInputs[gActivePlayerSlot].mag > FX32_CONST(0.125)) {
            if (mStateArg == 0) {
                mStateArg = 1;
                mPrevDesiredAngleY = mDesiredAngleY;
            } else {
                s16 xv = mAngleYSpeed;
                if (xv < 0) xv = -xv;
                s32 r3;
                if (xv < SWING_SLOW_SPIN_SPEED)
                    r3 = ((mDesiredAngleY - mPrevDesiredAngleY) << 10) >> 16;
                else
                    r3 = ((mDesiredAngleY - mPrevDesiredAngleY) << 9) >> 16;
                if (r3 < -0x80) r3 = -0x80; // the spin gain a frame is limited to 0x80
                if (r3 > 0x80) r3 = 0x80; // the spin gain a frame is limited to 0x80
                mAngleYSpeed += r3;
                if (mAngleYSpeed > DEG(22.5)) mAngleYSpeed = DEG(22.5);
                if (mAngleYSpeed < -DEG(22.5)) mAngleYSpeed = -DEG(22.5);
            }
        } else {
            mStateArg = 0;
            ApproachLinear2(this->mAngleYSpeed, 0, 0x40); // the spin decays 0x40 a frame
        }
        {
            s16 before = mAngle.y;
            mAngle.y += mAngleYSpeed;
            if ((mAngleYSpeed <= -DEG(1.40625) && before < mAngle.y) ||
                (mAngleYSpeed >= DEG(1.40625) && before > mAngle.y))
                PlayBank3SoundAtPosition(NCS_SE_SCT_KPP_BUUN, &mCamSpacePos);
            s16 sp = mAngleYSpeed;
            if (sp >= 0)
                mAngle.x = -sp;
            else
                mAngle.x = sp;
        }
        break;
    case PLAYER_KOOPA_STEP_THROW:
        if (this->FinishedAnim())
            this->ChangeState(daPly_c::ST_WAIT);
        break;
    }

    AdvanceAnims();
    return 1;
}

int daPly_c::St_GrabBowserTail_Init() {
    extern dCamera_c *gCamera;
    this->SetAnim(PLAYER_ANIM_P_KOOPA_HOLD, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    mStateStep = PLAYER_KOOPA_STEP_GRAB;
    mAngleYSpeed = 0;
    mStateWork = 0;
    mStateArg = 0;
    gCamera->SetGrabBowserTailState(mPlayerNo);
    return 1;
}

int daPly_c::DropActor() {

    u32 *s = (u32 *)mHeldObj;
    if (IsHoldingObject(this)) {
        if (!IsFlagSet((dActor_c *)s, ACTOR_FLAG_NOT_THROWABLE)) {
            u32 *s_ptr1 = &((dActor_c *)s)->mFlags;
            *s_ptr1 &= ~ACTOR_FLAG_CARRIED;

            u32 *s_ptr2 = (u32 *)mHeldObj;
            u32 *field_ptr2 = &((dActor_c *)s_ptr2)->mFlags;
            *field_ptr2 &= ~ACTOR_FLAG_HELD;

            u32 *s_ptr3 = (u32 *)mHeldObj;
            u32 *field_ptr3 = &((dActor_c *)s_ptr3)->mFlags;
            *field_ptr3 &= ~ACTOR_FLAG_THROWN;

            u32 *s_ptr4 = (u32 *)mHeldObj;
            u32 *field_ptr4 = &((dActor_c *)s_ptr4)->mFlags;
            *field_ptr4 &= ~ACTOR_FLAG_DROPPED;

            u32 *s_ptr5 = (u32 *)mHeldObj;
            u32 *field_ptr5 = &((dActor_c *)s_ptr5)->mFlags;
            *field_ptr5 &= ~ACTOR_FLAG_SWUNG;

            u32 *s_ptr6 = (u32 *)mHeldObj;
            u32 *field_ptr6 = &((dActor_c *)s_ptr6)->mFlags;
            *field_ptr6 &= ~ACTOR_FLAG_LET_GO;

            mHeldObj = 0;

            if (this->IsState(St_HoldLight) ||
                this->IsState(St_HoldHeavy) ||
                this->IsState(St_SwingPlayer))
            {
                this->ChangeState(St_Walk);
            }
        } else {
            this->ChangeState(St_Throw);
        }
        return 1;
    }
    if (!HasObjInMouth(this)) {
        return 0;
    }
    this->ChangeState(St_YoshiPower);
    return 1;
}

int daPly_c::DropHeldObject() {
    dActor_c *p = mHeldObj;
    if (!IsHoldingObject(this))
        return 0;
    p->mFlags &= ~ACTOR_FLAG_SWUNG;
    mHeldObj->mFlags &= ~ACTOR_FLAG_CARRIED;
    mHeldObj->mFlags |= ACTOR_FLAG_LET_GO;
    mHeldObj->mFlags &= ~ACTOR_FLAG_HELD;
    mHeldObj = 0;
    return 1;
}

int daPly_c::DropHeldObj() {
    dActor_c *s = mHeldObj;
    if (!IsHoldingObject(this))
        return 0;
    {
        if (IsPlayerActor(s))
            ((daPly_c *)s)->BeThrown(FX32_CONST(16), FX32_CONST(16), mAngle.y);
    }
    mHeldObj->mFlags &= ~ACTOR_FLAG_CARRIED;
    mHeldObj->mFlags |= ACTOR_FLAG_DROPPED;
    mHeldObj->mFlags &= ~ACTOR_FLAG_HELD;
    mHeldObj = 0;
    return 1;
}

int daPly_c::ThrowHeldObj() {
    dActor_c *s = mHeldObj;
    if (!IsHoldingObject(this))
        return 0;
    s->mFlags &= ~ACTOR_FLAG_CARRIED;
    mHeldObj->mFlags |= ACTOR_FLAG_THROWN;
    mHeldObj->mFlags &= ~ACTOR_FLAG_HELD;
    {
        dActor_c *s2 = mHeldObj;
        if (IsPlayerActor(s2)) {
            int c_val = this->mAngle.y;
            ((daPly_c *)s2)->BeThrown(FX32_CONST(48), FX32_CONST(16), c_val);
        }
    }
    mHeldObj = 0;
    return 1;
}

int daPly_c::ReleaseHeldActor() {
    dActor_c *p = mHeldObj;
    if (!IsHoldingObject(this))
        return 0;
    if (IsPlayerActor(p)) {
        ((daPly_c *)p)->BeThrown(FX32_CONST(16), FX32_CONST(16), mAngle.y);
    }
    mHeldObj->mFlags &= ~ACTOR_FLAG_CARRIED;
    mHeldObj->mFlags &= ~ACTOR_FLAG_HELD;
    mHeldObj = 0;
    return 1;
}

/* Refuses if already holding something or if the target does not carry the
 * grabbable flag (0x80). Grabbing is allowed from the punch state past step 2,
 * from swimming, or -- for actor IDs other than 0xbd/0xbe -- from the crouch
 * state.
 */
/* punch */
/* swim */
/* crouch */

int daPly_c::TryGrab(dActor_c &actor_) {
    dActor_c *actor = &actor_;
    if (IsHoldingObject(this))
        return 0;
    if ((actor->mFlags & ACTOR_FLAG_GRABBABLE) == 0) return 0;
    if ((IsState(St_PunchKick) && mPunchKickStep != PUNCH_KICK_STEP_KICK) || IsState(St_Swim)) {
        StartHolding(actor);
        return 1;
    }
    {
        if (!IsActorID(actor, daPly_ACTOR_BOMBKING)) {
            if (!IsActorID(actor, daPly_ACTOR_HOLHEI)) {
                if (IsState(St_Dive)) {
                    StartHolding(actor);
                    return 1;
                }
            }
        }
    }
    return 0;
}

int daPly_c::StartHolding(dActor_c *actor) {

    mHeldObj = actor;
    mHeldObj->mFlags &= ~ACTOR_FLAG_THROWN;
    mHeldObj->mFlags &= ~ACTOR_FLAG_DROPPED;
    mHeldObj->mFlags |= ACTOR_FLAG_HELD;
    mHorzSpeed = 0;

    if (mIsUnderwater != 0) {
        (this)->StartSwimCarry();
    } else {
        if (IsActorID(mHeldObj, daPly_ACTOR_KOOPATAIL)) {
            mStateStep = 0;
            ChangeState(St_GrabBowserTail);
            return 1;
        }
        if (!IsState(St_Dive)) {
            mStateStep = 0;
            if (IsActorID(mHeldObj, daPly_ACTOR_BOMBKING) || IsActorID(mHeldObj, daPly_ACTOR_HOLHEI))
                ChangeState(St_HoldHeavy);
            else
                ChangeState(St_HoldLight);
        }
    }

    {
        dActor_c *a2 = mHeldObj;
        int offset = PLAYER_ANIM_CARRY_POSE_FILE;
        if (IsFlagSet(a2, ACTOR_FLAG_CARRY_HIGH)) {
            offset = PLAYER_ANIM_N_CARRY_POSE_FILE;
            if (param1 == PLAYER_CHAR_WARIO) {
                if (IsActorID(a2, daPly_ACTOR_BOMBHEI))
                    offset = PLAYER_ANIM_CARRY_POSE_FILE;
            }
        }
        {
            int player_var = param1;
            int model_idx = GetBodyModelID(player_var & PLAYER_PARAM_CHAR_MASK, 0);
            dExtAnm2Model_c *model = mModels.mBodyModels[model_idx];
            BCA_File *j = (BCA_File *)gPlayerAnimFiles[offset + player_var]->filePtr;
            model->SetOtherAnim(j, 0, FX32_ONE, 0);
        }
    }
    return 1;
}

int daPly_c::St_Throw_Main() {
    if (mIsAirborne == 0) {
        ApproachLinear(mHorzSpeed, 0, FX32_ONE);
    }
    if (mHeldObj) {
        int r4 = THROW_RELEASE_FRAME;
        int id = this->GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0);
        dExtAnmModel_c *anim = mModels.mBodyModels[id];
        if (anim->WillHitFrame(0)) {
            if (IsWallAhead(0x40, 0x32)) // wall probe: 64 units ahead, 50 up
                r4 = 0;
        }
        dActor_c *q = mHeldObj;
        if (IsActorID(q, daPly_ACTOR_BOMBKING) || IsActorID(q, daPly_ACTOR_HOLHEI)) {
            r4 = THROW_HEAVY_RELEASE_FRAME;
        } else if (IsFlagSet(q, ACTOR_FLAG_NOT_THROWABLE)) {
            r4 = THROW_PUT_DOWN_FRAME;
        }
        int id2 = this->GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0);
        dExtAnmModel_c *anim2 = mModels.mBodyModels[id2];
        if (anim2->WillHitFrame(r4)) {
            if (!IsFlagSet(mHeldObj, ACTOR_FLAG_NOT_THROWABLE))
                ThrowHeldObj();
            else
                DropHeldObj();
        }
    }
    if (this->FinishedAnim())
        this->ChangeState(St_Walk);
    AdvanceAnims();
    return 1;
}

/* mHeldObj is an actor pointer: this reads its mFlags and actorID.
 * King Bob-omb (BOMBKING) and HOLHEI get the heavy throw animation.
 */
int daPly_c::St_Throw_Init() {
    dActor_c *held = mHeldObj;
    if (!IsFlagSet(held, ACTOR_FLAG_NOT_THROWABLE)) {
        if (IsActorID(held, daPly_ACTOR_BOMBKING) || IsActorID(held, daPly_ACTOR_HOLHEI)) {
            this->SetAnim(PLAYER_ANIM_H_CARRY_THROW, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
        } else {
            this->SetAnim(PLAYER_ANIM_CARRY_THROW, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
        }
        Sound::PlayCharVoice(mCharacter, NCS_SE_VO_THROW, mCamSpacePos);
    } else {
        this->SetAnim(PLAYER_ANIM_N_CARRY_PUT, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    }
    return 1;
}

/* Leaving the thrown state clears bit 0x2000 of the body collider flags. */
int daPly_c::St_Thrown_Cleanup() {
    mdCcAcPos_c.flags &= ~DCC_EGG;
    return 1;
}

int daPly_c::St_Thrown_Main() {
    if (mStateTimer == 1) {
        mdCcAcPos_c.flags |= DCC_EGG;
    }
    PlaySlideSoundAndDust();

    u8 state = mStateStep;
    switch (state) {
    case 0:
        if (mIsAirborne == 0) {
            mAngle.x = 0;
            mdCcAcPos_c.flags &= ~DCC_EGG;
            UpdateSliding(FX32_CONST(8));
            if (mStateArg == 0) {
                mStateArg = 1;
                Sound::PlayCharVoice(mCharacter, NCS_SE_VO_DAMAGE_S, mCamSpacePos);
            }
            int r5 = CheckFallDamage();
            if (r5 != FALL_CHECK_BIG_LANDING && mIsInShallowWater == 0) {
                SpawnMegaLandingPuff();
            }
            if (r5 != 0) {
                return 1;
            }
            if (mFloorNormal.y == FX32_ONE) {
                if (mHorzSpeed == 0) {
                    mStateStep = 1;
                    break;
                }
            } else {
                this->ChangeState(St_StomachSlide);
                return 1;
            }
        }
        mAngle.y = mPrevAngle.y;
        mHorzSpeed = FX_MUL(mHorzSpeed, FX32_CONST(0.98));
        if (mIsAirborne != 0) {
            int a = cstd::atan2(mHorzSpeed, mSpeed.y);
            s16 b = a - DEG(90);
            if (b > 0x3000) b = 0x3000; // pitch limit of 0x3000 (67.5 degrees)
            mAngle.x = b;
        } else {
            ApproachLinear2(mAngle.x, 0, DEG(5.625));
        }
        break;
    case 1:
        if (this->GetHealth() == 0) {
            mStateStep = 1;
            this->ChangeState(St_DeadHit);
            return 1;
        }
        if (this->FinishedAnim() != 0) {
            this->ChangeState(St_Walk);
            mPrevAngle.y = mAngle.y;
        }
        AdvanceAnims();
        break;
    }

    if (mIsAirborne == 0) {
        CheckFallDamage();
    }
    return 1;
}

int daPly_c::St_Thrown_Init() {
    if (IsFlagSet(this, ACTOR_FLAG_THROWN))
        mStateTimer = THROWN_TIMER_FRAMES;
    Sound::PlayCharVoice(mCharacter, NCS_SE_VO_FALL, mCamSpacePos);
    this->SetAnim(PLAYER_ANIM_JFDWN, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0x12); // starts the JFDWN anim at frame 0x12
    mStateStep = 0;
    mStateWork = 0;
    mAngle.y = mPrevAngle.y;
    mStateArg = 0;
    return 1;
}

/* Clears bit 1 of the body-collision flags, then if something is holding the
 * player (mGrabbedByActor) is another player, tells it to drop and clears the
 * slot. Note the callee is daPly_c::DropActor() --
 * invoked with THAT actor as its this, not the player's: whatever holds the
 * player here is itself a daPly_c. Kept as an extern "C" call rather than a method
 * call so the source does not assert a type this function cannot evidence.
 *
 * mGrabbedByActor is NOT mHeldObj -- those are different slots: the
 * object the player holds and the actor holding the player.
 */
int daPly_c::St_Grabbed_Cleanup() {
    daPly_c *a;
    *&mdCcAcPos_c.flags &= ~DCC_CHAR_MOVEMENT;
    a = (daPly_c *)mGrabbedByActor;
    if (a) {
        if (IsPlayerActor(a)) {
            a->DropActor();
            mGrabbedByActor = 0;
        }
    }
    return 1;
}

int daPly_c::St_Grabbed_Main() {
    dActor_c *grab;
    u8* p;
    unsigned int id;
    int ret;
    int *pRate;
    char* model;

    mPeakY = mPos.y;
    grab = mGrabbedByActor;
    if (grab != 0) {
        if (IsPlayerActor(grab)) {
            ret = CountMashInputs();
            if (ret != 0) {
                p = &mStateStep;
                *p = (u8)(*p + ret);
                mStateTimer = GRABBED_MASH_TIMER_FRAMES;
                if ((s16)(mStateStep - ret) < 0) {
                    ((daPly_c *)mGrabbedByActor)->DropActor();
                    (this)->BeThrown(FX32_CONST(16), FX32_CONST(16), mAngle.y);
                    return 1;
                }
            }
        }
    }

    /* r19: the pRate launder keeps the dExtFrameCtrl_c base (+0x50) and
     * the speed field as separate adds, as the ROM has them. Typed stores
     * (a dExtFrameCtrl_c reference, a dExtAnmModel_c * local, a
     * dExtFrameCtrl_c * from the reference cast, both locals) fold them
     * into one offset, 0x11c -> 0x114. */
    if (mStateTimer != 0) {
        id = this->GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0);
        model = (char *)mModels.mBodyModels[id];
        pRate = (int *)&(dExtFrameCtrl_c &)*(dExtAnmModel_c *)model;
        pRate = (int *)&((dExtFrameCtrl_c *)pRate)->speed;
        *pRate = FX32_CONST(4);
    } else {
        id = this->GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0);
        model = (char *)mModels.mBodyModels[id];
        pRate = (int *)&(dExtFrameCtrl_c &)*(dExtAnmModel_c *)model;
        pRate = (int *)&((dExtFrameCtrl_c *)pRate)->speed;
        *pRate = FX32_CONST(1);
    }
    AdvanceAnims();
    return 1;
}

int daPly_c::St_Grabbed_Init() {
    DropHeldObj();
    mdCcAcPos_c.flags |= DCC_CHAR_MOVEMENT;
    mIsBodyClsnEnabled = 0;
    mSkipGroundUpdate = 1;
    Sound::PlayCharVoice(mCharacter, NCS_SE_VO_DAMAGE_S, mCamSpacePos);
    this->SetAnim(PLAYER_ANIM_STRUGGLE, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
    mHideShadow = 1;
    mStateStep = 0;
    return 1;
}

void daPly_c::BeThrown(int a, int b, short c) {
    daPly_c *p = (daPly_c *)this;
    void *node;
    p->mPrevAngle.y = c;
    p->mHorzSpeed = a;
    p->mSpeed.y = b;
    node = p->mGrabbedByActor;
    if (node != 0) {
        if (IsPlayerActor((dActor_c *)node)) {
            Vector3 *src = &((dActor_c *)node)->mPos;
            Vector3 v;
            int ty;
            v.x = src->x;
            ty = src->y;
            v.y = ty;
            v.z = src->z;
            v.y = ty + FX32_CONST(100);
            dBgCh_Actr_SetActorPos(&p->mMeshClsn, &v);
            p->mPrevPos.x = v.x;
            p->mPrevPos.y = v.y;
            p->mPrevPos.z = v.z;
        }
    }
    p->mGrabbedByActor = 0;
    p->ChangeState(St_Thrown);
}

int daPly_c::GrabbedBy(dActor_c *arg) {
    daPly_c *player = this;
    if (!IsPlayerActor(arg)) {
        if (this->IsVulnerable() == 0)
            return 0;
    }
    if (player->mGrabbedByActor != 0)
        return 0;
    player->mGrabbedByActor = arg;
    (this)->ChangeState(St_Grabbed);
    return 1;
}

int daPly_c::KnockBack(int a1, int a2, int a3) {
    if (this->IsVulnerable() == 0)
        return 0;
    Sound::PlayCharVoice(this->mCharacter, NCS_SE_VO_FALL, this->mCamSpacePos);
    this->mPrevAngle.y = a3;
    this->mAngle.y = a3 + DEG(180);
    this->mHorzSpeed = a1;
    this->mSpeed.y = a2;
    this->mHurtDamage = 0;
    this->mStateStep = HURT_KIND_AIR;
    this->mIsAirborne = 1;
    this->mLandSoundPlayed = 0;
    this->ChangeState(St_Hurt);
    return 1;
}

void daPly_c::UpdateScaleAnim() {
    int s;
    u8 i;
    int j;

    s = mScaleAnimStep;
    if (s == 0)
        return;

    i = 0;
    j = 0;
    switch (mScaleAnimKind) {
    case 1:
        i = 2; // the second row of sScaleAnimRates
        j = 6; // the second block of sScaleAnimTargets
    case 0:
        if (mScaleAnimTimer == 0) {
            if (s == 1)
                i++;
            if (ApproachLinear(mScale.y, sScaleAnimTargets[s - 1 + j], sScaleAnimRates[i])) {
                if (mScaleAnimStep == 1 || mScaleAnimStep == 6) { // steps 1 and 6 end the squash and stretch halves; the hold timer runs there
                    mScaleAnimTimer = SCALE_ANIM_HOLD_FRAMES;
                } else {
                    mScaleAnimStep++;
                }
            }
        } else if (mScaleAnimTimer == 1) {
            if (s == 1) {
                mScaleAnimStep++;
            } else {
                mScaleAnimStep = 0;
                mScaleAnimTimer = 0;
                if (mIsMega) {
                    mScale.x = FX32_CONST(3);
                    mScale.y = FX32_CONST(3);
                    mScale.z = FX32_CONST(3);
                    return;
                }
            }
        }
        mScale.z = (FX32_ONE - mScale.y) / 2 + FX32_CONST(1);
        mScale.x = mScale.z;
        return;
    case 2: // scale anim kind 2: grow toward 3.0
        if (ApproachLinear(mScale.y, FX32_CONST(3), FX32_CONST(0.125))) {
            mScaleAnimStep = 0;
        }
        mScale.z = mScale.y;
        mScale.x = mScale.z;
        return;
    case 3: // scale anim kind 3: shrink back to 1.0
        if (ApproachLinear(mScale.y, FX32_ONE, FX32_CONST(0.125))) {
            mScaleAnimStep = 0;
        }
        mScale.z = mScale.y;
        mScale.x = mScale.z;
        return;
    }
}

void daPly_c::StartScaleAnim(unsigned char kind) {
    mScaleAnimStep = 1;
    mScaleAnimTimer = 0;
    mScaleAnimKind = kind;
}

void daPly_c::SetTongueAttackClsn() {
    Vector3 backup;
    Vector3 jointPos;
    Vector3 dir;
    Vector3 scaled;
    int model;
    Matrix4x3 *m;
    int b;
    backup = mPos;
    b = this->mUseAltBodyModel;
    m = &mModels.mHeadModels[(b << 2) + PLAYER_CHAR_YOSHI]->data.transforms[3]; // bone 3 of the head model
    model = this->GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0);
    MTX_MultVec43(&m->t, &mModels.mBodyModels[model]->mat4x3, &jointPos);
    Vec3_MulScalar(&scaled, &jointPos, FX32_CONST(8));
    mPos = scaled;
    dir.x = 0;
    dir.z = 0;
    dir.y = -FX32_CONST(50);
    if (IsVsMode()) {
        SetAttackClsn(&dir, FX32_CONST(70), FX32_CONST(150), DCC_YOSHI_TONGUE, 0);
    } else {
        SetAttackClsn(&dir, FX32_CONST(50), FX32_CONST(100), DCC_YOSHI_TONGUE, 0);
    }
    mPos = backup;
}

void daPly_c::SetStomachSlideAttackClsn() {
    Vector3 v;
    int r2, r3;
    unsigned int a5;
    if (IsVsMode()) {
        v.z = FX32_CONST(160);
        v.x = 0;
        r2 = FX32_CONST(120);
        v.y = 0;
        v.z = FX32_CONST(120);
        r3 = FX32_CONST(80);
    } else if (mIsMega == 0) {
        r2 = FX32_CONST(120);
        v.z = FX32_CONST(120);
        r3 = FX32_CONST(80);
        v.x = 0;
        v.y = 0;
        r2 = r3;
        if (param1 == PLAYER_CHAR_WARIO) {
            v.z = FX32_CONST(160);
            r2 = FX32_CONST(120);
        }
    } else {
        v.x = 0;
        v.y = -FX32_CONST(64);
        v.z = FX32_CONST(128);
        r3 = FX32_CONST(256);
        r2 = FX32_CONST(192);
    }
    a5 = DCC_DIVE | DCC_GRAB;
    if (param1 == PLAYER_CHAR_YOSHI)
        a5 = DCC_DIVE;
    SetAttackClsn(&v, r2, r3, a5, 0);
}

void daPly_c::SetSlideKickAttackClsn() {
    Vector3 v;
    int r2, r3;
    if (IsVsMode()) {
        v.z = FX32_CONST(160);
        v.x = 0;
        r2 = FX32_CONST(120);
        v.y = 0;
        v.z = FX32_CONST(120);
        r3 = FX32_CONST(80);
    } else if (mIsMega == 0) {
        r2 = FX32_CONST(120);
        v.z = FX32_CONST(120);
        r3 = FX32_CONST(80);
        v.x = 0;
        v.y = 0;
        r2 = r3;
        if (param1 == PLAYER_CHAR_WARIO) {
            v.z = FX32_CONST(160);
            r2 = FX32_CONST(120);
        }
    } else {
        v.x = 0;
        v.y = -FX32_CONST(64);
        v.z = FX32_CONST(128);
        r3 = FX32_CONST(256);
        r2 = FX32_CONST(192);
    }
    SetAttackClsn(&v, r2, r3, DCC_SLIDE_KICK, 0);
}

void daPly_c::SetSweepKickAttackClsn() {
    Vector3 v;
    int r2, r3;
    if (IsVsMode()) {
        v.z = FX32_CONST(160);
        v.x = 0;
        r2 = FX32_CONST(120);
        v.y = 0;
        v.z = FX32_CONST(120);
        r3 = FX32_CONST(80);
    } else if (mIsMega == 0) {
        r2 = FX32_CONST(120);
        v.z = FX32_CONST(120);
        r3 = FX32_CONST(80);
        v.x = 0;
        v.y = 0;
        r2 = r3;
        if (param1 == PLAYER_CHAR_WARIO) {
            v.z = FX32_CONST(160);
            r2 = FX32_CONST(120);
        }
    } else {
        v.x = 0;
        v.y = -FX32_CONST(64);
        v.z = FX32_CONST(128);
        r3 = FX32_CONST(256);
        r2 = FX32_CONST(192);
    }
    SetAttackClsn(&v, r2, r3, DCC_BREAKDANCE, 0);
}

void daPly_c::SetGroundPoundAttackClsn() {
    Vector3 v;
    if (IsVsMode()) {
        int r2 = FX32_CONST(130);
        v.x = 0;
        v.y = -FX32_CONST(50);
        v.z = 0;
        if (param1 == PLAYER_CHAR_WARIO)
            r2 = FX32_CONST(200);
        SetAttackClsn(&v, r2, FX32_CONST(90), DCC_GROUND_POUND, 0);
    } else if (mIsMega == 0) {
        v.x = 0;
        v.y = -FX32_CONST(50);
        v.z = 0;
        SetAttackClsn(&v, FX32_CONST(50), FX32_CONST(90), DCC_GROUND_POUND, 0);
    } else {
        v.x = 0;
        v.y = -FX32_CONST(64);
        v.z = 0;
        SetAttackClsn(&v, FX32_CONST(192), FX32_CONST(128), DCC_GROUND_POUND, 0);
    }
}

void daPly_c::SetKickAttackClsn() {
    Vector3 v;
    int r2, r3;
    if (IsVsMode()) {
        v.z = FX32_CONST(140);
        v.x = 0;
        v.y = FX32_CONST(10);
        v.z = FX32_CONST(100);
        r3 = FX32_CONST(190);
        r2 = FX32_CONST(120);
    } else if (mIsMega == 0) {
        v.x = 0;
        v.y = FX32_CONST(10);
        v.z = FX32_CONST(100);
        r2 = FX32_CONST(80);
        r3 = FX32_CONST(190);
        if (param1 == PLAYER_CHAR_WARIO) {
            v.z = FX32_CONST(140);
            r2 = FX32_CONST(120);
        }
    } else {
        v.x = 0;
        v.y = FX32_CONST(64);
        v.z = FX32_CONST(208);
        r3 = FX32_CONST(512);
        r2 = FX32_CONST(144);
    }
    SetAttackClsn(&v, r2, r3, DCC_KICK, DCC_PUNCH | DCC_KICK);
}

void daPly_c::SetSecondPunchAttackClsn() {
    Vector3 v;
    int r2, r3;
    if (IsVsMode()) {
        v.z = FX32_CONST(120);
        v.x = 0;
        v.y = FX32_CONST(10);
        v.z = FX32_CONST(90);
        r3 = FX32_CONST(130);
        r2 = FX32_CONST(100);
    } else if (mIsMega == 0) {
        v.x = 0;
        v.y = FX32_CONST(10);
        v.z = FX32_CONST(90);
        r2 = FX32_CONST(70);
        r3 = FX32_CONST(130);
        if (param1 == PLAYER_CHAR_WARIO) {
            v.z = FX32_CONST(120);
            r2 = FX32_CONST(100);
        }
    } else {
        v.x = 0;
        v.y = FX32_CONST(64);
        v.z = FX32_CONST(224);
        r3 = FX32_CONST(320);
        r2 = FX32_CONST(160);
    }
    SetAttackClsn(&v, r2, r3, DCC_PUNCH, DCC_PUNCH | DCC_KICK);
}

void daPly_c::SetFirstPunchAttackClsn() {
    Vector3 v;
    int r2, r3;
    if (IsVsMode()) {
        v.x = 0;
        v.y = FX32_CONST(10);
        v.z = FX32_CONST(80);
        r3 = FX32_CONST(110);
        r2 = FX32_CONST(90);
    } else if (mIsMega == 0) {
        v.x = 0;
        v.y = FX32_CONST(10);
        v.z = FX32_CONST(80);
        r2 = FX32_CONST(60);
        r3 = FX32_CONST(70);
        if (param1 == PLAYER_CHAR_WARIO) {
            v.z = FX32_CONST(110);
            r2 = FX32_CONST(90);
        }
    } else {
        v.x = 0;
        v.y = FX32_CONST(64);
        v.z = FX32_CONST(192);
        r3 = FX32_CONST(256);
        r2 = FX32_CONST(128);
    }
    SetAttackClsn(&v, r2, r3, DCC_PUNCH, DCC_PUNCH | DCC_KICK);
}

void daPly_c::SetPunchAttackClsn() {
    Vector3 v;
    int r2, r3;
    if (mIsMega == 0) {
        v.x = 0;
        v.y = FX32_CONST(10);
        v.z = FX32_CONST(60);
        r3 = FX32_CONST(70);
        r2 = FX32_CONST(40);
    } else {
        v.x = 0;
        v.y = FX32_CONST(64);
        v.z = FX32_CONST(192);
        r3 = FX32_CONST(256);
        r2 = FX32_CONST(128);
    }
    SetAttackClsn(&v, r2, r3, DCC_GRAB, 0);
}

void daPly_c::SetFireBreathAttackClsn() {
    Vector3 v;
    int r2, r3;
    if (this->mIsMega == 0) {
        if (this->mStateTimer & 1) {
            r3 = FX32_CONST(40);
            v.x = 0;
            v.y = FX32_CONST(40);
            v.z = FX32_CONST(135);
            r2 = FX32_CONST(60);
        } else {
            r3 = FX32_CONST(80);
            v.x = 0;
            v.y = FX32_CONST(40);
            v.z = FX32_CONST(270);
            r2 = FX32_CONST(80);
        }
    } else {
        r2 = FX32_CONST(128);
        if (this->mStateTimer & 1) {
            v.x = 0;
            v.y = FX32_CONST(128);
            v.z = FX32_CONST(192);
            r3 = FX32_CONST(128);
        } else {
            v.x = 0;
            v.y = FX32_CONST(128);
            v.z = FX32_CONST(448);
            r3 = FX32_CONST(256);
        }
    }
    this->SetAttackClsn(&v, r2, r3, DCC_FIRE, 0);
}

/* The attack collision's offset, reach and height. pos is a const Vector3 *: it
   goes straight to dCcAcPos_c::Init, whose ROM symbol mangles that
   parameter as RK7Vector3, a const Vector3 &. Eleven callers in this file each used to spell it void *. */
void daPly_c::SetAttackClsn(const Vector3 *pos, fx32 reach, fx32 height, u32 flags, u32 a6) {
    int megaFlag = mIsMega ? DCC_MEGA_CHARACTER : 0;
    mAttackClsn.Init(this, *pos, reach, height, flags | DCC_CHAR_MOVEMENT | megaFlag, a6);
}

int daPly_c::St_SlideKick_Main() {
    extern u16 gControllerInputsPressed[];
    PlaySlideSoundAndDust();
    if (mIsAirborne == 0) {
        mIsSlidingOnGround = 1;
        UpdateSliding(FX32_CONST(4));
        DeflectSlideOffWall();
    }

    if (mHorzSpeed == 0) {
        if (this->FinishedAnim() != 0) {
            if (this->IsAnim(PLAYER_ANIM_SLIDING_KICK) != 0) {
                this->SetAnim(PLAYER_ANIM_SLIDING_KICK_END, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
            } else {
                mPrevAngle.y = mAngle.y;
                mStateStep = 1;
                this->ChangeState(St_Crouch);
            }
        }
    } else {
        if (SnapToSlideGround() != 0) {
            if (mStateWork == 0) {
                if (mPrevVertSpeed < 0) {
                    u16 bit = mStateFlags & PLAYER_SF_ON_SLIPPERY_FLOOR;
                    if (bit == 0) {
                        int t = -mPrevVertSpeed;
                        if (t > FX32_CONST(20))
                            t = FX32_CONST(20);
                        mSpeed.y = t;
                        mStateWork = 1;
                    }
                }
            }

            {
                u16 r1 = gControllerInputs[gActivePlayerSlot].pressed;
                if ((r1 & PLAYER_INPUT_ATTACK) || (r1 & PLAYER_INPUT_JUMP)) {
                    if (mSlideType == 0) {
                        this->ChangeState(St_SlideKickRecover);
                    }
                }
            }
            mStateStep = 0;
        } else {
            mStateStep++;
            if (mStateStep > SLIDE_FALL_STEPS && mPos.y - mGroundY > FX32_CONST(100))
                this->ChangeState(St_Fall);
        }

        {
            dExtFrameCtrl_c &anim = *mModels.mBodyModels[GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0)];
            u32 w = anim.currFrame;
            if ((u16)(w >> 12) >= 4) { // the slide kick hits from frame 4 of its anim
                SetSlideKickAttackClsn();
                mAttackClsn.Clear();
                mAttackClsn.Update();
            }
        }
    }

    AdvanceAnims();
    mPrevVertSpeed = mSpeed.y;
    return 1;
}

int daPly_c::St_SlideKick_Init() {
    extern LevelRng sPlayerRng;
    Sound::PlayBank0(NCS_SE_PT_SIDE_JUMP_ROLL, mCamSpacePos);
    unsigned int r = RandomIntInternal(&sPlayerRng.value);
    Sound::PlayCharVoice(mCharacter, sSlideKickVoices[(r >> 4) & 1], mCamSpacePos);
    this->SetAnim(PLAYER_ANIM_SLIDING_KICK, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    int *yv = &mHorzSpeed;
    mSpeed.y = FX32_CONST(20);
    yv[0] += FX32_CONST(15);
    if (mHorzSpeed > FX32_CONST(40)) mHorzSpeed = FX32_CONST(40);
    mStateWork = 0;
    mIsSlidingOnGround = 0;
    mIsAirborne = 1;
    mLandSoundPlayed = 0;
    return 1;
}

int daPly_c::St_SweepKick_Main() {
    extern unsigned short gControllerInputsPressed[];
    if (gControllerInputs[gActivePlayerSlot].pressed & PLAYER_INPUT_JUMP)
        this->ChangeState(St_Jump);
    UpdatePunchKickAttack(PUNCH_KICK_ATTACK_SWEEP_KICK);
    if (this->FinishedAnim()) {
        mStateStep = 1;
        this->ChangeState(St_Crouch);
    }
    AdvanceAnims();
    return 1;
}

int daPly_c::St_SweepKick_Init() {
    this->SetAnim(PLAYER_ANIM_ROLL_KICK, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    mHorzSpeed = 0;
    mAttackClashed = 0;
    Sound::PlayCharVoice(mCharacter, NCS_SE_VO_KICK, mCamSpacePos);
    return 1;
}

#define ADDR(p) ((int *)(p))

void daPly_c::UpdateSlideSteering() {
    extern char gControllerInputsMag[];
    ApproachLinear(mHorzSpeed, 0, 0x599); // the horizontal speed falls by 0x599 a frame

    {
        int tblval = gControllerInputs[gActivePlayerSlot].mag;
        if (tblval != 0) {
            short diff = (short)(mDesiredAngleY - mPrevAngle.y);
            int idx2 = ((unsigned short)diff >> 4) * 2;
            int r1 = _ffix(0x48400000, (unsigned short)diff >> 4); // 0x48400000 is the float 196608.0, 48.0 in fx32
            int sinv = FX_SinCosTable_[idx2 + 1];
            int scaled = FX_MUL(sinv, FX32_CONST(1.5));
            int combined = FX_MUL(scaled, tblval);
            ApproachLinear(mHorzSpeed, r1, combined);

            {
                short *p94 = (short *)ADDR(&mPrevAngle.y);
                int cosv = FX_SinCosTable_[idx2];
                int tblval2 = gControllerInputs[gActivePlayerSlot].mag;
                int scaled2 = FX_MUL(cosv, FX32_CONST(0.125));
                int combined2 = FX_MUL(scaled2, tblval2);
                *p94 = (short)(*p94 + combined2);
            }
        }
    }

    {
        short cur = mPrevAngle.y;
        int ad = AngleDiff(cur, mAngle.y);
        short target = cur;
        if (ad >= DEG(90))
            target = (short)(mPrevAngle.y + DEG(180));
        ApproachAngle(&mAngle.y, target, 8, DEG(90), 0x10); // turn 1/8 of the gap, at most 90 degrees, at least 0x10 units
    }

    if (_fgr(_fflt(mHorzSpeed), 0x48400000) != 0) { // 0x48400000 is the float 196608.0: the speed passes 48.0 in fx32
        *ADDR(&mHorzSpeed) -= FX32_CONST(1.0);
    }

    if (_fls(_fflt(mHorzSpeed), -0x3e800000) != 0) { // -0x3e800000 is the bit pattern of the float -16.0: the raw speed is below -16
        *ADDR(&mHorzSpeed) += FX32_CONST(2);
    }
}

#undef ADDR

int daPly_c::St_ButtSlide_Main() {
    extern u16 gControllerInputsPressed[];
    switch (mStatePhase) {
    case 0:
        PlaySlideSoundAndDust();
        if (mIsAirborne == 0) {
            mIsSlidingOnGround = 1;
            UpdateSliding(FX32_CONST(4));
            DeflectSlideOffWall();
        }
        if (mHorzSpeed == 0) {
            if (mSlideType == 0) {
                mStatePhase = SLIDE_PHASE_STOPPED;
                mStateWork = 0;
                break;
            }
            (this->mSlideStoppedTimer)++;
            if (mSlideStoppedTimer >= SLIDE_STOPPED_FRAMES) {
                mStatePhase = SLIDE_PHASE_STOPPED;
                mStateWork = 0;
                break;
            }
        } else {
            mSlideStoppedTimer = 0;
        }
        if (SnapToSlideGround() != 0) {
            if ((gControllerInputs[gActivePlayerSlot].pressed & PLAYER_INPUT_JUMP) != 0 && mStateWaitTimer == 0) {
                mJumpComboStage = JUMP_COMBO_SINGLE;
                this->ChangeState(St_Jump);
                return 1;
            }
            mLoopingSoundHandle = Sound_KeepLoopingAtScaled(mLoopingSoundHandle, NCS_SEQARC_PLAYER, mGroundSoundType + NCS_SE_PL_SLIP_NOCODE,
                                                &mCamSpacePos, mHorzSpeed, 0);
        } else {
            mStateStep = 0;
            mStatePhase = 1;
            mStateWork = 0;
            if ((mStateArg | mSlideType) != 0)
                mSpeed.y = FX32_CONST(21);
            PlayJumpSound(0);
            mIsAirborne = 1;
            mLandSoundPlayed = 0;
            break;
        }
        TiltToFloor(0);
        TiltBodyButtSlide();
        break;
    case 1:
        mAngle.z = 0;
        mAngle.x = mAngle.z;
        if (mIsAirborne == 0) {
            if (mLandSoundPlayed == 0) {
                mLandSoundPlayed = 1;
                Sound::PlayBank0(mGroundSoundType + NCS_SE_PT_BOUND_NOCODE, mCamSpacePos);
            }
            if (mStateWork == 0 && mFloorNormal.y >= SLIDE_BOUNCE_MIN_NORMAL_Y) {
                mSpeed.y = -mPrevVertSpeed / 2;
                (this->mStateWork)++;
            } else {
                mStatePhase = 0;
                mSpeed.y = 0;
                break;
            }
        } else {
            UpdateSlideSteering();
        }
        (this->mStateStep)++;
        if (mStateStep > SLIDE_FALL_STEPS && mPos.y - mGroundY > FX32_CONST(500)) {
            this->ChangeState(St_Fall);
            return 1;
        }
        break;
    case SLIDE_PHASE_STOPPED:
        mAngle.z = 0;
        mAngle.x = mAngle.z;
        if (mStateWork == 0) {
            this->SetAnim(PLAYER_ANIM_SLIPED, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
            mPrevAngle.y = mAngle.y;
            mStateWork = 1;
        } else if (this->FinishedAnim() != 0) {
            this->ChangeState(St_Walk);
        }
        break;
    }

    mPrevVertSpeed = mSpeed.y;
    AdvanceAnims();
    mStateArg = mSlideType;
    return 1;
}

int daPly_c::St_ButtSlide_Init() {
    extern dCamera_c *gCamera;
    this->SetAnim(PLAYER_ANIM_SLIP, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    mStateStep = 0;
    if (mSlideType) {
        gCamera->SetSlideState(mPlayerNo);
    }
    mStatePhase = 0;
    mStateArg = mSlideType;
    mStateWaitTimer = BUTT_SLIDE_WAIT_FRAMES;
    mIsSlidingOnGround = 0;
    return 1;
}

void daPly_c::TiltBodyButtSlide() {
    s16 spineRotY = 0, spineRotZ = 0;
    s16 stickX, stickY;

    if (mHorzSpeed != 0) {
        stickX = gControllerInputs[gActivePlayerSlot].nx;
        stickY = gControllerInputs[gActivePlayerSlot].ny;
        spineRotY = (s16)FX_MUL(stickX, DEG(15));
        spineRotZ = (s16)FX_MUL(-stickY, DEG(30));
    }

    if (AngleDiff(mAngle.y, mPrevAngle.y) >= DEG(90)) {
        spineRotY = (s16)(-spineRotY);
        spineRotZ = (s16)(-spineRotZ);
    }

    ApproachAngle(&mSpineRot[1], spineRotY, 8, DEG(2.8125), 0x20); // turn 1/8 of the gap, at most 2.8125 degrees, at least 0x20 units
    ApproachAngle(&mSpineRot[2], spineRotZ, 8, DEG(2.8125), 0x20); // turn 1/8 of the gap, at most 2.8125 degrees, at least 0x20 units
}

int daPly_c::St_StomachSlide_Main() {
    extern u16 gControllerInputsPressed[];
    /* Raw on purpose: gDebugSettings (untyped arm9 .bss, 8 TUs) has no recovered layout. */
    extern u8 gDebugSettings;
    dActor_c *light0 = mHeldObj;
    if (light0 != 0) {
        u32 *p = &light0->mFlags;
        *p |= ACTOR_FLAG_CARRIED;
    }

    switch (mStatePhase) {
    case 0:
        PlaySlideSoundAndDust();
        if (mIsAirborne == 0) {
            mIsSlidingOnGround = 1;
            if (this->IsState(St_Dive) && mHeldObj != 0) {
                mHorzSpeed = 0;
            } else {
                {
                    u32 arg = FX32_CONST(4);
                    if (mSlideType == 0)
                        arg = FX32_CONST(8);
                    UpdateSliding(arg);
                }
                DeflectSlideOffWall();
                if (this->IsState(St_Dive) && (u16)(mStateFlags & PLAYER_SF_ON_SLIPPERY_FLOOR)) {
                    BeginSliding(SLIDE_STOMACH);
                }
            }
        }
        if (mHorzSpeed == 0) {
            if (mSlideType == 0) {
                mStateStep = 0;
                mStatePhase = SLIDE_PHASE_STOPPED;
                break;
            }
            {
                {
                    u8 *p = &mSlideStoppedTimer;
                    *p = (u8)(*p + 1);
                }
            }
            if (mSlideStoppedTimer >= SLIDE_STOPPED_FRAMES) {
                mStateStep = 0;
                mStatePhase = SLIDE_PHASE_STOPPED;
                break;
            }
        } else {
            mSlideStoppedTimer = 0;
        }

        if (SnapToSlideGround()) {
            if (TryEnterBigFallLanding()) {
                return 1;
            }
            if (this->IsAnim(PLAYER_ANIM_SLDCT) && this->FinishedAnim()) {
                this->SetAnim(PLAYER_ANIM_SLPBK, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
            }
            {
                u16 flags = gControllerInputs[gActivePlayerSlot].pressed;
                if ((flags & PLAYER_INPUT_ATTACK) || (flags & PLAYER_INPUT_JUMP)) {
                    if (!(u16)(mStateFlags & PLAYER_SF_ON_SLIPPERY_FLOOR)) {
                        this->ChangeState(St_SlideKickRecover);
                    }
                }
            }
            TiltToFloor(0);
        } else {
            if (this->IsState(St_StomachSlide)) {
                mStatePhase = 1;
                mStateStep = 0;
                if (*(int*)((char*)&gDebugSettings + DEBUG_SETTING_SLOPE_PUSH) != 0) {
                    if ((mStateArg | mSlideType) != 0) {
                        mSpeed.y = FX32_CONST(21);
                    }
                }
                PlayJumpSound(0);
                this->SetAnim(PLAYER_ANIM_LAND, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
            }
        }
        SetStomachSlideAttackClsn();
        mAttackClsn.Clear();
        mAttackClsn.Update();
        break;

    case 1:
        SetStomachSlideAttackClsn();
        mAttackClsn.Clear();
        mAttackClsn.Update();
        if (mIsAirborne == 0) {
            mStatePhase = 0;
            mSpeed.y = 0;
            mStateStep = 0;
            this->SetAnim(PLAYER_ANIM_SLPBK, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
            break;
        }
        UpdateSlideSteering();
        {
            u8 *p = &mStateStep;
            *p = (u8)(*p + 1);
        }
        if (mStateStep <= SLIDE_FALL_STEPS)
            break;
        if (mPos.y - mGroundY <= FX32_CONST(500))
            break;
        this->ChangeState(St_Fall);
        return 1;

    case SLIDE_PHASE_STOPPED:
        mAngle.z = 0;
        mAngle.x = mAngle.z;
        if (mStateStep == 0) {
            dActor_c *light = mHeldObj;
            if (IsHoldingObject(this)) {
                u32 animId = PLAYER_ANIM_CARRY_LOST;
                if (IsFlagSet(light, ACTOR_FLAG_CARRY_HIGH)) {
                    animId = PLAYER_ANIM_N_CARRY_LOST;
                    if (param1 == PLAYER_CHAR_WARIO) {
                        if (IsActorID(light, daPly_ACTOR_BOMBHEI)) {
                            animId = PLAYER_ANIM_CARRY_LOST;
                        }
                    }
                }
                this->SetAnim(animId, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
            } else {
                this->SetAnim(PLAYER_ANIM_LOST, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
            }
            mPrevAngle.y = mAngle.y;
            {
                u8 *p = &mStateStep;
                *p = (u8)(*p + 1);
            }
            break;
        }
        if (this->FinishedAnim()) {
            if (TryEnterCrazedCrateState(mHeldObj)) {
                return 1;
            }
            this->ChangeState(St_Walk);
        }
        break;
    }

    if (mIsAirborne != 0) {
        s16 v = cstd::atan2(mHorzSpeed >> 8, mSpeed.y >> 8) - DEG(90);
        if (v < 0) v = 0;
        if (v >= 0x2aaa) v = 0x2aaa; // pitch limit 0x2aaa, just under 60 degrees
        ApproachLinear2(mAngle.x, v, DEG(2.8125));
    }
    AdvanceAnims();
    mStateArg = mSlideType;
    return 1;
}

int daPly_c::St_StomachSlide_Init() {
    extern dCamera_c *gCamera;
    this->SetAnim(PLAYER_ANIM_SLDCT, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    mStateStep = 0;
    if (mSlideType) {
        gCamera->SetSlideState(mPlayerNo);
    }
    mStateWork = 0;
    mStatePhase = 0;
    mSlideStoppedTimer = 0;
    mStateArg = mSlideType;
    mIsSlidingOnGround = 0;
    return 1;
}

int daPly_c::St_Dive_Init() {
    extern LevelRng sPlayerRng;
    Sound::PlayBank0(NCS_SE_PT_SIDE_JUMP_ROLL, mCamSpacePos);
    unsigned int r = RandomIntInternal(&sPlayerRng.value);
    Sound::PlayCharVoice(mCharacter, sDiveVoices[(r >> 4) & 1], mCamSpacePos);
    this->SetAnim(PLAYER_ANIM_SLDCT, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    mStateStep = 0;
    int *yv = &mHorzSpeed;
    mSpeed.y = FX32_CONST(30);
    yv[0] += FX32_CONST(15);
    if (mHorzSpeed > FX32_CONST(40)) mHorzSpeed = FX32_CONST(40);
    mIsAirborne = 1;
    mLandSoundPlayed = 0;
    mStateWork = 0;
    mStatePhase = 0;
    mSlideStoppedTimer = 0;
    mIsSlidingOnGround = 0;
    mStateArg = mSlideType;
    return 1;
}

extern "C" {
extern daPly_c::State St_Dive;
}

int daPly_c::IsDiving() {

    return this->IsState(St_Dive) != 0;
}

int daPly_c::LostGrabbedObject() {
    return ((this))->IsAnim(PLAYER_ANIM_CARRY_LOST) || ((this))->IsAnim(PLAYER_ANIM_N_CARRY_LOST);
}

int daPly_c::IsFrontSliding() {
    return ((this))->IsAnim(PLAYER_ANIM_SLPBK) || ((this))->IsAnim(PLAYER_ANIM_SLDCT);
}

int daPly_c::DeflectSlideOffWall() {
    int atan;

    if (!(mClsnFlags & PLAYER_CLSN_WALL))
        return 0;

    atan = cstd::atan2(mWallNormal.x, mWallNormal.z);
    if (AngleDiff(atan, mPrevAngle.y) < DEG(135))
        return 0;

    if (FloorIsSlippery() != 0) {
        mHorzSpeed = FX_MUL(mHorzSpeed, FX32_CONST(0.9));
        if (mHorzSpeed < FX32_CONST(4))
            mHorzSpeed = FX32_CONST(4);
        mPrevAngle.y = atan - (s16)(mPrevAngle.y - atan) + DEG(180);
    }
    return 0;
}

int daPly_c::St_PunchKick_Main() {
    extern u16 gControllerInputsPressed[];
    extern s16 gControllerInputsMag[];
    u16 st = mStateTimer;

    if (st != 0) {
        if (st == 1) {
            StartPunchKickStep();
        }
    } else {
        if (mPunchKickCooldown == 0) {
            u8 idx = gActivePlayerSlot;
            u16 flags = gControllerInputs[idx].pressed;
            if ((flags & PLAYER_INPUT_ATTACK) != 0 && mPunchKickStep < PUNCH_KICK_STEP_KICK) {
                mPunchKickStep++;
                this->St_PunchKick_Init();
                return 1;
            }
        }

        UpdatePunchKickAttack(mPunchKickStep);

        if (mIsAirborne == 0) {
            if (mPunchKickStep == PUNCH_KICK_STEP_KICK && mStatePhase == 0) {
                mStatePhase = 1;
                if (CheckFallDamage() != 0)
                    return 1;
            }

            ApproachLinear(mHorzSpeed, 0, FX32_CONST(0.5));
            PlayLandingSoundOnce();

            if (ShouldBeginSliding() != 0) {
                BeginSliding(SLIDE_BY_FACING);
                return 1;
            }

            if (this->FinishedAnim() || mPunchKickStep == PUNCH_KICK_STEP_KICK) {
                this->ChangeState(St_Walk);
                mPunchKickCooldown = PUNCH_KICK_COOLDOWN_FRAMES;

                if (mPunchKickStep != PUNCH_KICK_STEP_KICK)
                    mHorzSpeed = 0;

                if (mPrevAngle.y != mAngle.y) {
                    mHorzSpeed = 0;
                    mPrevAngle.y = mAngle.y;
                }

                {
                    u8 idx2 = gActivePlayerSlot;
                    s16 val = gControllerInputs[idx2].mag;
                    if (val == 0 && mPunchKickStep == PUNCH_KICK_STEP_KICK) {
                        this->SetAnim(PLAYER_ANIM_JMPED, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
                        mPrevAngle.y = mAngle.y;
                        mHorzSpeed = 0;
                    }
                }

                if (mPunchKickStep == PUNCH_KICK_STEP_KICK && mIsInShallowWater == 0)
                    SpawnMegaLandingPuff();
            }
        }
    }

    AdvanceAnims();
    return 1;
}

/* St_PunchKick_Main: starts the current step mPunchKickStep (a held 0x2 button forces the kick,
 * step 2): anim sPunchKickAnims[step] from frame 0, the step's cooldown, the kick's hop
 * (speed.y 0x20000 airborne or button held, else 0xc000), a voice and a swing sound (0xd5 for
 * Mega, 7 for punches, 8 for the kick). */
void daPly_c::StartPunchKickStep() {
    extern u16 gControllerInputsHeld[];
    extern LevelRng sPlayerRng;
    int model;
    u32 r;
    int idx;
    if (gControllerInputs[gActivePlayerSlot].held & PLAYER_INPUT_JUMP) {
        mPunchKickStep = PUNCH_KICK_STEP_KICK;
    }
    SetAnim(sPunchKickAnims[mPunchKickStep], PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    model = GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0);
    dExtFrameCtrl_c *ctrl = &(dExtFrameCtrl_c &)*mModels.mBodyModels[model];
    if ((this && this) && this) {
    }
    ctrl->currFrame = 0;
    mPunchKickCooldown = sPunchKickCooldowns[mPunchKickStep];
    if ((mPunchKickStep) == PUNCH_KICK_STEP_KICK) {
        if (((gControllerInputs[gActivePlayerSlot].held & PLAYER_INPUT_JUMP) != 0) || ((mIsAirborne) != 0)) {
            mSpeed.y = FX32_CONST(32);
            mVertAccel = -FX32_CONST(4);
        } else {
            mSpeed.y = FX32_CONST(12);
            mVertAccel = -FX32_CONST(1.5);
        }
        mIsAirborne = 1;
        mLandSoundPlayed = 0;
    }
    idx = mPunchKickStep;
    if (idx != PUNCH_KICK_STEP_KICK) {
        r = RandomIntInternal(&sPlayerRng.value);
        idx = (idx + (r >> 4)) & 1;
    }
    Sound::PlayCharVoice(mCharacter, sPunchKickVoices[idx], mCamSpacePos);
    if ((mIsMega) != 0) {
        Sound::PlayBank0(NCS_SE_PT_BIG_PUNCHKICK, mCamSpacePos);
        return;
    }
    if ((mPunchKickStep) != PUNCH_KICK_STEP_KICK) {
        Sound::PlayBank0(NCS_SE_PT_PUNCH_SWING, mCamSpacePos);
    } else {
        Sound::PlayBank0(NCS_SE_PT_KICK_SWING, mCamSpacePos);
    }
}

int daPly_c::St_PunchKick_Init() {
    mPeakY = mPos.y;
    mAttackClashed = 0;
    mStateTimer = PUNCH_KICK_INIT_TIMER_FRAMES;
    mStatePhase = 0;
    if (mPunchKickStep == PUNCH_KICK_STEP_KICK || this->IsCollectingCap())
        return 1;
    if (mIsMega == 0) {
        SetPunchAttackClsn();
        mAttackClsn.Clear();
        mAttackClsn.Update();
    } else {
        mAttackClsn.Clear();
    }
  return 1;
}

int daPly_c::TryEnterDizzyStarsState() {
    if (mIsAirborne)
        return 0;
    if (IsVulnerable() == 0)
        return 0;
    if (mIsMetal)
        return 0;
    if (mdCcAcPos_c.otherOwner == 0)
        return 0;
    if (mdCcAcPos_c.hitFlags & DCC_STUN_HIT) {
        return ChangeState(St_DizzyStars) != 0;
    }
    return 0;
}

/* In the ground pound's falling and impact phase (St_GroundPound_Main's
 * mStateStep 0), not the spin-up or the recovery. */
int daPly_c::IsGroundPounding() {
    if (!IsState(St_GroundPound))
        return 0;
    if (mStateStep == 0)
        return 1;
    return 0;
}

void daPly_c::FallOffClimb() {
    ChangeState(St_Fall);
}

/* St_GroundPound_Main, VS only: every other player on a climb (mClimbClsn set) within 0x12c000
 * horizontally of the pound is dropped into St_Fall. */
void daPly_c::KnockOffClimbingPlayers() {
    int i;
    Vector3 v;
    if (!IsVsMode())
        return;
    for (i = 0; i < gNumPlayers; i++) {
        daPly_c *player = gPlayers[i];
        int *p;
        if (player == 0)
            continue;
        if (player->mClimbClsn == 0)
            continue;
        p = &player->mPos.x;
        v.x = p[0];
        v.y = p[1];
        v.z = p[2];
        v.y = mPos.y;
        if (Vec3_Dist(&mPos, &v) >= FX32_CONST(300))
            continue;
        player->FallOffClimb();
    }
}

/* Leaving the ground pound clears bit 0x20 of the body collider flags. */
int daPly_c::St_GroundPound_Cleanup() {
    mdCcAcPos_c.flags &= ~DCC_GROUND_POUND;
    return 1;
}

/* Ground pound, per frame. mStateStep is read SIGNED and acts as a three-way
 * selector: positive counts down the spin-up animations, 0 is the falling and
 * impact phase, and negative (0xff, set on impact) is the recovery. The impact
 * branch picks one of three particle sets by cap state and character, shakes
 * the camera, and skips the upper particles in shallow water.
 */

int daPly_c::St_GroundPound_Main() {
    extern dCamera_c *gCamera;
    extern char gControllerInputsMag[];
    s8 timer = mStateStep;
    if (timer > 0) {
        mSpeed.y = 0;
        if (mStateStep == GROUND_POUND_STEP_START)
            mSpeed.y = FX32_CONST(10);
        if (FinishedAnim() != 0) {
            mStateStep -= 1;
            if (mStateStep != 0) {
                u32 anim = PLAYER_ANIM_HIPAT;
                if (mIsMega != 0) anim = PLAYER_ANIM_SU_HIPAT;
                this->SetAnim(anim, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
            } else {
                u32 anim = PLAYER_ANIM_HIPED;
                if (mIsMega != 0) anim = PLAYER_ANIM_SU_HIPED;
                this->SetAnim(anim, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
                mSpeed.y = -FX32_CONST(50);
                Sound::PlayCharVoice(mCharacter, NCS_SE_VO_HIP_ATK, mCamSpacePos);
                mPeakY = mPos.y;
            }
        }
    } else if (timer == 0) {
        u16 st;
        ((BgChEvt *)&mMeshClsn)->NotifyFloorGroundPounded(this);
        st = mStateTimer;
        if (st != 0) {
            if (st == 1) {
                PlayLandingSoundOnce();
                this->SetAnim(PLAYER_ANIM_SLIPED, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
                mStateStep = 0xff; // the byte form of -1: the landing step
                *&mdCcAcPos_c.flags &= ~DCC_GROUND_POUND;
            }
            {
                u16 f = mStateFlags & PLAYER_SF_ON_SLIPPERY_FLOOR;
                if (f != 0) {
                    BeginSliding(1);
                    return 1;
                }
            }
        } else {
            if (mIsAirborne == 0) {
                if (CheckFallDamage() == FALL_CHECK_BIG_LANDING)
                    return 1;
                KnockOffClimbingPlayers();
                if (mIsMega != 0) {
                    Sound::PlayBank0(NCS_SE_PT_BIG_HIPATTACK, mCamSpacePos);
                } else {
                    Sound::PlayBank0((u32)mGroundSoundType + NCS_SE_PT_HIPATTACK_NOCODE, mCamSpacePos);
                }
                {
                    Vector3 v;
                    int x = mPos.x;
                    v.x = x;
                    v.y = mPos.y;
                    int z = mPos.z;
                    v.z = z;
                    if (mIsMega != 0) {
                        int yy = mPos.y + FX32_CONST(20);
                        v.y = yy;
                        Particle::System::NewSimple(kPtclMegaGroundPoundA, x, yy, z);
                        Particle::System::NewSimple(kPtclMegaGroundPoundB, v.x, v.y, v.z);
                        if (mIsInShallowWater == 0) {
                            Particle::System::NewSimple(kPtclMegaGroundPoundDryA, v.x, v.y, v.z);
                            int y2 = mPos.y + FX32_CONST(60);
                            int xx = v.x;
                            int zz = v.z;
                            v.y = y2;
                            Particle::System::NewSimple(kPtclMegaGroundPoundDryB, xx, y2, zz);
                        }
                    } else if (param1 != PLAYER_CHAR_WARIO) {
                        int yy = mPos.y + FX32_CONST(10);
                        v.y = yy;
                        Particle::System::NewSimple(kPtclGroundPound, x, yy, z);
                        if (mIsInShallowWater == 0) {
                            int y2 = mPos.y + FX32_CONST(60);
                            int xx = v.x;
                            int zz = v.z;
                            v.y = y2;
                            Particle::System::NewSimple(kPtclGroundPoundDryA, xx, y2, zz);
                            Particle::System::NewSimple(kPtclGroundPoundDryB, v.x, v.y, v.z);
                        }
                    } else {
                        int yy = mPos.y + FX32_CONST(10);
                        v.y = yy;
                        Particle::System::NewSimple(kPtclWarioGroundPoundA, x, yy, z);
                        Particle::System::NewSimple(kPtclWarioGroundPoundB, v.x, v.y, v.z);
                        if (mIsInShallowWater == 0) {
                            int y2 = mPos.y + FX32_CONST(50);
                            int xx = v.x;
                            int zz = v.z;
                            v.y = y2;
                            Particle::System::NewSimple(kPtclWarioGroundPoundDryA, xx, y2, zz);
                            Particle::System::NewSimple(kPtclWarioGroundPoundDryB, v.x, v.y, v.z);
                        }
                    }
                }
                gCamera->ShakeFromPoint(&mPos, FX32_CONST(1400));
                mStateTimer = GROUND_POUND_LAND_TIMER_FRAMES;
            } else {
                SetGroundPoundAttackClsn();
                mAttackClsn.Clear();
                mAttackClsn.Update();
            }
        }
    } else {
        if (gControllerInputs[gActivePlayerSlot].mag != 0 || FinishedAnim() != 0) {
            this->ChangeState(St_Walk);
            return 1;
        }
        CheckGroundCancels(1);
    }
    AdvanceAnims();
    return 1;
}

int daPly_c::St_GroundPound_Init() {
  unsigned int anim;
  ReleaseHeldActor();
  mJumpComboStage = JUMP_COMBO_SINGLE;
  mSpeed.y = 0;
  mHorzSpeed = 0;
  mPrevAngle.y = mAngle.y;
  anim=PLAYER_ANIM_HIPSR;
  if (mIsMega)
      anim = PLAYER_ANIM_SU_HIPSR;
  this->SetAnim(anim, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
  mStateStep = GROUND_POUND_STEP_START;
  Sound::PlayBank0(NCS_SE_PT_ROLL, mCamSpacePos);
  mdCcAcPos_c.flags |= DCC_GROUND_POUND;
  return 1;
}

int daPly_c::BeginAttack() {
    extern char gControllerInputsHeld[];
    if (IsHoldingObject(this)) {
        ChangeState(St_Throw);
        return 1;
    }
    if (param1 == PLAYER_CHAR_YOSHI && mIsMega == 0) {
        ChangeState(St_YoshiPower);
        return 1;
    }
    if (!(gControllerInputs[gActivePlayerSlot].held & PLAYER_INPUT_JUMP) && mIsMega == 0 &&
        (mHorzSpeed >= ScaleByCharFactor(FX32_CONST(32)) || IsState(St_SideFlip) ||
         (IsState(St_Jump) && mJumpComboStage == JUMP_COMBO_TRIPLE))) {
        if (mHorzSpeed < ScaleByCharFactor(FX32_CONST(36)))
            mHorzSpeed = ScaleByCharFactor(FX32_CONST(36));
        return ChangeState(St_Dive);
    }

    if (mIsAirborne != 0)
        mPunchKickStep = PUNCH_KICK_STEP_KICK;
    else
        mPunchKickStep = PUNCH_KICK_STEP_PUNCH;
    return ChangeState(St_PunchKick);
}

/* Being carried up a tornado. The player orbits mAttachedActor: the horizontal
 * offset is rotated by an ever-increasing mAngleYSpeed while mAttachOffsetY
 * climbs at mSpeed.y. Leaving happens at the tornado's own height limit
 * (a field of the tornado actor) or on a collision bit. A dBgCh_Gnd from 0x64000 above the
 * candidate position decides whether the player is placed there or clamped to
 * mGroundY.
 */
int daPly_c::St_TornadoSpin_Main() {
    Vector3 pos;
    Vector3 clsnPos;
    int dx = mPos.x - mAttachedActor->mPos.x;
    int dz = mPos.z - mAttachedActor->mPos.z;
    int sx = FX_MUL(dx, FX32_CONST(0.95));
    int sz = FX_MUL(dz, FX32_CONST(0.95));
    int spd = mSpeed.y;
    if (spd < 0) {
        mSpeed.y = FX32_ONE;
    } else if (spd < FX32_CONST(60)) {
        mSpeed.y += FX32_ONE;
    }
    mAttachOffsetY += mSpeed.y;
    if (mAttachOffsetY < 0)
        mAttachOffsetY = 0;
    /* The attached actor is the tornado: EnterTornado, the only way
       into this state, is called only by daTor_c with itself. */
    if (mAttachOffsetY > ((daTor_c *)mAttachedActor)->mdCcAc_c.height || (mClsnFlags & PLAYER_CLSN_CEILING) != 0) {
        mStatePhase = 0;
        this->ChangeState(St_Spin);
        if (mSpeed.y < FX32_CONST(20))
            mSpeed.y = FX32_CONST(20);
        return 1;
    }
    if (mAngleYSpeed < DEG(67.5))
        mAngleYSpeed += DEG(1.40625);
    mAngle.y += mAngleYSpeed;
    {
        int v = mAngleYSpeed;
        if (v >= FX32_CONST(1)) v = FX32_CONST(1);
        {
            int k = (u16)v >> 4;
            int sinv = FX_SinCosTable_[k * 2 + 1];
            int cosv = FX_SinCosTable_[k * 2];
            pos.x = FX_MUL(sz, cosv) + (mAttachedActor->mPos.x + FX_MUL(sx, sinv));
            pos.z = FX_MUL(sz, sinv) + (mAttachedActor->mPos.z - FX_MUL(sx, cosv));
            pos.y = mAttachOffsetY + mAttachedActor->mPos.y;
        }
    }
    dBgCh_Gnd rc;
    clsnPos = pos;
    clsnPos.y += FX32_CONST(100);
    rc.SetObjAndPos(clsnPos, this);
    if (rc.DetectClsn() != 0) {
        mPos.x = pos.x;
        mPos.y = pos.y;
        mPos.z = pos.z;
    } else {
        if (mPos.y >= mGroundY)
            mPos.y = pos.y;
        else
            mPos.y = mGroundY;
    }
    AdvanceAnims();
    return 1;
}

int daPly_c::St_TornadoSpin_Init() {
    extern dCamera_c *gCamera;
    ReleaseHeldActor();
    this->SetAnim(PLAYER_ANIM_SPIN_JUMP, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
    mSpeed.y = 0;
    mVertAccel = 0;
    mIsAirborne = 1;
    mLandSoundPlayed = 0;
    gCamera->SetCarriedState(mPlayerNo);
    mAttachOffsetY = mPos.y - mAttachedActor->mPos.y;
    Sound::PlayCharVoice(mCharacter, NCS_SE_VO_TATSUMAKI, mCamSpacePos);
    return 1;
}

int daPly_c::IsTornadoSpinning() {
    return this->IsState(St_TornadoSpin);
}

/* Caught by a tornado: unless under no-control, already spinning in one or in
 * the crazed-crate state, attach to it and enter St_TornadoSpin. */
int daPly_c::EnterTornado(dActor_c *tornado) {
    if (mIsNoControl != 0 || IsState(St_TornadoSpin) || IsState(St_CrazedCrate))
        return 0;
    mAttachedActor = tornado;
    ChangeState(St_TornadoSpin);
    return 1;
}

int daPly_c::St_Balloon_Cleanup() {
    EndBalloon();
    return 1;
}

/* Spring step of St_Balloon_Main's sway: r2 is the angular speed and r1 the angle; the speed is
 * damped by 0x20 beyond +-0x100, pulled back by 0x10 against the angle's sign, then added to the
 * angle. Called for the z roll with mAngleYSpeed and the x pitch with mAngleXSpeed. */
void daPly_c::UpdateBalloonWobble(short *r1, short *r2) {
    if (*r2 >= BALLOON_WOBBLE_LIMIT)
        *r2 -= BALLOON_WOBBLE_DAMP;
    if (*r2 <= -BALLOON_WOBBLE_LIMIT)
        *r2 += BALLOON_WOBBLE_DAMP;
    if (*r1 < 0)
        *r2 += BALLOON_WOBBLE_PULL;
    else
        *r2 -= BALLOON_WOBBLE_PULL;
    *r1 = *r1 + *r2;
}

/* Balloon bounce sound: St_Balloon_Main calls it on a bounce; unless the mStateArg cooldown
 * (which St_Balloon_Main counts down) is still running it plays sound 0xbd at mCamSpacePos and
 * arms a 0x1e frame cooldown. */
void daPly_c::PlayBalloonBounceSound() {
    if (mStateArg)
        return;
    Sound::PlayBank0(NCS_SE_PT_BALOON_BOUND, mCamSpacePos);
    mStateArg = BALLOON_BOUNCE_SOUND_FRAMES;
}

/* Balloon (wing-cap style) flight, per frame. Bails out to one of two states
 * when the balloon timer runs out or the global flag says so; otherwise the
 * A-button bit adds lift in one of two bands, a collision bit bounces the
 * player off a wall by reflecting mPrevAngle.y, and the pitch/roll pair is
 * driven from the turn rate.
 */
/* local extern: the call passes an untyped this, so it cannot use the header method. */

s32 daPly_c::St_Balloon_Main() {
    extern s16 gControllerInputsPressed[];
    extern s16 gControllerInputsMag[];
    if (mStateArg != 0) {
        mStateArg--;
    }
    mPeakY = mPos.y;
    mVertAccel = 0;
    mTerminalVelocity = -FX32_CONST(12);
    ApproachLinear(mSpeed.y, -FX32_CONST(6), FX32_CONST(0.5));

    if (mBalloonTimer == 0) {
        EndBalloon();
        this->ChangeState(St_Fall);
        return 1;
    }

    u16 flags = gControllerInputs[gActivePlayerSlot].pressed;
    if (flags & PLAYER_INPUT_CROUCH) {
        EndBalloon();
        this->ChangeState(St_GroundPound);
        return 1;
    }

    if ((flags & PLAYER_INPUT_JUMP) && mStateWaitTimer == 0) {
        if (mStateTimer == 0) {
            mSpeed.y += FX32_CONST(12);
            if (mSpeed.y < FX32_CONST(12))
                mSpeed.y = FX32_CONST(12);
            if (mSpeed.y > FX32_CONST(16))
                mSpeed.y = FX32_CONST(16);
        } else {
            mSpeed.y += FX32_CONST(6);
            if (mSpeed.y < FX32_CONST(6))
                mSpeed.y = FX32_CONST(6);
            if (mSpeed.y > FX32_CONST(12))
                mSpeed.y = FX32_CONST(12);
        }
        Sound::PlayBank0(NCS_SE_PT_BALOON_JUMP, mCamSpacePos);
        mStateTimer = BALLOON_JUMP_TIMER_FRAMES;
    }

    if (mClsnFlags & PLAYER_CLSN_WALL) {
        s16 ang = cstd::atan2(mWallNormal.x, mWallNormal.z);
        s16 diff = AngleDiff(ang, mPrevAngle.y);
        if (diff > DEG(90)) {
            this->PlayBalloonBounceSound();
            mPrevAngle.y = (s16)((ang * 2 + DEG(180)) - mPrevAngle.y);
            mHorzSpeed = FX_MUL(mHorzSpeed, FX32_CONST(1.25));
            if (mHorzSpeed > FX32_CONST(20))
                mHorzSpeed = FX32_CONST(20);
            if (mHorzSpeed < FX32_CONST(4))
                mHorzSpeed = FX32_CONST(4);
            s32 idx = ((u16)diff >> 4) * 2;
            s16 t0 = FX_SinCosTable_[idx + 1];
            s32 v1 = FX_MUL(mHorzSpeed, t0);
            s32 v = FX_MUL(v1, FX32_CONST(0.0390625));
            s16 t1 = FX_SinCosTable_[idx];
            mAngleYSpeed = (s16)FX_MUL(t1, v);
            mAngleXSpeed = (s16)FX_MUL(t0, v);
        }
    }

    u8 mode = mClsnFlags;
    if (mode & 1) {
        s32 g = mPrevVertSpeed;
        if (g < 0) {
            mSpeed.y = -FX_MUL(g, FX32_CONST(2.5));
            this->PlayBalloonBounceSound();
        }
    } else if (mode & 4) { // mClsnFlags bit 2
        s32 g = mPrevVertSpeed;
        if (g > 0) {
            mSpeed.y = -(s32)((((long long)g << 14) + 0x800) >> 12); // bounces back at four times the incoming speed, rounded
            mStateWaitTimer = BALLOON_BOUNCE_WAIT_FRAMES;
            this->PlayBalloonBounceSound();
        }
    }

    if (mSpeed.y >= FX32_CONST(10))
        mSpeed.y = FX32_CONST(10);

    s32 r4 = 0;
    if (gControllerInputs[gActivePlayerSlot].mag != 0) {
        ApproachAngle(&mPrevAngle.y, mDesiredAngleY, 0x20, DEG(45), 0x10); // turn 1/32 of the gap, at most 45 degrees, at least 0x10 units
        r4 = FX32_CONST(16);
    }
    ApproachLinear2(mAngle.y, mPrevAngle.y, DEG(2.8125));
    ApproachLinear(mHorzSpeed, ScaleByStickMag(r4, 0), FX32_CONST(0.0625));
    UpdateBalloonWobble(&mAngle.z, &mAngleYSpeed);
    UpdateBalloonWobble(&mAngle.x, &mAngleXSpeed);
    mPrevVertSpeed = mSpeed.y;
    mModels.mAnmModel1.Advance();
    return 1;
}

int daPly_c::St_Balloon_Init() {
    extern dCamera_c *gCamera;
    extern int gBMarioStartAnimationFile[];
    ReleaseHeldActor();
    mIsInAirState = 1;
    mIsFallScreaming = 0;
    if (mSpeed.y >= FX32_CONST(16))
        mSpeed.y = FX32_CONST(16);
    if (mSpeed.y <= -FX32_CONST(16))
        mSpeed.y = -FX32_CONST(16);
    mHorzSpeed = 0;
    mModelOffsetY = FX32_CONST(100);
    gCamera->SetFloatState(mPlayerNo);
    mAngleYSpeed = 0x100; // initial wobble speed
    mAngleXSpeed = 0x100; // initial wobble speed
    mPrevVertSpeed = mSpeed.y;
    mModels.mAnmModel1.SetAnim((BCA_File *)((void *)gBMarioStartAnimationFile[1]), PLAYER_ANIM_FLAG_ONCE,
                               FX32_ONE, 0);
    mModels.mAnmModel1.currFrame = 0;
    return 1;
}

// local extern: this file's local Vector3/fx32 shadow the shared headers, so it cannot include daPly_c.h and use the member

void daPly_c::EndBalloon() {
    mBalloonTimer = 0;
    if (mIsBalloon != 1)
        return;
    mIsBalloon = 0;
    mOpacity = PLAYER_OPACITY_MAX;
    EndPowerupMusic(NCS_BGM_BALLOON);
    Vector3 v;
    v.x = mPos.x;
    v.y = mPos.y;
    v.z = mPos.z;
    v.y = mPos.y + FX32_CONST(80);
    Particle::System::NewSimple(kPtclBalloonPowerA, v.x, v.y, v.z);
    Particle::System::NewSimple(kPtclBalloonPowerB, v.x, v.y, v.z);
    Sound::PlayBank0(NCS_SE_PT_BALOON_RET, mCamSpacePos);
}

void daPly_c::InitBalloonMario() {
    Vector3 v;

    if (mIsBalloon != 0) return;

    EndAllPowerups();
    mIsBalloon = 1;
    mBalloonTimer = POWERUP_DURATION;
    this->ChangeState(St_Balloon);
    StartPowerupMusic(NCS_BGM_BALLOON);
    StartEvent(PLAYER_EVENT_BALLOON);

    v.x = mPos.x;
    v.y = mPos.y;
    v.z = mPos.z;
    v.y = mPos.y + FX32_CONST(80);
    Particle::System::NewSimple(kPtclBalloonPowerA, v.x, v.y, v.z);
    Particle::System::NewSimple(kPtclBalloonPowerB, v.x, v.y, v.z);

    Sound::PlayBank0(NCS_SE_PT_BALOON_CHG, mCamSpacePos);
}

int daPly_c::St_WindCarry_Main() {

    if (mIsAirborne == 0) {
        this->PlayLandingSoundOnce();
        this->ChangeState(St_Dive);
        this->SetAnim(PLAYER_ANIM_SLPBK, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
        mSpeed.y = 0;
        return 1;
    }

    UpdateAirMovement(FX32_CONST(1.5), FX32_CONST(0.5));
    {
        int val = mPos.y + FX32_CONST(1300);
        if (mSurfaceType == SURFACE_TYPE_WIND && val > -FX32_CONST(8500) && val < FX32_CONST(2200)) {
            int speed;
            if (val < 0)
                speed = FX32_CONST(50);
            else
                speed = FX32_CONST(10000) / ((val + FX32_CONST(200)) >> 12);
            if (mSpeed.y < speed) {
                int *p = &this->mSpeed.y;
                *p = *p + (speed >> 3);
                if (mSpeed.y > speed)
                    mSpeed.y = speed;
            }
        }
    }

    if (mStateStep == 0 && FinishedAnim() != 0) {
        this->SetAnim(PLAYER_ANIM_SHOOT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
        {
            u8* q = &this->mStateStep;
            *q = *q + 1;
        }
    }
    AdvanceAnims();
    return 1;
}

int daPly_c::St_WindCarry_Init() {
    extern dCamera_c *gCamera;
    DropHeldObj();
    this->SetAnim(PLAYER_ANIM_JUMP_TO_FLY, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    mSpeed.y = 0;
    mIsAirborne = 1;
    mLandSoundPlayed = 0;
    gCamera->SetFloatState(mPlayerNo);
    return 1;
}

/* In a wind column: flow particle and sound, and St_WindCarry when airborne. */
int daPly_c::TryEnterWindCarry() {
    int t = mPos.y + FX32_CONST(1300);
    if (t < -FX32_CONST(8500))
        return 0;
    {
        Vector3_16f v;
        v.z = 0;
        v.y = FX32_CONST(1);
        v.x = v.z;
        SpawnCurrentFlowParticle(v);
    }
    mSurfaceSoundHandle = Sound::PlayLong(mSurfaceSoundHandle, NCS_SEQARC_SCENE, NCS_SE_SCL_BLOWUP_WIND, mCamSpacePos, 0);
    if (IsState(St_WindCarry) || IsState(St_Cannon) || IsState(daPly_c::ST_OWL) ||
        mIsMetal || mIsMega || mIsNoControl || mIsAirborne == 0)
        return 0;
    if (IsFlying() != 0 || mIsBalloon != 0) {
        if (t < FX32_CONST(2200))
            mPos.y += FX32_CONST(8);
        return 0;
    }
    ChangeState(St_WindCarry);
    return 1;
}

int daPly_c::St_JumpQuicksand_Main() {

    u8 t = mStateWork;
    mStateWork++;
    if (t < QUICKSAND_JUMP_FRAMES) {
        mSinkDepth -= FX_MUL((QUICKSAND_JUMP_FRAMES + 1 - mStateWork) << 12, 0xccc); // 0xccc is 0.8 as fx32, truncated
        if (mSinkDepth < FX32_CONST(1))
            mSinkDepth = FX32_CONST(1.0625);
    } else {
        this->ChangeState(St_Land);
    }
    AdvanceAnims();
    return 1;
}

int daPly_c::St_JumpQuicksand_Init() {
    mJumpedFromQuicksand = 1;
    this->SetAnim(PLAYER_ANIM_JUMP, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    mStateWork = 0;
    mSpeed.y = 0;
    mIsAirborne = 1;
    mLandSoundPlayed = 0;
    return 1;
}

/* Leaving the cannon clears bit 0x20 of the body collider flags. */
int daPly_c::St_Cannon_Cleanup() {
    mdCcAcPos_c.flags &= ~DCC_GROUND_POUND;
    return 1;
}

int daPly_c::St_Cannon_Main() {
    extern void PlayBank3SoundAtPosition(unsigned int id, const Vector3 *v);
    extern u16 gControllerInputsPressed[];
    extern dCamera_c *gCamera;
    switch (mStateStep) {
    case CANNON_STEP_ENTER:
        break;
    case CANNON_STEP_AIM: {
        if ((gControllerInputs[gActivePlayerSlot].pressed & (PLAYER_INPUT_ATTACK | PLAYER_INPUT_JUMP)) == 0)
            break;

        dCamera_c *p = gCamera;
        mPrevAngle.y = GetAngleToCamera(mPlayerNo) + DEG(180);
        mAngle.y = mPrevAngle.y;

        int ang = (u16)p->mAngleX;
        int j = ang >> 4;
        mHorzSpeed = FX_MUL(FX_SinCosTable_[j * 2 + 1], FX32_CONST(100));
        mSpeed.y = FX_MUL(FX_SinCosTable_[j * 2], FX32_CONST(100));
        mAngle.x = 0;
        mStateStep = CANNON_STEP_SHOT;
        mOpacity = PLAYER_OPACITY_MAX;
        mIsBodyClsnEnabled = 1;
        mdCcAcPos_c.flags |= DCC_GROUND_POUND;
        p->SetFlyState(mPlayerNo);
        PlayBank3SoundAtPosition(NCS_SE_SCT_THO_LAUNCH, &mCamSpacePos);
        Sound::PlayBank0(NCS_SE_PT_GO_UP, mCamSpacePos);
        Sound::PlayCharVoice(mCharacter, NCS_SE_VO_JUMP_T0, mCamSpacePos);
        ClearNoControl();
        mIsControlDisabled = 0;
        break;
    }
    case CANNON_STEP_SHOT:
        if ((mClsnFlags & (PLAYER_CLSN_WALL | PLAYER_CLSN_CEILING)) != 0) {
            StartWallBonk((short)(mAngle.y + DEG(180)));
            return 1;
        }
        if (mIsAirborne == 0) {
            if (mStateWork != 0) {
                this->ChangeState(St_StomachSlide);
                return 1;
            }
            this->ChangeState(St_StomachSlide);
            mIsAirborne = 1;
            mLandSoundPlayed = 0;
            mSpeed.y = FX32_CONST(10);
            return 1;
        }
        if (mHasWings != 0 && mSpeed.y < 0) {
            this->SetAnim(PLAYER_ANIM_SHOOT_TO_FLY, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
            mStateStep = CANNON_STEP_TO_FLY;
            return 1;
        }
        mHorzSpeed -= FX32_CONST(0.03125);
        if (mHorzSpeed < FX32_CONST(10))
            mHorzSpeed = FX32_CONST(10);
        if (mSpeed.y >= 0)
            Particle::RunningSlidingDustAt(mPos.x, mPos.y, mPos.z);
        if (mStateWork == 0)
            mAngle.x = cstd::atan2(mHorzSpeed >> 8, mSpeed.y >> 8) - DEG(90);
        AdvanceAnims();
        // fall through
    case CANNON_STEP_TO_FLY:
        if (this->FinishedAnim()) {
            mStateStep = 1;
            this->ChangeState(St_Fly);
        }
        AdvanceAnims();
        break;
    }
    return 1;
}

int daPly_c::St_Cannon_Init() {
    DisableInteraction();
    mIsUnderwater = 0;
    mIsInAirState = 1;
    mIsFallScreaming = 0;
    mIsAirborne = 1;
    mLandSoundPlayed = 0;
    ReleaseHeldActor();
    mStateStep = CANNON_STEP_ENTER;
    this->SetAnim(PLAYER_ANIM_SHOOT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
    mVertAccel = -FX32_CONST(1.125);
    mOpacity = 0;
    mIsBodyClsnEnabled = 0;
    mStateWork = 0;
    mIsControlDisabled = 1;
    return 1;
}

extern "C" {
extern daPly_c::State St_Cannon;
}

int daPly_c::IsInsideOfCannon() {

    if (!this->IsState(St_Cannon))
        return 0;
    if (mStateStep != CANNON_STEP_SHOT)
        return 1;
    return 0;
}

extern "C" {
extern daPly_c::State St_Cannon;
}

int daPly_c::IsBeingShotOutOfCannon() {

    if (!this->IsState(St_Cannon))
        return 0;
    if (mStateStep == CANNON_STEP_SHOT)
        return 1;
    return 0;
}

extern "C" {
int Player_StartCannonAim(daPly_c *player) {
    extern dCamera_c *gCamera;
    if (player->mStateStep)
        return 0;
    player->mStateStep = CANNON_STEP_AIM;
    gCamera->SetInsideCannonState(player->mPlayerNo);
    return 1;
}
}


int daPly_c::TryEnterCannonState() {
    extern dCamera_c *gCamera;
    if (mIsNoControl != 0 || IsFlying() != 0 || IsState(St_LedgeHang) != 0) {
        return 0;
    }
    mStateStep = CANNON_STEP_ENTER;
    ChangeState(St_Cannon);
    gCamera->SetEnterCannonState(mPlayerNo);
    return 1;
}

int daPly_c::St_Owl_Cleanup() {
    EndStateMusic(NCS_BGM_OWLFLY);
    mHeldObj = 0;
    return 1;
}

int daPly_c::St_Owl_Main() {
    extern unsigned char gControllerInputsHeld[];
    extern char gControllerInputsMag[];
    extern dCamera_c *gCamera;
    unsigned char st;

    mPeakY = mPos.y;
    st = mStateStep;
    if (st != OWL_STEP_MESSAGE && st != OWL_STEP_CAMERA_BACK) {
        if (mHeldObj == 0 || (gControllerInputs[gActivePlayerSlot].held & PLAYER_INPUT_JUMP) == 0 || (mClsnFlags & PLAYER_CLSN_WALL)) {
            this->ChangeState(St_Fall);
            return 1;
        }
    }

    switch (st) {
    case OWL_STEP_RISE:
        if (mAttachOffsetY <= mPos.y) {
            (this->mStateStep)++;
            mVertAccel = -FX32_CONST(2.75);
        }
        if (mIsAirborne != 0) {
            if (mSpeed.y < 0) {
                ApproachLinear(mSpeed.y, FX32_CONST(60), FX32_CONST(8));
            } else {
                ApproachLinear(mSpeed.y, FX32_CONST(60), FX32_CONST(2));
            }
        } else {
            mSpeed.y = FX32_CONST(8);
            mIsAirborne = 1;
            mLandSoundPlayed = 0;
        }
        ApproachAngle(&mAngle.y, mAngleYSpeed, 0x10, DEG(1.40625), 0); // turn 1/16 of the gap toward the owl heading, at most 1.4 degrees, no minimum
        break;

    case OWL_STEP_CARRIED:
    case OWL_STEP_CARRIED_TIMED: {
        int frame = (u16)((u32)((daOwl_c *)mHeldObj)->mAnmModel.currFrame >> 12);
        short ang = (frame + 0xb) * 0xccc; // the bob follows the owl's flap anim, offset by 11 frames
        mSpeed.y = FX_CosIdx((u16)ang >> 4) * 10; // the vertical bob is 10 units
        mHorzSpeed = FX32_CONST(20);
        if (gControllerInputs[gActivePlayerSlot].mag != 0) {
            ApproachAngle(&mAngle.y, mDesiredAngleY, 0x20, DEG(1.40625), 0); // turn 1/32 of the gap, at most 1.4 degrees, no minimum
        }
        if (mStateStep == OWL_STEP_CARRIED) {
            if (mAttachOffsetY - FX32_CONST(3800) > mPos.y) {
                mOwlFarCamera = 1;
                Message::OpenMessage(OWL_MESSAGE_ID);
                gCamera->SetLookTargetState(mPlayerNo, 0);
                mVertAccel = 0;
                DisableInteraction();
                mStateStep = OWL_STEP_MESSAGE;
            }
        } else {
            if (mStateTimer == 0) {
                this->ChangeState(St_Fall);
                return 1;
            }
        }
        break;
    }

    case OWL_STEP_MESSAGE:
        mHorzSpeed = 0;
        mSpeed.y = mHorzSpeed;
        if (gMsgBoxOpen == 0) {
            mStateStep = OWL_STEP_CAMERA_BACK;
            gCamera->SetCarriedState(mPlayerNo);
        }
        break;

    case OWL_STEP_CAMERA_BACK:
        if ((gCamera->mFlags & CAMERA_FLAG_TALK_RESTORE) == 0) {
            mStateStep = OWL_STEP_CARRIED_TIMED;
            mStateTimer = OWL_CARRIED_TIMED_FRAMES;
            ClearNoControl();
            mOwlFarCamera = 0;
        }
        break;
    }

    if (this->FinishedAnim()) {
        this->SetAnim(PLAYER_ANIM_MONKEY_WAIT_R, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
    }
    mPrevAngle.y = mAngle.y;
    AdvanceAnims();
    return 1;
}

int daPly_c::St_Owl_Init() {
    extern dCamera_c *gCamera;
    mTerminalVelocity = -FX32_CONST(75);
    mVertAccel = 0;
    mStateStep = OWL_STEP_RISE;
    mHorzSpeed = 0;
    this->SetAnim(PLAYER_ANIM_MONKEY_START, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    gCamera->SetCarriedState(mPlayerNo);
    StartStateMusic(NCS_BGM_OWLFLY);
    return 1;
}

int daPly_c::ReleaseOwl() {
    if (this->IsState(daPly_c::ST_OWL) == 0)
        return 0;
    this->St_Owl_Cleanup();
    this->ChangeState(St_Fall);
    return 1;
}

/* daOwl_c: -1 when the player does not hang from it, else whether he lets go. */
int daPly_c::GetOwlGripState() {
    if (!this->IsState(daPly_c::ST_OWL) || this->mHeldObj == 0)
        return -1;
    return this->mStateStep != 0;
}

int daPly_c::GrabOwl(dActor_c *obj, Vector3 *pos) {
    extern u16 gControllerInputsHeld[];
    if (this->mIsMega != 0 || this->mIsBalloon != 0)
        return 0;
    if ((gControllerInputs[gActivePlayerSlot].held & PLAYER_INPUT_JUMP) == 0)
        return 0;
    if (this->mHeldObj != 0)
        return 0;
    this->ChangeState(daPly_c::ST_OWL);
    this->mHeldObj = obj;
    this->mAttachOffsetY = pos->y;
    this->mAngleYSpeed = Vec3_HorzAngle(&this->mPos, pos);
    return 1;
}

/* St_Fly_Main's motion update: stores the speed magnitude sqrt(speed.y^2 + horz^2) in
 * mPrevVertSpeed; eases the pitch rate mAngleXSpeed (stick Y, scaled by that speed / 5) and the
 * yaw rate mAngleYSpeed (stick X, speed / 4) with ApproachLinear2; adds the yaw rate to
 * mPrevAngle.y and sets the roll mPrevAngle.z = -mAngleYSpeed * 0x14; decays the speed with the
 * pitch and turn, drifts the pitch with the speed and clamps it to +-0x2aaa, derives mSpeed.y
 * and mHorzSpeed from speed * sin/cos of the pitch, and copies the angles to mAngle with the
 * visual pitch clamped by speed. */
void daPly_c::UpdateFlyMotion() {
    typedef unsigned long long u64;
    int vb = this->mSpeed.y;
    int va = this->mHorzSpeed;
    int b = vb >> 8;
    int sq = b * b;
    int a = va >> 8;
    sq += a * a;
    this->mPrevVertSpeed = cstd::sqrt((u64)sq) << 8;

    {
        s16 tval = gControllerInputs[gActivePlayerSlot].ny;
        int div5 = this->mPrevVertSpeed / 5; // a fifth of the current speed scales the pitch input
        int v = FX_MUL((tval >> 6), div5);
        if (v < -0x8000) v = -0x8000; // clamped to the s16 range
        if (v >= 0x8000) v = 0x7fff; // clamped to the s16 range

        if (v > 0) {
            if (this->mAngleXSpeed < 0) {
                this->mAngleXSpeed += 0x40; // reverse the pitch spin 0x40 a frame
                if (this->mAngleXSpeed > 0x20) // ...until it reaches +0x20
                    this->mAngleXSpeed = 0x20; // ... where it stops
            } else {
                s16 step;
                if (this->mAngleXSpeed < v)
                    step = 0x20; // slow step while still below the target
                else
                    step = 0x40; // fast step otherwise
                ApproachLinear2(this->mAngleXSpeed, (s16)v, step);
            }
        } else if (v < 0) {
            if (this->mAngleXSpeed > 0) {
                this->mAngleXSpeed -= 0x40; // reverse the pitch spin 0x40 a frame
                if (this->mAngleXSpeed < -0x20) // ...until it reaches -0x20
                    this->mAngleXSpeed = -0x20; // ... where it stops
            } else {
                s16 step;
                if (this->mAngleXSpeed < v)
                    step = 0x40; // fast step while still above the target
                else
                    step = 0x20; // slow step otherwise
                ApproachLinear2(this->mAngleXSpeed, (s16)v, step);
            }
        } else {
            ApproachLinear2(this->mAngleXSpeed, 0, 0x40); // the pitch spin decays 0x40 a frame without input
        }
    }

    {
        int u2 = this->mPrevVertSpeed;
        s16 tval2 = gControllerInputs[gActivePlayerSlot].nx;
        int quarter = u2 / 4;
        int v2 = 0 - FX_MUL((tval2 >> 6), quarter);
        if (v2 < -0x8000) v2 = -0x8000; // clamped to the s16 range
        if (v2 >= 0x8000) v2 = 0x7fff; // clamped to the s16 range

        if (v2 > 0) {
            if (this->mAngleYSpeed < 0) {
                this->mAngleYSpeed += 0x40; // reverse the yaw spin 0x40 a frame
                if (this->mAngleYSpeed > 0x10) // ...until it reaches +0x10
                    this->mAngleYSpeed = 0x10; // ... where it stops
            } else {
                s16 step;
                if (this->mAngleYSpeed < v2)
                    step = 0x10; // slow step while still below the target
                else
                    step = 0x20; // fast step otherwise
                ApproachLinear2(this->mAngleYSpeed, (s16)v2, step);
            }
        } else if (v2 < 0) {
            if (this->mAngleYSpeed > 0) {
                this->mAngleYSpeed -= 0x40; // reverse the yaw spin 0x40 a frame
                if (this->mAngleYSpeed < -0x10) // ...until it reaches -0x10
                    this->mAngleYSpeed = -0x10; // ... where it stops
            } else {
                s16 step;
                if (this->mAngleYSpeed < v2)
                    step = 0x20; // fast step while still above the target
                else
                    step = 0x10; // slow step otherwise
                ApproachLinear2(this->mAngleYSpeed, (s16)v2, step);
            }
        } else {
            ApproachLinear2(this->mAngleYSpeed, 0, 0x40); // the yaw spin decays 0x40 a frame without input
        }
    }

    this->mPrevAngle.y += this->mAngleYSpeed;
    this->mPrevAngle.z = (s16)((0 - this->mAngleYSpeed) * 0x14); // the bank angle is 20 times the opposite yaw spin

    this->mPrevVertSpeed -= ((this->mPrevAngle.x >> 1) + 0x100); // climbing slows the flight; 0x100 is the constant drag
    if (this->mPrevVertSpeed < 0)
        this->mPrevVertSpeed = -this->mPrevVertSpeed;

    {
        int *p = &this->mPrevVertSpeed;
        *p -= (FX32_CONST(1) - FX_SinCosTable_[((u16)(this->mAngleYSpeed) >> 4) * 2 + 1]) >> 1;
    }
    if (this->mPrevVertSpeed < 0)
        this->mPrevVertSpeed = 0;

    if (this->mPrevVertSpeed > FX32_CONST(16)) {
        this->mPrevAngle.x += ((this->mPrevVertSpeed - FX32_CONST(32.0)) * 6) >> 12; // pitching down gains speed 6/4096 of the excess over 32.0 a frame
    } else if (this->mPrevVertSpeed <= FX32_CONST(4)) {
        this->mPrevAngle.x -= 0x600; // slow flight pitches up 0x600 a frame
    } else {
        this->mPrevAngle.x += ((this->mPrevVertSpeed - FX32_CONST(32.0)) * 0xa) >> 12; // otherwise 10/4096 of the excess over 32.0
    }

    this->mPrevAngle.x += this->mAngleXSpeed;
    if (this->mPrevAngle.x > 0x2aaa) // pitch limit 0x2aaa, just under 60 degrees
        this->mPrevAngle.x = 0x2aaa; // pitch limit
    if (this->mPrevAngle.x < -0x2aaa) // pitch limit
        this->mPrevAngle.x = -0x2aaa; // pitch limit

    this->mSpeed.y =
        FX_MUL(this->mPrevVertSpeed, FX_SinCosTable_[((u16)this->mPrevAngle.x >> 4) * 2]);
    this->mHorzSpeed =
        FX_MUL(this->mPrevVertSpeed, FX_SinCosTable_[((u16)this->mPrevAngle.x >> 4) * 2 + 1]);

    {
        this->mAngle.x = this->mPrevAngle.x;
        this->mAngle.y = this->mPrevAngle.y;
        this->mAngle.z = this->mPrevAngle.z;
        s16 r = (s16)(0 - this->mPrevAngle.x);
        int spd = this->mPrevVertSpeed;
        int t = spd >> 5;
        if (t >= FX32_CONST(1)) t = FX32_CONST(1);
        s16 P = (s16)FX_MUL(t, 0x2aaaU); // body pitch limit 0x2aaa scaled by the speed
        if (r > P) r = P;
        if (r < -P) r = (s16)(-P);
        this->mAngle.x = r;
    }
}

int daPly_c::St_Fly_Main() {
    extern u16 gControllerInputsPressed;
    extern u16 gControllerInputsHeld;
    mPeakY = mPos.y;

    if ((gControllerInputs[gActivePlayerSlot].pressed & PLAYER_INPUT_CROUCH) != 0) {
        if (HasSwallowableMouthObj() != 0) {
            this->ChangeState(St_Swallow);
        } else {
            this->ChangeState(St_GroundPound);
        }
        return 1;
    }

    if (mHasWings == 0) {
        this->ChangeState(St_Fall);
        return 1;
    }
    if (mIsAirborne == 0) {
        this->PlayLandingSoundOnce();
        this->ChangeState(St_Dive);
        this->SetAnim(PLAYER_ANIM_SLPBK, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
        mSpeed.y = 0;
        return 1;
    }

    if (this->IsAnim(PLAYER_ANIM_JUMP_TO_FLY) != 0) {
        if (mSpeed.y > FX32_CONST(32)) {
            mVertAccel = -FX32_CONST(3.25);
            if (mSpeed.y >= 0) {
                if ((gControllerInputs[gActivePlayerSlot].held & PLAYER_INPUT_JUMP) == 0) {
                    mVertAccel = -FX32_CONST(8);
                }
            } else {
                mVertAccel = -FX32_CONST(2);
                this->mHorzSpeed = this->mHorzSpeed + FX32_CONST(0.875);
            }
            if (this->FinishedAnim() != 0) {
                mVertAccel = 0;
                mTerminalVelocity = -FX32_CONST(75);
                this->SetAnim(PLAYER_ANIM_FLY_POSE, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
            }
        } else {
            mVertAccel = 0;
            mTerminalVelocity = -FX32_CONST(75);
            (this)->UpdateFlyMotion();
        }
    } else {
        (this)->UpdateFlyMotion();
    }

    Vector3_16f dir;
    Vector3 jointPos;
    {
        s16 n = FX_SinCosTable_[((u16)mPrevAngle.x >> 4) * 2 + 1];
        s32 r0 = (s16)-n;
        s16 t = FX_SinCosTable_[((u16)mAngle.y >> 4) * 2];
        dir.x = (s16)FX_MUL(r0, t);
        dir.y = FX_SinCosTable_[((u16)mAngle.x >> 4) * 2];
        s16 t2 = FX_SinCosTable_[((u16)mAngle.y >> 4) * 2 + 1];
        dir.z = (s16)FX_MUL(r0, t2);
    }

    if (mPrevVertSpeed >= FX32_CONST(40)) {
        mParticle1 = Particle::System::New(mParticle1, kPtclFlyBody, mPos.x, mPos.y, mPos.z, &dir, 0);
    }

    if (mPrevVertSpeed >= FX32_CONST(48)) {
        if (mPrevAngle.x > DEG(11.25)) {
            if (mStateArg == 0) {
                Sound::PlayBank0(NCS_SE_PT_GO_UP, mCamSpacePos);
                PlayJumpSound(JUMP_COMBO_TRIPLE);
                mStateArg++;
            }
            {
                Matrix4x3 *bone =
                    &mModels.mBodyModels[this->GetBodyModelID(this->param1 & PLAYER_PARAM_CHAR_MASK, 0)]
                         ->data.transforms[PLY_BONE_FLY_TRAIL_A];
                dExtAnmModel_c *m2 =
                    mModels.mBodyModels[this->GetBodyModelID(this->param1 & PLAYER_PARAM_CHAR_MASK, 0)];
                MTX_MultVec43(&bone->t, &m2->mat4x3, &jointPos);
                Vec3_MulScalarInPlace(&jointPos, FX32_CONST(8));
                mParticle2 = Particle::System::New(mParticle2, kPtclFlyJoint, jointPos.x, jointPos.y,
                                                   jointPos.z, (const Vector3_16f *)(&dir), 0);
            }
            {
                Matrix4x3 *bone =
                    &mModels.mBodyModels[this->GetBodyModelID(this->param1 & PLAYER_PARAM_CHAR_MASK, 0)]
                         ->data.transforms[PLY_BONE_FLY_TRAIL_B];
                dExtAnmModel_c *m2 =
                    mModels.mBodyModels[this->GetBodyModelID(this->param1 & PLAYER_PARAM_CHAR_MASK, 0)];
                MTX_MultVec43(&bone->t, &m2->mat4x3, &jointPos);
                Vec3_MulScalarInPlace(&jointPos, FX32_CONST(8));
                mParticle3 = Particle::System::New(mParticle3, kPtclFlyJoint, jointPos.x, jointPos.y,
                                                   jointPos.z, (const Vector3_16f *)(&dir), 0);
            }
        }
    } else {
        mStateArg = 0;
    }

    {
        s32 v = mPrevVertSpeed;
        s32 r1 = (v / 0x1000) * 3; // the pitch rises 3 per unit of speed
        if (r1 >= FLY_LOOP_PITCH_MAX) {
            r1 = FLY_LOOP_PITCH_MAX;
        }
        mLoopingSoundHandle = Sound_KeepLoopingAtWithPitch(mLoopingSoundHandle, 0, NCS_SE_PL_FLY_LV, NCS_SEQARC_SCENE, r1, &mCamSpacePos, 0);
    }
    AdvanceAnims();
    return 1;
}


int daPly_c::St_Fly_Init() {
    extern dCamera_c *gCamera;
    mAngleXSpeed = 0;
    mAngleYSpeed = 0;
    mPrevAngle.x = 0;
    mPrevAngle.z = 0;
    mPrevAngle.y = mAngle.y;
    ReleaseHeldActor();
    if (mStateStep == 0) {
        mSpeed.y = FX32_CONST(93);
        this->SetAnim(PLAYER_ANIM_JUMP_TO_FLY, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
        mTerminalVelocity = -FX32_CONST(4);
    } else {
        mVertAccel = 0;
        this->SetAnim(PLAYER_ANIM_FLY_POSE, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
    }
    gCamera->SetFlyState(mPlayerNo);
    return 1;
}

void daPly_c::EndWings() {
    if (mHasWings == 0)
        return;
    mHasWings = 0;
    if (!IsVsMode()) {
        if ((gSaveBlock.file.flags2 & FILE_FLAGS2_INTRO_DONE) == 0)
            return;
        if (IsCastleFallCutsceneRunning())
            return;
    }
    EndPowerupMusic(NCS_BGM_MUTEKI);
}

void daPly_c::InitWingFeathers(bool b_) {
    int b = b_;

    if (!IsVsMode()) {
        if (param1 != PLAYER_CHAR_MARIO) return;
    }
    EndMega();
    mHasWings = 1;
    mPowerupTimer = WING_CAP_DURATION;
    {
        if (!IsVsMode())
            StartPowerupMusic(NCS_BGM_MUTEKI);
        else
            StartPowerupMusic(NCS_BGM_VSMUTEKI);
    }
    if (b == 0) return;
    StartEvent(PLAYER_EVENT_WING_CAP);
}

int daPly_c::IsFlying() {
    return IsState(St_Fly) != 0;
}

void daPly_c::SpawnLandingRunDust() {
    if (gControllerInputs[gActivePlayerSlot].mag < FX32_CONST(0.375))
        return;
    SpawnGroundDust();
}

int daPly_c::St_Land_Main() {
    extern u16 gControllerInputsPressed[];
    extern u16 gControllerInputsHeld[];
    extern s16 gControllerInputsMag[];
    if (ShouldBeginSliding()) {
        BeginSliding(SLIDE_BY_FACING);
        UpdateSliding(FX32_CONST(4));
        return 1;
    }

    SpawnLandingRunDust();
    u16 stateFlags = mStateFlags;

    if ((u16)(stateFlags & PLAYER_SF_TALK_PENDING) == 0) {
        if ((gControllerInputs[gActivePlayerSlot].pressed & PLAYER_INPUT_JUMP) || (u16)(stateFlags & PLAYER_SF_JUMP_BUFFERED) != 0) {
            mStateFlags &= ~PLAYER_SF_JUMP_BUFFERED;
            if (WasState(&St_LongJump) != 0 &&
                (gControllerInputs[gActivePlayerSlot].held & PLAYER_INPUT_CROUCH) && mHorzSpeed >= 0) {
                this->ChangeState(St_LongJump);
                return 1;
            }
            if (this->IsAnim(PLAYER_ANIM_TJMP2) != 0) {
                mAngle.y = mPrevAngle.y;
            }
            if (IsHoldingObject(this)) {
                mJumpComboTimer = 0;
            }
            this->ChangeState(St_Jump);
            return 1;
        }
        if (TryResumeMouthful() != 0) {
            return 1;
        }
        if (gControllerInputs[gActivePlayerSlot].pressed & PLAYER_INPUT_ATTACK) {
            return BeginAttack();
        }
    } else {
        mStateFlags &= ~PLAYER_SF_JUMP_BUFFERED;
    }

    ApproachLinear(mHorzSpeed, ScaleByStickMag(ScaleByCharFactor(FX32_CONST(32)), 0), FX32_CONST(4));

    if (WasState(&St_BackFlip) != 0) {
        mHorzSpeed = 0;
    }

    if (mStateTimer == 0) {
        if ((gControllerInputs[gActivePlayerSlot].mag != 0) || (this->FinishedAnim() != 0)) {
            if (this->IsAnim(PLAYER_ANIM_BROAD_JUMP_END) != 0) {
                this->SetAnim(PLAYER_ANIM_SQUAT_END, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
            } else {
                if (this->IsAnim(PLAYER_ANIM_TJMP2) != 0) {
                    mAngle.y = (s16)(mAngle.y + DEG(180));
                }
                if ((gControllerInputs[gActivePlayerSlot].mag != 0) &&
                    AngleDiff(mAngle.y, mPrevAngle.y) >= DEG(90)) {
                    if (AngleDiff(mDesiredAngleY, mAngle.y) >= DEG(90)) {
                        mAngle.y = mPrevAngle.y;
                    } else {
                        mHorzSpeed = 0 - mHorzSpeed;
                    }
                }
                mPrevAngle.y = mAngle.y;
                this->ChangeState(St_Walk);
                if (this->IsState(St_Walk) != 0 && mStateStep != 0 &&
                    mHorzSpeed >= ScaleByCharFactor(FX32_CONST(28))) {
                    mSpineRot[2] = DEG(90);
                }
                return 1;
            }
        } else if (WasState(&St_Jump) == 0) {
            mHorzSpeed = 0;
        }
    }

    AdvanceAnims();
    return 1;
}

int daPly_c::St_Land_Init() {
    extern char gControllerInputsMag[];
    daPly_c::State *r4;

    this->PlayLandingSoundOnce();
    r4 = mPrevState;

    if (mJumpedFromQuicksand == 0) {
        int v = mSurfaceType;
        if (v >= SURFACE_TYPE_QUICKSAND_SHALLOW && v <= SURFACE_TYPE_QUICKSAND_SINK) {
            int s = mSinkDepth;
            if (s < FX32_CONST(30)) {
                mSinkDepth = FX32_CONST(30);
            }
        }
    }

    int r1;
    if (r4 == &St_Jump) {
        r1 = GetLandingAnim();
    } else if (r4 == &St_Fall) {
        r1 = PLAYER_ANIM_LAEND;
    } else if (r4 == &St_SideFlip) {
        r1 = PLAYER_ANIM_TJMP2;
    } else if (r4 == &St_BackFlip) {
        mPrevAngle.y = mAngle.y;
        mHorzSpeed = 0;
        r1 = PLAYER_ANIM_BACK_JUMP_END;
    } else if (r4 == &St_HeadstandJump || r4 == &St_SmallLaunchUp) {
        r1 = PLAYER_ANIM_2JMPED;
    } else if (r4 == &St_LongJump) {
        r1 = PLAYER_ANIM_BROAD_JUMP_END;
    } else if (r4 == &St_Spin) {
        r1 = PLAYER_ANIM_SPIN_JUMP_END;
    } else {
        r1 = PLAYER_ANIM_JMPED;
    }

    this->SetAnim(r1, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);

    int idx = gActivePlayerSlot;
    short sval = gControllerInputs[idx].mag;
    if (sval == 0 && (IsAnim(PLAYER_ANIM_BACK_JUMP_END) || IsAnim(PLAYER_ANIM_ROLL_JUMP_END))) {
        (this)->PlayLandVoice();
    }
    mStateStep = 0;
    if (r4 == &St_Jump && mJumpComboStage == JUMP_COMBO_TRIPLE) {
        mStateStep = 1;
    }

    mStateTimer = LAND_TIMER_FRAMES;
    if (CheckFallDamage() != FALL_CHECK_BIG_LANDING && mIsInShallowWater == 0) {
        this->SpawnMegaLandingPuff();
    }

    return 1;
}

int daPly_c::GetLandingAnim() {
    if (IsAnim(PLAYER_ANIM_LAND) == 0)
        mJumpComboTimer = LAND_COMBO_FRAMES;
    if (mIsMega != 0)
        return PLAYER_ANIM_SU_JUMP_END;
    return sJumpComboLandAnims[mJumpComboStage];
}

int daPly_c::St_SmallLaunchUp_Main() {

  if(mIsAirborne==0){
    this->ChangeState(St_Land);
  }
  AdvanceAnims();
  return 1;
}

int daPly_c::St_SmallLaunchUp_Init() {
    mJumpedFromQuicksand = 0;
    mIsInAirState = 1;
    mIsFallScreaming = 0;
    mJumpComboStage = JUMP_COMBO_SINGLE;
    mIsAirborne = 1;
    mLandSoundPlayed = 0;
    this->SetAnim(PLAYER_ANIM_ROLL, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
    mSpeed.y = FX32_CONST(42);
    mHorzSpeed = 0;
    mAngle.x = mPrevAngle.x;
    mAngle.y = mPrevAngle.y;
    mAngle.z = mPrevAngle.z;
    return 1;
}

int daPly_c::St_SlopeJump_Main() {
    extern unsigned short gControllerInputsPressed[];
    ApproachLinear(mHorzSpeed, 0, FX32_CONST(0.5));
    if (mIsAirborne == 0) {
        this->ChangeState(St_Walk);
    }
    if (gControllerInputs[gActivePlayerSlot].pressed & PLAYER_INPUT_ATTACK) {
        mPrevAngle.y = mAngle.y;
        if (mIsMega == 0) {
            if (param1 == PLAYER_CHAR_YOSHI) {
                this->ChangeState(St_YoshiPower);
            } else {
                this->ChangeState(St_Dive);
            }
        }
    }
    AdvanceAnims();
    return 1;
}

int daPly_c::St_SlopeJump_Init() {
    mJumpedFromQuicksand = 0;
    if (TryQuicksandJump())
        return 1;
    mIsInAirState = 1;
    mIsFallScreaming = 0;
    mJumpComboStage = JUMP_COMBO_SINGLE;
    mIsAirborne = 1;
    mLandSoundPlayed = 0;
    this->SetAnim(PLAYER_ANIM_JUMP, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    mSpeed.y = FX32_CONST(42);
    ApplyQuicksandToJump();
    if (mHorzSpeed > 0) {
        mHorzSpeed = FX_MUL(mHorzSpeed, FX32_CONST(0.75));
    }
    PlayJumpSound(0);
    return 1;
}

int daPly_c::TryEnterCrazedCrateState(dActor_c *held) {
    if (held == 0)
        return 0;
    if (!IsActorID(held, daPly_ACTOR_BATTA_BLOCK))
        return 0;
    ChangeState(St_CrazedCrate);
    return 1;
}

int daPly_c::St_CrazedCrate_Cleanup() {
    mdCcAcPos_c.flags &= ~DCC_GROUND_POUND;
    mJumpComboStage = JUMP_COMBO_SINGLE;
    return 1;
}

int daPly_c::St_CrazedCrate_Main() {
    UpdateAirMovement(FX32_CONST(1), FX32_CONST(1.5));

    if (mClsnFlags & PLAYER_CLSN_WALL) {
        int atan = cstd::atan2(mWallNormal.x, this->mWallNormal.z);
        int diff = AngleDiff(atan, this->mAngle.y);
        if (diff >= DEG(135)) {
            mAngle.y = (s16)(2 * atan - mAngle.y) + DEG(180); // mirror the heading about the wall angle
            mPrevAngle.y = mAngle.y;
            mPos.x += FX_MUL(mHorzSpeed, FX_CosIdx((u16)mPrevAngle.y >> 4));
            mPos.z += FX_MUL(mHorzSpeed, FX_SinIdx((u16)mPrevAngle.y >> 4));
        }
    }

    mAngle.y = mPrevAngle.y;

    if (mIsAirborne == 0) {
        if (mJumpComboStage < JUMP_COMBO_TRIPLE) {
            mJumpComboStage++;
            BounceOnCrazedCrate(this->mJumpComboStage);
        } else {
            if (param1 == PLAYER_CHAR_YOSHI) {
                if (mObjInMouth != 0) {
                    ((fBase_c *)mObjInMouth)->MarkForDestruction();
                }
                Vector3 pos;
                pos.x = mPos.x;
                pos.y = mPos.y;
                pos.z = mPos.z;
                this->SpawnCoins(pos, 5, FX32_CONST(15), 0); // spawns 5 coins
                ClearMouthObject();
            } else {
                ReleaseHeldActor();
            }
            this->ChangeState(St_StomachSlide);
            this->SetAnim(PLAYER_ANIM_SLPBK, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
        }
    }

    int v98 = mHorzSpeed;
    int va8 = mSpeed.y;
    int atan2 = cstd::atan2(v98 >> 8, va8 >> 8);
    mAngle.x = (s16)(atan2 - DEG(90));

    return 1;
}

void daPly_c::BounceOnCrazedCrate(int a) {
    mSpeed.y = sCrazedCrateBounceVertSpeeds[a];
    mHorzSpeed = sCrazedCrateBounceHorzSpeeds[a];
    if (a != 0)
        LandingDust(true);
    if (a != CRAZED_CRATE_BOUNCE_LARGE)
        PlayBank3SoundAt(NCS_SE_SCT_BOXJUMP_S, &mCamSpacePos);
    else
        PlayBank3SoundAt(NCS_SE_SCT_BOXJUMP_L, &mCamSpacePos);
}

int daPly_c::St_CrazedCrate_Init() {
  mJumpedFromQuicksand = 0;
  mIsInAirState = 1;
  mIsFallScreaming = 0;
  mJumpComboStage = JUMP_COMBO_SINGLE;
  mIsAirborne = 1;
  mLandSoundPlayed = 0;
  this->SetAnim(PLAYER_ANIM_SLPBK, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
  BounceOnCrazedCrate(mJumpComboStage);
  mPrevAngle.y = mAngle.y;
  mdCcAcPos_c.flags |= DCC_GROUND_POUND;
  return 1;
}

void daPly_c::SpinBounce(fx32 f) {
    if (this->IsState(St_GroundPound))
        return;
    if (this->GetHealth() == 0)
        return;
    this->mSpeed.y = f;
    Sound::PlayCharVoice(this->mCharacter, NCS_SE_VO_POIN, this->mCamSpacePos);
    Sound::PlayBank0(NCS_SE_PT_STEP_HIT, this->mCamSpacePos);
    this->mStatePhase = 1;
    this->ChangeState(St_Spin);
}

int daPly_c::IsSpinning() {
    return this->IsState(St_Spin) != 0;
}

int daPly_c::St_Spin_Cleanup() {
    mdCcAcPos_c.flags &= ~DCC_GROUND_POUND;
    return 1;
}

/* Spin-jump, per frame. Landing hands off to another state after snapping the
 * facing angle back to mPrevAngle.y. The global bit at gControllerInputsHeld selects
 * between two spin rates and two terminal velocities.
 */

int daPly_c::St_Spin_Main() {
    extern u16 gControllerInputsHeld[];
    UpdateAirMovement(FX32_CONST(1), FX32_CONST(1));
    if (mIsAirborne == 0) {
        mAngle.y = mPrevAngle.y;
        this->ChangeState(St_Land);
    }
    if (gControllerInputs[gActivePlayerSlot].held & PLAYER_INPUT_JUMP) {
        mTerminalVelocity = -FX32_CONST(9);
        mAngle.y += DEG(45);
    } else {
        mTerminalVelocity = -FX32_CONST(12);
        mAngle.y += DEG(33.75);
    }
    AdvanceAnims();
    return 1;
}

int daPly_c::St_Spin_Init() {
    extern dCamera_c *gCamera;
    mJumpedFromQuicksand = 0;
    mIsInAirState = 1;
    mIsFallScreaming = 0;
    mJumpComboStage = JUMP_COMBO_SINGLE;
    mIsAirborne = 1;
    mLandSoundPlayed = 0;
    this->SetAnim(PLAYER_ANIM_SPIN_JUMP, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
    mTerminalVelocity = -FX32_CONST(16);
    if (mStatePhase) {
        mSpeed.y = FX32_CONST(80);
        PlayJumpSound(JUMP_COMBO_TRIPLE);
    }
    u32 *p = &mdCcAcPos_c.flags;
    int old = *p;
    dCamera_c **cam = &gCamera;
    *p = old | DCC_GROUND_POUND;
    unsigned char pid = mPlayerNo;
    (*cam)->SetSpinState(pid);
    return 1;
}

int daPly_c::St_LongJump_Main() {
    UpdateAirMovement(FX32_CONST(1.5), FX32_CONST(0.5));
    if (mIsAirborne == 0) {
        this->ChangeState(St_Land);
    }
    AdvanceAnims();
    return 1;
}

/* Three guards get first refusal on the long jump; if any takes it, this
 * returns without entering. Otherwise: airborne flags, the jump animation,
 * an upward kick, then horizontal speed scaled by 1.5 (0x1800 in 12.4 fixed
 * point, with the usual +0x800 round-to-nearest) and clamped to 0x3c000.
 */

int daPly_c::St_LongJump_Init() {
    mJumpedFromQuicksand = 0;
    if (TrySteepJump()) {
        return 1;
    }
    if (TryMegaJump()) {
        return 1;
    }
    if (TryQuicksandJump()) {
        return 1;
    }
    mIsInAirState = 1;
    mIsFallScreaming = 0;
    mJumpComboStage = JUMP_COMBO_SINGLE;
    mIsAirborne = 1;
    mLandSoundPlayed = 0;
    this->SetAnim(PLAYER_ANIM_BROAD_JUMP, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    mSpeed.y = FX32_CONST(30);
    ApplyQuicksandToJump();
    mVertAccel = -FX32_CONST(2);
    mHorzSpeed = FX_MUL(mHorzSpeed, FX32_CONST(1.5));
    if (mHorzSpeed >= FX32_CONST(60)) {
        mHorzSpeed = FX32_CONST(60);
    }
    if (mIsMetal == 0) {
        Sound::PlayBank0((u32)mGroundSoundType + NCS_SE_PT_JUMP_NOCODE, mCamSpacePos);
    } else {
        Sound::PlayBank0(NCS_SE_PT_METAL_JUMP, mCamSpacePos);
    }
    Sound::PlayCharVoice(mCharacter, NCS_SE_VO_JUMP_B0, mCamSpacePos);
    return 1;
}

int daPly_c::St_SideFlip_Main() {
    extern u16 gControllerInputsPressed[];
    extern u16 gControllerInputsHeld[];
    ((BgChEvt *)&mMeshClsn)->NotifyCeilingHitFromUnderneath(this);

    if (IsState(St_WaterJump)) {
        if (mSpeed.y < 0) {
            mHorzSpeed = FX32_CONST(18);
        }
        UpdateAirMovement(0, FX32_CONST(0.5));
    } else {
        UpdateAirMovement(FX32_CONST(1.5), FX32_CONST(0.5));
    }

    if (mIsAirborne == 0) {
        this->ChangeState(St_Land);
    } else {
        if (!IsState(St_SlideKickRecover)) {
            u16 r0v = gControllerInputs[gActivePlayerSlot].pressed;
            if (r0v & PLAYER_INPUT_CROUCH) {
                if (IsState(St_BackFlip)) {
                    mPrevAngle.y = mAngle.y;
                }
            }
            if (CheckAirCancels()) {
                return 1;
            }
        } else {
            if (this->FinishedAnim()) {
                this->SetAnim(PLAYER_ANIM_LAND, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
            }
        }

        mVertAccel = -FX32_CONST(4);

        if (mSpeed.y >= 0) {
            u16 r1v = gControllerInputs[gActivePlayerSlot].held;
            if ((r1v & PLAYER_INPUT_JUMP) != 0 || IsState(St_SideFlip) || IsState(St_SlideKickRecover) ||
                IsState(St_BackFlip)) {
                mVertAccel = -FX32_CONST(3.25);
            }
        } else {
            if (param1 == PLAYER_CHAR_LUIGI && IsState(St_BackFlip)) {
                mStatePhase = 0;
                this->ChangeState(St_Spin);
                return 1;
            }
        }

        if (IsState(St_SideFlip)) {
            dExtFrameCtrl_c &anim = *mModels.mBodyModels[GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0)];
            u32 w = anim.currFrame;
            if ((u16)(w >> 12) == 0x10) { // frame 16 of the side flip
                Sound::PlayBank0(NCS_SE_PT_ROLL_SWING, mCamSpacePos);
            }
        }
    }

    AdvanceAnims();
    return 1;
}

int daPly_c::St_WaterJump_Init() {
    mJumpedFromQuicksand = 0;
    mIsInAirState = 1;
    mIsFallScreaming = 0;
    mJumpComboStage = JUMP_COMBO_SINGLE;
    mIsAirborne = 1;
    mLandSoundPlayed = 0;
    this->SetAnim(PLAYER_ANIM_JUMP, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    mSpeed.y = FX32_CONST(42);
    mHorzSpeed = FX32_CONST(18);
    Sound::PlayBank0(NCS_SE_PT_JUMP_FROM_WATER, mCamSpacePos);
    PlayJumpSound(0);
    return 1;
}

int daPly_c::St_HeadstandJump_Init() {
    mJumpedFromQuicksand = 0;
    mIsInAirState = 1;
    mIsFallScreaming = 0;
    mJumpComboStage = JUMP_COMBO_SINGLE;
    mIsAirborne = 1;
    mLandSoundPlayed = 0;
    this->SetAnim(PLAYER_ANIM_HANDSTAND_JUMP, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    mSpeed.y = FX32_CONST(62);
    mHorzSpeed = FX32_CONST(24);
    Sound::PlayCharVoice(mCharacter, NCS_SE_VO_JUMP_T0, mCamSpacePos);
    return 1;
}

int daPly_c::St_WallJump_Main() {
    extern unsigned short gControllerInputsPressed[];
    extern void (daPly_c::*sCharacterAirHandlers[])();
    ((BgChEvt *)&mMeshClsn)->NotifyCeilingHitFromUnderneath(this);
    UpdateAirMovement(FX32_CONST(1.5), FX32_CONST(0.5));
    if (mIsAirborne == 0) {
        this->ChangeState(St_Land);
    } else {
        if (gControllerInputs[gActivePlayerSlot].pressed & PLAYER_INPUT_CROUCH) {
            if (this->IsState(St_BackFlip)) {
                mPrevAngle.y = mAngle.y;
            }
        }
        if (CheckAirCancels())
            return 1;
        (this->*sCharacterAirHandlers[param1])();
    }
    AdvanceAnims();
    return 1;
}

/* Entering the wall jump: clear the airborne
 * bookkeeping, start anim 0x28, set the launch speeds, TURN AROUND, and shout.
 *
 * The turn is the whole move. mAngle.y += 0x8000 is exactly half a revolution
 * on a 16-bit angle, and mPrevAngle.y is snapped to the new value in the same
 * breath so nothing interpolates through the 180 degrees -- the player faces
 * away from the wall instantly rather than spinning.
 *
 * Every offset the placeholder body carried is a named field of daPly_c or of
 * its dActor_c base, so the shadow `struct daPly_c` it used to declare is gone.
 * The vertical speed is chosen by param1: character 2 gets a fixed 0x2aa00,
 * everyone else goes through the ov002 worker with 0x3e000.
 *
 * `x = x + k` AND `x += k` ARE NOT THE SAME FUNCTION HERE, and that one line
 * is the whole difference between this file matching and not. On the s16
 * member the compound form makes mwcc materialise &mAngle.y into a register --
 * `add r,r,#0x8e` then `ldrsh r,[r]` and later `strh r,[r]` -- one instruction
 * more than the ROM, which addresses the field directly off the object both
 * times (`ldrsh r,[r,#0x8e]` / `strh r,[r,#0x8e]`). Written out longhand it
 * matches. Nothing else in the function was ever wrong: the draft was 44 of 45
 * instructions correct and had been sitting unenrolled for it.
 */
int daPly_c::St_WallJump_Init() {
    mJumpedFromQuicksand = 0;
    mIsInAirState = 1;
    mIsFallScreaming = 0;
    mJumpComboStage = JUMP_COMBO_SINGLE;
    mIsAirborne = 1;
    mLandSoundPlayed = 0;
    this->SetAnim(PLAYER_ANIM_WJMP, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    if (param1 == PLAYER_CHAR_WARIO) {
        mSpeed.y = FX32_CONST(42.625);
    } else {
        SetVertSpeedByCharFactor(FX32_CONST(62));
    }
    mHorzSpeed = FX32_CONST(24);
    mAngle.y = mAngle.y + DEG(180);
    mPrevAngle.y = mAngle.y;
    mStateWork = 1;
    mStateStep = 0;
    Sound::PlayCharVoice(mCharacter, NCS_SE_VO_JUMP_T0, mCamSpacePos);
    return 1;
}

int daPly_c::St_BackFlip_Init() {
    mJumpedFromQuicksand = 0;
    if (TrySteepJump())
        return 1;
    if (TryMegaJump())
        return 1;
    if (TryQuicksandJump())
        return 1;
    mIsInAirState = 1;
    mIsFallScreaming = 0;
    mJumpComboStage = JUMP_COMBO_SINGLE;
    mIsAirborne = 1;
    mLandSoundPlayed = 0;
    this->SetAnim(PLAYER_ANIM_BACK_JUMP, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    mSpeed.y = FX32_CONST(62);
    if (param1 == PLAYER_CHAR_LUIGI)
        mSpeed.y = FX32_CONST(76);
    ApplyQuicksandToJump();
    mHorzSpeed = FX32_CONST(16);
    mPrevAngle.y = mAngle.y + DEG(180);
    PlayJumpSound(0);
    return 1;
}

int daPly_c::St_SlideKickRecover_Init() {
    mJumpedFromQuicksand = 0;
    mIsInAirState = 1;
    mIsFallScreaming = 0;
    ReleaseHeldActor();
    mJumpComboStage = JUMP_COMBO_SINGLE;
    mIsAirborne = 1;
    mLandSoundPlayed = 0;
    mSpeed.y = FX32_CONST(32);
    this->SetAnim(PLAYER_ANIM_ROLL, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    PlayJumpSound(0);
    Sound::PlayBank0(NCS_SE_PT_ROLL_SWING, mCamSpacePos);
    return 1;
}

int daPly_c::St_SideFlip_Init() {
    mJumpedFromQuicksand = 0;
    if (TrySteepJump())
        return 1;
    if (TryMegaJump())
        return 1;
    if (TryQuicksandJump())
        return 1;
    mIsInAirState = 1;
    mIsFallScreaming = 0;
    mJumpComboStage = JUMP_COMBO_SINGLE;
    mIsAirborne = 1;
    mLandSoundPlayed = 0;
    mHorzSpeed = FX32_CONST(8);
    mSpeed.y = FX32_CONST(62);
    ApplyQuicksandToJump();
    this->SetAnim(PLAYER_ANIM_TJMP1, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    mPrevAngle.y = mDesiredAngleY;
    mAngle.y = mDesiredAngleY + DEG(180);
    PlayJumpSound(0);
    return 1;
}

int daPly_c::St_Fall_Main() {
    UpdateAirMovement(FX32_CONST(1.5), FX32_CONST(0.5));
    if (mIsAirborne == 0) {
        this->ChangeState(St_Land);
    } else if (CheckAirCancels()) {
        return 1;
    }
    AdvanceAnims();
    if (mHorzSpeed >= ScaleByCharFactor(FX32_CONST(40)))
        mHorzSpeed = ScaleByCharFactor(FX32_CONST(40));
    return 1;
}

int daPly_c::St_Fall_Init() {
    mJumpedFromQuicksand = 0;
    mIsInAirState = 1;
    mIsFallScreaming = 0;
    mJumpComboStage = JUMP_COMBO_SINGLE;
    mIsAirborne = 1;
    mLandSoundPlayed = 0;
    if (this->IsAnim(PLAYER_ANIM_SLIP)) {
        this->SetAnim(PLAYER_ANIM_SLPLA, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
        mStateStep = 1;
    } else {
        this->SetAnim(PLAYER_ANIM_LAND, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
        mStateStep = 0;
    }
    mPeakY = mPos.y;
    return 1;
}

/* Yoshi's flutter jump, entry 3 of the per-character air table sCharacterAirHandlers that
 * St_Jump_Main and St_WallJump_Main index by param1. A ceiling or head-bonk hit (mClsnFlags & 0xc) drops to St_Fall; it
 * starts (step 1, anim 0x3f) when button 2 is held while falling faster than -0x8000 with
 * mStateWork 1, then holds with loop sound 0x18 and lift while held, and ends in anim 0x54 when
 * speed.y passes 0x11000 or the button is released. */
void daPly_c::UpdateYoshiFlutter() {
    extern unsigned char gControllerInputsHeld[];
    if ((mClsnFlags) & (PLAYER_CLSN_CEILING | PLAYER_CLSN_HEAD_BONK)) {
        ChangeState(St_Fall);
        return;
    }

    if ((mStateStep) != 0) {
        if ((gControllerInputs[gActivePlayerSlot].held) & PLAYER_INPUT_JUMP) {
            if ((mClsnFlags) & PLAYER_CLSN_CEILING) {
                mSpeed.y = -FX32_CONST(32);
            }
            mLoopingSoundHandle =
                PlayCharVoiceLong(mLoopingSoundHandle, mCharacter, NCS_SE_VO_STRADDLE, &mCamSpacePos, 0);
            mHorzSpeed = FX_MUL(mHorzSpeed, FX32_CONST(0.9375));
            if ((mSpeed.y) < 0) {
                int *p = (&mSpeed.y);
                *p = *p + FX32_CONST(0.75);
            } else {
                int *p = (&mSpeed.y);
                *p = *p + FX32_CONST(1);
            }
            if ((mSpeed.y) < FX32_CONST(17)) {
                return;
            }
        }
        mStateStep = 0;
        mStateWork = 0;
        SetAnim(PLAYER_ANIM_LAND, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
        return;
    }

    mVertAccel = ScaleGravityByCharFactor(-FX32_CONST(4.0));
    if ((mSpeed.y) >= 0) {
        mVertAccel = -FX32_CONST(8);
        if ((gControllerInputs[gActivePlayerSlot].held) & PLAYER_INPUT_JUMP) {
            mVertAccel = ScaleGravityByCharFactor(-FX32_CONST(3.0));
        }
        return;
    }

    if ((mSpeed.y) >= -FX32_CONST(8)) {
        return;
    }

    if ((gControllerInputs[gActivePlayerSlot].held) & PLAYER_INPUT_JUMP) {
        if ((mStateWork) == 1) {
            mStateStep = 1;
            mVertAccel = 0;
            SetAnim(PLAYER_ANIM_RUN, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
            dExtFrameCtrl_c &anim = *mModels.mBodyModels[GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0)];
            anim.speed = FX32_CONST(4);
        }
    }
}

// leftover: member form DIFFs
extern "C" {
/* Luigi's air handler: holding B while falling plays the scuttle and cuts gravity. */
void Player_UpdateLuigiScuttle(daPly_c *player) {
    extern unsigned char gControllerInputsHeld[];
    player->mVertAccel = -FX32_CONST(4);
    player->mTerminalVelocity = -FX32_CONST(75);
    if ((player->mSpeed.y) >= 0) {
        player->mVertAccel = -FX32_CONST(8);
        if ((gControllerInputs[gActivePlayerSlot].held) & PLAYER_INPUT_JUMP) {
            player->mVertAccel = -FX32_CONST(3.25);
        }
    }
    if ((player->mSpeed.y) >= 0) {
        return;
    }
    if ((gControllerInputs[gActivePlayerSlot].held) & PLAYER_INPUT_JUMP) {
        player->SetAnim(PLAYER_ANIM_RUN, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
        dExtFrameCtrl_c &anim =
            *player->mModels.mBodyModels[player->GetBodyModelID(player->param1 & PLAYER_PARAM_CHAR_MASK, 0)];
        anim.speed = FX32_CONST(4);
        player->mLoopingSoundHandle = PlayCharVoiceLong(player->mLoopingSoundHandle, player->mCharacter,
                                                    NCS_SE_VO_STRADDLE, &player->mCamSpacePos, 0);
        if ((player->mHasWings) != 0) {
            player->mVertAccel = player->ScaleGravityByCharFactor(-FX32_CONST(4.0)) >> 1;
            player->mTerminalVelocity = -FX32_CONST(37.5);
        } else {
            player->mVertAccel = player->ScaleGravityByCharFactor(-FX32_CONST(4.0));
        }
    } else if (player->IsAnim(PLAYER_ANIM_RUN) != 0) {
        player->SetAnim(PLAYER_ANIM_LAND, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
    }
}
}

// leftover: member form DIFFs
extern "C" {
/* Mario's and Wario's air handler: hold-jump gravity and the wing glide. */
void Player_UpdateJumpGravity(daPly_c *player) {
    extern unsigned char gControllerInputsHeld[];
    player->mVertAccel = player->ScaleGravityByCharFactor(-FX32_CONST(4.0));
    player->mTerminalVelocity = -FX32_CONST(75);
    if (player->mSpeed.y >= 0) {
        player->mVertAccel = -FX32_CONST(8);
        if (gControllerInputs[gActivePlayerSlot].held & PLAYER_INPUT_JUMP)
            player->mVertAccel = -FX32_CONST(3.25);
    }
    if (player->mSpeed.y >= 0)
        return;
    if (player->mJumpComboStage == JUMP_COMBO_DOUBLE)
        player->SetAnim(PLAYER_ANIM_2JMP2, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
    if ((gControllerInputs[gActivePlayerSlot].held & PLAYER_INPUT_JUMP) == 0)
        return;
    if (player->mHasWings == 0)
        return;
    player->mVertAccel = -FX32_CONST(2);
    player->mTerminalVelocity = -FX32_CONST(37.5);
}
}

int daPly_c::St_Jump_Main() {
    extern u16 gControllerInputsPressed[];
    extern void (daPly_c::*sCharacterAirHandlers[])();
    ((BgChEvt *)&mMeshClsn)->NotifyCeilingHitFromUnderneath(this);
    UpdateAirMovement(FX32_CONST(0.8125), FX32_CONST(0.5));

    if (mIsAirborne == 0) {
        if (mStateTimer != 0) {
            mStateFlags |= PLAYER_SF_JUMP_BUFFERED;
        }
        this->ChangeState(St_Land);
    } else {
        {
            if (gControllerInputs[gActivePlayerSlot].cnt != 0) {
                gControllerInputs[gActivePlayerSlot].cnt = 5; // keeps the stick counter at 5 while it is running
            }
            if (gControllerInputs[gActivePlayerSlot].pressed & PLAYER_INPUT_JUMP) {
                mStateTimer = 5; // refilled to 5 on every jump press
            }
        }

        if (CheckAirCancels())
            return 1;

        if (mJumpComboStage == JUMP_COMBO_TRIPLE) {
            mVertAccel = -FX32_CONST(4);
            mTerminalVelocity = -FX32_CONST(75);
            if (mSpeed.y >= 0) {
                mVertAccel = -FX32_CONST(3.25);
            }

            {
                dExtFrameCtrl_c &anim = *mModels.mBodyModels[GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0)];
                u32 w = anim.currFrame;
                u16 t = (u16)(w >> 12);
                if (t == 4 || t == 0x18 || t == 0x2c) { // the swing sound plays at frames 4, 24 and 44 of the anim
                    Sound::PlayBank0(NCS_SE_PT_ROLL_SWING, mCamSpacePos);
                }
            }
        } else {
            int idx = param1;
            if (mIsMega != 0) {
                idx = 0;
            }
            (this->*sCharacterAirHandlers[idx])();
        }
    }

    AdvanceAnims();
    return 1;
}

/* Entering the jump state. Two guards get first refusal. Then the triple-jump
 * combo stage advances (mod 3) if the combo timer is still running, and is
 * reset by any of: sinking deeper than 0x1000, carrying something, being mega,
 * or -- at stage 2 without wings -- not running fast enough. Wings at stage 2
 * divert to a different state entirely; otherwise the per-stage launch speed
 * and animation are looked up by stage, speed is scaled by 0.8, quartered on a
 * sharp turn, and zeroed if a ledge check fires.
 */
/* launch speed, by combo stage */
/* jump animation, by combo stage */
/* the winged-jump state */
int daPly_c::St_Jump_Init() {

    mJumpedFromQuicksand = 0;
    if (TrySteepJump() != 0)
        return 1;
    if (TryQuicksandJump() != 0)
        return 1;

    mIsInAirState = 1;
    mIsFallScreaming = 0;
    if (mJumpComboTimer == 0) {
        mJumpComboStage = JUMP_COMBO_SINGLE;
    } else {
        mJumpComboStage = (mJumpComboStage + 1) % (JUMP_COMBO_TRIPLE + 1);
    }

    if (mSinkDepth > FX32_CONST(1) || IsHoldingObject(this))
        mJumpComboStage = JUMP_COMBO_SINGLE;

    if (mIsMega != 0)
        mJumpComboStage = JUMP_COMBO_SINGLE;

    if (mJumpComboStage == JUMP_COMBO_TRIPLE && mHasWings == 0) {
        if (mHorzSpeed <= ScaleByCharFactor(FX32_CONST(20)))
            mJumpComboStage = JUMP_COMBO_SINGLE;
    }

    mIsAirborne = 1;
    mLandSoundPlayed = 0;
    if (mHasWings == 1 && mJumpComboStage == JUMP_COMBO_TRIPLE) {
        mStateStep = 0;
        this->ChangeState(St_Fly);
    } else {
        int v = sJumpComboSpeeds[mJumpComboStage] + (mHorzSpeed >> 2);
        if (mIsMega != 0) {
            SetVertSpeedByCharFactor(FX_MUL(v, FX32_CONST(1.25)));
        } else {
            SetVertSpeedByCharFactor(v);
        }
        ApplyQuicksandToJump();
        if (mIsMega == 0) {
            this->SetAnim(sJumpComboAnims[mJumpComboStage], PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
        } else {
            this->SetAnim(PLAYER_ANIM_SU_JUMP, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
        }
        if (mHorzSpeed > ScaleByCharFactor(FX32_CONST(100))) {
            mHorzSpeed = ScaleByCharFactor(FX32_CONST(100));
        }
    }

    mStateWork = 0;
    if (param1 == PLAYER_CHAR_YOSHI) {
        if (mJumpComboStage != JUMP_COMBO_TRIPLE)
            mStateWork = 1;
    }

    mStateStep = 0;
    mStateArg = 0;
    mUnusedJumpWord = 0;
    PlayJumpSound(mJumpComboStage);

    mHorzSpeed = FX_MUL(mHorzSpeed, 0xccc); // 0xccc is 0.8 as fx32, truncated

    if (AngleDiff(mPrevAngle.y, mAngle.y) >= DEG(90)) {
        mHorzSpeed >>= 2;
    }

    if (IsWallAhead(0x64, 0x32) != 0) { // wall probe: 100 units ahead, 50 up
        mStateFlags |= PLAYER_SF_NO_WALL_SLIDE;
        mHorzSpeed = 0;
    }
    return 1;
}

/* recovered: shared common types */

void daPly_c::PlayLandVoice() {
    Sound::PlayCharVoice(this->mCharacter, NCS_SE_VO_LAND_H, this->mCamSpacePos);
}

extern "C" {
inline int inline_fn(int *state) {
    return RandomIntInternal(state);
}
}

void daPly_c::PlayJumpSound(int jumpStage) {
    extern LevelRng sPlayerRng;
    if ((mIsMetal) == 0) {
        Sound::PlayBank0((mGroundSoundType) + NCS_SE_PT_JUMP_NOCODE, mCamSpacePos);
    } else {
        Sound::PlayBank0(NCS_SE_PT_METAL_JUMP, mCamSpacePos);
    }
    int voice = (jumpStage * 2) + (inline_fn(&sPlayerRng.value) & 1);
    Sound::PlayCharVoice(mCharacter, sJumpVoices[voice], mCamSpacePos);
}

int daPly_c::CheckAirCancels() {
    extern u16 gControllerInputsPressed[];
    u16 buttons;
    dActor_c *held;

    if (TryResumeMouthful())
        return 1;

    buttons = gControllerInputs[gActivePlayerSlot].pressed;
    if (buttons & PLAYER_INPUT_CROUCH) {
        if (IsState(St_SideFlip)) {
            mAngle.y = mAngle.y + DEG(180);
        }
        if (HasSwallowableMouthObj()) {
            ChangeState(St_Swallow);
        } else {
            ChangeState(St_GroundPound);
        }
        return 1;
    }

    if (buttons & PLAYER_INPUT_ATTACK) {
        held = mHeldObj;
        if (IsHoldingObject(this)) {
            if (!IsFlagSet(held, ACTOR_FLAG_NOT_THROWABLE)) {
                ChangeState(St_Throw);
            }
            return 1;
        }

        if (IsState(St_Jump) && mJumpComboStage != JUMP_COMBO_TRIPLE) {
            if (BeginAttack())
                return 1;
        } else {
            if (IsState(St_Fall) || IsState(St_HeadstandJump) ||
                IsState(St_SlideKickRecover) || IsState(St_BackFlip) ||
                IsState(St_LongJump) || IsState(St_WaterJump))
                return 0;

            if (IsState(St_SideFlip)) {
                mAngle.y = mAngle.y + DEG(180);
            }
            mPrevAngle.y = mAngle.y;

            if (mIsMega == 0) {
                if (param1 == PLAYER_CHAR_YOSHI) {
                    ChangeState(St_YoshiPower);
                } else {
                    ChangeState(St_Dive);
                }
            } else {
                mPunchKickStep = PUNCH_KICK_STEP_KICK;
                ChangeState(St_PunchKick);
            }

            mAngle.y = mPrevAngle.y;
            return 1;
        }
    }
    return 0;
}

void daPly_c::UpdateAirMovement(int accel, int decel) {
    extern s16 gControllerInputsMag[];
    int targetSpeed;

    if (param1 == PLAYER_CHAR_LUIGI)
        accel <<= 1;

    if (gControllerInputs[gActivePlayerSlot].mag != 0) {
        if (mClsnFlags & PLAYER_CLSN_WALL) {
            int t = cstd::atan2(mWallNormal.x, mWallNormal.z);
            if (AngleDiff((s16)(t + DEG(180)), mPrevAngle.y) < DEG(45)) {
                if (mHorzSpeed >= FX32_CONST(3))
                    mHorzSpeed = FX32_CONST(3);
            }
        }
        if (IsState(St_LongJump)) {
            targetSpeed = ScaleByCharFactor(FX32_CONST(60));
            s16 yawDiff = AngleDiff(mDesiredAngleY, mAngle.y);
            yawDiff = yawDiff + DEG(90);
            s16 cosine = FX_SinCosTable_[((u16)yawDiff >> 4) * 2];
            targetSpeed = FX_MUL(targetSpeed, cosine);
            if (targetSpeed < 0)
                targetSpeed = -targetSpeed;
            if (targetSpeed < FX32_CONST(10))
                targetSpeed = FX32_CONST(10);
        } else {
            targetSpeed = ScaleByStickMag(ScaleByCharFactor(FX32_CONST(33)), ScaleByCharFactor(FX32_CONST(10)));
        }

        s16 targetYaw = mDesiredAngleY;
        if (mHorzSpeed != 0) {
            if (AngleDiff(mPrevAngle.y, targetYaw) > DEG(135)) {
                targetYaw = targetYaw + DEG(180);
                targetSpeed = -targetSpeed;
            }
            ApproachAngle(&mPrevAngle.y, targetYaw, 0x10, DEG(1.40625), 0); // turn 1/16 of the gap, at most 1.40625 degrees
        } else {
            mPrevAngle.y = targetYaw;
        }
    } else {
        targetSpeed = 0;
        accel = decel;
    }

    ApproachLinear(mHorzSpeed, targetSpeed, accel);

    if (AngleDiff(mPrevAngle.y, mAngle.y) < DEG(90))
        return;

    if (mHorzSpeed >= FX32_CONST(16))
        mHorzSpeed -= FX32_CONST(2);
}

void daPly_c::ApplyQuicksandToJump() {
    if (mSinkDepth <= FX32_CONST(1))
        return;
    if (mQuicksandJumpTimer == 0) {
        mSpeed.y = FX_MUL(mSpeed.y, FX32_CONST(0.5625));
        mHorzSpeed >>= 1;
        mJumpedFromQuicksand = 1;
    } else {
        if (mSinkDepth < FX32_CONST(11))
            mSinkDepth = FX32_CONST(11);
    }
}

int daPly_c::TryQuicksandJump() {
    if (mSinkDepth < FX32_CONST(11))
        return 0;
    ChangeState(St_JumpQuicksand);
    return 1;
}

/* Called by the St_BackFlip, St_LongJump and St_SideFlip inits: a Mega player (mIsMega) cannot
 * flip, so it switches to St_Jump and returns 1; otherwise 0. */
int daPly_c::TryMegaJump() {
    if (mIsMega == 0)
        return 0;
    ChangeState(St_Jump);
    return 1;
}

int daPly_c::TrySteepJump() {
    int thr;
    if (IsFacingDownhill())
        return 0;
    switch (GetFloorClass()) {
    case FLOOR_CLASS_VERY_SLIPPERY_A:
    case FLOOR_CLASS_VERY_SLIPPERY_B:
        thr = SLIDE_FLAT_NORMAL_Y_VERY_SLIPPERY;
        break;
    case FLOOR_CLASS_SLIPPERY:
        thr = SLIDE_FLAT_NORMAL_Y_SLIPPERY;
        break;
    default:
        thr = SLIDE_FLAT_NORMAL_Y_DEFAULT;
        break;
    case FLOOR_CLASS_GRIPPY_A:
    case FLOOR_CLASS_GRIPPY_B:
        thr = SLIDE_FLAT_NORMAL_Y_DEFAULT;
        break;
    }
    if (mFloorNormal.y > thr)
        return 0;
    ChangeState(St_SlopeJump);
    return 1;
}

int daPly_c::CheckFallDamage() {
    extern dCamera_c *gCamera;
    int fallHeight;

    fallHeight = mPeakY - mPos.y;
    ShakeCameraOnWarioLanding();

    if (WasState(&St_Spin) != 0 || WasState(&St_CrazedCrate) != 0 || mIsMega != 0)
        return 0;

    if (TryEnterBigFallLanding() != 0)
        return FALL_CHECK_BIG_LANDING;

    if (fallHeight > FX32_CONST(3000)) {
        mStateStep = HURT_KIND_BIG;
        mHurtDamage = 0;
        ChangeState(St_Hurt);

        if (TakeDamage(PLAYER_FALL_DAMAGE_BIG * PLAYER_HEALTH_UNIT, 1) != 0) {
            {
                u8 *p = &mStateStep;
                *p &= 1;
            }
            ChangeState(St_DeadHit);
            return 1;
        }

        gCamera->ShakeFromPoint(&mPos, FX32_CONST(2000));
        mIsFallScreaming = 0;
        Sound::PlayCharVoice(mCharacter, NCS_SE_VO_DAMAGE_H, mCamSpacePos);
    } else if (fallHeight > FX32_CONST(1150)) {
        if (FloorIsSlippery() == 0) {
            if (TakeDamage(PLAYER_FALL_DAMAGE_MEDIUM * PLAYER_HEALTH_UNIT, 1) != 0) {
                if (IsState(St_Hurt) != 0) {
                    {
                        u8 *p = &mStateStep;
                        *p &= 1;
                    }
                    ChangeState(St_DeadHit);
                } else {
                    Die(PLAYER_DEATH_KNOCKED_DOWN);
                }
                return 1;
            }

            StartScaleAnim(1);
            mSpeed.y = 0;
            gCamera->ShakeFromPoint(&mPos, FX32_CONST(2000));
            mIsFallScreaming = 0;
            Sound::PlayCharVoice(mCharacter, NCS_SE_VO_DAMAGE_H, mCamSpacePos);
        }
    }

    mPeakY = mPos.y;
    return 0;
}

int daPly_c::TryEnterBigFallLanding() {
    signed char c = gCurrentSublevel;

    if (c == SUBLEVEL_SNOW_LAND || c == SUBLEVEL_SNOW_MT || c == SUBLEVEL_DESERT_LAND || c == SUBLEVEL_RAINBOW_MARIO) {
        int val = mSurfaceType;
        if (val == SURFACE_TYPE_LAVA || val == 0xe) { // 0xe has no name in CLPS.h; treated like lava here
            return 0;
        }

        if (!mMeshClsn.IsOnGround()) {
            return 0;
        }

        dBgPi *cr = mMeshClsn.GetFloorResult();
        if (cr->GetClsnID() != -1) {
            if (dActor_c::FindWithID(cr->GetClsnID()) != 0) {
                return 0;
            }
        }

        int diff = mPeakY - mPos.y;
        if (diff > FX32_CONST(1000) && mFloorNormal.y >= FX32_CONST(0.866)) {
            mStateStep = 0;
            if (IsState(St_Dive)) {
                mStateStep = 1;
            } else if (IsState(St_GroundPound)) {
                mStateStep = 2; // stuck after a ground pound (1 after a dive, 0 otherwise)
            } else {
                if (WasState(&St_SideFlip)) {
                    mAngle.y = mPrevAngle.y;
                }
            }

            mStateArg = 0;
            if (c == SUBLEVEL_DESERT_LAND) {
                mStateArg = 1;
            } else if (c == SUBLEVEL_RAINBOW_MARIO) {
                mStateArg = 2; // Rainbow Mario stage (1 in Desert Land)
            }

            ChangeState(St_StuckInGround);
            return 1;
        }
    }
    return 0;
}

void daPly_c::ShakeCameraOnWarioLanding() {
    extern dCamera_c *gCamera;
    if (param1 != PLAYER_CHAR_WARIO)
        return;
    if (mPeakY - mPos.y < FX32_CONST(400))
        return;
    gCamera->ShakeFromPoint(&mPos, FX32_CONST(800));
}

struct Player3078 { char p[0x400]; };
int daPly_c::WasState(void *s) {
    return mPrevState == s;
}

/* Five instructions, and every one of them is in the source now:
     ldr r0, [r0, #0x370]   -> mState
     cmp r0, r1             -> == &state
     moveq r0, #1 / movne r0, #0
     bx lr
   The moveq/movne pair is the compiler normalising to a truth value, which is
   what makes bool the honest return type rather than int -- contrast the
   dBgCh_Actr accessors, which return a raw mask straight out of an `and`.

   The parameter is a reference, so the caller passes an address and this
   compares pointer identity: two distinct State objects with identical
   contents are NOT the same state. That is the whole semantic. */
bool daPly_c::IsState(daPly_c::State &state) {
    return mState == &state;
}

/* The parameter is a REFERENCE -- the ROM name says RNS_5StateE -- so it is
 * taken as one and bound to a local pointer, leaving every expression in the
 * body exactly as it was.
 */

int daPly_c::ChangeState(daPly_c::State &state) {
    extern dCamera_c *gCamera;
    daPly_c::State *newState = &state;
    mRequestedState = newState;

    {
        daPly_c::State *cur;
        int ok;
        /* Test the pointer-to-member itself, not `*(void**)&cur->mCleanup`:
           taking the ADDRESS of one makes mwcc materialise the whole 8-byte
           pmf first and costs 4 words. */
        cur = mState;
        if (cur == 0)
            ok = 1;
        else if (cur->mCleanup == 0)
            ok = 1;
        else
            ok = (this->*(cur->mCleanup))();
        if (!ok) return 0;
    }

    if (mState == &St_NoControl
        && (unsigned short)(mStateFlags & PLAYER_SF_RELEASE_NO_CONTROL) == 0
        && mIsNoControl != 0
        && newState != &St_Walk
        && newState != &St_Swim
        && newState != &St_MetalWaterGround
        && newState != &St_NoControl)
    {
        return 0;
    }

    if (IsHoldingObject(this)) {
        if (newState == &St_Walk) {
            mStateStep = 1;
            newState = &St_HoldLight;
        }
    }

    mLoopingSoundHandle = 0;
    mParticle3 = 0;
    mParticle2 = mParticle3;
    mParticle1 = mParticle2;

    mPrevState = mState;
    mState = newState;

    mHideShadow = 0;
    mIsBodyClsnEnabled = 1;
    mSkipGroundUpdate = 0;

    mModelOffsetZ = 0;
    mModelOffsetY = mModelOffsetZ;

    mIsInAirState = 0;
    mTongueHitDist = 0;

    mAngle.z = 0;
    mAngle.x = mAngle.z;

    mIsControlDisabled = 0;
    mDetectWater = 0;
    mAttackClashed = 0;

    mStateFlags &= ~PLAYER_SF_NO_WALL_SLIDE;

    {
        int v1 = FX32_CONST(4); // mVertAccel magnitude
        int v2 = FX32_CONST(75);
        v1 = -v1;
        v2 = -v2;
        mVertAccel = v1;
        mTerminalVelocity = v2;
    }

    mStateTimer = 0;

    ClearBraking();

    mIsTakingDamage = 0;
    ClearNoControl();

    ResetHeadAndSpineRot();

    if (gCamera != 0) {
        gCamera->SetDefaultState(mPlayerNo);
    }

    {
        daPly_c::State *s = mState;
        if (s->mInit == 0)
            return 1;
        return (this->*(s->mInit))();
    }
}

/* _020bdef0, _020bdd9c, _020e032c and __cxa_vec_delete come from decl_common.h
   above; redeclaring one here with `char *` where that header says `void *`
   is not a redeclaration but an attempt to overload a C-linkage name, which
   mwccarm rejects outright. EndMega is a daPly_c member now and
   comes from daPly_c.h. */

int daPly_c::CleanupResources() {
    void UnloadSilverStarAndNumber(void);
    void UnloadKeyModels(int n);
    extern AnimFile gYHeadEatOutAnimationFile;
    extern AnimFile gBMarioStartAnimationFile;
    extern AnimFile gYHeadEatAnimationFile;
    int i;

    EndMega();
    EndVanish();
    EndMetal();
    EndWings();
    for (i = 0; i < PLAYER_MODEL_SETS; i++) {
        int j;
        if (mModels.mBodyModels[i] != 0)
            delete mModels.mBodyModels[i];
        if (mModels.mHeadModels[i] != 0)
            delete mModels.mHeadModels[i];
        j = i + PLAYER_HEAD_NOCAP_BASE;
        if (mModels.mHeadModels[j] != 0)
            delete mModels.mHeadModels[j];
        {
            int *q = mModels.mBodyTexParams[i];
            if (q != 0)
                ::operator delete[]((void *)q);
            q = mModels.mHeadTexParams[i];
            if (q != 0)
                ::operator delete[]((void *)q);
            q = mModels.mHeadTexParams[j];
            if (q != 0)
                ::operator delete[]((void *)q);
        }
    }
    if (mModels.mBodyModels[PLY_BODY_MODEL_METAL] != 0)
        delete mModels.mBodyModels[PLY_BODY_MODEL_METAL];
    if (mModels.mSleepBubbleModel != 0)
        delete mModels.mSleepBubbleModel;
    {
        if (mTrailPos != 0)
            delete[] mTrailPos;
        if (mTrailFlags != 0)
            ::operator delete[](mTrailFlags);
        if (mHeldObjQueue != 0)
            ::operator delete[]((void *)mHeldObjQueue);
    }
    ((gPlayerAnimFiles[mCharFileBase + (param1 & PLAYER_CHAR_INDEX_MASK)]))->Release();
    if (IsVsMode())
        ReleaseVsAnimFiles();
    gMarioModelFile.Release();
    gLuigiModelFile.Release();
    gWarioModelFile.Release();
    gYoshiModelFile.Release();
    gMarioHeadCapModelFile.Release();
    gLuigiHeadCapModelFile.Release();
    gWarioHeadCapModelFile.Release();
    gMarioHeadNocapModelFile.Release();
    gLuigiHeadNocapModelFile.Release();
    gWarioHeadNocapModelFile.Release();
    gYoshiHeadModelFile.Release();
    gYoshiHeadFillModelFile.Release();
    gCarryPoseAnimationFile.Release();
    gWCarryPoseAnimationFile.Release();
    gYHeadEatOutAnimationFile.Release();
    gYHeadEatAnimationFile.Release();
    gYHeadEatFailAnimationFile.Release();
    gYHeadEatSuccessAnimationFile.Release();
    gWingFlutterAnimationFile.Release();
    gTxWaitTexSeqFile.Release();
    gTxSdownTexSeqFile.Release();
    gTxBkdwnTexSeqFile.Release();
    gTxJfdwnTexSeqFile.Release();
    gTxFirejmpTexSeqFile.Release();
    gTxFjpendTexSeqFile.Release();
    gLTxWaitTexSeqFile.Release();
    gLTxSdownTexSeqFile.Release();
    gLTxBkdwnTexSeqFile.Release();
    gLTxJfdwnTexSeqFile.Release();
    gLTxFirejmpTexSeqFile.Release();
    gLTxFjpendTexSeqFile.Release();
    gWTxWaitTexSeqFile.Release();
    gWTxSdownTexSeqFile.Release();
    gWTxBkdwnTexSeqFile.Release();
    gWTxJfdwnTexSeqFile.Release();
    gWTxFirejmpTexSeqFile.Release();
    gWTxFjpendTexSeqFile.Release();
    gYTxWaitTexSeqFile.Release();
    gYTxSdownTexSeqFile.Release();
    gYTxBkdwnTexSeqFile.Release();
    gYTxJfdwnTexSeqFile.Release();
    gYTxFirejmpTexSeqFile.Release();
    gYTxFjpendTexSeqFile.Release();
    gLTxBodytransTexSeqFile.Release();
    gLTxHeadtransTexSeqFile.Release();
    if (!IsVsMode()) {
        gNumberModelFile.Release();
        gBig1upNumberModelFile.Release();
        gAbukuModelFile.Release();
        gBMarioStartAnimationFile.Release();
        gNCarryPoseAnimationFile.Release();
        gTxGasWaitTexSeqFile.Release();
        gTxDamageWaitTexSeqFile.Release();
        gTxDamageStartTexSeqFile.Release();
        gTxSleepWaitTexSeqFile.Release();
        gTxSleepStartTexSeqFile.Release();
        gTxSleepEndTexSeqFile.Release();
        gTxSleepToLieTexSeqFile.Release();
        gTxLieWaitTexSeqFile.Release();
        gTxLieEndTexSeqFile.Release();
        gTxReturnDownTexSeqFile.Release();
        gTxEdKissToPoseTexSeqFile.Release();
        gTxEdKissWaitTexSeqFile.Release();
        gLTxGasWaitTexSeqFile.Release();
        gLTxDamageWaitTexSeqFile.Release();
        gLTxDamageStartTexSeqFile.Release();
        gLTxSleepWaitTexSeqFile.Release();
        gLTxSleepStartTexSeqFile.Release();
        gLTxSleepEndTexSeqFile.Release();
        gLTxSleepToLieTexSeqFile.Release();
        gLTxLieWaitTexSeqFile.Release();
        gLTxLieEndTexSeqFile.Release();
        gLTxReturnDownTexSeqFile.Release();
        gLTxEdAmazedTexSeqFile.Release();
        gWTxGasWaitTexSeqFile.Release();
        gWTxDamageWaitTexSeqFile.Release();
        gWTxDamageStartTexSeqFile.Release();
        gWTxSleepWaitTexSeqFile.Release();
        gWTxSleepStartTexSeqFile.Release();
        gWTxSleepEndTexSeqFile.Release();
        gWTxSleepToLieTexSeqFile.Release();
        gWTxLieWaitTexSeqFile.Release();
        gWTxLieEndTexSeqFile.Release();
        gWTxReturnDownTexSeqFile.Release();
        gWTxEdAmazedTexSeqFile.Release();
        gYTxGasWaitTexSeqFile.Release();
        gYTxDamageWaitTexSeqFile.Release();
        gYTxDamageStartTexSeqFile.Release();
        gYTxSleepWaitTexSeqFile.Release();
        gYTxSleepStartTexSeqFile.Release();
        gYTxSleepEndTexSeqFile.Release();
        gYTxSleepToLieTexSeqFile.Release();
        gYTxLieWaitTexSeqFile.Release();
        gYTxLieEndTexSeqFile.Release();
        gYTxReturnDownTexSeqFile.Release();
    }
    if (mLoadedResourceFlags & PLAYER_RES_SILVER_STARS)
        UnloadSilverStarAndNumber();
    if (mLoadedResourceFlags & PLAYER_RES_MARIO_CAP)
        gMarioCapModelFile.Release();
    if (mLoadedResourceFlags & PLAYER_RES_LUIGI_CAP)
        gLuigiCapModelFile.Release();
    if (mLoadedResourceFlags & PLAYER_RES_WARIO_CAP)
        gWarioCapModelFile.Release();
    if (mLoadedResourceFlags & PLAYER_RES_KEY_MODELS)
        UnloadKeyModels(mKeyModelId);
    if (!IsVsMode()) {
        if (mLoadedResourceFlags & PLAYER_RES_POWERUP_MODELS) {
            gBMarioAllModelFile.Release();
            gWingModelFile.Release();
            gWarioMetalModelFile.Release();
        }
    } else {
        gWingModelFile.Release();
    }
    if (mLoadedResourceFlags & PLAYER_RES_OTHER_CHAR_ANIMS) {
        u32 idx = mHatCharacter;
        if (idx == param1)
            idx = mPrevCharacter;
        ((gPlayerAnimFiles[mCharFileBase + idx]))->Release();
    }
    return 1;
}

/* Vtable slot 12. Empty override; daPly_c does nothing when marked for destruction.
 */
void daPly_c::OnPendingDestroy() {}

int daPly_c::Render() {
    struct VObj {
        virtual void d00();
        virtual void d04();
        virtual void d08();
        virtual void d0c();
        virtual void d10();
        virtual void m14(void* a);
        virtual void m18(void* a, void* b);
    };
    extern Matrix4x3 gScratchMtx;
    if (IsVsMode()) {
        if (gSessionSlotPresent[mPlayerNo] == 0)
            return 1;
    }
    if (this->IsState(St_Electrocute)) {
        if (mInvincibleTimer & PLAYER_INVINCIBLE_BLINK_BIT)
            return 1;
    } else {
        if (mInvincibleTimer & 1)
            return 1;
    }
    if (mOpacity == 0)
        return 1;
    if (!(mFlags & MFLAG_FAR_AWAY)) {
        dExtAnm2Model_c *bodyMdl;
        int i;
        bodyMdl = mModels.mBodyModels[this->GetBodyModelID(mBodyModelId, 1)];
        if (mIsBalloon == 0) {
            bodyMdl->ApplyOpacity(mOpacity, 0);
            {
                if (IsVsMode()) {
                    if (param1 == PLAYER_CHAR_YOSHI) {
                        int *p = (int *)(int)&bodyMdl->data;
                        BMD_File *hdr = (BMD_File *)p[0];
                        BMD_Material *rec = (BMD_Material *)p[1];
                        u32 i2;
                        for (i2 = 0; i2 < hdr->numMaterials; i2++) {
                            rec->texImageParam = mVsYoshiMaterialParam;
                            rec++;
                        }
                    }
                }
            }
            bodyMdl->dExtSimpleModel_c::Render(&mScale);
            if (param1 == PLAYER_CHAR_LUIGI) {
                mModels.mTexSeqPlayer[0].Update(mModels.mBodyModels[1]->data);
                mModels.mTexSeqPlayer[0].currFrame = mPlayerTexFrame << 12;
            }
            Player_RenderMirrorReflection(bodyMdl, &mScale, mOpacity);
            if (mDrawnHasWings != 0) {
                mModels.mAnmModel2.ApplyOpacity(mOpacity, 0);
                if (mBodyModelId == PLAYER_MODEL_INDEX_YOSHI) {
                    Matrix4x3_FromTranslation(&gScratchMtx, -FX32_CONST(1.7), -FX32_CONST(0.4), 0);
                    Matrix4x3_ApplyInPlaceToRotationZ(&gScratchMtx, DEG(90));
                    MTX_Concat43(&gScratchMtx, &bodyMdl->data.transforms[PLY_BONE_SPINE], &gScratchMtx);
                    ((VObj *)((char *)&mModels.mAnmModel2))->m18(&gScratchMtx, &mScale);
                } else {
                    mModels.mAnmModel2.Virtual18((u32)&bodyMdl->data.transforms[PLY_BONE_HEAD], &mScale);
                }
            }
        } else {
            mModels.mAnmModel1.ApplyOpacity(mOpacity, 0);
            mModels.mAnmModel1.Render(&mScale);
        }
        i = GetHeadModelID(mBodyModelId, 1);
        {
            dExtSimpleModel_c *mdl4 = mModels.mHeadModels[i];
            if (mdl4 != 0 && i != PLY_HEAD_MODEL_METAL && i != PLY_HEAD_MODEL_BALLOON) {
                mdl4->ApplyOpacity(mOpacity, 0);
                {
                    if (IsVsMode()) {
                        if (param1 == PLAYER_CHAR_YOSHI) {
                            int *p = (int *)(int)&mModels.mHeadModels[i]->data;
                            BMD_File *hdr = (BMD_File *)p[0];
                            BMD_Material *rec = (BMD_Material *)p[1];
                            u32 i2;
                            for (i2 = 0; i2 < hdr->numMaterials; i2++) {
                                rec->texImageParam = mVsYoshiMaterialParam;
                                rec++;
                            }
                        }
                    }
                }
                if (i == PLAYER_MODEL_INDEX_YOSHI) {
                    mModels.mHeadModels[i]->dExtSimpleModel_c::Render(&mScale);
                } else {
                    Matrix4x3 *dst = mModels.mHeadModels[i]->data.transforms;
                    Matrix4x3 *src = &bodyMdl->data.transforms[PLY_BONE_HEAD];
                    *dst = *src;
                    ((VObj *)(char *)mModels.mHeadModels[i])->m14(&mScale);
                }
                if (param1 == PLAYER_CHAR_LUIGI) {
                    mModels.mTexSeqPlayer[1].Update(mModels.mHeadModels[1]->data);
                    mModels.mTexSeqPlayer[1].currFrame = mPlayerTexFrame << 12;
                }
                if (IsChangingCap() == 0) {
                    mModels.mTexSeqBody[mBodyModelId].Update(mModels.mHeadModels[i]->data);
                }
                Player_RenderMirrorReflection((dExtSimpleModel_c *)(char *)mModels.mHeadModels[i], &mScale,
                                    mOpacity);
                if (HasSleepBubble()) {
                    mModels.mSleepBubbleModel->Render(&mSleepBubbleScale);
                }
            }
        }
    }
    return 1;
}

//
/* decl_common.h is deliberately NOT included. This file declares its callees
   concretely -- `const int *`, `unsigned int`, `dExtSimpleModel_c *` -- while the header
   declares the same symbols with generic `void*`/`int`. Under `extern "C"`
   those are not compatible redeclarations but illegal overloads, so the file
   did not compile AT ALL (errors on the MTX_Concat33, ClearMaterialFlags and
   Player_RenderMirrorReflection lines) for as long as the include was here -- which is
   why no gate ever noticed: an uncompilable file is dropped by all of them.
   Only two declarations were ever needed from the header; they are restated
   below under their real names. */
/* The two ov055 data words below are named by the module that declares them. */

extern "C" void Player_RenderMirrorReflection(dExtSimpleModel_c *obj, Vector3 *vec, unsigned int opacity) {
    extern Matrix4x3 gScratchMtx;
    void MTX_Scale43_Veneer(void *m, int sx, int sy, int sz);
    void MTX_Concat33(const Matrix4x3 *a, const Matrix4x3 *b, Matrix4x3 *ab);
    int ip = (gCurrentSublevel == SUBLEVEL_EX_LUIGI);

    if (!ip) {
        if (gCurrentSublevel != SUBLEVEL_CASTLE_2F)
            return;
        if (gCurrentAreaId != 3) // area 3 of the castle 2F
            return;
    }

    if (ip) {
        int ok;
        if (gMirrorLuigiFade == 0 || (gMirrorLuigiFadeDither & 0x20000) != 0) // bit 17 of the dither phase
            ok = 1;
        else
            ok = 0;
        if (!ok) return;
    }

    Matrix4x3 saved;
    Matrix4x3 *src = &obj->mat4x3;
    saved = *src;

    int r0;
    if (ip)
        r0 = 0;
    else
        r0 = 0x1086000;
    int t = r0 >> 3;
    t <<= 1;
    int diff = t - src->t.x;
    src->t.x = diff;

    MTX_Scale43_Veneer(&gScratchMtx, -0x1000, 0x1000, 0x1000);
    MTX_Concat33(src, &gScratchMtx, src);

    obj->ClearMaterialFlags(0x80);
    obj->SetMaterialFlags(0x40);
    obj->dExtSimpleModel_c::Render(vec);
    obj->ApplyOpacity(opacity, 0);
    obj->SetMaterialFlags(0x80);
    obj->ClearMaterialFlags(0x40);

    *src = saved;
}

/* While held by a player or an actor: the pose from its carry matrix. */
int daPly_c::UpdateGrabbedPose() {
    extern Matrix4x3 gScratchMtx;
    Vector3s angs;
    Vector3 v;
    Vector3 tgt;
    daPly_c *p;
    unsigned int n;
    char* m;

    if (mGrabbedByActor == 0)
        return 0;
    if (mGrabbedByActor->mCarryMatrix == 0)
        return 0;

    v.x = 0;
    v.y = 0;
    v.z = 0;
    gScratchMtx = *mGrabbedByActor->mCarryMatrix;
    p = (daPly_c *)mGrabbedByActor;
    if (IsPlayerActor(p)) {
        if (!IsHoldingObject(p))
            return 0;
        if (!IsFlagSet(this, ACTOR_FLAG_CARRIED))
            return 0;
        if ((unsigned int)(((int)p->mCharFileBase >> 2) - 0x6c) <= 1) { // char file groups 0x6c and 0x6d
            tgt.x = -FX32_CONST(3);
            tgt.y = -FX32_ONE;
            tgt.z = -FX32_CONST(4);
            angs.x = -DEG(45);
            angs.y = -DEG(22.5);
            angs.z = -DEG(22.5);
        } else {
            tgt.x = 0;
            tgt.y = -FX32_CONST(3);
            tgt.z = -FX32_CONST(4);
            angs.x = DEG(22.5);
            angs.y = DEG(157.5);
            angs.z = 0;
        }
        ApproachLinear(mStateTarget.x, tgt.x, FX32_CONST(0.25));
        ApproachLinear(mStateTarget.y, tgt.y, FX32_CONST(0.25));
        ApproachLinear(mStateTarget.z, tgt.z, FX32_CONST(0.25));
        ApproachAngle(&mAngle.x, angs.x, 0x10, DEG(22.5), DEG(1.40625)); // 1/16 of the gap, at most 22.5 degrees, at least 1.40625
        ApproachAngle(&mAngle.y, angs.y, 0x10, DEG(22.5), DEG(1.40625)); // same
        ApproachAngle(&mAngle.z, angs.z, 0x10, DEG(22.5), DEG(1.40625)); // same
        Matrix4x3_ApplyInPlaceToTranslation(&gScratchMtx, mStateTarget.x, mStateTarget.y,
                                            mStateTarget.z);
        Matrix4x3_ApplyInPlaceToRotationY(&gScratchMtx, mAngle.y);
        Matrix4x3_ApplyInPlaceToRotationX(&gScratchMtx, mAngle.x);
        Matrix4x3_ApplyInPlaceToRotationZ(&gScratchMtx, mAngle.z);
    } else {
        if (IsActorID(p, daPly_ACTOR_BOMBKING)) {
            Matrix4x3_ApplyInPlaceToTranslation(&gScratchMtx, FX32_CONST(5.5), -FX32_CONST(6.5), -FX32_CONST(2));
            Matrix4x3_ApplyInPlaceToRotationXYZExt(&gScratchMtx, DEG(84.996), DEG(5), -DEG(109.995));
        } else {
            Matrix4x3_ApplyInPlaceToTranslation(&gScratchMtx, FX32_CONST(5.5), FX32_CONST(5), FX32_CONST(11));
            Matrix4x3_ApplyInPlaceToRotationXYZExt(&gScratchMtx, -DEG(8.4375), -DEG(53.4375), 0);
        }
    }
    mShadowMatrix = gScratchMtx;
    v.x = gScratchMtx.t.x;
    v.y = gScratchMtx.t.y;
    v.z = gScratchMtx.t.z;
    mPos.x = v.x << 3;
    mPos.y = v.y << 3;
    mPos.z = v.z << 3;
    mPrevAngle.y = mGrabbedByActor->mAngle.y;
    n = GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0);
    m = (char *)mModels.mBodyModels[n];
    ((dExtSimpleModel_c *)m)->mat4x3 = gScratchMtx;
    mModels.mAnmModel2.mat4x3 = gScratchMtx;
    n = GetHeadModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0);
    if (n != PLY_HEAD_MODEL_METAL && n != PLY_HEAD_MODEL_BALLOON) {
        m = (char *)mModels.mHeadModels[n];
        if (m != 0) {
            ((dExtSimpleModel_c *)m)->mat4x3 = gScratchMtx;
        }
    }
    return 1;
}

void daPly_c::GetShadowSize(int *p1, int *p2) {
    int v;
    int m;
    *p1 = (mModelOffsetY + (mPos.y - mSinkDepth) + FX32_CONST(15)) - mGroundY;
    if (mIsBalloon != 0)
        *p1 -= FX32_CONST(112);
    if (*p1 <= FX32_CONST(1)) *p1 = FX32_CONST(1);
    m = FX32_CONST(100);
    if (mIsMega != 0) {
        m = mScale.y * 100; // mega: 100 units per unit of scale
    } else if (mIsBalloon != 0) {
        m = FX32_CONST(200);
    }
    v = FX_MUL(*p1, FX32_CONST(0.09375));
    *p2 = m - v;
    if (*p2 < FX32_CONST(10)) *p2 = FX32_CONST(10);
    *p1 += FX32_CONST(40);
}

/* Body, head and bubble matrices from mPos and the angles, then the drop shadow. */
void daPly_c::UpdatePlayerMatrices() {
    extern union Matrix4x3 gScratchMtx;
    int depth, radius;

    if (UpdateGrabbedPose() == 0) {
        int y = mModelOffsetY + (mPos.y - mSinkDepth) + FX32_CONST(15);
        if (mIsBalloon != 0)
            y -= FX32_CONST(112);
        Matrix4x3_FromTranslation(&gScratchMtx, mPos.x >> 3, y >> 3, mPos.z >> 3);
        mShadowMatrix = gScratchMtx;

        {
            Vector3 out;
            Vector3 src;
            int offsetZ = mModelOffsetZ;
            src.y = mModelOffsetY - mSinkDepth;
            src.z = offsetZ;
            src.x = 0;
            Vec3_RotateYAndTranslate(&out, &mPos, mAngle.y, &src);
            Matrix4x3_FromTranslation(&gScratchMtx, out.x >> 3, out.y >> 3, out.z >> 3);
        }

        Matrix4x3_ApplyInPlaceToRotationY(&gScratchMtx, mAngle.y);
        Matrix4x3_ApplyInPlaceToRotationX(&gScratchMtx, mAngle.x);
        Matrix4x3_ApplyInPlaceToRotationZ(&gScratchMtx, mAngle.z);

        if (mIsBalloon == 0) {
            int bodyID = GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0);
            mModels.mBodyModels[bodyID]->mat4x3 = gScratchMtx;
            mModels.mAnmModel2.mat4x3 = gScratchMtx;
        } else {
            mModels.mAnmModel1.mat4x3 = gScratchMtx;
        }

        {
            int r0 = GetHeadModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0);
            if (r0 != PLY_HEAD_MODEL_METAL && r0 != PLY_HEAD_MODEL_BALLOON) {
                dExtSimpleModel_c *q = mModels.mHeadModels[r0];
                if (q != 0) {
                    q->mat4x3 = gScratchMtx;
                }
            }
        }

        if (HasSleepBubble() != 0) {
            int z = FX_MUL(mSleepBubbleScale.z, FX32_CONST(2.25)) + FX32_CONST(12.0);
            Matrix4x3_ApplyInPlaceToTranslation(&gScratchMtx, 0, FX32_CONST(7), z);
            mModels.mSleepBubbleModel->mat4x3 = gScratchMtx;
        }
    }

    GetShadowSize(&depth, &radius);

    if ((mOpacity | mIsVanish) == 0)
        mHideShadow = 1;

    if (mMeshClsn.IsOnGround() != 0) {
        dBgPi *fr = mMeshClsn.GetFloorResult();
        if (fr->GetClsnID() != -1) {
            void *a = dActor_c::FindWithID(fr->GetClsnID());
            if (a != 0) {
                if (IsActorID((dActor_c *)a, daPly_ACTOR_DOSUN)) {
                    depth += FX32_CONST(60);
                }
            }
        }
    }

    if (mHideShadow != 0)
        return;

    DropShadowRadHeight(mShadowModel, mShadowMatrix, radius, depth, PLY_SHADOW_ALPHA);
}

// local extern: include-free shard, the call passes the object as an untyped pointer so it cannot use the header member

/* The bone pass, then the held object's and the head's matrices. */
void daPly_c::UpdateBoneMatrices() {
    extern Matrix4x3 gScratchMtx;
    unsigned int mid;
    dExtAnm2Model_c *comp;
    int idx;

    mid = GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0);
    comp = mModels.mBodyModels[mid];
    comp->UpdateBonesOnly();

    UpdateBoneRotations();

    mid = GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0);
    comp = mModels.mBodyModels[mid];
    comp->data.UpdateVertsUsingBones();

    idx = GetHeadModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0);

    if (idx == PLAYER_MODEL_INDEX_YOSHI) {
        comp = mModels.mBodyModels[GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0)];
        mModels.mHeadModels[idx]->Virtual10(comp->data.transforms[PLY_BONE_HEAD]);
    }

    {
        if (IsHoldingObject(this)) {
            mid = GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0);
            comp = mModels.mBodyModels[mid];
            gScratchMtx = comp->mat4x3;

            mid = GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0);
            comp = mModels.mBodyModels[mid];
            MTX_Concat43(&comp->data.transforms[14], &gScratchMtx, &gScratchMtx); // body model bone 14 (the carried object attaches there)

            mHeldObjMatrix = gScratchMtx;
            mCarryMatrix = &mHeldObjMatrix;
        }
    }

    mid = GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0);
    comp = mModels.mBodyModels[mid];
    gScratchMtx = comp->mat4x3;

    mid = GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0);
    comp = mModels.mBodyModels[mid];
    MTX_Concat43(&comp->data.transforms[PLY_BONE_HEAD], &gScratchMtx, &gScratchMtx);

    mHeadMatrix = gScratchMtx;
}

dExtAnm2Model_c *daPly_c::GetBodyModel() {
    int id = GetBodyModelID(mBodyModelId, 1);
    return mModels.mBodyModels[id];
}

/* Sets the hands' model flag while carrying outside the carry anims. */
int daPly_c::UpdateCarryHandPose() {
    int id;
    id = GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0);
    mModels.mBodyModels[id]->ReleaseBoneToMainAnim(PLY_BONE_SPINE);
    if (!IsHoldingObject(this))
        return 0;
    if (IsAnim(PLAYER_ANIM_CARRY_THROW) || IsAnim(PLAYER_ANIM_CARRY_START) || IsAnim(PLAYER_ANIM_CARRY_WAIT) || IsAnim(PLAYER_ANIM_CARRY_LOST) || IsAnim(PLAYER_ANIM_N_CARRY_PUT) ||
        IsAnim(PLAYER_ANIM_N_CARRY_WAIT) || IsAnim(PLAYER_ANIM_N_CARRY_LOST) || IsAnim(PLAYER_ANIM_Y_EAT_OUT) || IsAnim(PLAYER_ANIM_Y_EAT_SUCCESS) || IsAnim(PLAYER_ANIM_Y_EAT) ||
        IsAnim(PLAYER_ANIM_H_CARRY_THROW) || IsAnim(PLAYER_ANIM_H_CARRY_START) || IsAnim(PLAYER_ANIM_H_CARRY_WAIT) || IsAnim(PLAYER_ANIM_H_CARRY_WALK) || IsAnim(PLAYER_ANIM_SLPBK) ||
        IsAnim(PLAYER_ANIM_MONKEY_START) || IsAnim(PLAYER_ANIM_MONKEY_WAIT_R) || IsAnim(PLAYER_ANIM_P_KOOPA_HOLD) || IsAnim(PLAYER_ANIM_P_KOOPA_H_WAIT) || IsAnim(PLAYER_ANIM_SWIM_CARRY) ||
        IsAnim(PLAYER_ANIM_PADDLE_CARRY))
        return 0;
    id = GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0);
    mModels.mBodyModels[id]->PoseBoneFromOtherAnim(PLY_BONE_SPINE);
    return 1;
}

/* Behavior: blinking powerups, the matrices, and the mDrawn* copies Render reads. */
void daPly_c::PrepareDraw() {
    u8 save_6fd;
    u8 save_6f9;
    u8 save_6fb;
    u8 save_6ff;

    UpdateCharacterChange();

    save_6fd = mIsBalloon;
    save_6f9 = mIsMetal;
    save_6fb = mIsVanish;
    save_6ff = mHasWings;

    mPowerupBlinkOn = 0;
    if (mPowerupTimer < POWERUP_BLINK_FRAMES) {
        mPowerupBlinkOn = (u8)(mPowerupTimer & 1);
        if (mPowerupBlinkOn == 0) {
            if (mHasWings == 1 || mIsVanish != 0) {
                mIsVanish = 0;
                mHasWings = mIsVanish;
            }
            if (mIsMetal != 0) {
                u32 v;
                u32 id;
                dExtAnm2Model_c *dst;
                dExtAnm2Model_c *src;
                SharedFilePtr *poolEntry;
                char* p;

                mIsMetal = 0;
                v = param1;
                id = GetBodyModelID((u8)v, 0);
                dst = mModels.mBodyModels[id];
                src = mModels.mBodyModels[PLY_BODY_MODEL_METAL];
                poolEntry = gPlayerAnimFiles[mCharFileBase + v];
                p = (char *)poolEntry->filePtr;
                dst->Copy(*src, p, 0);
            }
        }
    }

    if (mBalloonTimer < POWERUP_BLINK_FRAMES) {
        if (mIsBalloon != 0) {
            mIsBalloon = (u8)(mBalloonTimer & 1);
            mHideShadow = 0;
            if (mIsBalloon == 0) {
                mOpacity = 0;
            } else {
                mOpacity = PLAYER_OPACITY_MAX;
            }
        }
    }

    UpdatePlayerMatrices();
    UpdateCarryHandPose();
    UpdateBoneMatrices();

    mBodyModelId = (u8)param1;
    mDrawnIsBalloon = mIsBalloon;
    mDrawnIsMetal = mIsMetal;
    mPlayerTexFrame = mIsVanish;
    mDrawnHasWings = mHasWings;
    mDrawnHasNoCap = (u8)HasNoCap();

    mIsBalloon = save_6fd;
    mIsMetal = save_6f9;
    mIsVanish = save_6fb;
    mHasWings = save_6ff;
}

/* local extern: the call passes an untyped this, so it cannot use the header method. */
#define LAU(p) (p)

int daPly_c::Behavior() {
    struct C3;
    typedef int (C3::*PMF)();
    struct G_ee90 {
        char pad[0x26c]; // up to flag26c
        s32 flag26c;
    };
    extern G_ee90 gDebugSettings;
    extern s16 gControllerInputsAng;
    s32 scale;
    s32 r2;
    s32 size;
    s32 mul;
    s32 fallFlag;
    Vector3 v0;
    Vector3 v1;

    if (IsVsMode() && gSessionSlotPresent[mPlayerNo] == 0)
        return 1;

    scale = FX32_CONST(1.0);
    r2 = scale;
    if (mIsMega != 0) {
        scale = FX32_CONST(3.0);
        r2 = 0x4200; // 4.125 in fx32 (mega scale for the mesh clsn radius/height)
    } else if (mIsBalloon != 0) {
        scale = FX32_CONST(1.25);
        r2 = FX32_CONST(2);
    }
    size = FX_MUL(r2, FX32_CONST(50));
    mMeshClsn.SetRadius(size);
    mMeshClsn.SetHeight(size);
    mdCcAcPos_c.radius = scale * 0x28; // 40 units per unit of scale
    mul = 0x96; // height factor: 150 units per unit of scale
    if (IsState(St_Crouch)
        || IsState(St_Crawl)
        || IsState(St_ButtSlide)
        || IsState(St_StomachSlide)
        || IsState(St_Dive)
        || IsState(St_SweepKick)
        || IsState(St_SlideKick)) {
        mul = 0x5a; // low poses: 90 units per unit of scale
    }
    mdCcAcPos_c.height = mul * scale;

    if (mIsMega != 0)
        mdCcAcPos_c.flags |= DCC_MEGA_CHARACTER;
    else
        mdCcAcPos_c.flags &= ~DCC_MEGA_CHARACTER;

    if (gSessionState == SESSION_NONE && !IsKuppaScriptRunning())
        gActivePlayerSlot = 0;
    else
        gActivePlayerSlot = mPlayerNo;

    if (UpdateEvent() != 0)
        return 1;

    DecIfAbove0_Short(&mStateTimer);
    DecIfAbove0_Short(&mStateWaitTimer);
    DecIfAbove0_Short(&mInvincibleTimer);
    DecIfAbove0_Short(&mJumpComboTimer);
    DecIfAbove0_Short(&mPunchKickCooldown);
    DecIfAbove0_Short(&mStickGraceTimer);
    DecIfAbove0_Short(&mCrouchTimer);
    DecIfAbove0_Short(&mScaleAnimTimer);
    DecIfAbove0_Short(&mHoldHeavyTimer);
    DecIfAbove0_Short(&mClimbCooldown);
    DecIfAbove0_Short(&mWalkTimer);
    DecIfAbove0_Short(&mWaterRunTimer);
    DecIfAbove0_Short(&mQuicksandRunTimer);
    DecIfAbove0_Short(&mQuicksandJumpTimer);
    DecIfAbove0_Short(&mTeleportTimer);

    if (mTeleportTimer == 1)
        gShowTouchScreenArrows = 0;

    if (mIsControlDisabled == 0) {
        DecIfAbove0_Short(&mBalloonTimer);
        if (DecIfAbove0_Short(&mFireTimer) == 0)
            EndFire();
        if (DecIfAbove0_Short(&mPowerupTimer) == 0) {
            EndWings();
            EndVanish();
            EndMetal();
        }
        if (DecIfAbove0_Short(&mMegaTimer) == 0)
            EndMega();

        if (mPrevAreaId != mAreaId) {
            mPrevAreaId = mAreaId;
            mMouthHoldTimer = 0;
        }
        if (DecIfAbove0_Short(&mMouthHoldTimer) == 0 && mObjInMouth != 0)
            ReleaseMouthful();
    }

    {
        s16 ang = mDesiredAngleY;
        mPrevDesiredAngleY = ang;
        mDesiredAngleY = gControllerInputs[gActivePlayerSlot].ang;
        if (gSessionState == SESSION_NONE) {
            s16 add = GetAngleToCamera(0);
            s16 *p = &mDesiredAngleY;
            *p = (s16)(*p + add);
        } else {
            s16 add = GetAngleToCamera(mPlayerNo);
            s16 *p = &mDesiredAngleY;
            *p = (s16)(*p + add);
        }
    }

    CheckWarpRequest();
    UpdateCameraMode();
    TryBecomeFireYoshi();

    {
        daPly_c::State *st = mState;
        if (st->mMain != 0)
            (this->*(st->mMain))();
    }

    if ((u16)(mStateFlags & PLAYER_SF_ANIM_CHANGED) != 0) {
        this->ChangeState(St_Respawn);
        mStateFlags &= ~PLAYER_SF_ANIM_CHANGED;
    }

    if (mIsNoControl != 0)
        fallFlag = 1;
    else
        fallFlag = 0;
    if (gCurrentSublevel == SUBLEVEL_HABATAKE && IsState(St_LevelEnter) != 0)
        fallFlag = 0;

    if (mIsAirborne == 0 || fallFlag != 0 || mPeakY < mPos.y)
        mPeakY = mPos.y;

    if (mIsAirborne == 0 && mIsFallScreaming != 0) {
        Sound::PlayCharVoice(mCharacter, NCS_SE_VO_STOP, mCamSpacePos);
        mIsFallScreaming = 0;
    }
    if (mIsAirborne != 0 && mIsFallScreaming == 0 && IsState(St_Spin) == 0 &&
        (mPeakY - mPos.y) > FX32_CONST(1150)) {
        mIsFallScreaming = 1;
        Sound::PlayCharVoice(mCharacter, NCS_SE_VO_FALL, mCamSpacePos);
    }

    if (mIsInShallowWater != 0 && mIsUnderwater == 0 && mIsAirborne == 0)
        SpawnWaterSurfaceEffect(mHorzSpeed);

    mPreClsnAngleY = mAngle.y;
    mStateFlags &= ~(PLAYER_SF_RELEASE_NO_CONTROL | PLAYER_SF_TALK_PENDING);

    if (mHasWings != 0)
        mModels.mAnmModel2.Advance();

    mPreClsnPos = mPos;
    UpdatePosWithSurfaceForces(&mdCcAcPos_c);
    UpdateYoshiTrail();

    {
        s32 *p = (s32 *)LAU((int)&v0);
        s32 z = 0;
        p[0] = z;
        p[1] = z;
        {
            daPly_c::State *st = &St_LedgeHang;
            p[2] = z;
            if (IsState(*st) != 0) {
                if (mIsMega != 0) {
                    s32 t = FX32_CONST(300);
                    v0.y = -t;
                } else {
                    s32 t = FX32_CONST(100);
                    v0.y = -t;
                }
            } else if (IsState(St_Headstand) != 0) {
                v0.y = FX32_CONST(100);
            }
        }
    }
    v1.x = v0.x;
    v1.y = v0.y;
    v1.z = v0.z;
    mdCcAcPos_c.SetPosRelativeToActor(v1);
    UpdateGroundCollision();

    if (mIsInShallowWater != 0)
        mGroundSoundType = GROUND_SOUND_WATER;

    if (gDebugSettings.flag26c != 0) {
        gDebugSettings.flag26c = 0;
        this->ChangeState(St_Fall);
        mStateStep = 0;
        this->ChangeState(*reinterpret_cast<daPly_c::State *>(&St_LedgeHang));
    }

    UpdateScaleAnim();
    UpdatePlayerContact();

    {
        u16 t = mInvincibleTimer;
        if (t != 0) {
            if (t == 1)
                mdCcAcPos_c.vulnFlags |= 0x10000000; // vulnerability bit 28: set when mInvincibleTimer is 1
            else
                mdCcAcPos_c.vulnFlags &= ~0x10000000; // cleared for any other nonzero mInvincibleTimer
        }
    }

    mdCcAcPos_c.Clear();
    if (mIsBodyClsnEnabled != 0)
        mdCcAcPos_c.Update();

    if (gSessionState == SESSION_NONE)
        gActivePlayerSlot = 0;
    else
        gActivePlayerSlot = gLocalPlayerId;

    PrepareDraw();

    {
        s32 r2 = mTongueHitDist;
        if (r2 != 0) {
            u8 ch = mUseAltBodyModel;
            Matrix4x3 *t4 = &mModels.mHeadModels[(ch << 2) + 3]->data.transforms[3]; // Yoshi's head of the capped (0) or cap-less (1) set; its joint 3
            if (r2 < 0)
                r2 = -r2;
            t4->t.z = r2 >> 3;
        }
    }

    gCarriedYoshiEggParams = 0;
    if (param1 == PLAYER_CHAR_YOSHI) {
        void *p = mHeldObjQueue[0];
        if (p != 0)
            gCarriedYoshiEggParams = ((daYegg_c *)p)->mParamHigh;
    }

    return 1;
}

#undef LAU

// daPly_c::InitResources.
// The 0x14-byte block allocated for mHeldObjQueue is zeroed in place with
// mwccarm's __builtin__clear intrinsic: that is the compiler's inline CLEAR
// (5 x 4 strb post-inc, subs/bne) aimed at the heap pointer itself. Value-
// init, placement new, struct assignment and memset all go through a stack
// temporary or an out-of-line __clear/memset call instead.
// Also: decl order td,tx,tz + load order for dBgCh_Gnd pos regs.

s32 daPly_c::InitResources() {
    extern void dBgCh_Actr_SetWallRejectionHalfExtent(int *p, int a);
    void LoadSilverStarAndNumber(void);
    void SetCapHeldByToad(void);
    int StartWithFarCamera(void);
    extern s8 gStarSelectPickedCharacter;
    extern u8 gPrevReturnState;
    Vector3 pos;
    unsigned int a, b;
    u8 n8;
    u8 sub;
    int changed;
    int i; unsigned int u;
    u8 f254;
    u8 cur;
    int td, tx, tz;

    a = param1;
    mPlayerNo = (a >> PLAYER_ID_SHIFT) & 3; // 2-bit player number
    n8 = a >> 8;
    b = param1;
    sub = (b >> PLAYER_SUB_SHIFT) & 7; // 3-bit sub-index, copied to pad_6da[0]
    mCharacter = b & 7; // low 3 bits of param1
    pad_6da[0] = sub;
    changed = 0;
    if (!IsVsMode()) {
        if (SublevelToLevel(gCurrentSublevel) == COURSE_CASTLE) {
            gCarriedYoshiEggParams = 0;
            cur = mCharacter;
            if (sub != cur) {
                gStarSelectPickedCharacter = -1;
                sub = cur;
                gPlayerCharacters[mPlayerNo] = mCharacter;
                changed = 1;
            }
        }
        if (gStarSelectPickedCharacter >= 0) sub = mCharacter;
    }
    param1 = sub;
    if (!IsCastleFallCutsceneRunning() &&
        (IsVsMode() || (gSaveBlock.file.flags2 & FILE_FLAGS2_INTRO_DONE) != 0 ||
         IsKuppaScriptRunning())) {
        if (mPlayerNo == gLocalPlayerId) {
            PlayCharacterSound();
            LoadCharacterVoices();
        }
    }
    LoadModelsAndAnims();
    if (changed != 0)
        StartCapChange();
    mTrailPos = daPly_AllocTrailPositions();
    mTrailFlags = (u8 *)::operator new[](0x32); // 0x32 bytes
    mHeldObjQueue = (dActor_c **)::operator new[](HELD_OBJ_QUEUE_SIZE * sizeof(dActor_c *));
    __builtin__clear((void *)mHeldObjQueue, HELD_OBJ_QUEUE_SIZE * sizeof(dActor_c *));
    mScale.x = FX32_ONE;
    mScale.y = FX32_ONE;
    mScale.z = FX32_ONE;
    InitBodyClsn();
    mMeshClsn.Init(this, FX32_CONST(50.0), FX32_CONST(50.0), &mPrevAngle, &mAngle);
    dBgCh_Actr_SetWallRejectionHalfExtent((int *)&mMeshClsn, FX32_CONST(40));
    mTerminalVelocity = -FX32_CONST(75);
    mSpawnPos = mPos;
    mSpawnAngleY = mAngle.y;
    mGroundY = PLY_NO_FLOOR_Y;
    mWaterSurfaceY = PLY_NO_FLOOR_Y;
    mToxicSurfaceY = PLY_NO_FLOOR_Y;
    mOpacity = PLAYER_OPACITY_MAX;
    mFloorPathID = 0xff; // no path
    mPrevAreaId = mAreaId;
    f254 = gCarriedYoshiEggParams;
    if (f254 != 0) {
        if (param1 == PLAYER_CHAR_YOSHI) {
            mEggParams = f254;
            SpawnEgg();
            if ((f254 & 0x80) != 0) { // egg param bit 7: silver star egg
                if ((mLoadedResourceFlags & PLAYER_RES_SILVER_STARS) == 0) {
                    LoadSilverStarAndNumber();
                    mLoadedResourceFlags |= PLAYER_RES_SILVER_STARS;
                }
            }
        }
    }
    gCarriedYoshiEggParams = 0;
    if (gPrevReturnState == 1) {
        if (SaveData::HasPlayerLostCap() != 0)
            SetCapHeldByToad();
    }
    StartLevelEntry(n8);
    dBgCh_Gnd rc;
    tz = mPos.z;
    tx = mPos.x;
    td = gLevelMaxY;
    pos.x = tx;
    pos.y = td;
    pos.z = tz;
    rc.mProbeHeight = td * 2;
    rc.SetObjAndPos(pos, this);
    rc.StartDetectingWater();
    if (gCurrentSublevel == SUBLEVEL_PEACH_SLIDER) {
        gReturnSublevel = SUBLEVEL_CASTLE_1F;
        gReturnEntranceId = 0xe; // entrance 14 of the castle 1F
    }
    if (StartWithFarCamera() != 0) mUseFarCamera = 1;
    mPeakY = mPos.y;
    return 1;
}

/* defined in src/game/actors/d_a_obj1up_logo.cpp */

void daPly_c::LoadModelsAndAnims() {
    extern s8 gNumStageStars[];
    extern AnimFile gYHeadEatOutAnimationFile;
    extern AnimFile gYHeadEatAnimationFile;
    extern AnimFile gBMarioStartAnimationFile;
    s32 i;
    s32 j;
    s32 bodyId;
    void* ma;
    void* p;
    s32 n;
    s32 k;
    s32 outer;
    dExtAnmTexPat_c *texseq;
    SharedFilePtr *entry;

    dExtFrameCtrl_c::LoadFile(gCarryPoseAnimationFile);
    dExtFrameCtrl_c::LoadFile(gWCarryPoseAnimationFile);
    dExtFrameCtrl_c::LoadFile(gYHeadEatOutAnimationFile);
    dExtFrameCtrl_c::LoadFile(gYHeadEatFailAnimationFile);
    dExtFrameCtrl_c::LoadFile(gYHeadEatSuccessAnimationFile);
    dExtFrameCtrl_c::LoadFile(gYHeadEatAnimationFile);
    dExtFrameCtrl_c::LoadFile(gWingFlutterAnimationFile);

    if (gNumStageStars[mPlayerNo] != 0) {
        LoadSilverStarAndNumber();
        mLoadedResourceFlags |= PLAYER_RES_SILVER_STARS;
    }

    {
        s32 b = param1;
        s32 a = mCharacter;
        if (a != b) {
        switch (b) {
        case PLAYER_CHAR_MARIO:
            dExtSimpleModel_c::LoadFile(gMarioCapModelFile);
            mLoadedResourceFlags |= PLAYER_RES_MARIO_CAP;
            break;
        case PLAYER_CHAR_LUIGI:
            dExtSimpleModel_c::LoadFile(gLuigiCapModelFile);
            mLoadedResourceFlags |= PLAYER_RES_LUIGI_CAP;
            break;
        case PLAYER_CHAR_WARIO:
            dExtSimpleModel_c::LoadFile(gWarioCapModelFile);
            mLoadedResourceFlags |= PLAYER_RES_WARIO_CAP;
            break;
        }
    }
    }

    dExtAnmTexPat_c::LoadFile(gTxWaitTexSeqFile);
    dExtAnmTexPat_c::LoadFile(gTxSdownTexSeqFile);
    dExtAnmTexPat_c::LoadFile(gTxBkdwnTexSeqFile);
    dExtAnmTexPat_c::LoadFile(gTxJfdwnTexSeqFile);
    dExtAnmTexPat_c::LoadFile(gTxFirejmpTexSeqFile);
    dExtAnmTexPat_c::LoadFile(gTxFjpendTexSeqFile);
    dExtAnmTexPat_c::LoadFile(gLTxWaitTexSeqFile);
    dExtAnmTexPat_c::LoadFile(gLTxSdownTexSeqFile);
    dExtAnmTexPat_c::LoadFile(gLTxBkdwnTexSeqFile);
    dExtAnmTexPat_c::LoadFile(gLTxJfdwnTexSeqFile);
    dExtAnmTexPat_c::LoadFile(gLTxFirejmpTexSeqFile);
    dExtAnmTexPat_c::LoadFile(gLTxFjpendTexSeqFile);
    dExtAnmTexPat_c::LoadFile(gWTxWaitTexSeqFile);
    dExtAnmTexPat_c::LoadFile(gWTxSdownTexSeqFile);
    dExtAnmTexPat_c::LoadFile(gWTxBkdwnTexSeqFile);
    dExtAnmTexPat_c::LoadFile(gWTxJfdwnTexSeqFile);
    dExtAnmTexPat_c::LoadFile(gWTxFirejmpTexSeqFile);
    dExtAnmTexPat_c::LoadFile(gWTxFjpendTexSeqFile);
    dExtAnmTexPat_c::LoadFile(gYTxWaitTexSeqFile);
    dExtAnmTexPat_c::LoadFile(gYTxSdownTexSeqFile);
    dExtAnmTexPat_c::LoadFile(gYTxBkdwnTexSeqFile);
    dExtAnmTexPat_c::LoadFile(gYTxJfdwnTexSeqFile);
    dExtAnmTexPat_c::LoadFile(gYTxFirejmpTexSeqFile);
    dExtAnmTexPat_c::LoadFile(gYTxFjpendTexSeqFile);
    dExtAnmTexPat_c::LoadFile(gLTxBodytransTexSeqFile);
    dExtAnmTexPat_c::LoadFile(gLTxHeadtransTexSeqFile);

    if (!IsVsMode()) {
        dExtFrameCtrl_c::LoadFile(gBMarioStartAnimationFile);
        dExtSimpleModel_c::LoadFile(gNumberModelFile);
        dExtSimpleModel_c::LoadFile(gBig1upNumberModelFile);
        dExtFrameCtrl_c::LoadFile(gNCarryPoseAnimationFile);
        dExtAnmTexPat_c::LoadFile(gTxGasWaitTexSeqFile);
        dExtAnmTexPat_c::LoadFile(gTxDamageWaitTexSeqFile);
        dExtAnmTexPat_c::LoadFile(gTxDamageStartTexSeqFile);
        dExtAnmTexPat_c::LoadFile(gTxSleepWaitTexSeqFile);
        dExtAnmTexPat_c::LoadFile(gTxSleepStartTexSeqFile);
        dExtAnmTexPat_c::LoadFile(gTxSleepEndTexSeqFile);
        dExtAnmTexPat_c::LoadFile(gTxSleepToLieTexSeqFile);
        dExtAnmTexPat_c::LoadFile(gTxLieWaitTexSeqFile);
        dExtAnmTexPat_c::LoadFile(gTxLieEndTexSeqFile);
        dExtAnmTexPat_c::LoadFile(gTxReturnDownTexSeqFile);
        dExtAnmTexPat_c::LoadFile(gTxEdKissToPoseTexSeqFile);
        dExtAnmTexPat_c::LoadFile(gTxEdKissWaitTexSeqFile);
        dExtAnmTexPat_c::LoadFile(gLTxGasWaitTexSeqFile);
        dExtAnmTexPat_c::LoadFile(gLTxDamageWaitTexSeqFile);
        dExtAnmTexPat_c::LoadFile(gLTxDamageStartTexSeqFile);
        dExtAnmTexPat_c::LoadFile(gLTxSleepWaitTexSeqFile);
        dExtAnmTexPat_c::LoadFile(gLTxSleepStartTexSeqFile);
        dExtAnmTexPat_c::LoadFile(gLTxSleepEndTexSeqFile);
        dExtAnmTexPat_c::LoadFile(gLTxSleepToLieTexSeqFile);
        dExtAnmTexPat_c::LoadFile(gLTxLieWaitTexSeqFile);
        dExtAnmTexPat_c::LoadFile(gLTxLieEndTexSeqFile);
        dExtAnmTexPat_c::LoadFile(gLTxReturnDownTexSeqFile);
        dExtAnmTexPat_c::LoadFile(gLTxEdAmazedTexSeqFile);
        dExtAnmTexPat_c::LoadFile(gWTxGasWaitTexSeqFile);
        dExtAnmTexPat_c::LoadFile(gWTxDamageWaitTexSeqFile);
        dExtAnmTexPat_c::LoadFile(gWTxDamageStartTexSeqFile);
        dExtAnmTexPat_c::LoadFile(gWTxSleepWaitTexSeqFile);
        dExtAnmTexPat_c::LoadFile(gWTxSleepStartTexSeqFile);
        dExtAnmTexPat_c::LoadFile(gWTxSleepEndTexSeqFile);
        dExtAnmTexPat_c::LoadFile(gWTxSleepToLieTexSeqFile);
        dExtAnmTexPat_c::LoadFile(gWTxLieWaitTexSeqFile);
        dExtAnmTexPat_c::LoadFile(gWTxLieEndTexSeqFile);
        dExtAnmTexPat_c::LoadFile(gWTxReturnDownTexSeqFile);
        dExtAnmTexPat_c::LoadFile(gWTxEdAmazedTexSeqFile);
        dExtAnmTexPat_c::LoadFile(gYTxGasWaitTexSeqFile);
        dExtAnmTexPat_c::LoadFile(gYTxDamageWaitTexSeqFile);
        dExtAnmTexPat_c::LoadFile(gYTxDamageStartTexSeqFile);
        dExtAnmTexPat_c::LoadFile(gYTxSleepWaitTexSeqFile);
        dExtAnmTexPat_c::LoadFile(gYTxSleepStartTexSeqFile);
        dExtAnmTexPat_c::LoadFile(gYTxSleepEndTexSeqFile);
        dExtAnmTexPat_c::LoadFile(gYTxSleepToLieTexSeqFile);
        dExtAnmTexPat_c::LoadFile(gYTxLieWaitTexSeqFile);
        dExtAnmTexPat_c::LoadFile(gYTxLieEndTexSeqFile);
        dExtAnmTexPat_c::LoadFile(gYTxReturnDownTexSeqFile);
    }

    if (!IsVsMode()) {
        mCharFileBase = 0;
    } else {
        mCharFileBase = PLAYER_ANIM_E_SHOCK * PLAYER_ANIM_FILES_PER_ANIM;
        LoadVsAnimFiles();
    }

    dExtFrameCtrl_c::LoadFile(*gPlayerAnimFiles[mCharFileBase]);

    i = 0;
    do {
        mModels.mBodyModels[i] = new dExtAnm2Model_c;
        mModels.mBodyModels[i]->SetFile(dExtSimpleModel_c::LoadFile(*sBodyModelFiles[i]), 1, 1);
        mModels.mBodyModels[i]->SetOtherAnim((BCA_File *)gPlayerAnimFiles[i + PLAYER_ANIM_CARRY_POSE * PLAYER_ANIM_FILES_PER_ANIM]->filePtr, 0,
                                              FX32_ONE, 0);
        mModels.mBodyTexParams[i] = Player_SaveTexImageParams(mModels.mBodyModels[i]);
        i++;
    } while (i < PLAYER_MODEL_SETS);

    ResetHeadAndSpineRot();

    i = 0;
    do {
        if (i == PLAYER_MODEL_INDEX_YOSHI) {
            mModels.mHeadModels[i] = new dExtAnmModel_c;
            mModels.mHeadModels[i]->SetFile(dExtSimpleModel_c::LoadFile(*sHeadCapModelFiles[i]), 1,
                                            1);
            ((dExtAnmModel_c *)mModels.mHeadModels[i])
                ->SetAnim((BCA_File *)gYHeadEatAnimationFile.filePtr, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
        } else {
            mModels.mHeadModels[i] = new dExtSimpleModel_c;
            mModels.mHeadModels[i]->SetFile(dExtSimpleModel_c::LoadFile(*sHeadCapModelFiles[i]), 1,
                                            1);
        }
        mModels.mHeadTexParams[i] = Player_SaveTexImageParams(mModels.mHeadModels[i]);
        i++;
    } while (i < PLAYER_MODEL_SETS);

    j = 0;
    do {
        p = new dExtSimpleModel_c;
        {
            s32 idx = j + PLAYER_HEAD_NOCAP_BASE;
            mModels.mHeadModels[idx] = (dExtSimpleModel_c *)p;
            mModels.mHeadModels[idx]->SetFile(dExtSimpleModel_c::LoadFile(*sHeadNoCapModelFiles[j]),
                                              1, 1);
            mModels.mHeadTexParams[idx] = Player_SaveTexImageParams(mModels.mHeadModels[idx]);
        }
        j++;
    } while (j < PLAYER_MODEL_SETS);

    if (!IsVsMode()) {
        mModels.mSleepBubbleModel = new dExtSimpleModel_c;
        mModels.mSleepBubbleModel->SetFile(dExtSimpleModel_c::LoadFile(gAbukuModelFile), 1, -1);

        if (gCurrentSublevel != SUBLEVEL_CASTLE_1F && gCurrentSublevel != SUBLEVEL_CASTLE_2F && gCurrentSublevel != SUBLEVEL_CASTLE_B1) {
            mLoadedResourceFlags |= PLAYER_RES_POWERUP_MODELS;
            mModels.mBodyModels[PLY_BODY_MODEL_METAL] = new dExtAnm2Model_c;
            mModels.mBodyModels[PLY_BODY_MODEL_METAL]->SetFile(dExtSimpleModel_c::LoadFile(gWarioMetalModelFile), 1,
                                            -1);
            mModels.mBodyModels[PLY_BODY_MODEL_METAL]->SetOtherAnim((BCA_File *)gPlayerAnimFiles[PLAYER_ANIM_CARRY_POSE * PLAYER_ANIM_FILES_PER_ANIM + PLAYER_CHAR_WARIO]->filePtr, 0,
                                                  FX32_ONE, 0);
            mModels.mAnmModel1.SetFile(dExtSimpleModel_c::LoadFile(gBMarioAllModelFile), 1, 1);
            mModels.mAnmModel1.SetAnim((BCA_File *)gBMarioStartAnimationFile.filePtr, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
            mModels.mAnmModel2.SetFile(dExtSimpleModel_c::LoadFile(gWingModelFile), 1, 1);
            mModels.mAnmModel2.SetAnim((BCA_File *)gWingFlutterAnimationFile.filePtr, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
        }
    } else {
        mModels.mAnmModel2.SetFile(dExtSimpleModel_c::LoadFile(gWingModelFile), 1, 1);
        mModels.mAnmModel2.SetAnim((BCA_File *)gWingFlutterAnimationFile.filePtr, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
    }

    mShadowModel.InitCylinder();

    bodyId = GetBodyModelID(PLAYER_CHAR_YOSHI, 0);
    ma = mModels.mBodyModels[bodyId];
    mVsYoshiMaterialParam =
        (mPlayerNo << 1) + ((dExtAnmModel_c *)ma)->data.materials->texImageParam;

    n = 0;
    if (IsVsMode())
        n = PLAYER_TEXSEQ_VS_FIRST;

    if (n < PLAYER_TEXSEQ_END) {
        outer = n * PLAYER_ANIM_FILES_PER_ANIM;
        do {
            k = 0;
            texseq = mModels.mTexSeqBody;
            do {
                entry = gPlayerTexSeqFiles[outer + k];
                dExtAnmTexPat_c::Prepare(*(BMD_File *)sHeadCapModelFiles[k]->filePtr,
                                         *(BTP_File *)entry->filePtr);
                if (n == PLAYER_TEXSEQ_END - 1) {
                    texseq->SetFile(*(BTP_File *)entry->filePtr, ANIM_LOOP, FX32_ONE, 0);
                }
                k++;
                texseq++;
            } while (k < PLAYER_ANIM_FILES_PER_ANIM);
            n++;
            outer += PLAYER_ANIM_FILES_PER_ANIM;
        } while (n < PLAYER_TEXSEQ_END);
    }

    dExtAnmTexPat_c::Prepare(*(BMD_File *)gLuigiModelFile.filePtr,
                             *(BTP_File *)gLTxBodytransTexSeqFile.filePtr);
    mModels.mTexSeqPlayer[0].SetFile(*(BTP_File *)gLTxBodytransTexSeqFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    dExtAnmTexPat_c::Prepare(*(BMD_File *)gLuigiHeadCapModelFile.filePtr,
                             *(BTP_File *)gLTxHeadtransTexSeqFile.filePtr);
    mModels.mTexSeqPlayer[1].SetFile(*(BTP_File *)gLTxHeadtransTexSeqFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
}

void daPly_c::PlayCharacterSound() {
    Sound_LoadVoiceGroup((void *)sCharacterSoundGroups[mCharacter & PLAYER_CHAR_INDEX_MASK]);
}

void daPly_c::LoadCharacterVoices() {
    if (IsVsMode())
        return;
    Sound_LoadGroupAboveVoices((void *)sCharacterVoiceGroups[param1 & PLAYER_CHAR_INDEX_MASK]);
}

void daPly_c::InitBodyClsn() {
    Vector3 v;
    v.x = sBodyClsnOffset[0];
    v.y = sBodyClsnOffset[1];
    v.z = sBodyClsnOffset[2];
    mdCcAcPos_c.Init(this, v, FX32_CONST(40), FX32_CONST(150), DCC_CHAR_BODY | DCC_PLAYER, DCC_TOUCH | DCC_PLAYER_INTERACT | DCC_PLAYER | DCC_ENEMY | DCC_COLLECTABLE | DCC_YOSHI_TONGUE | DCC_EXPLOSION | DCC_EGG | DCC_GRAB | DCC_DIVE | DCC_SLIDE_KICK | DCC_BREAKDANCE | DCC_KICK | DCC_PUNCH | DCC_GROUND_POUND | 0x00030800); // bits 11, 16 and 17 have no DCC_ name yet
}

/* Writes the head (bone 15) and spine (bone 8) rotations, reads bone 1's
   translation as root motion, and resets every other bone's translation
   from the BMD file's rest pose. */
void daPly_c::UpdateBoneRotations() {
    ModelBone *md;
    BMD_File *mp;
    BMD_Bone *r4p;
    int id;
    Vector3 d;

    id = GetBodyModelID(param1 & PLAYER_PARAM_CHAR_MASK, 0);
    {
        ModelComponents *p = &mModels.mBodyModels[id]->data;
        md = p->bones;
        mp = p->modelFile;
    }
    r4p = mp->bones;

    md[PLY_BONE_SPINE].rotY += mSpineRot[1];
    md[PLY_BONE_SPINE].rotZ += mSpineRot[2];

    {
        int b = mHeadRotMode;
        if (b == HEAD_ROT_OFF) {
        } else if (b == HEAD_ROT_ADD) {
            md[PLY_BONE_HEAD].rotX += (u16)mHeadRot[0];
            md[PLY_BONE_HEAD].rotY += (u16)mHeadRot[1];
            md[PLY_BONE_HEAD].rotZ += (u16)mHeadRot[2];
        } else if (b == HEAD_ROT_SET) {
            md[PLY_BONE_HEAD].rotX = *mHeadRot;
            md[PLY_BONE_HEAD].rotY = mHeadRot[1];
            md[PLY_BONE_HEAD].rotZ = mHeadRot[2];
        } else if (b == HEAD_ROT_SET_SWIZZLED) {
            md[PLY_BONE_HEAD].rotZ = (s16)(*mHeadRot + DEG(90));
            md[PLY_BONE_HEAD].rotY = mHeadRot[1];
            md[PLY_BONE_HEAD].rotX = mHeadRot[2];
            md[PLY_BONE_SPINE].rotZ = *mSpineRot;
            md[PLY_BONE_SPINE].rotX = mSpineRot[1];
            md[PLY_BONE_SPINE].rotY = mSpineRot[2];
        } else if (b == HEAD_ROT_EASE_BACK) {
            ApproachLinear2(mHeadRot[0], (s16)(md[PLY_BONE_HEAD].rotZ - DEG(90)), DEG(5.625));
            ApproachLinear2(mHeadRot[1], md[PLY_BONE_HEAD].rotY, DEG(5.625));
            ApproachLinear2(mHeadRot[2], md[PLY_BONE_HEAD].rotX, DEG(5.625));
            md[PLY_BONE_HEAD].rotZ = (s16)(*mHeadRot + DEG(90));
            md[PLY_BONE_HEAD].rotY = mHeadRot[1];
            md[PLY_BONE_HEAD].rotX = mHeadRot[2];
        }
    }

    mHeadBoneRot[0] = md[PLY_BONE_HEAD].rotX;
    mHeadBoneRot[1] = md[PLY_BONE_HEAD].rotY;
    mHeadBoneRot[2] = md[PLY_BONE_HEAD].rotZ;

    md->transX = r4p->transX;
    md->transY = r4p->transY;
    md->transZ = r4p->transZ;

    {
        int b = mRootMotionMode;
        if (b != ROOT_MOTION_OFF) {
            if ((b & 1) == 1) {
                mStateTarget.x = md[1].transX;
                if (mRootMotionMode < ROOT_MOTION_WITH_Y_LATCH)
                    mStateTarget.y = 0;
                else
                    mStateTarget.y = md[1].transY;
                mStateTarget.z = md[1].transZ;
                mStateAnchor = mStateTarget;
                mRootMotionMode++;
            } else {
                d.x = (md[1].transX - mStateTarget.x) << 3;
                if (mRootMotionMode < ROOT_MOTION_WITH_Y_LATCH)
                    d.y = 0;
                else
                    d.y = (md[1].transY - mStateTarget.y) << 3;
                d.z = (md[1].transZ - mStateTarget.z) << 3;
                Vec3_RotateYAndTranslate(&mPos, &mPos, mAngle.y, &d);
                mStateTarget.x = md[1].transX;
                if (mRootMotionMode >= ROOT_MOTION_WITH_Y_LATCH)
                    mStateTarget.y = md[1].transY;
                mStateTarget.z = md[1].transZ;
            }
            md[1].transX = 0;
            if (mRootMotionMode >= ROOT_MOTION_WITH_Y_LATCH)
                md[1].transY = 0;
            md[1].transZ = 0;
        }
    }

    md += 2; // skip the first two bones
    r4p += 2; // same
    {
        s16 i = 2; // first two bones already copied
        if (mp->numBones > 2) { // more bones than the two skipped
            do {
                md->transX = r4p->transX;
                md->transY = r4p->transY;
                md->transZ = r4p->transZ;
                i = (s16)(i + 1);
                md++;
                r4p++;
            } while ((u32)i < mp->numBones);
        }
    }
}

void daPly_c::ResetHeadAndSpineRot() {
    mSpineRot[0] = 0;
    mSpineRot[1] = 0;
    mSpineRot[2] = 0;
    mHeadRot[0] = 0;
    mHeadRot[1] = 0;
    mHeadRot[2] = 0;
    mHeadRotMode = HEAD_ROT_OFF;
}

/* Out-of-line ~daPly_c is the key function. The variants come out D2, D0,
 * D1; the cartridge order is D0 then D1, and D2 is not in the cartridge. The
 * vtable's typeinfo and type name are compared against the cartridge's
 * records. */
daPly_c::~daPly_c() {}

/* Every member is built by the compiler. mModels' implicit constructor is
 * inlined with its own `this` (daPly_c + 0xdc), which is the second base
 * register the retail body carries. C2 is not in the cartridge. */
daPly_c::daPly_c() {}

int daPly_c::OnYoshiTryEat() {
    return YOSHI_EAT_PLAYER;
}

extern "C" {
extern unsigned short sRainbowToonTable[];
void Player_RotateToonTable(void *) {
    unsigned short *dst = sRainbowToonTable;
    unsigned short a = *dst;
    unsigned short b = dst[1];
    /* byte +4 kept: &dst[2] adds a word (measured). */
    unsigned short *src = (unsigned short *)((char *)dst + 4); // skips the first two entries
    int i;
    for (i = 2; i < 32; i++) { // 30 entries move down by two; the two saved at the top are appended
        *dst++ = *src++;
    }
    dst[0] = a;
    dst[1] = b;
}

/* Blends one RGB555 channel: to * t plus the already-scaled from term. */
static inline int Color_Lerp(int to, int t, int fromScaled) {
    return (to * t) + fromScaled;
}

/* Blends RGB555 colour from toward to by the fx12 weight t (0..0x1000).
 * The first argument is not read. */
int Color_Interp(int unused, int from, int to, int t) {
    int r;
    int g;
    int b;
    int s;
    unsigned int out;
    if (t >= FX32_CONST(1)) {
        return to;
    }
    if (t <= 0) {
        return from;
    }
    s = FX32_CONST(1) - t;
    r = (from & RGB555_R_MASK) * s;
    g = (from & RGB555_G_MASK) * s;
    b = (from & RGB555_B_MASK) * s;
    r = Color_Lerp(to & RGB555_R_MASK, t, r);
    g = Color_Lerp(to & RGB555_G_MASK, t, g);
    b = Color_Lerp(to & RGB555_B_MASK, t, b);
    out = ((r | g) | b) << 4;
    return out >> 0x10;
}
}

extern "C" {
/* Blends the 32-entry ramp toward sRainbowToonTable (which
 * Player_RotateToonTable rotates) by blend, into the ramp's second half,
 * and hands that half to G3X_SetToonTable. */
void Player_BlendToonTable(void *ramp, int blend) {
    unsigned short *src = ((ColorRamp *)ramp)->base;
    unsigned short *target = sRainbowToonTable;
    unsigned short *dst = ((ColorRamp *)ramp)->blended;
    int i;
    for (i = 0; i < 32; i++) { // the 32 entries of the toon table
        *dst++ = Color_Interp((int)ramp, *src++, *target++, blend);
    }
    G3X_SetToonTable(((ColorRamp *)ramp)->blended);
}

/* Fills both halves of the ramp with the grey ramp (i, i, i) and clears
 * DISP3DCNT bits 1, 12 and 13. */
ColorRamp::ColorRamp() {
    unsigned short *dst = base;
    unsigned short *copy = blended;
    int i = 0;
    do {
        unsigned short grey = (i * 0x400) | (i | (i * 0x20));
        *dst++ = grey;
        *copy++ = grey;
        i++;
    } while (i < 32); // the 32 entries of the toon table
    REG_DISP3DCNT &= ~0x3002; // clear bits 1, 12 and 13
}
}

/* What the three material helpers below read from a model: its resource
 * at +0x08 (material count at +0x24) and its runtime materials at +0x0c,
 * 0x30 bytes each with TEXIMAGE_PARAM at +0x1c. */
struct ModelMaterialRes {
    char pad[0x24];
    unsigned int numMaterials; /* 0x24 */
};

struct ModelMaterial {
    char pad[0x1c];
    unsigned int texImageParam; /* 0x1c */
    char pad2[0x10];
};
extern "C" {
/* Zeroes every material's TEXIMAGE_PARAM (the untextured cap flash). */
void Player_ClearTexImageParams(void *model) {
    void **p = (void **)((char *)model + 8); // model + 8: {material res, materials}
    ModelMaterialRes *res = (ModelMaterialRes *)p[0];
    unsigned int n = res->numMaterials;
    ModelMaterial *mat = (ModelMaterial *)p[1];
    unsigned int i;
    for (i = 0; i < n; i++, mat++)
        mat->texImageParam = 0;
}

/* Writes the words Player_SaveTexImageParams saved back into the materials. */
void Player_RestoreTexImageParams(void *model, int *saved) {
    void **p = (void **)((char *)model + 8); // model + 8: {material res, materials}
    ModelMaterialRes *res = (ModelMaterialRes *)p[0];
    unsigned int n = res->numMaterials;
    ModelMaterial *dst = (ModelMaterial *)p[1];
    unsigned int i;
    for (i = 0; i < n; i++, dst++, saved++)
        dst->texImageParam = *saved;
}

/* Allocates one word per material and saves each TEXIMAGE_PARAM into it. */
int *Player_SaveTexImageParams(void *model) {
    void **pp;
    ModelMaterialRes *res;
    unsigned int count;
    int *out;
    int *p;
    ModelMaterial *src;
    unsigned int i;

    pp = (void **)((long long)(int)((char *)model + 8)); // model + 8: {material res, materials}
    res = (ModelMaterialRes *)pp[0];
    count = res->numMaterials;
    out = (int *)::operator new[](count << 2);

    p = out;
    src = (ModelMaterial *)pp[1];
    for (i = 0; i < count; i++, src++)
        *p++ = src->texImageParam;
    return out;
}
}

/* Zero-filled .bss owned by this TU that nothing constructs. */
extern "C" {
int sBodyClsnOffset[3];
ScriptCommand sScriptCommands[14];
unsigned int sScriptCommandsReady;
AnimScriptStep sAnimScriptEdKissWait[1];
}

/* The player's files: archive IDs of the models, animations and texture
 * sequences the handles below load. Unnamed IDs are spelled as numbers. */
enum PlayerAssetId {
    ASSET_B_MARIO_ALL_BMD = 0x04be,
    ASSET_B_MARIO_BODY_BMD = 0x04bf,
    ASSET_B_MARIO_HEAD_CAP_BMD = 0x04c0,
    ASSET_B_MARIO_START_BCA = 0x04c1,
    ASSET_COLD_WAIT_BCA = 0x04c2,
    ASSET_COLD_WAIT_END_BCA = 0x04c3,
    ASSET_COLD_WAIT_START_BCA = 0x04c4,
    ASSET_DAMAGE_START_BCA = 0x04c5,
    ASSET_DAMAGE_WAIT_BCA = 0x04c6,
    ASSET_DOOR_PULL_BCA = 0x04c7,
    ASSET_DOOR_PUSH_BCA = 0x04c8,
    ASSET_DROWN_DIE_BCA = 0x04c9,
    ASSET_ED_CAP_OFF_BCA = 0x04ca,
    ASSET_ED_CAP_OFF_WAIT_BCA = 0x04cb,
    ASSET_ED_FLY_BCA = 0x04cc,
    ASSET_ED_FLY_START_BCA = 0x04cd,
    ASSET_ED_KISS_TO_POSE_BCA = 0x04ce,
    ASSET_ED_KISS_WAIT_BCA = 0x04cf,
    ASSET_ED_LOOK_LEFT_BCA = 0x04d0,
    ASSET_ED_LOOK_LEFT_END_BCA = 0x04d1,
    ASSET_ED_LOOK_LEFT_WAIT_BCA = 0x04d2,
    ASSET_ED_NOD_BCA = 0x04d3,
    ASSET_ED_PUTUP_WAIT_BCA = 0x04d4,
    ASSET_ED_WAIT_BCA = 0x04d5,
    ASSET_ED_WAVE_BCA = 0x04d6,
    ASSET_E_DOWN_BCA = 0x04d7,
    ASSET_FALL_DIE_BCA = 0x04d8,
    ASSET_FALL_SAND_BCA = 0x04d9,
    ASSET_FIRST_CHANGE_BCA = 0x04da,
    ASSET_GAS_DIE_BCA = 0x04db,
    ASSET_GAS_WAIT_BCA = 0x04dc,
    ASSET_H_CARRY_START_BCA = 0x04dd,
    ASSET_H_CARRY_THROW_BCA = 0x04de,
    ASSET_H_CARRY_WAIT_BCA = 0x04df,
    ASSET_H_CARRY_WALK_BCA = 0x04e0,
    ASSET_KEY_GET_BCA = 0x04e1,
    ASSET_KEY_OPEN_BCA = 0x04e2,
    ASSET_LIE_END_BCA = 0x04e3,
    ASSET_LIE_WAIT_BCA = 0x04e4,
    ASSET_L_ED_AMAZED_BCA = 0x04e5,
    ASSET_L_ED_CAP_OFF_BCA = 0x04e6,
    ASSET_L_ED_CAP_OFF_WAIT_BCA = 0x04e7,
    ASSET_L_ED_LOOKUP_WAIT_BCA = 0x04e8,
    ASSET_L_ED_LOOK_MARIO_BCA = 0x04e9,
    ASSET_L_ED_LOOK_M_WAIT_BCA = 0x04ea,
    ASSET_L_ED_WAIT_BCA = 0x04eb,
    ASSET_L_ENTRY_WAIT_BCA = 0x04ec,
    ASSET_L_ENTRY_WAIT_END_BCA = 0x04ed,
    ASSET_L_FIRST_CHANGE_BCA = 0x04ee,
    ASSET_L_LIE_END_BCA = 0x04ef,
    ASSET_L_LIE_WAIT_BCA = 0x04f0,
    ASSET_L_OP_LOOK_WARIO_BCA = 0x04f1,
    ASSET_L_OP_NOD_BCA = 0x04f2,
    ASSET_L_OP_TURN_BCA = 0x04f3,
    ASSET_L_SLEEP_END_BCA = 0x04f4,
    ASSET_L_SLEEP_START_BCA = 0x04f5,
    ASSET_L_SLEEP_TO_LIE_BCA = 0x04f6,
    ASSET_L_SLEEP_WAIT_BCA = 0x04f7,
    ASSET_L_TX_DAMAGE_START_BTP = 0x04f8,
    ASSET_L_TX_DAMAGE_WAIT_BTP = 0x04f9,
    ASSET_L_TX_ED_AMAZED_BTP = 0x04fa,
    ASSET_L_TX_GAS_WAIT_BTP = 0x04fb,
    ASSET_L_TX_LIE_END_BTP = 0x04fc,
    ASSET_L_TX_LIE_WAIT_BTP = 0x04fd,
    ASSET_L_TX_RETURN_DOWN_BTP = 0x04fe,
    ASSET_L_TX_SLEEP_END_BTP = 0x04ff,
    ASSET_L_TX_SLEEP_START_BTP = 0x0500,
    ASSET_L_TX_SLEEP_TO_LIE_BTP = 0x0501,
    ASSET_L_TX_SLEEP_WAIT_BTP = 0x0502,
    ASSET_M_ENTRY_WAIT_BCA = 0x0503,
    ASSET_M_ENTRY_WAIT_END_BCA = 0x0504,
    ASSET_N_CARRY_LOST_BCA = 0x0505,
    ASSET_N_CARRY_POSE_BCA = 0x0506,
    ASSET_N_CARRY_PUT_BCA = 0x0507,
    ASSET_N_CARRY_START_BCA = 0x0508,
    ASSET_N_CARRY_WAIT_BCA = 0x0509,
    ASSET_N_CARRY_WALK_BCA = 0x050a,
    ASSET_OP_GO_BCA = 0x050b,
    ASSET_OP_WAIT_BCA = 0x050c,
    ASSET_PADDLE_1_BCA = 0x050d,
    ASSET_PADDLE_2_BCA = 0x050e,
    ASSET_PADDLE_CARRY_BCA = 0x050f,
    ASSET_PADDLE_END_BCA = 0x0510,
    ASSET_PUTON_T_CAP_BCA = 0x0511,
    ASSET_P_KOOPA_HOLD_BCA = 0x0512,
    ASSET_P_KOOPA_H_WAIT_BCA = 0x0513,
    ASSET_P_KOOPA_THROW_BCA = 0x0514,
    ASSET_RETURN_DOWN_BCA = 0x0515,
    ASSET_RETURN_NOCAP_BCA = 0x0516,
    ASSET_RETURN_STAR_BCA = 0x0517,
    ASSET_SCALE_UP_BCA = 0x0518,
    ASSET_SDROP_HEAD_BCA = 0x0519,
    ASSET_SDROP_HEAD_END_BCA = 0x051a,
    ASSET_SDROP_HEAD_WAIT_BCA = 0x051b,
    ASSET_SDROP_HIP_BCA = 0x051c,
    ASSET_SDROP_HIP_END_BCA = 0x051d,
    ASSET_SDROP_HIP_WAIT_BCA = 0x051e,
    ASSET_SDROP_LEG_BCA = 0x051f,
    ASSET_SDROP_LEG_END_BCA = 0x0520,
    ASSET_SDROP_LEG_WAIT_BCA = 0x0521,
    ASSET_SDROP_WAIT_BCA = 0x0522,
    ASSET_SDROP_WALK_BCA = 0x0523,
    ASSET_SHF_DIE_BCA = 0x0524,
    ASSET_SHOOT_BCA = 0x0525,
    ASSET_SHOOT_TO_FLY_BCA = 0x0526,
    ASSET_SLEEP_END_BCA = 0x0527,
    ASSET_SLEEP_START_BCA = 0x0528,
    ASSET_SLEEP_TO_LIE_BCA = 0x0529,
    ASSET_SLEEP_WAIT_BCA = 0x052a,
    ASSET_STAR_OPEN_BCA = 0x052b,
    ASSET_SU_HIPAT_BCA = 0x052c,
    ASSET_SU_HIPED_BCA = 0x052d,
    ASSET_SU_HIPSR_BCA = 0x052e,
    ASSET_SU_JUMP_BCA = 0x052f,
    ASSET_SU_JUMP_END_BCA = 0x0530,
    ASSET_SU_RUN_BCA = 0x0531,
    ASSET_SU_WAIT_BCA = 0x0532,
    ASSET_SU_WALK_BCA = 0x0533,
    ASSET_SU_WALK_END_BCA = 0x0534,
    ASSET_SU_WALK_START_BCA = 0x0535,
    ASSET_SWIM_BCA = 0x0536,
    ASSET_SWIM_ATTACK_BCA = 0x0537,
    ASSET_SWIM_CARRY_BCA = 0x0538,
    ASSET_SWIM_DAMAGE_BCA = 0x0539,
    ASSET_SWIM_DIE_BCA = 0x053a,
    ASSET_SWIM_IN_BCA = 0x053b,
    ASSET_SWIM_STAR_GET_BCA = 0x053c,
    ASSET_SWIM_THROW_BCA = 0x053d,
    ASSET_SWIM_WAIT_BCA = 0x053e,
    ASSET_S_DIE_BCA = 0x053f,
    ASSET_TX_DAMAGE_START_BTP = 0x0540,
    ASSET_TX_DAMAGE_WAIT_BTP = 0x0541,
    ASSET_TX_ED_KISS_TO_POSE_BTP = 0x0542,
    ASSET_TX_ED_KISS_WAIT_BTP = 0x0543,
    ASSET_TX_GAS_WAIT_BTP = 0x0544,
    ASSET_TX_LIE_END_BTP = 0x0545,
    ASSET_TX_LIE_WAIT_BTP = 0x0546,
    ASSET_TX_RETURN_DOWN_BTP = 0x0547,
    ASSET_TX_SLEEP_END_BTP = 0x0548,
    ASSET_TX_SLEEP_START_BTP = 0x0549,
    ASSET_TX_SLEEP_TO_LIE_BTP = 0x054a,
    ASSET_TX_SLEEP_WAIT_BTP = 0x054b,
    ASSET_WARIO_METAL_MODEL_BMD = 0x054c,
    ASSET_W_ED_AMAZED_WAIR_BCA = 0x054d,
    ASSET_W_ED_CAP_OFF_BCA = 0x054e,
    ASSET_W_ED_CAP_OFF_WAIT_BCA = 0x054f,
    ASSET_W_ED_LOOKUP_WAIT_BCA = 0x0550,
    ASSET_W_ED_WAIT_BCA = 0x0551,
    ASSET_W_ED_WAVE_BCA = 0x0552,
    ASSET_W_ENTRY_WAIT_BCA = 0x0553,
    ASSET_W_ENTRY_WAIT_END_BCA = 0x0554,
    ASSET_W_FIRST_CHANGE_BCA = 0x0555,
    ASSET_W_KEY_GET_BCA = 0x0556,
    ASSET_W_LIE_END_BCA = 0x0557,
    ASSET_W_LIE_WAIT_BCA = 0x0558,
    ASSET_W_OP_LOOK_LUIGI_BCA = 0x0559,
    ASSET_W_OP_NOD_BCA = 0x055a,
    ASSET_W_OP_POINT_BCA = 0x055b,
    ASSET_W_OP_TURN_BCA = 0x055c,
    ASSET_W_SLEEP_END_BCA = 0x055d,
    ASSET_W_SLEEP_START_BCA = 0x055e,
    ASSET_W_SLEEP_TO_LIE_BCA = 0x055f,
    ASSET_W_SLEEP_WAIT_BCA = 0x0560,
    ASSET_W_TX_DAMAGE_START_BTP = 0x0561,
    ASSET_W_TX_DAMAGE_WAIT_BTP = 0x0562,
    ASSET_W_TX_ED_AMAZED_BTP = 0x0563,
    ASSET_W_TX_GAS_WAIT_BTP = 0x0564,
    ASSET_W_TX_LIE_END_BTP = 0x0565,
    ASSET_W_TX_LIE_WAIT_BTP = 0x0566,
    ASSET_W_TX_RETURN_DOWN_BTP = 0x0567,
    ASSET_W_TX_SLEEP_END_BTP = 0x0568,
    ASSET_W_TX_SLEEP_START_BTP = 0x0569,
    ASSET_W_TX_SLEEP_TO_LIE_BTP = 0x056a,
    ASSET_W_TX_SLEEP_WAIT_BTP = 0x056b,
    ASSET_Y_ED_LOOKUP_WAIT_BCA = 0x056c,
    ASSET_Y_ED_LOOK_CAM_BCA = 0x056d,
    ASSET_Y_ED_SHY_TO_WAIT_BCA = 0x056e,
    ASSET_Y_ED_SHY_WAIT_BCA = 0x056f,
    ASSET_Y_ED_TURN_BCA = 0x0570,
    ASSET_Y_ED_WAIT_BCA = 0x0571,
    ASSET_Y_EGG_RUN_BCA = 0x0572,
    ASSET_Y_EGG_WAIT_BCA = 0x0573,
    ASSET_Y_LIE_END_BCA = 0x0574,
    ASSET_Y_LIE_WAIT_BCA = 0x0575,
    ASSET_Y_OP_LIE_TO_SIT_BCA = 0x0576,
    ASSET_Y_OP_SIT_TO_STAND_BCA = 0x0577,
    ASSET_Y_OP_SIT_WAIT_BCA = 0x0578,
    ASSET_Y_OP_STAND_WAIT_BCA = 0x0579,
    ASSET_Y_SLEEP_END_BCA = 0x057a,
    ASSET_Y_SLEEP_START_BCA = 0x057b,
    ASSET_Y_SLEEP_TO_LIE_BCA = 0x057c,
    ASSET_Y_SLEEP_WAIT_BCA = 0x057d,
    ASSET_Y_TX_DAMAGE_START_BTP = 0x057e,
    ASSET_Y_TX_DAMAGE_WAIT_BTP = 0x057f,
    ASSET_Y_TX_GAS_WAIT_BTP = 0x0580,
    ASSET_Y_TX_LIE_END_BTP = 0x0581,
    ASSET_Y_TX_LIE_WAIT_BTP = 0x0582,
    ASSET_Y_TX_RETURN_DOWN_BTP = 0x0583,
    ASSET_Y_TX_SLEEP_END_BTP = 0x0584,
    ASSET_Y_TX_SLEEP_START_BTP = 0x0585,
    ASSET_Y_TX_SLEEP_TO_LIE_BTP = 0x0586,
    /* Files inside an archive: 0x8000 | archive << 10 | index in it.
       Archive 0 is ARCHIVE/arc0.narc, archive 1 ARCHIVE/en1.narc. */
    ASSET_2JMP1_BCA = 0x801d,
    ASSET_2JMP2_BCA = 0x801e,
    ASSET_2JMPED_BCA = 0x801f,
    ASSET_L_RUN_BCA = 0x8020,
    ASSET_L_TX_BKDWN_BTP = 0x8021,
    ASSET_L_TX_BODYTRANS_BTP = 0x8022,
    ASSET_L_TX_FIREJMP_BTP = 0x8023,
    ASSET_L_TX_FJPEND_BTP = 0x8024,
    ASSET_L_TX_HEADTRANS_BTP = 0x8025,
    ASSET_L_TX_JFDWN_BTP = 0x8026,
    ASSET_L_TX_SDOWN_BTP = 0x8027,
    ASSET_L_TX_WAIT_BTP = 0x8028,
    ASSET_L_WAIT_BCA = 0x8029,
    ASSET_L_WALK_BCA = 0x802a,
    ASSET_W_CARRY_LOST_BCA = 0x802b,
    ASSET_W_CARRY_POSE_BCA = 0x802c,
    ASSET_W_CARRY_START_BCA = 0x802d,
    ASSET_W_CARRY_THROW_BCA = 0x802e,
    ASSET_W_CARRY_WAIT_BCA = 0x802f,
    ASSET_W_GSWING_END_BCA = 0x8030,
    ASSET_W_GSWING_POSE_BCA = 0x8031,
    ASSET_W_GSWING_START_BCA = 0x8032,
    ASSET_W_GSWING_THROW_BCA = 0x8033,
    ASSET_W_RUN_BCA = 0x8034,
    ASSET_W_TX_BKDWN_BTP = 0x8035,
    ASSET_W_TX_FIREJMP_BTP = 0x8036,
    ASSET_W_TX_FJPEND_BTP = 0x8037,
    ASSET_W_TX_JFDWN_BTP = 0x8038,
    ASSET_W_TX_SDOWN_BTP = 0x8039,
    ASSET_W_TX_WAIT_BTP = 0x803a,
    ASSET_W_WAIT_BCA = 0x803b,
    ASSET_W_WALK_BCA = 0x803c,
    ASSET_Y_EAT_BCA = 0x803d,
    ASSET_Y_EAT_FAIL_BCA = 0x803e,
    ASSET_Y_EAT_OUT_BCA = 0x803f,
    ASSET_Y_EAT_SUCCESS_BCA = 0x8040,
    ASSET_Y_ENTRY_WAIT_BCA = 0x8041,
    ASSET_Y_ENTRY_WAIT_END_BCA = 0x8042,
    ASSET_Y_HEAD_EAT_BCA = 0x8043,
    ASSET_Y_HEAD_EAT_FAIL_BCA = 0x8044,
    ASSET_Y_HEAD_EAT_OUT_BCA = 0x8045,
    ASSET_Y_HEAD_EAT_SUCCESS_BCA = 0x8046,
    ASSET_Y_LAY_EGG_BCA = 0x8047,
    ASSET_Y_RUN_BCA = 0x8048,
    ASSET_Y_TX_BKDWN_BTP = 0x8049,
    ASSET_Y_TX_FIREJMP_BTP = 0x804a,
    ASSET_Y_TX_FJPEND_BTP = 0x804b,
    ASSET_Y_TX_JFDWN_BTP = 0x804c,
    ASSET_Y_TX_SDOWN_BTP = 0x804d,
    ASSET_Y_TX_SLEEP_WAIT_BTP = 0x804e,
    ASSET_Y_TX_WAIT_BTP = 0x804f,
    ASSET_Y_WAIT_BCA = 0x8050,
    ASSET_Y_WALK_BCA = 0x8051,
    ASSET_ATTACK_1_BCA = 0x8052,
    ASSET_ATTACK_2_BCA = 0x8053,
    ASSET_ATTACK_3_BCA = 0x8054,
    ASSET_BACK_JUMP_BCA = 0x8055,
    ASSET_BACK_JUMP_END_BCA = 0x8056,
    ASSET_BKDWN_BCA = 0x8057,
    ASSET_BRAKE_BCA = 0x8058,
    ASSET_BREND_BCA = 0x8059,
    ASSET_BROAD_JUMP_BCA = 0x805a,
    ASSET_BROAD_JUMP_END_BCA = 0x805b,
    ASSET_CARRY_LOST_BCA = 0x805c,
    ASSET_CARRY_POSE_BCA = 0x805d,
    ASSET_CARRY_START_BCA = 0x805e,
    ASSET_CARRY_THROW_BCA = 0x805f,
    ASSET_CARRY_WAIT_BCA = 0x8060,
    ASSET_CARRY_WALK_BCA = 0x8061,
    ASSET_CRAWL_BCA = 0x8062,
    ASSET_CRAWL_END_BCA = 0x8063,
    ASSET_CRAWL_START_BCA = 0x8064,
    ASSET_E_SHOCK_BCA = 0x8065,
    ASSET_ENTRY_REPLY_BCA = 0x8066,
    ASSET_ENTRY_REPLY_END_BCA = 0x8067,
    ASSET_FIREJMP_BCA = 0x8068,
    ASSET_FJPEND_BCA = 0x8069,
    ASSET_FLY_POSE_BCA = 0x806a,
    ASSET_HANDSTAND_END_BCA = 0x806b,
    ASSET_HANDSTAND_JUMP_BCA = 0x806c,
    ASSET_HANDSTAND_START_BCA = 0x806d,
    ASSET_HANDSTAND_WAIT_BCA = 0x806e,
    ASSET_HANG_JUMP_UP_BCA = 0x806f,
    ASSET_HANG_START_BCA = 0x8070,
    ASSET_HANG_UP_BCA = 0x8071,
    ASSET_HANG_WAIT_BCA = 0x8072,
    ASSET_HIPAT_BCA = 0x8073,
    ASSET_HIPED_BCA = 0x8074,
    ASSET_HIPSR_BCA = 0x8075,
    ASSET_JFDWN_BCA = 0x8076,
    ASSET_JMPED_BCA = 0x8077,
    ASSET_JUMP_BCA = 0x8078,
    ASSET_JUMP_TO_FLY_BCA = 0x8079,
    ASSET_LAEND_BCA = 0x807a,
    ASSET_LAND_BCA = 0x807b,
    ASSET_LOSE_BCA = 0x807c,
    ASSET_LOST_BCA = 0x807d,
    ASSET_LUIGI_HEAD_CAP_BMD = 0x807e,
    ASSET_LUIGI_HEAD_NOCAP_BMD = 0x807f,
    ASSET_LUIGI_MODEL_BMD = 0x8080,
    ASSET_MARIO_HEAD_CAP_BMD = 0x8081,
    ASSET_MARIO_HEAD_NOCAP_BMD = 0x8082,
    ASSET_MARIO_MODEL_BMD = 0x8083,
    ASSET_MONKEY_L_TO_R_BCA = 0x8084,
    ASSET_MONKEY_R_TO_L_BCA = 0x8085,
    ASSET_MONKEY_START_BCA = 0x8086,
    ASSET_MONKEY_WAIT_L_BCA = 0x8087,
    ASSET_MONKEY_WAIT_R_BCA = 0x8088,
    ASSET_PUSH_BCA = 0x8089,
    ASSET_PUTON_CAP_BCA = 0x808a,
    ASSET_RIDE_BCA = 0x808b,
    ASSET_RIDE_START_BCA = 0x808c,
    ASSET_ROLL_BCA = 0x808d,
    ASSET_ROLL_JUMP_BCA = 0x808e,
    ASSET_ROLL_JUMP_END_BCA = 0x808f,
    ASSET_ROLL_KICK_BCA = 0x8090,
    ASSET_RUN_BCA = 0x8091,
    ASSET_SDOWN_BCA = 0x8092,
    ASSET_SFBDN_BCA = 0x8093,
    ASSET_SFFDN_BCA = 0x8094,
    ASSET_SHFDN_BCA = 0x8095,
    ASSET_SLDCT_BCA = 0x8096,
    ASSET_SLIDING_KICK_BCA = 0x8097,
    ASSET_SLIDING_KICK_END_BCA = 0x8098,
    ASSET_SLIP_BCA = 0x8099,
    ASSET_SLIPED_BCA = 0x809a,
    ASSET_SLPBK_BCA = 0x809b,
    ASSET_SLPLA_BCA = 0x809c,
    ASSET_SOFT_STEP_BCA = 0x809d,
    ASSET_SPIN_JUMP_BCA = 0x809e,
    ASSET_SPIN_JUMP_END_BCA = 0x809f,
    ASSET_SQUAT_END_BCA = 0x80a0,
    ASSET_SQUAT_START_BCA = 0x80a1,
    ASSET_SQUAT_WAIT_BCA = 0x80a2,
    ASSET_STAR_GET_BCA = 0x80a3,
    ASSET_STRUGGLE_BCA = 0x80a4,
    ASSET_TJMP1_BCA = 0x80a5,
    ASSET_TJMP2_BCA = 0x80a6,
    ASSET_TREE_CLIMB_BCA = 0x80a7,
    ASSET_TREE_POSE_BCA = 0x80a8,
    ASSET_TREE_START_BCA = 0x80a9,
    ASSET_TREE_WAIT_BCA = 0x80aa,
    ASSET_TRNED_BCA = 0x80ab,
    ASSET_TURN_BCA = 0x80ac,
    ASSET_TX_BKDWN_BTP = 0x80ad,
    ASSET_TX_FIREJMP_BTP = 0x80ae,
    ASSET_TX_FJPEND_BTP = 0x80af,
    ASSET_TX_JFDWN_BTP = 0x80b0,
    ASSET_TX_SDOWN_BTP = 0x80b1,
    ASSET_TX_WAIT_BTP = 0x80b2,
    ASSET_WAIT_BCA = 0x80b3,
    ASSET_WALK_BCA = 0x80b4,
    ASSET_WALL_WAIT_BCA = 0x80b5,
    ASSET_WALL_WALK_L_BCA = 0x80b6,
    ASSET_WALL_WALK_R_BCA = 0x80b7,
    ASSET_WARIO_HEAD_CAP_BMD = 0x80b8,
    ASSET_WARIO_HEAD_NOCAP_BMD = 0x80b9,
    ASSET_WARIO_MODEL_BMD = 0x80ba,
    ASSET_WIN_BCA = 0x80bb,
    ASSET_WING_FLUTTER_BCA = 0x80bc,
    ASSET_WING_MODEL_BMD = 0x80bd,
    ASSET_WJMP_BCA = 0x80be,
    ASSET_WSLD_BCA = 0x80bf,
    ASSET_YOSHI_CUBE_EGG_BMD = 0x80c0,
    ASSET_YOSHI_EGG_BMD = 0x80c1,
    ASSET_YOSHI_HEAD_BMD = 0x80c2,
    ASSET_YOSHI_HEAD_FILL_BMD = 0x80c3,
    ASSET_YOSHI_MODEL_BMD = 0x80c4,
    ASSET_Y_VS_HAND_UP_BCA = 0x8419,
    ASSET_Y_VS_HANDUP_WAIT_BCA = 0x841a,
    ASSET_Y_VS_LOSE_A_BCA = 0x841b,
    ASSET_Y_VS_LOSE_B_BCA = 0x841c,
    ASSET_Y_VS_LOSE_C_BCA = 0x841d,
    ASSET_Y_VS_WAIT_1P_BCA = 0x841e,
    ASSET_Y_VS_WAIT_1P_END_BCA = 0x841f,
    ASSET_Y_VS_WAIT_2P_BCA = 0x8420,
    ASSET_Y_VS_WAIT_2P_END_BCA = 0x8421,
    ASSET_Y_VS_WAIT_3P_BCA = 0x8422,
    ASSET_Y_VS_WAIT_3P_END_BCA = 0x8423,
    ASSET_Y_VS_WAIT_4P_BCA = 0x8424,
    ASSET_Y_VS_WAIT_4P_END_BCA = 0x8425,
    ASSET_Y_VS_WIN_WAIT_BCA = 0x8426
};

extern "C" void RandomState_Seed(int *p, int v);

/* daPly_c's random state, seeded to 1234 rather than LevelRng's default 1. */
inline LevelRng::LevelRng(int seed) {
    RandomState_Seed(&value, seed);
}

/* The objects this file constructs at startup, in construction order:
 * mwcc emits __sinit_d_a_ply_methods.cpp from these definitions, with one
 * __register_global_object node per handle and the random state. Their .bss
 * homes are the ROM addresses their names carry. */
LevelRng sPlayerRng(1234);
ModelFile gBMarioAllModelFile(ASSET_B_MARIO_ALL_BMD);
ModelFile gBMarioBodyModelFile(ASSET_B_MARIO_BODY_BMD);
ModelFile gBMarioHeadCapModelFile(ASSET_B_MARIO_HEAD_CAP_BMD);
ModelFile gLuigiHeadCapModelFile(ASSET_LUIGI_HEAD_CAP_BMD);
ModelFile gLuigiHeadNocapModelFile(ASSET_LUIGI_HEAD_NOCAP_BMD);
ModelFile gLuigiModelFile(ASSET_LUIGI_MODEL_BMD);
ModelFile gMarioHeadCapModelFile(ASSET_MARIO_HEAD_CAP_BMD);
ModelFile gMarioHeadNocapModelFile(ASSET_MARIO_HEAD_NOCAP_BMD);
ModelFile gMarioModelFile(ASSET_MARIO_MODEL_BMD);
ModelFile gWarioHeadCapModelFile(ASSET_WARIO_HEAD_CAP_BMD);
ModelFile gWarioHeadNocapModelFile(ASSET_WARIO_HEAD_NOCAP_BMD);
ModelFile gWarioMetalModelFile(ASSET_WARIO_METAL_MODEL_BMD);
ModelFile gWarioModelFile(ASSET_WARIO_MODEL_BMD);
ModelFile gWingModelFile(ASSET_WING_MODEL_BMD);
ModelFile gYoshiCubeEggModelFile(ASSET_YOSHI_CUBE_EGG_BMD);
ModelFile gYoshiEggModelFile(ASSET_YOSHI_EGG_BMD);
ModelFile gYoshiHeadModelFile(ASSET_YOSHI_HEAD_BMD);
ModelFile gYoshiHeadFillModelFile(ASSET_YOSHI_HEAD_FILL_BMD);
ModelFile gYoshiModelFile(ASSET_YOSHI_MODEL_BMD);
AnimFile g2jmp1AnimationFile(ASSET_2JMP1_BCA);
AnimFile g2jmp2AnimationFile(ASSET_2JMP2_BCA);
AnimFile g2jmpedAnimationFile(ASSET_2JMPED_BCA);
AnimFile gLEdAmazedAnimationFile(ASSET_L_ED_AMAZED_BCA);
AnimFile gLEdCapOffAnimationFile(ASSET_L_ED_CAP_OFF_BCA);
AnimFile gLEdCapOffWaitAnimationFile(ASSET_L_ED_CAP_OFF_WAIT_BCA);
AnimFile gLEdLookMWaitAnimationFile(ASSET_L_ED_LOOK_M_WAIT_BCA);
AnimFile gLEdLookMarioAnimationFile(ASSET_L_ED_LOOK_MARIO_BCA);
AnimFile gLEdLookupWaitAnimationFile(ASSET_L_ED_LOOKUP_WAIT_BCA);
AnimFile gLEdWaitAnimationFile(ASSET_L_ED_WAIT_BCA);
AnimFile gLEntryWaitAnimationFile(ASSET_L_ENTRY_WAIT_BCA);
AnimFile gLEntryWaitEndAnimationFile(ASSET_L_ENTRY_WAIT_END_BCA);
AnimFile gLFirstChangeAnimationFile(ASSET_L_FIRST_CHANGE_BCA);
AnimFile gLLieEndAnimationFile(ASSET_L_LIE_END_BCA);
AnimFile gLLieWaitAnimationFile(ASSET_L_LIE_WAIT_BCA);
AnimFile gLOpLookWarioAnimationFile(ASSET_L_OP_LOOK_WARIO_BCA);
AnimFile gLOpNodAnimationFile(ASSET_L_OP_NOD_BCA);
AnimFile gLOpTurnAnimationFile(ASSET_L_OP_TURN_BCA);
AnimFile gLRunAnimationFile(ASSET_L_RUN_BCA);
AnimFile gLSleepEndAnimationFile(ASSET_L_SLEEP_END_BCA);
AnimFile gLSleepStartAnimationFile(ASSET_L_SLEEP_START_BCA);
AnimFile gLSleepToLieAnimationFile(ASSET_L_SLEEP_TO_LIE_BCA);
AnimFile gLSleepWaitAnimationFile(ASSET_L_SLEEP_WAIT_BCA);
AnimFile gLWaitAnimationFile(ASSET_L_WAIT_BCA);
AnimFile gLWalkAnimationFile(ASSET_L_WALK_BCA);
AnimFile gMEntryWaitAnimationFile(ASSET_M_ENTRY_WAIT_BCA);
AnimFile gMEntryWaitEndAnimationFile(ASSET_M_ENTRY_WAIT_END_BCA);
AnimFile gWCarryLostAnimationFile(ASSET_W_CARRY_LOST_BCA);
AnimFile gWCarryPoseAnimationFile(ASSET_W_CARRY_POSE_BCA);
AnimFile gWCarryStartAnimationFile(ASSET_W_CARRY_START_BCA);
AnimFile gWCarryThrowAnimationFile(ASSET_W_CARRY_THROW_BCA);
AnimFile gWCarryWaitAnimationFile(ASSET_W_CARRY_WAIT_BCA);
AnimFile gWEdAmazedWairAnimationFile(ASSET_W_ED_AMAZED_WAIR_BCA);
AnimFile gWEdCapOffAnimationFile(ASSET_W_ED_CAP_OFF_BCA);
AnimFile gWEdCapOffWaitAnimationFile(ASSET_W_ED_CAP_OFF_WAIT_BCA);
AnimFile gWEdLookupWaitAnimationFile(ASSET_W_ED_LOOKUP_WAIT_BCA);
AnimFile gWEdWaitAnimationFile(ASSET_W_ED_WAIT_BCA);
AnimFile gWEdWaveAnimationFile(ASSET_W_ED_WAVE_BCA);
AnimFile gWEntryWaitAnimationFile(ASSET_W_ENTRY_WAIT_BCA);
AnimFile gWEntryWaitEndAnimationFile(ASSET_W_ENTRY_WAIT_END_BCA);
AnimFile gWFirstChangeAnimationFile(ASSET_W_FIRST_CHANGE_BCA);
AnimFile gWGswingEndAnimationFile(ASSET_W_GSWING_END_BCA);
AnimFile gWGswingPoseAnimationFile(ASSET_W_GSWING_POSE_BCA);
AnimFile gWGswingStartAnimationFile(ASSET_W_GSWING_START_BCA);
AnimFile gWGswingThrowAnimationFile(ASSET_W_GSWING_THROW_BCA);
AnimFile gWKeyGetAnimationFile(ASSET_W_KEY_GET_BCA);
AnimFile gWLieEndAnimationFile(ASSET_W_LIE_END_BCA);
AnimFile gWLieWaitAnimationFile(ASSET_W_LIE_WAIT_BCA);
AnimFile gWOpLookLuigiAnimationFile(ASSET_W_OP_LOOK_LUIGI_BCA);
AnimFile gWOpNodAnimationFile(ASSET_W_OP_NOD_BCA);
AnimFile gWOpPointAnimationFile(ASSET_W_OP_POINT_BCA);
AnimFile gWOpTurnAnimationFile(ASSET_W_OP_TURN_BCA);
AnimFile gWRunAnimationFile(ASSET_W_RUN_BCA);
AnimFile gWSleepEndAnimationFile(ASSET_W_SLEEP_END_BCA);
AnimFile gWSleepStartAnimationFile(ASSET_W_SLEEP_START_BCA);
AnimFile gWSleepToLieAnimationFile(ASSET_W_SLEEP_TO_LIE_BCA);
AnimFile gWSleepWaitAnimationFile(ASSET_W_SLEEP_WAIT_BCA);
AnimFile gWWaitAnimationFile(ASSET_W_WAIT_BCA);
AnimFile gWWalkAnimationFile(ASSET_W_WALK_BCA);
AnimFile gYEatAnimationFile(ASSET_Y_EAT_BCA);
AnimFile gYEatFailAnimationFile(ASSET_Y_EAT_FAIL_BCA);
AnimFile gYEatOutAnimationFile(ASSET_Y_EAT_OUT_BCA);
AnimFile gYEatSuccessAnimationFile(ASSET_Y_EAT_SUCCESS_BCA);
AnimFile gYEdLookCamAnimationFile(ASSET_Y_ED_LOOK_CAM_BCA);
AnimFile gYEdLookupWaitAnimationFile(ASSET_Y_ED_LOOKUP_WAIT_BCA);
AnimFile gYEdShyToWaitAnimationFile(ASSET_Y_ED_SHY_TO_WAIT_BCA);
AnimFile gYEdShyWaitAnimationFile(ASSET_Y_ED_SHY_WAIT_BCA);
AnimFile gYEdTurnAnimationFile(ASSET_Y_ED_TURN_BCA);
AnimFile gYEdWaitAnimationFile(ASSET_Y_ED_WAIT_BCA);
AnimFile gYEggRunAnimationFile(ASSET_Y_EGG_RUN_BCA);
AnimFile gYEggWaitAnimationFile(ASSET_Y_EGG_WAIT_BCA);
AnimFile gYEntryWaitAnimationFile(ASSET_Y_ENTRY_WAIT_BCA);
AnimFile gYEntryWaitEndAnimationFile(ASSET_Y_ENTRY_WAIT_END_BCA);
AnimFile gYHeadEatAnimationFile(ASSET_Y_HEAD_EAT_BCA);
AnimFile gYHeadEatFailAnimationFile(ASSET_Y_HEAD_EAT_FAIL_BCA);
AnimFile gYHeadEatOutAnimationFile(ASSET_Y_HEAD_EAT_OUT_BCA);
AnimFile gYHeadEatSuccessAnimationFile(ASSET_Y_HEAD_EAT_SUCCESS_BCA);
AnimFile gYLayEggAnimationFile(ASSET_Y_LAY_EGG_BCA);
AnimFile gYLieEndAnimationFile(ASSET_Y_LIE_END_BCA);
AnimFile gYLieWaitAnimationFile(ASSET_Y_LIE_WAIT_BCA);
AnimFile gYOpLieToSitAnimationFile(ASSET_Y_OP_LIE_TO_SIT_BCA);
AnimFile gYOpSitToStandAnimationFile(ASSET_Y_OP_SIT_TO_STAND_BCA);
AnimFile gYOpSitWaitAnimationFile(ASSET_Y_OP_SIT_WAIT_BCA);
AnimFile gYOpStandWaitAnimationFile(ASSET_Y_OP_STAND_WAIT_BCA);
AnimFile gYRunAnimationFile(ASSET_Y_RUN_BCA);
AnimFile gYSleepEndAnimationFile(ASSET_Y_SLEEP_END_BCA);
AnimFile gYSleepStartAnimationFile(ASSET_Y_SLEEP_START_BCA);
AnimFile gYSleepToLieAnimationFile(ASSET_Y_SLEEP_TO_LIE_BCA);
AnimFile gYSleepWaitAnimationFile(ASSET_Y_SLEEP_WAIT_BCA);
AnimFile gYVsHandUpAnimationFile(ASSET_Y_VS_HAND_UP_BCA);
AnimFile gYVsHandupWaitAnimationFile(ASSET_Y_VS_HANDUP_WAIT_BCA);
AnimFile gYVsLoseAAnimationFile(ASSET_Y_VS_LOSE_A_BCA);
AnimFile gYVsLoseBAnimationFile(ASSET_Y_VS_LOSE_B_BCA);
AnimFile gYVsLoseCAnimationFile(ASSET_Y_VS_LOSE_C_BCA);
AnimFile gYVsWait1PAnimationFile(ASSET_Y_VS_WAIT_1P_BCA);
AnimFile gYVsWait1PEndAnimationFile(ASSET_Y_VS_WAIT_1P_END_BCA);
AnimFile gYVsWait2PAnimationFile(ASSET_Y_VS_WAIT_2P_BCA);
AnimFile gYVsWait2PEndAnimationFile(ASSET_Y_VS_WAIT_2P_END_BCA);
AnimFile gYVsWait3PAnimationFile(ASSET_Y_VS_WAIT_3P_BCA);
AnimFile gYVsWait3PEndAnimationFile(ASSET_Y_VS_WAIT_3P_END_BCA);
AnimFile gYVsWait4PAnimationFile(ASSET_Y_VS_WAIT_4P_BCA);
AnimFile gYVsWait4PEndAnimationFile(ASSET_Y_VS_WAIT_4P_END_BCA);
AnimFile gYVsWinWaitAnimationFile(ASSET_Y_VS_WIN_WAIT_BCA);
AnimFile gYWaitAnimationFile(ASSET_Y_WAIT_BCA);
AnimFile gYWalkAnimationFile(ASSET_Y_WALK_BCA);
AnimFile gAttack1AnimationFile(ASSET_ATTACK_1_BCA);
AnimFile gAttack2AnimationFile(ASSET_ATTACK_2_BCA);
AnimFile gAttack3AnimationFile(ASSET_ATTACK_3_BCA);
AnimFile gBMarioStartAnimationFile(ASSET_B_MARIO_START_BCA);
AnimFile gBackJumpAnimationFile(ASSET_BACK_JUMP_BCA);
AnimFile gBackJumpEndAnimationFile(ASSET_BACK_JUMP_END_BCA);
AnimFile gBkdwnAnimationFile(ASSET_BKDWN_BCA);
AnimFile gBrakeAnimationFile(ASSET_BRAKE_BCA);
AnimFile gBrendAnimationFile(ASSET_BREND_BCA);
AnimFile gBroadJumpAnimationFile(ASSET_BROAD_JUMP_BCA);
AnimFile gBroadJumpEndAnimationFile(ASSET_BROAD_JUMP_END_BCA);
AnimFile gCarryLostAnimationFile(ASSET_CARRY_LOST_BCA);
AnimFile gCarryPoseAnimationFile(ASSET_CARRY_POSE_BCA);
AnimFile gCarryStartAnimationFile(ASSET_CARRY_START_BCA);
AnimFile gCarryThrowAnimationFile(ASSET_CARRY_THROW_BCA);
AnimFile gCarryWaitAnimationFile(ASSET_CARRY_WAIT_BCA);
AnimFile gCarryWalkAnimationFile(ASSET_CARRY_WALK_BCA);
AnimFile gColdWaitAnimationFile(ASSET_COLD_WAIT_BCA);
AnimFile gColdWaitEndAnimationFile(ASSET_COLD_WAIT_END_BCA);
AnimFile gColdWaitStartAnimationFile(ASSET_COLD_WAIT_START_BCA);
AnimFile gCrawlAnimationFile(ASSET_CRAWL_BCA);
AnimFile gCrawlEndAnimationFile(ASSET_CRAWL_END_BCA);
AnimFile gCrawlStartAnimationFile(ASSET_CRAWL_START_BCA);
AnimFile gDamageStartAnimationFile(ASSET_DAMAGE_START_BCA);
AnimFile gDamageWaitAnimationFile(ASSET_DAMAGE_WAIT_BCA);
AnimFile gDoorPullAnimationFile(ASSET_DOOR_PULL_BCA);
AnimFile gDoorPushAnimationFile(ASSET_DOOR_PUSH_BCA);
AnimFile gDrownDieAnimationFile(ASSET_DROWN_DIE_BCA);
AnimFile gEDownAnimationFile(ASSET_E_DOWN_BCA);
AnimFile gEShockAnimationFile(ASSET_E_SHOCK_BCA);
AnimFile gEdCapOffAnimationFile(ASSET_ED_CAP_OFF_BCA);
AnimFile gEdCapOffWaitAnimationFile(ASSET_ED_CAP_OFF_WAIT_BCA);
AnimFile gEdFlyAnimationFile(ASSET_ED_FLY_BCA);
AnimFile gEdFlyStartAnimationFile(ASSET_ED_FLY_START_BCA);
AnimFile gEdKissToPoseAnimationFile(ASSET_ED_KISS_TO_POSE_BCA);
AnimFile gEdKissWaitAnimationFile(ASSET_ED_KISS_WAIT_BCA);
AnimFile gEdLookLeftAnimationFile(ASSET_ED_LOOK_LEFT_BCA);
AnimFile gEdLookLeftEndAnimationFile(ASSET_ED_LOOK_LEFT_END_BCA);
AnimFile gEdLookLeftWaitAnimationFile(ASSET_ED_LOOK_LEFT_WAIT_BCA);
AnimFile gEdNodAnimationFile(ASSET_ED_NOD_BCA);
AnimFile gEdPutupWaitAnimationFile(ASSET_ED_PUTUP_WAIT_BCA);
AnimFile gEdWaitAnimationFile(ASSET_ED_WAIT_BCA);
AnimFile gEdWaveAnimationFile(ASSET_ED_WAVE_BCA);
AnimFile gEntryReplyAnimationFile(ASSET_ENTRY_REPLY_BCA);
AnimFile gEntryReplyEndAnimationFile(ASSET_ENTRY_REPLY_END_BCA);
AnimFile gFallDieAnimationFile(ASSET_FALL_DIE_BCA);
AnimFile gFallSandAnimationFile(ASSET_FALL_SAND_BCA);
AnimFile gFirejmpAnimationFile(ASSET_FIREJMP_BCA);
AnimFile gFirstChangeAnimationFile(ASSET_FIRST_CHANGE_BCA);
AnimFile gFjpendAnimationFile(ASSET_FJPEND_BCA);
AnimFile gFlyPoseAnimationFile(ASSET_FLY_POSE_BCA);
AnimFile gGasDieAnimationFile(ASSET_GAS_DIE_BCA);
AnimFile gGasWaitAnimationFile(ASSET_GAS_WAIT_BCA);
AnimFile gHCarryStartAnimationFile(ASSET_H_CARRY_START_BCA);
AnimFile gHCarryThrowAnimationFile(ASSET_H_CARRY_THROW_BCA);
AnimFile gHCarryWaitAnimationFile(ASSET_H_CARRY_WAIT_BCA);
AnimFile gHCarryWalkAnimationFile(ASSET_H_CARRY_WALK_BCA);
AnimFile gHandstandEndAnimationFile(ASSET_HANDSTAND_END_BCA);
AnimFile gHandstandJumpAnimationFile(ASSET_HANDSTAND_JUMP_BCA);
AnimFile gHandstandStartAnimationFile(ASSET_HANDSTAND_START_BCA);
AnimFile gHandstandWaitAnimationFile(ASSET_HANDSTAND_WAIT_BCA);
AnimFile gHangJumpUpAnimationFile(ASSET_HANG_JUMP_UP_BCA);
AnimFile gHangStartAnimationFile(ASSET_HANG_START_BCA);
AnimFile gHangUpAnimationFile(ASSET_HANG_UP_BCA);
AnimFile gHangWaitAnimationFile(ASSET_HANG_WAIT_BCA);
AnimFile gHipatAnimationFile(ASSET_HIPAT_BCA);
AnimFile gHipedAnimationFile(ASSET_HIPED_BCA);
AnimFile gHipsrAnimationFile(ASSET_HIPSR_BCA);
AnimFile gJfdwnAnimationFile(ASSET_JFDWN_BCA);
AnimFile gJmpedAnimationFile(ASSET_JMPED_BCA);
AnimFile gJumpAnimationFile(ASSET_JUMP_BCA);
AnimFile gJumpToFlyAnimationFile(ASSET_JUMP_TO_FLY_BCA);
AnimFile gKeyGetAnimationFile(ASSET_KEY_GET_BCA);
AnimFile gKeyOpenAnimationFile(ASSET_KEY_OPEN_BCA);
AnimFile gLaendAnimationFile(ASSET_LAEND_BCA);
AnimFile gLandAnimationFile(ASSET_LAND_BCA);
AnimFile gLieEndAnimationFile(ASSET_LIE_END_BCA);
AnimFile gLieWaitAnimationFile(ASSET_LIE_WAIT_BCA);
AnimFile gLoseAnimationFile(ASSET_LOSE_BCA);
AnimFile gLostAnimationFile(ASSET_LOST_BCA);
AnimFile gMonkeyLToRAnimationFile(ASSET_MONKEY_L_TO_R_BCA);
AnimFile gMonkeyRToLAnimationFile(ASSET_MONKEY_R_TO_L_BCA);
AnimFile gMonkeyStartAnimationFile(ASSET_MONKEY_START_BCA);
AnimFile gMonkeyWaitLAnimationFile(ASSET_MONKEY_WAIT_L_BCA);
AnimFile gMonkeyWaitRAnimationFile(ASSET_MONKEY_WAIT_R_BCA);
AnimFile gNCarryLostAnimationFile(ASSET_N_CARRY_LOST_BCA);
AnimFile gNCarryPoseAnimationFile(ASSET_N_CARRY_POSE_BCA);
AnimFile gNCarryPutAnimationFile(ASSET_N_CARRY_PUT_BCA);
AnimFile gNCarryStartAnimationFile(ASSET_N_CARRY_START_BCA);
AnimFile gNCarryWaitAnimationFile(ASSET_N_CARRY_WAIT_BCA);
AnimFile gNCarryWalkAnimationFile(ASSET_N_CARRY_WALK_BCA);
AnimFile gOpGoAnimationFile(ASSET_OP_GO_BCA);
AnimFile gOpWaitAnimationFile(ASSET_OP_WAIT_BCA);
AnimFile gPKoopaHWaitAnimationFile(ASSET_P_KOOPA_H_WAIT_BCA);
AnimFile gPKoopaHoldAnimationFile(ASSET_P_KOOPA_HOLD_BCA);
AnimFile gPKoopaThrowAnimationFile(ASSET_P_KOOPA_THROW_BCA);
AnimFile gPaddle1AnimationFile(ASSET_PADDLE_1_BCA);
AnimFile gPaddle2AnimationFile(ASSET_PADDLE_2_BCA);
AnimFile gPaddleCarryAnimationFile(ASSET_PADDLE_CARRY_BCA);
AnimFile gPaddleEndAnimationFile(ASSET_PADDLE_END_BCA);
AnimFile gPushAnimationFile(ASSET_PUSH_BCA);
AnimFile gPutonCapAnimationFile(ASSET_PUTON_CAP_BCA);
AnimFile gPutonTCapAnimationFile(ASSET_PUTON_T_CAP_BCA);
AnimFile gReturnDownAnimationFile(ASSET_RETURN_DOWN_BCA);
AnimFile gReturnNocapAnimationFile(ASSET_RETURN_NOCAP_BCA);
AnimFile gReturnStarAnimationFile(ASSET_RETURN_STAR_BCA);
AnimFile gRideAnimationFile(ASSET_RIDE_BCA);
AnimFile gRideStartAnimationFile(ASSET_RIDE_START_BCA);
AnimFile gRollAnimationFile(ASSET_ROLL_BCA);
AnimFile gRollJumpAnimationFile(ASSET_ROLL_JUMP_BCA);
AnimFile gRollJumpEndAnimationFile(ASSET_ROLL_JUMP_END_BCA);
AnimFile gRollKickAnimationFile(ASSET_ROLL_KICK_BCA);
AnimFile gRunAnimationFile(ASSET_RUN_BCA);
AnimFile gSDieAnimationFile(ASSET_S_DIE_BCA);
AnimFile gScaleUpAnimationFile(ASSET_SCALE_UP_BCA);
AnimFile gSdownAnimationFile(ASSET_SDOWN_BCA);
AnimFile gSdropHeadAnimationFile(ASSET_SDROP_HEAD_BCA);
AnimFile gSdropHeadEndAnimationFile(ASSET_SDROP_HEAD_END_BCA);
AnimFile gSdropHeadWaitAnimationFile(ASSET_SDROP_HEAD_WAIT_BCA);
AnimFile gSdropHipAnimationFile(ASSET_SDROP_HIP_BCA);
AnimFile gSdropHipEndAnimationFile(ASSET_SDROP_HIP_END_BCA);
AnimFile gSdropHipWaitAnimationFile(ASSET_SDROP_HIP_WAIT_BCA);
AnimFile gSdropLegAnimationFile(ASSET_SDROP_LEG_BCA);
AnimFile gSdropLegEndAnimationFile(ASSET_SDROP_LEG_END_BCA);
AnimFile gSdropLegWaitAnimationFile(ASSET_SDROP_LEG_WAIT_BCA);
AnimFile gSdropWaitAnimationFile(ASSET_SDROP_WAIT_BCA);
AnimFile gSdropWalkAnimationFile(ASSET_SDROP_WALK_BCA);
AnimFile gSfbdnAnimationFile(ASSET_SFBDN_BCA);
AnimFile gSffdnAnimationFile(ASSET_SFFDN_BCA);
AnimFile gShfDieAnimationFile(ASSET_SHF_DIE_BCA);
AnimFile gShfdnAnimationFile(ASSET_SHFDN_BCA);
AnimFile gShootAnimationFile(ASSET_SHOOT_BCA);
AnimFile gShootToFlyAnimationFile(ASSET_SHOOT_TO_FLY_BCA);
AnimFile gSldctAnimationFile(ASSET_SLDCT_BCA);
AnimFile gSleepEndAnimationFile(ASSET_SLEEP_END_BCA);
AnimFile gSleepStartAnimationFile(ASSET_SLEEP_START_BCA);
AnimFile gSleepToLieAnimationFile(ASSET_SLEEP_TO_LIE_BCA);
AnimFile gSleepWaitAnimationFile(ASSET_SLEEP_WAIT_BCA);
AnimFile gSlidingKickAnimationFile(ASSET_SLIDING_KICK_BCA);
AnimFile gSlidingKickEndAnimationFile(ASSET_SLIDING_KICK_END_BCA);
AnimFile gSlipAnimationFile(ASSET_SLIP_BCA);
AnimFile gSlipedAnimationFile(ASSET_SLIPED_BCA);
AnimFile gSlpbkAnimationFile(ASSET_SLPBK_BCA);
AnimFile gSlplaAnimationFile(ASSET_SLPLA_BCA);
AnimFile gSoftStepAnimationFile(ASSET_SOFT_STEP_BCA);
AnimFile gSpinJumpAnimationFile(ASSET_SPIN_JUMP_BCA);
AnimFile gSpinJumpEndAnimationFile(ASSET_SPIN_JUMP_END_BCA);
AnimFile gSquatEndAnimationFile(ASSET_SQUAT_END_BCA);
AnimFile gSquatStartAnimationFile(ASSET_SQUAT_START_BCA);
AnimFile gSquatWaitAnimationFile(ASSET_SQUAT_WAIT_BCA);
AnimFile gStarGetAnimationFile(ASSET_STAR_GET_BCA);
AnimFile gStarOpenAnimationFile(ASSET_STAR_OPEN_BCA);
AnimFile gStruggleAnimationFile(ASSET_STRUGGLE_BCA);
AnimFile gSuHipatAnimationFile(ASSET_SU_HIPAT_BCA);
AnimFile gSuHipedAnimationFile(ASSET_SU_HIPED_BCA);
AnimFile gSuHipsrAnimationFile(ASSET_SU_HIPSR_BCA);
AnimFile gSuJumpAnimationFile(ASSET_SU_JUMP_BCA);
AnimFile gSuJumpEndAnimationFile(ASSET_SU_JUMP_END_BCA);
AnimFile gSuRunAnimationFile(ASSET_SU_RUN_BCA);
AnimFile gSuWaitAnimationFile(ASSET_SU_WAIT_BCA);
AnimFile gSuWalkAnimationFile(ASSET_SU_WALK_BCA);
AnimFile gSuWalkEndAnimationFile(ASSET_SU_WALK_END_BCA);
AnimFile gSuWalkStartAnimationFile(ASSET_SU_WALK_START_BCA);
AnimFile gSwimAnimationFile(ASSET_SWIM_BCA);
AnimFile gSwimAttackAnimationFile(ASSET_SWIM_ATTACK_BCA);
AnimFile gSwimCarryAnimationFile(ASSET_SWIM_CARRY_BCA);
AnimFile gSwimDamageAnimationFile(ASSET_SWIM_DAMAGE_BCA);
AnimFile gSwimDieAnimationFile(ASSET_SWIM_DIE_BCA);
AnimFile gSwimInAnimationFile(ASSET_SWIM_IN_BCA);
AnimFile gSwimStarGetAnimationFile(ASSET_SWIM_STAR_GET_BCA);
AnimFile gSwimThrowAnimationFile(ASSET_SWIM_THROW_BCA);
AnimFile gSwimWaitAnimationFile(ASSET_SWIM_WAIT_BCA);
AnimFile gTjmp1AnimationFile(ASSET_TJMP1_BCA);
AnimFile gTjmp2AnimationFile(ASSET_TJMP2_BCA);
AnimFile gTreeClimbAnimationFile(ASSET_TREE_CLIMB_BCA);
AnimFile gTreePoseAnimationFile(ASSET_TREE_POSE_BCA);
AnimFile gTreeStartAnimationFile(ASSET_TREE_START_BCA);
AnimFile gTreeWaitAnimationFile(ASSET_TREE_WAIT_BCA);
AnimFile gTrnedAnimationFile(ASSET_TRNED_BCA);
AnimFile gTurnAnimationFile(ASSET_TURN_BCA);
AnimFile gWaitAnimationFile(ASSET_WAIT_BCA);
AnimFile gWalkAnimationFile(ASSET_WALK_BCA);
AnimFile gWallWaitAnimationFile(ASSET_WALL_WAIT_BCA);
AnimFile gWallWalkLAnimationFile(ASSET_WALL_WALK_L_BCA);
AnimFile gWallWalkRAnimationFile(ASSET_WALL_WALK_R_BCA);
AnimFile gWinAnimationFile(ASSET_WIN_BCA);
AnimFile gWingFlutterAnimationFile(ASSET_WING_FLUTTER_BCA);
AnimFile gWjmpAnimationFile(ASSET_WJMP_BCA);
AnimFile gWsldAnimationFile(ASSET_WSLD_BCA);
TexSeqFile gLTxBkdwnTexSeqFile(ASSET_L_TX_BKDWN_BTP);
TexSeqFile gLTxBodytransTexSeqFile(ASSET_L_TX_BODYTRANS_BTP);
TexSeqFile gLTxDamageStartTexSeqFile(ASSET_L_TX_DAMAGE_START_BTP);
TexSeqFile gLTxDamageWaitTexSeqFile(ASSET_L_TX_DAMAGE_WAIT_BTP);
TexSeqFile gLTxEdAmazedTexSeqFile(ASSET_L_TX_ED_AMAZED_BTP);
TexSeqFile gLTxFirejmpTexSeqFile(ASSET_L_TX_FIREJMP_BTP);
TexSeqFile gLTxFjpendTexSeqFile(ASSET_L_TX_FJPEND_BTP);
TexSeqFile gLTxGasWaitTexSeqFile(ASSET_L_TX_GAS_WAIT_BTP);
TexSeqFile gLTxHeadtransTexSeqFile(ASSET_L_TX_HEADTRANS_BTP);
TexSeqFile gLTxJfdwnTexSeqFile(ASSET_L_TX_JFDWN_BTP);
TexSeqFile gLTxLieEndTexSeqFile(ASSET_L_TX_LIE_END_BTP);
TexSeqFile gLTxLieWaitTexSeqFile(ASSET_L_TX_LIE_WAIT_BTP);
TexSeqFile gLTxReturnDownTexSeqFile(ASSET_L_TX_RETURN_DOWN_BTP);
TexSeqFile gLTxSdownTexSeqFile(ASSET_L_TX_SDOWN_BTP);
TexSeqFile gLTxSleepEndTexSeqFile(ASSET_L_TX_SLEEP_END_BTP);
TexSeqFile gLTxSleepStartTexSeqFile(ASSET_L_TX_SLEEP_START_BTP);
TexSeqFile gLTxSleepToLieTexSeqFile(ASSET_L_TX_SLEEP_TO_LIE_BTP);
TexSeqFile gLTxSleepWaitTexSeqFile(ASSET_L_TX_SLEEP_WAIT_BTP);
TexSeqFile gLTxWaitTexSeqFile(ASSET_L_TX_WAIT_BTP);
TexSeqFile gWTxBkdwnTexSeqFile(ASSET_W_TX_BKDWN_BTP);
TexSeqFile gWTxDamageStartTexSeqFile(ASSET_W_TX_DAMAGE_START_BTP);
TexSeqFile gWTxDamageWaitTexSeqFile(ASSET_W_TX_DAMAGE_WAIT_BTP);
TexSeqFile gWTxEdAmazedTexSeqFile(ASSET_W_TX_ED_AMAZED_BTP);
TexSeqFile gWTxFirejmpTexSeqFile(ASSET_W_TX_FIREJMP_BTP);
TexSeqFile gWTxFjpendTexSeqFile(ASSET_W_TX_FJPEND_BTP);
TexSeqFile gWTxGasWaitTexSeqFile(ASSET_W_TX_GAS_WAIT_BTP);
TexSeqFile gWTxJfdwnTexSeqFile(ASSET_W_TX_JFDWN_BTP);
TexSeqFile gWTxLieEndTexSeqFile(ASSET_W_TX_LIE_END_BTP);
TexSeqFile gWTxLieWaitTexSeqFile(ASSET_W_TX_LIE_WAIT_BTP);
TexSeqFile gWTxReturnDownTexSeqFile(ASSET_W_TX_RETURN_DOWN_BTP);
TexSeqFile gWTxSdownTexSeqFile(ASSET_W_TX_SDOWN_BTP);
TexSeqFile gWTxSleepEndTexSeqFile(ASSET_W_TX_SLEEP_END_BTP);
TexSeqFile gWTxSleepStartTexSeqFile(ASSET_W_TX_SLEEP_START_BTP);
TexSeqFile gWTxSleepToLieTexSeqFile(ASSET_W_TX_SLEEP_TO_LIE_BTP);
TexSeqFile gWTxSleepWaitTexSeqFile(ASSET_W_TX_SLEEP_WAIT_BTP);
TexSeqFile gWTxWaitTexSeqFile(ASSET_W_TX_WAIT_BTP);
TexSeqFile gYTxBkdwnTexSeqFile(ASSET_Y_TX_BKDWN_BTP);
TexSeqFile gYTxDamageStartTexSeqFile(ASSET_Y_TX_DAMAGE_START_BTP);
TexSeqFile gYTxDamageWaitTexSeqFile(ASSET_Y_TX_DAMAGE_WAIT_BTP);
TexSeqFile gYTxFirejmpTexSeqFile(ASSET_Y_TX_FIREJMP_BTP);
TexSeqFile gYTxFjpendTexSeqFile(ASSET_Y_TX_FJPEND_BTP);
TexSeqFile gYTxGasWaitTexSeqFile(ASSET_Y_TX_GAS_WAIT_BTP);
TexSeqFile gYTxJfdwnTexSeqFile(ASSET_Y_TX_JFDWN_BTP);
TexSeqFile gYTxLieEndTexSeqFile(ASSET_Y_TX_LIE_END_BTP);
TexSeqFile gYTxLieWaitTexSeqFile(ASSET_Y_TX_LIE_WAIT_BTP);
TexSeqFile gYTxReturnDownTexSeqFile(ASSET_Y_TX_RETURN_DOWN_BTP);
TexSeqFile gYTxSdownTexSeqFile(ASSET_Y_TX_SDOWN_BTP);
TexSeqFile gYTxSleepEndTexSeqFile(ASSET_Y_TX_SLEEP_END_BTP);
TexSeqFile gYTxSleepStartTexSeqFile(ASSET_Y_TX_SLEEP_START_BTP);
TexSeqFile gYTxSleepToLieTexSeqFile(ASSET_Y_TX_SLEEP_TO_LIE_BTP);
TexSeqFile gYTxSleepWaitTexSeqFile(ASSET_Y_TX_SLEEP_WAIT_BTP);
TexSeqFile gYTxWaitTexSeqFile(ASSET_Y_TX_WAIT_BTP);
TexSeqFile gTxBkdwnTexSeqFile(ASSET_TX_BKDWN_BTP);
TexSeqFile gTxDamageStartTexSeqFile(ASSET_TX_DAMAGE_START_BTP);
TexSeqFile gTxDamageWaitTexSeqFile(ASSET_TX_DAMAGE_WAIT_BTP);
TexSeqFile gTxEdKissToPoseTexSeqFile(ASSET_TX_ED_KISS_TO_POSE_BTP);
TexSeqFile gTxEdKissWaitTexSeqFile(ASSET_TX_ED_KISS_WAIT_BTP);
TexSeqFile gTxFirejmpTexSeqFile(ASSET_TX_FIREJMP_BTP);
TexSeqFile gTxFjpendTexSeqFile(ASSET_TX_FJPEND_BTP);
TexSeqFile gTxGasWaitTexSeqFile(ASSET_TX_GAS_WAIT_BTP);
TexSeqFile gTxJfdwnTexSeqFile(ASSET_TX_JFDWN_BTP);
TexSeqFile gTxLieEndTexSeqFile(ASSET_TX_LIE_END_BTP);
TexSeqFile gTxLieWaitTexSeqFile(ASSET_TX_LIE_WAIT_BTP);
TexSeqFile gTxReturnDownTexSeqFile(ASSET_TX_RETURN_DOWN_BTP);
TexSeqFile gTxSdownTexSeqFile(ASSET_TX_SDOWN_BTP);
TexSeqFile gTxSleepEndTexSeqFile(ASSET_TX_SLEEP_END_BTP);
TexSeqFile gTxSleepStartTexSeqFile(ASSET_TX_SLEEP_START_BTP);
TexSeqFile gTxSleepToLieTexSeqFile(ASSET_TX_SLEEP_TO_LIE_BTP);
TexSeqFile gTxSleepWaitTexSeqFile(ASSET_TX_SLEEP_WAIT_BTP);
TexSeqFile gTxWaitTexSeqFile(ASSET_TX_WAIT_BTP);

/* The states, each its Init, Main and Cleanup handlers. The initializer
 * copies every pointer to member from its .data constant. */
daPly_c::State St_Walk = {&daPly_c::St_Walk_Init, &daPly_c::St_Walk_Main, 0};
daPly_c::State daPly_c::ST_WAIT = {&daPly_c::St_Wait_Init, &daPly_c::St_Wait_Main,
                                   &daPly_c::St_Wait_Cleanup};
daPly_c::State St_TurnAround = {&daPly_c::St_TurnAround_Init, &daPly_c::St_TurnAround_Main,
                                      0};
daPly_c::State St_Jump = {&daPly_c::St_Jump_Init, &daPly_c::St_Jump_Main, 0};
daPly_c::State St_Fall = {&daPly_c::St_Fall_Init, &daPly_c::St_Fall_Main, 0};
daPly_c::State St_SideFlip = {&daPly_c::St_SideFlip_Init, &daPly_c::St_SideFlip_Main, 0};
daPly_c::State St_SlideKickRecover = {&daPly_c::St_SlideKickRecover_Init,
                                      &daPly_c::St_SideFlip_Main, 0};
daPly_c::State St_Fly = {&daPly_c::St_Fly_Init, &daPly_c::St_Fly_Main, 0};
daPly_c::State daPly_c::ST_OWL = {&daPly_c::St_Owl_Init, &daPly_c::St_Owl_Main,
                                  &daPly_c::St_Owl_Cleanup};
daPly_c::State St_WindCarry = {&daPly_c::St_WindCarry_Init, &daPly_c::St_WindCarry_Main, 0};
daPly_c::State St_Balloon = {&daPly_c::St_Balloon_Init, &daPly_c::St_Balloon_Main,
                                      &daPly_c::St_Balloon_Cleanup};
daPly_c::State St_TornadoSpin = {&daPly_c::St_TornadoSpin_Init, &daPly_c::St_TornadoSpin_Main,
                                      0};
daPly_c::State St_Cannon = {&daPly_c::St_Cannon_Init, &daPly_c::St_Cannon_Main,
                                      &daPly_c::St_Cannon_Cleanup};
daPly_c::State St_Shell = {&daPly_c::St_Shell_Init, &daPly_c::St_Shell_Main,
                                      &daPly_c::St_Shell_Cleanup};
daPly_c::State St_StomachSlide = {&daPly_c::St_StomachSlide_Init,
                                      &daPly_c::St_StomachSlide_Main, 0};
daPly_c::State St_ButtSlide = {&daPly_c::St_ButtSlide_Init, &daPly_c::St_ButtSlide_Main, 0};
daPly_c::State St_HoldLight = {&daPly_c::St_HoldLight_Init, &daPly_c::St_HoldLight_Main,
                                      &daPly_c::St_HoldLight_Cleanup};
daPly_c::State St_HoldHeavy = {&daPly_c::St_HoldHeavy_Init, &daPly_c::St_HoldHeavy_Main, 0};
daPly_c::State St_WallSlide = {&daPly_c::St_WallSlide_Init, &daPly_c::St_WallSlide_Main, 0};
daPly_c::State St_WallJump = {&daPly_c::St_WallJump_Init, &daPly_c::St_WallJump_Main, 0};
daPly_c::State St_SlopeJump = {&daPly_c::St_SlopeJump_Init, &daPly_c::St_SlopeJump_Main, 0};
daPly_c::State St_Land = {&daPly_c::St_Land_Init, &daPly_c::St_Land_Main, 0};
daPly_c::State St_OnWall = {&daPly_c::St_OnWall_Init, &daPly_c::St_OnWall_Main, 0};
daPly_c::State St_Spin = {&daPly_c::St_Spin_Init, &daPly_c::St_Spin_Main,
                                      &daPly_c::St_Spin_Cleanup};
daPly_c::State St_CrazedCrate = {&daPly_c::St_CrazedCrate_Init, &daPly_c::St_CrazedCrate_Main,
                                      &daPly_c::St_CrazedCrate_Cleanup};
daPly_c::State St_WaitQuicksand = {&daPly_c::St_WaitQuicksand_Init,
                                      &daPly_c::St_WaitQuicksand_Main, 0};
daPly_c::State St_JumpQuicksand = {&daPly_c::St_JumpQuicksand_Init,
                                      &daPly_c::St_JumpQuicksand_Main, 0};
daPly_c::State St_Crouch = {&daPly_c::St_Crouch_Init, &daPly_c::St_Crouch_Main, 0};
daPly_c::State St_Crawl = {&daPly_c::St_Crawl_Init, &daPly_c::St_Crawl_Main, 0};
daPly_c::State St_BackFlip = {&daPly_c::St_BackFlip_Init, &daPly_c::St_SideFlip_Main, 0};
daPly_c::State St_LongJump = {&daPly_c::St_LongJump_Init, &daPly_c::St_LongJump_Main, 0};
daPly_c::State St_PunchKick = {&daPly_c::St_PunchKick_Init, &daPly_c::St_PunchKick_Main, 0};
daPly_c::State St_GroundPound = {&daPly_c::St_GroundPound_Init, &daPly_c::St_GroundPound_Main,
                                      &daPly_c::St_GroundPound_Cleanup};
daPly_c::State St_Dive = {&daPly_c::St_Dive_Init, &daPly_c::St_StomachSlide_Main, 0};
daPly_c::State St_Throw = {&daPly_c::St_Throw_Init, &daPly_c::St_Throw_Main, 0};
daPly_c::State St_GrabBowserTail = {&daPly_c::St_GrabBowserTail_Init,
                                      &daPly_c::St_GrabBowserTail_Main,
                                      &daPly_c::St_GrabBowserTail_Cleanup};
daPly_c::State St_SwingPlayer = {&daPly_c::St_SwingPlayer_Init, &daPly_c::St_SwingPlayer_Main,
                                      &daPly_c::St_SwingPlayer_Cleanup};
daPly_c::State St_SweepKick = {&daPly_c::St_SweepKick_Init, &daPly_c::St_SweepKick_Main, 0};
daPly_c::State St_SlideKick = {&daPly_c::St_SlideKick_Init, &daPly_c::St_SlideKick_Main, 0};
daPly_c::State St_CameraZoom = {&daPly_c::St_CameraZoom_Init, &daPly_c::St_CameraZoom_Main,
                                      &daPly_c::St_CameraZoom_Cleanup};
daPly_c::State St_Null = {&daPly_c::St_Null_Init, &daPly_c::St_Null_Main,
                                      &daPly_c::St_Null_Cleanup};
daPly_c::State St_Swim = {&daPly_c::St_Swim_Init, &daPly_c::St_Swim_Main,
                                      &daPly_c::St_Swim_Cleanup};
daPly_c::State St_WaterJump = {&daPly_c::St_WaterJump_Init, &daPly_c::St_SideFlip_Main, 0};
daPly_c::State St_MetalWaterGround = {&daPly_c::St_MetalWaterGround_Init,
                                      &daPly_c::St_MetalWaterGround_Main,
                                      &daPly_c::St_Swim_Cleanup};
daPly_c::State St_MetalWaterWater = {&daPly_c::St_MetalWaterWater_Init,
                                      &daPly_c::St_MetalWaterWater_Main, &daPly_c::St_Swim_Cleanup};
daPly_c::State St_Climb = {&daPly_c::St_Climb_Init, &daPly_c::St_Climb_Main,
                                      &daPly_c::St_Climb_Cleanup};
daPly_c::State St_Headstand = {&daPly_c::St_Headstand_Init, &daPly_c::St_Headstand_Main,
                                      &daPly_c::St_Climb_Cleanup};
daPly_c::State St_ClimbJump = {&daPly_c::St_WallJump_Init, &daPly_c::St_WallJump_Main, 0};
daPly_c::State St_HeadstandJump = {&daPly_c::St_HeadstandJump_Init, &daPly_c::St_SideFlip_Main,
                                      0};
daPly_c::State St_LedgeHang = {&daPly_c::St_LedgeHang_Init, &daPly_c::St_LedgeHang_Main,
                                      &daPly_c::St_LedgeHang_Cleanup};
daPly_c::State St_LedgeGrab = {&daPly_c::St_LedgeGrab_Init, &daPly_c::St_LedgeGrab_Main, 0};
daPly_c::State St_CeilingGrate = {&daPly_c::St_CeilingGrate_Init,
                                      &daPly_c::St_CeilingGrate_Main, 0};
daPly_c::State St_YoshiPower = {&daPly_c::St_YoshiPower_Init, &daPly_c::St_YoshiPower_Main,
                                      &daPly_c::St_YoshiPower_Cleanup};
daPly_c::State St_Swallow = {&daPly_c::St_Swallow_Init, &daPly_c::St_Swallow_Main, 0};
daPly_c::State St_InYoshiMouth = {&daPly_c::St_InYoshiMouth_Init,
                                      &daPly_c::St_InYoshiMouth_Main,
                                      &daPly_c::St_InYoshiMouth_Cleanup};
daPly_c::State St_SmallLaunchUp = {&daPly_c::St_SmallLaunchUp_Init,
                                      &daPly_c::St_SmallLaunchUp_Main, 0};
daPly_c::State St_Hurt = {&daPly_c::St_Hurt_Init, &daPly_c::St_Hurt_Main,
                                      &daPly_c::St_Hurt_Cleanup};
daPly_c::State St_HurtWater = {&daPly_c::St_HurtWater_Init, &daPly_c::St_HurtWater_Main, 0};
daPly_c::State St_Electrocute = {&daPly_c::St_Electrocute_Init, &daPly_c::St_Electrocute_Main,
                                      0};
daPly_c::State St_BurnFire = {&daPly_c::St_BurnFire_Init, &daPly_c::St_BurnFire_Main, 0};
daPly_c::State St_BurnLava = {&daPly_c::St_BurnLava_Init, &daPly_c::St_BurnLava_Main, 0};
daPly_c::State St_DeadHit = {&daPly_c::St_DeadHit_Init, &daPly_c::St_DeadHit_Main, 0};
daPly_c::State St_DeadPit = {&daPly_c::St_DeadPit_Init, &daPly_c::St_DeadPit_Main, 0};
daPly_c::State St_Grabbed = {&daPly_c::St_Grabbed_Init, &daPly_c::St_Grabbed_Main,
                                      &daPly_c::St_Grabbed_Cleanup};
daPly_c::State St_Thrown = {&daPly_c::St_Thrown_Init, &daPly_c::St_Thrown_Main,
                                      &daPly_c::St_Thrown_Cleanup};
daPly_c::State St_NoControl = {&daPly_c::St_NoControl_Init, &daPly_c::St_NoControl_Main,
                                      &daPly_c::St_NoControl_Cleanup};
daPly_c::State St_DebugFly = {&daPly_c::St_DebugFly_Init, &daPly_c::St_DebugFly_Main, 0};
daPly_c::State St_Teleport = {&daPly_c::St_Teleport_Init, &daPly_c::St_Teleport_Main, 0};
daPly_c::State St_Squish = {&daPly_c::St_Squish_Init, &daPly_c::St_Squish_Main,
                                      &daPly_c::St_Squish_Cleanup};
daPly_c::State St_DizzyStars = {&daPly_c::St_DizzyStars_Init, &daPly_c::St_DizzyStars_Main,
                                      &daPly_c::St_DizzyStars_Cleanup};
daPly_c::State St_Bonk = {&daPly_c::St_Bonk_Init, &daPly_c::St_Bonk_Main, 0};
daPly_c::State St_BowserEarthquake = {&daPly_c::St_BowserEarthquake_Init,
                                      &daPly_c::St_BowserEarthquake_Main, 0};
daPly_c::State St_StuckInGround = {&daPly_c::St_StuckInGround_Init,
                                      &daPly_c::St_StuckInGround_Main, 0};
daPly_c::State St_Talk = {&daPly_c::St_Talk_Init, &daPly_c::St_Talk_Main,
                                      &daPly_c::St_Talk_Cleanup};
daPly_c::State St_LevelEnter = {&daPly_c::St_LevelEnter_Init, &daPly_c::St_LevelEnter_Main,
                                      &daPly_c::St_LevelEnter_Cleanup};
daPly_c::State St_Respawn = {&daPly_c::St_Respawn_Init, &daPly_c::St_Respawn_Main, 0};
daPly_c::State St_OpeningWakeUp = {&daPly_c::St_OpeningWakeUp_Init,
                                      &daPly_c::St_OpeningWakeUp_Main, 0};
daPly_c::State St_EndingFly = {&daPly_c::St_EndingFly_Init, &daPly_c::St_EndingFly_Main, 0};

/* The cap palette ramps Player_RotateToonTable and Player_BlendToonTable work on. */
ColorRamp sCapToonRamp;

/* daPly_c handler tables; the second is indexed by mNoCtrlKind, the third by
 * mStateWork. Entries that copy a PlayerFreePmf name a free handler. */
void (daPly_c::*sCharacterAirHandlers[4])() = {
    pmf_Player_UpdateJumpGravity.pmf,
    pmf_Player_UpdateLuigiScuttle.pmf,
    pmf_Player_UpdateJumpGravity_2.pmf,
    &daPly_c::UpdateYoshiFlutter,
};
void (daPly_c::*sNoControlStarts[20])() = {
    pmf_Player_StartCollect.pmf,
    pmf_Player_StartCollect_2.pmf,
    pmf_Player_StartCollect_3.pmf,
    pmf_Player_StartCollect_4.pmf,
    &daPly_c::StartNoControlFacingCamera,
    &daPly_c::StartWatchEvent,
    &daPly_c::StartWarp,
    &daPly_c::StartEnterDoor,
    &daPly_c::StartChangeCap,
    &daPly_c::StartBooCageJump,
    &daPly_c::StartEnterStarDoor,
    &daPly_c::StartUnlockKeyDoor,
    &daPly_c::StartWaitBeforeWalk,
    &daPly_c::StartMegaGrow,
    &daPly_c::StartUnlockStarDoor,
    &daPly_c::StartPutOnCap,
    &daPly_c::StartCharacterIntro,
    &daPly_c::StartWhiteDoorReward,
    &daPly_c::StartHeadTrackTarget,
    &daPly_c::StartWaitForBigDoor,
};
void (daPly_c::*sLevelEnterSteps[7])() = {
    &daPly_c::UpdateLevelEnterFall, &daPly_c::UpdateLevelEnterLanding,
    &daPly_c::FinishLevelEnter,     &daPly_c::UpdateLevelEnterFlyIn,
    pmf_Player_LevelEnterFindWater.pmf,        &daPly_c::LaunchLevelEnter,
    &daPly_c::UpdateLevelEnterShowKey,
};
/* Reconstructed source-style name: SM64DS proves daPly_c through RTTI,
 * allocation size, vtable identity, and the PLAYER registry profile;
 * later EAD lineage supplies classInit. Exact original spelling is not
 * preserved. Historical alias: Player_Spawn. Defined last so it ends the
 * object under defer_codegen off. */
daPly_c *daPly_c_classInit() {
    return new daPly_c;
}

/* Super Mario 64's sJumboStarKeyframes: the jumbo star flight's path.
   After the take-off it circles the origin at radius ~4000 for two laps,
   climbing from y 713 to 2300. AnimSplinePoll blends four consecutive rows
   and advances by speed / 1000; the three speed-0 rows end the flight. The
   N64 table is the same but for its first row, {20, 0, 678, -2916}. */
EndingFlyPoint gJumboStarKeyframes[27] = {
    {20, 0, 713, -2970},      {30, 0, 680, -3500},      {40, 1000, 700, -4000},
    {50, 2500, 750, -3500},   {50, 3500, 800, -2000},   {50, 4000, 850, 0},
    {50, 3500, 900, 2000},    {50, 2000, 950, 3500},    {50, 0, 1000, 4000},
    {50, -2000, 1050, 3500},  {50, -3500, 1100, 2000},  {50, -4000, 1150, 0},
    {50, -3500, 1200, -2000}, {50, -2000, 1250, -3500}, {50, 0, 1300, -4000},
    {50, 2000, 1350, -3500},  {50, 3500, 1400, -2000},  {50, 4000, 1450, 0},
    {50, 3500, 1500, 2000},   {50, 2000, 1600, 3500},   {50, 0, 1700, 4000},
    {50, -2000, 1800, 3500},  {50, -3500, 1900, 2000},  {30, -4000, 2000, 0},
    {0, -3500, 2100, -2000},  {0, -2000, 2200, -3500},  {0, 0, 2300, -4000},
};
