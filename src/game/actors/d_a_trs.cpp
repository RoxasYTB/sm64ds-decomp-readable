//cpp
/* One daTrs_c class serves every Boo: mVariant (param1's low nibble, +0xc
 * for BOSS_TERESA) picks the Behavior handler, and each handler keeps its
 * own mState numbering. Each handler has a one-line note above it.
 *
 * One object: its .data holds _ZTS7daTrs_c through
 * _ZTV11daTBasket_c, all three classes' RTTI and vtables with the
 * four registry profiles between them, and __sinit_d_a_trs.cpp
 * constructs the file handles this file loads and releases.
 *
 * The three out-of-line destructors are the key functions, so this TU emits
 * the vtables. `#pragma defer_codegen off` lays .text down in source order
 * (this file is ROM-ascending) and makes each destructor come out D1, D0, then
 * a D2 the cartridge has no home for.
 *
 * The func_ov063_* helpers are methods now (daTrs_c, one on daTBasket_c):
 * r0 is the object, so each one is a member of that class.
 * SpawnTrackedStar stays free (C linkage): its receiver is the
 * ICON_TERESA marker, not the Boo. DeadbandStep is pure math.
 *
 * deslop leftovers:
 * - DropShadowRadHeight, dCcAcPos_c::Init, dCcAc_c::Init, dBgCh_Actr::Init,
 *   UpdateCapPos, dExtAnmModel_c::SetAnim, SpawnFireball, daPly_c::
 *   Bounce/Hurt, KillByInvincibleChar and the Sound/Particle/dCamera_c calls
 *   retain scalar or opaque boundaries. UpdateCapPos has a shared reference
 *   declaration, but the direct call currently changes two argument-address
 *   setup instructions in UpdateModelAndShadow; that source-shape reconstruction remains open.
 * - `*(u16 *)&member` puns stay on mStateTimer and the angle fields: the
 *   header declares s16 but the retail code loads those sites unsigned
 *   (ldrh), and the signed member spelling emits ldrsh.
 */

/* Runtime asset handles resolved through the overlay 0 file table. */
enum daTrs_c_AssetId {
    ASSET_BOSS_TERESA_BMD = 0x02cc,
    ASSET_BOSS_TERESA_FIRE_BCA = 0x02cd,
    ASSET_BOSS_TERESA_FIRE_ST_BCA = 0x02ce,
    ASSET_BOSS_TERESA_WAIT_BCA = 0x02cf,
    ASSET_TERESA_BMD = 0x0427,
    ASSET_TERESA_WAIT_BCA = 0x0428,
    ASSET_T_BASKET_BMD = 0x06c9
};

#pragma defer_codegen off

#include "common.h"
#include "Particle__System.h"
#include "ParticleIds.h"
#include "types.h"
#include "dActor_c.h"
#include "daTrs_c.h"
#include "daTBasket_c.h"
#include "daTrsIcon_c.h"
#include "SharedFilePtr.h"
#include "daPly_c.h"
#include "Sound.h"
#include "dCamera_c.h"
#include "dBgCh_Gnd.h"
#include "nitro/fx/fx.h"
#include "math/Approach.h"
#include "math/CalcLib.h"
#include "LevelRng.h"
#include "SaveBlock.h"
#include "nitro/fx/fx_trig.h"
#include "math/MtxStack.h"
#include "daCoin_c.h"
#include "daTrsTrap_c.h"
#include "daFPknBall_c.h"

#define TRS_STAR_MARKER_TYPE 2 /* TrackStar's marker type */

/* The last argument of each model's SetFile. */
#define TRS_TERESA_POLYGON_ID 0x16 /* SetFile: the model's polygon ID */

/* Loop bounds: the number of entries each loop walks, named after the array it indexes. */
#define TRS_NUM_COURTYARD_BOO_TRIPLET_POSITIONS 3

/* Timer lengths and thresholds, named after the function and the timer member they belong to. */
#define TRS_BEGIN_DEFEAT_NO_CLSN_TIMER_FRAMES 10
#define TRS_UPDATE_CHILD_SPAWNER_STATE_TIMER_FRAMES_LIMIT 60
#define TRS_UPDATE_SCRIPTED_PATH_BOO_STATE_TIMER_FRAMES_LIMIT 6
#define TRS_UPDATE_KEY_BIG_BOO_RELOCATE_TIMER_FRAMES_LIMIT 90
#define TRS_UPDATE_KEY_BOO_RELOCATE_RELOCATE_TIMER_FRAMES_LIMIT 28
#define TRS_UPDATE_KEY_BOO_HIT_RELOCATE_TIMER_FRAMES 120
#define TRS_UPDATE_KEY_BOO_CHASE_RELOCATE_TIMER_FRAMES 120
#define TRS_UPDATE_BIG_BOO_APPROACH_STATE_TIMER_FRAMES_LIMIT 100
#define TRS_UPDATE_EMERGE_STATE_TIMER_FRAMES_LIMIT 30
#define TRS_VANISH_OR_APPEAR_CHASE_DELAY_FRAMES 30
#define TRS_STOP_CHASE_DELAY_FRAMES 30
#define TRS_BEHAVIOR_SOUND_TIMER_FRAMES_LIMIT 60

/* Fields of the spawn parameters (param1 etc.), named after the member each one fills. */
#define TRS_VARIANT_PARAM_MASK 0xf
#define TRS_HAD_BANK1_CAP_PARAM_SHIFT 0xc
#define TRS_HAD_BANK1_CAP_PARAM_MASK 0xf
#define TRS_CAP_IDX_PARAM_SHIFT 8
#define TRS_CAP_IDX_PARAM_MASK 0xf
#define TRS_PARAM1_PARAM_MASK 0xfff
#define TRS_STAR_ID_PARAM_SHIFT 8
#define TRS_STAR_ID_PARAM_MASK 0xf

/* Message ids handed to ShowMessage, named after the function that shows each. */
#define TRS_MSG_UPDATE_DEFEATED 0xb5
#define TRS_MSG_UPDATE_DEFEATED_2 0xb4
#define TRS_MSG_BEHAVIOR 0x15a

/* Positions are shifted right by this to build a model or shadow matrix translation. */
#define TRS_POS_SHIFT 3
/* mOpacity of a fully opaque actor. */
#define TRS_OPACITY_FULL 0xff

/* One 0x34-byte runtime bone of mAnmModel.data.bones (ModelComponents types
   the array as BMD_Bone). Same rotX/rotY/rotZ at 0x1a as d_a_moray.cpp's
   MorayBone and d_a_cnn.cpp's CnnBone; the two render paths pose bone 0
   with the Boo's angles. */
struct TrsBone {
    u8 pad_00[0x1a];
    s16 rotX; /* 0x1a */
    s16 rotY; /* 0x1c */
    s16 rotZ; /* 0x1e */
    u8 pad_20[0x14];
};
typedef char TrsBone_size_must_be_0x34[sizeof(TrsBone) == 0x34 ? 1 : -1];

/* The 34-step hit-recoil angle table and the typeinfo word that follows it
   in .data. MoveDuringHit and the spin state index the angles by the state
   timer. */
struct TrsAngleTable {
    s16 angles[34];
    const void *typeinfo;
};
typedef char TrsAngleTable_size_must_be_0x48[sizeof(TrsAngleTable) == 0x48 ? 1 : -1];

extern "C" {
/* shared engine entry points without a header declaration */

/* ABI seams whose header member forms do not reproduce the ROM (see notes) */

extern signed char gCurrentSublevel;
extern unsigned char gCurrentEntranceId;
/* Per-variant tables indexed by mVariant: death mode, hurt damage. */
extern const int sDeathModeByVariant[16] = {
    1, 2, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 2, 1, 0, 1,
};
extern const int sHurtDamageByVariant[16] = {
    2, 2, 2, 0, 0, 3, 2, 0, 2, 2, 2, 0, 3, 3, 3, 3,
};
}
void LoadKeyModels(int n);
void UnloadKeyModels(int n);
unsigned char NumStars(void);
int IsStarCollectedInCurLevel(int n);
u8 IsAreaShowing(int idx);

/* The seven file handles __sinit_ov063_0211e29c constructs. The destructor
 * chain records the file ID; actor cleanup releases handles separately. */
extern ModelFile gTeresaModelFile;
extern AnimFile gBossTeresaFireStAnimationFile;
extern AnimFile gBossTeresaFireAnimationFile;
extern AnimFile gTeresaWaitAnimationFile;
extern AnimFile gBossTeresaWaitAnimationFile;
extern ModelFile gTBasketModelFile;
extern ModelFile gBossTeresaModelFile;

extern ModelFile gCoinBluePoly32ModelFile;
extern ModelFile gCoinRedPoly32ModelFile;
extern ModelFile gCoinYellowPoly32ModelFile;

/* File-local helpers and engine entry points, with the C-linkage spellings
 * these bodies were matched against. */
extern "C" {
int Camera_EaseOutToward(void *cam, void *out, void *target);
unsigned int Sound_PlayBank3_2D(unsigned int a);
extern dCamera_c *gCamera;
extern void Sound_SetRange0(void);
extern const s16 sKeyBooTalkMessages[4] = {223, 224, 225, 226};
extern int gMirrorLuigiFade;
extern const s16 sKeyBooIntroMessages[4] = {219, 220, 221, 222};
extern const s16 sKeyBooIntroMessagesAlt[4] = {235, 220, 221, 222};
extern const s16 sKeyBooTurnSpeedByHitPoints[4] = {0x380, 0x240, 0x180, 0x0};
extern const int sBigBooClsnScaleByVariant[3] = {0x1000, 0xfa0, 0xee0};
extern int gMusicVolume;
extern u8 gMsgBoxOpen;
extern TrsAngleTable sBooHitRotations;
}
void PlayBank3SoundAtPosition(unsigned int a, const Vector3 *p);

#include "daLuigi_c.h"
#include "sound_data.h"
#include "Sublevel.h"
#include "player_talk_ids.h"
#include "enemy_death_ids.h"

#define TRS_SHADOW_MIN_OPACITY 0x10 /* mOpacity from which the drop shadow is drawn */
#define TRS_MAX_LIVE_CHILD_BOOS 2   /* the spawner keeps at most this many of its Boos alive */
#define TRS_WARP_PTCL_HEIGHT 0xaf   /* particle height above the Boo, per unit of mClsnScale */
#define TRS_PTCL_VANISH_A 0x95      /* particle pair played while the key Boo fades out to relocate */
#define TRS_PTCL_VANISH_B 0x96
#define TRS_PTCL_REAPPEAR_A 0x97    /* particle pair played while the key Boo fades back in */
#define TRS_PTCL_REAPPEAR_B 0x98
#define TRS_KEY_DROP_FRAME 0xf      /* mStateTimer frame at which the defeated key Big Boo drops the key */
#define TRS_HIT_SHRINK 0x255        /* mClsnScale lost when the Boo is hit */
#define TRS_MUSIC_RESTORE_RATE 0x7222 /* ChangeMusicVolume ramp once the key Boo is beaten */
#define TRS_INTRO_WAIT_FRAMES 150   /* frames the intro waits before the camera moves */
#define TRS_INTRO_MIRROR_FADE_DELAY_FRAMES 30
#define TRS_INTRO_PAUSE_FRAMES 30
#define TRS_MIRROR_LUIGI_FADE_DONE 0x1f000 /* gMirrorLuigiFade once Luigi has fully appeared */
#define TRS_DEFEAT_STAR_FRAME 15    /* mStateTimer frame at which the star is awarded */
#define TRS_DEFEAT_TRAP_DELAY_FRAMES 60 /* frames after defeat before the trap is armed */
#define TRS_BIG_BOO_DEFEAT_COUNT_PREPARED 0xa /* mBooDefeatCount set for a Big Boo so it never waits for children */
#define TRS_FADE_START_FRAME 5      /* frame at which the defeated Boo starts fading */
#define TRS_MIN_VISIBLE_OPACITY 8   /* mOpacity below which the Boo is not drawn */
#define TRS_FLY_AWAY_MAX_FRAMES 30
#define TRS_HIT_SHAKE_START_FRAME 31
#define TRS_LEASH_TURN_MIN_FRAMES 0x5a /* minimum frames before the leashed Boo picks a new heading */
#define TRS_LEASH_TURN_JITTER_MASK 0x3f
#define TRS_ALWAYS_NEAR_DIST 0x7fffffff /* mDistToPlayer limit meaning "always in range" */

/* A Boo is fully visible, fading or translucent depending on mOpacity (0..0xff). */
#define TRS_OPACITY_PARTIAL 0xb4   /* mOpacity a Boo reappears with */
#define TRS_OPACITY_FADED 0x28     /* mOpacity of a Boo that is not being watched */
#define TRS_OPACITY_STEP 0x14      /* mOpacity change per frame while fading */
#define TRS_OPACITY_FADE_IN_STEP 5 /* mOpacity gained per frame while the intro fades the Boo in */

/* SetPolygonID of the Boo's model: it follows opacity and the mirrored copy. */
#define TRS_POLYGON_ID_OPAQUE 1
#define TRS_POLYGON_ID_MIRRORED 2
#define TRS_POLYGON_ID_TRANSLUCENT 0x16

#define TRS_BOOS_TO_DEFEAT 5   /* mBooDefeatCount at which the Big Boo / key Boo is reachable */
#define TRS_NUM_CHILD_BOOS 5   /* Boos the child spawner releases before it is done */
#define TRS_STARS_REQUIRED 15  /* NumStars() the star-gated Boos wait for */
#define TRS_MAX_HIT_POINTS 3   /* mHitPoints a Big Boo or key Boo starts with */
#define TRS_CAP_ID_MASK 0xf    /* mCapId's low nibble */
#define TRS_HIT_WOBBLE_SCALE 0x28     /* UpdateDuringNonlethalHit's amplitude argument */
#define TRS_BOUNCED_WOBBLE_SCALE 0x14 /* UpdateAfterBouncedOn's amplitude argument */

/* Collider masks: hit flags this actor reacts to / tests for (see DCC_* in dCc_c.h). */
#define TRS_HIT_MASK (DCC_GROUND_POUND | DCC_PUNCH | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK | DCC_DIVE | 0x20000)

/* Opacity (0..31) of the drop shadow. */
#define TRS_SHADOW_ALPHA 15

/* daTrs_c::mSubState in UpdateKeyBooIntro. */
#define INTRO_STEP_WAIT_PLAYER_ENTER 0
#define INTRO_STEP_WAIT 1
#define INTRO_STEP_START_TALK 2
#define INTRO_STEP_CAMERA_TO_PLAYER 3
#define INTRO_STEP_REQUEST_MIRROR_FADE 4
#define INTRO_STEP_WAIT_MIRROR_FADE 5
#define INTRO_STEP_PAUSE 6
#define INTRO_STEP_CAMERA_TO_BOO 7
#define INTRO_STEP_FADE_IN 8
#define INTRO_STEP_MESSAGE 9
#define INTRO_STEP_WAIT_TALK_END 10

/* daTrs_c::mSubState in UpdateKeyBooTalk. */
#define TALK_STEP_START_TALK 0
#define TALK_STEP_SKIP_FRAME 1
#define TALK_STEP_MESSAGE 2
#define TALK_STEP_WAIT_TALK_END 3

/* daTrs_c::mState for the plain, leashed and caged Boos (UpdateBoo, UpdateLeashedBoo, UpdateCageBoo). */
#define BOO_STATE_INACTIVE 0
#define BOO_STATE_CHASE 1
#define BOO_STATE_BOUNCED_ON 2
#define BOO_STATE_DYING 3
#define BOO_STATE_NONLETHAL_HIT 4
#define BOO_STATE_DEFEATED 5
#define BOO_STATE_EMERGE 6

/* daTrs_c::mState for the key-carrying Big Boo (UpdateKeyBigBoo). */
#define KEY_BOO_STATE_INIT 0
#define KEY_BOO_STATE_CHASE 1
#define KEY_BOO_STATE_BOUNCED_ON 2
#define KEY_BOO_STATE_HIT 3
#define KEY_BOO_STATE_ATTACK 4
#define KEY_BOO_STATE_DEFEATED 5
#define KEY_BOO_STATE_RELOCATE 6

/* mVariant: param1's low nibble (TERESA) or BIG_GHOST_HUNT plus it
   (BOSS_TERESA); Behavior dispatches on it. 0, 1 and 9 are plain chasing
   Boos with a blue coin. */
#define TRS_VARIANT_GHOST_HUNT 2         /* counted on its Big Boo; blue coin */
#define TRS_VARIANT_CHILD_SPAWNER 3
#define TRS_VARIANT_STAR_GATED_PATH 4    /* needs 15 stars */
#define TRS_VARIANT_CAGE 5               /* carries the T_BASKET */
#define TRS_VARIANT_COIN 6
#define TRS_VARIANT_COURTYARD_TRIPLET 7
#define TRS_VARIANT_LEASHED 8
#define TRS_VARIANT_RED_COIN 10
#define TRS_VARIANT_SCRIPTED_PATH 11     /* red coin, between 3 and 14 stars */
#define TRS_VARIANT_BIG_GHOST_HUNT 0xc   /* spawns the ICON_TERESA marker */
#define TRS_VARIANT_BIG_MERRY_GO_ROUND 0xd
#define TRS_VARIANT_BIG_BALCONY 0xe
#define TRS_VARIANT_BIG_KEY 0xf          /* leaves the OBJ_KEY */

/* mCapId when the Boo carries no cap. */
#define TRS_NO_CAP 6

