//cpp
/* daIwante_c, the two-handed pyramid boss. ROM RTTI daIwante_c.
 *
 * Source is ROM-ascending under defer_codegen off. Do not reorder.
 *
 * Structure: one class, three live instances. Part 0 (mPartIdx) is the body
 * and runs the fight through a phase byte (sFightPhase: PHASE_* then
 * PATTERN_4..PATTERN_9); parts 1 and 2 are the hands it spawns. Each part
 * keeps a State (two pointer-to-member pairs, enter and run) in mState and
 * switches by SetState; the descriptors are the data_ov066_0211xxxx
 * tables (listed in the .bss state descriptor comment below the includes) and
 * every handler's comment names its state. The parts talk through the shared
 * byte globals declared below the includes.
 *
 * deslop leftovers:
 *  - Names inferred from behaviour only, not from a symbol or RTTI: mHitPoints,
 *    mTargetPos*, mHorzAccelStep, mTexTimer/mTexPhase, mDustCounter; patterns
 *    4..9 are numbered, not named; the SE_* ids are named by the situation
 *    that plays them; the HIT_* names lean on the best-effort bit table in
 *    dCc_c.h; daIwante_c assigns mFlags outright (0x10000000, 0x2000000 or 0,
 *    wiping its other bits) and dActor_c.h lists those two bits as
 *    profile-authored with the consumer unrecovered, so what reads them is
 *    unknown; and the 0x2 bit of the collider flags (set and cleared by
 *    SetRestHitVolume / daIwante_c::SetPoundHitVolume / daIwante_c::BeginVulnerable) is
 *    unexplained.
 *  - The func_ov066 members and the remaining data_ov066 tables (the byte
 *    flags and counters, the hit-volume offset) keep linker names. The 22
 *    resource handles and 19 state descriptors are now typed objects defined
 *    at the bottom of this file; the 38 pointer-to-member records they copy
 *    from keep their data_ov066 names.
 *  - Handler descriptions come from reading the code, not from play-testing.
 */

/* Turns off deferred codegen, which flips .text emission from reverse-source
 * to source order -- which is why this file is written ROM-ascending. */
/* Runtime asset handles resolved through the overlay 0 file table. */
enum Eyerok_AssetId {
    ASSET_IWANTE_KCL = 0x0332,
    ASSET_IWANTE_CLOSE_L_BTP = 0x0333,
    ASSET_IWANTE_CLOSE_R_BTP = 0x0334,
    ASSET_IWANTE_DAMAGE_L_BCA = 0x0335,
    ASSET_IWANTE_DAMAGE_R_BCA = 0x0336,
    ASSET_IWANTE_DEAD_L_BCA = 0x0337,
    ASSET_IWANTE_DEAD_R_BCA = 0x0338,
    ASSET_IWANTE_DUMMY_BMD = 0x0339,
    ASSET_IWANTE_LHAND_BMD = 0x033a,
    ASSET_IWANTE_MOVE_L_KCL = 0x033b,
    ASSET_IWANTE_MOVE_R_KCL = 0x033c,
    ASSET_IWANTE_OPEN_L_BTP = 0x033d,
    ASSET_IWANTE_OPEN_R_BTP = 0x033e,
    ASSET_IWANTE_RHAND_BMD = 0x033f,
    ASSET_IWANTE_WAIT_END_L_BCA = 0x0340,
    ASSET_IWANTE_WAIT_END_R_BCA = 0x0341,
    ASSET_IWANTE_WAIT_L_BCA = 0x0342,
    ASSET_IWANTE_WAIT_L_KCL = 0x0343,
    ASSET_IWANTE_WAIT_R_BCA = 0x0344,
    ASSET_IWANTE_WAIT_R_KCL = 0x0345,
    ASSET_IWANTE_WAKE_UP_L_BCA = 0x0346,
    ASSET_IWANTE_WAKE_UP_R_BCA = 0x0347
};

#pragma defer_codegen off
/* Includes. decl_common.h is DELIBERATELY NOT included: every symbol it
 * would have supplied is declared below instead, with the spelling the
 * shards actually matched under. */
#include "daIwante_c.h"
#include "types.h"
#include "dBgW.h"
#include "common.h"
#include "decl_Message.h"
#include "SharedFilePtr.h"
#include "dExtAnmTexPat_c.h"
#include "daPly_c.h"
#include "Message.h"
#include "dCamera_c.h"
#include "Sound.h"
#include "math/Approach.h"
#include "Particle__System.h"
#include "ParticleIds.h"
#include "nitro/fx/fx.h"
#include "LevelRng.h"
#include "math/MtxStack.h"
#include "math/CalcLib.h"
#include "sound_data.h"

#define IWANTE_STAR_MARKER_TYPE 2 /* TrackStar's marker type */
#define IWANTE_STAR_SPAWN_HOW 4 /* UntrackAndSpawnStar's howToSpawnStar */
#define IWANTE_HIT_DEFEATED 2 /* hit check result: this hit took the hand's last point */
#define IWANTE_FOLLOW_ENTERED_WAIT 3 /* FollowPhase result: the hand was just sent into its waiting state */
#define IWANTE_TURN_DIV 2 /* ApproachAngle's divisor argument for the hand's facing */
#define IWANTE_BLINK_WAIT_RAND_MASK 0xf /* random part of the wait before the next texture change, in steps of 2 frames */
#define IWANTE_BLINK_WAIT_MIN_FRAMES 50 /* minimum wait before the next texture change */
#define IWANTE_DEFEAT_STOP_FRAME 12 /* defeat animation frame after which the hand stops moving */
#define IWANTE_BOTH_HANDS_DEFEATED IWANTE_NUM_HANDS /* sCompletionCount value once both hands have finished */
#define IWANTE_HOP_WAIT_FRAMES 0xf /* mTimer1 after a landing pound in pattern 8 */
#define IWANTE_HOP_COUNT 3 /* hops a hand makes in pattern 8 before waiting for the other hand */
#define IWANTE_HITTABLE_WAIT_FRAMES 0x14 /* frames a hand stays hittable in pattern 5 once its counter has started */
#define IWANTE_DUST_Z_CENTER 0x7e /* centre of the dust puff's random z offset before it is rotated by the facing, units */
#define IWANTE_DUST_Z_RAND_MASK 0x3f /* the spread is this random value times 4 */
#define IWANTE_DUST_SIDE_RAND_MASK 3 /* random sideways steps when facing 0 */
#define IWANTE_DUST_SIDE_STEP 0x28 /* units per sideways step */
#define IWANTE_DUST_RISE_PER_PUFF 10 /* units each puff is higher than the previous */
#define IWANTE_DUST_BASE_HEIGHT 0x23 /* units the first puff is above the hand */
#define IWANTE_DEATH_DUST_RAND_MASK 7 /* random steps of the defeat dust spread */
#define IWANTE_DEATH_DUST_STEP 0x1e /* units per step */
#define IWANTE_DEATH_DUST_CENTER 0x69 /* centre of the defeat dust spread, units */

#define IWANTE_FLAGS_BASE 0x10000000 /* dActor_c::mFlags profile bit, consumer unrecovered */

/* Timer lengths and thresholds, named after the function and the timer member they belong to. */
#define IWANTE_UPDATE_TEXTURE_PATTERN_TEX_TIMER_FRAMES 8
#define IWANTE_HAND_PATTERN6_EXECUTE_TIMER1_FRAMES 0x24
#define IWANTE_BODY_PATTERN_RUNNING_EXECUTE_TIMER2_FRAMES 0x64
#define IWANTE_BODY_PATTERN5_ENTER_TIMER1_FRAMES 30
#define IWANTE_BODY_PATTERN4_EXECUTE_TIMER2_FRAMES 0x1e
#define IWANTE_BODY_PATTERN4_ENTER_TIMER1_FRAMES 30
#define IWANTE_BODY_DECISION_EXECUTE_TIMER2_FRAMES 0x64
#define IWANTE_INIT_RESOURCES_TIMER2_FRAMES 0x64

/* Fields of the spawn parameters (param1 etc.), named after the member each one fills. */
#define IWANTE_PART_IDX_PARAM_MASK 0xFF
#define IWANTE_STAR_ID_PARAM_SHIFT 0xC
#define IWANTE_STAR_ID_PARAM_MASK 0xF

#define IWANTE_NUM_DUST_PUFFS 20          /* mDustPos / mDustParticle1 / mDustParticle2 entries */
#define IWANTE_HORZ_ACCEL_STEP_MAX 0x2710 /* mHorzAccelStep stops growing here */

/* Frames mBlendAnmModel cross-fades into a new animation over (SetAnim's numBlendFrames). */
#define IWANTE_BLEND_FRAMES 4

/* Scale handed to the mesh collider's SetFile: 0x199 / 4096, a little under 0.1. */
#define IWANTE_CLSN_SCALE 0x199

/* Positions are shifted right by this to build a model or shadow matrix translation. */
#define IWANTE_POS_SHIFT 3

/* Opacity (0..31) of the drop shadow. */
#define IWANTE_SHADOW_ALPHA 15

#define IWANTE_NUM_HANDS 2                   /* sCompletionCount counts defeated hands up to this */
#define IWANTE_SPECIAL_PATTERN_PICKS 3       /* body picks between the special patterns (see sSpecialPatternThreshold) */
#define IWANTE_HAND_HIT_POINTS 3
#define IWANTE_PART_IDX_UNSET 0xFF           /* param1 low byte that is read as part 0 */
#define IWANTE_ARENA_X_EXTENT 800            /* units each side of the center a hand may move */
#define IWANTE_ARENA_X_EXTENT_HAND_2 900     /* the wider side of the second hand */
#define IWANTE_ARENA_X_WIDEN 80              /* units the x extent grows by once a hand is gone */
#define IWANTE_ARENA_Z_MIN (-FX32_CONST(3841)) /* z limit nearest the camera */
#define IWANTE_ARENA_Z_MAX (-FX32_CONST(1850)) /* z limit nearest the wall */
#define IWANTE_ARENA_Z_WIDEN FX32_CONST(140)   /* the z limit nearest the wall moves back by this once a hand is gone */
#define IWANTE_FLAGS_STEP 0x2000000          /* mFlags value pattern steps store; the bit's consumer is unrecovered */
#define IWANTE_ARRIVE_WAIT_FRAMES 10         /* mTimer1 after a hand reaches its target */
#define IWANTE_LATE_HAND_WAIT_FRAMES 0x12    /* mTimer1 of the hand that arrived second */
#define IWANTE_NEAR_PLAYER_WAIT_FRAMES 0x24  /* mTimer1 when the player is standing close under the hand */
#define IWANTE_ACCEL_STEP_SLOW 0x1a          /* mHorzAccelStep gained per frame while mTimer1 runs */
#define IWANTE_ACCEL_STEP_FAST 0x130         /* mHorzAccelStep gained per frame afterwards */
#define IWANTE_DUST_PARTICLE_A 0x13a
#define IWANTE_DUST_PARTICLE_B 0x13b
#define IWANTE_DUST_CYCLE_FRAMES 38          /* mDustCounter frames before the dust puffs are cleared */

/* daIwante_c::mSubState in HandPattern9Execute: aim and charge at the player. */
#define P9_STEP_LOWER 0
#define P9_STEP_AIM 1
#define P9_STEP_HIT 2
#define P9_STEP_RESTORE_COLLISION 3
#define P9_STEP_RETURN 4
#define P9_STEP_WAIT_PHASE_END 5

/* daIwante_c::mSubState in HandPattern8Execute: both hands fly to the player, land and hop. */
#define P8_STEP_PICK_TARGET 0
#define P8_STEP_FLY 1
#define P8_STEP_CLOSE_IN 2
#define P8_STEP_HOP 3
#define P8_STEP_WAIT_OTHER_HAND 4
#define P8_STEP_WAIT_PHASE_END 5

/* daIwante_c::mSubState in HandPattern7Execute: one hand flies, comes down and runs sideways, the other waits. */
#define P7_STEP_PICK_TARGET 0
#define P7_STEP_FLY 1
#define P7_STEP_DESCEND 2
#define P7_STEP_SIDEWAYS_RUN 3
#define P7_STEP_WAIT_HITTABLE 4
#define P7_STEP_HIT 5
#define P7_STEP_RESTORE 6
#define P7_STEP_RETURN 7
#define P7_STEP_WAIT_PHASE_END 8

/* daIwante_c::mSubState in HandPattern6Execute: pattern 7 without the descent. */
#define P6_STEP_PICK_TARGET 0
#define P6_STEP_WALK 1
#define P6_STEP_SIDEWAYS_RUN 2
#define P6_STEP_WAIT_HITTABLE 3
#define P6_STEP_HIT 4
#define P6_STEP_RESTORE 5
#define P6_STEP_RETURN 6
#define P6_STEP_WAIT_PHASE_END 7

/* daIwante_c::mSubState in HandPattern5Execute: one hand hops, the other waits. */
#define P5_STEP_HOP 0
#define P5_STEP_LAND 1
#define P5_STEP_WAIT_HITTABLE 2
#define P5_STEP_HIT 3
#define P5_STEP_RESTORE 4
#define P5_STEP_WAIT_PHASE_END 5

/* daIwante_c::mSubState in HandPattern4Execute: the hands take turns hopping in place. */
#define P4_STEP_HOP 0
#define P4_STEP_LAND 1

/* dActor_c::mFlags bits, after the bit table in include/dActor_c.h. */
#define MFLAG_OFF_SCREEN 0x8


/* Actor ids, from symbols/actor_debug_names.tsv. */
enum {
    ACTOR_IWANTE = 176,   /* this class: the main instance spawns the two hand instances with it */
    ACTOR_PLAYER = 191
};

/* mPartIdx: which of the three instances of this class an object is. The low
 * byte of param1 selects it (InitResources). Part 0 is the boss body that runs
 * the fight; parts 1 and 2 are the hands it spawns. The values double as the
 * bit each hand uses in the shared hand masks below (sHandsAlive,
 * sPattern8Hands, sHandsReady), and HANDS_BOTH is both bits. */
enum {
    PART_MAIN = 0,
    PART_HAND_1 = 1,
    PART_HAND_2 = 2,
    HANDS_BOTH = 3
};

/* sFightPhase, the fight phase shared by all three instances. The
 * body's state handlers set it and the hands follow it (FollowPhase
 * moves a hand out of its waiting state into the state for the pattern
 * number). Patterns 4..9 are named by number only; what each one does is
 * described at its hand handler. */
enum {
    PHASE_DORMANT = 1, /* initial; Render draws only the body, not the hands */
    PHASE_RISE = 2,    /* the hands wait for this, then come up (HandRiseExecute) */
    PHASE_REST = 3,    /* hands sit at rest; the body is choosing the next pattern */
    PATTERN_4 = 4,
    PATTERN_5 = 5,
    PATTERN_6 = 6,
    PATTERN_7 = 7,
    PATTERN_8 = 8,
    PATTERN_9 = 9
};

/* dCc_c hit bits, as CheckAttacked reads mdCcAcPos_c.hitFlags and as
 * the hands set vulnFlags. The names are include/dCc_c.h's best-effort table,
 * which is not proven by the ROM. HIT_HAND_VULNERABLE is every bit below
 * except HIT_MEGA; a hand's vulnFlags are armed with that plus HIT_MEGA
 * (0x427f0, BeginVulnerable) and later cleared back to just
 * HIT_SPIN_OR_GROUND_POUND among them (EndVulnerable). */
enum {
    HIT_MEGA = 0x10,
    HIT_SPIN_OR_GROUND_POUND = 0x20,
    HIT_PUNCH = 0x40,
    HIT_KICK = 0x80,
    HIT_BREAKDANCE = 0x100,
    HIT_SLIDE_KICK = 0x200,
    HIT_DIVE = 0x400,
    HIT_EGG = 0x2000,
    HIT_FIRE = 0x40000,
    HIT_HAND_VULNERABLE = 0x427e0
};

/* Positional sound effects passed to PlayBank3SoundAtPosition (id, camera-space
 * position), named only by where this file plays them. */
enum {
    SE_ANIM_FRAME_0 = 0x140,  /* a hand's animation is on its first whole frame */
    SE_HAND_HIT = 0x141,      /* a hand took a hit and survived */
    SE_HAND_DEFEATED = 0x142, /* a hand took its last hit */
    SE_LANDING = 0x143,       /* dust-and-shake after a landing (PoundGround) */
    SE_START_MOVING =
        0x144, /* a hand starts moving to a new target (also at the arming frame in pattern 9 and when the rise starts) */
    SE_TALK_STARTED = 0x145, /* the talk message was shown */
    SE_DEFEAT_POOF = 0x146   /* a defeated hand is removed in a puff of dust */
};

/* Message ids for daPly_c::ShowMessage in BodyTalkExecute: 0xb8 is used
 * while both hands are alive (the talk before the fight), 0xb9 once neither is. */
enum {
    MSG_BEFORE_FIGHT = 0xb8,
    MSG_AFTER_FIGHT = 0xb9
};

typedef int (daIwante_c::*EyerokPMF)();
/* A state descriptor: enter PMF at +0 (run by SetState on install),
 * run PMF at +8 (run by Behavior every frame). */
