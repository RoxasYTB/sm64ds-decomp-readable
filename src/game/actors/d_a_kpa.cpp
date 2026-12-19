//cpp
/* Codegen is deferred, so .text comes out in reverse source order. The two
 * destructor bodies are the eager window at the top: under `defer_codegen off`
 * each emits its D1,D0 pair at the definition, and they must stay first or the
 * second class's pair rides the deferred flush to the end of the object.
 *
 * In comments an fx32 value reads 0x1000 = 1.0 and an angle 0x10000 = a full
 * turn.
 *
 * Leftovers:
 *  - Measured spellings: the mOpacity += / -= 0x14 form; the angle-copy
 *    pointer in ActFree; the overwritten first pos[] stores in RunIntroTalk;
 *    the gotos in ActHolding; the sBowsertiltPlatformData[i][0..2] reads; and
 *    the `obj` copy of `this` in Bowser_IsAnimAtLastFrame.
 *  - Address-named callees with a known body but no header: Camera_EaseOutToward eases
 *    a camera vector toward a target (d_camera.cpp); SpawnBossLandingDust spawns the
 *    boss landing dust (d_actor.cpp); dBgCh_Actr_UpdateContinuousExceptSlot0_Veneer is the
 *    UpdateContinuousExceptSlot0 veneer; Sound_SetRange1 / Sound_SetRange0 are the
 *    Sound.cpp init/cleanup veneers; HitByBowserLanding is a daPly_c state
 *    transition. The unnamed arguments of daPly_c::Hurt and
 *    Sound::ChangeMusicVolume and the KOOPAFIRE spawn-parameter bits are still
 *    numbers where no name is proven.
 *  - Animation indices stay numbers (only the idle pose is named);
 *    Bowser_Anim lists where each one is used.
 *  - mUnusedWord and mAirborne are written here and never read; mAirborne is
 *    named for when it is set (the hurt hop and the defeat launch).
 */

/* Runtime asset handles resolved through the overlay 0 file table. */
enum daKpa_c_AssetId {
    ASSET_KOOPA_DAMAGE_BCA = 0x035f,
    ASSET_KOOPA_DAMAGE2_ED_BCA = 0x0360,
    ASSET_KOOPA_DAMAGE2_ED_BTP = 0x0361,
    ASSET_KOOPA_DAMAGE2_ST_BCA = 0x0362,
    ASSET_KOOPA_DAMAGE2_ST_BTP = 0x0363,
    ASSET_KOOPA_DEAD_BCA = 0x0364,
    ASSET_KOOPA_DEAD_BTP = 0x0365,
    ASSET_KOOPA_DEAD_ED_BCA = 0x0366,
    ASSET_KOOPA_DEAD_ST_BCA = 0x0367,
    ASSET_KOOPA_DUSH_BCA = 0x0368,
    ASSET_KOOPA_DUSH_ED_BCA = 0x0369,
    ASSET_KOOPA_DUSH_ST_BCA = 0x036a,
    ASSET_KOOPA_FIRE_BCA = 0x036b,
    ASSET_KOOPA_FIRE2_BCA = 0x036c,
    ASSET_KOOPA_FIRE3_BCA = 0x036d,
    ASSET_KOOPA_FIRE3_ED_BCA = 0x036e,
    ASSET_KOOPA_FIRE3_ST_BCA = 0x036f,
    ASSET_KOOPA_FIRE_ED_BCA = 0x0370,
    ASSET_KOOPA_FIRE_ST_BCA = 0x0371,
    ASSET_KOOPA_HOLD_BCA = 0x0372,
    ASSET_KOOPA_HOLD_BTP = 0x0373,
    ASSET_KOOPA_HOLD_ST_BCA = 0x0374,
    ASSET_KOOPA_JUMP1_BCA = 0x0375,
    ASSET_KOOPA_JUMP2_BCA = 0x0376,
    ASSET_KOOPA_MODEL_BMD = 0x0377,
    ASSET_KOOPA_STAND_UP_BCA = 0x0378,
    ASSET_KOOPA_STRETCH_BCA = 0x0379,
    ASSET_KOOPA_THROW_BCA = 0x037a,
    ASSET_KOOPA_THROW_BTP = 0x037b,
    ASSET_KOOPA_VEXING_BCA = 0x037c,
    ASSET_KOOPA_WAIT_BTP = 0x037d,
    ASSET_KOOPA_WAIT1_BCA = 0x037e,
    ASSET_KOOPA_WALK_BCA = 0x037f,
    ASSET_KOOPA_WALK_ED_BCA = 0x0380,
    ASSET_KOOPA_WALK_ST_BCA = 0x0381
};

#include "common.h"
#include "daKpa_c.h"
#include "daKpaTail_c.h"
#include "SpawnInfo.h"
#include "daKpaFire_c.h"
#include "daKpa2Bg_c.h"
#include "daKirai_c.h"
#include "daPly_c.h"
#include "daObjKey_c.h"
#include "types.h"
#include "decl_common.h"
#include "dCamera_c.h"
#include "dBgCh_Gnd.h"
#include "dActor_c.h"
#include "dBgCh_Actr.h"
#include "SharedFilePtr.h"
#include "dExtAnmTexPat_c.h"
#include "dExtFrameCtrl_c.h"
#include "Sound.h"
#include "Message.h"
#include "nitro/fx/fx.h"
#include "nitro/fx/fx_trig.h"
#include "math/Approach.h"
#include "Particle__System.h"
#include "ParticleIds.h"
#include "LevelRng.h"
#include "nitro/fx/fx_cp.h"
#include "math/MtxStack.h"
#include "math/CalcLib.h"
#include "sound_data.h"
#include "player_talk_ids.h"

#define KPA_TURN_FROM_EDGE_FRAMES 0x3e /* TurnOnTimer length of ActTurnFromEdge */
#define KPA_PTCL_DEFEAT_TWIRL 0x99     /* particle spawned while the defeated Bowser twirls up */
#define KPA_TWIRL_FADE_STEP 2          /* mOpacity lost per frame while it twirls up */
#define KPA_ENDING_FADE_STEP 4         /* mOpacity lost per frame in the final ending */
#define KPA_BOUNCE_PERCENT 60          /* share of its fall speed Bowser keeps when it bounces on landing */

#define KPA_HURT_DAMAGE 2  /* second argument of daPly_c::Hurt for this actor's attacks */

/* Timer lengths and thresholds, named after the function and the timer member they belong to. */
#define KPA_ACT_COOLDOWN_TIMER_FRAMES_LIMIT 30
#define KPA_ACT_THROWN_TIMER_FRAMES_LIMIT 2
#define KPA_UPDATE_INTRO_CAMERA_CUTSCENE_TIMER_FRAMES_LIMIT 30

/* Fields of the spawn parameters (param1 etc.), named after the member each one fills. */
#define KPA_VARIANT_ID_PARAM_MASK 3

#define KPA_NUM_ANIMATION_FILES 28        /* sKoopaAnimationFiles entries */
#define KPA_NUM_TEXTURE_SEQUENCE_FILES 6  /* sKoopaTextureSequenceFiles entries */
#define KPA_CHANCE_DIVISOR 10             /* a chance roll is random % 10, compared with a number of tenths */
#define KPA_VANISH_CHANCE_START 5         /* mVanishChance at spawn and after a fireball volley */
#define KPA_VANISH_CHANCE_REDUCED 3       /* mVanishChance after a vanish-dash while it was above this */
#define KPA_HOLD_FRAMES 150               /* mHoldCountdown a freed or grabbed tail restarts from */
#define KPA_MAX_FIREBALL_SHOTS 3          /* mFireballShots ranges 1..this */
#define KPA_HEALTH_FULL_SPEED 2           /* turn speed in the chase: faster above this many hit points, medium at it, slow below */
#define KPA_SOUND_BANK 3                  /* Sound::PlayLong's bank argument (the bank PlayBank3SoundAt* use) */
#define KPA_TALK_CAMERA_FLAG_3 2          /* ShowMessage's camera argument: the player calls the camera's SetFlag_3 */
#define KPA_FOOT_A 1                      /* UpdateFootfalls: the foot at mFootPosA lands */
#define KPA_FOOT_B 2                      /* UpdateFootfalls: the foot at mFootPosB lands */
#define KPA_FOOT_B_JOINT 3                /* joint of mAnmModel that mFootPosB follows */
#define KPA_FOOT_A_JOINT 6                /* joint of mAnmModel that mFootPosA follows */
#define KPA_DIST_UNKNOWN 0x7fffffff       /* mDistToTarget when there is no target player */
#define KPA_INTRO_MSG_OFFSET 0xc8         /* sin/cos scale: how far in front of Bowser (and, in units, how far up) the intro message point is */
#define KPA_WALK_STEP_LOOK_DOWN 3         /* mStep of the look-down-and-stop animation after the slow gait */
#define KPA_WALK_STEPS_SLOW_GAIT 2        /* mSteps up to this one play the slow gait */
#define KPA_BREATH_STEPS 5                /* mStepCounter frames the breathing flag stays set */
#define KPA_FIRE_PERIOD 5                 /* a KOOPAFIRE is spawned every this many frames while breathing */
#define KPA_SKY_FIRE_START_FRAME 0xf      /* sky fire: animation frame from which the flames use the aimed parameter */
#define KPA_SKY_FIRE_END_FRAME 0x14       /* sky fire: animation frame at which that stops */
#define KPA_FIRE_ROW_SHIFT 10             /* KOOPAFIRE spawnParam: the random row 0..9 sits in bits 10 and up */
#define KPA_FIRE_PARAM_AIMED 0x11         /* KOOPAFIRE spawnParam bits for the aimed flames */
#define KPA_DAMAGE_FALL_STEPS 3           /* mStepCounter frames the damage landing plays before he stops */
#define KPA_JUMP_RELEASE_FRAME 0x20       /* jump animation frame on which he leaves the ground */
#define KPA_LOW_HEALTH 4                  /* fireball volley is full size when the player's health is this or lower */
#define KPA_FLOOR_FIRE_FRAME 5            /* fire-onto-floor animation frame on which the fireball is spawned */
#define KPA_CHARGE_MAX_STEPS 0xa          /* mStepCounter (dash cycles) after which the charge brakes */
#define KPA_CHARGE_MIN_STEPS 2            /* mStepCounter from which a turn of more than 45 degrees makes the charge brake */
#define KPA_CHARGE_SETTLE_FRAMES_SKY 10   /* mTimer wait after braking in the sky fight */
#define KPA_CHARGE_SETTLE_FRAMES 30       /* mTimer wait after braking in the other fights */
#define KPA_DAMAGE_WAIT_STEP 2            /* mStep of the last damage step, which waits for ANIM_DAMAGE2_ED to end */
#define KPA_SWING_TO_THROW 70             /* throw speed = swing speed * 70 / 6000 */
#define KPA_SWING_RANGE 6000
#define KPA_FAST_THROW_SPEED 0x2d         /* a throw faster than this is boosted */
#define KPA_FAST_THROW_BOOST 25           /* the boost is 25 / 10, that is 2.5x */
#define KPA_TILT_ROW_SHORTS 3             /* shorts per row of sBowsertiltPlatformData */
#define KPA_COND_FACING_MASK 0xff         /* mCondFlags bits recomputed each frame by the facing tests (BOWSER_COND_FACING_*) */
#define KPA_FIRE_ST_ROW_FIRST_FRAME 0x31  /* animation 8: first frame that has a mouth fire row; row = frame - this */
#define KPA_FIRE_ROW_OFFSET 0xb           /* animation 6: row = frame + this */
#define KPA_OPACITY_STEP 0x14             /* mOpacity change per frame while Bowser vanishes or appears */

/* Positions are shifted right by this to build a model or shadow matrix translation. */
#define KPA_POS_SHIFT 3
/* mOpacity of a fully opaque actor. */
#define KPA_OPACITY_FULL 0xff

/* Talk steps (mTalkStep) of the intro and defeat conversations. */
#define BOWSER_TALK_STEP_START    0
#define BOWSER_TALK_STEP_MESSAGE  1
#define BOWSER_TALK_STEP_WAIT_END 2

/* ActHeld's mHoldStep. */
#define HOLD_STEP_GRAB  0
#define HOLD_STEP_ANIM  1
#define HOLD_STEP_SWING 2

#define KPA_POLYGON_ID 0x16            /* SetFile: the model's polygon ID */
#define KPA_TAIL_SPAWN_OFFSET 0x8c     /* sin/cos scale: how far behind its actor Bowser is placed */
#define KPA_SKY_FIRE_MOUTH_OFFSET 0xc8 /* sin/cos scale: distance in front of Bowser where the sky flames spawn */
#define KPA_FLOOR_FIRE_MOUTH_OFFSET 0xe8 /* sin/cos scale: distance in front of Bowser where the floor flames spawn */
#define KPA_INTRO_CAM_LOOK_OFFSET 0xc0 /* sin/cos scale: how far in front of Bowser the intro camera looks */
#define KPA_HELD_OFFSET 0xa0           /* sin/cos scale: distance between the grabbing player and the swung Bowser */
#define KPA_ARENA_RADIUS 3800          /* units: Bowser is pushed back to this circle around the origin */
#define KPA_FAINT_OPACITY 8            /* below this mOpacity Bowser counts as not visible */
#define KPA_TOTAL_STARS 150            /* NumStars() once every star is collected */
#define KPA_MSG_DEFEATED_DARK_WORLD 0xcd
#define KPA_MSG_DEFEATED_OTHER 0xcf
#define KPA_MSG_LAST_STAR 0xd1
#define KPA_MSG_LAST_STAR_ALL_STARS 0xd2
#define KPA_MAX_BOUNCE_EFFECTS 4       /* BounceEffects stops after this many landings */

/* Opacity (0..31) of the drop shadow. */
#define KPA_SHADOW_ALPHA 15

/* daKpa_c::mStep in ActTeleport. */
#define TELEPORT_STEP_FADE_OUT 0
#define TELEPORT_STEP_DASH 1
#define TELEPORT_STEP_FADE_IN 2

/* daKpa_c::mStep in ActSpitFireIntoSky: the three fire clips, then back to idle. */
#define SKY_FIRE_STEP_START 0
#define SKY_FIRE_STEP_BREATHE 1
#define SKY_FIRE_STEP_END 2
#define SKY_FIRE_STEP_DONE 3

/* daKpa_c::mStep in ActChargeMario: START, DASH, BRAKE, then SETTLE. */
#define CHARGE_STEP_START 0
#define CHARGE_STEP_DASH 1
#define CHARGE_STEP_SETTLE 2
#define CHARGE_STEP_BRAKE 3

/* daKpa_c::mStep in ActJumpOntoStage. */
#define JUMP_ON_STEP_WAIT 0
#define JUMP_ON_STEP_JUMP 1
#define JUMP_ON_STEP_FALL 2
#define JUMP_ON_STEP_LAND 3

/* daKpa_c::mStep in ActDead: FlyBackDead and DeadBounce advance it; the final Bowser jumps from WAIT_FOR_MARIO to FINAL_STAGE_ENDING. */
#define DEAD_STEP_FLY_BACK 0
#define DEAD_STEP_BOUNCE 1
#define DEAD_STEP_WAIT_FOR_MARIO 2
#define DEAD_STEP_STAGE_ENDING 3
#define DEAD_STEP_FINAL_STAGE_ENDING 10
#define DEAD_STEP_FINAL_DONE 11

/* mVariantID (param1 & 3): which fight; InitFightState turns 3 into 0. */
#define BOWSER_FIGHT_DARK_WORLD 0
#define BOWSER_FIGHT_FIRE_SEA 1
#define BOWSER_FIGHT_SKY 2
#define BOWSER_FIGHT_VARIANT_UNUSED 3 /* param value past the three fights: falls back to the first one */

/* mCutsceneStep: the steps of UpdateIntroCamera. */
#define INTRO_CAM_STEP_START 0
#define INTRO_CAM_STEP_WAIT_LANDED 1
#define INTRO_CAM_STEP_SWING 2
#define INTRO_CAM_STEP_LOOK_AT_BOWSER 3
#define INTRO_CAM_STEP_RELEASE 4

/* Indices into sKoopaAnimationFiles, named after their files. */
#define ANIM_DAMAGE 0
#define ANIM_DAMAGE2_ST 1
#define ANIM_DAMAGE2_ED 2
#define ANIM_DEAD 3
#define ANIM_DEAD_ED 4
#define ANIM_DEAD_ST 5
#define ANIM_FIRE 6
#define ANIM_FIRE_ED 7
#define ANIM_FIRE_ST 8
#define ANIM_HOLD 9
#define ANIM_HOLD_ST 10
#define ANIM_JUMP1 11
#define ANIM_JUMP2 12
#define ANIM_STAND_UP 13
#define ANIM_THROW 14
#define ANIM_VEXING 15
#define ANIM_WALK 17
#define ANIM_WALK_ED 18
#define ANIM_WALK_ST 19
#define ANIM_FIRE2 20
#define ANIM_FIRE3 21
#define ANIM_FIRE3_ST 22
#define ANIM_FIRE3_ED 23
#define ANIM_DUSH_ST 24
#define ANIM_DUSH 25
#define ANIM_DUSH_ED 26
#define ANIM_STRETCH 27


/* Names for the numbers this file uses. A name describes what the value does
 * at its use sites here; it is not a recovered symbol. */

/* daKpa_c::mState, the index into the state table at sBowserStateTable. The
 * handler for each state is named on its own header below. A state with no
 * writer in this file (0x12) is reached only through the table. */
enum Bowser_State {
    BOWSER_STATE_IDLE = 0, /* stand, then pick the next state (variant decides how) */
    BOWSER_STATE_THROWN =
        1, /* set when the tail grabs him and again when he is released; handler runs after release */
    BOWSER_STATE_RECOVER =
        2, /* entered 1000 units below the arena: hidden, then launched back up toward the centre */
    BOWSER_STATE_PLAY_ANIM_0F = 3, /* animation 0xf, then idle */
    BOWSER_STATE_DEFEATED = 4,     /* set when mHealth reaches 0; the multi-step defeat sequence */
    BOWSER_STATE_INTRO_WAIT = 5,  /* initial state; stands idle until daPly_c::StartTalk succeeds */
    BOWSER_STATE_INTRO = 6,       /* animations, then the intro message */
    BOWSER_STATE_CHARGE = 7,      /* run at the target (animations 0x18..0x1a) */
    BOWSER_STATE_FIRE_BREATH = 8, /* spawns KOOPAFIRE (actor 0x118) every 5th frame */
    BOWSER_STATE_FIREBALLS = 9,   /* mFireballShots (1..3) fireballs */
    BOWSER_STATE_PLAY_ANIM_1B =
        0xa, /* animation 0x1b, then BOWSER_STATE_TURN_IN_PLACE; entered when a charge leaves the floor */
    BOWSER_STATE_TURN_IN_PLACE = 0xb, /* mAngle.y += 0x200 per frame until mTimer reaches 0x3e */
    BOWSER_STATE_HURT_HOP =
        0xc, /* knocked back; set after a spike bomb hit that leaves mHealth above 0 */
    BOWSER_STATE_JUMP =
        0xd, /* jump and land; the landing effect SpawnShockwave shakes the ground (variant 2) */
    BOWSER_STATE_TURN_TO_TARGET =
        0xe, /* turn mAngle.y toward mAngleToTarget while animations 0x13, 0x11, 0x12 play */
    BOWSER_STATE_ANIM_CHAIN = 0xf,   /* animations 8, 6, 7 in turn, then idle */
    BOWSER_STATE_VANISH_DASH = 0x10, /* fade out, dash invisibly at the target, fade in */
    BOWSER_STATE_HOP =
        0x11, /* hop forward at mHorzSpeed 25.0; the variant-0 idle pick chooses it when he faces a target 1500 or more units away */
    BOWSER_STATE_WAIT_ANIM_END = 0x12, /* wait for the current animation to end, then idle */
    BOWSER_STATE_ARENA_TILT =
        0x13 /* tilts the KOOPA2BG arena (actor 0xa6) for a few frames, see ActTiltLavaPlatform */
};

/* daKpa_c::mHoldState, the index into the table at sBowserHoldStateTable. */
enum Bowser_HoldState {
    BOWSER_HOLD_NONE = 0,        /* normal: run the state table */
    BOWSER_HOLD_HELD = 1,        /* a daPly_c has grabbed the tail and is swinging Bowser by it */
    BOWSER_HOLD_RELEASE_NOW = 2, /* the tail's BOWSER_TAIL_RELEASED flag was set: let go at once */
    BOWSER_HOLD_RELEASE_AFTER_ANIM =
        3 /* the daPly_c no longer holds an object or the hold countdown ran out: let go once the animation ends */
};

/* daKpa_c::mCondFlags. The low byte is recomputed every frame by
 * BowserLoop; the two high bits are set and cleared by the handlers. */