#define TRS_SPAWN_HIGH_BITS 0xfff0 /* spawn param1 bits above the variant nibble, all set */
#define TRS_PATH_TURN_RATE 0x5a8   /* angle units per frame a path Boo turns toward its next point */
#define TRS_KEY_BOO_FULL_HP 3      /* mHitPoints before the first hit */
#define TRS_KEY_BOO_HALF_HP 2
#define TRS_RELOCATE_RANGE_FRAMES 150 /* range of the random part of mNextRelocateTimer */
#define TRS_RELOCATE_MIN_FRAMES 300   /* minimum mNextRelocateTimer */
#define TRS_ATTACK_JITTER_MASK 0x3f   /* random part of mAttackTimer */
#define TRS_FIRST_ATTACK_FRAMES 60    /* mAttackTimer base when the Boo first starts chasing */
#define TRS_ATTACK_FRAMES 180         /* mAttackTimer base after the Boo's first fire breath */
#define TRS_RELOCATE_WARP_IN_FRAMES 28 /* mRelocateTimer once the Boo is fully visible again */
#define TRS_FIRE_BREATH_FRAME 6        /* frame of the fire animation that launches the fireball */
#define TRS_FIREBALL_MOUTH_OFFSET 0x78 /* sin/cos scale: how far in front of the Boo the fireball spawns */
#define TRS_FIREBALL_TARGET_SPEED 0x6999 /* SpawnFireball's targetSpeed */
#define TRS_FIREBALL_PARAM1 4            /* SpawnFireball's param1 */
#define TRS_SPEED_JITTER_MASK 0xfff
#define TRS_SPEED_JITTER_STEP 5
#define TRS_TURN_RATE_BASE 0x180 /* ChaseMario turn rate before the random jitter is added */
#define TRS_HIT_SPIN_FRAMES 0x20 /* frames the hit reaction spins for before shaking */
#define TRS_HIT_SHAKE_END_FRAME 0x30
#define TRS_HIT_ROTATION_SCALE 5000 /* sBooHitRotations is in 1/5000ths of the move speed */
#define TRS_VARIANT_PLAIN_BOO 9
#define TRS_BIG_BOO_MUSIC_FRAMES 0x4b /* frames the Merry-Go-Round Big Boo keeps its jingle playing */
#define TRS_NUM_KEY_MODELS 3 /* LoadKeyModels / UnloadKeyModels count */
#define FILE_FLAGS1_KEY_BOO_ALT_INTRO 0x10 /* daTrs_c: the key Boo's intro uses the alternate messages and skips the mirror fade */
#define TRS_COIN_SPAWN_BEHAVIOR 2   /* param1 of the coin a carrying Boo drops: coin behavior 2 */
#define TRS_RED_COIN_SPAWN_FILTER 0x10 /* ORed in for a red coin: param1 bits 4..6 = 1, so it counts as red coin 1 */
#define TRS_CHASE_DY_UNITS 100        /* ChaseMario's first argument: height (units) the Boo may sit below the player */
#define TRS_CAGE_CHASE_TURN_RATE 0x200 /* ChaseMario turn rate of the cage Boo, angle units per frame */
#define TRS_KEY_BOO_TURN_FULL_HP 0x180 /* ChaseMario turn rate and speed factor of the key Boo and the Big Boos, by mHitPoints */
#define TRS_KEY_BOO_SPEED_FULL_HP 0x999
#define TRS_KEY_BOO_TURN_HALF_HP 0x240
#define TRS_KEY_BOO_TURN_LOW_HP 0x380
#define TRS_LEASH_TURN_RATE DEG(16.875) /* ChaseMarioOnLeash / scripted path turn rate, angle units per frame */
#define TRS_TURN_JITTER_SCALE 0x80    /* the 12-bit random turn jitter is scaled to x / 32 */
#define TRS_LEASH_CHASE_SPEED_FACTOR FX32_CONST(0.9921875)
#define TRS_RELOCATE_X_SPAN 1400      /* the courtyard Boo's new x is -TRS_RELOCATE_X_MIN - rand(span), units */
#define TRS_RELOCATE_X_MIN 400
#define TRS_RELOCATE_Z_SPAN 2600      /* its new z is rand(span) - TRS_RELOCATE_Z_HALF, units */
#define TRS_RELOCATE_Z_HALF 1300
#define TRS_SHOW_MESSAGE_LAST 2       /* ShowMessage's last argument in the Boo talks; ordinary NPC talks pass 0 */
#define TRS_KEY_SPAWN_KIND 3          /* param1 (d_a_obj_key kind) of the key the Big Boo drops */
#define TRS_TRAP_STEP_MASK 3          /* bits 8..9 of a stairs trap's param1 are its step index: a Big Boo's defeat triggers step 0 */
#define TRS_TRAP_STEP_SHIFT 8
#define TRS_DEATH_MODE_STAR 0         /* mDeathMode: what the defeat does (AwardStar) */
#define TRS_DEATH_MODE_STAR_AND_TRAP 1 /* AwardStarAndArmTrap */
#define TRS_DEATH_MODE_VENEER 2       /* AwardStarVeneer */
#define TRS_UNUSED_DEATH_WORD 0xa     /* written, never read */
#define TRS_STAR_SPAWN_MODE 4         /* UntrackAndSpawnStar's howToSpawnStar for the tracked star */
#define TRS_LEASH_TURN_RANGE_MASK 0x3fff /* random heading change of a leashed Boo: this minus DEG(45) */
#define TRS_STARED_AT_MAX_BEARING 0x1568 /* VanishOrAppear: the Boo appears when its heading is further than this from the player's bearing... */
#define TRS_STARED_AT_MIN_FACING 0x6b58  /* ...or when the player faces it less than this far off: otherwise it fades while stared at */
#define TRS_WOBBLE_NUMER 8            /* Oscillate: scale wobble is sin * 8 / 100 */
#define TRS_WOBBLE_DENOM 100
#define TRS_FADE_SCALE_BASE 8         /* ApproachTargetOpacityAndUpdateScale: scale is 8/10 of mClsnScale at opacity 0... */
#define TRS_FADE_SCALE_DENOM 10
#define TRS_FADE_SCALE_OPACITY_DENOM 2550 /* ...plus opacity * 2 / 2550, so full size at opacity 255 */
#define TRS_BIG_BOO_HIDDEN_MATERIAL 2 /* HideMaterial list index of bone 0 hidden on the Big Boos other than the key one */
#define TRS_KILLED_BY_INVINCIBLE_CHAR 2 /* UpdateKillByInvincibleChar returns 2 once the Boo is killed */
#define TRS_CHILD_DEATH_VANISHED 2    /* mChildDeaths: 1 while the defeated Boo flies away, 2 once it vanished */
#define TRS_VARIANT_NUM_WRAP 0x100
#define TRS_VARIANT_IN(v, lo, hi) ((unsigned)(unsigned char)((v) + (TRS_VARIANT_NUM_WRAP - (lo))) <= (unsigned)((hi) - (lo)))
#define TRS_MIN_STARS_FOR_RED_COIN 3  /* the red-coin Boos need at least this many stars to exist */
#define TRS_CAP_TYPE_MASK 7           /* mCapId's low three bits: the cap kind (TRS_NO_CAP is 6) */
#define TRS_LEASH_PARAM_SHIFT 8       /* param1 bits 8..15 count the leash distance in hundreds of units */
#define TRS_LEASH_PARAM_MASK 0xff
#define TRS_LEASH_DIST_UNIT FX32_CONST(100)
#define TRS_TERESA_SPAWN_AREA 2       /* the one Teresa-house Boo with x = 3000 sits in area 2 */
#define TRS_YOSHI_EAT_TERESA YOSHI_EAT_CARRY

/* UpdateChildSpawner's mState. */
#define SPAWNER_STATE_SPAWN 0
#define SPAWNER_STATE_COOLDOWN 1
#define SPAWNER_STATE_DONE 2

/* UpdateScriptedPathBoo's mState. */
#define PATH_BOO_STATE_HIDDEN 0
#define PATH_BOO_STATE_WAIT_PLAYER 1
#define PATH_BOO_STATE_FLY_OUT 2
#define PATH_BOO_STATE_TURN 3
#define PATH_BOO_STATE_HOP 4
#define PATH_BOO_STATE_FLY_AWAY 5
#define PATH_BOO_STATE_GONE 6

/* UpdateDefeated's mSubState. */
#define DEFEATED_STEP_START_TALK 0
#define DEFEATED_STEP_MESSAGE 1
#define DEFEATED_STEP_COUNT_KILL 2
#define DEFEATED_STEP_SECRET_SOUND 3
#define KEY_BOO_STATE_INTRO 7
#define KEY_BOO_STATE_TALK 8

/* daTrs_c::mState for the Big Boo (UpdateBigBoo). */
#define BIG_BOO_STATE_INACTIVE 0
#define BIG_BOO_STATE_CHASE 1
#define BIG_BOO_STATE_BOUNCED_ON 2
#define BIG_BOO_STATE_HIT 3
#define BIG_BOO_STATE_DEFEATED 4
#define BIG_BOO_STATE_APPROACH 5



/* dActor_c::mFlags bits, after the bit table in include/dActor_c.h. */
#define MFLAG_CLIP_RENDER 0x2
#define MFLAG_YOSHI_MOUTH_B 0x40000

extern void Sound_SetRange6(void);

/* Actor ids this file spawns, finds or compares (the names are the ones in
   symbols/actor_debug_names.tsv). */
enum TrsActorID {
    TRS_ID_KAIDAN        = 0x41,
    TRS_ID_MERRYGOROUND  = 0x9f,
    TRS_ID_PLAYER        = 0xbf,
    TRS_ID_TERESA        = 0xd1,
    TRS_ID_BOSS_TERESA   = 0xd2,
    TRS_ID_ICON_TERESA   = 0xd3,
    TRS_ID_T_BASKET      = 0xd4,
    TRS_ID_OBJ_KEY       = 0x11a,
    TRS_ID_COIN          = 0x120,
    TRS_ID_RED_COIN      = 0x121,
    TRS_ID_BLUE_COIN     = 0x122,
    TRS_ID_END_OF        = 0x187
};

/* mBooFlags' bits as masks on mTrsFlags, the same halfword, for the sites that
   read-modify-write it whole (see BooFlags16 in daTrs_c.h for what each bit does). */
enum TrsFlag {
    TRS_FLAG_LIMIT_Z               = 0x1,
    TRS_FLAG_CARRYING              = 0x2,
    TRS_FLAG_FOLLOW_HEADING        = 0x4,
    TRS_FLAG_VISIBLE               = 0x8,
    TRS_FLAG_CAN_APPEAR            = 0x10,
    TRS_FLAG_GROUND_SEEN           = 0x20,
    TRS_FLAG_HIT_BY_PARAM3_PLAYER  = 0x40,
    TRS_FLAG_DEFEATED              = 0x80,
    TRS_FLAG_MIRRORED              = 0x100,
    TRS_FLAG_SOUND_STARTED         = 0x200,
    TRS_FLAG_CAM_HELD              = 0x400
};

daTrs_c::~daTrs_c()
{
}

daTBasket_c::~daTBasket_c()
{
}

daTrsIcon_c::~daTrsIcon_c()
{
}

int daTrs_c::OnAimedAtWithEgg() {
    return mdCcAcPos_c.height / 2;
}

void daTrs_c::UpdateClsnOffset() {

    int *p;
    this->mClsnOff.x = 0;
    this->mClsnOff.y = 0;
    this->mClsnOff.z = 0;
    Matrix4x3_FromTranslation(&gScratchMtx, this->mPos.x, this->mPos.y, this->mPos.z);
    MTX_Concat43(this->mAnmModel.data.transforms, &gScratchMtx, &gScratchMtx);
    this->mClsnOff.x = gScratchMtx.t.x;
    this->mClsnOff.y = gScratchMtx.t.y;
    this->mClsnOff.z = gScratchMtx.t.z;
    VEC_Subtract(&this->mClsnOff, &this->mPos, &this->mClsnOff);
    VEC_Subtract(&this->mClsnOff, &this->mClsnBase, &this->mClsnOff);
    Vec3_MulScalarInPlace(&this->mClsnOff, FX32_CONST(6.5));
    p = &this->mClsnOff.z;
    *p += this->mClsnZBias;
}

int daTrs_c::IsPlayerBeyondLimit() {

    Vector3 vec;
    daPly_c *p;

    if (this->mBooFlags.limitZ) {
        p = ClosestPlayer();
        if (p != 0 && p->mPos.z >= FX32_CONST(1000))
            return 1;
    } else if (this->mPos.y <= -FX32_CONST(2200)) {
        p = ClosestPlayer();
        vec.x = -FX32_CONST(190);
        vec.y = -FX32_CONST(2450);
        vec.z = FX32_CONST(190);
        if (Vec3_HorzDist(&vec, &p->mPos) >= FX32_CONST(1850))
            return 1;
    }
    return 0;
}

void daTrs_c::SpawnStarMarker() {

    if (this->mBooDefeatCount < TRS_BOOS_TO_DEFEAT) return;
    if (this->mSpawnedActorID != 0) return;
    this->mFoundActor =
        dActor_c::Spawn(TRS_ID_ICON_TERESA, this->param1, this->mPos, (0), this->mAreaIdx, -1);
    if (this->mFoundActor != 0) this->mSpawnedActorID = this->mFoundActor->uniqueID;
    this->mFoundActor = 0;
}

void daTrs_c::BeginDefeat() {

    if (this->mBooFlags.hitByParam3Player) {
        this->mState = BOO_STATE_NONLETHAL_HIT;
    } else {
        this->mState = BOO_STATE_DYING;
        Vector3 v;
        v = this->mCapPos;
        ReleaseCap(v);
        if (this->mBooFlags.carrying) {
            unsigned int flags = TRS_COIN_SPAWN_BEHAVIOR;
            if (this->mCarriedID == TRS_ID_RED_COIN) flags |= TRS_RED_COIN_SPAWN_FILTER;
            dActor_c *a =
                dActor_c::Spawn(this->mCarriedID, flags, this->mCarriedPos, 0, this->mAreaIdx, -1);
            if (a != 0) {
                ((daCoin_c *)a)->mNoClsnTimer = TRS_BEGIN_DEFEAT_NO_CLSN_TIMER_FRAMES;
                if (this->mCarriedID == TRS_ID_RED_COIN)
                    ((daCoin_c *)a)->mDisappearTimer = 0;
            }
            this->mBooFlags.carrying = 0;
        }
    }
    PlayBank3SoundAt(NCS_SE_SCT_TEL_AWAY, &this->mCamSpacePos);
}

unsigned char daTrs_c::IsTrapOccupied() {

    unsigned int id = this->mCachedActorID;
    if(id==0) return 0;
    daTrsTrap_c *a = (daTrsTrap_c *)dActor_c::FindWithID(id);
    if(a==0) return 0;
    return a->mOccupiedFlag;
}

void daTrs_c::UpdatePose() {

    struct Vector3 pos, t1, t2;
    s16 ang;

    if (!this->mBooFlags.visible)
        return;

    pos = this->mPos;
    ang = this->mAngle.y;

    if (this->mBooFlags.mirrored) {
        pos.x *= -1;
        ang *= -1;
    }

    if (this->mState == BOO_STATE_DYING) {
        Vec3_Asr(&t1, &pos, TRS_POS_SHIFT);
        Matrix4x3_FromTranslation(&gScratchMtx, t1.x, t1.y, t1.z);
        this->mAnmModel.mat4x3 = gScratchMtx;
        this->mAnmModel.ApplyOpacity((u8)(this->mOpacity >> 3), 1);
        this->mAnmModel.UpdateBonesOnly();
        {
            TrsBone *m = (TrsBone *)this->mAnmModel.data.bones;
            m->rotX = this->mAngle.x;
            m->rotY = (s16)(ang - DEG(90));
            m->rotZ = this->mAngle.z;
        }
        this->mAnmModel.data.UpdateVertsUsingBones();
    } else {
        Vec3_Asr(&t2, &pos, TRS_POS_SHIFT);
        Matrix4x3_FromTranslation(&gScratchMtx, t2.x, t2.y, t2.z);
        Matrix4x3_ApplyInPlaceToRotationY(&gScratchMtx, ang);
        this->mAnmModel.mat4x3 = gScratchMtx;
        this->mAnmModel.ApplyOpacity((u8)(this->mOpacity >> 3), 1);
    }

    if (this->mOpacity >= TRS_SHADOW_MIN_OPACITY) {
        Matrix4x3_FromTranslation(&gScratchMtx, pos.x >> 3, pos.y >> 3, pos.z >> 3);
        this->mShadowMtx = gScratchMtx;
        DropShadowRadHeight(this->mShadowModel1, this->mShadowMtx, FX32_CONST(300), FX32_CONST(200), TRS_SHADOW_ALPHA);

        if (this->mBooFlags.mirrored) {
            pos.x *= -1;
            Matrix4x3_FromTranslation(&gScratchMtx, pos.x >> 3, pos.y >> 3, pos.z >> 3);
            this->mShadowMtx2 = gScratchMtx;
            DropShadowRadHeight(this->mShadowModel2, this->mShadowMtx2, FX32_CONST(300), FX32_CONST(200), TRS_SHADOW_ALPHA);
        }
    }

    UpdateClsnOffset();
}

static inline int IsActorID(dActor_c *actor, int id) {
    return actor->actorID == id;
}

/* Per frame, last in Behavior: pose the carried item, the model (bone-driven
   while dying, state 3) and the drop shadow, then the cap and the collider
   offset. Variant 0xf uses UpdatePose instead. */
void daTrs_c::UpdateModelAndShadow() {

    Vector3_16 rot;
    Vector3 t1;
    Vector3 t2;
    Vector3 pos;

    if (mVariant == TRS_VARIANT_BIG_KEY) {
        UpdatePose();
        return;
    }
    if (!mBooFlags.visible)
        return;
    if (mBooFlags.carrying) {
        if (this->mCarriedID != TRS_ID_T_BASKET) {
            this->mCarriedAngleY += DEG(16.875);
        }
        Matrix4x3_FromRotationY(&this->mCarriedModel.mat4x3, this->mCarriedAngleY);
        this->mCarriedModel.mat4x3.t.x = this->mCarriedPos.x >> 3;
        this->mCarriedModel.mat4x3.t.y = this->mCarriedPos.y >> 3;
        this->mCarriedModel.mat4x3.t.z = this->mCarriedPos.z >> 3;
    }

    if (mState == BOO_STATE_DYING || mState == BOO_STATE_DYING || mState == BOO_STATE_DYING || mState == BOO_STATE_DYING) {
        Vec3_Asr(&t1, &this->mPos, TRS_POS_SHIFT);
        Matrix4x3_FromTranslation(&gScratchMtx, t1.x, t1.y, t1.z);
        this->mAnmModel.mat4x3 = gScratchMtx;
        this->mAnmModel.ApplyOpacity((u8)(this->mOpacity >> 3), 1);
        this->mAnmModel.UpdateBonesOnly();
        {
            TrsBone *p = (TrsBone *)this->mAnmModel.data.bones;
            p->rotX = this->mAngle.x;
            p->rotY = this->mAngle.y - DEG(90);
            p->rotZ = this->mAngle.z;
        }
        this->mAnmModel.data.UpdateVertsUsingBones();
    } else {
        Vec3_Asr(&t2, &this->mPos, TRS_POS_SHIFT);
        Matrix4x3_FromTranslation(&gScratchMtx, t2.x, t2.y, t2.z);
        Matrix4x3_ApplyInPlaceToRotationY(&gScratchMtx, this->mAngle.y);
        this->mAnmModel.mat4x3 = gScratchMtx;
        this->mAnmModel.ApplyOpacity((u8)(this->mOpacity >> 3), 1);
    }

    Matrix4x3_FromTranslation(&gScratchMtx, this->mPos.x >> 3, this->mPos.y >> 3,
                              this->mPos.z >> 3);
    this->mShadowMtx = gScratchMtx;
    {
        if (IsActorID(this, TRS_ID_BOSS_TERESA))
            DropShadowRadHeight(this->mShadowModel1, this->mShadowMtx, FX32_CONST(300), FX32_CONST(200), TRS_SHADOW_ALPHA);
        else
            DropShadowRadHeight(this->mShadowModel1, this->mShadowMtx, FX32_CONST(100), FX32_CONST(200), TRS_SHADOW_ALPHA);
    }
    this->mCapPos.y = this->mClsnOff.y + FX_MUL(this->mScale.x, FX32_CONST(96));
    pos = this->mCapPos;
    {
        /* The angle triple copies as two halfword loads, then two stores, then
           the third pair: two named u16 temps for x and y reproduce that; a
           Vector3_16 struct copy or three direct member copies alternate
           load/store (and the s16-typed copy sign-extends, ldrsh).
           Kept: `rot = this->mAngle;` is memberwise ldrsh/strh, 4 words off. */
        u16 ax = *(u16 *)&this->mAngle.x;
        u16 ay = *(u16 *)&this->mAngle.y;
        rot.y = ay;
        rot.x = ax;
        rot.z = *(u16 *)&this->mAngle.z;
    }
    /* equal-arm ternary: the rot address (r2) is set up before pos (r1), as in the ROM */
    UpdateCapPos(pos, this ? rot : rot);
    UpdateClsnOffset();
}