struct EyerokState { EyerokPMF enter; EyerokPMF run; };
struct CLPS_Block;

/* __sinit_ov066_0211a418 constructs 22 resource handles, each the
 * SharedFilePtr subclass for its file kind, and copies 38 pointer-to-member
 * pairs into 19 state descriptors.
 *
 * A state descriptor is an EyerokState: two of the 8-byte pointer-to-member
 * records the ROM keeps in .data, the enter handler at +0 and the run handler
 * at +8, laid out the way SetState reads them (see EyerokState
 * above). */

/* ---- ov066 .bss: 8-byte SharedFilePtr slots ----
 * Each one's filePtr is the loaded file, which the states pass to SetAnim /
 * SetFile. Roles, from InitResources and the order __sinit_d_a_iwante.cpp
 * constructs them (the number in brackets is the id each is built with):
 *   models:           ae6c [0x339] body, ae4c [0x33f] hand 1, aeb4 [0x33a] hand 2
 *   texture patterns: ae3c [0x333], aebc [0x334], ae2c [0x33d], ae9c [0x33e]
 *   animations:       ae5c [0x335], ae84 [0x336], aea4 [0x337], ae8c [0x338],
 *                     ae54 [0x340], ae94 [0x341], ae64 [0x342], ae44 [0x344],
 *                     ae74 [0x346], ae7c [0x347]
 *   collision files:  ae24 [0x332] body, aeac [0x33b], ae14 [0x33c],
 *                     ae1c [0x343], ae34 [0x345]
 * Which animation is which is described where it is started. */
extern ClsnFile gIwanteMoveRCollisionFile;
extern ClsnFile gIwanteWaitLCollisionFile;
extern ClsnFile gIwanteCollisionFile;
extern TexSeqFile gIwanteOpenLTextureSequenceFile;
extern ClsnFile gIwanteWaitRCollisionFile;
extern TexSeqFile gIwanteCloseLTextureSequenceFile;
extern AnimFile gIwanteWaitRAnimationFile;
extern ModelFile gIwanteRhandModelFile;
extern AnimFile gIwanteWaitEndLAnimationFile;
extern AnimFile gIwanteDamageLAnimationFile;
extern AnimFile gIwanteWaitLAnimationFile;
extern ModelFile gIwanteDummyModelFile;
extern AnimFile gIwanteWakeUpLAnimationFile;
extern AnimFile gIwanteWakeUpRAnimationFile;
extern AnimFile gIwanteDamageRAnimationFile;
extern AnimFile gIwanteDeadRAnimationFile;
extern AnimFile gIwanteWaitEndRAnimationFile;
extern TexSeqFile gIwanteOpenRTextureSequenceFile;
extern AnimFile gIwanteDeadLAnimationFile;
extern ClsnFile gIwanteMoveLCollisionFile;
extern ModelFile gIwanteLhandModelFile;
extern TexSeqFile gIwanteCloseRTextureSequenceFile;

/* ---- ov066 .bss / .data byte flags and counters, shared by all three parts ---- */
/* Hands that have reached their spot in pattern 8, one bit per hand. */
extern unsigned char sPattern8Hands;
/* The fight phase (PHASE_* / PATTERN_*). */
extern unsigned char sFightPhase;
/* Completion count. In the dormant state it counts frames with the player in
 * the trigger area; later it counts hands finished with the current pattern
 * (a hand defeated also adds one, and each finishing hand adds one more when
 * only one is left; the pattern 9 hand stores 2 outright); the decision state
 * clears it. */
extern unsigned char sCompletionCount;
/* A bit per hand used as a handshake: a hand sets its bit in when it has
 * finished rising or entered a pattern, the body waits for HANDS_BOTH
 * (WaitForHandsReady), then writes the picked hand's part number here, and
 * that hand clears its bit when its turn is over. (In pattern 8 both hands
 * move; there it only selects which side, 1 -> X = 820.0.) */
extern unsigned char sHandsReady;
/* Alternates the picked hand between turns of patterns 5..7: 0 -> hand 2,
 * 1 -> hand 1. */
extern unsigned char sPickedHandToggle;
/* Hands still alive, one bit per hand (HANDS_BOTH at the start; a defeated
 * hand's bit is XORed out). 0 means the fight is won. Retail .data is the
 * byte 3 plus ALIGNALL(4) zeros; the next word is the threshold. */
unsigned char sHandsAlive = HANDS_BOTH;
/* Threshold for the special pattern: the decision state picks pattern 8 / 9
 * once mPickCount exceeds this + 3. Starts at 1. */
int sSpecialPatternThreshold = 1;
/* Offset of a hand's hit volume from its position, fx32 x/y/z. One global
 * shared by both hands, rewritten by SetRestHitVolume and
 * SetPoundHitVolume, so it holds whatever the last of those calls left. */
extern int sHandHitVolumeOffset[];

/* ---- ov066 .bss state descriptors, 0x10 bytes each ----
 * Each holds two pointer-to-member pairs, filled by __sinit_d_a_iwante.cpp
 * (relocs.txt names the targets): the enter handler at +0, which
 * SetState runs when it installs the state, and the run handler at
 * +8, which Behavior runs every frame. "Pattern n" means the state used while
 * sFightPhase is n; the handlers' own comments say what they do.
 *   state             record: enter / run
 *   body
 *   dormant           sBodyDormantState: BodyDormantEnter / BodyDormantExecute
 *   talk              sBodyTalkState: BodyTalkEnter / BodyTalkExecute
 *   decision          sBodyDecisionState: BodyDecisionEnter / BodyDecisionExecute
 *   pattern 4         sBodyPattern4State: BodyPattern4Enter / BodyPattern4Execute
 *   pattern 5         sBodyPattern5State: BodyPattern5Enter / BodyPattern5Execute
 *   pattern 6         sBodyPattern6State: BodyPattern6Enter / BodyPattern6Execute
 *   pattern 7         sBodyPattern7State: BodyPattern7Enter / BodyPattern7Execute
 *   pattern 8         sBodyPattern8State: BodyPattern8Enter / BodyPattern8Execute
 *   pattern 9         sBodyPattern9State: BodyPattern9Enter / BodyPattern9Execute
 *   pattern running   sBodyPatternRunningState: BodyPatternRunningEnter / BodyPatternRunningExecute
 *   hands
 *   rise              sHandRiseState: HandRiseEnter / HandRiseExecute
 *   waiting           sHandWaitingState: HandWaitingEnter / HandWaitingExecute
 *   defeat            sHandDefeatState: HandDefeatEnter / HandDefeatExecute
 *   pattern 4         sHandPattern4State: HandPattern4Enter / HandPattern4Execute
 *   pattern 5         sHandPattern5State: HandPattern5Enter / HandPattern5Execute
 *   pattern 6         sHandPattern6State: HandPattern6Enter / HandPattern6Execute
 *   pattern 7         sHandPattern7State: HandPattern7Enter / HandPattern7Execute
 *   pattern 8         sHandPattern8State: HandPattern8Enter / HandPattern8Execute
 *   pattern 9         sHandPattern9State: HandPattern9Enter / HandPattern9Execute
 */
extern EyerokState sBodyPattern5State;
extern EyerokState sBodyPattern6State;
extern EyerokState sHandPattern7State;
extern EyerokState sBodyPattern7State;
extern EyerokState sBodyPattern8State;
extern EyerokState sHandPattern8State;
extern EyerokState sBodyPattern9State;
extern EyerokState sBodyPatternRunningState;
extern EyerokState sHandPattern9State;
extern EyerokState sHandRiseState;
extern EyerokState sHandWaitingState;
extern EyerokState sHandDefeatState;
extern EyerokState sHandPattern4State;
extern EyerokState sBodyDormantState;
extern EyerokState sBodyTalkState;
extern EyerokState sHandPattern5State;
extern EyerokState sBodyDecisionState;
extern EyerokState sBodyPattern4State;
extern EyerokState sHandPattern6State;

/* ---- ov025 .data: CLPS blocks. ov025 is the overlay resident below ov066
 *      at these addresses (tools/overlay_residency.py rules out every other
 *      candidate) ---- */
extern CLPS_Block sIwanteClps2;
extern CLPS_Block sIwanteClps1;
extern CLPS_Block sIwanteClps4;
extern CLPS_Block sIwanteClps0;
extern CLPS_Block sIwanteClps3;

/* ---- arm9 data ---- */
extern dCamera_c *gCamera;

/* ---- arm9 helpers (unmangled ROM names) ---- */
extern "C" int AngleDiff(int a, int b);
extern "C" int ApproachAngle(s16 *angle, s16 target, int a, int b, int max);
extern "C" int Camera_EaseOutToward(void *cam, void *out, void *target);
extern "C" void Sound_SetRange0(void);
extern "C" void Sound_SetRange4(void);
void PlayBank3SoundAtPosition(unsigned int a, const Vector3 *p);

/* Unreferenced. */
extern "C" void hold_d_a_iwante(void *self, void *kcl, void *mtx, int fix, short s, void *clps);

/* dActor_c::mFlags bit 0x08 is written by the framework while the actor is
 * off screen. These int-returning predicates are what make the ROM
 * materialize 0/1 before testing it. */
static inline int IsPlayerActor(dActor_c *actor) {
    return actor->actorID == ACTOR_PLAYER;
}

static inline int IsOffScreen(dActor_c *actor) {
    return (actor->mFlags & MFLAG_OFF_SCREEN) != 0;
}

/* recovered: real C++ destructors -- the compiler emits the whole bodies
 * (folded from the retired D1/D0 shards,
 * whose .text is address-contiguous below).
 *
 * Own vptr, then the members in reverse declaration order (the class-owned
 * dBgW_KcMbg at 0x674, the Vector3 span at 0x4dc via __cxa_vec_cleanup,
 * dExtAnmTexPat_c, dExtShadowModel_c, dExtSimpleModel_c, dExtBlendAnmModel_c,
 * dCcAcPos_c), then dBgActor_c's vptr -- inlined, because
 * dBgActor_c's destructor is defined in its class body -- then dBgActor_c's
 * own dBgW_Kc and dExtSimpleModel_c, then dActor_c. See include/daIwante_c.h for why
 * this is a direct dBgActor_c child, not three levels deep.
 *
 * Out-of-line ~daIwante_c is the key function, so this TU also emits the vtable
 * and RTTI as _ZTV/_ZTI/_ZTS10daIwante_c and
 * D2 next to the ROM's D1/D0 pair (deadstripped: the cartridge has no
 * daIwante_c D2). The deallocation in D0 is an inline operator delete,
 * inherited from dActor_c. */
daIwante_c::~daIwante_c() {}

/* Hit check for a hand. The hitter is mdCcAcPos_c.otherOwner, a uniqueID
 * (0 = none) that dActor_c::FindWithID turns back into an actor. Returns 0 when
 * nothing counted: no hitter, hitter not found, the angle between the hand's
 * facing and the direction to the closest player is 0x4000 (a quarter turn) or
 * more, or no qualifying hit bit. Returns 1 when the hand was hit and has hit
 * points left, 2 when this hit took the last one.
 *
 * Damage: if the hitter is the player (ACTOR_PLAYER) and mIsMetal == 1 the hand
 * loses a point, and HIT_MEGA in hitFlags costs another (a mega kill is credited
 * to the player when that leaves 0 or fewer). Only if neither applied does a hit
 * in HIT_HAND_VULNERABLE count: one point, plus one more for a HIT_PUNCH whose
 * hitter has param1 == 2. HIT_FIRE also sets mDustCounter to 1.
 *
 * Survived: plays the animation pair in gIwanteDamageLAnimationFile / ae84 (hand 2 /
 * hand 1, with the texture pattern from ae3c / aebc) and SE_HAND_HIT. Defeated:
 * this hand's bit is XORed into sHandsAlive (the mask of hands still
 * alive), the shared completion count sCompletionCount goes up by one,
 * sSpecialPatternThreshold is set to -3, SE_HAND_DEFEATED plays and the hand enters
 * the defeat state (sHandDefeatState). Callers read the return value to tell
 * these apart. */
int daIwante_c::CheckAttacked() {
    daPly_c *actor;
    int flags;
    int hit;
    unsigned int id;

    id = mdCcAcPos_c.otherOwner;
    if (id != 0) {
        actor = static_cast<daPly_c *>(dActor_c::FindWithID(id));
        if (actor == 0)
            return 0;

        if (AngleDiff(mAngle.y, HorzAngleToCPlayer()) >= DEG(90))
            return 0;

        hit = 0;
        flags = mdCcAcPos_c.hitFlags;
        if (IsPlayerActor(actor)) {
            if (actor->mIsMetal == 1) {
                (mHitPoints)--;
                hit = 1;
            }
            if (flags & HIT_MEGA) {
                (mHitPoints)--;
                if (mHitPoints <= 0)
                    actor->IncMegaKillCount();
                hit = 1;
            }
        }

        if (hit == 0) {
            if (flags & HIT_HAND_VULNERABLE) {
                if (flags & HIT_PUNCH) {
                    if (actor->param1 == PLAYER_CHAR_WARIO)
                        (mHitPoints)--;
                }
                if (flags & HIT_FIRE)
                    mDustCounter = 1;
                (mHitPoints)--;
                hit = 1;
            }
        }

        if (hit != 0) {
            if (mHitPoints > 0) {
                if (mPartIdx == PART_HAND_2) {
                    mBlendAnmModel.SetAnim(*(BCA_File *)gIwanteDamageLAnimationFile.filePtr, IWANTE_BLEND_FRAMES, ANIM_PLAY_ONCE,
                                           FX32_ONE, 0);
                    mTextureSequence.SetFile(*(BTP_File *)gIwanteCloseLTextureSequenceFile.filePtr, ANIM_PLAY_ONCE,
                                             FX32_ONE, 0);
                } else {
                    mBlendAnmModel.SetAnim(*(BCA_File *)gIwanteDamageRAnimationFile.filePtr, IWANTE_BLEND_FRAMES, ANIM_PLAY_ONCE,
                                           FX32_ONE, 0);
                    mTextureSequence.SetFile(*(BTP_File *)gIwanteCloseRTextureSequenceFile.filePtr, ANIM_PLAY_ONCE,
                                             FX32_ONE, 0);
                }
                PlayBank3SoundAtPosition(SE_HAND_HIT, &mCamSpacePos);
                return 1;
            }

            {
                u8 x = sCompletionCount;
                u8 y = sHandsAlive;
                int side = mPartIdx;
                sHandsAlive = (u8)(y ^ side);
                sCompletionCount = (u8)(x + 1);
                sSpecialPatternThreshold = -IWANTE_SPECIAL_PATTERN_PICKS;
            }
            PlayBank3SoundAtPosition(SE_HAND_DEFEATED, &mCamSpacePos);
            SetState(&sHandDefeatState);
            return IWANTE_HIT_DEFEATED;
        }
    }
    return 0;
}

/* Hit volume for a hand at rest: sets the 0x2 bit of mdCcAcPos_c.flags (what it
 * means is not known here; SetPoundHitVolume clears it), radius and height
 * 0x64000 (100.0 each), and the volume's offset from the hand,
 * sHandHitVolumeOffset, to (0, 0x20000, -0x10000) = (0, 32.0, -16.0). */
void daIwante_c::SetRestHitVolume() {
    mdCcAcPos_c.flags |= DCC_CHAR_MOVEMENT;
    mdCcAcPos_c.radius = FX32_CONST(100);
    mdCcAcPos_c.height = FX32_CONST(100);
    sHandHitVolumeOffset[0] = 0;
    sHandHitVolumeOffset[1] = FX32_CONST(32);
    sHandHitVolumeOffset[2] = -FX32_CONST(16);
}

/* Counterpart of SetRestHitVolume, run every frame by the pattern 4 hand
 * handler: clears the 0x2 flags bit, radius 0x9c000 (156.0), height 0x164000 (356.0),
 * and the offset becomes (+0x55000 = +85.0 for hand 2, -85.0 otherwise;
 * -0xc0000 = -192.0; 0x80000 = 128.0). */
void daIwante_c::SetPoundHitVolume() {
    mdCcAcPos_c.flags &= ~DCC_CHAR_MOVEMENT;
    mdCcAcPos_c.radius = FX32_CONST(156);
    mdCcAcPos_c.height = FX32_CONST(356);
    if (mPartIdx == PART_HAND_2)
        sHandHitVolumeOffset[0] = FX32_CONST(85);
    else
        sHandHitVolumeOffset[0] = -FX32_CONST(85);
    sHandHitVolumeOffset[1] = -FX32_CONST(192);
    sHandHitVolumeOffset[2] = FX32_CONST(128);
}

/* Texture-pattern swap timer for a hand. mTexTimer counts down; at 0, if
 * mTexPhase is 0 the hand switches to the pattern in gIwanteOpenLTextureSequenceFile (hand
 * 2) / ae9c and mTexTimer is re-armed to 0x32 + 2 * (0..15) frames (50..80);
 * otherwise it switches back to ae3c / aebc for 8 frames. mTexPhase flips each
 * time. */