enum Bowser_CondFlag {
    BOWSER_COND_FACING_TARGET = 0x2, /* |mAngle.y - mAngleToTarget| < 0x2000 (45 degrees) */
    BOWSER_COND_FACING_CENTER = 0x4, /* |mAngle.y - mAngleToCenter| < 0x3800 (about 79 degrees) */
    BOWSER_COND_TARGET_NEAR = 0x8,   /* mDistToTarget < 0x352000 (850 units) */
    BOWSER_COND_NEAR_CENTER = 0x10,  /* mDistToCenter < 0x3e8000 (1000 units) */
    /* set each frame of BOWSER_STATE_RECOVER; the jump handlers read it for variant 2 */
    BOWSER_COND_RECOVERING = 0x10000,
    /* set each frame of the fire-breath handler; cleared when it ends, when he
       is held, or by the turn handler after five loops */
    BOWSER_COND_BREATHING = 0x20000
};

/* daKpaTail_c::mState: the index into the table at sBowserTailStateTable. */
enum BowserTail_State {
    BOWSER_TAIL_FREE = 0, /* waiting for a daPly_c to grab it */
    BOWSER_TAIL_COOLDOWN =
        1,                  /* after a release: back to FREE once mTimer passes 0x1e (30 frames) */
    BOWSER_TAIL_HOLDING = 2 /* a daPly_c is holding it (mHeldPlayer) */
};

/* dActor_c::mFlags bit daPly_c sets on the actor it releases
 * (d_a_ply_methods.cpp ThrowHeldObj); the tail tests it to release
 * Bowser at once. */
enum BowserTail_Flag { BOWSER_TAIL_RELEASED = 0x400 };

/* Actor IDs, from symbols/actor_debug_names.tsv. */
enum Bowser_ActorID {
    BOWSER_ACTOR_KOOPA2BG = 0xa6,
    BOWSER_ACTOR_PLAYER = 0xbf,
    BOWSER_ACTOR_OBJ_MARIO_CAP = 0x10d,
    BOWSER_ACTOR_KOOPATAIL = 0x116,
    BOWSER_ACTOR_KOOPAFIRE = 0x118,
    BOWSER_ACTOR_FIRERING = 0x119,
    BOWSER_ACTOR_OBJ_KEY = 0x11a,
    BOWSER_ACTOR_LAST_STAR = 0x11b,
    BOWSER_ACTOR_KIRAI = 0x11c          /* the spike bomb (daKirai_c) */
};

/* Sound IDs, named by where this file plays them. */
enum Bowser_Sound {
    BOWSER_SND_FOOTFALL = 0xb0, /* Sound::Play(NCS_SEQARC_SCENE, ..) in the footfall window */
    BOWSER_SND_LEAP = 0xb1,     /* hop, jump, knockback, rise out of a fall */
    BOWSER_SND_GRABBED = 0xb2,  /* a daPly_c grabs the tail and starts swinging Bowser */
    BOWSER_SND_B5 =
        0xb5, /* when the fire breath starts its second animation, and at frame 8 of animation 8 in the animation chain */
    BOWSER_SND_LAND = 0xb6,        /* touching down after a jump */
    BOWSER_SND_TALK_START = 0xb7,  /* the intro message appears */
    BOWSER_SND_VANISH = 0xb9,      /* start of the vanish-and-dash fade */
    BOWSER_SND_SHRINK_LOOP = 0xba, /* PlayLong while he shrinks in the defeat sequence */
    BOWSER_SND_DEFEATED = 0xbb,    /* the key is spawned after the defeat sequence */
    BOWSER_SND_LAND_SOFT = 0xbd,   /* landing dust in BounceEffects */
    BOWSER_SND_FIREBALL = 0x122,   /* a fireball is spawned (ActSpitFireOntoFloor) */
    BOWSER_SND_FIRE_LOOP = 0x180   /* PlayLong while he breathes fire */
};

/* dCc_c::flags bits this file touches (see include/dCc_c.h). */
enum Bowser_CcFlag {
    BOWSER_CC_DISABLED = 0x1          /* set: the cylinder is switched off */
};

/* Animation indices for InitAnimation (a 0x1c-entry table). Only the idle
 * pose is named; every other index is passed as a number. Where each is used:
 *   0 defeat launch              1, 2 hurt hop              3 looped after the defeat landing
 *   4 defeat conversation ends   5 defeat landing           6, 7, 8 animation chain
 *   9 thrown flight / swing      0xa grabbed                0xb jump wind-up and recover rise
 *   0xc jump landing             0xd landing after the throw   0xe release
 *   0xf PLAY_ANIM_0F             0x10 idle                  0x11, 0x12, 0x13 turn / intro sequence
 *   0x14 fireballs               0x15, 0x16, 0x17 fire breath
 *   0x18, 0x19, 0x1a charge      0x1b PLAY_ANIM_1B */
enum Bowser_Anim {
    BOWSER_ANIM_IDLE = 0x10
};

/* The state tables: daKpa_c's sBowserHoldStateTable and sBowserStateTable use
 * daKpa_c member pointers; the tail's sBowserTailStateTable uses KpaTailState /
 * daKpaTail_c member pointers. */
typedef void (daKpa_c::*PMF)();

/* One row of those tables: a single member-function pointer. */
struct PmfEnt { PMF pmf; };

/* Tail's own PMF: sBowserTailStateTable is a daKpaTail_c state table, unlike
 * PmfEnt's daKpa_c one. */
typedef void (daKpaTail_c::*KpaTailState)();
extern KpaTailState sBowserTailStateTable[];

/* C linkage for the external symbols this TU reaches without a header: the
 * data objects below have to stay unmangled, and the address-named callees are
 * C functions. Declarations only; no definition lives in this block. */
extern "C" {
/* The dCamera_c; Bowser publishes himself into its mFramedActor. */
extern dCamera_c *gCamera;
/* Eases a camera vector toward a target; 1 when it arrives (d_camera.cpp). */
extern int Camera_EaseOutToward(void *, void *, void *);
extern AnimFile gKoopaDeadStAnimationFile;
extern const unsigned char sHealthByVariant[];
extern PmfEnt sBowserHoldStateTable[];
/* Sound::Play(NCS_SEQARC_SCENE, id, pos) (sound/Sound.cpp). The legacy shards passed a third
 * argument the callee does not take; dropped rather than widening the
 * signature. */
/* Veneer to dBgCh_Actr::UpdateContinuousExceptSlot0. */
extern PmfEnt sBowserStateTable[];
extern AnimFile gKoopaDamageAnimationFile;
extern AnimFile gKoopaDeadAnimationFile;
extern AnimFile gKoopaFire2AnimationFile;
extern AnimFile gKoopaFire3AnimationFile;
extern AnimFile gKoopaFire3StAnimationFile;
extern AnimFile gKoopaFireStAnimationFile;
extern AnimFile gKoopaFireAnimationFile;
extern AnimFile gKoopaFireEdAnimationFile;
extern s16 sIntroTalkMessages[];
/* Sound.cpp 0xc-byte cleanup veneer. */
extern void Sound_SetRange0(void);
/* One declaration per resource handle, typed from how InitResources and
 * CleanupResources use it:
 *
 *   sKoopaAnimationFiles /
 *   sKoopaTextureSequenceFiles  tables of handle pointers (the 0x1c animations
 *                               / six texture sequences), indexed by i:
 *                               LoadFile, then ->Release()
 *   gKoopaKeyModelFile          Bowser's key model handle in ov089
 *   gKpaShwaveModelFile         a model handle (ModelFile)
 *   sKoopaModelFile             Bowser's model handle (ModelFile) */
extern SharedFilePtr *const sKoopaAnimationFiles[];
extern SharedFilePtr *const sKoopaTextureSequenceFiles[];
extern ModelFile gKoopaKeyModelFile;
/* daFRing_c defines this handle. decl_common.h no longer declares it. */
extern ModelFile gKpaShwaveModelFile;
extern ModelFile sKoopaModelFile;
extern TexSeqFile gKoopaWaitTextureSequenceFile;
/* The other texture-pattern handles InitAnimation picks from. */
extern TexSeqFile gKoopaDamage2StTextureSequenceFile;
extern TexSeqFile gKoopaDamage2EdTextureSequenceFile;
extern TexSeqFile gKoopaDeadTextureSequenceFile;
extern TexSeqFile gKoopaThrowTextureSequenceFile;
extern TexSeqFile gKoopaHoldTextureSequenceFile;
/* Animation handles 0x11, 0x12, 0x18, 0x19, 0xf and 0xd, the ones the footfall
 * windows in UpdateFootfalls compare against. */
extern AnimFile gKoopaWalkAnimationFile;
extern AnimFile gKoopaWalkEdAnimationFile;
extern AnimFile gKoopaDushStAnimationFile;
extern AnimFile gKoopaDushAnimationFile;
extern AnimFile gKoopaVexingAnimationFile;
extern AnimFile gKoopaStandUpAnimationFile;
/* The arena-tilt table walked by ActTiltLavaPlatform. Rows of three halfwords
 * (sign, scale, end frame). One object; the +2 and +4 column labels are
 * symbols inside it. The linker aligns a section to 4, so those labels are
 * not their own objects. */
extern const short sBowsertiltPlatformData[][3];
/* Defined at the bottom of this file; read by the per-state ground check. */
extern const unsigned char sStateKeepsOnStage[];
}
extern void PlayBank3SoundAtPosition(unsigned int id, const Vector3 *v);
void dBgCh_Actr_UpdateContinuousExceptSlot0_Veneer(dBgCh_Actr *self);
extern unsigned char NumStars(void);

/* The two destructor bodies are defined first so their D1/D0 groups lead the
 * object: the eager window is the only one before the deferred queue fills. */
#pragma defer_codegen off

/* Empty body: the member/base teardown and the D1/D0 pair are compiler-
 * generated. */
daKpa_c::~daKpa_c()
{
}

/* Empty body, as for Bowser's. */
daKpaTail_c::~daKpaTail_c()
{
}

#pragma defer_codegen on

/* KOOPA registry factory. `new daKpa_c` is the sequence the old shard spelled
 * by hand: fBase_c::operator new(0x454), the dActor_c base constructor, the
 * vptr store, then the dExtAnmModel_c, dExtAnmTexPat_c, dBgCh_Actr,
 * dExtShadowModel_c and dCcAcPos_c member constructors. */
daKpa_c *daKpa_c_classInit(void) {
    return new daKpa_c;
}

/* KOOPATAIL registry factory: operator new(0x118), the dActor_c base
 * constructor, the vptr store and the dCcAc_c member constructor. */
daKpaTail_c *daKpaTail_c_classInit(void) {
    return new daKpaTail_c;
}

extern "C" SpawnInfo<daKpa_c> g_profile_KOOPA = {
    daKpa_c_classInit, 0x0117, 0x008f, ACTOR_UPDATE_MASK_STAR_CUTSCENE, 0x00064000, 0x00064000, 0x01000000, 0x01000000};
extern "C" SpawnInfo<daKpaTail_c> g_profile_KOOPATAIL = {daKpaTail_c_classInit,
                                                         0x0116,
                                                         0x008e,
                                                         0x00000080,
                                                         0x00064000,
                                                         0x00064000,
                                                         0x01000000,
                                                         0x01000000};

/*
Tail setup: a single cylinder collider (dCcAc_c::Init) with radius 0x32000 (50
units), height 0x50000 (80 units), flags 0x800000 and vulnFlags 0x1000, which is
the grab bit of dCc_c's hit-flag table (that table is a best-effort reading, see
include/dCc_c.h). Always returns 1. */
int daKpaTail_c::InitResources()
{
    mdCcAc_c.Init(this, FX32_CONST(50), FX32_CONST(80), DCC_PLAYER_INTERACT, DCC_GRAB);
    return 1;
}

/* Bowser's setup, and with it the whole fight's resources. Load the model and
 * hand it to dExtModel_c::SetFile, load the 0x1c animations and the six
 * dExtAnmTexPat_c files, then two more dExtSimpleModel_c files; shadow
 * cylinder; idle animation (0x10) and its texture pattern; body cylinder
 * (radius 0x78000 = 120 units, height 0x118000 = 280, flags 0x200004); spawn
 * position into mHomePos; gravity -0x2000 (-2.0) and terminal velocity
 * -0x3c000 (-60.0); floor collider (0x50000 = 80 for both fx32 arguments);
 * param1 (bits 0-1 = variant, bit 2 = jump-only); InitFightState for the rest;
 * then spawn KOOPAFIRE and KOOPATAIL at his position and exchange uniqueIDs.
 * Returns 0 only if the shadow cylinder fails, otherwise 1.
 *
 * This is the other half of CleanupResources: every handle loaded here is one
 * that cleanup releases, in the same order and with the same counts (one
 * single, a 0x1c table, a six table, then two singles, the last in ov089).
 * That pairing is why the tail's and the fire's CleanupResources are bare
 * `return 1`s. The loops stay loops because 0x1c and 6 are the counts the ROM
 * compares against. */
int daKpa_c::InitResources()
{
    int i;
    Vector3 pos;
    daKpaFire_c *fire;
    daKpaTail_c *tail;

    this->mAnmModel.SetFile(dExtSimpleModel_c::LoadFile(sKoopaModelFile), 1, KPA_POLYGON_ID);

    for (i = 0; i < KPA_NUM_ANIMATION_FILES; i++)
        dExtFrameCtrl_c::LoadFile(*sKoopaAnimationFiles[i]);

    for (i = 0; i < KPA_NUM_TEXTURE_SEQUENCE_FILES; i++)
        dExtAnmTexPat_c::LoadFile(*sKoopaTextureSequenceFiles[i]);

    dExtSimpleModel_c::LoadFile(gKpaShwaveModelFile);
    dExtSimpleModel_c::LoadFile(gKoopaKeyModelFile);

    if (this->mShadowModel.InitCylinder() == 0)
        return 0;

    InitAnimation(BOWSER_ANIM_IDLE, 0);

    dExtAnmTexPat_c::Prepare(*(BMD_File *)sKoopaModelFile.filePtr,
                             *(BTP_File *)gKoopaWaitTextureSequenceFile.filePtr);

    this->mTextureSequence.SetFile(*(BTP_File *)gKoopaWaitTextureSequenceFile.filePtr, ANIM_LOOP, FX32_ONE, 0);

    this->mTextureSequence.SetFlags(ANIM_PLAY_ONCE);

    pos.x = 0;
    pos.y = 0;
    pos.z = 0;
    this->mdCcAcPos_c.Init(this, pos, FX32_CONST(120), FX32_CONST(280), DCC_CHAR_PROJECTILE | DCC_ENEMY, 0);

    this->mHomePos = this->mPos;
    /* fx32 gravity and terminal velocity. */
    this->mVertAccel = -FX32_CONST(2);
    this->mTerminalVelocity = -FX32_CONST(60);
    this->mTargetPlayer = 0;
    this->mWithMeshClsn.Init(this, FX32_CONST(80), FX32_CONST(80), 0, 0);
    this->mWithMeshClsn.SetLimMovFlag();

    this->mState = BOWSER_STATE_IDLE;
    this->mVariantID = (char)(this->param1 & KPA_VARIANT_ID_PARAM_MASK);
    this->mChooseJumpOnly = (char)((this->param1 >> 2) & 1);
    this->mTimer = 0;
    this->mStep = 0;
    this->mDropsShadow = 1;
    this->mBounceOnLand = 0;
    this->mScale.x = FX32_ONE;
    this->mScale.y = FX32_ONE;
    this->mScale.z = FX32_ONE;
    this->mAnimSpeed = FX32_CONST(1.0);
    this->mSkipIdleRoll = 1;
    InitFightState();

    this->mTalkStep = 0;
    this->mCutsceneStep = INTRO_CAM_STEP_START;

    /* Spawn takes the three position words as one Vector3. dActor_c stores them as
     * mPos.x/.y/.z at 0x5c, so the argument is the vector, not a pointer to the first
     * scalar. */
    fire =
        (daKpaFire_c *)dActor_c::Spawn(BOWSER_ACTOR_KOOPAFIRE, 0, this->mPos, 0, this->mAreaId, -1);
    fire->mKpaUniqueID = this->uniqueID;

    tail =
        (daKpaTail_c *)dActor_c::Spawn(BOWSER_ACTOR_KOOPATAIL, 0, this->mPos, 0, this->mAreaId, -1);
    this->mTailUniqueID = tail->uniqueID;
    tail->mBowserUniqueID = this->uniqueID;
    this->mVanishChance = KPA_VANISH_CHANCE_START;
    this->mCapActorAlive = 0;
    this->mParticleHandle = 0;
    this->mFootfallLatch = 0;
    this->mSoundHandle = 0;
    this->mSoundID = 0;
    Sound_SetRange1();
    return 1;
}

/*
Per frame: find Bowser by mBowserUniqueID (return 1 if he is gone), put the tail
0x8c (140) units behind him -- his position plus 0x8c times the table entry for
mPrevAngle.y + 0x8000, Y copied as is -- run TailLoop, return 1.
   The copy goes through a held `const Vector3 &`; `pos = a->mPos` directly is
   a word short (0xb4 vs 0xb8). */
int daKpaTail_c::Behavior()
{
    dActor_c* a = dActor_c::FindWithID(mBowserUniqueID);
    if (!a) return 1;

    s16 ang = a->mPrevAngle.y + DEG(180);
    Vector3 pos;
    const Vector3 &p = a->mPos;
    pos = p;
    mPos.x = pos.x + FX_SinIdx((u16)ang >> 4) * KPA_TAIL_SPAWN_OFFSET;
    mPos.y = pos.y;
    mPos.z = pos.z + FX_CosIdx((u16)ang >> 4) * KPA_TAIL_SPAWN_OFFSET;

    TailLoop();
    return 1;
}

/* One frame of the fight: advance the random state once (result unused), pick
 * the closest player and record the angle and distance to him (none: his own
 * facing and 0x7fffffff), run BowserLoop and UpdateFootfalls, copy mAngle.y to
 * mPrevAngle.y, advance the model animation at mAnimSpeed, place the model and
 * shadow (UpdateModelMatrix), publish `this` into the camera's mFramedActor,
 * then rebuild the body cylinder 0x50000 in front of the actor. Always 1.
 *
 * mdCcAcPos_c inherits dCc_c through dCcAcPos_c/dCcAc_c, so Clear and Update
 * are its own. The animation speed (0x130) is the dExtFrameCtrl_c base's
 * `speed` inside mAnmModel (+0x50, +0x0c), so advancing it advances the
 * model. */
int daKpa_c::Behavior()
{
    RandomIntInternal(&gActorRng.value);
    mTargetPlayer = ClosestPlayer();
    if (mTargetPlayer != 0) {
        mAngleToTarget = Vec3_HorzAngle(&mPos, &mTargetPlayer->mPos);
        mDistToTarget = Vec3_HorzDist(&mPos, &mTargetPlayer->mPos);
    } else {
        mAngleToTarget = mAngle.y;
        mDistToTarget = KPA_DIST_UNKNOWN;
    }
    BowserLoop();
    UpdateFootfalls();
    mPrevAngle.y = mAngle.y;
    mAnmModel.speed = mAnimSpeed;
    mAnmModel.Advance();
    UpdateModelMatrix();
    gCamera->mFramedActor = this;
    mdCcAcPos_c.Clear();
    Vector3 v;
    v.z = FX32_CONST(80);
    v.x = 0;
    v.y = 0;
    mdCcAcPos_c.SetPosRelativeToActor(v);
    mdCcAcPos_c.Update();
    if (mCapActorAlive != 0) {
        dActor_c* cap = dActor_c::FindWithActorID(BOWSER_ACTOR_OBJ_MARIO_CAP, 0);
        if (cap == 0) mCapActorAlive = 0;
    }
    return 1;
}

/*
Draws nothing; returns 1. */
int daKpaTail_c::Render()
{
    return 1;
}

/*
Draw Bowser. Skipped while mOpacity < 8, where the opacity handed to the model
(mOpacity >> 3, see UpdateModelMatrix) would be 0. Otherwise step the texture
pattern, apply it to the model and render the model with the actor's scale. */
int daKpa_c::Render()
{
    if (mOpacity < KPA_FAINT_OPACITY) return 1;
    mTextureSequence.Advance();
    mTextureSequence.Update(mAnmModel.data);
    /* dExtAnmModel_c's slot-5 Render(const VecFx32 *) takes the scale vector;
     * daKpa2Bg_c::Render makes the same call on its mModel2. */
    mAnmModel.Render(&mScale);
    return 1;
}

/*
Empty override: the ROM body is a single `bx lr`. */
void daKpa_c::OnPendingDestroy()
{
}

/*
Releases nothing; returns 1. The tail loads no files of its own:
daKpa_c::CleanupResources releases everything the fight loaded. */
int daKpaTail_c::CleanupResources()
{
    return 1;
}