void daTBasket_c::UpdateBasketShadow() {

    Matrix4x3_FromTranslation(&this->mModel.mat4x3, this->mPos.x >> 3, this->mPos.y >> 3,
                              this->mPos.z >> 3);
    DropShadowRadHeight(this->mShadowModel, this->mModel.mat4x3, FX32_CONST(100), FX32_CONST(100), TRS_SHADOW_ALPHA);
}


/* Behavior handler for variant 4 (needs 15 stars): the scripted-path Boo.
   Hidden until canAppear, then waits for the player within 0x3e8000, flies
   a fixed path and fades. */
void daTrs_c::UpdateStarGatedPathBoo() {
    Vector3 v;
    int a;
    int scale;

    v.x = this->mHomePos.x;
    v.y = this->mHomePos.y;
    v.z = this->mHomePos.z;
    this->mClsnScale = FX32_CONST(2.0);

    a = this->mState;
    if (a == 0) {
        this->mBooFlags.visible = 0;
        if (NumStars() < TRS_STARS_REQUIRED) {
            this->MarkForDestruction();
            return;
        }
        if (this->mBooFlags.canAppear) {
            this->mTrsFlags |= TRS_FLAG_VISIBLE;
            this->mOpacity = TRS_OPACITY_PARTIAL;
            scale = this->mClsnScale;
            this->mScale.x = scale;
            this->mScale.y = scale;
            this->mScale.z = scale;
            this->mdCcAcPos_c.radius = this->mClsnRadius * this->mClsnScale;
            this->mdCcAcPos_c.height = this->mClsnHeight * this->mClsnScale;
            this->mState++;
        }
    } else if (a == 1) {
        if (this->mDistToPlayer < FX32_CONST(1000)) {
            this->mState++;
            PlayBank3SoundAt(NCS_SE_SCT_TEL_MESSAGE, &this->mCamSpacePos);
        }
        this->mHorzSpeed = 0;
    } else {
        int t;
        ApproachLinear(this->mHorzSpeed, FX32_CONST(48), FX32_CONST(1.5));
        t = FX32_CONST(1000);
        v.x = -t;
        v.z = -FX32_CONST(9000);
        if (this->mPos.z < -FX32_CONST(5000)) {
            /* invert: laundered RMW as THEN, plain zero as ELSE
               -> movls/strbls + bls + unpredicated RMW */
            if (this->mOpacity > TRS_OPACITY_STEP) {
                this->mOpacity -= TRS_OPACITY_STEP;
            } else {
                this->mOpacity = 0;
            }
        }
    }

    this->mSpeed.y = 0;
    ApproachLinear(this->mPrevAngle.y, Vec3_HorzAngle(&this->mPos, &v), TRS_PATH_TURN_RATE);
    Oscillate(1);
}

/* N64: obj_set_secondary_camera_focus (gSecondCameraFocus = o). Empty here.
   Its one caller is UpdateBigBooInactive's branch for variants 0xc and 0xf,
   which then sets the kill count to 10, as N64 big_boo_act_0 does for the
   balcony Big Boo. */
void daTrs_c::SetSecondaryCameraFocus() {}

/* Behavior handler for variant 3: spawns TERESA children (param 0xfff1)
   while fewer than two are alive, five at most. */
void daTrs_c::UpdateChildSpawner() {

    unsigned char st;

    this->mTrsFlags &= ~TRS_FLAG_VISIBLE;
    this->mdCcAcPos_c.flags = this->mdCcAcPos_c.flags | DCC_DISABLED;
    FindTrap(TRS_ID_MERRYGOROUND);

    st = this->mState;
    switch (st) {
    case SPAWNER_STATE_SPAWN:
        if (this->mDistToPlayer >= FX32_CONST(1000))
            return;
        if (this->mChildDeaths < TRS_NUM_CHILD_BOOS) {
            unsigned char cb = this->mSpawnCount;
            if (cb != TRS_NUM_CHILD_BOOS && cb - this->mChildDeaths < TRS_MAX_LIVE_CHILD_BOOS) {
                daTrs_c *p = (daTrs_c *)dActor_c::Spawn(TRS_ID_TERESA, TRS_SPAWN_HIGH_BITS | 1, this->mPos,
                                                        &this->mPrevAngle, this->mAreaIdx, -1);
                if (p != 0) {
                    p->mSpawnerID = this->uniqueID;
                    p->mCachedActorID = this->mCachedActorID;
                }
                this->mSpawnCount++;
            }
            this->mState++;
        }
        if (this->mChildDeaths >= TRS_NUM_CHILD_BOOS)
            this->mState = SPAWNER_STATE_DONE;
        break;
    case SPAWNER_STATE_COOLDOWN:
        if (this->mStateTimer > TRS_UPDATE_CHILD_SPAWNER_STATE_TIMER_FRAMES_LIMIT)
            this->mState = SPAWNER_STATE_SPAWN;
        break;
    case SPAWNER_STATE_DONE:
        break;
    }
}

/* Behavior handler for variant 5: the Boo carrying the cage (T_BASKET). */
void daTrs_c::UpdateCageBoo() {

    switch(this->mState){
    case BOO_STATE_INACTIVE:
        UpdateCageInactive();
        break;
    case BOO_STATE_CHASE:
        UpdateCageChase();
        break;
    case BOO_STATE_BOUNCED_ON:
        UpdateCageBouncedOn();
        break;
    case BOO_STATE_DYING:
        UpdateCageDying();
        break;
    case BOO_STATE_NONLETHAL_HIT:
        UpdateCageNonlethalHit();
        break;
    }
    ApproachTargetOpacityAndUpdateScale();
}

void daTrs_c::UpdateCageNonlethalHit() {
    if (UpdateDuringNonlethalHit(TRS_HIT_WOBBLE_SCALE)) {
        this->mState = BOO_STATE_CHASE;
    }
}

void daTrs_c::UpdateCageDying() {

    if (UpdateDuringDeath() == 0)
        return;
    this->MarkForDestruction();
    PlayBank3SoundAt(NCS_SE_SCT_CHO_DOWN, &this->mCamSpacePos);
}

void daTrs_c::UpdateCageBouncedOn() {
    if (UpdateAfterBouncedOn(TRS_BOUNCED_WOBBLE_SCALE)) {
        this->mState = BOO_STATE_CHASE;
    }
}

void daTrs_c::UpdateCageChase() {

    this->mBooFlags.hitByParam3Player = 0;
    if (this->mChaseDelay == 0) {
        ChaseMario(TRS_CHASE_DY_UNITS, TRS_CAGE_CHASE_TURN_RATE, FX32_CONST(0.5));
    }
    {
        int r5 = GetAttackStatus();
        if (ShouldBeStopped() != 0) {
            this->mState = BOO_STATE_INACTIVE;
        }
        if (r5 == -1) {
            this->mState = BOO_STATE_BOUNCED_ON;
            return;
        }
        if (r5 != 1) return;
    }
    if (this->mBooFlags.hitByParam3Player) {
        this->mState = BOO_STATE_NONLETHAL_HIT;
        PlayBank3SoundAt(NCS_SE_SCT_TEL_AWAY, &this->mCamSpacePos);
        return;
    }
    this->mState = BOO_STATE_DYING;
    {
        dActor_c *r =
            dActor_c::Spawn(this->mCarriedID, 0, this->mCarriedPos, (0), this->mAreaIdx, -1);
        if (r != 0) {
            r->mSpeed.x = 0;
            r->mSpeed.y = FX32_CONST(50);
            r->mSpeed.z = 0;
        }
    }
    this->mBooFlags.carrying = 0;
}

int daTrs_c::UpdateCageInactive() {

    this->mBigBooID = 0;
    this->mTargetOpacity = TRS_OPACITY_FULL;
    this->mClsnScale = FX32_CONST(2.0);
    this->mScale.x = FX32_CONST(2);
    this->mScale.y = FX32_CONST(2);
    this->mScale.z = FX32_CONST(2);
    this->mdCcAcPos_c.radius = this->mClsnRadius * this->mScale.x;
    this->mdCcAcPos_c.height = this->mClsnHeight * this->mScale.x;
    int r = ShouldBeActive();
    if (r) { this->mState = BOO_STATE_CHASE; r = 1; }
    return r;
}

/* Behavior handler for variant 0xb: the scripted-path Boo. Hidden until
   canAppear, then waits for the player within 0x258000, flies a fixed path
   (hopping in state 4), then vanishes (opacity 0, hidden). */
void daTrs_c::UpdateScriptedPathBoo() {

    Vector3 target = this->mHomePos;
    s16 r4 = TRS_LEASH_TURN_RATE;

    this->mClsnScale = FX32_CONST(1.0);

    switch (this->mState) {
    case PATH_BOO_STATE_HIDDEN:
        this->mBooFlags.visible = 0;
        if (this->mBooFlags.canAppear) {
            this->mState++;
            this->mOpacity = TRS_OPACITY_PARTIAL;
            this->mBooFlags.visible = 1;
        }
        break;
    case PATH_BOO_STATE_WAIT_PLAYER:
        if (this->mDistToPlayer < FX32_CONST(600)) {
            this->mState++;
            PlayBank3SoundAt(NCS_SE_SCT_TEL_MESSAGE, &this->mCamSpacePos);
        }
        this->mHorzSpeed = 0;
        break;
    case PATH_BOO_STATE_FLY_OUT:
        ApproachLinear(this->mHorzSpeed, FX32_CONST(58), FX32_CONST(1.5));
        target = Vector3(-FX32_CONST(1000), 0, -FX32_CONST(5500));
        if (this->mPos.z < -FX32_CONST(4600)) {
            this->mState++;
        }
        break;
    case PATH_BOO_STATE_TURN:
        ApproachLinear(this->mHorzSpeed, 0, FX32_CONST(9));
        target = Vector3(-FX32_CONST(1000), 0, -FX32_CONST(4000));
        this->mTargetAngleY = Vec3_HorzAngle(&this->mPos, &target);
        r4 = FX32_CONST(1);
        if (this->mAngle.y == this->mTargetAngleY && this->mHorzSpeed == 0) {
            this->mState++;
        }
        break;
    case PATH_BOO_STATE_HOP:
        if (this->mStateTimer == TRS_UPDATE_SCRIPTED_PATH_BOO_STATE_TIMER_FRAMES_LIMIT) {
            this->mSpeed.y = FX32_CONST(15);
            this->mVertAccel = -FX32_CONST(4);
            this->mTerminalVelocity = -FX32_CONST(15);
        }
        if (this->mPos.y < this->mHomePos.y) {
            this->mPos.y = this->mHomePos.y;
            this->mState++;
            this->mVertAccel = 0;
            this->mTerminalVelocity = 0;
        }
        break;
    case PATH_BOO_STATE_FLY_AWAY:
        ApproachLinear(this->mHorzSpeed, FX32_CONST(58), FX32_CONST(1.5));
        target = Vector3(-FX32_CONST(1000), 0, -FX32_CONST(5500));
        r4 = FX32_CONST(1);
        if (this->mPos.z < -FX32_CONST(5000)) {
            this->mState++;
        }
        break;
    case PATH_BOO_STATE_GONE:
        this->mHorzSpeed = 0;
        this->mOpacity = 0;
        this->mBooFlags.visible = 0;
        break;
    }

    if (this->mState != PATH_BOO_STATE_HOP) {
        this->mSpeed.y = 0;
        this->mTargetAngleY = Vec3_HorzAngle(&this->mPos, &target);
    }
    ApproachLinear(this->mPrevAngle.y, this->mTargetAngleY, r4);
    Oscillate(1);
}

/* Behavior handler for variant 0xf: the Big Boo that leaves the OBJ_KEY. */
void daTrs_c::UpdateKeyBigBoo() {
    switch (this->mState) {
    case KEY_BOO_STATE_INIT:
        UpdateKeyBooInit();
        break;
    case KEY_BOO_STATE_CHASE:
        UpdateKeyBooChase();
        break;
    case KEY_BOO_STATE_BOUNCED_ON:
        UpdateBigBooBouncedOn();
        break;
    case KEY_BOO_STATE_HIT:
        UpdateKeyBooHit();
        break;
    case KEY_BOO_STATE_ATTACK:
        UpdateKeyBooAttack();
        break;
    case KEY_BOO_STATE_DEFEATED:
        UpdateKeyBooDefeated();
        break;
    case KEY_BOO_STATE_RELOCATE:
        UpdateKeyBooRelocate();
        break;
    case KEY_BOO_STATE_INTRO:
        UpdateKeyBooIntro();
        break;
    case KEY_BOO_STATE_TALK:
        UpdateKeyBooTalk();
        break;
    }
    {
        int state = this->mState;
        if (state == KEY_BOO_STATE_INTRO) return;
        if (state == KEY_BOO_STATE_RELOCATE) {
            if (this->mRelocateTimer > TRS_UPDATE_KEY_BIG_BOO_RELOCATE_TIMER_FRAMES_LIMIT)
                return;
        }
        ApproachTargetOpacityAndUpdateScale();
    }
}

void daTrs_c::UpdateKeyBooRelocate() {

    Vector3 pos = this->mPos;

    if (this->mRelocateTimer != 0)
        (this->mRelocateTimer)--;

    if (this->mTargetOpacity == 0) {
        if (this->mOpacity == 0) {
            if (this->mRelocateTimer != 0)
                return;
            {
                this->mBooFlags.mirrored ^= 1;
            }
            RelocateAwayFromPlayer();
            this->mTargetOpacity = TRS_OPACITY_FULL;
            this->mParticle1 = 0;
            this->mParticle0 = this->mParticle1;
            this->mRelocateTimer = TRS_UPDATE_KEY_BOO_HIT_RELOCATE_TIMER_FRAMES;
            PlayBank3SoundAtPosition(NCS_SE_SCT_KTL_WARP_OUT, &this->mCamSpacePos);
            return;
        }
        pos.y += this->mClsnScale * TRS_WARP_PTCL_HEIGHT;
        if (this->mBooFlags.mirrored)
            pos.x *= -1;
        this->mParticle0 = Particle::System::New(this->mParticle0, TRS_PTCL_VANISH_A, pos.x, pos.y, pos.z, 0, 0);
        this->mParticle1 = Particle::System::New(this->mParticle1, TRS_PTCL_VANISH_B, pos.x, pos.y, pos.z, 0, 0);
        return;
    }

    if (this->mRelocateTimer > TRS_UPDATE_KEY_BOO_RELOCATE_RELOCATE_TIMER_FRAMES_LIMIT) {
        pos.y += this->mClsnScale * TRS_WARP_PTCL_HEIGHT;
        if (this->mBooFlags.mirrored)
            pos.x *= -1;
        this->mParticle0 = Particle::System::New(this->mParticle0, TRS_PTCL_REAPPEAR_A, pos.x, pos.y, pos.z, 0, 0);
        this->mParticle1 = Particle::System::New(this->mParticle1, TRS_PTCL_REAPPEAR_B, pos.x, pos.y, pos.z, 0, 0);
    }
    if (this->mOpacity != TRS_OPACITY_FULL)
        return;
    if (this->mRelocateTimer > TRS_UPDATE_KEY_BOO_RELOCATE_RELOCATE_TIMER_FRAMES_LIMIT)
        this->mRelocateTimer = TRS_RELOCATE_WARP_IN_FRAMES;
    if (this->mRelocateTimer != 0)
        return;
    this->mState = KEY_BOO_STATE_CHASE;
    this->mdCcAcPos_c.flags &= ~DCC_DISABLED;
    this->mAttackTimer = ((u32)RandomIntInternal(&gActorRng.value) >> 16 & TRS_ATTACK_JITTER_MASK) + TRS_FIRST_ATTACK_FRAMES;
    this->mNextRelocateTimer = ((u32)RandomIntInternal(&gActorRng.value) >> 16) % TRS_RELOCATE_RANGE_FRAMES + TRS_RELOCATE_MIN_FRAMES;
    this->mParticle1 = 0;
    this->mParticle0 = this->mParticle1;
}

#undef New

void daTrs_c::RelocateAwayFromPlayer() {

    struct Vector3 ppos;
    struct Vector3 npos;
    char *p;
    int neg1 = (int)(-1LL);

    p = (char *)ClosestPlayer();
    if (p == 0) {
        return;
    }

    {
        int *pp = &((daPly_c *)p)->mPos.x;
        ppos.x = pp[0];
        ppos.y = pp[1];
        ppos.z = pp[2];
    }
    npos.y = this->mPos.y;

    do {
        npos.x =
            ((int)(((unsigned int)RandomIntInternal(&gActorRng.value) >> 0x10) % TRS_RELOCATE_X_SPAN) * neg1 -
             TRS_RELOCATE_X_MIN)
            << 0xc;
        npos.z =
            ((int)(((unsigned int)RandomIntInternal(&gActorRng.value) >> 0x10) % TRS_RELOCATE_Z_SPAN) - TRS_RELOCATE_Z_HALF)
            << 0xc;
    } while (Vec3_HorzDist(&ppos, &npos) < FX32_CONST(800));

    this->mPos.x = npos.x;
    this->mPos.y = npos.y;
    this->mPos.z = npos.z;
    this->mAngle.y = Vec3_HorzAngle(&this->mPos, &ppos);
    this->mPrevAngle.y = this->mAngle.y;
}

void daTrs_c::UpdateKeyBooDefeated() {

    Stop();
    unsigned short v = this->mStateTimer;
    if (v > TRS_KEY_DROP_FRAME)
        return;
    if (v != TRS_KEY_DROP_FRAME)
        return;
    SpawnKey();
    this->MarkForDestruction();
}