void daIwante_c::UpdateTexturePattern() {
    DecIfAbove0_Short(&mTexTimer);
    if (mTexTimer != 0)
        return;
    if (mTexPhase == 0) {
        if (mPartIdx == PART_HAND_2)
            mTextureSequence.SetFile(*(BTP_File *)gIwanteOpenLTextureSequenceFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE,
                                     0);
        else
            mTextureSequence.SetFile(*(BTP_File *)gIwanteOpenRTextureSequenceFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE,
                                     0);
        mTexTimer = (((unsigned int)RandomIntInternal(&gActorRng.value) >> 8) & IWANTE_BLINK_WAIT_RAND_MASK) * 2 + IWANTE_BLINK_WAIT_MIN_FRAMES;
    } else {
        if (mPartIdx == PART_HAND_2)
            mTextureSequence.SetFile(*(BTP_File *)gIwanteCloseLTextureSequenceFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE,
                                     0);
        else
            mTextureSequence.SetFile(*(BTP_File *)gIwanteCloseRTextureSequenceFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE,
                                     0);
        mTexTimer = IWANTE_UPDATE_TEXTURE_PATTERN_TEX_TIMER_FRAMES;
    }
    mTexPhase ^= 1;
}

/* Arm a hand's hit volume. Does nothing unless mStateWork1 is 0 and the animation
 * is on its first whole frame (currFrame >> 12 == 0). Then: vulnFlags gets
 * HIT_HAND_VULNERABLE | HIT_MEGA, mFlags is assigned 0x10000000 (dActor_c.h
 * lists that bit as profile-authored; what reads it is unknown), the 0x2 flags
 * bit is set, the
 * animation in gIwanteWaitLAnimationFile (hand 2) / ae44 is started, and mStateWork1
 * becomes 1. The pattern states only call the hit check once mStateWork1 is 1. */
void daIwante_c::BeginVulnerable() {
    if (mStateWork1 != 0) return;
    if ((unsigned short)(mBlendAnmModel.currFrame >> 0xc) != 0)
        return;
    mdCcAcPos_c.vulnFlags |= HIT_HAND_VULNERABLE | HIT_MEGA;
    mFlags = IWANTE_FLAGS_BASE;
    mdCcAcPos_c.flags |= DCC_CHAR_MOVEMENT;
    if (mPartIdx == PART_HAND_2) {
        mBlendAnmModel.SetAnim(*(BCA_File *)gIwanteWaitLAnimationFile.filePtr, IWANTE_BLEND_FRAMES, ANIM_LOOP, FX32_ONE, 0);
    } else {
        mBlendAnmModel.SetAnim(*(BCA_File *)gIwanteWaitRAnimationFile.filePtr, IWANTE_BLEND_FRAMES, ANIM_LOOP, FX32_ONE, 0);
    }
    mStateWork1 = 1;
}

/* Stand a hand down (the name only says it ends the hittable window; the
 * animation in ae54 / ae94 plays forward here, and SetLoweredPose plays
 * the same one reversed): starts the animation in gIwanteWaitEndLAnimationFile (hand 2) / ae94
 * with the texture pattern from ae3c / aebc, sets the animation speed to 0x1000
 * (1.0), clears the vulnFlags bits BeginVulnerable armed except
 * HIT_SPIN_OR_GROUND_POUND, and sets mFlags to 0. */