/* Release the whole fight. One single, then the 0x1c-entry and six-entry
 * tables walked by index, then two more singles, the last in ov089. The tables
 * hold POINTERS to handles; the singles are handles. The loops stay loops:
 * 0x1c and 6 are the counts the ROM compares against. Sound_SetRange0 is the
 * Sound.cpp cleanup veneer. Always 1. */
int daKpa_c::CleanupResources()
{
    int i;
    sKoopaModelFile.Release();
    for (i = 0; i < KPA_NUM_ANIMATION_FILES; i++)
        sKoopaAnimationFiles[i]->Release();
    for (i = 0; i < KPA_NUM_TEXTURE_SEQUENCE_FILES; i++)
        sKoopaTextureSequenceFiles[i]->Release();
    gKpaShwaveModelFile.Release();
    gKoopaKeyModelFile.Release();
    Sound_SetRange0();
    return 1;
}

/*
Tail state BOWSER_TAIL_FREE (0), per frame: nobody holds the tail. Switch the
tail's own collider on (clear its disabled bit). If Bowser is in
BOWSER_STATE_ARENA_TILT, switch his body collider on and stop; if he is defeated,
stop. Otherwise switch his body collider on as well (SetTangible with 1)
and look for a grab: the tail's collider must report an owner and the grab bit
(hitFlags & 0x1000), that actor must not be collecting a cap, and
daPly_c::TryGrab(tail) must succeed. On a grab the daPly_c is given Bowser's three
angles (current and previous), the tail goes to BOWSER_TAIL_HOLDING and records
the daPly_c, Bowser's body collider is switched off, Bowser goes to
BOWSER_HOLD_HELD with the daPly_c in mGrabbedPlayer, and the hold countdown starts
at 0x96 (150 frames). */
void daKpaTail_c::ActFree() {
    daKpa_c *bowser = (daKpa_c *)dActor_c::FindWithID(this->mBowserUniqueID);
    this->mdCcAc_c.flags &= ~BOWSER_CC_DISABLED;
    if (bowser->mState == BOWSER_STATE_ARENA_TILT) {
        bowser->SetTangible(1);
        return;
    }
    if (bowser->mState == BOWSER_STATE_DEFEATED) return;
    bowser->SetTangible(1);
    if (this->mdCcAc_c.otherOwner == 0) return;
    if (!(this->mdCcAc_c.hitFlags & DCC_GRAB)) return;
    daPly_c *player = static_cast<daPly_c *>(dActor_c::FindWithID(this->mdCcAc_c.otherOwner));
    if (!player) return;
    if (player->IsCollectingCap())
        return;
    if (!player->TryGrab(*this))
        return;
    /* Read through one pointer on purpose: copying bowser->mAngle.x/.y/.z member
     * by member builds 4 bytes shorter (measured). */
    s16 *ip = &bowser->mAngle.x;
    player->mAngle.x = ip[0];
    player->mAngle.y = ip[1];
    player->mAngle.z = ip[2];
    player->mPrevAngle.x = ip[0];
    player->mPrevAngle.y = ip[1];
    player->mPrevAngle.z = ip[2];
    this->mState = BOWSER_TAIL_HOLDING;
    this->mHeldPlayer = player;
    bowser->SetTangible(0);
    bowser->mHoldState = BOWSER_HOLD_HELD;
    bowser->mGrabbedPlayer = player;
    this->mHoldCountdown = KPA_HOLD_FRAMES;
}

/*
Tail state BOWSER_TAIL_COOLDOWN (1), per frame: once mTimer is above 0x1e (30)
the tail goes back to BOWSER_TAIL_FREE. */
void daKpaTail_c::ActCooldown() {
    if (this->mTimer > KPA_ACT_COOLDOWN_TIMER_FRAMES_LIMIT)
        this->mState = BOWSER_TAIL_FREE;
}

static inline int IsFlagSet(dActor_c *actor, u32 bit) {
    return (actor->mFlags & bit) != 0;
}

static inline int IsHoldingObject(daPly_c *player) {
    return player->mHeldObj != 0;
}

/*
Tail state BOWSER_TAIL_HOLDING (2), per frame. If Bowser is in
BOWSER_STATE_ARENA_TILT, switch his body collider on and go to BOWSER_TAIL_FREE
(the code then carries on with the checks below). If the tail's own mFlags has
bit 0x400, go to cooldown, forget the daPly_c and tell Bowser to let go at once
(BOWSER_HOLD_RELEASE_NOW); that path returns without touching the tail's
collider. Otherwise, with a daPly_c held: if the daPly_c no longer holds an object
(daPly_c::mHeldObj == 0) he is dropped; else a non-zero daPly_c::mAngleYSpeed
refills mHoldCountdown to 0x96 (150) and a zero one counts it down, dropping the
daPly_c when it reaches 0. A drop (daPly_c::DropActor) puts the tail in cooldown
and Bowser in BOWSER_HOLD_RELEASE_AFTER_ANIM. Every other path ends by switching
the tail's collider off. */
void daKpaTail_c::ActHolding() {
    daKpa_c *bowser;
    daPly_c *held;

    bowser = (daKpa_c *)dActor_c::FindWithID(this->mBowserUniqueID);
    if (bowser->mState == BOWSER_STATE_ARENA_TILT) {
        bowser->SetTangible(1);
        this->mState = BOWSER_TAIL_FREE;
    }

    if (IsFlagSet(this, BOWSER_TAIL_RELEASED)) {
        this->mState = BOWSER_TAIL_COOLDOWN;
        this->mHeldPlayer = 0;
        bowser->OnTailReleased();
        bowser->mHoldState = BOWSER_HOLD_RELEASE_NOW;
        return;
    }

    /* Kept: the ROM lays the drop out before the countdown refill and
     * reaches it from two tests. `if (!IsHoldingObject(held) || (no turn &&
     * countdown runs out)) drop; else if (turning) refill;` is 0x140 against
     * 0x134 (the turn is tested again); refill-first if/else-if is 0x12c; nested
     * ifs with early returns are 0x168 (the drop is emitted twice). r95: the
     * same `||` form with the turn read once into an `s16 turn` local is 0x138
     * (the refill becomes a re-tested conditional store after the drop). */
    held = this->mHeldPlayer;
    if (held == 0) goto tail;

    if (!IsHoldingObject(held))
        goto do_drop;

    if (held->mAngleYSpeed != 0)
        goto set_default;
    if (this->mHoldCountdown == 0) goto tail;
    this->mHoldCountdown -= 1;
    if (this->mHoldCountdown != 0) goto tail;

do_drop:
    this->mState = BOWSER_TAIL_COOLDOWN;
    this->mHeldPlayer->DropActor();
    this->mHeldPlayer = 0;
    bowser->OnTailReleased();
    bowser->mHoldState = BOWSER_HOLD_RELEASE_AFTER_ANIM;
    goto tail;

set_default:
    this->mHoldCountdown = KPA_HOLD_FRAMES;

tail:
    this->mdCcAc_c.flags |= BOWSER_CC_DISABLED;
}

/*
The tail's per-frame dispatcher (called from daKpaTail_c::Behavior). Find
Bowser; run the handler for mState through the table at sBowserTailStateTable
(state 0 is ActFree, 1 is ActCooldown, 2 is ActHolding; the call is a
member-function-pointer call on the tail itself); switch the tail's collider off
if Bowser is defeated; count mTimer up and reset it to 0 when the handler
changed mState; clear and refresh the tail's collider (dCc_c::Clear and
Update). */
void daKpaTail_c::TailLoop() {
    daKpa_c *bowser = (daKpa_c *)dActor_c::FindWithID(this->mBowserUniqueID);
    int idx = this->mState;
    (this->*sBowserTailStateTable[idx])();
    if (bowser->mState == BOWSER_STATE_DEFEATED) {
        this->mdCcAc_c.flags |= BOWSER_CC_DISABLED;
    }
    this->mTimer++;
    if (idx != this->mState) {
        this->mTimer = 0;
    }
    this->mdCcAc_c.Clear();
    this->mdCcAc_c.Update();
}

/*
Landing effect for the variant-2 fight (nothing happens for the other variants):
dActor_c::Earthquake at his position with the fx32 argument 0x7d0000 (2000.0,
the same value daKirai_c passes when a bomb goes off) and a FIRERING actor
(0x119) spawned at his position. */
void daKpa_c::SpawnShockwave() {
    struct Vector3 v;
    if (this->mVariantID != BOWSER_FIGHT_SKY) return;
    v.x = this->mPos.x;
    v.y = this->mPos.y;
    v.z = this->mPos.z;
    Earthquake(v, FX32_CONST(2000));
    dActor_c::Spawn(BOWSER_ACTOR_FIRERING, 0, mPos, 0, this->mAreaId, -1);
}

/*
Landing-dust helper. On a frame where the floor collider reports a fresh ground
hit (dBgCh_Actr::JustHitGround), add one to the u16 counter passed in (every
caller passes the address of mStepCounter) and, while that counter is still
below 4, spawn landing dust at his position and play sound 0xbd at his
camera-space position. */
void daKpa_c::BounceEffects(u16 *counter) {
    if (this->mWithMeshClsn.JustHitGround() == 0)
        return;
    *counter = *counter + 1;
    if (*counter >= KPA_MAX_BOUNCE_EFFECTS)
        return;
    struct Vector3 v;
    v.x = this->mPos.x;
    v.y = this->mPos.y;
    v.z = this->mPos.z;
    this->LandingDustAt(v, 0);
    PlayBank3SoundAtPosition(BOWSER_SND_LAND_SOFT, &mCamSpacePos);
}

/*
True once the model's animation has reached its last frame or will reach it on
the coming advance (dExtFrameCtrl_c::Finished, or WillHitFrame(frame count - 1)). */
bool daKpa_c::Bowser_IsAnimAtLastFrame(){
    return mAnmModel.Finished() ||
           mAnmModel.WillHitFrame((unsigned short)(mAnmModel.GetFrameCount() - 1));
}

/*
Per-frame model placement, called from Behavior. 1) On the ground and not held,
set mAngle.x from the floor normal mGroundNormal and mAngle.y, and mAngle.z from the
normal and mAngle.y - 0x4000 (a quarter turn), both through GetPitchAlongHeading.
2) Build the model matrix in gScratchMtx: translation = position >> 3
(Vec3_Asr by 3; the foot points below are shifted left 3 on the way back out),
then rotations about Y, X and Z; copy it into the model and apply opacity
mOpacity >> 3 (0..31). 3) For skeleton nodes 3 and 6 (mAnmModel.data.transforms
[3] and [6]) multiply the node matrix by the model matrix (the product lands
back in gScratchMtx), read its translation and shift it left 3 to
full scale: node 3 gives mFootPosB, node 6 gives mFootPosA, each with Y replaced
by his own Y. 4) Unless mDropsShadow is 0, probe the floor with a dBgCh_Gnd from
0x32000 (50 units) above him (floor height clsnY, or his own Y if there is
none), build the shadow matrix there and call DropShadowRadHeight with radius
0x140000 (320) and height 0x64000 (100). */
void daKpa_c::UpdateModelMatrix() {
    Matrix4x3 saved;
    Vector3 pos;
    Vector3 v;
    Vector3 v2;

    if (this->mWithMeshClsn.IsOnGround() != 0 && this->mHoldState == BOWSER_HOLD_NONE) {
        this->mAngle.x = GetPitchAlongHeading(&this->mGroundNormal, this->mAngle.y);
        this->mAngle.z = GetPitchAlongHeading(&this->mGroundNormal, (s16)(this->mAngle.y - DEG(90)));
    }
    Vec3_Asr(&v, &this->mPos, KPA_POS_SHIFT);
    Matrix4x3_FromTranslation(&gScratchMtx, v.x, v.y, v.z);
    Matrix4x3_ApplyInPlaceToRotationY(&gScratchMtx, this->mAngle.y);
    Matrix4x3_ApplyInPlaceToRotationX(&gScratchMtx, this->mAngle.x);
    Matrix4x3_ApplyInPlaceToRotationZ(&gScratchMtx, this->mAngle.z);
    this->mAnmModel.mat4x3 = gScratchMtx;
    this->mAnmModel.ApplyOpacity((unsigned char)(this->mOpacity >> 3), 1);
    saved = gScratchMtx;
    this->mFootPosB.x = 0;
    this->mFootPosB.y = 0;
    this->mFootPosB.z = 0;
    MTX_Concat43(&this->mAnmModel.data.transforms[KPA_FOOT_B_JOINT], &gScratchMtx, &gScratchMtx);
    this->mFootPosB.x = gScratchMtx.t.x;
    this->mFootPosB.y = gScratchMtx.t.y;
    this->mFootPosB.z = gScratchMtx.t.z;
    Vec3_LslInPlace(&this->mFootPosB, KPA_POS_SHIFT);
    this->mFootPosB.y = this->mPos.y;
    this->mFootPosA.x = 0;
    this->mFootPosA.y = 0;
    this->mFootPosA.z = 0;
    gScratchMtx = saved;
    MTX_Concat43(&this->mAnmModel.data.transforms[KPA_FOOT_A_JOINT], &gScratchMtx, &gScratchMtx);
    this->mFootPosA.x = gScratchMtx.t.x;
    this->mFootPosA.y = gScratchMtx.t.y;
    this->mFootPosA.z = gScratchMtx.t.z;
    Vec3_LslInPlace(&this->mFootPosA, KPA_POS_SHIFT);
    this->mFootPosA.y = this->mPos.y;
    if (this->mDropsShadow == 0)
        return;
    {
        dBgCh_Gnd rc;
        pos.x = this->mPos.x;
        pos.y = this->mPos.y;
        pos.z = this->mPos.z;
        pos.y = pos.y + FX32_CONST(50);
        rc.SetObjAndPos(pos, 0);
        if (rc.DetectClsn())
            pos.y = rc.clsnY;
        else
            pos.y = this->mPos.y;
        Vec3_Asr(&v2, &pos, KPA_POS_SHIFT);
        Matrix4x3_FromTranslation(&gScratchMtx, v2.x, v2.y, v2.z);
        this->mShadowMtx = gScratchMtx;
        DropShadowRadHeight(this->mShadowModel, this->mShadowMtx, FX32_CONST(320), FX32_CONST(100), KPA_SHADOW_ALPHA);
    }
}

/*
First animation of the turn / intro sequence: play animation 0x13 once; when it
reaches its last frame, set mHorzSpeed to 0x3000 (3.0) and return 1, otherwise
return 0. The sequence continues with 0x11 looping (SetAnimSlowGait) and ends
with 0x12 (SetAnimLookDownStopWalk); the intro and turn handlers use it. */
int daKpa_c::SetAnimLookUpAndWalk() {
    InitAnimation(ANIM_WALK_ST, ANIM_PLAY_ONCE);
    int r = Bowser_IsAnimAtLastFrame();
    if (r != 0) {
        this->mHorzSpeed = FX32_CONST(3);
        return 1;
    }
    return 0;
}

/*
Play animation 0x11 looping with mHorzSpeed 0x3000 (3.0); return whether it is at
its last frame. */
int daKpa_c::SetAnimSlowGait() {
    InitAnimation(ANIM_WALK, 0);
    this->mHorzSpeed = FX32_CONST(3);
    return Bowser_IsAnimAtLastFrame();
}

/*
Play animation 0x12 once with mHorzSpeed 0; return whether it is at its last
frame. */
int daKpa_c::SetAnimLookDownStopWalk() {
    InitAnimation(ANIM_WALK_ED, ANIM_PLAY_ONCE);
    this->mHorzSpeed = 0;
    return Bowser_IsAnimAtLastFrame();
}

/*
The intro conversation, one step per mTalkStep (nothing happens without a target
daPly_c). Step 0: daPly_c::StartTalk(this, 1); when it succeeds, mState becomes
BOWSER_STATE_INTRO and the step advances. Step 1: once daPly_c::GetTalkState() is
0, show message sIntroTalkMessages[mVariantID] (0xcc, 0xce or 0xd0 in the ROM) at
a point 200 units out along mAngle.y and 200 units up (the sin/cos table scaled
by 0xc8, Y + 0xc8000); when that succeeds, advance and play sound 0xb7. Step 2:
when GetTalkState() returns -1, go to BOWSER_STATE_JUMP for variant 1 and
BOWSER_STATE_IDLE otherwise, advance, set mCutsceneStep to 4 and run
UpdateIntroCamera once (its step 4 clears bit 0x8 of Camera::mFlags). */
void daKpa_c::RunIntroTalk() {
    daPly_c *player = this->mTargetPlayer;
    if (player == 0)
    {
        return;
    }
    switch (this->mTalkStep)
    {
        case BOWSER_TALK_STEP_START:
            if (player->StartTalk(*this, 1) == 0) {
                return;
            }
            this->mState = BOWSER_STATE_INTRO;
            this->mTalkStep++;
            return;

        case BOWSER_TALK_STEP_MESSAGE:
            if (player->GetTalkState() != PLAYER_TALK_STARTING) {
                return;
            }
            {
                int pos[3];
                int x;
                int y;
                int z;
                int y2;
                int scale;
                int msg;
                s16 *msgs;
                u16 ang;
                s16 sx;
                s16 sz;
                /* pos[] is first filled with his position and then overwritten
                 * before use; dropping those first three stores builds 12 bytes
                 * shorter (measured). */
                x = this->mPos.x;
                pos[0] = x;
                y = this->mPos.y;
                scale = KPA_INTRO_MSG_OFFSET;
                pos[1] = y;
                z = this->mPos.z;
                y2 = y + FX32_CONST(200);
                pos[2] = z;
                ang = this->mAngle.y;
                msgs = sIntroTalkMessages;
                sx = FX_SinIdx(ang >> 4);
                pos[0] = sx * scale + x;
                ang = this->mAngle.y;
                sz = FX_CosIdx(ang >> 4);
                pos[1] = y2;
                pos[2] = sz * scale + z;
                msg = msgs[this->mVariantID];
                if (this->mTargetPlayer->ShowMessage(
                        *this, msg, reinterpret_cast<const Vector3 *>(pos), 0, 0) == 0) {
                    return;
                }
            }
            this->mTalkStep++;
            PlayBank3SoundAtPosition(BOWSER_SND_TALK_START, &mCamSpacePos);
            return;

        case BOWSER_TALK_STEP_WAIT_END:
            if (player->GetTalkState() != (-1)) {
                return;
            }
            if ((this->mVariantID) == BOWSER_FIGHT_FIRE_SEA)
            {
                this->mState = BOWSER_STATE_JUMP;
            }
            else
            {
                this->mState = BOWSER_STATE_IDLE;
            }
            this->mTalkStep++;
            this->mCutsceneStep = INTRO_CAM_STEP_RELEASE;
            UpdateIntroCamera();
            return;
    }
}

/*
State BOWSER_STATE_INTRO_WAIT (5): run the intro camera (UpdateIntroCamera),
stand still on the idle animation (0x10) and run the conversation
(RunIntroTalk), whose step 0 moves him to BOWSER_STATE_INTRO. */
void daKpa_c::ActWait() {
    UpdateIntroCamera();
    this->mHorzSpeed = 0;
    InitAnimation(BOWSER_ANIM_IDLE, 0);
    RunIntroTalk();
}

/*
State BOWSER_STATE_INTRO (6): run the intro camera (UpdateIntroCamera), then by
mStep. Step 0: SetAnimLookUpAndWalk (animation 0x13), advancing when it returns 1.
Steps 1 and 2: SetAnimSlowGait (animation 0x11 looping); each completed loop
advances the step, and variant 2 advances it by two (from step 1 it skips step 2). Step 3:
SetAnimLookDownStopWalk (animation 0x12); when it returns 1, switch to the idle
animation and advance. Later steps: the conversation (RunIntroTalk). */
void daKpa_c::ActIntroWalk() {
    u8 step;
    UpdateIntroCamera();
    step = this->mStep;
    if (step == 0) {
        if (SetAnimLookUpAndWalk() == 0)
            return;
        this->mStep++;
        return;
    }
    if (step <= KPA_WALK_STEPS_SLOW_GAIT) {
        if (SetAnimSlowGait() == 0)
            return;
        this->mStep++;
        if (this->mVariantID == BOWSER_FIGHT_SKY) {
            this->mStep++;
        }
        return;
    }
    if (step == KPA_WALK_STEP_LOOK_DOWN) {
        if (SetAnimLookDownStopWalk() == 0)
            return;
        InitAnimation(BOWSER_ANIM_IDLE, 0);
        this->mStep++;
        return;
    }
    RunIntroTalk();
}