void daTrs_c::UpdateKeyBooHit() {

    if (this->mStateTimer == 0)
        this->mHitPoints--;

    if (this->mHitPoints == 0) {
        dCamera_c *cam = gCamera;

        if (this->mBooFlags.camHeld) {
            daPly_c *pl = ClosestPlayer();
            if (pl != 0) {
                Vector3 v;
                Vector3 mid;
                Vector3 look;
                int dist;
                int scaled;
                short ang;
                short sn;
                int t;

                const Vector3 &playerPos = pl->mPos;
                v = playerPos;
                dist = Vec3_Dist(&this->mPos, &v);
                if (this->mBooFlags.mirrored) {
                    mid.x = (v.x - this->mPos.x) / 2;
                } else {
                    mid.x = (this->mPos.x + v.x) / 2;
                }
                mid.y = (this->mPos.y + v.y) / 2;
                mid.z = (this->mPos.z + v.z) / 2;
                scaled = FX_MUL(dist, FX32_CONST(1.0));
                look.x = mid.x;
                look.y = mid.y;
                look.z = mid.z;
                look.x = mid.x - scaled;

                if (look.x <= -FX32_CONST(1900)) {
                    ang = Vec3_HorzAngle(&v, &this->mPos);
                    sn = FX_CosIdx((unsigned short)ang >> 4);
                    t = -FX32_CONST(1900) - look.x;
                    mid.z = mid.z + FX_MUL(t, sn);
                    look.x = -FX32_CONST(1900);
                }

                Camera_EaseOutToward(cam, &cam->pos, &look);
                Camera_EaseOutToward(cam, &cam->lookAt, &mid);
            }
        } else {
            this->mBooFlags.camHeld = 1;
            cam->SetFlag_3();
        }

        if (UpdateDuringDeath() == 0)
            return;

        this->mBooFlags.visible = 0;
        this->mState = KEY_BOO_STATE_TALK;
        Stop();
        this->mPrevAngle.x = 0;
        this->mPrevAngle.y = 0;
        this->mPrevAngle.z = 0;
        this->mSubState = 0;

        {
            Vector3 pos = this->mPos;
            pos.y += FX32_CONST(200);
            if (this->mBooFlags.mirrored)
                pos.x *= -1;
            Particle::System::NewSimple(kPtclBooDefeatA, pos.x, pos.y, pos.z);
            Particle::System::NewSimple(kPtclBooDefeatB, pos.x, pos.y, pos.z);
        }
        return;
    }

    if (this->mStateTimer == 0)
        this->mClsnScale -= TRS_HIT_SHRINK;
    if (UpdateDuringNonlethalHit(TRS_HIT_WOBBLE_SCALE) == 0)
        return;
    this->mState = KEY_BOO_STATE_RELOCATE;
    this->mdCcAcPos_c.flags |= DCC_DISABLED;
    this->mTargetOpacity = 0;
    Stop();
    this->mRelocateTimer = TRS_UPDATE_KEY_BOO_HIT_RELOCATE_TIMER_FRAMES;
    PlayBank3SoundAtPosition(NCS_SE_SCT_KTL_WARP_IN, &this->mCamSpacePos);
}

void daTrs_c::UpdateKeyBooTalk() {

    Vector3 v;

    switch (this->mSubState) {
    case TALK_STEP_START_TALK:
        this->mTalkPlayer = ClosestPlayer();
        if (!this->mTalkPlayer->StartTalk(*this, 1))
            return;
        this->mSubState++;
        Sound::ChangeMusicVolume(SOUND_VOLUME_DUCKED, FX32_CONST(21.4));
        break;
    case TALK_STEP_SKIP_FRAME:
        this->mSubState++;
        break;
    case TALK_STEP_MESSAGE:
        if (this->mTalkPlayer->GetTalkState() != PLAYER_TALK_STARTING)
            return;
        {
            int y = this->mPos.y;
            int x = this->mPos.x;
            int z = this->mPos.z;
            int ny = y + FX32_CONST(200);
            int nx = -x;
            v.x = nx;
            v.y = ny;
            v.z = z;
        }
        {
            void *pl = this->mTalkPlayer;
            unsigned m = (int)sKeyBooTalkMessages[((daPly_c *)pl)->param1];
            if (!this->mClosestPlayer->ShowMessage(*this, m, &v, 0, TRS_SHOW_MESSAGE_LAST))
                return;
            Sound_PlayBank3_2D(NCS_SE_SCT_KTL_MESSAGE);
            this->mSubState++;
        }
        break;
    case TALK_STEP_WAIT_TALK_END:
        if (this->mTalkPlayer->GetTalkState() != PLAYER_TALK_NONE)
            return;
        this->mState = KEY_BOO_STATE_DEFEATED;
        Sound::StopLoadedMusic_Layer3();
        Sound::ChangeMusicVolume(SOUND_VOLUME_MAX, TRS_MUSIC_RESTORE_RATE);
        Sound_SetRange0();
        this->mTrsFlags &= ~TRS_FLAG_CAM_HELD;
        {
            gCamera->mFlags &= ~CAMERA_FLAG_SCRIPT_HOLD;
        }
        break;
    }
}

void daTrs_c::UpdateKeyBooIntro() {

    s16 v[3];
    Vector3 w;
    dCamera_c *cam;
    int neg;

    cam = gCamera;
    switch (this->mSubState) {
    case INTRO_STEP_WAIT_PLAYER_ENTER:
        this->mTalkPlayer = ClosestPlayer();
        if (this->mTalkPlayer->mPos.x <= -FX32_CONST(700)) {
            return;
        }
        this->mSubState += 1;
        this->mStateTimer = 0;
        return;
    case INTRO_STEP_WAIT: {
        if (this->mStateTimer < TRS_INTRO_WAIT_FRAMES) {
            return;
        }
        this->mSubState++;
        return;
    }
    case INTRO_STEP_START_TALK: {
        if (this->mTalkPlayer == 0) {
            return;
        }
        w = this->mTalkPlayer->mPos;
        if (VEC_Mag(&w) >= FX32_CONST(300)) {
            return;
        }
        if (this->mTalkPlayer->StartTalk(*this, 1) == 0) {
            return;
        }
        cam->SetFlag_3();
        this->mTalkCamPos.x = w.x;
        this->mTalkCamPos.y = w.y;
        this->mTalkCamPos.z = w.z;
        this->mTalkCamPos.x -= FX32_CONST(60) - (w.x / 8);
        this->mTalkCamPos.y = FX32_CONST(100);
        this->mTalkCamPos.z -= FX32_CONST(100) - (w.x / 6); /* the camera trails the player by a sixth of its x */
        this->mTalkCamLook.x = w.x;
        this->mTalkCamLook.y = w.y;
        this->mTalkCamLook.z = w.z;
        this->mTalkCamLook.x = 0;
        this->mTalkCamLook.y = FX32_CONST(100);
        this->mSubState++;
        return;
    }
    case INTRO_STEP_CAMERA_TO_PLAYER: {
        s16 ang;
        int b;
        s16 *q;
        w = this->mTalkPlayer->mPos;
        w.x = 0;
        ang = Vec3_HorzAngle(&this->mTalkPlayer->mPos, &w);
        q = &this->mTalkPlayer->mAngle.x;
        v[0] = q[0];
        v[1] = q[1];
        v[2] = q[2];
        b = Camera_EaseOutToward(cam, &cam->pos, &this->mTalkCamPos);
        b = b & Camera_EaseOutToward(cam, &cam->lookAt, &this->mTalkCamLook);
        if (ApproachLinear(v[1], ang, DEG(2.8125)) != 0 && b != 0) {
            this->mSubState += 1;
            this->mStateTimer = 0;
        }
        {
            daPly_c *d = this->mTalkPlayer;
            d->mAngle.x = v[0];
            d->mAngle.y = v[1];
            d->mAngle.z = v[2];
        }
        {
            daPly_c *d = this->mTalkPlayer;
            d->mPrevAngle.x = v[0];
            d->mPrevAngle.y = v[1];
            d->mPrevAngle.z = v[2];
        }
        return;
    }
    case INTRO_STEP_REQUEST_MIRROR_FADE:
        if (this->mStateTimer < TRS_INTRO_MIRROR_FADE_DELAY_FRAMES) {
            return;
        }
        daLuigi_c::RequestAppearFade();
        this->mSubState++;
        return;
    case INTRO_STEP_WAIT_MIRROR_FADE: {
        int v0;
        if (gMirrorLuigiFade == TRS_MIRROR_LUIGI_FADE_DONE || (gSaveBlock.file.flags1 & FILE_FLAGS1_KEY_BOO_ALT_INTRO)) {
            v0 = 1;
        } else {
            v0 = 0;
        }
        if (v0 == 0) {
            if ((gSaveBlock.file.flags1 & FILE_FLAGS1_KEY_BOO_ALT_INTRO) == 0) {
                return;
            }
        }
        w = this->mTalkPlayer->mPos;
        this->mTalkCamLook.z += FX32_CONST(80) - (w.x / 3); /* ...and a third of it here */
        this->mPos.x = w.x - FX32_CONST(200);
        this->mPos.z = (this->mTalkCamLook.z + FX32_CONST(300)) - ((w.x * 2) / 3); /* the Boo trails by two thirds */
        this->mTalkCamPos.x = w.x - FX32_CONST(130);
        this->mTalkCamPos.z = w.z - FX32_CONST(50);
        this->mStateTimer = 0;
        this->mSubState++;
        return;
    }
    case INTRO_STEP_PAUSE:
        if (this->mStateTimer < TRS_INTRO_PAUSE_FRAMES) {
            return;
        }
        this->mSubState++;
        return;
    case INTRO_STEP_CAMERA_TO_BOO: {
        int t0;
        t0 = Camera_EaseOutToward(cam, &cam->pos, &this->mTalkCamPos);
        if ((t0 & Camera_EaseOutToward(cam, &cam->lookAt, &this->mTalkCamLook)) == 0) {
            return;
        }
        this->mOpacity = 0;
        this->mSubState += 1;
        neg = -1;
        w = this->mTalkPlayer->mPos;
        w.x = w.x * neg;
        this->mAngle.y = Vec3_HorzAngle(&this->mPos, &w);
        this->mPrevAngle.y = this->mAngle.y;
        Sound_PlayBank3_2D(NCS_SE_SCT_KTL_APPEAR);
        return;
    }
    case INTRO_STEP_FADE_IN:
        /* invert so ELSE (=0xff) is predicated and THEN (RMW) is branched (codegen 6c) */
        if (this->mOpacity + TRS_OPACITY_FADE_IN_STEP < TRS_OPACITY_FULL) {
            this->mOpacity += TRS_OPACITY_FADE_IN_STEP;
        } else {
            this->mOpacity = TRS_OPACITY_FULL;
        }
        w.x = this->mPos.x;
        w.y = this->mPos.y;
        w.z = this->mPos.z;
        neg = -1;
        w.x = w.x * neg;
        w.y = w.y + FX32_CONST(200);
        (this->mTalkPlayer)->SetTalkLookTarget(&w);
        if (this->mOpacity == TRS_OPACITY_FULL) {
            this->mSubState += 1;
            this->mTargetOpacity = TRS_OPACITY_FULL;
        }
        this->mAngle.y = this->mPrevAngle.y;
        return;
    case INTRO_STEP_MESSAGE: {
        int tk = this->mTalkPlayer->GetTalkState();
        s16 msg;
        if (tk != 0) {
            return;
        }

        {
            int x = 0 - this->mPos.x;
            int z = this->mPos.z;
            int y = this->mPos.y + FX32_CONST(200);
            int fl = gSaveBlock.file.flags1 & FILE_FLAGS1_KEY_BOO_ALT_INTRO;
            w.x = x;
            w.y = y;
            w.z = z;
            if (fl)
                msg = sKeyBooIntroMessagesAlt[this->mTalkPlayer->param1];
            else
                msg = sKeyBooIntroMessages[this->mTalkPlayer->param1];
        }
        if (this->mClosestPlayer->ShowMessage(*this, msg, &w, 0, TRS_SHOW_MESSAGE_LAST) == 0) {
            return;
        }
        Sound::LoadAndSetMusic_Layer3(NCS_BGM_BOSSINTRO);
        this->mSubState++;
        return;
    }
    case INTRO_STEP_WAIT_TALK_END: {
        int tk = this->mTalkPlayer->GetTalkState();
        u32 rr;
        if (tk != -1) {
            return;
        }
        this->mState = KEY_BOO_STATE_CHASE;
        this->mdCcAcPos_c.flags &= ~DCC_DISABLED;
        this->mAttackTimer = (((u32)RandomIntInternal(&gActorRng.value) >> 0x10) & TRS_ATTACK_JITTER_MASK) + TRS_ATTACK_FRAMES;
        cam->mFlags &= ~CAMERA_FLAG_SCRIPT_HOLD;
        rr = RandomIntInternal(&gActorRng.value);
        this->mNextRelocateTimer = ((rr >> 0x10) % TRS_RELOCATE_RANGE_FRAMES) + TRS_RELOCATE_MIN_FRAMES;
        Sound::LoadAndSetMusic_Layer3(NCS_BGM_BOSS);
        Sound_SetRange6();
        return;
    }
    }
    return;
}