void daIwante_c::EndVulnerable() {
    if (mPartIdx == PART_HAND_2) {
        mBlendAnmModel.SetAnim(*(BCA_File *)gIwanteWaitEndLAnimationFile.filePtr, IWANTE_BLEND_FRAMES, ANIM_PLAY_ONCE, FX32_ONE, 0);
        mTextureSequence.SetFile(*(BTP_File *)gIwanteCloseLTextureSequenceFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
    } else {
        mBlendAnmModel.SetAnim(*(BCA_File *)gIwanteWaitEndRAnimationFile.filePtr, IWANTE_BLEND_FRAMES, ANIM_PLAY_ONCE, FX32_ONE, 0);
        mTextureSequence.SetFile(*(BTP_File *)gIwanteCloseRTextureSequenceFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
    }
    mBlendAnmModel.speed = FX32_ONE;
    {
        u32 *p = &mdCcAcPos_c.vulnFlags;
        *p = *p & (~(HIT_HAND_VULNERABLE | HIT_MEGA) | HIT_SPIN_OR_GROUND_POUND);
        mFlags = 0;
    }
}

/* Put a hand into its lowered pose: starts the animation in gIwanteWaitEndLAnimationFile
 * (hand 2) / ae94 with the texture pattern from ae2c / ae9c, disables the hand's
 * dBgW_Kc collision if it is enabled, loads the one in ae34 (hand 1) / ae1c with
 * the CLPS block from ov025, registers the two dBgW
 * callbacks and enables it. The animation then starts at its last frame
 * (GetFrameCount() - 1, as a 20.12 value) and runs backwards (speed -0x1000 =
 * -1.0). */
void daIwante_c::SetLoweredPose() {

    if (mPartIdx == PART_HAND_2) {
        mBlendAnmModel.SetAnim(*(BCA_File *)gIwanteWaitEndLAnimationFile.filePtr, IWANTE_BLEND_FRAMES, ANIM_PLAY_ONCE, FX32_ONE, 0);
        mTextureSequence.SetFile(*(BTP_File *)gIwanteOpenLTextureSequenceFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
    } else {
        mBlendAnmModel.SetAnim(*(BCA_File *)gIwanteWaitEndRAnimationFile.filePtr, IWANTE_BLEND_FRAMES, ANIM_PLAY_ONCE, FX32_ONE, 0);
        mTextureSequence.SetFile(*(BTP_File *)gIwanteOpenRTextureSequenceFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
    }

    if (mMeshCollider2.IsEnabled() != 0)
        mMeshCollider2.Disable();

    if (mPartIdx == PART_HAND_1) {
        mMeshCollider2.SetFile((KCL_File *)(gIwanteWaitRCollisionFile.filePtr), mClsnMat2, IWANTE_CLSN_SCALE,
                               mAngle.y, sIwanteClps0);
    } else {
        mMeshCollider2.SetFile((KCL_File *)(gIwanteWaitLCollisionFile.filePtr), mClsnMat2, IWANTE_CLSN_SCALE,
                               mAngle.y, sIwanteClps1);
    }

    mMeshCollider2.SetBeforeClsnCallback(&dBgW::UpdatePosWithTransform);
    mMeshCollider2.SetStoodOnCallback(&StoodOnCallback);
    mMeshCollider2.SetFilterByMoveDir();
    mMeshCollider2.Enable(this);

    {
        int n = mBlendAnmModel.GetFrameCount();
        mBlendAnmModel.currFrame = ((unsigned int)((n - 1) << 0x10)) >> 4;
        mBlendAnmModel.speed = -FX32_ONE;
    }
}

/* Body-side wait used by the pick states: sub-state 0 waits for both hands to have
 * reported in (sHandsReady == HANDS_BOTH), then clears it and moves to
 * sub-state 1. Returns 0 while waiting, 1 afterwards. */
int daIwante_c::WaitForHandsReady() {
    if (mSubState == 0) {
        if (sHandsReady != HANDS_BOTH) return 0;
        mSubState = 1;
        sHandsReady = 0;
    }
    return 1;
}

/* Phase check, called by hand states. Returns 0 while the hand is airborne
 * (mVertAccel != 0). If the phase is PHASE_REST and the hand is not already in
 * its waiting state (sHandWaitingState) it is moved into it and 3 is
 * returned. From the waiting state, once the phase is a pattern number, the hand
 * enters that pattern's state (4: b08c, 5: b0bc, 6: b0ec, 7: afec, 8: b01c,
 * 9: b04c) and the phase is returned. Otherwise 0. */
int daIwante_c::FollowPhase() {
    unsigned char m;
    if (mVertAccel != 0) return 0;
    m = sFightPhase;
    if (m == PHASE_REST) {
        if (mState != &sHandWaitingState) {
            SetState(&sHandWaitingState);
            return IWANTE_FOLLOW_ENTERED_WAIT;
        }
    }
    if ((unsigned char)(m + 0xfc) <= 5 /* m is PATTERN_4 .. PATTERN_9 */
        && mState == &sHandWaitingState) {
        if (m == PATTERN_4) {
            SetState(&sHandPattern4State);
            return sFightPhase;
        }
        if (m == PATTERN_5) {
            SetState(&sHandPattern5State);
            return sFightPhase;
        }
        if (m == PATTERN_6) {
            SetState(&sHandPattern6State);
            return sFightPhase;
        }
        if (m == PATTERN_7) {
            SetState(&sHandPattern7State);
            return sFightPhase;
        }
        if (m == PATTERN_8) {
            SetState(&sHandPattern8State);
            return sFightPhase;
        }
        if (m == PATTERN_9) {
            SetState(&sHandPattern9State);
            return sFightPhase;
        }
    }
    return 0;
}

/* Which depth band the closest player is in, by its mPos.z (no null check on the
 * player). Returns -0xc52000 (-3154.0) if Z is below that, else -0xb50000
 * (-2896.0) if Z is below that, else 0 if Z is at or above -0xa68000 (-2664.0),
 * else -0xa68000. The decision state tests for the first two values. */
int daIwante_c::GetPlayerDepthBand() {
    daPly_c *p = ClosestPlayer();
    Vector3 playerPos = p->mPos;
    int z = playerPos.z;
    if (z < -FX32_CONST(3154))
        return -FX32_CONST(3154);
    if (z < -FX32_CONST(2896))
        return -FX32_CONST(2896);
    if (z >= -FX32_CONST(2664))
        return 0;
    return -FX32_CONST(2664);
}

/* Landing effect. Calls dCamera_c::ShakeFromPoint on the camera (gCamera) with the hand's
 * position and `strength` (every caller in this file passes 0x7d0000 = 2000.0). Then, with
 * mPos.x/.z temporarily moved by 0x80000 (128.0) (X by -128.0 for hand 1, +128.0
 * otherwise; Z by +128.0), it spawns the huge landing dust at that shifted spot
 * and plays SE_LANDING at the object's own cached camera-space position
 * (mCamSpacePos, which the shift does not change), and restores the position. */
void daIwante_c::PoundGround(int strength) {
    gCamera->ShakeFromPoint(&mPos, strength);
    Vector3 saved = mPos;
    if (mPartIdx == PART_HAND_1)
        mPos.x -= FX32_CONST(128);
    else
        mPos.x += FX32_CONST(128);
    mPos.z += FX32_CONST(128);
    HugeLandingDust(true);
    PlayBank3SoundAtPosition(SE_LANDING, &mCamSpacePos);
    mPos = saved;
}

/* Keep a hand inside the arena. Bounds on mPos.x (the values are in units and
 * shifted << 12 here): hand 1 -800..900, hand 2 -900..800, each end widened by
 * 80 unless sHandsAlive is HANDS_BOTH (a hand is gone). mPos.z is held
 * between -0xf01000 (-3841.0) and -0x73a000 (-1850.0), the upper bound raised by
 * 0x8c000 (140.0) when a hand is gone. When a bound is hit the position is
 * clamped, mHorzSpeed is zeroed and 1 is returned; otherwise 0. */
int daIwante_c::ClampToArena() {
    int b1 = IWANTE_ARENA_X_EXTENT;
    int lo = -IWANTE_ARENA_X_EXTENT;
    int ip = mPartIdx;
    if (ip == PART_HAND_2) { b1 = IWANTE_ARENA_X_EXTENT_HAND_2; lo = -IWANTE_ARENA_X_EXTENT_HAND_2; }
    unsigned char flag = sHandsAlive;
    int v = mPos.x;
    if (flag != HANDS_BOTH) lo -= IWANTE_ARENA_X_WIDEN;
    lo = lo << 0xc;
    if (v < lo) {
        mPos.x = lo;
        mHorzSpeed = 0;
        return 1;
    }
    b1 = IWANTE_ARENA_X_EXTENT;
    if (ip == PART_HAND_1) b1 = IWANTE_ARENA_X_EXTENT_HAND_2;
    if (flag != HANDS_BOTH) b1 += IWANTE_ARENA_X_WIDEN;
    b1 = b1 << 0xc;
    if (v > b1) {
        mPos.x = b1;
        mHorzSpeed = 0;
        return 1;
    }
    int z = mPos.z;
    int n = IWANTE_ARENA_Z_MIN;
    if (z < n) {
        mPos.z = n;
        mHorzSpeed = 0;
        return 1;
    }
    n = IWANTE_ARENA_Z_MAX;
    if (flag != HANDS_BOTH) n += IWANTE_ARENA_Z_WIDEN;
    if (z > n) {
        mPos.z = n;
        mHorzSpeed = 0;
        return 1;
    }
    return 0;
}

/* Defeat state, run handler. After the animation passes whole frame 12 the
 * hand's mHorzSpeed is zeroed. When the animation finishes it spawns particles
 * 0x7c and 0x7d at the hand, a triple poof of dust, plays SE_DEFEAT_POOF and
 * marks the actor for destruction. */
int daIwante_c::HandDefeatExecute() {
    if (((unsigned int)(mBlendAnmModel.currFrame << 4) >> 0x10) > IWANTE_DEFEAT_STOP_FRAME) {
        mHorzSpeed = 0;
    }
    if (mBlendAnmModel.Finished() != 0) {
        Particle::System::NewSimple(kPtclEyerokDefeatA, mPos.x, mPos.y, mPos.z);
        Particle::System::NewSimple(kPtclEyerokDefeatB, mPos.x, mPos.y, mPos.z);
        {
            Vector3 v;
            v.x = mPos.x;
            v.y = mPos.y;
            v.z = mPos.z;
            TriplePoofDustAt(v);
        }
        PlayBank3SoundAtPosition(SE_DEFEAT_POOF, &mCamSpacePos);
        MarkForDestruction();
    }
    return 1;
}

/* Defeat state, enter handler: clears the work words, timer and sub-state, sets
 * mHorzSpeed to -0xa000 (-10.0) and starts the animation in gIwanteDeadLAnimationFile
 * (hand 2) / ae8c. */
int daIwante_c::HandDefeatEnter() {
    mStateWork0 = 0;
    mStateWork1 = 0;
    mTimer1 = 0;
    mSubState = 0;
    mHorzSpeed = -FX32_CONST(10);
    if (mPartIdx == PART_HAND_2) {
        mBlendAnmModel.SetAnim(*(BCA_File *)gIwanteDeadLAnimationFile.filePtr, IWANTE_BLEND_FRAMES, ANIM_PLAY_ONCE, FX32_ONE, 0);
    } else {
        mBlendAnmModel.SetAnim(*(BCA_File *)gIwanteDeadRAnimationFile.filePtr, IWANTE_BLEND_FRAMES, ANIM_PLAY_ONCE, FX32_ONE, 0);
    }
    return 1;
}

/* Pattern 9, hand run handler (the body picks pattern 9 when a hand is gone and
 * enough picks have passed). Sub-states:
 *   0  lowered pose (SetLoweredPose).
 *   1  aim: until mStateWork1 is set, the target is the closest player's
 *      position plus (0, 0, 0x3e8000 = 1000.0) rotated about Y by the angle from
 *      the hand to that position (a point 1000.0 further along that line, if
 *      angle 0 is +Z); the hand turns toward it (ApproachAngle with 2, 0x400,
 *      0x200), plays SE_ANIM_FRAME_0 on frame 0 of the animation and arms its hit
 *      volume there (SE_START_MOVING). Once armed it runs
 *      the hit check (1 -> sub-state 2) and walks at 0x37000 (55.0) per frame.
 *      Reaching the target (or an arena bound) stands it down -> 3.
 *   2  after a hit: when the animation finishes, stand down -> 3.
 *   3  when the animation finishes, swap the collision file and re-enable it -> 4.
 *   4  return to the rest position at 55.0 per frame, angle 0; on arrival the
 *      position is snapped and sCompletionCount is set to 2 -> 5.
 *   5  waits for the phase to leave PATTERN_9, then back to the waiting state. */
int daIwante_c::HandPattern9Execute() {
    Vector3 in, out;
    s16 ang;
    int r;

    switch (mSubState) {
    case P9_STEP_LOWER:
        SetLoweredPose();
        mSubState = P9_STEP_AIM;
        break;

    case P9_STEP_AIM:
        if (mStateWork1 == 0) {
            daPly_c *p = ClosestPlayer();
            if (p != 0) {
                Vector3 *pp = &p->mPos;
                mTargetPos.x = pp->x;
                mTargetPos.y = pp->y;
                mTargetPos.z = pp->z;

                in.x = 0;
                in.y = 0;
                in.z = 0;
                out.x = 0;
                out.y = 0;
                out.z = 0;
                in.z = FX32_CONST(1000);

                ang = Vec3_HorzAngle(&mPos, &mTargetPos);
                Matrix4x3_FromRotationY(&gScratchMtx, ang);
                MTX_MultVec43(&in, &gScratchMtx, &out);

                mTargetPos.x += out.x;
                mTargetPos.z += out.z;
            }

            if ((unsigned short)(mBlendAnmModel.currFrame >> 0xc) == 0)
                PlayBank3SoundAtPosition(SE_ANIM_FRAME_0, &mCamSpacePos);

            if ((unsigned short)(mBlendAnmModel.currFrame >> 0xc) == 0) {
                BeginVulnerable();
                PlayBank3SoundAtPosition(SE_START_MOVING, &mCamSpacePos);
            }

            ang = Vec3_HorzAngle(&mPos, &mTargetPos);
            ApproachAngle(&mAngle.y, ang, IWANTE_TURN_DIV, DEG(5.625), DEG(2.8125));
        }

        if (mStateWork1 == 1) {
            r = CheckAttacked();
            if (r != 0) {
                if (r == 1)
                    mSubState = P9_STEP_HIT;
                break;
            }
            Vec3_ApproachHorz(&mPos, &mTargetPos, FX32_CONST(55));
            if (ClampToArena() == 1 || Vec3_HorzDist(&mPos, &mTargetPos) <= FX32_CONST(55)) {
                EndVulnerable();
                mSubState = P9_STEP_RESTORE_COLLISION;
            }
        }
        break;

    /* case 3 body before case 2 to match ROM placement */
    case P9_STEP_RESTORE_COLLISION:
        if (mBlendAnmModel.Finished() != 0) {
            if (mMeshCollider2.IsEnabled() != 0)
                mMeshCollider2.Disable();
            if (mPartIdx == PART_HAND_1)
                mMeshCollider2.SetFile((KCL_File *)(gIwanteMoveRCollisionFile.filePtr), mClsnMat2, IWANTE_CLSN_SCALE,
                                       mAngle.y, sIwanteClps2);
            else
                mMeshCollider2.SetFile((KCL_File *)(gIwanteMoveLCollisionFile.filePtr), mClsnMat2, IWANTE_CLSN_SCALE,
                                       mAngle.y, sIwanteClps3);
            mMeshCollider2.SetBeforeClsnCallback(&dBgW::UpdatePosWithTransform);
            mMeshCollider2.SetStoodOnCallback(&StoodOnCallback);
            mMeshCollider2.SetFilterByMoveDir();
            mMeshCollider2.Enable(this);
            mSubState = P9_STEP_RETURN;
        }
        break;

    case P9_STEP_HIT:
        if (mBlendAnmModel.Finished() != 0) {
            EndVulnerable();
            mSubState = P9_STEP_RESTORE_COLLISION;
        }
        break;

    case P9_STEP_RETURN:
        SetRestHitVolume();
        ApproachAngle(&mAngle.y, 0, IWANTE_TURN_DIV, DEG(5.625), DEG(2.8125));
        Vec3_ApproachHorz(&mPos, &mRestPos, FX32_CONST(55));
        if (Vec3_HorzDist(&mPos, &mRestPos) <= FX32_CONST(55)) {
            mPos.x = mRestPos.x;
            mPos.y = mRestPos.y;
            mPos.z = mRestPos.z;
            sCompletionCount = IWANTE_BOTH_HANDS_DEFEATED;
            mAngle.y = 0;
            mSubState = P9_STEP_WAIT_PHASE_END;
        }
        break;

    case P9_STEP_WAIT_PHASE_END:
        if (sFightPhase != PATTERN_9)
            SetState(&sHandWaitingState);
        break;
    }
    return 1;
}

/* Pattern 9, hand enter handler: clears the work words, timer and sub-state. */
int daIwante_c::HandPattern9Enter() {
    mStateWork0 = 0;
    mStateWork1 = 0;
    mTimer1 = 0;
    mSubState = P9_STEP_LOWER;
    return 1;
}

/* Pattern 8, hand run handler: both hands move to the player's depth, then each
 * lands, then hops three more times (counted by mStateWork0). Sub-states:
 *   0  pick the target: the closest player's position with Z lowered by 0xc8000
 *      (200.0) and held within -3154.0..-1850.0; X is a fixed spot (820.0 when
 *      sHandsReady is 1, otherwise -370.0, and 242.0 further toward -X
 *      for hand 1); mPrevAngle.y is set to -0x4000 or 0x4000 (a quarter turn); Y is
 *      the rest height + 0x1c2000 (450.0). SE_START_MOVING. -> 1 (needs a player).
 *   1  fly there at 0x28000 (40.0) per frame; on arrival set this hand's bit in
 *      sPattern8Hands and wait for both bits; then mTimer1 = 10 frames (18
 *      for hand 2 when sHandsReady is 1, for hand 1 otherwise) and the
 *      target Y drops to rest height + 0x1a000 (26.0) -> 2.
 *   2  after the timer, close in at 0x32000 (50.0) per frame; on arrival the
 *      landing effect plays (2000.0) and mTimer1 = 15 -> 3.
 *   3  on mTimer1 == 1 the hand jumps (mSpeed.y 0x7c000 = 124.0, mVertAccel
 *      -0x14000 = -20.0, mHorzSpeed 0x1e000 = 30.0, mFlags 0x2000000, a
 *      profile-authored bit whose consumer is not recovered). On each landing the
 *      landing effect plays, mTimer1 = 15 and mStateWork0 counts it; after three
 *      -> 4, otherwise it stays here.
 *   4  at mTimer1 == 1 clear this hand's bit in sPattern8Hands and wait for
 *      both to be clear; then return toward the rest X/Z at 40.0 per frame; on
 *      arrival clear sHandsReady, snap to rest, sCompletionCount += 1
 *      -> 5.
 *   5  waits for the phase to leave PATTERN_8, then back to the waiting state. */
int daIwante_c::HandPattern8Execute() {

    switch (mSubState) {
    case P8_STEP_PICK_TARGET: {
        daPly_c *p = ClosestPlayer();
        if (p == 0)
            break;
        {
            Vector3 *pp = &p->mPos;
            mTargetPos.x = pp->x;
            mTargetPos.y = pp->y;
            mTargetPos.z = pp->z;
        }
        mTargetPos.z -= FX32_CONST(200);
        if (mTargetPos.z < -FX32_CONST(3154)) {
            mTargetPos.z = -FX32_CONST(3154);
        } else if (mTargetPos.z > -FX32_CONST(1850)) {
            mTargetPos.z = -FX32_CONST(1850);
        }
        if (sHandsReady == PART_HAND_1) {
            mPrevAngle.y = -DEG(90);
            mTargetPos.x = FX32_CONST(820);
            if (mPartIdx == PART_HAND_1) {
                mTargetPos.x -= FX32_CONST(242);
            }
        } else {
            mPrevAngle.y = DEG(90);
            mTargetPos.x = -FX32_CONST(370);
            if (mPartIdx == PART_HAND_1) {
                mTargetPos.x -= FX32_CONST(242);
            }
        }
        PlayBank3SoundAtPosition(SE_START_MOVING, &mCamSpacePos);
        mTargetPos.y = mRestPos.y + FX32_CONST(450);
        mSubState = P8_STEP_FLY;
        break;
    }
    case P8_STEP_FLY:
        ApproachLinear(mPos, mTargetPos, FX32_CONST(40));
        if (Vec3_Dist(&mPos, &mTargetPos) > FX32_CONST(40))
            break;
        mPos.x = mTargetPos.x;
        mPos.y = mTargetPos.y;
        mPos.z = mTargetPos.z;
        sPattern8Hands |= mPartIdx;
        if (sPattern8Hands != HANDS_BOTH)
            break;
        mTimer1 = IWANTE_ARRIVE_WAIT_FRAMES;
        if (sHandsReady == PART_HAND_1) {
            if (mPartIdx == PART_HAND_2)
                mTimer1 = IWANTE_LATE_HAND_WAIT_FRAMES;
        } else {
            if (mPartIdx == PART_HAND_1)
                mTimer1 = IWANTE_LATE_HAND_WAIT_FRAMES;
        }
        mTargetPos.y = mRestPos.y + FX32_CONST(26);
        mSubState = P8_STEP_CLOSE_IN;
        break;
    case P8_STEP_CLOSE_IN:
        if (mTimer1 != 0)
            break;
        ApproachLinear(mPos, mTargetPos, FX32_CONST(50));
        if (Vec3_Dist(&mPos, &mTargetPos) > FX32_CONST(50))
            break;
        mPos.x = mTargetPos.x;
        mPos.y = mTargetPos.y;
        mPos.z = mTargetPos.z;
        PoundGround(FX32_CONST(2000));
        mTimer1 = IWANTE_HOP_WAIT_FRAMES;
        mSubState = P8_STEP_HOP;
        break;
    case P8_STEP_HOP: {
        unsigned short st = mTimer1;
        if (st != 0) {
            if (st != 1)
                break;
            mSpeed.y = FX32_CONST(124);
            mVertAccel = -FX32_CONST(20);
            mHorzSpeed = FX32_CONST(30);
            mFlags = IWANTE_FLAGS_STEP;
            break;
        }
        if (mVertAccel == 0)
            break;
        if (mRestPos.y < mPos.y)
            break;
        mPos.y = mRestPos.y;
        mSpeed.y = 0;
        mVertAccel = 0;
        mHorzSpeed = 0;
        PoundGround(FX32_CONST(2000));
        mTimer1 = IWANTE_HOP_WAIT_FRAMES;
        mStateWork0 += 1;
        if (mStateWork0 < IWANTE_HOP_COUNT)
            mSubState = P8_STEP_HOP;
        else
            mSubState = P8_STEP_WAIT_OTHER_HAND;
        break;
    }
    case P8_STEP_WAIT_OTHER_HAND:
        if (mTimer1 == 1) {
            sPattern8Hands ^= mPartIdx;
        }
        if (sPattern8Hands != 0)
            break;
        Vec3_ApproachHorz(&mPos, &mRestPos, FX32_CONST(40));
        if (Vec3_HorzDist(&mPos, &mRestPos) > FX32_CONST(40))
            break;
        sHandsReady = 0;
        mPos.x = mRestPos.x;
        mPos.y = mRestPos.y;
        mPos.z = mRestPos.z;
        sCompletionCount += 1;
        mSubState = P8_STEP_WAIT_PHASE_END;
        break;
    case P8_STEP_WAIT_PHASE_END:
        if (sFightPhase == PATTERN_8)
            break;
        mFlags = 0;
        SetState(&sHandWaitingState);
        break;
    }
    return 1;
}

/* Pattern 8, hand enter handler: clears the work words, mTimer1,
 * sPattern8Hands and the sub-state. */
int daIwante_c::HandPattern8Enter() {
    mStateWork0 = 0;
    mStateWork1 = 0;
    mTimer1 = 0;
    sPattern8Hands = 0;
    mSubState = P8_STEP_PICK_TARGET;
    return 1;
}

/* Pattern 7, hand run handler. The hand whose number is in sHandsReady is
 * the one that moves; the other lowers and waits, hittable. Sub-states:
 *   0  selected hand: target = the closest player's position if there is one
 *      (otherwise the previous target is kept) with Z
 *      lowered by 200.0, X shifted by 0x58000 (88.0) (+ for hand 1, - for hand
 *      2), Z held within -3154.0..-1850.0; Y target = rest + 450.0;
 *      SE_START_MOVING -> 1. The other hand: once mTimer1 is 0, lowered pose
 *      -> 4.
 *   1  fly to the target at 40.0 per frame; on arrival set mFlags to 0x2000000 (a
 *      profile-authored bit, consumer not recovered), mTimer1 = 10 and the target Y
 *      becomes the rest height -> 2.
 *   2  after the timer, come down at 50.0 per frame; on arrival the landing
 *      effect plays, mTimer1 = 10 and the state moves on to 7. If the player is
 *      in no depth band (GetPlayerDepthBand == 0): mTimer1 = 0x24 (36) and, if
 *      the player is less than 0x400000 (1024.0) away horizontally, mPrevAngle.y is
 *      set to +-0x4000 toward the player's side and the hand starts a sideways
 *      run -> 3.
 *   3  sideways run: mHorzAccelStep grows (by 0x1a while mTimer1 is nonzero, by
 *      0x130 after, while it is below 0x2710) and mHorzSpeed is brought toward
 *      0x258000 (600.0) with that step. At an arena bound speed and angle are
 *      zeroed -> 7.
 *   4  the waiting hand: arm the hit volume, hit checks, texture swap; a hit that
 *      leaves it alive -> 5; once sCompletionCount is nonzero stand down -> 6.
 *   5  when the animation finishes, stand down -> 6.
 *   6  when the animation finishes, restore the hit volume and collision file,
 *      sCompletionCount += 1 -> 8.
 *   7  after mTimer1, return toward the rest X/Z at 40.0 per frame; on arrival
 *      clear this hand's bit in sHandsReady, snap to rest,
 *      sCompletionCount += 1 (and once more if a hand is gone) -> 8.
 *   8  waits for the phase to leave PATTERN_7, then back to the waiting state. */
int daIwante_c::HandPattern7Execute() {
    Vector3 v;

    switch (mSubState) {
    case P7_STEP_PICK_TARGET:
        if (sHandsReady == mPartIdx) {
            daPly_c *p = ClosestPlayer();
            if (p != 0) {
                Vector3 *pp = &p->mPos;
                mTargetPos.x = pp->x;
                mTargetPos.y = pp->y;
                mTargetPos.z = pp->z;
                mTargetPos.z -= FX32_CONST(200);
                if (mPartIdx == PART_HAND_1)
                    mTargetPos.x += FX32_CONST(88);
                else
                    mTargetPos.x -= FX32_CONST(88);
                if (mTargetPos.z < -FX32_CONST(3154))
                    mTargetPos.z = -FX32_CONST(3154);
                else if (mTargetPos.z > -FX32_CONST(1850))
                    mTargetPos.z = -FX32_CONST(1850);
            }
            PlayBank3SoundAtPosition(SE_START_MOVING, &mCamSpacePos);
            mTargetPos.y = mRestPos.y + FX32_CONST(450);
            mSubState = P7_STEP_FLY;
        } else if (mTimer1 == 0) {
            SetLoweredPose();
            mSubState = P7_STEP_WAIT_HITTABLE;
        }
        break;
    case P7_STEP_FLY:
        ApproachLinear(mPos, mTargetPos, FX32_CONST(40));
        if (Vec3_Dist(&mPos, &mTargetPos) <= FX32_CONST(40)) {
            mTimer1 = IWANTE_ARRIVE_WAIT_FRAMES;
            mFlags = IWANTE_FLAGS_STEP;
            mPos.x = mTargetPos.x;
            mPos.y = mTargetPos.y;
            mPos.z = mTargetPos.z;
            mTargetPos.y = mRestPos.y;
            mSubState = P7_STEP_DESCEND;
        }
        break;
    case P7_STEP_DESCEND:
        if (mTimer1 == 0)
            ApproachLinear(mPos, mTargetPos, FX32_CONST(50));
        if (Vec3_Dist(&mPos, &mTargetPos) <= FX32_CONST(50)) {
            PoundGround(FX32_CONST(2000));
            mPos.x = mTargetPos.x;
            mPos.y = mTargetPos.y;
            mPos.z = mTargetPos.z;
            mTimer1 = IWANTE_ARRIVE_WAIT_FRAMES;
            mSubState = P7_STEP_RETURN;
            if (GetPlayerDepthBand() == 0) {
                daPly_c *p = ClosestPlayer();
                if (p != 0) {
                    Vector3 *pp = &p->mPos;
                    v.x = pp->x;
                    v.y = pp->y;
                    v.z = pp->z;
                    mTimer1 = IWANTE_NEAR_PLAYER_WAIT_FRAMES;
                    if (Vec3_HorzDist(&mPos, &v) < FX32_CONST(1024)) {
                        if (v.x < mPos.x)
                            mPrevAngle.y = -DEG(90);
                        else
                            mPrevAngle.y = DEG(90);
                        mHorzAccelStep = 0;
                        mHorzSpeed = 0;
                        mSubState = P7_STEP_SIDEWAYS_RUN;
                    }
                }
            }
        }
        break;
    case P7_STEP_SIDEWAYS_RUN:
        if (mHorzAccelStep < IWANTE_HORZ_ACCEL_STEP_MAX) {
            if (mTimer1 != 0)
                mHorzAccelStep += IWANTE_ACCEL_STEP_SLOW;
            else
                mHorzAccelStep += IWANTE_ACCEL_STEP_FAST;
        }
        ApproachLinear(mHorzSpeed, FX32_CONST(600), mHorzAccelStep);
        if (ClampToArena() == 1) {
            mHorzSpeed = 0;
            mPrevAngle.y = 0;
            mSubState = P7_STEP_RETURN;
        }
        break;
    case P7_STEP_WAIT_HITTABLE:
        BeginVulnerable();
        if ((unsigned short)(mBlendAnmModel.currFrame >> 0xc) == 0)
            PlayBank3SoundAtPosition(SE_ANIM_FRAME_0, &mCamSpacePos);
        if (mStateWork1 == 1) {
            int r = CheckAttacked();
            UpdateTexturePattern();
            if (r != 0) {
                if (r == 1)
                    mSubState = P7_STEP_HIT;
                break;
            }
        }
        if (sCompletionCount != 0) {
            EndVulnerable();
            mSubState = P7_STEP_RESTORE;
        }
        break;
    case P7_STEP_HIT:
        if (mBlendAnmModel.Finished() != 0) {
            EndVulnerable();
            mSubState = P7_STEP_RESTORE;
        }
        break;
    case P7_STEP_RESTORE:
        if (mBlendAnmModel.Finished() != 0) {
            SetRestHitVolume();
            if (mMeshCollider2.IsEnabled() != 0)
                mMeshCollider2.Disable();
            if (mPartIdx == PART_HAND_1)
                mMeshCollider2.SetFile((KCL_File *)(gIwanteMoveRCollisionFile.filePtr), mClsnMat2, IWANTE_CLSN_SCALE,
                                       mAngle.y, sIwanteClps2);
            else
                mMeshCollider2.SetFile((KCL_File *)(gIwanteMoveLCollisionFile.filePtr), mClsnMat2, IWANTE_CLSN_SCALE,
                                       mAngle.y, sIwanteClps3);
            mMeshCollider2.SetBeforeClsnCallback(&dBgW::UpdatePosWithTransform);
            mMeshCollider2.SetStoodOnCallback(&StoodOnCallback);
            mMeshCollider2.SetFilterByMoveDir();
            mMeshCollider2.Enable(this);
            sCompletionCount += 1;
            mSubState = P7_STEP_WAIT_PHASE_END;
        }
        break;
    case P7_STEP_RETURN:
        if (mTimer1 == 0) {
            Vec3_ApproachHorz(&mPos, &mRestPos, FX32_CONST(40));
            if (Vec3_HorzDist(&mPos, &mRestPos) <= FX32_CONST(40)) {
                sHandsReady ^= mPartIdx;
                mPos.x = mRestPos.x;
                mPos.y = mRestPos.y;
                mPos.z = mRestPos.z;
                sCompletionCount += 1;
                if (sHandsAlive != HANDS_BOTH)
                    sCompletionCount += 1;
                mSubState = P7_STEP_WAIT_PHASE_END;
            }
        }
        break;
    case P7_STEP_WAIT_PHASE_END:
        if (sFightPhase != PATTERN_7) {
            mFlags = 0;
            SetState(&sHandWaitingState);
        }
        break;
    }
    return 1;
}

/* Pattern 7, hand enter handler: clears the work words, timer and sub-state. */
int daIwante_c::HandPattern7Enter() {
    mStateWork0 = 0;
    mStateWork1 = 0;
    mTimer1 = 0;
    mSubState = P7_STEP_PICK_TARGET;
    return 1;
}

/* Pattern 6, hand run handler. Like pattern 7 without the descent: the selected
 * hand (sHandsReady == mPartIdx) walks level to a target and may run
 * sideways; the other hand lowers and waits, hittable. Sub-states:
 *   0  selected hand: target = the closest player's position if there is one
 *      (otherwise the previous target is kept), Z lowered
 *      by 200.0 and held within -3154.0..-1850.0; if that Z is above -2664.0, X
 *      is pulled toward 0 (from X < 0: +450.0 for hand 1, +300.0 for hand 2; from
 *      X >= 0: -300.0 for hand 1, -450.0 for hand 2). SE_START_MOVING -> 1. The
 *      other hand: once mTimer1 is 0, lowered pose -> 3.
 *   1  walk at 0x28000 (40.0) per frame; on arrival -> 6, unless the player is in
 *      no depth band, in which case the same 36-frame wait and sideways-run
 *      decision as pattern 7 sub-state 2 applies (-> 2).
 *   2  sideways run (pattern 7, sub-state 3) -> 6 at an arena bound.
 *   3  the waiting hand: arm the hit volume, hit checks, texture swap; a hit that
 *      leaves it alive -> 4; once sCompletionCount is nonzero stand down -> 5.
 *   4  when the animation finishes, stand down -> 5.
 *   5  when the animation finishes, restore the hit volume and collision file,
 *      sCompletionCount += 1 -> 7.
 *   6  return toward the rest X/Z at 40.0 per frame; on arrival clear this hand's
 *      bit in sHandsReady, snap to rest, sCompletionCount += 1 (and
 *      once more if a hand is gone) -> 7.
 *   7  waits for the phase to leave PATTERN_6, then back to the waiting state. */
int daIwante_c::HandPattern6Execute() {
    Vector3 v;

    switch (mSubState) {
    case P6_STEP_PICK_TARGET:
        if (sHandsReady == mPartIdx) {
            daPly_c *p = ClosestPlayer();
            if (p != 0) {
                Vector3 *pp = &p->mPos;
                mTargetPos.x = pp->x;
                mTargetPos.y = pp->y;
                mTargetPos.z = pp->z;
                mTargetPos.z -= FX32_CONST(200);
                if (mTargetPos.z < -FX32_CONST(3154))
                    mTargetPos.z = -FX32_CONST(3154);
                else if (mTargetPos.z > -FX32_CONST(1850))
                    mTargetPos.z = -FX32_CONST(1850);
            }
            if (mTargetPos.z > -FX32_CONST(2664)) {
                if (mTargetPos.x < 0) {
                    if (mPartIdx == PART_HAND_1)
                        mTargetPos.x += FX32_CONST(450);
                    else
                        mTargetPos.x += FX32_CONST(300);
                } else {
                    if (mPartIdx == PART_HAND_1)
                        mTargetPos.x -= FX32_CONST(300);
                    else
                        mTargetPos.x -= FX32_CONST(450);
                }
            }
            PlayBank3SoundAtPosition(SE_START_MOVING, &mCamSpacePos);
            mSubState = P6_STEP_WALK;
        } else if (mTimer1 == 0) {
            SetLoweredPose();
            mSubState = P6_STEP_WAIT_HITTABLE;
        }
        break;
    case P6_STEP_WALK:
        Vec3_ApproachHorz(&mPos, &mTargetPos, FX32_CONST(40));
        if (Vec3_HorzDist(&mPos, &mTargetPos) <= FX32_CONST(40)) {
            mSubState = P6_STEP_RETURN;
            if (GetPlayerDepthBand() == 0) {
                daPly_c *p = ClosestPlayer();
                if (p != 0) {
                    Vector3 *pp = &p->mPos;
                    v.x = pp->x;
                    v.y = pp->y;
                    v.z = pp->z;
                    mTimer1 = IWANTE_HAND_PATTERN6_EXECUTE_TIMER1_FRAMES;
                    if (Vec3_HorzDist(&mPos, &v) < FX32_CONST(1024)) {
                        if (v.x < mPos.x)
                            mPrevAngle.y = -DEG(90);
                        else
                            mPrevAngle.y = DEG(90);
                        mHorzAccelStep = 0;
                        mHorzSpeed = 0;
                        mSubState = P6_STEP_SIDEWAYS_RUN;
                    }
                }
            }
        }
        break;
    case P6_STEP_SIDEWAYS_RUN:
        if (mHorzAccelStep < IWANTE_HORZ_ACCEL_STEP_MAX) {
            if (mTimer1 != 0)
                mHorzAccelStep += IWANTE_ACCEL_STEP_SLOW;
            else
                mHorzAccelStep += IWANTE_ACCEL_STEP_FAST;
        }
        ApproachLinear(mHorzSpeed, FX32_CONST(600), mHorzAccelStep);
        if (ClampToArena() == 1) {
            mHorzSpeed = 0;
            mPrevAngle.y = 0;
            mSubState = P6_STEP_RETURN;
        }
        break;
    case P6_STEP_WAIT_HITTABLE:
        BeginVulnerable();
        if ((unsigned short)(mBlendAnmModel.currFrame >> 0xc) == 0)
            PlayBank3SoundAtPosition(SE_ANIM_FRAME_0, &mCamSpacePos);
        if (mStateWork1 == 1) {
            int r = CheckAttacked();
            UpdateTexturePattern();
            if (r != 0) {
                if (r == 1)
                    mSubState = P6_STEP_HIT;
                break;
            }
        }
        if (sCompletionCount != 0) {
            EndVulnerable();
            mSubState = P6_STEP_RESTORE;
        }
        break;
    case P6_STEP_HIT:
        if (mBlendAnmModel.Finished() != 0) {
            EndVulnerable();
            mSubState = P6_STEP_RESTORE;
        }
        break;
    case P6_STEP_RESTORE:
        if (mBlendAnmModel.Finished() != 0) {
            SetRestHitVolume();
            if (mMeshCollider2.IsEnabled() != 0)
                mMeshCollider2.Disable();
            if (mPartIdx == PART_HAND_1)
                mMeshCollider2.SetFile((KCL_File *)(gIwanteMoveRCollisionFile.filePtr), mClsnMat2, IWANTE_CLSN_SCALE,
                                       mAngle.y, sIwanteClps2);
            else
                mMeshCollider2.SetFile((KCL_File *)(gIwanteMoveLCollisionFile.filePtr), mClsnMat2, IWANTE_CLSN_SCALE,
                                       mAngle.y, sIwanteClps3);
            mMeshCollider2.SetBeforeClsnCallback(&dBgW::UpdatePosWithTransform);
            mMeshCollider2.SetStoodOnCallback(&StoodOnCallback);
            mMeshCollider2.SetFilterByMoveDir();
            mMeshCollider2.Enable(this);
            sCompletionCount += 1;
            mSubState = P6_STEP_WAIT_PHASE_END;
        }
        break;
    case P6_STEP_RETURN:
        Vec3_ApproachHorz(&mPos, &mRestPos, FX32_CONST(40));
        if (Vec3_HorzDist(&mPos, &mRestPos) <= FX32_CONST(40)) {
            sHandsReady ^= mPartIdx;
            mPos.x = mRestPos.x;
            mPos.y = mRestPos.y;
            mPos.z = mRestPos.z;
            sCompletionCount += 1;
            if (sHandsAlive != HANDS_BOTH)
                sCompletionCount += 1;
            mSubState = P6_STEP_WAIT_PHASE_END;
        }
        break;
    case P6_STEP_WAIT_PHASE_END:
        if (sFightPhase != PATTERN_6)
            SetState(&sHandWaitingState);
        break;
    }
    return 1;
}

/* Pattern 6, hand enter handler: clears the work words, timer and sub-state. */
int daIwante_c::HandPattern6Enter() {
    mStateWork0 = 0;
    mStateWork1 = 0;
    mTimer1 = 0;
    mSubState = P6_STEP_PICK_TARGET;
    return 1;
}

/* Pattern 5, hand run handler: the selected hand hops once while the other waits,
 * hittable. Sub-states:
 *   0  after mTimer1: the selected hand jumps (mSpeed.y 0x64000 = 100.0,
 *      mVertAccel -0xa000 = -10.0, mFlags 0x2000000) -> 1; the other hand takes
 *      the lowered pose -> 2.
 *   1  on landing: snap to rest, landing effect, sCompletionCount += 1 (and
 *      once more if a hand is gone) -> 5.
 *   2  the waiting hand: once armed and sCompletionCount is nonzero, after
 *      more than 0x14 (20) frames it stands down -> 4; while that counter runs
 *      (and otherwise) the hit volume is armed, hit checks and texture swap run
 *      on the frames they apply, and a hit that leaves it alive -> 3.
 *   3  when the animation finishes, stand down -> 4.
 *   4  when the animation finishes, restore the hit volume and collision file,
 *      sCompletionCount += 1 -> 5.
 *   5  waits for the phase to leave PATTERN_5, then back to the waiting state. */
int daIwante_c::HandPattern5Execute() {

    switch (mSubState) {
    case P5_STEP_HOP:
        if (mTimer1 != 0)
            break;
        if (sHandsReady == mPartIdx) {
            mVertAccel = -FX32_CONST(10);
            mSpeed.y = FX32_CONST(100);
            mFlags = IWANTE_FLAGS_STEP;
            mSubState = P5_STEP_LAND;
        } else {
            SetLoweredPose();
            mSubState = P5_STEP_WAIT_HITTABLE;
        }
        break;

    case P5_STEP_LAND:
        if (mVertAccel == 0)
            break;
        if (mRestPos.y < mPos.y)
            break;
        mPos.y = mRestPos.y;
        mSpeed.y = 0;
        mVertAccel = 0;
        PoundGround(FX32_CONST(2000));
        sCompletionCount += 1;
        if (sHandsAlive != HANDS_BOTH)
            sCompletionCount += 1;
        mSubState = P5_STEP_WAIT_PHASE_END;
        break;

    case P5_STEP_WAIT_HITTABLE:
        if (mStateWork1 == 1) {
            if (sCompletionCount != 0) {
                if (mStateWork0 > IWANTE_HITTABLE_WAIT_FRAMES) {
                    mStateWork0 = 0;
                    EndVulnerable();
                    mSubState = P5_STEP_RESTORE;
                    break;
                }
                mStateWork0 += 1;
            }
        }

        if ((unsigned short)(mBlendAnmModel.currFrame >> 0xc) == 0) {
            PlayBank3SoundAtPosition(SE_ANIM_FRAME_0, &mCamSpacePos);
        }

        BeginVulnerable();

        if (mStateWork1 != 1)
            break;

        UpdateTexturePattern();
        {
            int r = CheckAttacked();
            if (r == 0)
                break;
            if (r == 1) {
                mSubState = P5_STEP_HIT;
            }
        }
        break;

    case P5_STEP_HIT:
        if (mBlendAnmModel.Finished() == 0)
            break;
        EndVulnerable();
        mSubState = P5_STEP_RESTORE;
        break;

    case P5_STEP_RESTORE:
        if (mBlendAnmModel.Finished() == 0)
            break;
        SetRestHitVolume();
        if (mMeshCollider2.IsEnabled() != 0)
            mMeshCollider2.Disable();

        if (mPartIdx == PART_HAND_1) {
            mMeshCollider2.SetFile((KCL_File *)(gIwanteMoveRCollisionFile.filePtr), mClsnMat2, IWANTE_CLSN_SCALE,
                                   mAngle.y, sIwanteClps2);
        } else {
            mMeshCollider2.SetFile((KCL_File *)(gIwanteMoveLCollisionFile.filePtr), mClsnMat2, IWANTE_CLSN_SCALE,
                                   mAngle.y, sIwanteClps3);
        }

        mMeshCollider2.SetBeforeClsnCallback(&dBgW::UpdatePosWithTransform);
        mMeshCollider2.SetStoodOnCallback(&StoodOnCallback);
        mMeshCollider2.SetFilterByMoveDir();
        mMeshCollider2.Enable(this);

        sCompletionCount += 1;
        mSubState = P5_STEP_WAIT_PHASE_END;
        break;

    case P5_STEP_WAIT_PHASE_END:
        if (sFightPhase == PATTERN_5)
            break;
        mFlags = 0;
        SetState(&sHandWaitingState);
        break;
    }

    return 1;
}

/* Pattern 5, hand enter handler: clears the work words, timer and sub-state. */
int daIwante_c::HandPattern5Enter() {
    mStateWork0 = 0;
    mStateWork1 = 0;
    mTimer1 = 0;
    mSubState = P5_STEP_HOP;
    return 1;
}

/* Pattern 4, hand run handler: the hands take turns hopping in place. It first
 * calls FollowPhase (twice), whose phase check moves the hand back to
 * its waiting state when the phase returns to PHASE_REST. If the first call
 * returns nonzero and the second does not return 4 the hand stands down
 * (mFlags = 0, SetRestHitVolume) and returns; as the code reads, the first
 * call returns 3 right after it moves the hand to the waiting state and the
 * second then returns 0, so that is the path taken when the phase is
 * PHASE_REST. Otherwise SetPoundHitVolume is applied
 * every frame. Sub-state 0: the hand whose number is in sHandsReady
 * jumps (mSpeed.y 0x64000 = 100.0, mVertAccel -0x14000 = -20.0) -> 1.
 * Sub-state 1: on landing, snap to rest, landing effect, clear this hand's bit
 * in sHandsReady -> 0. */
int daIwante_c::HandPattern4Execute() {
    if (FollowPhase() != 0 && FollowPhase() != PATTERN_4) {
        mFlags = 0;
        SetRestHitVolume();
        return 1;
    }
    SetPoundHitVolume();
    switch (mSubState) {
    case P4_STEP_HOP:
        if (sHandsReady == mPartIdx) {
            mVertAccel = -FX32_CONST(20);
            mSpeed.y = FX32_CONST(100);
            mSubState++;
        }
        break;
    case P4_STEP_LAND:
        if (mVertAccel != 0) {
            if (mRestPos.y >= mPos.y) {
                mPos.y = mRestPos.y;
                mSpeed.y = 0;
                mVertAccel = 0;
                PoundGround(FX32_CONST(2000));
                if ((sHandsReady & mPartIdx) != 0)
                    sHandsReady ^= mPartIdx;
                mSubState = P4_STEP_HOP;
            }
        }
        break;
    }
    return 1;
}

/* Pattern 4, hand enter handler: clears the work words, timer and sub-state. */
int daIwante_c::HandPattern4Enter() {
    mStateWork0 = 0;
    mStateWork1 = 0;
    mTimer1 = 0;
    mSubState = P4_STEP_HOP;
    return 1;
}

/* Waiting state, run handler for a hand. When FollowPhase has just sent
 * the hand into a pattern, this hand's bit is XORed into sHandsReady (so
 * once both hands have done it the mask reads HANDS_BOTH, which the body-side
 * wait in WaitForHandsReady looks for); with a hand gone, both bits are forced
 * on. */
int daIwante_c::HandWaitingExecute() {
    int r = FollowPhase();
    if (r != 0) {
        sHandsReady ^= mPartIdx;
        if (sHandsAlive != HANDS_BOTH) {
            sHandsReady |= HANDS_BOTH;
        }
    }
    return 1;
}

/* Waiting state, enter handler for a hand: clears the work words, timer and
 * sub-state. */
int daIwante_c::HandWaitingEnter() {
    mStateWork0 = 0;
    mStateWork1 = 0;
    mTimer1 = 0;
    mSubState = 0;
    return 1;
}

/* Rise state, hand run handler (the first state a hand runs). Until the phase is
 * PHASE_RISE it only waits, with the animation held at speed 0. Then: animation
 * speed 0x1000 (1.0), a hop (hand 1: mSpeed.y 0x2d000 = 45.0, mVertAccel
 * -0x2000 = -2.0; hand 2: 0xa000 = 10.0 and -0x800 = -0.5), SE_START_MOVING. The
 * hand moves toward its rest X/Z at 0x14000 (20.0) per frame; on landing it is
 * snapped to rest height and the landing effect plays. Once it has landed, is
 * within 20.0 of the rest X/Z and the animation has finished, its collision is
 * enabled, its bit is ORed into sHandsReady and it enters the waiting
 * state (sHandWaitingState). */
int daIwante_c::HandRiseExecute() {
    if (mStateWork0 == 0) {
        if (sFightPhase == PHASE_RISE) {
            mBlendAnmModel.speed = FX32_ONE;
            if (mPartIdx == PART_HAND_1) {
                mSpeed.y = FX32_CONST(45);
                mVertAccel = -FX32_CONST(2);
            } else {
                mSpeed.y = FX32_CONST(10);
                mVertAccel = -FX32_CONST(0.5);
            }
            mStateWork0 = 1;
            PlayBank3SoundAtPosition(SE_START_MOVING, &mCamSpacePos);
        }
        return 1;
    }

    Vec3_ApproachHorz(&mPos, &mRestPos, FX32_CONST(20));
    if (mVertAccel != 0) {
        int v = mRestPos.y;
        if (v >= mPos.y) {
            mPos.y = v;
            mSpeed.y = 0;
            mVertAccel = 0;
            PoundGround(FX32_CONST(2000));
        }
    }

    if (mVertAccel == 0 && Vec3_HorzDist(&mPos, &mRestPos) <= FX32_CONST(20) &&
        mBlendAnmModel.Finished()) {
        mMeshCollider2.Enable(this);
        sHandsReady |= mPartIdx;
        SetState(&sHandWaitingState);
    }
    return 1;
}

/* Rise state, hand enter handler: starts the animation in gIwanteWakeUpLAnimationFile
 * (hand 2) / ae7c with the texture pattern from ae3c / aebc, freezes it
 * (speed 0) and clears the work words. */
int daIwante_c::HandRiseEnter() {
    if (mPartIdx == PART_HAND_2) {
        mBlendAnmModel.SetAnim(*(BCA_File *)gIwanteWakeUpLAnimationFile.filePtr, IWANTE_BLEND_FRAMES, ANIM_PLAY_ONCE, FX32_ONE, 0);
        mTextureSequence.SetFile(*(BTP_File *)gIwanteCloseLTextureSequenceFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
    } else {
        mBlendAnmModel.SetAnim(*(BCA_File *)gIwanteWakeUpRAnimationFile.filePtr, IWANTE_BLEND_FRAMES, ANIM_PLAY_ONCE, FX32_ONE, 0);
        mTextureSequence.SetFile(*(BTP_File *)gIwanteCloseRTextureSequenceFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
    }
    mBlendAnmModel.speed = 0;
    mStateWork0 = 0;
    mStateWork1 = 0;
    return 1;
}

/* Body state while a pattern runs (enter handler BodyPatternRunningEnter). If both
 * hands are gone (sHandsAlive == 0) it sets mTimer2 = 100 and enters the
 * talk state (sBodyTalkState). Otherwise, once the completion count
 * sCompletionCount is 2 or more it sets PHASE_REST and returns to the decision
 * state (sBodyDecisionState). */
int daIwante_c::BodyPatternRunningExecute() {
    if (sHandsAlive == 0) {
        mTimer2 = IWANTE_BODY_PATTERN_RUNNING_EXECUTE_TIMER2_FRAMES;
        SetState(&sBodyTalkState);
        return 1;
    }
    if (sCompletionCount >= IWANTE_NUM_HANDS) {
        sFightPhase = PHASE_REST;
        SetState(&sBodyDecisionState);
    }
    return 1;
}

/* Body state while a pattern runs, enter handler: clears the work words, timer
 * and sub-state. */
int daIwante_c::BodyPatternRunningEnter() {
    mStateWork0 = 0;
    mStateWork1 = 0;
    mTimer1 = 0;
    mSubState = 0;
    return 1;
}

/* Pattern 9, body run handler. Once WaitForHandsReady reports that the hands
 * are in, resets mPickCount and sPickedHandToggle and enters the
 * pattern-running state (sBodyPatternRunningState). No hand is picked. */
s32 daIwante_c::BodyPattern9Execute() {
    s32 r = WaitForHandsReady();
    if (r == 0) {
        return 1;
    }
    mPickCount = 0;
    sPickedHandToggle = 0;
    SetState(&sBodyPatternRunningState);
    return 1;
}

/* Pattern 9, body enter handler: clears the work words, timer and sub-state. */
int daIwante_c::BodyPattern9Enter() {
    mStateWork0 = 0;
    mStateWork1 = 0;
    mTimer1 = 0;
    mSubState = 0;
    return 1;
}

/* Pattern 8, body run handler. Once WaitForHandsReady reports that the hands are
 * in, picks sHandsReady from the top bit of a random number (0: hand 2,
 * 1: hand 1), resets mPickCount and enters the pattern-running state
 * (sBodyPatternRunningState). */
int daIwante_c::BodyPattern8Execute() {
    if (WaitForHandsReady() == 0)
        return 1;
    if ((((unsigned int)RandomIntInternal(&gActorRng.value) >> 0x1f) & 1) == 0)
        sHandsReady = PART_HAND_2;
    else
        sHandsReady = PART_HAND_1;
    mPickCount = 0;
    SetState(&sBodyPatternRunningState);
    return 1;
}

/* Pattern 8, body enter handler: clears the work words, timer and sub-state. */
int daIwante_c::BodyPattern8Enter() {
    mStateWork0 = 0;
    mStateWork1 = 0;
    mTimer1 = 0;
    mSubState = 0;
    return 1;
}

/* Pattern 7, body run handler. Once WaitForHandsReady reports that the hands are
 * in, picks the hand: with both alive it alternates using the low bit of
 * sPickedHandToggle (0: hand 2, 1: hand 1), otherwise it is the surviving hand;
 * then mPickCount += 1, the toggle flips and the body enters the
 * pattern-running state (sBodyPatternRunningState). The pattern 5 and 6 body handlers
 * (BodyPattern5Execute, BodyPattern6Execute) have identical code. */
s32 daIwante_c::BodyPattern7Execute() {
    s32 r = WaitForHandsReady();
    if (r == 0) return 1;
    if (sHandsAlive == HANDS_BOTH) {
        if (!(sPickedHandToggle & 1)) sHandsReady = PART_HAND_2;
        else sHandsReady = PART_HAND_1;
    } else {
        sHandsReady = sHandsAlive;
    }
    mPickCount += 1;
    sPickedHandToggle += 1;
    sPickedHandToggle &= 1;
    SetState(&sBodyPatternRunningState);
    return 1;
}

/* Pattern 7, body enter handler: clears the work words, timer and sub-state. */
int daIwante_c::BodyPattern7Enter() {
    mStateWork0 = 0;
    mStateWork1 = 0;
    mTimer1 = 0;
    mSubState = 0;
    return 1;
}

/* Pattern 6, body run handler; the same pick as BodyPattern7Execute. */
s32 daIwante_c::BodyPattern6Execute() {
    s32 r = WaitForHandsReady();
    if (r == 0) return 1;
    if (sHandsAlive == HANDS_BOTH) {
        if (!(sPickedHandToggle & 1)) sHandsReady = PART_HAND_2;
        else sHandsReady = PART_HAND_1;
    } else {
        sHandsReady = sHandsAlive;
    }
    mPickCount += 1;
    sPickedHandToggle += 1;
    sPickedHandToggle &= 1;
    SetState(&sBodyPatternRunningState);
    return 1;
}

/* Pattern 6, body enter handler: clears the work words, timer and sub-state. */
int daIwante_c::BodyPattern6Enter() {
    mStateWork0 = 0;
    mStateWork1 = 0;
    mTimer1 = 0;
    mSubState = 0;
    return 1;
}

/* Pattern 5, body run handler; the same pick as BodyPattern7Execute. */
s32 daIwante_c::BodyPattern5Execute() {
    s32 r = WaitForHandsReady();
    if (r == 0) return 1;
    if (sHandsAlive == HANDS_BOTH) {
        if (!(sPickedHandToggle & 1)) sHandsReady = PART_HAND_2;
        else sHandsReady = PART_HAND_1;
    } else {
        sHandsReady = sHandsAlive;
    }
    mPickCount += 1;
    sPickedHandToggle += 1;
    sPickedHandToggle &= 1;
    SetState(&sBodyPatternRunningState);
    return 1;
}

/* Pattern 5, body enter handler: like the others, but mTimer1 starts at 30. */
int daIwante_c::BodyPattern5Enter() {
    mStateWork0 = 0;
    mStateWork1 = 0;
    mTimer1 = IWANTE_BODY_PATTERN5_ENTER_TIMER1_FRAMES;
    mSubState = 0;
    return 1;
}

/* Pattern 4, body run handler: keeps the hands hopping while the player stays in
 * the far band. After WaitForHandsReady reports the hands are in: once
 * mTimer1 (30 frames) is 0 and the player is no longer in the -3154.0 band
 * (GetPlayerDepthBand returns something else), then, when no hand is mid-hop
 * (sHandsReady == 0), it sets PHASE_REST, mTimer2 = 30 and returns to
 * the decision state. Whenever no hand is mid-hop it also picks the next one:
 * with both alive hand 1 first, then alternating (mStateWork0 flips between 0
 * and 1); with one gone, that one. */
int daIwante_c::BodyPattern4Execute() {
    if (WaitForHandsReady() == 0)
        return 1;
    if (mTimer1 == 0) {
        if (GetPlayerDepthBand() != -FX32_CONST(3154)) {
            if (sHandsReady == 0) {
                sFightPhase = PHASE_REST;
                mTimer2 = IWANTE_BODY_PATTERN4_EXECUTE_TIMER2_FRAMES;
                SetState(&sBodyDecisionState);
            }
            return 1;
        }
    }
    if (sHandsReady == 0) {
        if (sHandsAlive == HANDS_BOTH) {
            if (mStateWork0 == 0)
                sHandsReady = PART_HAND_1;
            else
                sHandsReady = PART_HAND_2;
        } else {
            sHandsReady = sHandsAlive;
        }
        mStateWork0 += 1;
        mStateWork0 &= 1;
    }
    return 1;
}

/* Pattern 4, body enter handler: like the others, but mTimer1 starts at 30. */
int daIwante_c::BodyPattern4Enter() {
    mStateWork0 = 0;
    mStateWork1 = 0;
    mTimer1 = IWANTE_BODY_PATTERN4_ENTER_TIMER1_FRAMES;
    mSubState = 0;
    return 1;
}

/* Decision state, run handler (the body's idle state between patterns). If both
 * hands are gone it sets mTimer2 = 100 and enters the talk state. It waits for a
 * player and for mTimer2 to be 0, then resets the completion count
 * (sCompletionCount) and the hand mask (sHandsReady), takes a coin flip
 * from the top bit of a random number, and chooses the next pattern:
 *   player's Z below -3154.0             -> PATTERN_4 (body state b0dc)
 *   mPickCount > sSpecialPatternThreshold + 3 -> PATTERN_8 (b00c) with both hands
 *                                           alive, otherwise PATTERN_9 (b02c);
 *                                           with both alive abe4 flips between
 *                                           1 and 0, otherwise it is set to -3
 *   player in the -2896.0 band           -> PATTERN_5 (afcc)
 *   coin flip 0 / 1                      -> PATTERN_7 (affc) / PATTERN_6 (afdc)
 * It enters the matching body state and sets sFightPhase to the pattern
 * number, which is what the hands follow (FollowPhase). */
int daIwante_c::BodyDecisionExecute() {
    daPly_c *p = ClosestPlayer();
    int coinFlip;
    int v;

    if (sHandsAlive == 0) {
        mTimer2 = IWANTE_BODY_DECISION_EXECUTE_TIMER2_FRAMES;
        SetState(&sBodyTalkState);
        return 1;
    }

    if (p == 0 || mTimer2 != 0)
        return 1;

    coinFlip = ((unsigned int)RandomIntInternal(&gActorRng.value) >> 31) & 1;

    sCompletionCount = 0;
    sHandsReady = 0;
    v = GetPlayerDepthBand();
    if (v == -FX32_CONST(3154)) {
        sFightPhase = PATTERN_4;
        SetState(&sBodyPattern4State);
        return 1;
    }

    if (mPickCount > sSpecialPatternThreshold + IWANTE_SPECIAL_PATTERN_PICKS) {
        if (sHandsAlive == HANDS_BOTH) {
            sSpecialPatternThreshold++;
            sSpecialPatternThreshold &= 1;
            sFightPhase = PATTERN_8;
            SetState(&sBodyPattern8State);
        } else {
            sSpecialPatternThreshold = -IWANTE_SPECIAL_PATTERN_PICKS;
            sFightPhase = PATTERN_9;
            SetState(&sBodyPattern9State);
        }
        return 1;
    }

    v = GetPlayerDepthBand();
    if (v == -FX32_CONST(2896)) {
        sFightPhase = PATTERN_5;
        SetState(&sBodyPattern5State);
        return 1;
    }

    if (coinFlip == 0) {
        sFightPhase = PATTERN_7;
        SetState(&sBodyPattern7State);
    } else {
        sFightPhase = PATTERN_6;
        SetState(&sBodyPattern6State);
    }
    return 1;
}

/* Decision state, enter handler: clears the work words, timer and sub-state. */
int daIwante_c::BodyDecisionEnter() {
    mStateWork0 = 0;
    mStateWork1 = 0;
    mTimer1 = 0;
    mSubState = 0;
    return 1;
}

/* Talk state, run handler (enter handler BodyTalkEnter). Used twice: before
 * the fight (both hands alive, once they have risen) and after it (both gone).
 * Waits for mTimer2. On the first frame it sets the camera flag
 * (dCamera_c::SetFlag_3), remembers the closest player in mTalkPlayer and locks it
 * with SetNoControlState(5, -1, 0). From then on the camera's look-at (+0x80) and
 * position (+0x8c) are moved (Camera_EaseOutToward) to the body's position + (0,
 * 0x100000, 0) = 256.0 up, and + (0x10000, 0x100000, 0x564000) = (16.0, 256.0,
 * 1380.0). With both hands alive it also waits for sHandsReady ==
 * HANDS_BOTH. mStateWork1 0: shows the message (MSG_BEFORE_FIGHT, or
 * MSG_AFTER_FIGHT with the music volume turned down) from a point
 * (0, +50.0, -50.0) from the body, and on success sets mStateWork1 = 1 and plays
 * SE_TALK_STARTED. mStateWork1 1: when the player's talk state goes negative
 * (the message is over) camera flag 8 is cleared and Message::EndTalk runs.
 * Then, before the fight, music 0x2d is loaded and the body enters the decision
 * state; after it, the music volume is restored, the loaded music is stopped and
 * the body spawns its star (UntrackAndSpawnStar at (0, -1500.0, -3660.0), with
 * the id and tracking state from InitResources) and marks itself for
 * destruction. */
int daIwante_c::BodyTalkExecute() {
    struct Vector3 v1, v2, in, out, star;
    dCamera_c* cam;
    int msgid;

    if (mTimer2) return 1;

    cam = gCamera;
    if (mSubState == 0) {
        cam->SetFlag_3();
        mTalkPlayer = ClosestPlayer();
        if (mTalkPlayer != 0)
            mTalkPlayer->SetNoControlState(PLAYER_NOCTRL_WATCH_EVENT, -1, 0);
        mSubState = 1;
    } else {
        v1.x = mPos.x;
        v1.y = mPos.y;
        v1.z = mPos.z;
        v2.x = mPos.x;
        v2.y = mPos.y;
        v2.z = mPos.z;
        v1.y += FX32_CONST(256);
        v2.x += FX32_CONST(16);
        v2.y += FX32_CONST(256);
        v2.z += FX32_CONST(1380);
        Camera_EaseOutToward(cam, &cam->lookAt, &v1);
        Camera_EaseOutToward(cam, &cam->pos, &v2);
    }

    if (sHandsAlive == HANDS_BOTH) {
        if (sHandsReady != HANDS_BOTH) return 1;
    }

    if (mStateWork1 == 0) {
        if (mTalkPlayer != 0) {
            in.x = 0; in.y = 0; in.z = 0;
            out.x = 0; out.y = 0; out.z = 0;
            in.y = FX32_CONST(50);
            in.z = -FX32_CONST(50);

            Matrix4x3_FromRotationY(&gScratchMtx, 0);
            MTX_MultVec43(&in, &gScratchMtx, &out);

            out.x += mPos.x;
            out.y += mPos.y;
            out.z += mPos.z;

            msgid = MSG_BEFORE_FIGHT;
            if (sHandsAlive == 0) {
                msgid = MSG_AFTER_FIGHT;
                Sound::ChangeMusicVolume(SOUND_VOLUME_DUCKED, FX32_CONST(21.4));
            }

            mTalkPlayer->mStateFlags |= PLAYER_SF_RELEASE_NO_CONTROL;
            Message::PrepareTalk();
            if (mTalkPlayer->ShowMessage(*this, msgid, &out, 0, 0) == 1) {
                mStateWork1 = 1;
                PlayBank3SoundAtPosition(SE_TALK_STARTED, &mCamSpacePos);
            }
        }
    } else {
        if (mTalkPlayer != 0) {
            if (mTalkPlayer->GetTalkState() < 0) {
                cam->mFlags &= ~CAMERA_FLAG_SCRIPT_HOLD;
                Message::EndTalk();
                if (sHandsAlive == HANDS_BOTH) {
                    Sound::LoadAndSetMusic_Layer3(NCS_BGM_BOSS);
                    Sound_SetRange4();
                    SetState(&sBodyDecisionState);
                } else {
                    Sound::ChangeMusicVolume(SOUND_VOLUME_MAX, FX32_CONST(21.4));
                    Sound::StopLoadedMusic_Layer3();
                    Sound_SetRange0();
                    star.x = 0;
                    star.y = -FX32_CONST(1500);
                    star.z = -FX32_CONST(3660);
                    UntrackAndSpawnStar(mStarTracked, mStarId, star, IWANTE_STAR_SPAWN_HOW);
                    MarkForDestruction();
                }
            }
        }
    }
    return 1;
}

/* Talk state, enter handler: disables the body's collision (mMeshCollider2) if it
 * is enabled, then clears the work words, timer and sub-state. */
int daIwante_c::BodyTalkEnter() {
    if (mMeshCollider2.IsEnabled() != 0) {
        mMeshCollider2.Disable();
    }
    mStateWork0 = 0;
    mStateWork1 = 0;
    mTimer1 = 0;
    mSubState = 0;
    return 1;
}

/* Dormant state, run handler (the body's first state). Each frame that the body
 * is on screen (mFlags bit 0x8, "off screen", is clear), the closest player's
 * mPos.y (read as playerPos + 4, with playerPos = player + 0x5c = mPos.x) is below
 * -0x300000 (-768.0) and its mPos.z (playerPos + 8) is below -0xd70000
 * (-3440.0), sCompletionCount is incremented. When it exceeds 2 it is reset to
 * 0, the phase becomes PHASE_RISE and the body enters the talk state
 * (sBodyTalkState). */
int daIwante_c::BodyDormantExecute() {
    /* The Vector3 copy owns the 0x10-byte frame; copied from p->mPos
       directly instead of through pos, it is 4 bytes shorter. */
    daPly_c *p = ClosestPlayer();
    if (p != 0) {
        const Vector3 *pos = &p->mPos;
        Vector3 playerPos = *pos;
        if (playerPos.y < -FX32_CONST(768)) {
            if (!IsOffScreen(this) && playerPos.z < -FX32_CONST(3440))
                sCompletionCount += 1;
        }
    }
    if (sCompletionCount > IWANTE_NUM_HANDS) {
        sCompletionCount = 0;
        sFightPhase = PHASE_RISE;
        SetState(&sBodyTalkState);
    }
    return 1;
}

/* Dormant state, enter handler: does nothing. */
int daIwante_c::BodyDormantEnter() {
    return 1;
}

/* Install a state. `pv` points at a descriptor made of two pointer-to-member
 * pairs (8 bytes each: enter handler at +0, run handler at +8, filled in by
 * __sinit_ov066_0211a418). It is stored in mState (+0x48c) and the enter handler
 * is called on the object unless that first word is null. */
int daIwante_c::SetState(void *pv) {
    mState = (EyerokState *)pv;
    if (mState->enter == 0)
        return 1;
    return (this->*mState->enter)();
}

/* Refresh the collision matrix mClsnMat2 from the object (rotation about Y by
 * mAngle.y, translation = position) and hand it to dBgW_KcMbg::Transform. */
void daIwante_c::UpdateCollisionMatrix() {
    Matrix4x3_FromRotationY(&mClsnMat2, mAngle.y);
    mClsnMat2.t.x = mPos.x;
    mClsnMat2.t.y = mPos.y;
    mClsnMat2.t.z = mPos.z;
    mMeshCollider2.Transform(mClsnMat2, mAngle.y);
}

/* Refresh the model matrices. The matrix is a translation of mPos >> 3 rotated
 * by mAngle.x/.y/.z and is stored in mModel2 (the body) or mBlendAnmModel (a hand).
 * A hand above its rest height also gets a drop shadow: a matrix at mPos.x
 * +0x64000 (+100.0; -100.0 for hand 1), mPos.y - 0x8000 (8.0 lower), mPos.z +
 * 0xa0000 (160.0), each >> 3, passed to dActor_c::DropShadowRadHeight with
 * radius 0x140000 (320.0) and height 0x258000 (600.0). */
void daIwante_c::UpdateModelMatrices() {
    Vector3 v;
    Vec3_Asr(&v, &mPos, IWANTE_POS_SHIFT);
    Matrix4x3_FromTranslation(&gScratchMtx, v.x, v.y, v.z);
    Matrix4x3_ApplyInPlaceToRotationXYZExt(&gScratchMtx, mAngle.x, mAngle.y, mAngle.z);
    if (mPartIdx == PART_MAIN)
        mModel2.mat4x3 = gScratchMtx;
    else
        mBlendAnmModel.mat4x3 = gScratchMtx;
    if (mPartIdx == PART_MAIN)
        return;
    if (mRestPos.y >= mPos.y)
        return;
    {
        int d;
        if (mPartIdx == PART_HAND_2)
            d = FX32_CONST(100);
        else
            d = -FX32_CONST(100);
        Matrix4x3_FromTranslation(&gScratchMtx, (mPos.x + d) >> 3, (mPos.y - FX32_CONST(8)) >> 3,
                                  (mPos.z + FX32_CONST(160)) >> 3);
    }
    mShadowMtx = gScratchMtx;
    DropShadowRadHeight(mShadowModel, mShadowMtx, FX32_CONST(320), FX32_CONST(600), IWANTE_SHADOW_ALPHA);
}

/* Disables the collision if it is still enabled; the body (mPartIdx 0) alone
 * then releases the 22 shared files InitResources loaded: 3 models, 4 texture
 * patterns, 10 animations and 5 collision files. */
int daIwante_c::CleanupResources() {
    if (mMeshCollider2.IsEnabled())
        mMeshCollider2.Disable();
    if (mPartIdx == PART_MAIN) {
        gIwanteDummyModelFile.Release();
        gIwanteRhandModelFile.Release();
        gIwanteLhandModelFile.Release();
        gIwanteCloseRTextureSequenceFile.Release();
        gIwanteOpenRTextureSequenceFile.Release();
        gIwanteCloseLTextureSequenceFile.Release();
        gIwanteOpenLTextureSequenceFile.Release();
        gIwanteDamageLAnimationFile.Release();
        gIwanteDamageRAnimationFile.Release();
        gIwanteDeadLAnimationFile.Release();
        gIwanteDeadRAnimationFile.Release();
        gIwanteWaitEndLAnimationFile.Release();
        gIwanteWaitEndRAnimationFile.Release();
        gIwanteWaitLAnimationFile.Release();
        gIwanteWaitRAnimationFile.Release();
        gIwanteWakeUpLAnimationFile.Release();
        gIwanteWakeUpRAnimationFile.Release();
        gIwanteCollisionFile.Release();
        gIwanteMoveLCollisionFile.Release();
        gIwanteMoveRCollisionFile.Release();
        gIwanteWaitLCollisionFile.Release();
        gIwanteWaitRCollisionFile.Release();
    }
    return 1;
}

/* daIwante_c::OnPendingDestroy -- vtable slot 12. The ROM body is empty: the
 * override exists only to occupy the slot. */
void daIwante_c::OnPendingDestroy() {}

/* Body: draws mModel2, only during PHASE_DORMANT. Hands: not drawn during
 * PHASE_DORMANT; afterwards the texture pattern is updated from the model data
 * and mBlendAnmModel is drawn. */
int daIwante_c::Render() {
    if (mPartIdx == PART_MAIN) {
        if (sFightPhase == PHASE_DORMANT) {
            mModel2.Render(0);
        }
        return 1;
    }
    if (sFightPhase == PHASE_DORMANT) return 1;
    mTextureSequence.dExtAnmTexPat_c::Update(mBlendAnmModel.data);
    mBlendAnmModel.Render(0);
    return 1;
}

/* Issue (or re-issue) one dust particle at a slot position. The reference
 * parameter is what makes the call re-read the slot's x after Behavior's
 * nonzero test; passing mDustPos[i].x directly reuses the tested register. */
static inline u32 NewDust(u32 handle, u32 id, const Vector3 &pos) {
    return Particle::System::New(handle, id, pos.x, pos.y, pos.z, 0, 0);
}

/* Per frame, for all three parts: count mTimer1 and mTimer2 down, then run the
 * current state's run handler (the second pointer-to-member of the descriptor
 * mState points at). Then the dust burst: while mDustCounter is nonzero, on each
 * even value a position near the object is written into
 * mDustPos[mDustCounter >> 1] (sideways spread when mAngle.y is nonzero, otherwise
 * a random X and +25.0 in Z, rising by mDustCounter * 10 + 35 units; in the
 * defeat state a different random spread, Z randomised too, and +150.0 up), and every frame all
 * nonzero slots have particles 0x13a and 0x13b (re)issued. The counter then goes
 * up by one, and past 0x26 the slots are cleared and it returns to 0. After that
 * the body refreshes its matrices and collision and returns. A hand also sets
 * mRestPos.y to mSpawnPos.y + 0x8000 (8.0), runs UpdatePos(0), moves its hit cylinder
 * (mdCcAcPos_c) to its position plus sHandHitVolumeOffset, refreshes matrices and
 * collision, clears its hit results, re-registers it (Update links it into the
 * collision list) and advances both animations. */
/* Vtable slot 6. Callees whose ROM symbols carry by-value or reference
 * class parameters keep their literal mangled extern "C" spellings. */
int daIwante_c::Behavior() {
    DecIfAbove0_Short(&mTimer1);
    DecIfAbove0_Short(&mTimer2);

    if (mState->run)
        (this->*mState->run)();

    if (mDustCounter != 0) {
        if ((mDustCounter & 1) == 0) {
            int rnd = RandomIntInternal(&gActorRng.value);
            int idx = mDustCounter >> 1;
            Vector3 vin;
            Vector3 vout;
            mDustPos[idx].x = mPos.x;
            mDustPos[idx].y = mPos.y;
            mDustPos[idx].z = mPos.z;
            vin.x = 0;
            vin.y = 0;
            vin.z = 0;
            vout.x = 0;
            vout.y = 0;
            vout.z = 0;
            if (mState != &sHandDefeatState) {
                if (mAngle.y != 0) {
                    vin.z = (IWANTE_DUST_Z_CENTER - (((rnd >> 8) & IWANTE_DUST_Z_RAND_MASK) << 2)) << 12;
                    Matrix4x3_FromRotationY(&gScratchMtx, (s16)(mAngle.y - DEG(90)));
                    MTX_MultVec43(&vin, &gScratchMtx, &vout);
                    mDustPos[idx].x += vout.x;
                    mDustPos[idx].z += vout.z;
                } else {
                    if (((rnd >> 16) & 1) == 0)
                        mDustPos[idx].x += (((rnd >> 8) & IWANTE_DUST_SIDE_RAND_MASK) * IWANTE_DUST_SIDE_STEP) << 12;
                    else
                        mDustPos[idx].x -= (((rnd >> 8) & IWANTE_DUST_SIDE_RAND_MASK) * IWANTE_DUST_SIDE_STEP) << 12;
                    mDustPos[idx].z += FX32_CONST(25);
                }
                mDustPos[idx].y += ((mDustCounter * IWANTE_DUST_RISE_PER_PUFF) + IWANTE_DUST_BASE_HEIGHT) << 12;
            } else {
                if (mAngle.y != 0) {
                    vin.z = (IWANTE_DUST_Z_CENTER - (((rnd >> 8) & IWANTE_DUST_Z_RAND_MASK) << 2)) << 12;
                    Matrix4x3_FromRotationY(&gScratchMtx, (s16)(mAngle.y - DEG(90)));
                    MTX_MultVec43(&vin, &gScratchMtx, &vout);
                    mDustPos[idx].x += vout.x;
                    mDustPos[idx].z += vout.z;
                } else {
                    int a = ((rnd >> 24) & IWANTE_DEATH_DUST_RAND_MASK) * IWANTE_DEATH_DUST_STEP;
                    int b = ((rnd >> 16) & IWANTE_DEATH_DUST_RAND_MASK) * IWANTE_DEATH_DUST_STEP;
                    mDustPos[idx].z -= FX32_CONST(100);
                    mDustPos[idx].x += (IWANTE_DEATH_DUST_CENTER - a) << 12;
                    mDustPos[idx].z += (IWANTE_DEATH_DUST_CENTER - b) << 12;
                }
                mDustPos[idx].y += FX32_CONST(150);
            }
        }

        for (int i = 0; i < IWANTE_NUM_DUST_PUFFS; i++) {
            if (mDustPos[i].x != 0 || mDustPos[i].y != 0 || mDustPos[i].z != 0) {
                mDustParticle1[i] = NewDust(mDustParticle1[i], IWANTE_DUST_PARTICLE_A, mDustPos[i]);
                mDustParticle2[i] = NewDust(mDustParticle2[i], IWANTE_DUST_PARTICLE_B, mDustPos[i]);
            }
        }

        mDustCounter++;
        if (mDustCounter > IWANTE_DUST_CYCLE_FRAMES) {
            mDustCounter = 0;
            for (int j = 0; j < IWANTE_NUM_DUST_PUFFS; j++) {
                mDustPos[j].x = 0;
                mDustPos[j].y = 0;
                mDustPos[j].z = 0;
            }
        }
    }

    if (mPartIdx == PART_MAIN) {
        UpdateModelMatrices();
        if (mMeshCollider2.IsEnabled() != 0)
            UpdateCollisionMatrix();
        return 1;
    }

    {
        mRestPos.y = mSpawnPos.y + FX32_CONST(8);
        UpdatePos(0);
        mdCcAcPos_c.pos.x = mPos.x;
        mdCcAcPos_c.pos.y = mPos.y;
        mdCcAcPos_c.pos.z = mPos.z;
        Vector3 vrel(sHandHitVolumeOffset[0], sHandHitVolumeOffset[1], sHandHitVolumeOffset[2]);
        mdCcAcPos_c.SetPosRelativeToActor(vrel);
        UpdateModelMatrices();
        if (mMeshCollider2.IsEnabled() != 0)
            UpdateCollisionMatrix();
        mdCcAcPos_c.Clear();
        mdCcAcPos_c.dCc_c::Update();
        mBlendAnmModel.Advance();
        mTextureSequence.Advance();
    }
    return 1;
}

/* mPartIdx comes from the low byte of param1 (0xff, or anything above 2, means
 * the body); mStarId from param1 bits 12..15; TrackStar(mStarId, 2) is stored in
 * mStarTracked. The body loads every shared file and the hands bind their model
 * and texture patterns; a hand also initialises its shadow cylinder and a hit
 * cylinder (radius and height 0x64000 = 100.0, flags 0x200002, vulnFlags 0, offset
 * sHandHitVolumeOffset). The dust slots are cleared and mTerminalVelocity is
 * -0x64000 (-100.0).
 * Body: mPos.z -= 0x7c000 (124.0) and the result is the rest position; it spawns
 * hand 1 (param1 1) at X + 0x193000 (403.0) and hand 2 (param1 2) at X -
 * 0x18c000 (396.0), keeping their uniqueIDs; resets the shared state
 * (sPickedHandToggle = 0, ae08 = 0, ae0c = 0, abe4 = 1, ae04 = PHASE_DORMANT,
 * abe0 = HANDS_BOTH); loads and enables its own collision; mTimer2 = 100; enters
 * the dormant state (sBodyDormantState).
 * Hand: the rest and spawn positions are set from the position, then the rest X
 * moves 0x31f000 (799.0) toward -X (hand 1) or +X (hand 2) and the rest Z
 * 0x32000 (50.0) toward -Z; the matching collision file is loaded;
 * mHitPoints = IWANTE_HAND_HIT_POINTS; sPattern8Hands = 0; it enters the rise state
 * (sHandRiseState). */
int daIwante_c::InitResources() {
    Vector3 v;
    Vector3 w;

    mPartIdx = param1 & IWANTE_PART_IDX_PARAM_MASK;
    if (mPartIdx == IWANTE_PART_IDX_UNSET)
        mPartIdx = 0;
    mStarId = (param1 >> IWANTE_STAR_ID_PARAM_SHIFT) & IWANTE_STAR_ID_PARAM_MASK;
    mStarTracked = TrackStar(mStarId, IWANTE_STAR_MARKER_TYPE);
    if (mPartIdx > PART_HAND_2)
        mPartIdx = 0;

    switch (mPartIdx) {
    case 0:
        mModel2.SetFile(dExtSimpleModel_c::LoadFile(gIwanteDummyModelFile), 1, -1);
        dExtSimpleModel_c::LoadFile(gIwanteRhandModelFile);
        dExtSimpleModel_c::LoadFile(gIwanteLhandModelFile);
        dExtAnmTexPat_c::LoadFile(gIwanteCloseRTextureSequenceFile);
        dExtAnmTexPat_c::LoadFile(gIwanteOpenRTextureSequenceFile);
        dExtAnmTexPat_c::LoadFile(gIwanteCloseLTextureSequenceFile);
        dExtAnmTexPat_c::LoadFile(gIwanteOpenLTextureSequenceFile);
        dExtFrameCtrl_c::LoadFile(gIwanteDamageLAnimationFile);
        dExtFrameCtrl_c::LoadFile(gIwanteDamageRAnimationFile);
        dExtFrameCtrl_c::LoadFile(gIwanteDeadLAnimationFile);
        dExtFrameCtrl_c::LoadFile(gIwanteDeadRAnimationFile);
        dExtFrameCtrl_c::LoadFile(gIwanteWaitEndLAnimationFile);
        dExtFrameCtrl_c::LoadFile(gIwanteWaitEndRAnimationFile);
        dExtFrameCtrl_c::LoadFile(gIwanteWaitLAnimationFile);
        dExtFrameCtrl_c::LoadFile(gIwanteWaitRAnimationFile);
        dExtFrameCtrl_c::LoadFile(gIwanteWakeUpLAnimationFile);
        dExtFrameCtrl_c::LoadFile(gIwanteWakeUpRAnimationFile);
        dBgW_Kc::LoadFile(gIwanteCollisionFile);
        dBgW_Kc::LoadFile(gIwanteMoveLCollisionFile);
        dBgW_Kc::LoadFile(gIwanteMoveRCollisionFile);
        dBgW_Kc::LoadFile(gIwanteWaitLCollisionFile);
        dBgW_Kc::LoadFile(gIwanteWaitRCollisionFile);
        break;
    case 1:
        if (mBlendAnmModel.SetFile((BMD_File *)gIwanteRhandModelFile.filePtr, 1, -1) == 0)
            return 0;
        dExtAnmTexPat_c::Prepare(*(BMD_File *)gIwanteRhandModelFile.filePtr,
                                 *(BTP_File *)gIwanteCloseRTextureSequenceFile.filePtr);
        dExtAnmTexPat_c::Prepare(*(BMD_File *)gIwanteRhandModelFile.filePtr,
                                 *(BTP_File *)gIwanteOpenRTextureSequenceFile.filePtr);
        break;
    case PART_HAND_2:
        if (mBlendAnmModel.SetFile((BMD_File *)gIwanteLhandModelFile.filePtr, 1, -1) == 0)
            return 0;
        dExtAnmTexPat_c::Prepare(*(BMD_File *)gIwanteLhandModelFile.filePtr,
                                 *(BTP_File *)gIwanteCloseLTextureSequenceFile.filePtr);
        dExtAnmTexPat_c::Prepare(*(BMD_File *)gIwanteLhandModelFile.filePtr,
                                 *(BTP_File *)gIwanteOpenLTextureSequenceFile.filePtr);
        break;
    }

    if (mPartIdx != PART_MAIN) {
        mShadowModel.InitCylinder();
        w.x = sHandHitVolumeOffset[0];
        w.y = sHandHitVolumeOffset[1];
        w.z = sHandHitVolumeOffset[2];
        mdCcAcPos_c.Init(this, w, FX32_CONST(100), FX32_CONST(100), DCC_CHAR_MOVEMENT | DCC_ENEMY, 0);
    }

    for (int i = 0; i < IWANTE_NUM_DUST_PUFFS; i++) {
        mDustPos[i].x = 0;
        mDustPos[i].y = 0;
        mDustPos[i].z = 0;
    }

    mTerminalVelocity = -FX32_CONST(100);
    mHandUniqueID1 = 0;
    mHandUniqueID2 = 0;

    if (mPartIdx == PART_MAIN) {
        dActor_c *r;
        mPos.z -= FX32_CONST(124);
        mRestPos.x = mPos.x;
        mRestPos.y = mPos.y;
        mRestPos.z = mPos.z;
        v.x = mPos.x;
        v.y = mPos.y;
        v.z = mPos.z;
        v.x += FX32_CONST(403);
        r = dActor_c::Spawn(ACTOR_IWANTE, 1, v, 0, mAreaId, -1);
        if (r != 0)
            mHandUniqueID1 = r->uniqueID;
        v.x = mPos.x;
        v.x -= FX32_CONST(396);
        r = dActor_c::Spawn(ACTOR_IWANTE, PART_HAND_2, v, 0, mAreaId, -1);
        if (r != 0)
            mHandUniqueID2 = r->uniqueID;
        sPickedHandToggle = 0;
        sCompletionCount = 0;
        sHandsReady = 0;
        sSpecialPatternThreshold = 1;
        sFightPhase = PHASE_DORMANT;
        sHandsAlive = HANDS_BOTH;
        mMeshCollider2.SetFile((KCL_File *)(gIwanteCollisionFile.filePtr), mClsnMat2, IWANTE_CLSN_SCALE,
                               mAngle.y, sIwanteClps4);
        mMeshCollider2.SetBeforeClsnCallback(&dBgW::UpdatePosWithTransform);
        mMeshCollider2.SetStoodOnCallback(&StoodOnCallback);
        mMeshCollider2.Enable(this);
        mTimer2 = IWANTE_INIT_RESOURCES_TIMER2_FRAMES;
        SetState(&sBodyDormantState);
    } else {
        mRestPos.x = mPos.x;
        mRestPos.y = mPos.y;
        mRestPos.z = mPos.z;
        mSpawnPos.x = mPos.x;
        mSpawnPos.y = mPos.y;
        mSpawnPos.z = mPos.z;
        if (mPartIdx == PART_HAND_1) {
            mMeshCollider2.SetFile((KCL_File *)(gIwanteMoveRCollisionFile.filePtr), mClsnMat2, IWANTE_CLSN_SCALE,
                                   mAngle.y, sIwanteClps2);
            mRestPos.x -= FX32_CONST(799);
        } else {
            mMeshCollider2.SetFile((KCL_File *)(gIwanteMoveLCollisionFile.filePtr), mClsnMat2, IWANTE_CLSN_SCALE,
                                   mAngle.y, sIwanteClps3);
            mRestPos.x += FX32_CONST(799);
        }
        mMeshCollider2.SetBeforeClsnCallback(&dBgW::UpdatePosWithTransform);
        mMeshCollider2.SetStoodOnCallback(&StoodOnCallback);
        mMeshCollider2.SetFilterByMoveDir();
        mRestPos.z -= FX32_CONST(50);
        mHitPoints = IWANTE_HAND_HIT_POINTS;
        sPattern8Hands = 0;
        SetState(&sHandRiseState);
    }
    return 1;
}

int daIwante_c::OnAimedAtWithEgg() {
    return FX32_CONST(40);
}

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* Redundant with the declaration near the top of this file. Kept only so the
   declaration-agreement vote stays at unsigned char (the ldrb/blo loads of
   this byte in daIwante_c::BodyPatternRunningExecute and here prove it unsigned) against decl_common.h's
   signed char, which is the wrong one. */
extern unsigned char sCompletionCount;

/* Something stood on mMeshCollider2 while the fight is still dormant: when
   the closest player is past the trigger depth, bump the shared count. */
void daIwante_c::OnStoodOn(dActor_c *other) {
    if (sFightPhase != PHASE_DORMANT)
        return;
    if (other == 0)
        return;
    daPly_c *player = ClosestPlayer();
    if (player == 0)
        return;
    Vector3 playerPos = player->mPos;
    if (playerPos.z < -FX32_CONST(3193))
        sCompletionCount++;
}

/* dBgW stood-on veneer: drops the collider and forwards the touching actor
   to the owner's OnStoodOn. long_calls is scoped to this one function: the
   pooled `ldr ip,[pc,#8]; bx ip` absolute tail-call it needs is a
   file-global pragma, and leaving it on for the functions above would
   change their call emission. */
#pragma long_calls on
void daIwante_c::StoodOnCallback(dBgW *collider, dActor_c *owner, dActor_c *other) {
    static_cast<daIwante_c *>(owner)->OnStoodOn(other);
}
#pragma long_calls off

daIwante_c *daIwante_c_classInit(void) {
    return new daIwante_c();
}

/* ---- the static initializer's objects. __sinit_d_a_iwante.cpp, emitted from
 * these definitions at the bottom of the file, constructs the 22 resource
 * handles (3 model, 10 animation, 4 texture-sequence, 5 collision) and
 * registers each with its destructor through __register_global_object, then copies the
 * 38 pointer-to-member records into the 19 state descriptors. The record
 * and descriptor definitions are in the initializer's own order; the 22
 * handles are in the order it constructs them. Each handle's constructor and
 * destructor are its class's (ModelFile, AnimFile, TexSeqFile or ClsnFile),
 * and the register call is the runtime's own __register_global_object. */

/* The 38 pointer-to-member records are ROM
 * data this unit only names. A member-pointer initializer is not static here:
 * mwccarm would emit a runtime copy for each record and grow __sinit past the
 * ROM's 0x7a8 bytes, so the records keep their ROM bytes and the initializer
 * copies from them. The first word is the handler, the second the
 * pointer-adjustor word (0). */
extern EyerokPMF sHandPattern4ExecutePmf;
extern EyerokPMF sHandWaitingExecutePmf;
extern EyerokPMF sBodyPatternRunningExecutePmf;
extern EyerokPMF sHandPattern9ExecutePmf;
extern EyerokPMF sHandRiseExecutePmf;
extern EyerokPMF sHandDefeatEnterPmf;
extern EyerokPMF sHandPattern8ExecutePmf;
extern EyerokPMF sHandPattern8EnterPmf;
extern EyerokPMF sBodyPattern8ExecutePmf;
extern EyerokPMF sHandPattern4EnterPmf;
extern EyerokPMF sBodyPatternRunningEnterPmf;
extern EyerokPMF sHandRiseEnterPmf;
extern EyerokPMF sBodyDormantExecutePmf;
extern EyerokPMF sBodyDormantEnterPmf;
extern EyerokPMF sBodyPattern6ExecutePmf;
extern EyerokPMF sHandPattern5EnterPmf;
extern EyerokPMF sBodyTalkExecutePmf;
extern EyerokPMF sBodyPattern7ExecutePmf;
extern EyerokPMF sHandDefeatExecutePmf;
extern EyerokPMF sHandWaitingEnterPmf;
extern EyerokPMF sBodyPattern7EnterPmf;
extern EyerokPMF sHandPattern5ExecutePmf;
extern EyerokPMF sHandPattern9EnterPmf;
extern EyerokPMF sBodyPattern9ExecutePmf;
extern EyerokPMF sBodyPattern9EnterPmf;
extern EyerokPMF sBodyDecisionEnterPmf;
extern EyerokPMF sBodyPattern8EnterPmf;
extern EyerokPMF sHandPattern7ExecutePmf;
extern EyerokPMF sBodyPattern6EnterPmf;
extern EyerokPMF sHandPattern7EnterPmf;
extern EyerokPMF sBodyPattern5ExecutePmf;
extern EyerokPMF sBodyDecisionExecutePmf;
extern EyerokPMF sHandPattern6EnterPmf;
extern EyerokPMF sBodyPattern4EnterPmf;
extern EyerokPMF sBodyPattern4ExecutePmf;
extern EyerokPMF sHandPattern6ExecutePmf;
extern EyerokPMF sBodyPattern5EnterPmf;
extern EyerokPMF sBodyTalkEnterPmf;

/* The 22 resource handles, in construct order. */
ModelFile gIwanteLhandModelFile(ASSET_IWANTE_LHAND_BMD);
ModelFile gIwanteRhandModelFile(ASSET_IWANTE_RHAND_BMD);
ModelFile gIwanteDummyModelFile(ASSET_IWANTE_DUMMY_BMD);
AnimFile gIwanteDamageLAnimationFile(ASSET_IWANTE_DAMAGE_L_BCA);
AnimFile gIwanteDamageRAnimationFile(ASSET_IWANTE_DAMAGE_R_BCA);
AnimFile gIwanteDeadLAnimationFile(ASSET_IWANTE_DEAD_L_BCA);
AnimFile gIwanteDeadRAnimationFile(ASSET_IWANTE_DEAD_R_BCA);
AnimFile gIwanteWaitEndLAnimationFile(ASSET_IWANTE_WAIT_END_L_BCA);
AnimFile gIwanteWaitEndRAnimationFile(ASSET_IWANTE_WAIT_END_R_BCA);
AnimFile gIwanteWaitLAnimationFile(ASSET_IWANTE_WAIT_L_BCA);
AnimFile gIwanteWaitRAnimationFile(ASSET_IWANTE_WAIT_R_BCA);
AnimFile gIwanteWakeUpLAnimationFile(ASSET_IWANTE_WAKE_UP_L_BCA);
AnimFile gIwanteWakeUpRAnimationFile(ASSET_IWANTE_WAKE_UP_R_BCA);
TexSeqFile gIwanteCloseLTextureSequenceFile(ASSET_IWANTE_CLOSE_L_BTP);
TexSeqFile gIwanteCloseRTextureSequenceFile(ASSET_IWANTE_CLOSE_R_BTP);
TexSeqFile gIwanteOpenLTextureSequenceFile(ASSET_IWANTE_OPEN_L_BTP);
TexSeqFile gIwanteOpenRTextureSequenceFile(ASSET_IWANTE_OPEN_R_BTP);
ClsnFile gIwanteCollisionFile(ASSET_IWANTE_KCL);
ClsnFile gIwanteMoveLCollisionFile(ASSET_IWANTE_MOVE_L_KCL);
ClsnFile gIwanteMoveRCollisionFile(ASSET_IWANTE_MOVE_R_KCL);
ClsnFile gIwanteWaitLCollisionFile(ASSET_IWANTE_WAIT_L_KCL);
ClsnFile gIwanteWaitRCollisionFile(ASSET_IWANTE_WAIT_R_KCL);

/* The 19 state descriptors, in copy order: { enter, run }. */
EyerokState sBodyDormantState = { sBodyDormantEnterPmf, sBodyDormantExecutePmf };
EyerokState sBodyTalkState = { sBodyTalkEnterPmf, sBodyTalkExecutePmf };
EyerokState sBodyDecisionState = { sBodyDecisionEnterPmf, sBodyDecisionExecutePmf };
EyerokState sBodyPattern4State = { sBodyPattern4EnterPmf, sBodyPattern4ExecutePmf };
EyerokState sBodyPattern5State = { sBodyPattern5EnterPmf, sBodyPattern5ExecutePmf };
EyerokState sBodyPattern6State = { sBodyPattern6EnterPmf, sBodyPattern6ExecutePmf };
EyerokState sBodyPattern7State = { sBodyPattern7EnterPmf, sBodyPattern7ExecutePmf };
EyerokState sBodyPattern8State = { sBodyPattern8EnterPmf, sBodyPattern8ExecutePmf };
EyerokState sBodyPattern9State = { sBodyPattern9EnterPmf, sBodyPattern9ExecutePmf };
EyerokState sBodyPatternRunningState = { sBodyPatternRunningEnterPmf, sBodyPatternRunningExecutePmf };
EyerokState sHandRiseState = { sHandRiseEnterPmf, sHandRiseExecutePmf };
EyerokState sHandWaitingState = { sHandWaitingEnterPmf, sHandWaitingExecutePmf };
EyerokState sHandPattern4State = { sHandPattern4EnterPmf, sHandPattern4ExecutePmf };
EyerokState sHandPattern5State = { sHandPattern5EnterPmf, sHandPattern5ExecutePmf };
EyerokState sHandPattern6State = { sHandPattern6EnterPmf, sHandPattern6ExecutePmf };
EyerokState sHandPattern7State = { sHandPattern7EnterPmf, sHandPattern7ExecutePmf };
EyerokState sHandPattern8State = { sHandPattern8EnterPmf, sHandPattern8ExecutePmf };
EyerokState sHandPattern9State = { sHandPattern9EnterPmf, sHandPattern9ExecutePmf };
EyerokState sHandDefeatState = { sHandDefeatEnterPmf, sHandDefeatExecutePmf };