/*
Idle pick for variant 0, called from ActDefault. With mPickToggle 0: if
he faces the target (BOWSER_COND_FACING_TARGET), go to BOWSER_STATE_ANIM_CHAIN
when mDistToTarget < 0x5dc000 (1500 units) and BOWSER_STATE_HOP otherwise; if not,
BOWSER_STATE_TURN_TO_TARGET; then set the toggle and reset mAnimSpeed to 0x1000
(1.0). With mPickToggle set: clear it; unless mSkipIdleRoll is set (then clear
that and turn), one draw in ten (random >> 16, modulo 10, equal to 0) picks
BOWSER_STATE_PLAY_ANIM_0F, otherwise BOWSER_STATE_TURN_TO_TARGET. */
void daKpa_c::BitdwActions() {
    if (this->mPickToggle == 0) {
        if (this->mCondFlags & BOWSER_COND_FACING_TARGET) {
            if (this->mDistToTarget < FX32_CONST(1500))
                this->mState = BOWSER_STATE_ANIM_CHAIN;
            else
                this->mState = BOWSER_STATE_HOP;
        } else {
            this->mState = BOWSER_STATE_TURN_TO_TARGET;
        }
        this->mPickToggle++;
        this->mAnimSpeed = FX32_CONST(1.0);
    } else {
        this->mPickToggle = 0;
        if (this->mSkipIdleRoll == 0) {
            unsigned int v = (unsigned int)RandomIntInternal(&gActorRng.value) >> 0x10;
            if (v % KPA_CHANCE_DIVISOR == 0)
                this->mState = BOWSER_STATE_PLAY_ANIM_0F;
            else
                this->mState = BOWSER_STATE_TURN_TO_TARGET;
        } else {
            this->mSkipIdleRoll = 0;
            this->mState = BOWSER_STATE_TURN_TO_TARGET;
        }
    }
}

/*
Idle pick for variant 1, called from ActDefault. With mPickToggle set:
clear it and go to BOWSER_STATE_TURN_TO_TARGET. Otherwise, if he is not facing
the target, BOWSER_STATE_TURN_TO_TARGET; if he is, and DistToCPlayer() <
0x514000 (1300 units), a draw modulo 10 below mVanishChance picks
BOWSER_STATE_VANISH_DASH (mVanishChance then drops to 3 if it was above 3, else
to 1) and anything else picks BOWSER_STATE_FIREBALLS (mVanishChance back to 5);
if the daPly_c is farther away, BOWSER_STATE_CHARGE, upgraded to
BOWSER_STATE_JUMP on a draw below 5 when mDistToCenter is between 0x1f4000 (500
units) and 0x5dc000 (1500 units). Every path except the cleared-toggle one sets
the toggle. */
void daKpa_c::BitfsActions() {
    unsigned int m;

    if (this->mPickToggle == 0) {
        if ((this->mCondFlags & BOWSER_COND_FACING_TARGET) != 0) {
            if (this->DistToCPlayer() < FX32_CONST(1300)) {
                m = ((unsigned int)RandomIntInternal(&gActorRng.value) >> 0x10) % KPA_CHANCE_DIVISOR;
                if (m < this->mVanishChance) {
                    this->mState = BOWSER_STATE_VANISH_DASH;
                    if (this->mVanishChance > KPA_VANISH_CHANCE_REDUCED)
                        this->mVanishChance = KPA_VANISH_CHANCE_REDUCED;
                    else
                        this->mVanishChance = 1;
                } else {
                    this->mState = BOWSER_STATE_FIREBALLS;
                    this->mVanishChance = KPA_VANISH_CHANCE_START;
                }
            } else {
                this->mState = BOWSER_STATE_CHARGE;
                if (this->mDistToCenter > FX32_CONST(500) && this->mDistToCenter < FX32_CONST(1500)) {
                    m = ((unsigned int)RandomIntInternal(&gActorRng.value) >> 0x10) % KPA_CHANCE_DIVISOR;
                    if (m < 5) /* 5 in 10: jump */
                        this->mState = BOWSER_STATE_JUMP;
                }
            }
        } else {
            this->mState = BOWSER_STATE_TURN_TO_TARGET;
        }
        this->mPickToggle++;
    } else {
        this->mPickToggle = 0;
        this->mState = BOWSER_STATE_TURN_TO_TARGET;
    }
}

/*
Choose an attack for variant 2, called from BitsActions. If he faces the
target: with DistToCPlayer() < 0x3e8000 (1000 units), a draw modulo 10 below 4
picks BOWSER_STATE_FIREBALLS, else a second draw below 8 picks
BOWSER_STATE_FIRE_BREATH, else BOWSER_STATE_ANIM_CHAIN (mFireTimer is cleared and
mAnimSpeed set to 0x1000 on all three); with the daPly_c farther away a draw below
5 picks BOWSER_STATE_JUMP, else BOWSER_STATE_CHARGE. If he does not face the
target, BOWSER_STATE_TURN_TO_TARGET. */
void daKpa_c::BitsActionList() {
    dActor_c *a = this;
    if (this->mCondFlags & BOWSER_COND_FACING_TARGET) {
        if (a->DistToCPlayer() < FX32_CONST(1000)) {
            if (((unsigned)RandomIntInternal(&gActorRng.value) >> 0x10) % KPA_CHANCE_DIVISOR < 4) { /* 4 in 10: fireballs */
                this->mState = BOWSER_STATE_FIREBALLS;
            } else if (((unsigned)RandomIntInternal(&gActorRng.value) >> 0x10) % KPA_CHANCE_DIVISOR < 8) { /* next 4 in 10: fire breath */
                this->mState = BOWSER_STATE_FIRE_BREATH;
            } else {
                this->mState = BOWSER_STATE_ANIM_CHAIN;
            }
            this->mFireTimer = 0;
            this->mAnimSpeed = FX32_CONST(1.0);
        } else if (((unsigned)RandomIntInternal(&gActorRng.value) >> 0x10) % KPA_CHANCE_DIVISOR < 5) { /* 5 in 10: jump, otherwise charge */
            this->mState = BOWSER_STATE_JUMP;
        } else {
            this->mState = BOWSER_STATE_CHARGE;
        }
    } else {
        this->mState = BOWSER_STATE_TURN_TO_TARGET;
    }
}

/*
Pick BOWSER_STATE_JUMP (the choice for variants with mChooseJumpOnly set). */
void daKpa_c::SetActBigJump() {
    this->mState = BOWSER_STATE_JUMP;
}

/*
Idle pick for variant 2, called from ActDefault. With mPickToggle 0:
BitsActionList, or SetActBigJump when mChooseJumpOnly is set, then set
the toggle. With the toggle set: clear it and go to
BOWSER_STATE_TURN_TO_TARGET. */
void daKpa_c::BitsActions() {
    if (this->mPickToggle == 0)
    {
        if (this->mChooseJumpOnly == 0)
        {
            BitsActionList();
        }
        else
        {
            SetActBigJump();
        }
        (this->mPickToggle)++;
        return;
    }
    this->mPickToggle = 0;
    this->mState = BOWSER_STATE_TURN_TO_TARGET;
}

/*
Fall catch for the variant-2 jumps: if he is moving down (mSpeed.y < 0) and
mPos.y is below mHomePos.y - 0x12c000 (300 units below the arena level), put him
at X = Z = 0, 0x7d0000 (2000 units) above the arena level, with both speeds
zeroed. */
void daKpa_c::ResetFallenOffStage() {
    int vy = this->mSpeed.y;
    if (vy >= 0) return;
    int thresh = this->mHomePos.y - FX32_CONST(300);
    int cur = this->mPos.y;
    if (cur >= thresh) return;
    this->mPos.z = 0;
    this->mPos.x = this->mPos.z;
    this->mPos.y = this->mHomePos.y + FX32_CONST(2000);
    this->mSpeed.y = 0;
    this->mHorzSpeed = 0;
}

/*
State BOWSER_STATE_WAIT_ANIM_END (0x12): back to BOWSER_STATE_IDLE once the
animation is at its last frame. */
void daKpa_c::ActIdle() {
    int done = Bowser_IsAnimAtLastFrame();
    if (done) {
        this->mState = BOWSER_STATE_IDLE;
    }
}

/*
State BOWSER_STATE_IDLE (0): clear mAirborne, play the idle animation (0x10), zero
mSpinSpeed and both speeds, then let the variant pick the next state:
BitdwActions (variant 0), BitfsActions (variant 1) or
BitsActions (variant 2; variant 3 was folded into 0 at init). */
void daKpa_c::ActDefault() {
    this->mAirborne = 0;
    InitAnimation(BOWSER_ANIM_IDLE, 0);
    this->mSpinSpeed = 0;
    this->mHorzSpeed = 0;
    this->mSpeed.y = 0;
    if (this->mVariantID == BOWSER_FIGHT_DARK_WORLD)
        BitdwActions();
    else if (this->mVariantID == BOWSER_FIGHT_FIRE_SEA)
        BitfsActions();
    else
        BitsActions();
}

/*
State BOWSER_STATE_ANIM_CHAIN (0xf): mHorzSpeed 0. While animation 8 is playing
(gKoopaFireStAnimationFile is entry 8 of the animation table), sound 0xb5 plays when
frame 8 is crossed. At the last frame of an animation: after animation 8
(gKoopaFireStAnimationFile) start animation 6, after animation 6 (gKoopaFireAnimationFile)
start animation 7, after animation 7 (gKoopaFireEdAnimationFile) go back to
BOWSER_STATE_IDLE, and after any other animation (the one playing when the state
is entered) start animation 8; the three are started with 0x40000000 (play once). */
void daKpa_c::ActBreathFire() {
    this->mHorzSpeed = 0;
    if ((int)this->mAnmModel.file == (int)gKoopaFireStAnimationFile.filePtr) {
        if (this->mAnmModel.WillHitFrame(8 /* frame the fireball leaves the mouth */)) {
            PlayBank3SoundAtPosition(BOWSER_SND_B5, &mCamSpacePos);
        }
    }
    if (Bowser_IsAnimAtLastFrame() == 0) return;
    if ((int)this->mAnmModel.file == (int)gKoopaFireStAnimationFile.filePtr) {
        InitAnimation(ANIM_FIRE, ANIM_PLAY_ONCE);
        return;
    }
    if ((int)this->mAnmModel.file == (int)gKoopaFireAnimationFile.filePtr) {
        InitAnimation(ANIM_FIRE_ED, ANIM_PLAY_ONCE);
        return;
    }
    if ((int)this->mAnmModel.file == (int)gKoopaFireEdAnimationFile.filePtr) {
        this->mState = BOWSER_STATE_IDLE;
        return;
    }
    InitAnimation(ANIM_FIRE_ST, ANIM_PLAY_ONCE);
}

/*
State BOWSER_STATE_TURN_TO_TARGET (0xe). Each frame turn mAngle.y toward
mAngleToTarget by 0x400 (5.6 degrees) for variant 1 and for mHealth above 2, by
0x300 (4.2 degrees) at mHealth 2, by 0x200 (2.8 degrees) otherwise
(ApproachLinear). Then by mStep. Step 0: clear mStepCounter and run
SetAnimLookUpAndWalk (animation 0x13); advance when it returns 1. Steps 1 and 2:
SetAnimSlowGait (animation 0x11 looping); each finished loop counts in
mStepCounter, and if BOWSER_COND_BREATHING is set it is cleared after five loops
and nothing else happens; otherwise, once the angle difference measured before
this frame's turn is under 0x2000 (45 degrees), restart the animation, advance
the step and clear the counter. Later: SetAnimLookDownStopWalk
(animation 0x12), then BOWSER_STATE_IDLE when it returns 1. */
void daKpa_c::ActWalkToMario() {
    int angleDiff;
    short step;

    angleDiff = this->GetSubtraction(this->mAngle.y, this->mAngleToTarget);

    if (this->mVariantID == BOWSER_FIGHT_FIRE_SEA) {
        step = DEG(5.625);
    } else {
        int t = this->mHealth;
        if (t > KPA_HEALTH_FULL_SPEED) {
            step = DEG(5.625);
        } else if (t == KPA_HEALTH_FULL_SPEED) {
            step = DEG(4.21875);
        } else {
            step = DEG(2.8125);
        }
    }
    ApproachLinear(this->mAngle.y, this->mAngleToTarget, step);

    if (this->mStep == 0) {
        this->mStepCounter = 0;
        if (SetAnimLookUpAndWalk() == 0)
            return;
        (this->mStep)++;
        return;
    }
    if (this->mStep <= KPA_WALK_STEPS_SLOW_GAIT) {
        if (SetAnimSlowGait() == 0)
            return;
        (this->mStepCounter)++;
        if (this->mCondFlags & BOWSER_COND_BREATHING) {
            if (this->mStepCounter < KPA_BREATH_STEPS) return;
            this->mCondFlags &= ~BOWSER_COND_BREATHING;
            return;
        }
        if (angleDiff >= DEG(45))
            return;
        this->mAnmModel.currFrame = 0;
        (this->mStep)++;
        this->mStepCounter = 0;
        return;
    }
    if (SetAnimLookDownStopWalk() != 0)
        this->mState = BOWSER_STATE_IDLE;
}

/*
State BOWSER_STATE_VANISH_DASH (0x10). The body collider is switched off every
frame. Step 0: target opacity 0, mStepCounter = 0x1e; play sound 0xb9 on the first
frame (mTimer == 0); when mOpacity reaches 0, face the target and advance. Step 1:
dash at mHorzSpeed 0x64000 (100.0) while the counter (decremented each frame)
was still non-zero; the dash ends (step 2, facing the target again) when the
counter runs out, when the angle to the target is over 0x4000 (90 degrees) and
the target is more than 0x1f4000 (500 units) away, or when the floor collider
says he is off the ground (position restored to mLastGroundPos, speed 0). Step 2:
speed 0, target opacity 0xff; when fully visible, return to BOWSER_STATE_IDLE and
switch the body collider back on. */
void daKpa_c::ActTeleport() {
    this->mdCcAcPos_c.flags |= BOWSER_CC_DISABLED;
    switch (this->mStep)
    {
        case TELEPORT_STEP_FADE_OUT:
            this->mTargetOpacity = 0;
            this->mStepCounter = 0x1e; /* teleport phase length in frames */
            if ((this->mTimer) == 0)
            {
                PlayBank3SoundAtPosition(BOWSER_SND_VANISH, &mCamSpacePos);
            }
            if ((this->mOpacity) != 0)
            {
                return;
            }
            this->mStep++;
            this->mAngle.y = this->mAngleToTarget;
            return;

        case TELEPORT_STEP_DASH:
            {
                int endDash = 0;
                int sub;
                if (this->mStepCounter-- != 0)
                {
                    this->mHorzSpeed = FX32_CONST(100);
                }
                else
                {
                    endDash = 1;
                }
                sub = this->GetSubtraction(this->mAngle.y, this->mAngleToTarget);
                if (sub > DEG(90))
                {
                    if ((this->mDistToTarget) > FX32_CONST(500))
                    {
                        endDash = 1;
                    }
                }
                if (this->mWithMeshClsn.IsOnGround() == 0)
                {
                    this->mPos = this->mLastGroundPos;
                    endDash = 1;
                    this->mHorzSpeed = 0;
                }
                if (endDash == 0)
                {
                    return;
                }
                this->mStep = TELEPORT_STEP_FADE_IN;
                this->mAngle.y = this->mAngleToTarget;
                return;
            }

        case TELEPORT_STEP_FADE_IN:
            this->mHorzSpeed = 0;
            this->mTargetOpacity = KPA_OPACITY_FULL;
            if ((this->mOpacity) == KPA_OPACITY_FULL)
            {
                this->mState = BOWSER_STATE_IDLE;
                this->mdCcAcPos_c.flags &= ~BOWSER_CC_DISABLED;
            }
            return;

        default:
            return;
    }
}

/*
State BOWSER_STATE_FIRE_BREATH (8). While animation 0x15 plays, or animation 0x16
after frame 0x2a (gKoopaFire3AnimationFile and gKoopaFire3StAnimationFile are entries 0x15
and 0x16 of the animation table): keep the looping sound 0x180 going, spawn a
KOOPAFIRE every 5th frame of mFireTimer at his position plus 200 units out along
mPrevAngle.y and 0xb4000 (180 units) up, with the angles mPrevAngle.x/.y/.z as
rotation and spawn parameter (random modulo 10) << 10 | 1, or | 0x11 while the
frame number is 0xf..0x13; mFireTimer counts the frames in that window.
BOWSER_COND_BREATHING is set every call. At the last frame of an animation, by
mStep: 0 starts animation 0x16 (once) with sound 0xb5, 1 starts 0x15 (looping),
2 starts 0x17 (once), 3 goes to BOWSER_STATE_IDLE and clears the flag. */
void daKpa_c::ActSpitFireIntoSky() {
    if (mAnmModel.file == gKoopaFire3AnimationFile.filePtr ||
        (mAnmModel.file == gKoopaFire3StAnimationFile.filePtr &&
         (u16)((u32)mAnmModel.currFrame >> 12) > 0x2a /* frame the flames begin */)) {
        int frame = (u16)((u32)mAnmModel.currFrame >> 12);
        if (mSoundID != BOWSER_SND_FIRE_LOOP)
            mSoundHandle = 0;
        mSoundID = BOWSER_SND_FIRE_LOOP;
        mSoundHandle = Sound::PlayLong(mSoundHandle, KPA_SOUND_BANK, mSoundID, mCamSpacePos, 0);
        if (mFireTimer % KPA_FIRE_PERIOD == 0) {
            Vector3 pos = mPos;
            pos.x += FX_SinIdx((u16)mPrevAngle.y >> 4) * KPA_SKY_FIRE_MOUTH_OFFSET;
            pos.y += FX32_CONST(180);
            pos.z += FX_CosIdx((u16)mPrevAngle.y >> 4) * KPA_SKY_FIRE_MOUTH_OFFSET;
            if (frame >= KPA_SKY_FIRE_START_FRAME && frame < KPA_SKY_FIRE_END_FRAME) {
                dActor_c::Spawn(BOWSER_ACTOR_KOOPAFIRE,
                                ((u32)RandomIntInternal(&gActorRng.value) >> 16) % KPA_CHANCE_DIVISOR << KPA_FIRE_ROW_SHIFT |
                                    KPA_FIRE_PARAM_AIMED,
                                pos, &mPrevAngle, mAreaId, -1);
            } else {
                dActor_c::Spawn(BOWSER_ACTOR_KOOPAFIRE,
                                ((u32)RandomIntInternal(&gActorRng.value) >> 16) % KPA_CHANCE_DIVISOR << KPA_FIRE_ROW_SHIFT | 1,
                                pos, &mPrevAngle, mAreaId, -1);
            }
        }
        this->mFireTimer++;
    }
    this->mCondFlags |= BOWSER_COND_BREATHING;
    if (Bowser_IsAnimAtLastFrame() == 0)
    {
        return;
    }
    switch (this->mStep)
    {
        case SKY_FIRE_STEP_START:
            InitAnimation(ANIM_FIRE3_ST, ANIM_PLAY_ONCE);
            PlayBank3SoundAtPosition(BOWSER_SND_B5, &mCamSpacePos);
            this->mStep++;
            return;

        case SKY_FIRE_STEP_BREATHE:
            InitAnimation(ANIM_FIRE3, 0);
            this->mStep++;
            return;

        case SKY_FIRE_STEP_END:
            InitAnimation(ANIM_FIRE3_ED, ANIM_PLAY_ONCE);
            this->mStep++;
            return;

        case SKY_FIRE_STEP_DONE:
            this->mState = BOWSER_STATE_IDLE;
            this->mCondFlags &= ~BOWSER_COND_BREATHING;
            return;
    }
}

/*
State BOWSER_STATE_HURT_HOP (0xc), the knock-back after a bomb hit. On the first
frame: mHorzSpeed -0x1c000 (-28.0), mSpeed.y 0x50000 (80.0), mAngle.y = angle to
the centre + 0x8000 (so the negative speed carries him toward the centre),
mAirborne = 1, mAngle.x = -0xc00 and sound 0xb1. On later frames mAngle.x drops by
0xc00 (16.9 degrees) per frame, from its unsigned value 0xf400 (-0xc00): 20 drops,
337.5 degrees in all, until that value is 0xc00 or less, then it is set to 0. By
mStep: 0 plays animation 1 once and clears mStepCounter; 1 runs the landing-dust helper on mStepCounter, plays
animation 2 once when the counter reaches 1 and, at 3, zeroes both speeds and
advances; 2 waits for the last frame, then goes to BOWSER_STATE_PLAY_ANIM_0F when
mHealth is 1 and to BOWSER_STATE_IDLE otherwise; mAirborne is cleared on every
frame of step 2. */
void daKpa_c::ActHitMine() {
    if (this->mTimer == 0) {
        this->mHorzSpeed = -FX32_CONST(28);
        this->mSpeed.y = FX32_CONST(80);
        this->mAngle.y = this->mAngleToCenter + DEG(180);
        this->mAirborne = 1;
        this->mAngle.x = -DEG(16.875);
        PlayBank3SoundAtPosition(BOWSER_SND_LEAP, &mCamSpacePos);
    } else {
        if ((u16)this->mAngle.x > DEG(16.875)) {
            this->mAngle.x -= DEG(16.875);
        } else {
            this->mAngle.x = 0;
        }
    }
    {
        u8 st = this->mStep;
        if (st == 0) {
            InitAnimation(ANIM_DAMAGE2_ST, ANIM_PLAY_ONCE);
            this->mStep++;
            this->mStepCounter = 0;
            return;
        }
        if (st == 1) {
            BounceEffects(&this->mStepCounter);
            if (this->mStepCounter == 1)
                InitAnimation(ANIM_DAMAGE2_ED, ANIM_PLAY_ONCE);
            if (this->mStepCounter < KPA_DAMAGE_FALL_STEPS) return;
            this->mSpeed.y = 0;
            this->mHorzSpeed = 0;
            this->mStep++;
            return;
        }
        if (st != KPA_DAMAGE_WAIT_STEP) return;
        if (Bowser_IsAnimAtLastFrame() != 0) {
            if (this->mHealth == 1) this->mState = BOWSER_STATE_PLAY_ANIM_0F;
            else this->mState = BOWSER_STATE_IDLE;
        }
        this->mAirborne = 0;
    }
}