void daTrs_c::UpdateKeyBooAttack() {
    int status = GetAttackStatus();

    ApproachLinear(this->mPrevAngle.y, this->mAngleToPlayer,
                   sKeyBooTurnSpeedByHitPoints[this->mHitPoints - 1]);

    if (this->mAnmModel.Finished()) {
        if (VanishOrAppear()) {
            if (this->mAnmModel.file == (BCA_File *)gBossTeresaFireStAnimationFile.filePtr) {
                PlayBank3SoundAtPosition(NCS_SE_SCT_KTL_TAME, &this->mCamSpacePos);
                this->mAnmModel.SetAnim((BCA_File *)gBossTeresaFireAnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE,
                                        0);
            } else if (this->mAttackRepeats != 0) {
                this->mAttackRepeats -= 1;
                this->mAnmModel.currFrame = 0;
                PlayBank3SoundAtPosition(NCS_SE_SCT_KTL_TAME, &this->mCamSpacePos);
            } else {
                int rnd;
                this->mState = KEY_BOO_STATE_CHASE;
                this->mdCcAcPos_c.flags &= ~DCC_DISABLED;
                rnd = ((unsigned int)RandomIntInternal(&gActorRng.value) >> 16) & TRS_ATTACK_JITTER_MASK;
                this->mAttackTimer = rnd + TRS_ATTACK_FRAMES;
                this->mAnmModel.SetAnim((BCA_File *)gBossTeresaWaitAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
            }
        } else {
            int rnd;
            this->mState = KEY_BOO_STATE_CHASE;
            this->mdCcAcPos_c.flags &= ~DCC_DISABLED;
            rnd = ((unsigned int)RandomIntInternal(&gActorRng.value) >> 16) & TRS_ATTACK_JITTER_MASK;
            this->mAttackTimer = rnd + TRS_ATTACK_FRAMES;
            this->mAnmModel.SetAnim((BCA_File *)gBossTeresaWaitAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
        }
    } else {
        if (this->mAnmModel.file == (BCA_File *)gBossTeresaFireAnimationFile.filePtr &&
            this->mAnmModel.WillHitFrame(TRS_FIRE_BREATH_FRAME)) {
            Vector3 v = this->mPos;
            v.x += FX_SinIdx((u16)this->mAngle.y >> 4) * TRS_FIREBALL_MOUTH_OFFSET;
            v.z += FX_CosIdx((u16)this->mAngle.y >> 4) * TRS_FIREBALL_MOUTH_OFFSET;
            dActor_c *fb;
            this->mAngle.x = DEG(22.5);
            PlayBank3SoundAtPosition(NCS_SE_SCT_KTL_FIRE, &this->mCamSpacePos);
            fb = SpawnFireball(v, &this->mAngle, FX32_CONST(20.0), TRS_FIREBALL_TARGET_SPEED, TRS_FIREBALL_PARAM1);
            this->mAngle.x = 0;
            if (this->mBooFlags.mirrored)
                ((daFPknBall_c *)fb)->mMirrored = 1;
            else
                ((daFPknBall_c *)fb)->mMirrored = 0;
            ((daFPknBall_c *)fb)->mMaxDistance = FX32_CONST(1000);
            PlayBank3SoundAtPosition(NCS_SE_SCT_LPK_FIRE, &this->mCamSpacePos);
        }
    }

    if (status == -1) {
        this->mState = KEY_BOO_STATE_BOUNCED_ON;
        return;
    }
    if (status != 1)
        return;
    this->mState = KEY_BOO_STATE_HIT;
    PlayBank3SoundAtPosition(NCS_SE_SCT_KTL_DAMAGE, &this->mCamSpacePos);
}

void daTrs_c::UpdateKeyBooChase() {

    short a;
    int b;
    int r;
    u8 st = this->mHitPoints;
    if (st == TRS_KEY_BOO_FULL_HP) {
        a = TRS_KEY_BOO_TURN_FULL_HP;
        b = TRS_KEY_BOO_SPEED_FULL_HP;
    } else if (st == TRS_KEY_BOO_HALF_HP) {
        a = TRS_KEY_BOO_TURN_HALF_HP;
        b = FX32_CONST(1.0);
    } else {
        a = TRS_KEY_BOO_TURN_LOW_HP;
        b = FX32_CONST(1.5);
    }
    if (this->mChaseDelay != 0) {
        a = 0;
        b = 0;
    }
    ChaseMario(-TRS_CHASE_DY_UNITS, a, b);
    r = GetAttackStatus();
    if (r == -1) {
        this->mState = KEY_BOO_STATE_BOUNCED_ON;
        return;
    }
    if (r == 1) {
        this->mState = KEY_BOO_STATE_HIT;
        if (this->mHitPoints == 1)
            PlayBank3SoundAtPosition(NCS_SE_SCT_KTL_DOWN, &this->mCamSpacePos);
        else
            PlayBank3SoundAtPosition(NCS_SE_SCT_KTL_DAMAGE, &this->mCamSpacePos);
        return;
    }
    if (this->mNextRelocateTimer == 0) {
        this->mState = KEY_BOO_STATE_RELOCATE;
        this->mdCcAcPos_c.flags |= DCC_DISABLED;
        this->mTargetOpacity = 0;
        this->mHorzSpeed = 0;
        Stop();
        this->mRelocateTimer = TRS_UPDATE_KEY_BOO_CHASE_RELOCATE_TIMER_FRAMES;
        PlayBank3SoundAtPosition(NCS_SE_SCT_KTL_WARP_IN, &this->mCamSpacePos);
        return;
    }
    if (this->mAttackTimer != 0)
        return;
    this->mState = KEY_BOO_STATE_ATTACK;
    this->mSpeed.y = 0;
    this->mVertAccel = 0;
    PlayBank3SoundAtPosition(NCS_SE_SCT_KTL_BODYATTACK, &this->mCamSpacePos);
    this->mAnmModel.SetAnim((BCA_File *)gBossTeresaFireStAnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
    {
        unsigned int rnd = RandomIntInternal(&gActorRng.value);
        this->mAttackRepeats = (u8)((rnd >> 0x10) % 3); /* fire breaths in a row: 0 to 2 extra */
    }
    this->mHorzSpeed = 0;
}

void daTrs_c::UpdateKeyBooInit() {

    s32 scale;

    this->mState = KEY_BOO_STATE_INTRO;
    this->mOpacity = 0;
    this->mTargetOpacity = this->mOpacity;
    this->mClsnScale = FX32_CONST(1.0);
    this->mHitPoints = TRS_MAX_HIT_POINTS;

    scale = this->mClsnScale;
    this->mScale.x = scale;
    this->mScale.y = scale;
    this->mScale.z = scale;
    this->mdCcAcPos_c.radius = this->mClsnRadius * this->mClsnScale;
    this->mdCcAcPos_c.height = this->mClsnHeight * this->mClsnScale;
    this->mBooFlags.visible = 1;
    this->mdCcAcPos_c.flags |= DCC_DISABLED;
    this->mBooFlags.mirrored = 1;
    this->mPos.x = -this->mHomePos.x;
    this->mAngle.y += DEG(180);
    this->mPrevAngle.y += DEG(180);
    this->mSubState = 0;
    this->mFlags &= ~MFLAG_CLIP_RENDER;
}


/* Behavior handler for variants 0xc/0xd/0xe: the Big Boo. */
void daTrs_c::UpdateBigBoo() {

    if (this->mSoundCount != 0) {
        if (this->mVariant == TRS_VARIANT_BIG_MERRY_GO_ROUND) {
            if (this->mSoundCount < TRS_BIG_BOO_MUSIC_FRAMES) {
                Sound::PlaySub(NCS_BGM_NAZO, SOUND_VOLUME_DUCKED, SOUND_VOLUME_MAX, FX32_CONST(107), 1);
                this->mSoundCount += 1;
            } else {
                int r = Sound::PlaySub(NCS_BGM_NAZO, this->mSavedMusicVolume >> 0xc, 0, FX32_CONST(127), 1);
                if (r != 0)
                    this->mSoundCount = 0;
            }
        } else {
            int r = Sound::PlaySecretSound(this, (&this->mSoundCount));
            if (r != 0)
                this->mSoundCount = 0;
        }
    }

    switch (this->mState) {
    case BIG_BOO_STATE_INACTIVE:
        UpdateBigBooInactive();
        break;
    case BIG_BOO_STATE_CHASE:
        UpdateBigBooChase();
        break;
    case BIG_BOO_STATE_BOUNCED_ON:
        UpdateBigBooBouncedOn();
        break;
    case BIG_BOO_STATE_HIT:
        UpdateBigBooHit();
        break;
    case BIG_BOO_STATE_DEFEATED:
        UpdateBigBooDefeated();
        break;
    case BIG_BOO_STATE_APPROACH:
        UpdateBigBooApproach();
        break;
    }

    ApproachTargetOpacityAndUpdateScale();
}

void daTrs_c::UpdateBigBooApproach() {
    mHorzSpeed = FX32_CONST(5);
    int r = GetAttackStatus();
    if (r == -1) {
        mState = BIG_BOO_STATE_BOUNCED_ON;
        return;
    }
    if (r == 1) {
        mState = BIG_BOO_STATE_HIT;
        PlayBank3SoundAt(NCS_SE_SCT_DSN_FALL, &mCamSpacePos);
        return;
    }
    if (mStateTimer > TRS_UPDATE_BIG_BOO_APPROACH_STATE_TIMER_FRAMES_LIMIT)
        mState = BIG_BOO_STATE_CHASE;
}

void daTrs_c::UpdateBigBooDefeated() {
    this->mBooFlags.hitByParam3Player = 0;
    Stop();

    if (this->mStateTimer <= TRS_DEFEAT_STAR_FRAME) {
        if (this->mStateTimer == TRS_DEFEAT_STAR_FRAME) {
            if (this->mDeathMode == 0) {
                AwardStar();
            } else if (this->mDeathMode == 1) {
                AwardStarAndArmTrap();
            } else {
                AwardStarVeneer();
            }

            this->mPos.x = this->mHomePos.x;
            this->mPos.y = this->mHomePos.y;
            this->mPos.z = this->mHomePos.z;
        }
    } else if (this->mDeathMode == 0) {
        if (this->mStateTimer > TRS_DEFEAT_TRAP_DELAY_FRAMES && this->mDistToPlayer < FX32_CONST(600)) {
            dActor_c *trap = 0;
            for (;;) {
                trap = dActor_c::FindWithActorID(TRS_ID_KAIDAN, trap);
                if (trap == 0)
                    break;
                if ((trap->param1 >> TRS_TRAP_STEP_SHIFT & TRS_TRAP_STEP_MASK) == 0) {
                    ((daTrsTrap_c *)trap)->mTriggered = 1;
                    break;
                }
            }
            this->MarkForDestruction();
            PlayBank3SoundAt(NCS_SE_SCT_CHO_DOWN, &this->mCamSpacePos);
        }
    } else {
        this->MarkForDestruction();
        PlayBank3SoundAt(NCS_SE_SCT_CHO_DOWN, &this->mCamSpacePos);
    }
}

void daTrs_c::UpdateBigBooHit() {

    if (this->mStateTimer == 0) {
        if (!this->mBooFlags.hitByParam3Player) {
            this->mHitPoints--;
        }
    }
    if (this->mHitPoints == 0) {
        if (UpdateDuringDeath() == 0)
            return;
        this->mdCcAcPos_c.flags |= DCC_DISABLED;
        this->mTrsFlags &= ~TRS_FLAG_VISIBLE;
        this->mState = BIG_BOO_STATE_DEFEATED;
        this->mPrevAngle.x = 0;
        this->mPrevAngle.y = 0;
        this->mPrevAngle.z = 0;
        this->mTrsFlags |= TRS_FLAG_DEFEATED;
        return;
    }
    if (this->mStateTimer == 0) {
        this->mClsnScale -= TRS_HIT_SHRINK;
    }
    if (UpdateDuringNonlethalHit(TRS_HIT_WOBBLE_SCALE) != 0) {
        this->mState = BIG_BOO_STATE_CHASE;
    }
}

void daTrs_c::SpawnKey() {

    struct Vector3 v;
    v.x = this->mPos.x;
    int y = this->mPos.y;
    v.y = y;
    v.z = this->mPos.z;
    v.y = y + FX32_CONST(100);
    int s = this->mPos.x;
    if (s < 0)
        s = -s;
    v.x = s;
    dActor_c::Spawn(TRS_ID_OBJ_KEY, TRS_KEY_SPAWN_KIND, v, (0), this->mAreaIdx, -1);
    PlayBank3SoundAtPosition(NCS_SE_SCT_KUPPA_KEYFALL, &this->mCamSpacePos);
}

void daTrs_c::AwardStarAndArmTrap() {

    AwardStar();
    unsigned int id = this->mCachedActorID;
    if (id == 0) return;
    void *actor = dActor_c::FindWithID(id);
    this->mFoundActor = (dActor_c *)actor;
    void *p = this->mFoundActor;
    if (p != 0) {
        ((daTrsTrap_c *)p)->mState = 1;
    }
    this->mFoundActor = 0;
}

void daTrs_c::AwardStarVeneer() {

    AwardStar();
}

void daTrs_c::AwardStar() {

    Vector3 v;
    void *p;
    unsigned int id;

    v.x = this->mPos.x;
    v.y = this->mPos.y;
    v.z = this->mPos.z;
    this->mPos.y = this->mPos.y + FX32_CONST(100);
    if (this->mSpawnedActorID == 0) {
        return;
    }
    id = this->mSpawnedActorID;
    p = dActor_c::FindWithID(id);
    this->mFoundActor = (dActor_c *)p;
    if (this->mFoundActor != 0) {
        (static_cast<daTrsIcon_c *>(this->mFoundActor))->SpawnTrackedStar(v);
    }
    this->mFoundActor = 0;
}

void daTrsIcon_c::SpawnTrackedStar(const Vector3 &pos) {
    unsigned int val = TRS_STAR_SPAWN_MODE;
    this->UntrackAndSpawnStar(this->mTrackStarID, this->mStarID, pos, val);
}

void daTrs_c::UpdateBigBooBouncedOn() {

    if (UpdateAfterBouncedOn(TRS_BOUNCED_WOBBLE_SCALE))
        this->mState = BIG_BOO_STATE_CHASE;
}

void daTrs_c::UpdateBigBooChase() {

    short a2;
    int a3;
    int r5v;
    unsigned char mode;

    this->mBooFlags.hitByParam3Player = 0;
    mode = this->mHitPoints;
    if (mode == TRS_KEY_BOO_FULL_HP) {
        a2 = TRS_KEY_BOO_TURN_FULL_HP;
        a3 = TRS_KEY_BOO_SPEED_FULL_HP;
    } else if (mode == TRS_KEY_BOO_HALF_HP) {
        a2 = TRS_KEY_BOO_TURN_HALF_HP;
        a3 = FX32_CONST(1.0);
    } else {
        a2 = TRS_KEY_BOO_TURN_LOW_HP;
        a3 = FX32_CONST(1.5);
    }
    if (this->mChaseDelay != 0) {
        a2 = 0;
        a3 = 0;
    }
    ChaseMario(-TRS_CHASE_DY_UNITS, a2, a3);
    r5v = GetAttackStatus();
    if (this->mVariant == TRS_VARIANT_BIG_MERRY_GO_ROUND) {
        if (IsTrapOccupied() == 0) {
            this->mState = BIG_BOO_STATE_INACTIVE;
        }
    } else {
        if (ShouldBeStopped() != 0) {
            this->mState = BIG_BOO_STATE_INACTIVE;
        }
    }
    if (r5v == -1) {
        this->mState = BIG_BOO_STATE_BOUNCED_ON;
        return;
    }
    if (r5v != 1) {
        return;
    }
    this->mState = BIG_BOO_STATE_HIT;
    PlayBank3SoundAt(NCS_SE_SCT_DSN_FALL, &this->mCamSpacePos);
}

void daTrs_c::UpdateBigBooInactive() {

    /* ROM: beq body on ==0xc; bne after on !=0xf  =>  body when 0xc OR 0xf */
    if (this->mVariant == TRS_VARIANT_BIG_GHOST_HUNT ||
        this->mVariant == TRS_VARIANT_BIG_KEY) {
        SetSecondaryCameraFocus();
        this->mBooDefeatCount = TRS_BIG_BOO_DEFEAT_COUNT_PREPARED;
    }

    if (this->mVariant == TRS_VARIANT_BIG_MERRY_GO_ROUND)
        FindTrap(TRS_ID_MERRYGOROUND);

    this->mBigBooID = 0;
    this->mOpacity = TRS_OPACITY_FADED;

    if (ShouldBeActive() != 0 && this->mBooDefeatCount >= TRS_BOOS_TO_DEFEAT) {
        char *r;
        s32 scale;

        this->mBooFlags.visible = 1;
        this->mHitPoints = TRS_MAX_HIT_POINTS;
        this->mClsnScale =
            sBigBooClsnScaleByVariant[this->mVariant - TRS_VARIANT_BIG_GHOST_HUNT];
        scale = this->mClsnScale;
        /* the Vector3 temporary's stack home is the frame's 12 spare bytes */
        this->mScale = Vector3(scale, scale, scale);

        this->mAnmModel.SetPolygonID(TRS_POLYGON_ID_TRANSLUCENT);

        if (this->mVariant == TRS_VARIANT_BIG_MERRY_GO_ROUND) {
            this->mSavedMusicVolume = gMusicVolume;

            if (!this->mBooFlags.soundStarted) {
                Sound::PlaySub(NCS_BGM_NAZO, SOUND_VOLUME_DUCKED, SOUND_VOLUME_MAX, FX32_CONST(107), 1);
                this->mSoundCount = 1;
                this->mBooFlags.soundStarted = 1;
            }

            this->mHorzSpeed = FX32_CONST(0.5);
            this->mState = BIG_BOO_STATE_APPROACH;
            r = (char *)dActor_c::FindWithActorID(TRS_ID_MERRYGOROUND, 0);

            if (r != 0)
                this->mPrevAngle.y = Vec3_HorzAngle(&this->mPos, &((dActor_c *)r)->mPos);
        } else {
            if (this->mVariant == TRS_VARIANT_BIG_BALCONY)
                SpawnStarMarker();
            this->mState = BIG_BOO_STATE_CHASE;
        }

        this->mTargetOpacity = TRS_OPACITY_FULL;
        this->mdCcAcPos_c.radius =
            this->mClsnRadius * this->mClsnScale;
        this->mdCcAcPos_c.height =
            this->mClsnHeight * this->mClsnScale;
        this->mdCcAcPos_c.flags &= ~DCC_DISABLED;
    } else {
        this->mBooFlags.visible = 0;
        this->mdCcAcPos_c.flags |= DCC_DISABLED;
        Stop();
    }
}

/* Behavior handler for variant 8, the leashed Boo: its own inactive (0) and
   chase (1) states, then UpdateBoo's states 2..4. */
void daTrs_c::UpdateLeashedBoo() {

    switch(this->mState){
    case BOO_STATE_INACTIVE:
        UpdateLeashedInactive();
        break;
    case BOO_STATE_CHASE:
        UpdateLeashedChase();
        break;
    case BOO_STATE_BOUNCED_ON:
        UpdateBouncedOn();
        break;
    case BOO_STATE_DYING:
        UpdateDying();
        break;
    case BOO_STATE_NONLETHAL_HIT:
        UpdateNonlethalHit();
        break;
    }
    ApproachTargetOpacityAndUpdateScale();
}


/* Behavior handler for variants 0/1/2/6/9/10: the chasing Boo. */
void daTrs_c::UpdateBoo() {

    switch (this->mState) {
    case BOO_STATE_INACTIVE:
        UpdateInactive();
        break;
    case BOO_STATE_CHASE:
        UpdateChase();
        break;
    case BOO_STATE_BOUNCED_ON:
        UpdateBouncedOn();
        break;
    case BOO_STATE_DYING:
        UpdateDying();
        break;
    case BOO_STATE_NONLETHAL_HIT:
        UpdateNonlethalHit();
        break;
    case BOO_STATE_DEFEATED:
        UpdateDefeated();
        break;
    case BOO_STATE_EMERGE:
        UpdateEmerge();
        break;
    }
    ApproachTargetOpacityAndUpdateScale();
}

/* UpdateBoo's state 5, entered after the death spin. A variant 2 Boo with a
   talk player talks first, as N64 boo_act_4's Ghost Hunt Boo does: it counts
   the kill on its Big Boo, shows message 0xb5 at the fifth kill and 0xb4
   before that, and at five has the Big Boo spawn its star marker and plays
   the secret sound. Any other Boo is killed into the death table. Then a
   Boo carrying a cap (mCapId below 6) is put back at home with the cap. */
void daTrs_c::UpdateDefeated() {

    void *r4;
    u8 st;

    r4 = this->mTalkPlayer;
    if (r4 == 0 || this->mVariant != TRS_VARIANT_GHOST_HUNT) {
        KillAndTrackInDeathTable();
        PlayBank3SoundAt(NCS_SE_SCT_CHO_DOWN, &this->mCamSpacePos);
        if ((this->mCapId & TRS_CAP_ID_MASK) >= TRS_NO_CAP)
            return;
        
        {
            void *cap;
            this->mPos.x = this->mHomePos.x;
            this->mPos.y = this->mHomePos.y;
            this->mPos.z = this->mHomePos.z;
            this->mAreaId = this->mAreaIdx;
            this->mPrevAngle.x = this->mHomeAngleX;
            this->mPrevAngle.y = this->mHomeAngleY;
            this->mPrevAngle.z = this->mHomeAngleZ;
            /* Kept: mAngle = mPrevAngle and the three member copies
               each come out a word short of the ROM. */
            s16 *src = &this->mPrevAngle.x;
            this->mAngle.x = src[0];
            this->mAngle.y = src[1];
            this->mAngle.z = src[2];

            cap = RespawnIfHasCap();
            if (cap == 0)
                return;
            ((daTrs_c *)cap)->mTrsFlags &= ~TRS_FLAG_CARRYING;
        }
        return;
    }

    st = this->mSubState;
    switch (st) {
    case DEFEATED_STEP_START_TALK:
        if (((daPly_c *)r4)->StartTalk(*this, 1) == 0)
            return;
        this->mSubState++;
        return;

    case DEFEATED_STEP_MESSAGE:
    {
        void *found;
        this->mFoundActor = dActor_c::FindWithID(this->mBigBooID);
        found = this->mFoundActor;
        if (found != 0) {
            s32 *cnt = &((daTrs_c *)found)->mBooDefeatCount;
            *cnt = *cnt + 1;
        }
        found = this->mFoundActor;
        if (found != 0 && ((daTrs_c *)found)->mBooDefeatCount == TRS_BOOS_TO_DEFEAT) {
            ((daPly_c *)r4)->ShowMessage(*this, TRS_MSG_UPDATE_DEFEATED, &this->mPos, 0, TRS_SHOW_MESSAGE_LAST);
        } else {
            ((daPly_c *)r4)->ShowMessage(*this, TRS_MSG_UPDATE_DEFEATED_2, &this->mPos, 0, TRS_SHOW_MESSAGE_LAST);
        }
        this->mFoundActor = 0;
        this->mSubState++;
        PlayBank3SoundAt(NCS_SE_SCT_TEL_MESSAGE, &this->mCamSpacePos);
        return;
    }

    case DEFEATED_STEP_COUNT_KILL:
        if (gMsgBoxOpen != 0)
            return;
        PlayBank3SoundAt(NCS_SE_SCT_CHO_DOWN, &this->mCamSpacePos);
        if (this->mBigBooID != 0) {
            void *found;
            this->mFoundActor = dActor_c::FindWithID(this->mBigBooID);
            found = this->mFoundActor;
            if (found != 0 && ((daTrs_c *)found)->mBooDefeatCount == TRS_BOOS_TO_DEFEAT) {
                ((daTrs_c *)found)->SpawnStarMarker();
                this->mSoundCount++;
            }
        }
        this->mSubState++;
        return;

    case DEFEATED_STEP_SECRET_SOUND:
        if (this->mSoundCount != 0) {
            if (Sound::PlaySecretSound(this, (&this->mSoundCount)) == 0)
                return;
            this->MarkForDestruction();
            if ((this->mCapId & TRS_CAP_ID_MASK) >= TRS_NO_CAP)
                return;
            
        {
            void *cap2;
            this->mPos.x = this->mHomePos.x;
            this->mPos.y = this->mHomePos.y;
            this->mPos.z = this->mHomePos.z;
            this->mAreaId = this->mAreaIdx;
            this->mPrevAngle.x = this->mHomeAngleX;
            this->mPrevAngle.y = this->mHomeAngleY;
            this->mPrevAngle.z = this->mHomeAngleZ;
            s16 *src = &this->mPrevAngle.x;
            this->mAngle.x = src[0];
            this->mAngle.y = src[1];
            this->mAngle.z = src[2];

            cap2 = RespawnIfHasCap();
            if (cap2 == 0)
                return;
            ((daTrs_c *)cap2)->mTrsFlags &= ~TRS_FLAG_CARRYING;
        }
            return;
        }
        this->MarkForDestruction();
        if ((this->mCapId & TRS_CAP_ID_MASK) >= TRS_NO_CAP)
            return;
        
        {
            void *cap3;
            this->mPos.x = this->mHomePos.x;
            this->mPos.y = this->mHomePos.y;
            this->mPos.z = this->mHomePos.z;
            this->mAreaId = this->mAreaIdx;
            this->mPrevAngle.x = this->mHomeAngleX;
            this->mPrevAngle.y = this->mHomeAngleY;
            this->mPrevAngle.z = this->mHomeAngleZ;
            s16 *src = &this->mPrevAngle.x;
            this->mAngle.x = src[0];
            this->mAngle.y = src[1];
            this->mAngle.z = src[2];

            cap3 = RespawnIfHasCap();
            if (cap3 != 0) {
                ((daTrs_c *)cap3)->mTrsFlags &= ~TRS_FLAG_CARRYING;
            }
        }
        return;
    }
}

void daTrs_c::UpdateDying() {

    if (!UpdateDuringDeath())
        return;
    if (this->mDeathMode != 0) {
        KillAndTrackInDeathTable();
        PlayBank3SoundAt(NCS_SE_SCT_CHO_DOWN, &this->mCamSpacePos);
        if ((this->mCapId & TRS_CAP_ID_MASK) >= TRS_NO_CAP) return;
        this->mPos.x = this->mHomePos.x;
        this->mPos.y = this->mHomePos.y;
        this->mPos.z = this->mHomePos.z;
        this->mAreaId = this->mAreaIdx;
        this->mPrevAngle.x = this->mHomeAngleX;
        this->mPrevAngle.y = this->mHomeAngleY;
        this->mPrevAngle.z = this->mHomeAngleZ;
        /* Kept: mAngle = mPrevAngle and the three member copies
           each come out a word short of the ROM. */
        s16 *src = &this->mPrevAngle.x;
        this->mAngle.x = src[0];
        this->mAngle.y = src[1];
        this->mAngle.z = src[2];
        daTrs_c *r = (daTrs_c *)RespawnIfHasCap();
        if (r == 0) return;
        r->mTrsFlags &= ~TRS_FLAG_CARRYING;
    } else {
        this->mState = BOO_STATE_DEFEATED;
        this->mSubState = 0;
        {
            this->mdCcAcPos_c.flags |= DCC_DISABLED;
        }
        this->mTrsFlags &= ~TRS_FLAG_VISIBLE;
    }
}

void daTrs_c::UpdateBouncedOn() {

    if (UpdateAfterBouncedOn(TRS_BOUNCED_WOBBLE_SCALE))
        this->mState = BOO_STATE_CHASE;
}

/* Variant 8's state 1: UpdateChase, moving by ChaseMarioOnLeash. */
void daTrs_c::UpdateLeashedChase() {

    this->mBooFlags.hitByParam3Player = 0;
    if (this->mStateTimer == 0) {
        unsigned r0 = RandomIntInternal(&gActorRng.value);
        this->mSpeedJitter = ((r0 >> 16) & TRS_SPEED_JITTER_MASK) * TRS_SPEED_JITTER_STEP;
        r0 = RandomIntInternal(&gActorRng.value);
        {
            int x = (r0 >> 16) & TRS_SPEED_JITTER_MASK;
            this->mTurnJitter = FX_MUL(x, TRS_TURN_JITTER_SCALE);
        }
    }
    if (this->mChaseDelay == 0) {
        ChaseMarioOnLeash(-TRS_CHASE_DY_UNITS, (short)(this->mTurnJitter + TRS_TURN_RATE_BASE), FX32_CONST(0.75));
    }
    HandleAttackStatus();
}


void daTrs_c::UpdateChase() {

    this->mTrsFlags &= ~TRS_FLAG_HIT_BY_PARAM3_PLAYER;
    if (this->mStateTimer == 0) {
        u32 r0 = RandomIntInternal(&gActorRng.value);
        this->mSpeedJitter = ((r0 >> 16) & TRS_SPEED_JITTER_MASK) * TRS_SPEED_JITTER_STEP;
        u32 ri = RandomIntInternal(&gActorRng.value);
        int x = TRS_SPEED_JITTER_MASK & (ri >> 16);
        this->mTurnJitter = FX_MUL(x, TRS_TURN_JITTER_SCALE);
    }
    if (this->mChaseDelay == 0) {
        ChaseMario(-TRS_CHASE_DY_UNITS, (short)(this->mTurnJitter + TRS_TURN_RATE_BASE), TRS_LEASH_CHASE_SPEED_FACTOR);
    }
    HandleAttackStatus();
}

#undef M

void daTrs_c::UpdateNonlethalHit() {

    if (UpdateDuringNonlethalHit(TRS_HIT_WOBBLE_SCALE))
        this->mState = BOO_STATE_CHASE;
}

void daTrs_c::UpdateEmerge() {

    this->mBooFlags.hitByParam3Player = 0;
    if (this->mStateTimer >= TRS_UPDATE_EMERGE_STATE_TIMER_FRAMES_LIMIT) {
        this->mState = BOO_STATE_CHASE;
    } else {
        this->mSpeed.y = 0;
        this->mHorzSpeed = 0x7ccc; /* forward speed of an emerging Boo, about 7.8 */
        Oscillate(0);
    }
    HandleAttackStatus();
}

void daTrs_c::UpdateCarriedItemPos() {

    if (!this->mBooFlags.carrying)
        return;

    this->mCarriedPos = this->mPos;

    if (this->mCarriedID == TRS_ID_T_BASKET) {
        this->mCarriedPos.y += FX32_CONST(60);
        return;
    }
    this->mCarriedPos.y += FX32_CONST(10);
}

void daTrs_c::HandleAttackStatus() {

    int r4 = GetAttackStatus();
    if (ShouldBeStopped() != 0)
        this->mState = BOO_STATE_INACTIVE;
    if (r4 == -1) {
        this->mState = BOO_STATE_BOUNCED_ON;
        return;
    }
    if (r4 != 1) return;
    BeginDefeat();
}

/* Variant 8's state 0: stop and start chasing at once. */
void daTrs_c::UpdateLeashedInactive() {

    Stop();
    this->mState = BOO_STATE_CHASE;
    this->mClsnScale = FX32_CONST(1.0);
    this->mTargetOpacity = TRS_OPACITY_FULL;
}

void daTrs_c::UpdateInactive() {

    if (this->mDeathMode == TRS_DEATH_MODE_VENEER) this->mUnusedDeathWord = TRS_UNUSED_DEATH_WORD;
    Stop();
    FindParentBigBoo();
    if (ShouldBeActive() != 0) {
        if (this->mDeathMode != TRS_DEATH_MODE_VENEER) this->mState = BOO_STATE_EMERGE;
        else this->mState = BOO_STATE_CHASE;
    }
    this->mClsnScale = FX32_CONST(1.0);
    this->mTargetOpacity = TRS_OPACITY_FULL;
}

/* Resolve the trap (MERRYGOROUND) once into mCachedActorID, which
   IsTrapOccupied and AwardStarAndArmTrap read. */
void daTrs_c::FindTrap(unsigned int id) {

    void* r = (void*)this->mCachedActorID;
    if (r != 0) return;
    void *a = dActor_c::FindWithActorID(id, 0);
    this->mFoundActor = (dActor_c *)a;
    a = this->mFoundActor;
    if (a != 0) {
        this->mCachedActorID = ((dActor_c *)a)->uniqueID;
    }
}

void daTrs_c::FindParentBigBoo() {

    unsigned int id;
    dActor_c *a;
    if (this->mBigBooID != 0) return;
    id = TRS_ID_BOSS_TERESA;
    a = 0;
    for (;;) {
        a = dActor_c::FindWithActorID(id, a);
        if (a == 0) return;
        unsigned char t = ((daTrs_c *)a)->mVariant;
        if (t == TRS_VARIANT_BIG_BALCONY) break;
        if (t == TRS_VARIANT_BIG_MERRY_GO_ROUND) break;
    }
    this->mBigBooID = a->uniqueID;
}

/* ChaseMario on the mLeashDist leash. Past the leash, head home. With the
   player inside the leash, turn to the player. Otherwise wander, picking a
   new heading every 90..153 frames. */
void daTrs_c::ChaseMarioOnLeash(int unused, s16 a2, int a3) {
    if (VanishOrAppear() != 0) {
        if (Vec3_HorzDist(&this->mPos, &this->mHomePos) >= this->mLeashDist) {
            this->mTargetAngleY = Vec3_HorzAngle(&this->mPos, &this->mHomePos);
            this->mStateTimer = 0;
        } else if (Vec3_HorzDist(&this->mHomePos, &this->mClosestPlayer->mPos) < this->mLeashDist) {
            this->mTargetAngleY = this->mAngleToPlayer;
            this->mStateTimer = 0;
        } else {
            unsigned rnd = (unsigned)RandomIntInternal(&gActorRng.value) >> 16 & TRS_LEASH_TURN_JITTER_MASK;
            if (this->mStateTimer >= rnd + TRS_LEASH_TURN_MIN_FRAMES) {
                int rnd2 = (int)((unsigned)RandomIntInternal(&gActorRng.value) >> 16 & TRS_LEASH_TURN_RANGE_MASK) -
                           DEG(45);
                this->mTargetAngleY = this->mPrevAngle.y + rnd2;
                this->mStateTimer = 0;
            }
        }

        ApproachLinear(this->mPrevAngle.y, this->mTargetAngleY, a2);
        this->mSpeed.y = 0;
        SetVelFromPlayerVel(FX32_CONST(10) - this->mSpeedJitter, a3);

        if (this->mHorzSpeed != 0) {
            Oscillate(0);
        } else {
            EmptyOscillateStep();
        }
    } else {
        this->mHorzSpeed = 0;
        this->mSpeed.y = 0;
        EmptyOscillateStep();
    }
}

void daTrs_c::ChaseMario(int a1, short a2, int a3) {

    int thresh;
    short angle;

    if (VanishOrAppear() != 0) {
        if (this->mBooFlags.mirrored) {
        } else {
            if (this->mAttackTimer != 0) {
                this->mAttackTimer--;
            }
        }
        if (this->mNextRelocateTimer != 0) {
            this->mNextRelocateTimer--;
        }

        {
            unsigned char st = this->mVariant;
            if (st == TRS_VARIANT_BIG_KEY || st == TRS_VARIANT_PLAIN_BOO)
                thresh = 0x7fffffff; /* never gives up the chase */
            else
                thresh = FX32_CONST(1500);
        }

        if (gCurrentSublevel == SUBLEVEL_MAIN_GARDEN &&
            Vec3_HorzDist(&this->mHomePos, &this->mClosestPlayer->mPos) > thresh) {
            angle = Vec3_HorzAngle(&this->mPos, &this->mHomePos);
        } else {
            if (Vec3_HorzDist(&this->mPos, &this->mClosestPlayer->mPos) <= thresh)
                angle = this->mAngleToPlayer;
            else
                angle = Vec3_HorzAngle(&this->mPos, &this->mHomePos);
        }

        ApproachLinear(this->mPrevAngle.y, angle, a2);
        this->mSpeed.y = 0;

        {
            daPly_c *p = this->mClosestPlayer;
            if (p->mIsAirborne == 0) {
                int myY = this->mPos.y;
                int otherY = p->mPos.y;
                int dy = myY - otherY;
                if ((a1 << 0xc) < dy && dy < FX32_CONST(500) && (this->mHomePos.y - myY) < FX32_CONST(250)) {
                    this->mSpeed.y = this->DeadbandStep(myY, otherY, FX32_CONST(10), FX32_CONST(2));
                }
            }
        }

        SetVelFromPlayerVel(FX32_CONST(10) - this->mSpeedJitter, a3);
        if (this->mHorzSpeed != 0) {
            Oscillate(0);
            return;
        }
        EmptyOscillateStep();
        return;
    }

    this->mHorzSpeed = 0;
    this->mSpeed.y = 0;
    EmptyOscillateStep();
}

void daTrs_c::SetVelFromPlayerVel(int a, int b) {

    int h = b >> 1;
    int pv = this->mClosestPlayer->mHorzSpeed;
    int m = FX_MUL(a, h);
    if (pv < m) {
        this->mHorzSpeed = m;
        return;
    }
    this->mHorzSpeed = FX_MUL(pv, h);
}

int daTrs_c::DeadbandStep(int a1, int a2, int a3, int a4) {
    int diff = a1 - a2;
    if (diff > 0) {
        if (diff < a3) return 0;
        return -a4;
    } else {
        a3 = -a3;
        if (diff > a3) return 0;
        return a4;
    }
}

static inline int IsPlayerActor(dActor_c *actor) {
    return actor->actorID == TRS_ID_PLAYER;
}

int daTrs_c::GetAttackStatus() {

    dActor_c *actor;
    daPly_c *player;
    u32 id;
    Vector3 v1, v2;

    id = this->mdCcAcPos_c.otherOwner;
    if (id != 0) {
        if (this->mdCcAcPos_c.hitFlags & TRS_HIT_MASK) {
            void *found;

            this->mdCcAcPos_c.flags |= DCC_DISABLED;
            found = (void *)dActor_c::FindWithID(this->mdCcAcPos_c.otherOwner);
            if (found) {
                this->mTalkPlayer = (daPly_c *)found;

                {
                    if (IsPlayerActor((dActor_c *)found)) {
                        if (((dActor_c *)found)->param1 == PLAYER_CHAR_YOSHI) {
                            this->mTrsFlags |= TRS_FLAG_HIT_BY_PARAM3_PLAYER;
                        }
                    }
                }
            }
            return 1;
        }

        actor = dActor_c::FindWithID(id);
        if (actor != 0) {
            if (this->mdCcAcPos_c.hitFlags & DCC_PLAYER) {
                player = static_cast<daPly_c *>(actor);
                if (player->mIsVanish != 0)
                    return 0;

                if (player->mIsMetal != 0) {
                    this->mdCcAcPos_c.flags |= DCC_DISABLED;
                    this->mTalkPlayer =
                        (daPly_c *)dActor_c::FindWithID(this->mdCcAcPos_c.otherOwner);
                    return 1;
                }

                if (this->JumpedOnByPlayer(this->mdCcAcPos_c, *player) != 0) {
                    player->Bounce(FX32_CONST(40));
                    PlayBank3SoundAt(NCS_SE_SCT_TEL_CRASH, &this->mCamSpacePos);
                    return -1;
                }

                {
                    if (IsActorID(this, TRS_ID_BOSS_TERESA)) {
                        if (player->mIsAirborne != 0) {
                            player->Bounce(FX32_CONST(40));
                            PlayBank3SoundAt(NCS_SE_SCT_TEL_CRASH, &this->mCamSpacePos);
                            return -1;
                        }

                        v1 = this->mPos;
                        player->Hurt(v1, this->mHurtDamage, FX32_CONST(12), 1, 0, 1);
                        PlayBank3SoundAt(NCS_SE_SCT_TEL_CRASH, &this->mCamSpacePos);
                        return -1;
                    }
                }

                if ((this->mdCcAcPos_c.hitFlags & DCC_MEGA_CHARACTER) != 0 &&
                    (this->mVariant < TRS_VARIANT_GHOST_HUNT || this->mVariant >= TRS_VARIANT_COIN || this->mVariant <= TRS_VARIANT_PLAIN_BOO)) {
                    daPly_c *found2;
                    Vector3_16 spin;

                    this->mdCcAcPos_c.flags |= DCC_DISABLED;
                    found2 = (daPly_c *)dActor_c::FindWithID(this->mdCcAcPos_c.otherOwner);
                    if (found2) {
                        this->mTalkPlayer =
                            (daPly_c *)dActor_c::FindWithID(this->mdCcAcPos_c.otherOwner);

                        spin.x = -FX32_CONST(2);
                        spin.y = 0;
                        spin.z = 0;
                        KillByInvincibleChar(spin, *found2, 0);

                        this->mAngle.y += DEG(180);
                        return 1;
                    }
                } else {
                    v2 = this->mPos;
                    player->Hurt(v2, this->mHurtDamage, FX32_CONST(12), 1, 0, 1);
                    PlayBank3SoundAt(NCS_SE_SCT_TEL_CRASH, &this->mCamSpacePos);
                    return -1;
                }
            }
        }
    }
    return 0;
}

int daTrs_c::UpdateDuringDeath() {

    Vector3 v, w;

    if (this->mStateTimer == 0) {
        this->mHorzSpeed = FX32_CONST(40);
        this->mPrevAngle.y = this->mClosestPlayer->mAngle.y;
        this->mChildDeaths = 1;
        this->mBooFlags.followHeading = 0;
    } else {
        if (this->mStateTimer == TRS_FADE_START_FRAME)
            this->mTargetOpacity = TRS_MIN_VISIBLE_OPACITY;

        if (this->mStateTimer > TRS_FLY_AWAY_MAX_FRAMES || this->mWithMeshClsn.IsOnWall() != 0) {
            if (this->mVariant == TRS_VARIANT_BIG_KEY) {
                int x = this->mPos.x;
                v.x = x;
                v.y = this->mPos.y;
                v.z = this->mPos.z;
                if (this->mBooFlags.mirrored)
                    v.x = x * (u32)-1;
                w = v;
                this->PoofDustAt(w);
            } else {
                PoofDust();
            }

            this->mChildDeaths = TRS_CHILD_DEATH_VANISHED;

            if (this->mVariant != 0 && this->mBigBooID != 0) {
                this->mFoundActor = dActor_c::FindWithID(this->mBigBooID);
                if (this->mFoundActor != 0) {
                    if (this->mVariant != TRS_VARIANT_GHOST_HUNT) {
                        ((daTrs_c *)this->mFoundActor)->mBooDefeatCount += 1;
                    }
                    ((daTrs_c *)this->mFoundActor)->SpawnStarMarker();
                }
                this->mFoundActor = 0;
            }
            return 1;
        }
    }

    this->mSpeed.y = FX32_CONST(5);
    this->mAngle.z += DEG(11.25);
    this->mAngle.y += DEG(11.25);
    return 0;
}

int daTrs_c::UpdateDuringNonlethalHit(int speed) {
    u16 t;

    Stop();
    if (mStateTimer == 0)
        SetMoveYawForDuringHit(1);
    t = mStateTimer;
    if (t < TRS_HIT_SPIN_FRAMES) {
        MoveDuringHit(1, ((speed * sBooHitRotations.angles[t]) << 12) / TRS_HIT_ROTATION_SCALE);
    } else if (t < TRS_HIT_SHAKE_END_FRAME) {
        ShakeAfterHit();
    } else {
        mdCcAcPos_c.flags &= ~DCC_DISABLED;
        ResetAfterHit();
        mState = BOO_STATE_CHASE;
        return 1;
    }
    return 0;
}

int daTrs_c::UpdateAfterBouncedOn(int arg) {
    unsigned int t;

    Stop();
    if (mStateTimer == 0)
        SetMoveYawForDuringHit(0);
    t = mStateTimer;
    if (t < TRS_HIT_SPIN_FRAMES) {
        MoveDuringHit(0, ((arg * sBooHitRotations.angles[t]) << 12) / TRS_HIT_ROTATION_SCALE);
    } else {
        mdCcAcPos_c.flags &= ~DCC_DISABLED;
        ResetAfterHit();
        mState = BOO_STATE_CHASE;
        return 1;
    }
    return 0;
}

void daTrs_c::ResetAfterHit() {

    this->mPrevAngle.y = this->mPreKnockbackAngleY;
    this->mBooFlags.followHeading = 1;
}

void daTrs_c::ShakeAfterHit() {
    mAngle.y += (FX_CosIdx((u16)(s16)((mStateTimer - TRS_HIT_SHAKE_START_FRAME) << 13) >> 4) << 10) / 0x1000;
}

void daTrs_c::MoveDuringHit(int cond, int val) {
    s16 ang = (mStateTimer + 1) << 11;

    mHorzSpeed = val;
    mSpeed.y = FX_CosIdx((u16)ang >> 4);
    mPrevAngle.y = mKnockbackAngleY;
    if (cond == 0)
        return;

    mAngle.y += sBooHitRotations.angles[mStateTimer];
    mAngle.z += sBooHitRotations.angles[mStateTimer];
}

void daTrs_c::SetMoveYawForDuringHit(int cond) {
    mdCcAcPos_c.flags |= DCC_DISABLED;
    mBooFlags.followHeading = 0;
    mPreKnockbackAngleY = mPrevAngle.y;
    if (cond != 0) {
        mKnockbackAngleY = mClosestPlayer->mAngle.y;
        return;
    }
    s16 base = mPrevAngle.y;
    if (FX_CosIdx((u16)(s16)(base - mAngleToPlayer) >> 4) < 0)
        mKnockbackAngleY = base;
    else
        mKnockbackAngleY = base + DEG(180);
}

int daTrs_c::VanishOrAppear() {

    int r6 = GetSubtraction(this->mAngleToPlayer, this->mPrevAngle.y);
    int r0 = GetSubtraction(this->mPrevAngle.y, this->mClosestPlayer->mAngle.y);
    int ret = 0;
    this->mSpeed.y = 0;
    if (r6 > TRS_STARED_AT_MAX_BEARING || r0 < TRS_STARED_AT_MIN_FACING) {
        if (this->mOpacity == TRS_OPACITY_FADED) {
            this->mTargetOpacity = TRS_OPACITY_FULL;
            if (this->mVariant != TRS_VARIANT_BIG_KEY)
                PlayBank3SoundAt(NCS_SE_SCT_TEL_MESSAGE, &this->mCamSpacePos);
            this->mChaseDelay = TRS_VANISH_OR_APPEAR_CHASE_DELAY_FRAMES;
        }
        if (this->mOpacity > TRS_OPACITY_PARTIAL)
            ret = 1;
    } else {
        if (this->mOpacity == TRS_OPACITY_FULL)
            this->mTargetOpacity = TRS_OPACITY_FADED;
    }
    return ret;
}

void daTrs_c::EmptyOscillateStep() {

}

void daTrs_c::Oscillate(int force) {

    if (mOpacity != TRS_OPACITY_FULL && force == 0)
        return;
    mScale.x = mClsnScale + (FX_SinIdx(mWobblePhase >> 4) << 3) / TRS_WOBBLE_DENOM;
    mScale.y = mClsnScale + -(FX_SinIdx(mWobblePhase >> 4) << 3) / TRS_WOBBLE_DENOM;
    mScale.z = mScale.x;
    EmptyOscillateStep();
    mdCcAcPos_c.radius = mClsnRadius * mScale.x;
    mdCcAcPos_c.height = mClsnHeight * mScale.y;
}

void daTrs_c::ApproachTargetOpacityAndUpdateScale() {

    u8 cur = this->mOpacity;
    u8 tgt = this->mTargetOpacity;
    int v;
    if (tgt != cur) {
        if (tgt > cur) {
            if (cur + TRS_OPACITY_STEP >= tgt) {
                this->mOpacity = tgt;
            } else {
                this->mOpacity += TRS_OPACITY_STEP;
            }
        } else {
            if (cur - TRS_OPACITY_STEP > tgt) {
                this->mOpacity -= TRS_OPACITY_STEP;
            } else {
                this->mOpacity = tgt;
            }
        }
    }
    if (this->mOpacity == TRS_OPACITY_FULL) {
        this->mAnmModel.SetPolygonID(1);
    } else if (this->mBooFlags.mirrored) {
        this->mAnmModel.SetPolygonID(TRS_POLYGON_ID_MIRRORED);
    } else {
        this->mAnmModel.SetPolygonID(TRS_POLYGON_ID_TRANSLUCENT);
    }
    v = this->mClsnScale * TRS_FADE_SCALE_BASE / TRS_FADE_SCALE_DENOM
        + this->mClsnScale * (this->mOpacity * 2) / TRS_FADE_SCALE_OPACITY_DENOM;
    this->mScale.x = v;
    this->mScale.y = v;
    this->mScale.z = v;
    this->mdCcAcPos_c.radius = this->mClsnRadius * v;
    this->mdCcAcPos_c.height = this->mClsnHeight * v;
}

/* Behavior handler for variant 7: spawns three TERESA (param 0xfff6, random
   yaw) at fixed offsets and removes itself; below 15 stars it only removes
   itself. */
void daTrs_c::SpawnCourtyardBooTriplet() {

    Vector3 pos;
    Vector3 spawnPos;
    Vector3_16 rot;
    int i;

    static Vector3 sCourtyardBooTripletPositions[3] = {
        Vector3(0, FX32_CONST(50), 0),
        Vector3(FX32_CONST(210), FX32_CONST(110), FX32_CONST(210)),
        Vector3(-FX32_CONST(210), FX32_CONST(70), -FX32_CONST(210)),
    };

    if (NumStars() < TRS_STARS_REQUIRED) {
        this->MarkForDestruction();
        return;
    }

    for (i = 0; i < TRS_NUM_COURTYARD_BOO_TRIPLET_POSITIONS; i++) {
        Vec3_Add(&spawnPos, &this->mPos, &sCourtyardBooTripletPositions[i]);
        pos = spawnPos;
        rot.x = this->mPrevAngle.x;
        rot.y = this->mPrevAngle.y;
        rot.z = this->mPrevAngle.z;
        rot.y = (u32)RandomIntInternal(&gActorRng.value) >> 16;
        dActor_c::Spawn(TRS_ID_TERESA, TRS_SPAWN_HIGH_BITS | TRS_VARIANT_COIN, pos, &rot, this->mAreaIdx, -1);
    }
    this->MarkForDestruction();
}

static inline int IsInYoshiMouth(dActor_c *actor) {
    return (actor->mFlags & MFLAG_YOSHI_MOUTH_B) != 0;
}

int daTrs_c::ShouldBeActive() {

    int r4;
    int v;
    if (IsActorID(this, TRS_ID_BOSS_TERESA) && this->mVariant != TRS_VARIANT_BIG_KEY) {
        r4 = FX32_CONST(742);
    } else {
        v = this->mVariant;
        if (v == TRS_VARIANT_PLAIN_BOO) r4 = TRS_ALWAYS_NEAR_DIST;
        else r4 = FX32_CONST(1500);
    }
    v = this->mVariant;
    if (v == TRS_VARIANT_BIG_MERRY_GO_ROUND || v == 1) {
        if (IsTrapOccupied() != 0)
            return 1;
        return 0;
    }
    if (ShouldBeStopped() == 0) {
        if (this->mDistToPlayer < r4) return 1;
    }
    return 0;
}

int daTrs_c::ShouldBeStopped() {

    unsigned char v = this->mVariant;
    if (v == TRS_VARIANT_BIG_MERRY_GO_ROUND || v == 1) {
        return IsTrapOccupied() == 0;
    }
    return 0;
}

void daTrs_c::Stop() {

    this->mHorzSpeed = 0;
    this->mSpeed.y = 0;
    this->mVertAccel = 0;
    this->mChaseDelay = TRS_STOP_CHASE_DELAY_FRAMES;
}

int daTBasket_c::CleanupResources()
{
    gTBasketModelFile.Release();
    return 1;
}

int daTrs_c::CleanupResources()
{
    int b;
    int *cnt;

    if (mSpawnedActorID != 0) {
        mFoundActor = dActor_c::FindWithID(mSpawnedActorID);
        if (mFoundActor != 0)
            mFoundActor->MarkForDestruction();
        mFoundActor = 0;
    }
    if (mSpawnerID != 0) {
        mFoundActor = dActor_c::FindWithID(mSpawnerID);
        if (mFoundActor != 0) {
            cnt = &((daTrs_c *)mFoundActor)->mChildDeaths;
            (*cnt)++;
        }
        mFoundActor = 0;
    }
    if (mCarriedID == TRS_ID_BLUE_COIN)
        UnloadBlueCoinModel();
    else if (mCarriedID == TRS_ID_T_BASKET)
        gTBasketModelFile.Release();

    b = (actorID == TRS_ID_TERESA);
    if (b != 0) {
        gTeresaModelFile.Release();
        gTeresaWaitAnimationFile.Release();
    } else {
        gBossTeresaModelFile.Release();
        gBossTeresaWaitAnimationFile.Release();
        if (mVariant == TRS_VARIANT_BIG_KEY) {
            UnloadKeyModels(TRS_NUM_KEY_MODELS);
            gBossTeresaFireAnimationFile.Release();
            gBossTeresaFireStAnimationFile.Release();
        }
    }
    UnloadCapModel();
    return 1;
}

void daTrs_c::OnPendingDestroy()
{
}

int daTrs_c::Render()
{
    if (IsInYoshiMouth(this))
        return 1;

    {
        if (!mBooFlags.visible)
            return 1;
        if (mBooFlags.carrying) {
            mCarriedModel.Render(&mCarriedScale);
        }
        RenderCapModel(0);
    }

    if (mOpacity < TRS_MIN_VISIBLE_OPACITY)
        return 1;

    {
        unsigned char st = mVariant;
        if (st >= TRS_VARIANT_BIG_GHOST_HUNT && st != TRS_VARIANT_BIG_KEY)
            mAnmModel.HideMaterial(0, TRS_BIG_BOO_HIDDEN_MATERIAL);
    }

    if (mDeathState != ENEMY_DEATH_INVINCIBLE_CHAR &&
        (mState == BOO_STATE_DYING ||
         mState == BOO_STATE_DYING ||
         mState == BOO_STATE_DYING ||
         mState == BOO_STATE_DYING)) {
        mAnmModel.dExtSimpleModel_c::Render(&mScale);
    } else {
        mAnmModel.Render(&mScale);
    }

    return 1;
}

int daTBasket_c::Render()
{
    mModel.Render(0);
    return 1;
}

int daTrs_c::Behavior()
{
    Vector3 pv;
    Vector3 v1;
    Vector3 v2;
    Vector3 ve;
    int t;
    void *p;
    char *q;
    Vector3_16 *prev;
    s32 *p19c;
    u8 *bp;
    s32 y;
    s32 w;
    s32 z;
    s32 x;
    int d1;

    MakeVanishLuigiWorkByPtr(&mdCcAcPos_c);
    if (mSpawnedActorID != 0) {
        mFoundActor = dActor_c::FindWithID(mSpawnedActorID);
        q = (char *)mFoundActor;
        if (q != 0) {
            ((dActor_c *)q)->mPos.x = mPos.x;
            ((dActor_c *)q)->mPos.y = mPos.y;
            ((dActor_c *)q)->mPos.z = mPos.z;
        }
        mFoundActor = 0;
    }
    if (GetCapState() == 0)
        return 1;

    t = UpdateKillByInvincibleChar(mWithMeshClsn, mAnmModel, 0);
    if (t != 0) {
        if (t == TRS_KILLED_BY_INVINCIBLE_CHAR) {
            PoofDust();
            if (mDeathMode != 0) {
                KillAndTrackInDeathTable();
                PlayBank3SoundAt(NCS_SE_SCT_CHO_DOWN, &mCamSpacePos);
                if ((mCapId & TRS_CAP_ID_MASK) < TRS_NO_CAP) {
                    mPos.x = mHomePos.x;
                    mPos.y = mHomePos.y;
                    mPos.z = mHomePos.z;
                    mAreaId = mAreaIdx;
                    mPrevAngle.x = mHomeAngleX;
                    mPrevAngle.y = mHomeAngleY;
                    mPrevAngle.z = mHomeAngleZ;
                    {
                        s16(*ap)[3] = (s16(*)[3]) & this->mPrevAngle.x;
                        mAngle.x = (*ap)[0];
                        mAngle.y = (*ap)[1];
                        mAngle.z = (*ap)[2];
                    }
                    p = RespawnIfHasCap();
                    if (p != 0) {
                        ((daTrs_c *)p)->mTrsFlags &= ~TRS_FLAG_CARRYING;
                    }
                }
            } else {
                mState = BOO_STATE_DEFEATED;
                mSubState = 0;
                this->mdCcAcPos_c.flags = this->mdCcAcPos_c.flags | DCC_DISABLED;
                this->mTrsFlags &= ~TRS_FLAG_VISIBLE;
            }
        }
        return 1;
    }

    mAreaId = -1;
    if (mSoundCount == 0) {
        /* Area-reset: when the home area is not showing or the leave test
           (daTrs_c::IsPlayerBeyondLimit) passes, an undefeated Boo goes back to its home. */
        if ((IsAreaShowing(mAreaIdx) == 0) || (IsPlayerBeyondLimit() != 0)) {
            if (mBooFlags.defeated == 0) {
                prev = &mPrevAngle;
                mPos.x = mHomePos.x;
                mPos.y = mHomePos.y;
                mPos.z = mHomePos.z;
                mPrevAngle.x = mHomeAngleX;
                mPrevAngle.y = mHomeAngleY;
                mPrevAngle.z = mHomeAngleZ;
                mAngle.x = prev->x;
                mAngle.y = prev->y;
                mAngle.z = prev->z;
                mTrsFlags |= TRS_FLAG_CAN_APPEAR;
                mState = 0;
                mHorzSpeed = 0;
                mVertAccel = 0;
                mSpeed.y = 0;
                mSubState = 0;
                mAreaId = mAreaIdx;
            }
            return 1;
        }
    }
    RefreshCapOwnership();
    t = UpdateYoshiEat(mWithMeshClsn);
    if (t != 0) {
        if (t == 1) {
            ve = mCapPos;
            if (GetCapEatenOffIt(ve) != 0)
                return 1;
        }
        mVertAccel = -FX32_CONST(2);
        UpdateCarriedItemPos();
        if (mEatenByYoshi != 0 && mSpitOutTimer == 0) {
            mEatenByYoshi = 0;
            mSpitOutTimer = 0;
            mVertAccel = 0;
            mSpeed.y = 0;
        } else {
            if (IsInYoshiMouth(this)) {
                u8 st = mTalkStep;
                daPly_c *pl = mEatingPlayer;
                switch (st) {
                case 0:
                    if (pl->ShowMessage(*this, TRS_MSG_BEHAVIOR, 0, 0, TRS_SHOW_MESSAGE_LAST) != 0) {
                        bp = &this->mTalkStep;
                        *bp = (*bp) + 1;
                        PlayBank3SoundAt(NCS_SE_SCT_TEL_MESSAGE, &mCamSpacePos);
                    }
                    break;
                case 1:
                    if (pl->GetTalkState() == PLAYER_TALK_NONE) {
                        pl->DropActor();
                        bp = &this->mTalkStep;
                        *bp = (*bp) + 1;
                    }
                    break;
                }
            }
            UpdateModelAndShadow();
            mdCcAcPos_c.Clear();
            return 1;
        }
    }
    mTalkStep = 0;

    {
        mClosestPlayer = ClosestPlayer();
        daPly_c *plr = mClosestPlayer;
        if (plr != 0) {
            s32 *pp = &plr->mPos.x;
            pv.x = pp[0];
            pv.y = pp[1];
            pv.z = pp[2];
            mAngleToPlayer = Vec3_HorzAngle(&mPos, &pv);
            mDistToPlayer = Vec3_HorzDist(&mPos, &pv);
        } else {
            this->mAngleToPlayer = mAngle.y;
            mDistToPlayer = FX32_CONST(10000);
        }
    }
    mPrevState = mState;
    switch (mVariant) {
    case 0:
    case 1:
    case TRS_VARIANT_GHOST_HUNT:
        UpdateBoo();
        break;
    case TRS_VARIANT_CHILD_SPAWNER:
        UpdateChildSpawner();
        break;
    case TRS_VARIANT_STAR_GATED_PATH:
        UpdateStarGatedPathBoo();
        break;
    case TRS_VARIANT_CAGE:
        UpdateCageBoo();
        break;
    case TRS_VARIANT_COIN:
    case TRS_VARIANT_RED_COIN:
        UpdateBoo();
        break;
    case TRS_VARIANT_COURTYARD_TRIPLET:
        SpawnCourtyardBooTriplet();
        break;
    case TRS_VARIANT_BIG_GHOST_HUNT:
    case TRS_VARIANT_BIG_MERRY_GO_ROUND:
    case TRS_VARIANT_BIG_BALCONY:
        UpdateBigBoo();
        break;
    case TRS_VARIANT_BIG_KEY:
        UpdateKeyBigBoo();
        break;
    case TRS_VARIANT_LEASHED:
        UpdateLeashedBoo();
        break;
    case TRS_VARIANT_PLAIN_BOO:
        UpdateBoo();
        break;
    case TRS_VARIANT_SCRIPTED_PATH:
        UpdateScriptedPathBoo();
    }

    if (mBooFlags.followHeading != 0)
        mAngle.y = mPrevAngle.y;
    mStateTimer += 1;
    DecIfAbove0_Short(&mChaseDelay);
    if (mPrevState != mState)
        mStateTimer = 0;
    if (mVariant != TRS_VARIANT_CHILD_SPAWNER) {
        UpdatePos(&mdCcAcPos_c);
        UpdateCarriedItemPos();
        if ((mBooFlags.limitZ != 0) && (mPos.z < -FX32_CONST(300)))
            mPos.z = -FX32_CONST(300);
        dBgCh_Gnd rc1;
        y = mPos.y;
        z = mPos.z;
        w = y + FX32_CONST(50);
        x = mPos.x;
        v1.x = x;
        v1.y = w;
        v1.z = z;
        rc1.SetObjAndPos(v1, this);
        if (rc1.DetectClsn() != 0) {
            s32 ground = rc1.clsnY + FX32_CONST(2);
            if (mPos.y < ground)
                mPos.y = ground;
        }
        if ((mVariant != TRS_VARIANT_STAR_GATED_PATH) && (mVariant != TRS_VARIANT_SCRIPTED_PATH)) {
            dBgCh_Gnd rc2;
            y = mPos.y;
            z = mPos.z;
            w = y + FX32_CONST(50);
            x = mPos.x;
            v2.x = x;
            v2.y = w;
            v2.z = z;
            rc2.SetObjAndPos(v2, this);
            d1 = (actorID == TRS_ID_TERESA);
            if (d1 != 0 && mVariant < TRS_VARIANT_LEASHED && mBooFlags.groundSeen != 0) {
                if ((rc2.DetectClsn() == 0) || ((mPos.y - rc2.clsnY) > FX32_CONST(300))) {
                    mPos = mLastGroundPos;
                } else {
                    mLastGroundPos = mPos;
                }
            } else {
                if ((rc2.DetectClsn() != 0) && ((mPos.y - rc2.clsnY) < FX32_CONST(300))) {
                    mTrsFlags |= TRS_FLAG_GROUND_SEEN;
                    mLastGroundPos = mPos;
                }
            }
            UpdateWMClsn(mWithMeshClsn, 0);
        }
    }
    if ((((mState != BOO_STATE_DYING) && (mState != BOO_STATE_DYING)) && (mState != BOO_STATE_DYING)) && (mState != BOO_STATE_DYING))
        mAnmModel.Advance();
    UpdateModelAndShadow();
    mdCcAcPos_c.Clear();
    if (mOpacity == TRS_OPACITY_FULL) {
        mdCcAcPos_c.SetPosRelativeToActor(mClsnOff);
        mdCcAcPos_c.Update();
    }
    return 1;
}


int daTBasket_c::Behavior()
{
    int onGround = 0;
    int secretDone = 1;

    if (mMuteSecretSound == 0)
        secretDone = Sound::PlaySecretSound(this, &mSoundTimer);

    if (mWithMeshClsn.JustHitGround()) {
        int vertSpeed = mSpeed.y;
        mSpeed.y = (-vertSpeed) >> 1;
        LandingDust(false);
    } else if (mWithMeshClsn.IsOnGround()) {
        onGround = 1;
        if (secretDone != 0 || mSoundTimer > TRS_BEHAVIOR_SOUND_TIMER_FRAMES_LIMIT) {
            unsigned int id = mdCcAc_c.otherOwner;
            if (id != 0) {
                dActor_c *touched = dActor_c::FindWithID(id);
                if (touched != 0) {
                    if ((mdCcAc_c.hitFlags & DCC_PLAYER) != 0)
                        ((daPly_c *)touched)->JumpIntoBooCage(mPos);
                }
            }
        }
    }

    if (onGround == 0) {
        int z = mPos.z;
        int y = mPos.y;
        int x = mPos.x;
        unsigned int pid = mParticleID;
        mParticleID = Particle::System::New(pid, kPtclBooCageFall, x, y + FX32_CONST(100), z, 0, 0);
    }

    UpdatePos(0);
    UpdateWMClsn(mWithMeshClsn, 0);
    UpdateBasketShadow();
    mdCcAc_c.Clear();
    mdCcAc_c.Update();
    return 1;
}

/* InitResources drops param1's cap nibble with a read through this
   accessor. A plain `param1 &= 0xfff` lets mwccarm CSE the field address
   (addlt r2,r4,#8 + [r2], 0x9a4 of 0x9a0); the cartridge stores to
   [r4,#8] directly. */
inline u32 daTrs_c::GetParam1() const {
    return param1;
}

int daTrs_c::InitResources()
{
    int cond;
    int zBias;
    dActor_c *spawned;
    daPly_c *pp;

    mTrsFlags = 0;
    mSpawnedActorID = 0;
    cond = 0;
    if (actorID == TRS_ID_BOSS_TERESA) cond = 1;
    if (cond) {
        mVariant = (param1 & TRS_VARIANT_PARAM_MASK) + TRS_VARIANT_BIG_GHOST_HUNT;
        if (mVariant == TRS_VARIANT_BIG_KEY) {
            LoadKeyModels(TRS_NUM_KEY_MODELS);
            dExtFrameCtrl_c::LoadFile(gBossTeresaFireAnimationFile);
            dExtFrameCtrl_c::LoadFile(gBossTeresaFireStAnimationFile);
        } else if (mVariant == TRS_VARIANT_BIG_GHOST_HUNT) {
            mFoundActor = dActor_c::Spawn(TRS_ID_ICON_TERESA, param1, mPos, 0, mAreaIdx, -1);
            if (mFoundActor != 0) {
                mSpawnedActorID = mFoundActor->uniqueID;
            }
            mFoundActor = 0;
        }
        dExtFrameCtrl_c::LoadFile(gBossTeresaWaitAnimationFile);
        mAnmModel.SetFile(dExtSimpleModel_c::LoadFile(gBossTeresaModelFile), 1, 1);
        mAnmModel.SetAnim((BCA_File *)gBossTeresaWaitAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
        mHitPoints = TRS_MAX_HIT_POINTS;
        mClsnRadius = 0xc8; /* collision radius, units */
        mClsnHeight = 0x104; /* collision height, units */
        mClsnZBias = -0x14000; /* collision depth offset */
        zBias = mClsnZBias;
        mClsnOff.x = 0;
        mClsnOff.y = 0;
        mClsnOff.z = zBias;
        mdCcAcPos_c.Init(this, mClsnOff, mClsnRadius << 0xc, mClsnHeight << 0xc, DCC_ENEMY, TRS_HIT_MASK);
        if (mVariant != TRS_VARIANT_BIG_KEY) {
            mWithMeshClsn.Init(this, FX32_CONST(220), FX32_CONST(220), 0, 0);
        } else {
            mWithMeshClsn.Init(this, FX32_CONST(200), FX32_CONST(180), 0, 0);
        }
    } else {
        mVariant = param1 & TRS_VARIANT_PARAM_MASK;
        dExtFrameCtrl_c::LoadFile(gTeresaWaitAnimationFile);
        mAnmModel.SetFile(dExtSimpleModel_c::LoadFile(gTeresaModelFile), 1, TRS_TERESA_POLYGON_ID);
        mAnmModel.SetAnim((BCA_File *)gTeresaWaitAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
        mHitPoints = 1;
        if (mVariant == TRS_VARIANT_CAGE) {
            mClsnZBias = -0x24000; /* collision depth offset */
            zBias = mClsnZBias;
            mClsnOff.x = 0;
            mClsnOff.y = 0;
            mClsnOff.z = zBias;
            mClsnRadius = 0x43; /* collision radius, units */
            mClsnHeight = 0x5a; /* collision height, units */
        } else {
            mClsnZBias = -0x14000; /* collision depth offset */
            zBias = mClsnZBias;
            mClsnOff.x = 0;
            mClsnOff.y = 0;
            mClsnOff.z = zBias;
            mClsnRadius = 0x4a; /* collision radius, units */
            mClsnHeight = 0x64; /* collision height, units */
        }
        mdCcAcPos_c.Init(this, mClsnOff, mClsnRadius << 0xc, mClsnHeight << 0xc, DCC_ENEMY, TRS_HIT_MASK);
        if (gCurrentSublevel == SUBLEVEL_TERESA_HOUSE && mPos.x == FX32_CONST(3000) && mAreaId == TRS_TERESA_SPAWN_AREA) {
            mBooFlags.limitZ = 1;
        }
        mWithMeshClsn.Init(this, FX32_CONST(50), FX32_CONST(50), 0, 0);
    }

    mCarriedID = TRS_ID_END_OF;
    if (mVariant == TRS_VARIANT_CAGE) {
        mBooFlags.carrying = 1;
        mCarriedID = TRS_ID_T_BASKET;
        dExtSimpleModel_c::LoadFile(gTBasketModelFile);
    } else if (mVariant == 0 || mVariant == 1 || mVariant == TRS_VARIANT_GHOST_HUNT || mVariant == TRS_VARIANT_COIN || TRS_VARIANT_IN(mVariant, TRS_VARIANT_LEASHED, TRS_VARIANT_SCRIPTED_PATH)) {
        mdCcAcPos_c.vulnFlags |= DCC_YOSHI_TONGUE;
        mBooFlags.carrying = 1;
        if (mVariant == TRS_VARIANT_COIN) {
            mCarriedID = TRS_ID_COIN;
        } else if (TRS_VARIANT_IN(mVariant, TRS_VARIANT_RED_COIN, TRS_VARIANT_SCRIPTED_PATH)) {
            mCarriedID = TRS_ID_RED_COIN;
        } else {
            mCarriedID = TRS_ID_BLUE_COIN;
            LoadBlueCoinModel();
        }
    }

    mCapId = TRS_NO_CAP;
    mCapPos.x = 0;
    mCapPos.y = FX32_CONST(96);
    mCapPos.z = 0;
    cond = 0;
    if (actorID == TRS_ID_TERESA) cond = 1;
    if (cond && mVariant != TRS_VARIANT_LEASHED) {
        unsigned char capIdx;
        mHadBank1Cap = (param1 >> TRS_HAD_BANK1_CAP_PARAM_SHIFT) & TRS_HAD_BANK1_CAP_PARAM_MASK;
        capIdx = (param1 >> TRS_CAP_IDX_PARAM_SHIFT) & TRS_CAP_IDX_PARAM_MASK;
        AddCap(capIdx);
        if ((mCapId & TRS_CAP_TYPE_MASK) < TRS_NO_CAP) {
            param1 = GetParam1() & TRS_PARAM1_PARAM_MASK;
        }
        if (DestroyIfCapNotNeeded() == 0) {
            return 0;
        }
    }

    if (TRS_VARIANT_IN(mVariant, TRS_VARIANT_RED_COIN, TRS_VARIANT_SCRIPTED_PATH)) {
        if ((unsigned)NumStars() < TRS_MIN_STARS_FOR_RED_COIN) {
            MarkForDestruction();
            return 0;
        }
        if (mVariant == TRS_VARIANT_SCRIPTED_PATH && (unsigned)NumStars() >= TRS_STARS_REQUIRED) {
            MarkForDestruction();
            return 0;
        }
        if (IsStarCollectedInCurLevel(1) != 0) {
            mCarriedID = TRS_ID_COIN;
        }
    }

    if (mShadowModel1.InitCylinder() == 0) return 0;
    if (mShadowModel2.InitCylinder() == 0) return 0;

    mHomePos.x = mPos.x;
    mHomePos.y = mPos.y;
    mHomePos.z = mPos.z;
    mHomeAngleX = mAngle.x;
    mHomeAngleY = mAngle.y;
    mHomeAngleZ = mAngle.z;
    mStateTimer = 0;
    mScale.x = FX32_ONE;
    mScale.y = FX32_ONE;
    mScale.z = FX32_ONE;
    mOpacity = TRS_OPACITY_FULL;
    mWithMeshClsn.StartIgnoringVanishSurfaces();
    mState = 0;
    mYawSnapshot = mPrevAngle.y;
    mWobblePhase = 0;
    mBooFlags.followHeading = 1;
    mBigBooID = 0;
    mSpawnerID = 0;
    mCachedActorID = 0;
    mTalkPlayer = 0;
    mChildDeaths = 0;
    mWobblePhase = 0;
    mDeathMode = sDeathModeByVariant[mVariant];
    mHurtDamage = sHurtDamageByVariant[mVariant];
    mUnusedDeathWord = 0;
    mBooFlags.visible = 1;
    mBooDefeatCount = 0;
    mTerminalVelocity = -FX32_CONST(60);
    mAreaIdx = mAreaId;
    mSoundCount = 0;
    mRelocateTimer = 0;
    mNextRelocateTimer = 0;
    mLeashDist = ((param1 >> TRS_LEASH_PARAM_SHIFT) & TRS_LEASH_PARAM_MASK) * TRS_LEASH_DIST_UNIT;
    mUnusedFlag = 0;
    mCarriedScale.x = FX32_CONST(0.75);
    mCarriedScale.y = FX32_CONST(0.75);
    mCarriedScale.z = FX32_CONST(0.75);

    if (mVariant == TRS_VARIANT_CAGE) {
        if ((unsigned)NumStars() < TRS_STARS_REQUIRED) {
            MarkForDestruction();
            return 1;
        }
        /* gCurrentEntranceId is LAST_ENTRANCE_ID. When it is 0 the cage (mCarriedID
           is T_BASKET here) is spawned at once, muted; if that Spawn succeeds
           this Boo is removed. */
        if (gCurrentEntranceId == 0) {
            spawned = dActor_c::Spawn(mCarriedID, 0, mPos, 0, mAreaIdx, -1);
            if (spawned != 0) {
                ((daTBasket_c *)spawned)->mMuteSecretSound = 1;
                MarkForDestruction();
                return 1;
            }
        }
        mCarriedModel.SetFile((BMD_File *)gTBasketModelFile.filePtr, 1, -1);
    } else if (mVariant == 0 || mVariant == 1 || mVariant == TRS_VARIANT_GHOST_HUNT || mVariant == TRS_VARIANT_COIN || TRS_VARIANT_IN(mVariant, TRS_VARIANT_LEASHED, TRS_VARIANT_SCRIPTED_PATH)) {
        unsigned short t = mCarriedID;
        if (t == TRS_ID_BLUE_COIN) {
            mCarriedModel.SetFile((BMD_File *)gCoinBluePoly32ModelFile.filePtr, 1, -1);
        } else if (t == TRS_ID_RED_COIN) {
            mCarriedModel.SetFile((BMD_File *)gCoinRedPoly32ModelFile.filePtr, 1, -1);
        } else {
            mCarriedModel.SetFile((BMD_File *)gCoinYellowPoly32ModelFile.filePtr, 1, -1);
        }
        if (mVariant == TRS_VARIANT_SCRIPTED_PATH) {
            mAreaId = -1;
            pp = ClosestPlayer();
            if (pp != 0 && pp->mPos.z > -FX32_CONST(1300)) {
                mBooFlags.canAppear = 1;
            }
        }
    } else {
        if ((unsigned)mVariant < TRS_VARIANT_BIG_GHOST_HUNT) {
            mdCcAcPos_c.flags |= DCC_DISABLED;
        }
        if (mVariant == TRS_VARIANT_STAR_GATED_PATH) {
            mAreaId = -1;
            pp = ClosestPlayer();
            if (pp != 0 && pp->mPos.z > -FX32_CONST(1300)) {
                mBooFlags.canAppear = 1;
            }
        } else if (mVariant == TRS_VARIANT_COURTYARD_TRIPLET) {
            mBooFlags.carrying = 1;
            mCarriedID = TRS_ID_COIN;
        } else if (mVariant == TRS_VARIANT_BIG_BALCONY) {
            mAreaId = -1;
        }
    }

    mClsnBase.x = 0;
    mClsnBase.y = 0;
    mClsnBase.z = 0;
    Matrix4x3_FromTranslation(&gScratchMtx, mPos.x, mPos.y, mPos.z);
    MTX_Concat43(this->mAnmModel.data.transforms, &gScratchMtx, &gScratchMtx);
    mClsnBase.x = gScratchMtx.t.x;
    mClsnBase.y = gScratchMtx.t.y;
    mClsnBase.z = gScratchMtx.t.z;
    VEC_Subtract(&mClsnBase, &mPos, &mClsnBase);
    mTalkStep = 0;
    mTargetAngleY = mPrevAngle.y;
    mParticle1 = 0;
    mParticle0 = mParticle1;
    return 1;
}


int daTBasket_c::InitResources()
{
    BMD_File *bmd = dExtSimpleModel_c::LoadFile(gTBasketModelFile);
    if (mModel.SetFile(bmd, 1, -1) == 0)
        return 0;
    if (mShadowModel.InitCylinder() == 0)
        return 0;
    mVertAccel = -FX32_CONST(4);
    mTerminalVelocity = -FX32_CONST(70);
    mdCcAc_c.Init(this, FX32_CONST(100), FX32_CONST(100), DCC_CHAR_PROJECTILE | DCC_ENEMY, 0);
    mWithMeshClsn.Init(this, FX32_CONST(100), FX32_CONST(100), 0, 0);
    mWithMeshClsn.SetLimMovFlag();
    mParticleID = 0;
    mSoundTimer = 0;
    mMuteSecretSound = 0;
    return 1;
}

int daTrsIcon_c::InitResources()
{
    mStarID = (param1 >> TRS_STAR_ID_PARAM_SHIFT) & TRS_STAR_ID_PARAM_MASK;
    mTrackStarID = -1;
    mTrackStarID = TrackStar(mStarID, TRS_STAR_MARKER_TYPE);
    return 1;
}

int daTrs_c::OnYoshiTryEat() {
    unsigned short v = actorID;
    int r;
    if (v == TRS_ID_TERESA) r = 1; else r = 0;
    if (r != 0) r = TRS_YOSHI_EAT_TERESA; else r = 0;
    return r;
}

daTrsIcon_c *daTrsIcon_c_classInit() {
    return new daTrsIcon_c();
}

daTBasket_c *daTBasket_c_classInit() {
    return new daTBasket_c();
}

daTrs_c *daTrs_c_classInit_BOSS_TERESA() {
    return new daTrs_c();
}

daTrs_c *daTrs_c_classInit_TERESA() {
    return new daTrs_c();
}

/* File-scope objects in the order __sinit_ov063_0211e29c builds them: the
 * three model-file handles first, then the four animation-file handles. Each
 * definition emits one construct-and-register pair into .init plus a
 * registration cell in .bss. */
ModelFile gTeresaModelFile(ASSET_TERESA_BMD);
ModelFile gTBasketModelFile(ASSET_T_BASKET_BMD);
ModelFile gBossTeresaModelFile(ASSET_BOSS_TERESA_BMD);
AnimFile gTeresaWaitAnimationFile(ASSET_TERESA_WAIT_BCA);
AnimFile gBossTeresaWaitAnimationFile(ASSET_BOSS_TERESA_WAIT_BCA);
AnimFile gBossTeresaFireAnimationFile(ASSET_BOSS_TERESA_FIRE_BCA);
AnimFile gBossTeresaFireStAnimationFile(ASSET_BOSS_TERESA_FIRE_ST_BCA);

/* The recoil angle ramp and the trailing class typeinfo pointer. */
extern char daTrs_c_typeinfo[];
TrsAngleTable sBooHitRotations = {
    {
        0x179f, 0x1620, 0x14ac, 0x1346, 0x11eb, 0x109e, 0x0f5d, 0x0e28, 0x0d01,
        0x0be6, 0x0ad7, 0x09d5, 0x08df, 0x07f7, 0x071a, 0x064b, 0x0588, 0x04d1,
        0x0427, 0x038a, 0x02f9, 0x0275, 0x01fd, 0x0192, 0x0134, 0x00e2, 0x009d,
        0x0064, 0x0038, 0x0019, 0x0004, 0x0000, 0x0000, 0x0000,
    },
    &daTrs_c_typeinfo,
};