/*
Jump wind-up: play animation 0xb once; return 1 when the animation will cross
frame 0x20 on this advance, otherwise 0. */
int daKpa_c::SetAnimJump() {
    InitAnimation(ANIM_JUMP1, ANIM_PLAY_ONCE);
    int r = this->mAnmModel.WillHitFrame(KPA_JUMP_RELEASE_FRAME);
    if (r != 0) return 1;
    return 0;
}

/*
Jump landing check. If the floor collider says he is on the ground: zero both
speeds, call SpawnBossLandingDust with his position, play animation 0xc once, play sound
0xb6; for variant 0 also call HitByBowserLanding with the target daPly_c and
(mDistToTarget >= 0x352000, 850 units) when that daPly_c is not in the air; return
1. Otherwise return 0. */
int daKpa_c::BowserLand() {
    struct Vector3 v;
    bool b;
    if(this->mWithMeshClsn.IsOnGround()){
        this->mHorzSpeed = 0;
        this->mSpeed.y = 0;
        v.x = this->mPos.x;
        v.y = this->mPos.y;
        v.z = this->mPos.z;
        SpawnBossLandingDust(&v, 0);
        InitAnimation(ANIM_JUMP2, ANIM_PLAY_ONCE);
        PlayBank3SoundAtPosition(BOWSER_SND_LAND, &mCamSpacePos);
        if(this->mVariantID == BOWSER_FIGHT_DARK_WORLD){
            b = (this->mDistToTarget >= FX32_CONST(850));
            if (!this->mTargetPlayer->IsInAir())
                (this->mTargetPlayer)->HitByBowserLanding(b);
        }
        return 1;
    }
    return 0;
}

/*
Variant 2 only, and only while BOWSER_COND_RECOVERING is set: when mDistToCenter
is above 0x3e8000 (1000 units) set mHorzSpeed to 0x1e000 (30.0). */
void daKpa_c::ShortSecondHop() {
    if (this->mVariantID != BOWSER_FIGHT_SKY) return;
    if (!(this->mCondFlags & BOWSER_COND_RECOVERING)) return;
    if (this->mDistToCenter > FX32_CONST(1000)) {
        this->mHorzSpeed = FX32_CONST(30);
    }
}

/*
State BOWSER_STATE_JUMP (0xd). Step 0: wind-up (SetAnimJump); then
mSpeed.y = 0x28000 (40.0) for variant 2 while BOWSER_COND_RECOVERING is set,
0x32000 (50.0) otherwise; sound 0xb1; zero mHorzSpeed and mStepCounter, let
ShortSecondHop set a horizontal speed, and if it stays 0 snap X and Z to
mLastGroundPos; advance and reset mAnimSpeed to 0x1000. Step 1: variant 2
recovering runs ResetFallenOffStage first; he lands when BowserLand
reports it, or when mPos.y has dropped below mLastGroundPos.y (then, if still
moving vertically, the landing effects are replayed here); landing clears
BOWSER_COND_RECOVERING, zeroes both speeds, puts him at mLastGroundPos.y, advances,
runs SpawnShockwave and, for variant 1, goes to BOWSER_STATE_ARENA_TILT and
records the KOOPA2BG actor's uniqueID in mArenaBgUniqueID. Step 2: at the last
frame, BOWSER_STATE_IDLE. */
void daKpa_c::ActBigJump() {
    unsigned char st = this->mStep;
    Vector3 vec;

    if (st == 0) {
        if (SetAnimJump() == 0)
            return;
        if (this->mVariantID == BOWSER_FIGHT_SKY && (this->mCondFlags & BOWSER_COND_RECOVERING)) {
            this->mSpeed.y = FX32_CONST(40);
        } else {
            this->mSpeed.y = FX32_CONST(50);
        }
        PlayBank3SoundAtPosition(BOWSER_SND_LEAP, &mCamSpacePos);
        this->mStepCounter = 0;
        this->mHorzSpeed = 0;
        ShortSecondHop();
        if (this->mHorzSpeed == 0) {
            this->mPos.x = this->mLastGroundPos.x;
            this->mPos.z = this->mLastGroundPos.z;
        }
        (this->mStep)++;
        this->mAnimSpeed = FX32_CONST(1.0);
        return;
    }
    if (st == 1) {
        if (this->mVariantID == BOWSER_FIGHT_SKY && (this->mCondFlags & BOWSER_COND_RECOVERING)) {
            ResetFallenOffStage();
        }
        if (BowserLand() == 0) {
            if (this->mPos.y >= this->mLastGroundPos.y)
                return;
        }
        if (this->mSpeed.y != 0) {
            vec = this->mPos;
            SpawnBossLandingDust(&vec, 0);
            InitAnimation(ANIM_JUMP2, ANIM_PLAY_ONCE);
        }
        this->mCondFlags &= ~BOWSER_COND_RECOVERING;
        this->mHorzSpeed = 0;
        this->mSpeed.y = 0;
        this->mPos.y = this->mLastGroundPos.y;
        (this->mStep)++;
        SpawnShockwave();
        if (this->mVariantID == BOWSER_FIGHT_FIRE_SEA) {
            void* a;
            this->mState = BOWSER_STATE_ARENA_TILT;
            a = dActor_c::FindWithActorID(BOWSER_ACTOR_KOOPA2BG, 0);
            if (a != 0) {
                this->mArenaBgUniqueID = ((dActor_c *)a)->uniqueID;
            }
        }
        return;
    }
    if (Bowser_IsAnimAtLastFrame() != 0) {
        this->mState = BOWSER_STATE_IDLE;
    }
}

/*
State BOWSER_STATE_HOP (0x11). Step 0: wind-up (SetAnimJump); then
mSpeed.y 0x32000 (50.0), mHorzSpeed 0x19000 (25.0), mStepCounter 0, sound 0xb1,
advance. Step 1: advance once BowserLand reports the landing. Step 2:
BOWSER_STATE_IDLE at the last frame. */
void daKpa_c::ActQuickJump() {
    unsigned char k = this->mStep;
    if (k == 0) {
        if (!SetAnimJump())
            return;
        this->mSpeed.y = FX32_CONST(50);
        this->mHorzSpeed = FX32_CONST(25);
        this->mStepCounter = 0;
        this->mStep++;
        PlayBank3SoundAtPosition(BOWSER_SND_LEAP, &mCamSpacePos);
    } else if (k == 1) {
        if (!BowserLand())
            return;
        this->mStep++;
    } else {
        if (Bowser_IsAnimAtLastFrame()) this->mState = BOWSER_STATE_IDLE;
    }
}

/*
State BOWSER_STATE_PLAY_ANIM_1B (0xa): mHorzSpeed 0, clear mStepCounter on the
first frame, play animation 0x1b once, then BOWSER_STATE_TURN_IN_PLACE at its last
frame. */
void daKpa_c::ActHitEdge() {
    this->mHorzSpeed = 0;
    if (this->mTimer == 0) {
        this->mStepCounter = 0;
    }
    InitAnimation(ANIM_STRETCH, ANIM_PLAY_ONCE);
    int r = Bowser_IsAnimAtLastFrame();
    if (r != 0) {
        this->mState = BOWSER_STATE_TURN_IN_PLACE;
    }
}

/*
State BOWSER_STATE_FIREBALLS (9). On the first frame choose mFireballShots: 3 if
the target daPly_c has 4 or fewer health (daPly_c::GetHealth), else a random 1 to 3
(also when there is no daPly_c). When animation 0x14 (gKoopaFire2AnimationFile is entry
0x14 of the animation table) will cross frame 5, spawn a fireball (SpawnFireball,
horizontal speed 0x1e000 = 30.0, second fx32 argument 0xa000) at his position
plus 0xe8 (232) units out along mAngle.y and 0x58000 (88 units) up, with sound
0x122. At the last frame of an animation: if it was animation 0x14, count the
shot in mStep and go to BOWSER_STATE_IDLE once mStep reaches mFireballShots;
otherwise start animation 0x14; then restart the animation from frame 0. */
void daKpa_c::ActSpitFireOntoFloor() {
    if (this->mTimer == 0) {
        daPly_c *player = this->mTargetPlayer;
        if (player == 0 || player->GetHealth() > KPA_LOW_HEALTH) {
            u32 rnd = RandomIntInternal(&gActorRng.value);
            u32 hi = rnd >> 16;
            u32 m = hi % KPA_CHANCE_DIVISOR;
            this->mFireballShots = (char)((m % KPA_MAX_FIREBALL_SHOTS) + 1);
        } else {
            this->mFireballShots = KPA_MAX_FIREBALL_SHOTS;
        }
    }
    if ((int)this->mAnmModel.file == (int)gKoopaFire2AnimationFile.filePtr) {
        if (this->mAnmModel.WillHitFrame(KPA_FLOOR_FIRE_FRAME)) {
            Vector3 pos = mPos;
            Vector3_16 dir = mAngle;
            pos.x += FX_SinIdx((u16)dir.y >> 4) * KPA_FLOOR_FIRE_MOUTH_OFFSET;
            pos.y += FX32_CONST(88);
            pos.z += FX_CosIdx((u16)dir.y >> 4) * KPA_FLOOR_FIRE_MOUTH_OFFSET;
            dir.x = FX32_CONST(1);
            SpawnFireball(pos, &dir, FX32_CONST(30), FX32_CONST(10), 0);
            PlayBank3SoundAtPosition(BOWSER_SND_FIREBALL, &mCamSpacePos);
        }
    }
    if (Bowser_IsAnimAtLastFrame() != 0) {
        if ((int)this->mAnmModel.file == (int)gKoopaFire2AnimationFile.filePtr) {
            this->mStep++;
            if (this->mStep >= this->mFireballShots) {
                this->mState = BOWSER_STATE_IDLE;
            }
        } else {
            InitAnimation(ANIM_FIRE2, 0);
        }
        this->mAnmModel.currFrame = 0;
    }
}

/*
Turn in place for the caller's frame count: by mStep, play animation 0x13 once,
then 0x12 once (each step ends at the animation's last frame), then the idle
animation; mHorzSpeed 0 and mAngle.y += turnStep every call. Returns 1 once mTimer is
at least minFrames (an unsigned halfword), else 0. */
int daKpa_c::TurnOnTimer(unsigned short minFrames, int turnStep) {
    int done;
    unsigned char step = this->mStep;
    if (step == 0) {
        InitAnimation(ANIM_WALK_ST, ANIM_PLAY_ONCE);
        if (Bowser_IsAnimAtLastFrame() != 0) {
            this->mStep++;
        }
    } else if (step == 1) {
        InitAnimation(ANIM_WALK_ED, ANIM_PLAY_ONCE);
        if (Bowser_IsAnimAtLastFrame() != 0) {
            this->mStep++;
        }
    } else {
        InitAnimation(BOWSER_ANIM_IDLE, 0);
    }
    done = 0;
    this->mHorzSpeed = 0;
    this->mAngle.y += turnStep;
    if (this->mTimer >= minFrames)
        done = 1;
    return done;
}

/*
State BOWSER_STATE_TURN_IN_PLACE (0xb): TurnOnTimer with 0x3e frames and
0x200 (2.8 degrees) per frame, about 177 degrees in all (63 calls, mTimer 0 to
0x3e); BOWSER_STATE_IDLE when it returns 1. */
void daKpa_c::ActTurnFromEdge() {
    int finished = TurnOnTimer(KPA_TURN_FROM_EDGE_FRAMES, DEG(2.8125));
    if (finished != 0) {
        this->mState = BOWSER_STATE_IDLE;
    }
}

/*
State BOWSER_STATE_CHARGE (7). mHorzSpeed is zeroed on the first frame. By mStep:
0 plays animation 0x18 once, clears mStepCounter and, at its last frame, goes to
step 1. Step 1 plays animation 0x19 looping at mHorzSpeed 0x2a000 (42.0) and
steers mAngle.y toward the target by 0x200 per frame; each time that animation
reaches its last frame the counter grows, and the charge ends (step 3) when the
counter exceeds 0xa or, from the second loop on, when the angle to the target is
over 0x2000 (45 degrees) (mParticleHandle is cleared in that second case). Step
3 plays animation 0x1a once, spawns particle 0x101 50 units above him
(Particle::System::New with mParticleHandle) and slows mHorzSpeed to 0 by 0x1000
per frame, going to step 2 once it reaches 0. Step 2 waits for the last frame of that
animation, sets mTimer to 0xa (variant 2) or 0x1e and returns to
BOWSER_STATE_IDLE once mStepCounter has passed it. If the floor collider says he
has left the ground, he goes to BOWSER_STATE_PLAY_ANIM_1B at mLastGroundPos with
speed 0. */
void daKpa_c::ActChargeMario() {
    if (this->mTimer == 0)
        this->mHorzSpeed = 0;

    switch (this->mStep) {
    case CHARGE_STEP_START:
        InitAnimation(ANIM_DUSH_ST, ANIM_PLAY_ONCE);
        this->mStepCounter = 0;
        if (Bowser_IsAnimAtLastFrame() != 0)
            this->mStep = CHARGE_STEP_DASH;
        break;
    case CHARGE_STEP_DASH:
        InitAnimation(ANIM_DUSH, 0);
        this->mHorzSpeed = FX32_CONST(42);
        if (Bowser_IsAnimAtLastFrame() != 0) {
            this->mStepCounter++;
            if (this->mStepCounter > KPA_CHARGE_MAX_STEPS)
                this->mStep = CHARGE_STEP_BRAKE;
            if (this->mStepCounter >= KPA_CHARGE_MIN_STEPS) {
                if (this->GetSubtraction(this->mAngleToTarget, this->mAngle.y) > DEG(45)) {
                    this->mStep = CHARGE_STEP_BRAKE;
                    this->mParticleHandle = 0;
                }
            }
        }
        ApproachLinear(this->mAngle.y, this->mAngleToTarget, DEG(2.8125));
        break;
    case CHARGE_STEP_BRAKE:
        this->mStepCounter = 0;
        InitAnimation(ANIM_DUSH_ED, ANIM_PLAY_ONCE);
        this->mParticleHandle =
            Particle::System::New(this->mParticleHandle, kPtclSlideDust, this->mPos.x,
                                  this->mPos.y + FX32_CONST(50), this->mPos.z, 0, 0);
        if (ApproachLinear(this->mHorzSpeed, 0, FX32_ONE) != 0)
            this->mStep = CHARGE_STEP_SETTLE;
        break;
    case CHARGE_STEP_SETTLE:
        this->mHorzSpeed = 0;
        if (Bowser_IsAnimAtLastFrame() != 0) {
            if (this->mVariantID == BOWSER_FIGHT_SKY)
                this->mTimer = KPA_CHARGE_SETTLE_FRAMES_SKY;
            else
                this->mTimer = KPA_CHARGE_SETTLE_FRAMES;
            if (this->mStepCounter > this->mTimer) {
                this->mState = BOWSER_STATE_IDLE;
                this->mAnimSpeed = FX32_CONST(1.0);
            }
            this->mStepCounter++;
        }
        break;
    default:
        break;
    }

    if (this->mWithMeshClsn.IsOnGround())
        return;
    this->mState = BOWSER_STATE_PLAY_ANIM_1B;
    this->mPos = this->mLastGroundPos;
    this->mHorzSpeed = 0;
}

/*
Bomb hit test: find the closest KIRAI actor (0x11c, daKirai_c); if it reports
that his position is close enough (IsInTriggerRange), set it off
(Explode) and return 1, otherwise return 0. */
int daKpa_c::CheckHitMine() {
    Vector3 v;
    dActor_c *closest = this->ClosestWithActorID(BOWSER_ACTOR_KIRAI);
    if (closest) {
        v.x = this->mPos.x;
        v.y = this->mPos.y;
        v.z = this->mPos.z;
        if (((daKirai_c *)closest)->IsInTriggerRange(&v)) {
            ((daKirai_c *)closest)->Explode();
            return 1;
        }
    }
    return 0;
}

/*
State BOWSER_STATE_THROWN (1), the handler that runs after the tail lets go.
mStepCounter is cleared for the first two frames. The ground height under him is
found with a dBgCh_Gnd probe from 0x96000 (150 units) above mHomePos.y when he is
above mHomePos.y (a floor at most 0x64000 = 100 units below mHomePos.y counts), else
his own Y. Step 0: play animation 9; when he is more than 0xc8000 (200 units)
above that height or mDistToCenter exceeds 0xdac000 (3500 units), pull
mHorzSpeed down to 0x1e000 by 0x4000 per frame if it is higher; run the
landing-dust helper; once on the ground without a fresh hit, zero the speed,
clear mBounceOnLand, advance and play animation 0xd once. Step 1: BOWSER_STATE_IDLE
at the last frame. Every frame, if CheckHitMine reports a bomb hit, mHealth
drops by one: BOWSER_STATE_DEFEATED at 0 or below, BOWSER_STATE_HURT_HOP
otherwise. */
void daKpa_c::ActThrown() {
    if (this->mTimer < KPA_ACT_THROWN_TIMER_FRAMES_LIMIT) {
        this->mStepCounter = 0;
    }

    int referenceY = this->mPos.y;
    if (this->mPos.y > this->mHomePos.y) {
        Vector3 v;
        dBgCh_Gnd rg;
        int base = this->mHomePos.y;
        int zz = this->mPos.z;
        int xx = this->mPos.x;
        int yy = base + FX32_CONST(150);
        v.x = xx;
        v.y = yy;
        v.z = zz;
        rg.SetObjAndPos(v, this);
        if (rg.DetectClsn() != 0) {
            int hy = rg.clsnY;
            if (hy >= this->mHomePos.y - FX32_CONST(100))
                referenceY = hy;
        }
    }

    if (this->mStep == 0) {
        InitAnimation(ANIM_HOLD, 0);

        int dy = this->mPos.y - referenceY;
        if (dy > FX32_CONST(200) || this->mDistToCenter > FX32_CONST(3500)) {
            if (this->mHorzSpeed >= FX32_CONST(30)) {
                ApproachLinear(this->mHorzSpeed, FX32_CONST(30), FX32_CONST(4));
            }
        }

        BounceEffects(&this->mStepCounter);

        if (this->mWithMeshClsn.IsOnGround() != 0) {
            if (this->mWithMeshClsn.JustHitGround() == 0) {
                this->mHorzSpeed = 0;
                this->mBounceOnLand = 0;
                this->mStep++;
                InitAnimation(ANIM_STAND_UP, ANIM_PLAY_ONCE);
            }
        }
    } else {
        if (Bowser_IsAnimAtLastFrame() != 0) {
            this->mState = BOWSER_STATE_IDLE;
        }
    }

    if (CheckHitMine() != 0) {
        this->mHealth--;
        if (this->mHealth <= 0) {
            this->mState = BOWSER_STATE_DEFEATED;
        } else {
            this->mState = BOWSER_STATE_HURT_HOP;
        }
    }
}

/*
Keep him out of sight under the arena during BOWSER_STATE_RECOVER: target
opacity 0; once mOpacity is 0, zero both speeds, put him 0x3e8000 (1000 units)
below mHomePos.y and, if he is 0xed8000 (3800 units) or more from the origin,
pull X and Z back to the circle of radius 0xed8 (3800) in his direction from the
origin. */
void daKpa_c::SetGoalInvisible() {
    this->mTargetOpacity = 0;
    if (this->mOpacity != 0) return;
    this->mHorzSpeed = 0;
    this->mSpeed.y = 0;
    this->mPos.y = this->mHomePos.y - FX32_CONST(1000);
    if (Vec3_HorzLen(&mPos) < FX32_CONST(3800))
        return;
    {
        Vector3 zero;
        int a;
        zero.x = 0;
        zero.y = 0;
        zero.z = 0;
        a = (unsigned short)Vec3_HorzAngle(&zero, &mPos) >> 4;
        this->mPos.x = FX_SinIdx(a) * KPA_ARENA_RADIUS;
        this->mPos.z = FX_CosIdx(a) * KPA_ARENA_RADIUS;
    }
}

/*
State BOWSER_STATE_RECOVER (2), entered when he has fallen 1000 units below the
arena (CheckFallenOffStage). Each frame: ground = mHomePos.y - 0x7d0000 (2000
units below), unless he is at or above mHomePos.y and a dBgCh_Gnd probe from
0x96000 (150 units) above mHomePos.y finds a floor, whose height then replaces it;
hit is set if that floor has a collision ID; BOWSER_COND_RECOVERING is set.
Step 0 (also hides him with SetGoalInvisible): zero mAngle.x/.z on the first frame, then add 0x800
(11.25 degrees) to both each frame until mAngle.x wraps back to 0 (32 frames),
and advance. Step 1: animation 0xb once; from frame 0x20 face the centre, set
mSpeed.y 0x28000 (40.0), sound 0xb1, gravity 0, target opacity 0xff, clear
mStepCounter and advance (before that, keep hiding him). Step 2: while mPos.y >=
mHomePos.y, gravity -0x1000 (-1.0) and steer mHorzSpeed (toward 0 by 0x5000 when
mDistToCenter is under 0x8fc000 / 2300 units for variant 1 or 0x9c4000 / 2500
units otherwise and the floor is within 0x64000 = 100 units of mHomePos.y,
otherwise toward 0x4b000 = 75.0 by 0x2000); on landing (BowserLand)
advance, run SpawnShockwave if the probe found no floor ID, send variant 2
into BOWSER_STATE_JUMP with mAnimSpeed 0x4000 (4.0) and normal gravity -0x2000
when it did, and send variant 1 into BOWSER_STATE_ARENA_TILT (recording the
KOOPA2BG actor); ResetFallenOffStage runs every frame of the step. Step 3: at the
last frame, BOWSER_STATE_IDLE, BOWSER_COND_RECOVERING cleared, gravity -0x2000. */
void daKpa_c::ActJumpOntoStage() {
    Vector3 pos;
    int hit;
    int ground;

    ground = this->mHomePos.y - FX32_CONST(2000);
    hit = 0;
    if (this->mPos.y >= this->mHomePos.y) {
        dBgCh_Gnd rc;
        {
            int pz = this->mPos.z;
            int py = this->mHomePos.y + FX32_CONST(150);
            int px = this->mPos.x;
            pos.x = px;
            pos.y = py;
            pos.z = pz;
        }
        rc.SetObjAndPos(pos, this);
        if (rc.DetectClsn()) {
            ground = rc.clsnY;
            /* GetClsnID reads the hit record, dBgCh_Gnd's dBgPi base at +0x10. */
            if (rc.GetClsnID() != -1)
                hit = 1;
        }
    }

    this->mCondFlags |= BOWSER_COND_RECOVERING;

    switch (this->mStep) {
    case JUMP_ON_STEP_WAIT:
    {
        if (this->mTimer == 0) {
            this->mAngle.z = 0;
            this->mAngle.x = this->mAngle.z;
        }
        this->mAngle.x += DEG(11.25);
        this->mAngle.z += DEG(11.25);
        if ((this->mAngle.x & 0xffff) == 0 /* a full turn of mAngle.x */)
            (this->mStep)++;
        SetGoalInvisible();
        return;
    }
    case JUMP_ON_STEP_JUMP:
        InitAnimation(ANIM_JUMP1, ANIM_PLAY_ONCE);
        if ((((u32)this->mAnmModel.currFrame << 4) >> 16) >= KPA_JUMP_RELEASE_FRAME) {
            this->mAngle.y = this->mAngleToCenter;
            this->mPrevAngle.y = this->mAngle.y;
            this->mSpeed.y = FX32_CONST(40);
            PlayBank3SoundAtPosition(BOWSER_SND_LEAP, &mCamSpacePos);
            this->mVertAccel = 0;
            this->mTargetOpacity = KPA_OPACITY_FULL;
            this->mStepCounter = 0;
            (this->mStep)++;
            return;
        }
        SetGoalInvisible();
        return;
    case JUMP_ON_STEP_FALL:
    {
        int thr;
        if (this->mVariantID == BOWSER_FIGHT_FIRE_SEA) thr = FX32_CONST(2300); else thr = FX32_CONST(2500);
        if (this->mPos.y >= this->mHomePos.y) {
            this->mVertAccel = -FX32_CONST(1.0);
            if (this->mDistToCenter < thr) {
                int d = ground - this->mHomePos.y;
                if (d < 0) d = -d;
                if (d < FX32_CONST(100))
                    ApproachLinear(this->mHorzSpeed, 0, FX32_CONST(5));
                else
                    ApproachLinear(this->mHorzSpeed, FX32_CONST(75), FX32_CONST(2));
            } else {
                ApproachLinear(this->mHorzSpeed, FX32_CONST(75), FX32_CONST(2));
            }
        }
        if (BowserLand()) {
            (this->mStep)++;
            if (hit == 0) {
                SpawnShockwave();
            } else {
                if (this->mVariantID == BOWSER_FIGHT_SKY) {
                    this->mState = BOWSER_STATE_JUMP;
                    this->mAnimSpeed = FX32_CONST(4);
                    this->mVertAccel = -FX32_CONST(2);
                }
            }
            if (this->mVariantID == BOWSER_FIGHT_FIRE_SEA) {
                dActor_c *r;
                this->mState = BOWSER_STATE_ARENA_TILT;
                r = dActor_c::FindWithActorID(BOWSER_ACTOR_KOOPA2BG, 0);
                if (r) this->mArenaBgUniqueID = r->uniqueID;
                this->mVertAccel = -FX32_CONST(2);
            }
        }
        ResetFallenOffStage();
        return;
    }
    case JUMP_ON_STEP_LAND:
        if (Bowser_IsAnimAtLastFrame() != 0) {
            this->mState = BOWSER_STATE_IDLE;
            this->mCondFlags &= ~BOWSER_COND_RECOVERING;
            this->mVertAccel = -FX32_CONST(2);
        }
        return;
    }
}

/*
State BOWSER_STATE_PLAY_ANIM_0F (3): play animation 0xf looping until its last
frame, then BOWSER_STATE_IDLE. */
void daKpa_c::ActDance() {
    InitAnimation(ANIM_VEXING, 0);
    if (Bowser_IsAnimAtLastFrame() != 0) {
        this->mState = BOWSER_STATE_IDLE;
    }
}

/*
The defeat payoff. Switch the body collider off. Variant 2: spawn the LAST_STAR
actor (0x11b, parameter 7) 0xa0000 (160 units) above him. Other variants:
particles 0xad and 0xae 50 units above him, an OBJ_KEY actor (0x11a, parameter =
variant) at his position that receives his mSpinSpeed (daObjKey_c::mSpinSpeed),
and sound 0xbb. */
void daKpa_c::SpawnCollectable() {
    Vector3 base = mPos;
    base.y += FX32_CONST(50);

    mdCcAcPos_c.flags |= BOWSER_CC_DISABLED;

    if (mVariantID == BOWSER_FIGHT_SKY) {
        Vector3 pos = mPos;
        pos.y += FX32_CONST(160);
        dActor_c::Spawn(BOWSER_ACTOR_LAST_STAR, 7 /* param1: the star's variant */, pos, 0, mAreaId, -1);
    } else {
        Particle::System::NewSimple(kPtclBowserDefeatA, base.x, base.y, base.z);
        Particle::System::NewSimple(kPtclBowserDefeatB, base.x, base.y, base.z);
        daObjKey_c *key =
            (daObjKey_c *)dActor_c::Spawn(BOWSER_ACTOR_OBJ_KEY, mVariantID, mPos, 0, mAreaId, -1);
        key->mSpinSpeed = mSpinSpeed;
        PlayBank3SoundAtPosition(BOWSER_SND_DEFEATED, &mCamSpacePos);
    }
}

/*
Defeat step 0 (from ActDead): knock-back launch. Animation 0 once,
mHorzSpeed -0x1c000 (-28.0) for variant 2 and -0x19000 (-25.0) otherwise,
mSpeed.y 0x50000 (80.0), gravity -0x2000 (-2.0), mAngle.y = angle to the centre
+ 0x8000 (so the negative speed carries him toward the centre), clear
mStepCounter, advance, widen the body collider's radius to 0xb4000 (180 units)
and play sound 0xb1. */
void daKpa_c::FlyBackDead() {
    InitAnimation(ANIM_DAMAGE, ANIM_PLAY_ONCE);
    if (this->mVariantID == BOWSER_FIGHT_SKY)
        this->mHorzSpeed = -FX32_CONST(28);
    else
        this->mHorzSpeed = -FX32_CONST(25);
    this->mSpeed.y = FX32_CONST(80);
    this->mVertAccel = -FX32_CONST(2);
    this->mAngle.y = (short)(this->mAngleToCenter + DEG(180));
    this->mStepCounter = 0;
    this->mStep += 1;
    this->mdCcAcPos_c.radius = FX32_CONST(180);
    PlayBank3SoundAtPosition(BOWSER_SND_LEAP, &mCamSpacePos);
}

/*
Defeat step 1: airborne after the launch. Sets mAirborne, runs the landing-dust
helper on mStepCounter; on a fresh ground hit it starts animation 5 once when the
current animation is animation 0 (gKoopaDamageAnimationFile is entry 0 of the
animation table) and halves mHorzSpeed; once on the ground without a fresh hit
it zeroes the speed and advances. LoopLayDownAnimation runs every call. */
void daKpa_c::DeadBounce() {
    this->mAirborne = 1;
    BounceEffects(&this->mStepCounter);
    if (this->mWithMeshClsn.JustHitGround()) {
        if ((int)this->mAnmModel.file == (int)gKoopaDamageAnimationFile.filePtr) {
            InitAnimation(ANIM_DEAD_ST, ANIM_PLAY_ONCE);
        }
        this->mHorzSpeed >>= 1;
    }
    if (this->mWithMeshClsn.IsOnGround()) {
        if (!this->mWithMeshClsn.JustHitGround()) {
            this->mHorzSpeed = 0;
            this->mStep++;
        }
    }
    LoopLayDownAnimation();
}

/*
Defeat step 2: wait for the daPly_c. LoopLayDownAnimation runs first. Returns 1
when the current animation is animation 3 (gKoopaDeadAnimationFile is entry 3 of the
animation table), a target daPly_c exists, he is within 0x258000 (600 units)
horizontally and the daPly_c's facing differs from the angle to the daPly_c by
more than 0x6000 (135 degrees), that is, he is looking toward Bowser; otherwise
0. mStepCounter is cleared on every call. */
int daKpa_c::DeadWaitForMario() {
    int r = 0;
    LoopLayDownAnimation();
    if ((int)this->mAnmModel.file == (int)gKoopaDeadAnimationFile.filePtr) {
        if (this->mTargetPlayer != 0) {
            int *targetPos = &this->mTargetPlayer->mPos.x;
            struct Vector3 v;
            s16 ang;
            v.x = targetPos[0];
            v.y = targetPos[1];
            v.z = targetPos[2];
            ang = this->mTargetPlayer->mAngle.y;
            if (Vec3_HorzDist(&mPos, &v) < FX32_CONST(600)) {
                if (this->GetSubtraction(ang, this->mAngleToTarget) > DEG(135)) r = 1;
            }
        }
    }
    this->mStepCounter = 0;
    return r;
}

/*
Defeat shrink-and-spin for variants 0 and 1, per frame; returns 1 once done.
Particle 0x99 is spawned 50 units above him each frame (mParticleHandle).
Once mScale.x is below 0xccc (about 0.8), mSpinSpeed grows by 0x80 per frame.
While mScale.x is above 0x334 (about 0.2) mScale.x and mScale.z shrink by 0x52 per
frame; after that mScale.y shrinks by 0x29, he rises at 0xa000 (10.0) and gravity
is 0. The result is 1 once mScale.y is below 0x800 (0.5). mAngle.y advances by
mSpinSpeed, mOpacity drops by 2 while above 2, and until done the looping sound
0xba plays (mSoundHandle is reset when the sound ID changes). */
int daKpa_c::DeadTwirlUp() {
    int done = 0;
    Vector3 pos = mPos;
    pos.y += FX32_CONST(50);

    mParticleHandle = Particle::System::New(mParticleHandle, KPA_PTCL_DEFEAT_TWIRL, pos.x, pos.y, pos.z, 0, 0);

    if (this->mScale.x < 0xccc) { /* scale.x below ~0.8: keep accelerating the spin */
        this->mSpinSpeed += 0x80; /* spin acceleration per frame, 16-bit angle */
    }

    if (this->mScale.x > 0x334) { /* scale.x above ~0.2: shrink it sideways */
        this->mScale.x -= FX32_CONST(0.02);
        this->mScale.z -= FX32_CONST(0.02);
    } else {
        this->mScale.y -= 0x29; /* it flattens by this much per frame while it twirls up */
        this->mSpeed.y = FX32_CONST(10);
        this->mVertAccel = 0;
    }

    if (this->mScale.y < FX32_CONST(0.5))
        done = 1;

    this->mAngle.y += this->mSpinSpeed;

    if (this->mOpacity > KPA_TWIRL_FADE_STEP) {
        this->mOpacity -= KPA_TWIRL_FADE_STEP; /* opacity lost per frame while it twirls up */
    }

    if (done == 0) {
        if (this->mSoundID != BOWSER_SND_SHRINK_LOOP)
            this->mSoundHandle = 0;
        this->mSoundID = BOWSER_SND_SHRINK_LOOP;
        this->mSoundHandle =
            Sound::PlayLong(this->mSoundHandle, KPA_SOUND_BANK, this->mSoundID, this->mCamSpacePos, 0);
    }
    return done;
}

/*
Park him after the defeat: X and Z set to 0 (Y kept), scale 0, both speeds and
gravity 0, no shadow, body collider switched off. */
void daKpa_c::DeadHide() {
    int y = this->mPos.y;

    this->mPos.x = 0;
    this->mPos.y = y;
    this->mPos.z = 0;
    this->mScale.x = 0;
    this->mScale.y = 0;
    this->mScale.z = 0;
    this->mHorzSpeed = 0;
    this->mSpeed.y = 0;
    this->mVertAccel = 0;
    this->mDropsShadow = 0;
    this->mdCcAcPos_c.flags |= BOWSER_CC_DISABLED;
}

/*
Defeat conversation and shrink for variants 0 and 1 (defeat step 3). mStepCounter
is the phase: while it is 0 or 1 the conversation runs by mTalkStep, then
DeadTwirlUp runs each frame and, when it returns 1,
DeadHide and SpawnCollectable run and this returns 1. Talk step 0:
daPly_c::StartTalk(this, 1); on success change the music volume (0x14, 0x15666)
and advance. Step 1: once GetTalkState() is 0, show message 0xcd (variant 0) or
0xcf at his position; advance on success. Step 2: when GetTalkState() returns -1,
move to the next phase, advance, play animation 4 once, stop the loaded music
layer (0x3c) and set the music volume (0x7f, 0x7222). */
int daKpa_c::DeadDefaultStageEnding() {
    int ret = 0;
    u16 outer = this->mStepCounter;

    if (outer <= 1) {
        u8 inner;

        if (outer == 0) {
            this->mStepCounter++;
            this->mTalkStep = 0;
        }

        inner = this->mTalkStep;
        switch (inner) {
        case BOWSER_TALK_STEP_START:
            if (this->mTargetPlayer->StartTalk(*this, 1)) {
                Sound::ChangeMusicVolume(SOUND_VOLUME_DUCKED, FX32_CONST(21.4));
                this->mTalkStep++;
            }
            break;

        case BOWSER_TALK_STEP_MESSAGE:
            if (this->mTargetPlayer->GetTalkState() == PLAYER_TALK_STARTING) {
                int msg = (this->mVariantID == BOWSER_FIGHT_DARK_WORLD) ? KPA_MSG_DEFEATED_DARK_WORLD : KPA_MSG_DEFEATED_OTHER;
                if (this->mTargetPlayer->ShowMessage(*this, msg, &mPos, 0, KPA_TALK_CAMERA_FLAG_3))
                    this->mTalkStep++;
            }
            break;

        case BOWSER_TALK_STEP_WAIT_END:
            if (this->mTargetPlayer->GetTalkState() == PLAYER_TALK_NONE) {
                this->mStepCounter++;
                this->mTalkStep++;
                InitAnimation(ANIM_DEAD_ED, ANIM_PLAY_ONCE);
                Sound::StopLoadedMusic_Layer1(MUSIC_FADE_FRAMES);
                Sound::ChangeMusicVolume(SOUND_VOLUME_MAX, FX32_CONST(7.1333));
            }
            break;
        }
    } else {
        if (DeadTwirlUp()) {
            DeadHide();
            SpawnCollectable();
            ret = 1;
        }
    }

    return ret;
}

/*
Defeat conversation and fade-out for variant 2 (defeat step 0xa). mStepCounter is
the phase as in DeadDefaultStageEnding. Talk step 0: daPly_c::StartTalk(this, 1).
Step 1: once GetTalkState() is 0, show message 0xd1, or 0xd2 when NumStars()
is 0x96 (150); when that succeeds also call Message::PrepareTalk. Step 2: when
GetTalkState() returns -1, stop the loaded music layer (0x3c), run SpawnCollectable (the star), move
to the next phase, advance and play animation 4 once. After the conversation: while
mOpacity is above 4 it drops by 4 per frame with particle 0x99 50 units above him;
then DeadHide runs and this returns 1. */
int daKpa_c::DeadFinalStageEnding() {
    int ret = 0;
    unsigned short mode = this->mStepCounter;
    Vector3 pos;

    if (mode <= 1) {
        if (mode == 0) {
            this->mStepCounter++;
            this->mTalkStep = 0;
        }

        switch (this->mTalkStep) {
        case BOWSER_TALK_STEP_START:
            if (this->mTargetPlayer->StartTalk(*this, 1))
                this->mTalkStep++;
            break;

        case BOWSER_TALK_STEP_MESSAGE:
            if (this->mTargetPlayer->GetTalkState() == PLAYER_TALK_STARTING) {
                unsigned m = (NumStars() != KPA_TOTAL_STARS) ? KPA_MSG_LAST_STAR : KPA_MSG_LAST_STAR_ALL_STARS;
                if (this->mTargetPlayer->ShowMessage(*this, m, &mPos, 0, KPA_TALK_CAMERA_FLAG_3)) {
                    this->mTalkStep++;
                    Message::PrepareTalk();
                }
            }
            break;

        case BOWSER_TALK_STEP_WAIT_END:
            if (this->mTargetPlayer->GetTalkState() == PLAYER_TALK_NONE) {
                Sound::StopLoadedMusic_Layer1(MUSIC_FADE_FRAMES);
                SpawnCollectable();
                this->mStepCounter++;
                this->mTalkStep++;
                InitAnimation(ANIM_DEAD_ED, ANIM_PLAY_ONCE);
            }
            break;
        }
    } else {
        if (this->mOpacity > KPA_ENDING_FADE_STEP) {
            this->mOpacity -= KPA_ENDING_FADE_STEP; /* opacity lost per frame in the final ending */
            pos = mPos;
            pos.y += FX32_CONST(50);
            mParticleHandle =
                Particle::System::New(mParticleHandle, KPA_PTCL_DEFEAT_TWIRL, pos.x, pos.y, pos.z, 0, 0);
        } else {
            DeadHide();
            ret = 1;
        }
    }

    return ret;
}

/*
State BOWSER_STATE_DEFEATED (4), by mStep. 0: FlyBackDead (launch). 1:
DeadBounce (airborne until landed). 2: DeadWaitForMario; when it
returns 1, clear mStepCounter and go to step 0xa for variant 2, else step 3. 3:
DeadDefaultStageEnding, advancing when it returns 1. 0xa: DeadFinalStageEnding,
advancing to 0xb when it returns 1. 0xb: nothing. */
void daKpa_c::ActDead() {
    switch (this->mStep) {
    case DEAD_STEP_FLY_BACK:
        FlyBackDead();
        break;
    case DEAD_STEP_BOUNCE:
        DeadBounce();
        break;
    case DEAD_STEP_WAIT_FOR_MARIO:
        if (DeadWaitForMario() == 0)
            break;
        this->mStepCounter = 0;
        if (this->mVariantID == BOWSER_FIGHT_SKY) { this->mStep = DEAD_STEP_FINAL_STAGE_ENDING; break; }
        this->mStep++;
        break;
    case DEAD_STEP_STAGE_ENDING:
        if (DeadDefaultStageEnding() == 0)
            break;
        this->mStep++;
        break;
    case DEAD_STEP_FINAL_STAGE_ENDING:
        if (DeadFinalStageEnding() != 0)
            this->mStep++;
        break;
    case DEAD_STEP_FINAL_DONE: break;
    }
}

/*
Tilt the arena: find the KOOPA2BG actor by mArenaBgUniqueID (nothing if it is
gone) and set its mAngleXSpeed to tiltSpeed * cos and its mAngleZSpeed to
-(tiltSpeed * sin) of the angle mAngleToCenter + 0x8000 (the opposite of the direction to the
centre), both fx32 products shifted back down by 12. */
void daKpa_c::TiltPlatform(int tiltSpeed) {
    daKpa2Bg_c *arena = (daKpa2Bg_c *)dActor_c::FindWithID(this->mArenaBgUniqueID);
    if (arena == 0)
        return;
    s16 angle = mAngleToCenter + DEG(180);
    arena->mAngleXSpeed = (tiltSpeed * FX_CosIdx((u16)angle >> 4)) >> 12;
    arena->mAngleZSpeed = (tiltSpeed * -FX_SinIdx((u16)angle >> 4)) >> 12;
}

/*
State BOWSER_STATE_ARENA_TILT (0x13): the arena rocks for 186 frames. mSpeed.y
is held at mTerminalVelocity. If the KOOPA2BG actor is gone, back to
BOWSER_STATE_IDLE. Otherwise the table at sBowsertiltPlatformData (rows of three
halfwords: sign, scale, end frame; a row with end frame 0 ends it) is walked for
the first row whose end frame is above mTimer; the tilt speed v is scale times a
linear ramp in mTimer (counting down to the row's end for a positive sign, up
from the previous row's end otherwise) and goes to TiltPlatform; on odd
frames with v non-zero the arena plays its tilt sound (PlayTiltSound). When no row is
left, go to BOWSER_STATE_IDLE and zero the arena's three angular speeds and three
angles, and mSpeed.y. */
/* p walks the table read-only: as a const short * the walk reloads the
 * sentinel for each test, as the ROM does (a plain short * keeps p[2] in a
 * register and skips the second load). The flag and the computed value are
 * split so the flag keeps r6. */
void daKpa_c::ActTiltLavaPlatform() {
    daKpa2Bg_c *found;
    int i;
    int flag;
    const short *p;
    this->mSpeed.y = this->mTerminalVelocity;
    found = (daKpa2Bg_c*)dActor_c::FindWithID(this->mArenaBgUniqueID);
    if (found == 0) { this->mState = BOWSER_STATE_IDLE; return; }
    p = sBowsertiltPlatformData[0];
    i = 0;
    flag = 1;
    while (p[2] != 0) {
        int timer = this->mTimer;
        if (timer < p[2]) {
            short a = sBowsertiltPlatformData[i][0];
            short b = sBowsertiltPlatformData[i][1];
            int v;
            if (a > 0) {
                v = (short)(b * (sBowsertiltPlatformData[i][2] - 1 - timer));
            } else {
                i -= 1;
                v = (short)(b * (timer - sBowsertiltPlatformData[i][2]));
            }
            TiltPlatform(v);
            if (v != 0 && (this->mTimer & 1)) {
                found->PlayTiltSound();
            }
            flag = 0; break;
        }
        p += KPA_TILT_ROW_SHORTS;
        i += 1;
    }
    if (flag != 0) {
        short *q = &found->mAngle.x;
        this->mState = BOWSER_STATE_IDLE;
        found->mAngleXSpeed = 0;
        found->mAngleYSpeed = 0;
        found->mAngleZSpeed = 0;
        q[0] = 0; q[1] = 0; q[2] = 0;
        this->mSpeed.y = 0;
    }
}

/*
True when he has fallen 0x3e8000 (1000 units) below mHomePos.y while not already
in BOWSER_STATE_RECOVER or BOWSER_STATE_ARENA_TILT. (The result of the
IsOnGround call is discarded.) */
int daKpa_c::CheckFallenOffStage() {
    int state = this->mState;
    if (state != BOWSER_STATE_RECOVER && state != BOWSER_STATE_ARENA_TILT) {
        if (this->mPos.y < this->mHomePos.y - FX32_CONST(1000))
            return 1;
        this->mWithMeshClsn.IsOnGround();
    }
    return 0;
}

static inline int IsPlayerActor(dActor_c *actor) {
    return actor->actorID == BOWSER_ACTOR_PLAYER;
}

/*
Hold state BOWSER_HOLD_NONE (0), the normal per-frame handler, called through the
hold table by BowserLoop. Clears mHoldStep. Unless he is defeated, if the
body collider names an owner that is a daPly_c (actorID 0xbf), hurt him
(daPly_c::Hurt at Bowser's position, arguments 2, 0x8000, 1, 0, 1). Then call the
handler for mState from the table at sBowserStateTable (each row is a slot and
a packed target; target bit 0 selects a call through the vtable slot, the rest
is the this-adjustment), count mTimer, and on a state change reset mStep and
mTimer. Then: dActor_c::UpdatePos with the body collider; update the floor
collider (variant 1 uses dBgCh_Actr_UpdateContinuousExceptSlot0_Veneer, others the continuous update); on the
ground, copy the floor normal into mGroundNormal and remember mLastGroundPos;
with mBounceOnLand set, a fresh ground hit makes mSpeed.y -60 percent of itself,
at most 0x14000 (20.0); otherwise, when the floor normal's Y is non-zero,
mSpeed.y is recomputed from the floor normal and mSpeed.x/mSpeed.z, minus 0x8000.
For the states whose byte is 1 in sStateKeepsOnStage (0, 3, 7..0xb, 0xe..0x10,
0x12 and 0x13), if he has left the ground he is put back at mLastGroundPos and
moved 8 units toward the centre (the sin/cos table entry shifted left 3), else
mLastGroundPos is refreshed. Finally, CheckFallenOffStage sends him to
BOWSER_STATE_RECOVER. */
void daKpa_c::FreeUpdate() {
    this->mHoldStep = 0;
    u32 id;
    if (this->mState != BOWSER_STATE_DEFEATED && (id = this->mdCcAcPos_c.otherOwner) != 0) {
        daPly_c *f = static_cast<daPly_c *>(dActor_c::FindWithID(id));
        if (f != 0) {
            if (IsPlayerActor(f)) {
                Vector3 v;
                v.x = this->mPos.x;
                v.y = this->mPos.y;
                v.z = this->mPos.z;
                f->Hurt(v, KPA_HURT_DAMAGE, FX32_CONST(8), 1, 0, 1);
            }
        }
    }

    s32 idx = this->mState;
    (this->*sBowserStateTable[idx].pmf)();

    this->mTimer++;
    if (this->mState != idx) {
        this->mStep = 0;
        this->mTimer = 0;
    }

    this->UpdatePos(&this->mdCcAcPos_c);

    if (this->mVariantID == BOWSER_FIGHT_FIRE_SEA)
        dBgCh_Actr_UpdateContinuousExceptSlot0_Veneer(&this->mWithMeshClsn);
    else
        dBgCh_Actr_UpdateContinuous_Veneer(&this->mWithMeshClsn);

    if (this->mWithMeshClsn.IsOnGround()) {
        void* fr = this->mWithMeshClsn.GetFloorResult();
        ((dBgPi *)fr)->surface.CopyNormalTo(this->mGroundNormal);
        this->mLastGroundPos = this->mPos;
        if (this->mBounceOnLand != 0 && this->mWithMeshClsn.JustHitGround()) {
            this->mSpeed.y = (this->mSpeed.y * -KPA_BOUNCE_PERCENT) / 100; /* percent */
            if (this->mSpeed.y >= FX32_CONST(20))
                this->mSpeed.y = FX32_CONST(20);
        } else if (this->mGroundNormal.y != 0) {
            this->mSpeed.y = -(FX_Div(FX_MUL(this->mGroundNormal.x, this->mSpeed.x) +
                                          FX_MUL(this->mGroundNormal.z, this->mSpeed.z),
                                      this->mGroundNormal.y) +
                               FX32_CONST(8));
        }
    }

    if (sStateKeepsOnStage[idx] != 0) {
        if (!this->mWithMeshClsn.IsOnGround()) {
            mPos = mLastGroundPos;
            mPos.x += FX_SinIdx((u16)mAngleToCenter >> 4) << 3;
            mPos.z += FX_CosIdx((u16)mAngleToCenter >> 4) << 3;
        } else {
            this->mLastGroundPos = this->mPos;
        }
    }

    if (CheckFallenOffStage() == 0)
        return;
    this->mState = BOWSER_STATE_RECOVER;
    this->mStep = 0;
    this->mTimer = 0;
}

/*
Hold state BOWSER_HOLD_HELD (1): a daPly_c has grabbed the tail and swings him
around. BOWSER_COND_BREATHING is cleared. By mHoldStep: 0 switches the body collider
off, plays sound 0xb2, sets BOWSER_STATE_THROWN, starts animation 0xa and resets
mAnimSpeed, advance; 1 starts animation 9 (looping) once animation 0xa reaches
its last frame, and advances; 2 does nothing. Every frame: mSwingSpeed = the
grabbed daPly_c's mAngleYSpeed, mAngle.x = -|mSwingSpeed| (used directly as an angle),
mAngle.y = the daPly_c's mAngle.y, and his position is the daPly_c's plus 0xa0 (160)
units out along the daPly_c's facing (X and Z) and 0x18000 (24 units) up minus
160 * sin(mAngle.x) (Y). */
void daKpa_c::HeldUpdate() {
    int v;
    short a;
    this->mCondFlags &= ~BOWSER_COND_BREATHING;

    switch (this->mHoldStep) {
    case HOLD_STEP_GRAB:
        this->mdCcAcPos_c.flags |= BOWSER_CC_DISABLED;
        PlayBank3SoundAtPosition(BOWSER_SND_GRABBED, &mCamSpacePos);
        this->mState = BOWSER_STATE_THROWN;
        InitAnimation(ANIM_HOLD_ST, 0);
        this->mAnimSpeed = FX32_CONST(1.0);
        (this->mHoldStep)++;
        break;
    case HOLD_STEP_ANIM:
        if (Bowser_IsAnimAtLastFrame()) {
            InitAnimation(ANIM_HOLD, 0);
            (this->mHoldStep)++;
        }
        break;
    case HOLD_STEP_SWING:
        break;
    }

    this->mSwingSpeed = this->mGrabbedPlayer->mAngleYSpeed;
    v = this->mSwingSpeed;
    a = this->mGrabbedPlayer->mAngle.y;
    if (v < 0) {
        v = -v;
    }
    this->mAngle.x = -v;
    this->mAngle.y = a;

    mPos = mGrabbedPlayer->mPos;
    mPos.x += FX_SinIdx((u16)a >> 4) * KPA_HELD_OFFSET;
    mPos.y += FX32_CONST(24) - FX_SinIdx((u16)mAngle.x >> 4) * KPA_HELD_OFFSET;
    mPos.z += FX_CosIdx((u16)a >> 4) * KPA_HELD_OFFSET;
}

/*
Hold states BOWSER_HOLD_RELEASE_NOW (2) and BOWSER_HOLD_RELEASE_AFTER_ANIM (3):
the release. Plays animation 0xe once; state 3 waits for its last frame. Then: clear
mHoldStep and mHoldState, switch the body collider back on, set
BOWSER_STATE_THROWN, and launch him: v = |mSwingSpeed| * 0x46 / 6000, times 2.5
when v is above 0x2d; mHorzSpeed = v * cos(mAngle.x) and mSpeed.y =
-v * sin(mAngle.x) (table entries at mAngle.x >> 4). The tail (by mTailUniqueID) goes
to BOWSER_TAIL_COOLDOWN with mTimer 0; mAngle.x, mTimer and mStep are cleared and
the floor collider's ground flag is cleared. */
void daKpa_c::ThrownDroppedUpdate() {
    int v;
    daKpaTail_c *tail;

    InitAnimation(ANIM_THROW, ANIM_PLAY_ONCE);
    if (this->mHoldState == BOWSER_HOLD_RELEASE_AFTER_ANIM) {
        if (Bowser_IsAnimAtLastFrame() == 0)
            return;
    }
    this->mHoldStep = 0;
    this->mHoldState = BOWSER_HOLD_NONE;
    this->mdCcAcPos_c.flags &= ~BOWSER_CC_DISABLED;
    this->mState = BOWSER_STATE_THROWN;
    v = this->mSwingSpeed;
    if (v < 0)
        v = -v;
    v = v * KPA_SWING_TO_THROW / KPA_SWING_RANGE; /* swing speed to throw speed, 70/6000 */
    if (v > KPA_FAST_THROW_SPEED)
        v = v * KPA_FAST_THROW_BOOST / KPA_CHANCE_DIVISOR; /* fast swings are boosted 2.5x */
    this->mHorzSpeed = v * FX_CosIdx((u16)mAngle.x >> 4);
    this->mSpeed.y = -v * FX_SinIdx((u16)mAngle.x >> 4);
    tail = (daKpaTail_c *)dActor_c::FindWithID(this->mTailUniqueID);
    if (tail != 0) {
        tail->mState = BOWSER_TAIL_COOLDOWN;
        tail->mTimer = 0;
    }
    this->mAngle.x = 0;
    this->mTimer = 0;
    this->mStep = 0;
    this->mWithMeshClsn.ClearGroundFlag();
}

/*
Per-frame conditions, hold-state dispatch and opacity fade. Measure the
horizontal distance and angle to the arena centre (the origin) into
mDistToCenter and mAngleToCenter and rebuild the low byte of mCondFlags (see
Bowser_CondFlag) from the four tests. Run the handler for mHoldState through the
table at sBowserHoldStateTable (0: FreeUpdate, 1: HeldUpdate, 2
and 3: ThrownDroppedUpdate). Unless he is defeated, move mOpacity toward
mTargetOpacity by 0x14 (20) per frame, clamping at 0xff and 0. */
void daKpa_c::BowserLoop() {
    Vector3 zero;
    zero.x = 0;
    zero.y = 0;
    zero.z = 0;
    this->mDistToCenter = Vec3_HorzDist(&this->mPos, &zero);
    this->mAngleToCenter = Vec3_HorzAngle(&this->mPos, &zero);

    int toTarget = this->GetSubtraction(this->mAngle.y, this->mAngleToTarget);
    int toCenter = this->GetSubtraction(this->mAngle.y, this->mAngleToCenter);

    this->mCondFlags &= ~KPA_COND_FACING_MASK;
    if (toTarget < DEG(45))
        this->mCondFlags |= BOWSER_COND_FACING_TARGET;
    if (toCenter < DEG(78.75))
        this->mCondFlags |= BOWSER_COND_FACING_CENTER;
    if (this->mDistToCenter < FX32_CONST(1000))
        this->mCondFlags |= BOWSER_COND_NEAR_CENTER;
    if (this->mDistToTarget < FX32_CONST(850))
        this->mCondFlags |= BOWSER_COND_TARGET_NEAR;

    (this->*sBowserHoldStateTable[this->mHoldState].pmf)();

    if (this->mState == BOWSER_STATE_DEFEATED) return;

    /* The steps are written `mOpacity += 0x14` / `-= 0x14` rather than storing
     * v: replacing the `+= 0x14` with `= v` builds 28 bytes shorter, and the
     * `-= 0x14` with `= v` 16 bytes shorter (both measured). */
    unsigned char cur = this->mOpacity;
    unsigned char target = this->mTargetOpacity;
    if (target == cur) return;
    if (target > cur) {
        int v = cur + KPA_OPACITY_STEP;
        if (v >= KPA_OPACITY_FULL) {
            this->mOpacity = KPA_OPACITY_FULL;
            return;
        }
        this->mOpacity += KPA_OPACITY_STEP;
        return;
    }
    {
        int v = cur - KPA_OPACITY_STEP;
        if (v <= 0) {
            this->mOpacity = 0;
        } else {
            this->mOpacity -= KPA_OPACITY_STEP;
        }
    }
}

/*
Fight-start values, called from InitResources: mPickToggle 1, fully opaque, variant
3 treated as 0, mHealth from the byte table at sHealthByVariant (1, 1, 3 in the
ROM, indexed by variant), state BOWSER_STATE_INTRO_WAIT, no hold, and mUnusedWord and
mAirborne cleared. */
void daKpa_c::InitFightState() {
    this->mPickToggle = 1;
    this->mOpacity = KPA_OPACITY_FULL;
    this->mTargetOpacity = KPA_OPACITY_FULL;
    if (this->mVariantID == BOWSER_FIGHT_VARIANT_UNUSED) this->mVariantID = BOWSER_FIGHT_DARK_WORLD;
    this->mHealth = sHealthByVariant[this->mVariantID];
    this->mState = BOWSER_STATE_INTRO_WAIT;
    this->mHoldState = BOWSER_HOLD_NONE;
    this->mUnusedWord = 0;
    this->mAirborne = 0;
}

/*
Called when the tail lets go of a daPly_c: set mBounceOnLand (FreeUpdate
then bounces him when he next hits the ground) and forget the grabbed daPly_c. */
void daKpa_c::OnTailReleased() {
    this->mBounceOnLand = 1;
    this->mGrabbedPlayer = 0;
}

/*
Body collider switch: a non-zero argument clears the disabled bit (dCc_c flags
bit 0) of mdCcAcPos_c, zero sets it. */
void daKpa_c::SetTangible(int enable) {
    if (enable)
        this->mdCcAcPos_c.flags &= ~BOWSER_CC_DISABLED;
    else
        this->mdCcAcPos_c.flags |= BOWSER_CC_DISABLED;
}

/*
When the current animation has finished and is animation 5 (gKoopaDeadStAnimationFile
is entry 5 of the animation table), start animation 3 (looping). */
void daKpa_c::LoopLayDownAnimation() {
    int finished = this->mAnmModel.Finished();
    if (!finished) return;
    if ((int)this->mAnmModel.file != (int)gKoopaDeadStAnimationFile.filePtr)
        return;
    InitAnimation(ANIM_DEAD, 0);
}

/*
The intro camera, one step per mCutsceneStep, run each frame by the two intro
states and once more by the conversation. Returns 1 at once when there is no
daPly_c, and otherwise only when step 3 completes. Step 0: Camera::SetFlag_3; aim
the camera at the daPly_c's position with Y replaced by Bowser's own (kept in
mCamLookAt); place the camera 0.625 times the horizontal distance to that point
away from Bowser, at the angle toward it minus 0x2000 (45 degrees), and 0xc8000
(200 units) above him (kept in mCamPos); Camera::SetPos. Step 1: Camera_EaseOutToward
on the look-at; count frames the daPly_c is not in the air (the count resets
while he is) and go on once it exceeds 0x1e (30). Step 2: ease the camera
position toward a spot at 0.375 times the horizontal distance to the daPly_c (at least 0x1f4000 = 500 units) at the
angle minus 0x1000 (22.5 degrees) by 0x4000 (4.0) per frame per axis, and the
look-at X and Z toward Bowser's by 0x1e000 (30.0); go on when Camera_EaseOutToward on
the look-at returns non-zero. Step 3: ease the look-at, by 0xa000 (10.0) per
axis, to a point 0xc0 (192) units ahead along mAngle.y and 0xfa000 (250 units) up;
return 1 when Camera_EaseOutToward returns non-zero. Step 4: clear bit 0x8 of
Camera::mFlags. */
int daKpa_c::UpdateIntroCamera() {
    dCamera_c *cam = gCamera;
    daPly_c *player = this->ClosestPlayer();
    struct Vector3 sp;
    struct Vector3* pv;
    int dist;
    int v;
    int k;
    int d;

    if (player == 0)
        return 1;

    switch (this->mCutsceneStep) {
    case INTRO_CAM_STEP_START:
        cam->SetFlag_3();
        pv = &((dActor_c *)player)->mPos;
        sp = *pv;
        sp.y = this->mPos.y;
        cam->SetLookAt(sp);
        this->mCamLookAt = sp;
        dist = Vec3_HorzDist(&mPos, &sp);
        k = (unsigned short)(short)(Vec3_HorzAngle(&mPos, &sp) - DEG(45)) >> 4;
        v = FX_MUL(dist, FX32_CONST(0.625));
        this->mCamPos.x = this->mPos.x + FX_MUL(v, FX_SinIdx(k));
        this->mCamPos.y = this->mPos.y + FX32_CONST(200);
        this->mCamPos.z = this->mPos.z + FX_MUL(v, FX_CosIdx(k));
        cam->SetPos(this->mCamPos);
        this->mCutsceneStep++;
        break;
    case INTRO_CAM_STEP_WAIT_LANDED:
        Camera_EaseOutToward(cam, &cam->lookAt, &this->mCamLookAt);
        if (player->IsInAir() != 0)
            this->mCutsceneTimer = 0;
        else
            this->mCutsceneTimer++;
        if (this->mCutsceneTimer > KPA_UPDATE_INTRO_CAMERA_CUTSCENE_TIMER_FRAMES_LIMIT)
            this->mCutsceneStep++;
        break;
    case INTRO_CAM_STEP_SWING:
        pv = &((dActor_c *)player)->mPos;
        sp = *pv;
        dist = Vec3_HorzDist(&mPos, &sp);
        d = FX_MUL(dist, FX32_CONST(0.375));
        if (d < FX32_CONST(500))
            d = FX32_CONST(500);
        k = (unsigned short)(short)(Vec3_HorzAngle(&mPos, &sp) - DEG(22.5)) >> 4;
        sp.x = this->mPos.x + FX_MUL(d, FX_SinIdx(k));
        sp.z = this->mPos.z + FX_MUL(d, FX_CosIdx(k));
        ApproachLinear(this->mCamPos.x, sp.x, FX32_CONST(4));
        ApproachLinear(this->mCamPos.z, sp.z, FX32_CONST(4));
        ApproachLinear(this->mCamLookAt.x, this->mPos.x, FX32_CONST(30));
        ApproachLinear(this->mCamLookAt.z, this->mPos.z, FX32_CONST(30));
        Camera_EaseOutToward(cam, &cam->pos, &this->mCamPos);
        if (Camera_EaseOutToward(cam, &cam->lookAt, &this->mCamLookAt) != 0)
            this->mCutsceneStep++;
        break;
    case INTRO_CAM_STEP_LOOK_AT_BOWSER: {
        int ty, tz, tx;
        tz = FX_CosIdx((u16)this->mAngle.y >> 4) * KPA_INTRO_CAM_LOOK_OFFSET + this->mPos.z;
        ty = this->mPos.y + FX32_CONST(250);
        tx = FX_SinIdx((u16)this->mAngle.y >> 4) * KPA_INTRO_CAM_LOOK_OFFSET + this->mPos.x;
        sp.x = tx;
        sp.y = ty;
        sp.z = tz;
    }
        ApproachLinear(this->mCamLookAt.x, sp.x, FX32_CONST(10));
        ApproachLinear(this->mCamLookAt.y, sp.y, FX32_CONST(10));
        ApproachLinear(this->mCamLookAt.z, sp.z, FX32_CONST(10));
        if (Camera_EaseOutToward(cam, &cam->lookAt, &this->mCamLookAt) != 0)
            return 1;
        break;
    case INTRO_CAM_STEP_RELEASE:
        cam->mFlags &= ~CAMERA_FLAG_SCRIPT_HOLD;
        break;
    default:
        break;
    }
    return 0;
}

/*
Switch the model to animation idx (entries 0..0x1b of the table at
sKoopaAnimationFiles; each handle's filePtr is the file) and pick the texture
pattern that goes with it. The third parameter reaches dExtAnmModel_c::SetAnim
unchanged as its flags word. Callers pass 0 or 0x40000000; the top two bits of an Animation's flag word choose between wrapping and clamping at the end (see
dExtFrameCtrl_c::WillHitFrame), so 0x40000000 reads as play-once and 0 as looping.
Texture pattern by idx: 1 uses gKoopaDamage2StTextureSequenceFile, 2 acb8 and 0xa ac30 (all
with texture-sequence flags 0x40000000); 3 and 5 use ac10, 0xe uses abf0, and
every other idx (0 included) uses ac28 (these three with flags 0). */
void daKpa_c::InitAnimation(int idx, int animFlags) {
    this->mAnmModel.SetAnim((BCA_File *)(sKoopaAnimationFiles[idx]->filePtr), animFlags, FX32_ONE, 0);
    switch (idx) {
    case ANIM_DAMAGE2_ST:
        dExtAnmTexPat_c::Prepare(*(BMD_File *)sKoopaModelFile.filePtr,
                                 *(BTP_File *)gKoopaDamage2StTextureSequenceFile.filePtr);
        this->mTextureSequence.SetFile(*(BTP_File *)gKoopaDamage2StTextureSequenceFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
        this->mTextureSequence.SetFlags(ANIM_PLAY_ONCE);
        return;
    case ANIM_DAMAGE2_ED:
        dExtAnmTexPat_c::Prepare(*(BMD_File *)sKoopaModelFile.filePtr,
                                 *(BTP_File *)gKoopaDamage2EdTextureSequenceFile.filePtr);
        this->mTextureSequence.SetFile(*(BTP_File *)gKoopaDamage2EdTextureSequenceFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
        this->mTextureSequence.SetFlags(ANIM_PLAY_ONCE);
        return;
    case ANIM_DEAD:
    case ANIM_DEAD_ST:
        dExtAnmTexPat_c::Prepare(*(BMD_File *)sKoopaModelFile.filePtr,
                                 *(BTP_File *)gKoopaDeadTextureSequenceFile.filePtr);
        this->mTextureSequence.SetFile(*(BTP_File *)gKoopaDeadTextureSequenceFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
        this->mTextureSequence.SetFlags(ANIM_LOOP);
        return;
    case ANIM_THROW:
        dExtAnmTexPat_c::Prepare(*(BMD_File *)sKoopaModelFile.filePtr,
                                 *(BTP_File *)gKoopaThrowTextureSequenceFile.filePtr);
        this->mTextureSequence.SetFile(*(BTP_File *)gKoopaThrowTextureSequenceFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
        this->mTextureSequence.SetFlags(ANIM_LOOP);
        return;
    case ANIM_HOLD_ST:
        dExtAnmTexPat_c::Prepare(*(BMD_File *)sKoopaModelFile.filePtr,
                                 *(BTP_File *)gKoopaHoldTextureSequenceFile.filePtr);
        this->mTextureSequence.SetFile(*(BTP_File *)gKoopaHoldTextureSequenceFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
        this->mTextureSequence.SetFlags(ANIM_PLAY_ONCE);
        return;
    case ANIM_DAMAGE:
    default:
        dExtAnmTexPat_c::Prepare(*(BMD_File *)sKoopaModelFile.filePtr,
                                 *(BTP_File *)gKoopaWaitTextureSequenceFile.filePtr);
        this->mTextureSequence.SetFile(*(BTP_File *)gKoopaWaitTextureSequenceFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
        this->mTextureSequence.SetFlags(ANIM_LOOP);
        return;
    }
}

/*
Row number for the mouth fire in daKpaFire_c, or -1. While animation 8 plays
(gKoopaFireStAnimationFile is entry 8 of the animation table) the row is the whole
frame number minus 0x31 from frame 0x31 on; while animation 6 plays
(gKoopaFireAnimationFile) it is the frame number plus 0xb; otherwise -1. */
int daKpa_c::GetMouthFireRow() {
    int anim = (int)this->mAnmModel.file;
    if (anim == (int)gKoopaFireStAnimationFile.filePtr) {
        unsigned int frame = ((unsigned int)this->mAnmModel.currFrame << 4) >> 0x10;
        if (frame >= KPA_FIRE_ST_ROW_FIRST_FRAME) return frame - KPA_FIRE_ST_ROW_FIRST_FRAME;
    }
    if (anim == (int)gKoopaFireAnimationFile.filePtr) {
        return (((unsigned int)this->mAnmModel.currFrame << 4) >> 0x10) + KPA_FIRE_ROW_OFFSET;
    }
    return -1;
}

/*
Footfall detection, called from Behavior each frame. For six animations the whole
frame number n is tested against windows that pick a foot point: 1 means
mFootPosA, 2 means mFootPosB. Animation 0x11: n 0x14..0x17 is B, n == 0x29 or
n < 2 is A. 0x12: 0xf..0x12 is B. 0x18: n >= 0x1c is A. 0x19: 6..9 is B, n >= 0xf
is A. 0xf: 0x10..0x13 is A, 0x1e..0x21 is B, 0x2d..0x30 is A. 0xd: 0xa..0xd is A,
0x18..0x1b is B. (The six handles gKoopaWalkAnimationFile, ac00, ace0, aca0, abf8 and
ac90 are entries 0x11, 0x12, 0x18, 0x19, 0xf and 0xd of the animation table.)
mFootfallLatch remembers that the previous frame was in a window, so the effect
fires only on entering one: huge landing dust at the chosen foot point, sound
0xb0 at his camera-space position and dActor_c::Earthquake at his position with
the fx32 argument 0x320000 (800.0). */
void daKpa_c::UpdateFootfalls() {
    /* (unsigned short)(u32 >> 12) forces ROM prologue load order
       (mAnmModel.currFrame at 0x12c into r0, then mFootfallLatch at 0x446 into r1)
       + lsl#4/lsr#16 extract. */
    int n = (unsigned short)((unsigned)this->mAnmModel.currFrame >> 12);
    int wasInWindow = this->mFootfallLatch != 0;
    int anim = (int)this->mAnmModel.file;
    int foot = 0;
    this->mFootfallLatch = 0;

    if (anim == (int)gKoopaWalkAnimationFile.filePtr) {
        if (n >= 0x14 && n <= 0x17) /* foot B window */
            foot = KPA_FOOT_B;
        else if (n == 0x29 || n < 2) /* walk cycle wrap: last and first frames, foot A */
            foot = 1;
    } else if (anim == (int)gKoopaWalkEdAnimationFile.filePtr) {
        if (n >= 0xf && n <= 0x12) /* foot B window */
            foot = KPA_FOOT_B;
    } else if (anim == (int)gKoopaDushStAnimationFile.filePtr) {
        if (n >= 0x1c) /* from the 29th frame on, foot A */
            foot = 1;
    } else if (anim == (int)gKoopaDushAnimationFile.filePtr) {
        if (n >= 6 && n <= 9) /* foot B window */
            foot = KPA_FOOT_B;
        else if (n >= 0xf) /* second half of the dash cycle, foot A */
            foot = 1;
    } else if (anim == (int)gKoopaVexingAnimationFile.filePtr) {
        if (n >= 0x10 && n <= 0x13) /* foot A window */
            foot = 1;
        else if (n >= 0x1e && n <= 0x21) /* foot B window */
            foot = KPA_FOOT_B;
        else if (n >= 0x2d && n <= 0x30) /* foot A window */
            foot = 1;
    } else if (anim == (int)gKoopaStandUpAnimationFile.filePtr) {
        if (n >= 0xa && n <= 0xd) /* foot A window */
            foot = 1;
        else if (n >= 0x18 && n <= 0x1b) /* foot B window */
            foot = KPA_FOOT_B;
    }

    if (foot == 0)
        return;
    this->mFootfallLatch = 1;
    if (wasInWindow != 0)
        return;

    if (foot == 1) {
        Vector3 dust = this->mFootPosA;
        this->HugeLandingDustAt(dust, 0);
    } else {
        Vector3 dust = this->mFootPosB;
        this->HugeLandingDustAt(dust, 0);
    }
    Sound::Play(NCS_SEQARC_SCENE, BOWSER_SND_FOOTFALL, this->mCamSpacePos);
    {
        Vector3 quake;
        quake.x = this->mPos.x;
        quake.y = this->mPos.y;
        quake.z = this->mPos.z;
        Earthquake(quake, FX32_CONST(800));
    }
}

/* The static-init globals: one ctor veneer and destructor registration per
 * file handle (the @NNN nodes and .data descriptors are compiler
 * temporaries), then the three pointer-to-member state tables. */
ModelFile sKoopaModelFile(ASSET_KOOPA_MODEL_BMD);
AnimFile gKoopaDamageAnimationFile(ASSET_KOOPA_DAMAGE_BCA);
AnimFile gKoopaDamage2StAnimationFile(ASSET_KOOPA_DAMAGE2_ST_BCA);
AnimFile gKoopaDamage2EdAnimationFile(ASSET_KOOPA_DAMAGE2_ED_BCA);
AnimFile gKoopaDeadAnimationFile(ASSET_KOOPA_DEAD_BCA);
AnimFile gKoopaDeadEdAnimationFile(ASSET_KOOPA_DEAD_ED_BCA);
AnimFile gKoopaDeadStAnimationFile(ASSET_KOOPA_DEAD_ST_BCA);
AnimFile gKoopaFireAnimationFile(ASSET_KOOPA_FIRE_BCA);
AnimFile gKoopaFireEdAnimationFile(ASSET_KOOPA_FIRE_ED_BCA);
AnimFile gKoopaFireStAnimationFile(ASSET_KOOPA_FIRE_ST_BCA);
AnimFile gKoopaHoldAnimationFile(ASSET_KOOPA_HOLD_BCA);
AnimFile gKoopaHoldStAnimationFile(ASSET_KOOPA_HOLD_ST_BCA);
AnimFile gKoopaJump1AnimationFile(ASSET_KOOPA_JUMP1_BCA);
AnimFile gKoopaJump2AnimationFile(ASSET_KOOPA_JUMP2_BCA);
AnimFile gKoopaStandUpAnimationFile(ASSET_KOOPA_STAND_UP_BCA);
AnimFile gKoopaThrowAnimationFile(ASSET_KOOPA_THROW_BCA);
AnimFile gKoopaVexingAnimationFile(ASSET_KOOPA_VEXING_BCA);
AnimFile gKoopaWait1AnimationFile(ASSET_KOOPA_WAIT1_BCA);
AnimFile gKoopaWalkAnimationFile(ASSET_KOOPA_WALK_BCA);
AnimFile gKoopaWalkEdAnimationFile(ASSET_KOOPA_WALK_ED_BCA);
AnimFile gKoopaWalkStAnimationFile(ASSET_KOOPA_WALK_ST_BCA);
AnimFile gKoopaFire2AnimationFile(ASSET_KOOPA_FIRE2_BCA);
AnimFile gKoopaFire3AnimationFile(ASSET_KOOPA_FIRE3_BCA);
AnimFile gKoopaFire3StAnimationFile(ASSET_KOOPA_FIRE3_ST_BCA);
AnimFile gKoopaFire3EdAnimationFile(ASSET_KOOPA_FIRE3_ED_BCA);
AnimFile gKoopaDushStAnimationFile(ASSET_KOOPA_DUSH_ST_BCA);
AnimFile gKoopaDushAnimationFile(ASSET_KOOPA_DUSH_BCA);
AnimFile gKoopaDushEdAnimationFile(ASSET_KOOPA_DUSH_ED_BCA);
AnimFile gKoopaStretchAnimationFile(ASSET_KOOPA_STRETCH_BCA);
TexSeqFile gKoopaDamage2StTextureSequenceFile(ASSET_KOOPA_DAMAGE2_ST_BTP);
TexSeqFile gKoopaDamage2EdTextureSequenceFile(ASSET_KOOPA_DAMAGE2_ED_BTP);
TexSeqFile gKoopaDeadTextureSequenceFile(ASSET_KOOPA_DEAD_BTP);
TexSeqFile gKoopaThrowTextureSequenceFile(ASSET_KOOPA_THROW_BTP);
TexSeqFile gKoopaWaitTextureSequenceFile(ASSET_KOOPA_WAIT_BTP);
TexSeqFile gKoopaHoldTextureSequenceFile(ASSET_KOOPA_HOLD_BTP);

/* Overlay .rodata. const so the section is not executable; a named route
 * refuses an executable section. */
extern "C" {
extern const unsigned char sHealthByVariant[] = {1, 1, 3, 0};
/* States that land back on the last ground position when they leave the
 * ground, indexed by mState. */
extern const unsigned char sStateKeepsOnStage[] = {1, 0, 0, 1, 0, 0, 0, 1, 1, 1,
                                                    1, 1, 0, 0, 1, 1, 1, 0, 1, 1};
extern SharedFilePtr *const sKoopaTextureSequenceFiles[] = {
    &gKoopaDamage2StTextureSequenceFile, &gKoopaDamage2EdTextureSequenceFile, &gKoopaDeadTextureSequenceFile,
    &gKoopaThrowTextureSequenceFile, &gKoopaWaitTextureSequenceFile, &gKoopaHoldTextureSequenceFile};
/* Arena-tilt rows: sign, scale and end frame; the final row's zero end frame
 * terminates the walk. */
extern const short sBowsertiltPlatformData[][3] = {
    {1, 10, 40},    {0, 0, 74},    {-1, -10, 114}, {1, -20, 134}, {-1, 20, 154},   {1, 40, 164},
    {-1, -40, 174}, {1, -80, 179}, {-1, 80, 184},  {1, 160, 186}, {-1, -160, 186}, {1, 0, 0},
};
extern SharedFilePtr *const sKoopaAnimationFiles[] = {
    &gKoopaDamageAnimationFile, &gKoopaDamage2StAnimationFile, &gKoopaDamage2EdAnimationFile, &gKoopaDeadAnimationFile,
    &gKoopaDeadEdAnimationFile, &gKoopaDeadStAnimationFile, &gKoopaFireAnimationFile, &gKoopaFireEdAnimationFile,
    &gKoopaFireStAnimationFile, &gKoopaHoldAnimationFile, &gKoopaHoldStAnimationFile, &gKoopaJump1AnimationFile,
    &gKoopaJump2AnimationFile, &gKoopaStandUpAnimationFile, &gKoopaThrowAnimationFile, &gKoopaVexingAnimationFile,
    &gKoopaWait1AnimationFile, &gKoopaWalkAnimationFile, &gKoopaWalkEdAnimationFile, &gKoopaWalkStAnimationFile,
    &gKoopaFire2AnimationFile, &gKoopaFire3AnimationFile, &gKoopaFire3StAnimationFile, &gKoopaFire3EdAnimationFile,
    &gKoopaDushStAnimationFile, &gKoopaDushAnimationFile, &gKoopaDushEdAnimationFile, &gKoopaStretchAnimationFile};
s16 sIntroTalkMessages[] = {0x00cc, 0x00ce, 0x00d0, 0};
}

/* Indexed by mHoldState (Bowser_HoldState). */
PmfEnt sBowserHoldStateTable[4] = {
    {&daKpa_c::FreeUpdate},          /* BOWSER_HOLD_NONE */
    {&daKpa_c::HeldUpdate},          /* BOWSER_HOLD_HELD */
    {&daKpa_c::ThrownDroppedUpdate}, /* BOWSER_HOLD_RELEASE_NOW */
    {&daKpa_c::ThrownDroppedUpdate}  /* BOWSER_HOLD_RELEASE_AFTER_ANIM */
};
/* Indexed by mState (Bowser_State). */
PmfEnt sBowserStateTable[20] = {
    {&daKpa_c::ActDefault},           /* BOWSER_STATE_IDLE */
    {&daKpa_c::ActThrown},            /* BOWSER_STATE_THROWN */
    {&daKpa_c::ActJumpOntoStage},     /* BOWSER_STATE_RECOVER */
    {&daKpa_c::ActDance},             /* BOWSER_STATE_PLAY_ANIM_0F */
    {&daKpa_c::ActDead},              /* BOWSER_STATE_DEFEATED */
    {&daKpa_c::ActWait},              /* BOWSER_STATE_INTRO_WAIT */
    {&daKpa_c::ActIntroWalk},         /* BOWSER_STATE_INTRO */
    {&daKpa_c::ActChargeMario},       /* BOWSER_STATE_CHARGE */
    {&daKpa_c::ActSpitFireIntoSky},   /* BOWSER_STATE_FIRE_BREATH */
    {&daKpa_c::ActSpitFireOntoFloor}, /* BOWSER_STATE_FIREBALLS */
    {&daKpa_c::ActHitEdge},           /* BOWSER_STATE_PLAY_ANIM_1B */
    {&daKpa_c::ActTurnFromEdge},      /* BOWSER_STATE_TURN_IN_PLACE */
    {&daKpa_c::ActHitMine},           /* BOWSER_STATE_HURT_HOP */
    {&daKpa_c::ActBigJump},           /* BOWSER_STATE_JUMP */
    {&daKpa_c::ActWalkToMario},       /* BOWSER_STATE_TURN_TO_TARGET */
    {&daKpa_c::ActBreathFire},        /* BOWSER_STATE_ANIM_CHAIN */
    {&daKpa_c::ActTeleport},          /* BOWSER_STATE_VANISH_DASH */
    {&daKpa_c::ActQuickJump},         /* BOWSER_STATE_HOP */
    {&daKpa_c::ActIdle},              /* BOWSER_STATE_WAIT_ANIM_END */
    {&daKpa_c::ActTiltLavaPlatform}   /* BOWSER_STATE_ARENA_TILT */
};
/* Indexed by the tail's mState (BowserTail_State). */
KpaTailState sBowserTailStateTable[3] = {
    &daKpaTail_c::ActFree,     /* BOWSER_TAIL_FREE */
    &daKpaTail_c::ActCooldown, /* BOWSER_TAIL_COOLDOWN */
    &daKpaTail_c::ActHolding   /* BOWSER_TAIL_HOLDING */
};
