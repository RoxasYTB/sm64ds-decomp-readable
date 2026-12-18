/* Originally generated from matched-function evidence by tools/gen_header.py,
 * now hand-maintained. Offsets and widths are observed, not guessed; gaps are
 * explicit padding. Field NAMES cannot change codegen, so they are safe to
 * improve -- but the OFFSETS and WIDTHS are pinned by the bytes.
 *
 * daPly_c derives from dActor_c: fBase_c -> dBase_c -> dActor_c -> daPly_c.
 * See notes/actor-vtables.md. That IS expressed here now: `struct daPly_c :
 * dActor_c` inherits 0x000..0x0cf rather than duplicating it, and the 31-slot
 * vtable (_ZTV7daPly_c) has seven of its overrides
 * declared -- the destructor pair plus slots 0, 3, 6, 9, 12 and 18. See the
 * vtable block above the method list; the key-function rule documented there
 * is load-bearing, not advisory.
 *
 * This header is C++ only. The old #ifndef __cplusplus twin is gone, so a
 * consumer that still needs the C spelling has none.
 *
 * `daPly_c::State` is the nested type below. IsState and ChangeState take a
 * `State&`, and every St_*_Init/_Main/_Cleanup handler is reached through it.
 *
 * sizeof(daPly_c) is 0x768 -- _ZN7daPly_cC3Ev asks operator new for exactly that.
 */
#ifndef DAPLY_C_H
#define DAPLY_C_H
#include "types.h"
#include "dActor_c.h"
#include "dExtShadowModel_c.h"
#include "dCcAcPos_c.h"
#include "dBgCh_Actr.h"
#include "dExtAnmModel_c.h"
#include "dExtAnmTexPat_c.h"
#include "dExtAnmMaterial_c.h"

/* gen_header.py used to emit a `struct X;` for every parameter NAME it could
   not resolve as well -- 26 of them, `struct a;` through `struct x;` -- which
   declared nothing any declaration below refers to. Those are gone. dActor_c,
   fBase_c and Vector3 are already complete through the includes above.
   Vector3_16f is not: Particle__System.h owns the only complete definition,
   and this header does not include it. */
struct Vector3_16f;
/* Declared, not included: dExtAnm2Model_c.h carries an inline operator delete, and
   any function body in a header this widely consumed renumbers every
   consumer's compiler temporaries. mBodyModels only needs the name. */
struct dExtAnm2Model_c;
struct daShl_c;

/* The four playable characters, as param1, mCharacter and the cap a player
   wears number them: the order of the debut sounds (NCS_SE_PT_DEBUT_MARIO,
   _LUIGI, _WARIO) and of the voice blocks in the sound archive. */
enum PlayerCharacter {
    PLAYER_CHAR_MARIO = 0,
    PLAYER_CHAR_LUIGI = 1,
    PLAYER_CHAR_WARIO = 2,
    PLAYER_CHAR_YOSHI = 3
};

/* SetAnim's flags: a looping animation wraps around; a one-shot one stops on
   its last frame (dExtFrameCtrl_c::Advance clamps it there). */
enum PlayerAnimFlags {
    PLAYER_ANIM_FLAG_LOOP = 0,
    PLAYER_ANIM_FLAG_ONCE = 0x40000000
};

/* The player animations: SetAnim and IsAnim take one of these. Each indexes
   gPlayerAnimFiles[anim * 4 + character] (Mario, Luigi, Wario, Yoshi), and
   is named after Mario's file in data/player/. */
enum PlayerAnimId {
    PLAYER_ANIM_ED_KISS_WAIT = 0x00,
    PLAYER_ANIM_ED_KISS_TO_POSE = 0x01,
    PLAYER_ANIM_E_DOWN = 0x02,
    PLAYER_ANIM_SHF_DIE = 0x03,
    PLAYER_ANIM_S_DIE = 0x04,
    PLAYER_ANIM_GAS_WAIT = 0x05,
    PLAYER_ANIM_GAS_DIE = 0x06,
    PLAYER_ANIM_FALL_DIE = 0x07,
    PLAYER_ANIM_LIE_END = 0x08,
    PLAYER_ANIM_LIE_WAIT = 0x09,
    PLAYER_ANIM_SLEEP_TO_LIE = 0x0a,
    PLAYER_ANIM_SLEEP_END = 0x0b,
    PLAYER_ANIM_SLEEP_WAIT = 0x0c,
    PLAYER_ANIM_SLEEP_START = 0x0d,
    PLAYER_ANIM_DAMAGE_START = 0x0e,
    PLAYER_ANIM_DAMAGE_WAIT = 0x0f,
    PLAYER_ANIM_RETURN_DOWN = 0x10,
    PLAYER_ANIM_E_SHOCK = 0x11,
    PLAYER_ANIM_SDOWN = 0x12,
    PLAYER_ANIM_BKDWN = 0x13,
    PLAYER_ANIM_SHFDN = 0x14,
    PLAYER_ANIM_JFDWN = 0x15,
    PLAYER_ANIM_FIREJMP = 0x16,
    PLAYER_ANIM_FJPEND = 0x17,
    PLAYER_ANIM_CARRY_LOST = 0x18,
    PLAYER_ANIM_STAR_GET = 0x19,
    PLAYER_ANIM_BROAD_JUMP = 0x1a,
    PLAYER_ANIM_BROAD_JUMP_END = 0x1b,
    PLAYER_ANIM_HANDSTAND_JUMP = 0x1c,
    PLAYER_ANIM_HANDSTAND_WAIT = 0x1d,
    PLAYER_ANIM_HANDSTAND_START = 0x1e,
    PLAYER_ANIM_HANDSTAND_END = 0x1f,
    PLAYER_ANIM_HANG_JUMP_UP = 0x20,
    PLAYER_ANIM_HANG_WAIT = 0x21,
    PLAYER_ANIM_HANG_START = 0x22,
    PLAYER_ANIM_HANG_UP = 0x23,
    PLAYER_ANIM_TREE_CLIMB = 0x24,
    PLAYER_ANIM_TREE_POSE = 0x25,
    PLAYER_ANIM_TREE_WAIT = 0x26,
    PLAYER_ANIM_TREE_START = 0x27,
    PLAYER_ANIM_WJMP = 0x28,
    PLAYER_ANIM_WSLD = 0x29,
    PLAYER_ANIM_BACK_JUMP = 0x2a,
    PLAYER_ANIM_BACK_JUMP_END = 0x2b,
    PLAYER_ANIM_SQUAT_WAIT = 0x2c,
    PLAYER_ANIM_SQUAT_START = 0x2d,
    PLAYER_ANIM_SQUAT_END = 0x2e,
    PLAYER_ANIM_CARRY_START = 0x2f,
    PLAYER_ANIM_CARRY_THROW = 0x30,
    PLAYER_ANIM_CARRY_POSE = 0x31,
    PLAYER_ANIM_CARRY_WALK = 0x32,
    PLAYER_ANIM_CARRY_WAIT = 0x33,
    PLAYER_ANIM_RIDE = 0x34,
    PLAYER_ANIM_RIDE_START = 0x35,
    PLAYER_ANIM_BRAKE = 0x36,
    PLAYER_ANIM_BREND = 0x37,
    PLAYER_ANIM_ATTACK1 = 0x38,
    PLAYER_ANIM_ATTACK2 = 0x39,
    PLAYER_ANIM_ATTACK3 = 0x3a,
    PLAYER_ANIM_HIPSR = 0x3b,
    PLAYER_ANIM_HIPAT = 0x3c,
    PLAYER_ANIM_HIPED = 0x3d,
    PLAYER_ANIM_LOST = 0x3e,
    PLAYER_ANIM_RUN = 0x3f,
    PLAYER_ANIM_SLDCT = 0x40,
    PLAYER_ANIM_SLIP = 0x41,
    PLAYER_ANIM_SLIPED = 0x42,
    PLAYER_ANIM_SLPBK = 0x43,
    PLAYER_ANIM_SLPLA = 0x44,
    PLAYER_ANIM_TRNED = 0x45,
    PLAYER_ANIM_TURN = 0x46,
    PLAYER_ANIM_WAIT = 0x47,
    PLAYER_ANIM_WALK = 0x48,
    PLAYER_ANIM_FLY_POSE = 0x49,
    PLAYER_ANIM_JUMP_TO_FLY = 0x4a,
    PLAYER_ANIM_ROLL_JUMP = 0x4b,
    PLAYER_ANIM_ROLL_JUMP_END = 0x4c,
    PLAYER_ANIM_TJMP1 = 0x4d,
    PLAYER_ANIM_TJMP2 = 0x4e,
    PLAYER_ANIM_2JMP1 = 0x4f,
    PLAYER_ANIM_2JMP2 = 0x50,
    PLAYER_ANIM_2JMPED = 0x51,
    PLAYER_ANIM_JMPED = 0x52,
    PLAYER_ANIM_JUMP = 0x53,
    PLAYER_ANIM_LAND = 0x54,
    PLAYER_ANIM_LAEND = 0x55,
    PLAYER_ANIM_ROLL = 0x56,
    PLAYER_ANIM_MONKEY_WAIT_L = 0x57,
    PLAYER_ANIM_MONKEY_WAIT_R = 0x58,
    PLAYER_ANIM_MONKEY_L_TO_R = 0x59,
    PLAYER_ANIM_MONKEY_R_TO_L = 0x5a,
    PLAYER_ANIM_MONKEY_START = 0x5b,
    PLAYER_ANIM_WALL_WALK_L = 0x5c,
    PLAYER_ANIM_WALL_WALK_R = 0x5d,
    PLAYER_ANIM_WALL_WAIT = 0x5e,
    PLAYER_ANIM_SPIN_JUMP = 0x5f,
    PLAYER_ANIM_SPIN_JUMP_END = 0x60,
    PLAYER_ANIM_SOFT_STEP = 0x61,
    PLAYER_ANIM_CRAWL_END = 0x62,
    PLAYER_ANIM_CRAWL = 0x63,
    PLAYER_ANIM_CRAWL_START = 0x64,
    PLAYER_ANIM_PUSH = 0x65,
    PLAYER_ANIM_SLIDING_KICK_END = 0x66,
    PLAYER_ANIM_SLIDING_KICK = 0x67,
    PLAYER_ANIM_ROLL_KICK = 0x68,
    PLAYER_ANIM_SFBDN = 0x69,
    PLAYER_ANIM_SFFDN = 0x6a,
    PLAYER_ANIM_PUTON_CAP = 0x6b,
    PLAYER_ANIM_Y_EAT = 0x6c,
    PLAYER_ANIM_Y_EAT_OUT = 0x6d,
    PLAYER_ANIM_Y_EAT_FAIL = 0x6e,
    PLAYER_ANIM_Y_EAT_SUCCESS = 0x6f,
    PLAYER_ANIM_Y_LAY_EGG = 0x70,
    PLAYER_ANIM_STRUGGLE = 0x71,
    PLAYER_ANIM_SHOOT_TO_FLY = 0x72,
    PLAYER_ANIM_SHOOT = 0x73,
    PLAYER_ANIM_SDROP_LEG = 0x74,
    PLAYER_ANIM_SDROP_LEG_WAIT = 0x75,
    PLAYER_ANIM_SDROP_LEG_END = 0x76,
    PLAYER_ANIM_SDROP_HIP_END = 0x77,
    PLAYER_ANIM_SDROP_HIP = 0x78,
    PLAYER_ANIM_SDROP_HIP_WAIT = 0x79,
    PLAYER_ANIM_SDROP_HEAD_END = 0x7a,
    PLAYER_ANIM_SDROP_HEAD_WAIT = 0x7b,
    PLAYER_ANIM_SDROP_HEAD = 0x7c,
    PLAYER_ANIM_SDROP_WAIT = 0x7d,
    PLAYER_ANIM_SDROP_WALK = 0x7e,
    PLAYER_ANIM_P_KOOPA_THROW = 0x7f,
    PLAYER_ANIM_P_KOOPA_H_WAIT = 0x80,
    PLAYER_ANIM_P_KOOPA_HOLD = 0x81,
    PLAYER_ANIM_FALL_SAND = 0x82,
    PLAYER_ANIM_SWIM_DIE = 0x83,
    PLAYER_ANIM_DROWN_DIE = 0x84,
    PLAYER_ANIM_RETURN_STAR = 0x85,
    PLAYER_ANIM_N_CARRY_START = 0x86,
    PLAYER_ANIM_N_CARRY_WAIT = 0x87,
    PLAYER_ANIM_N_CARRY_WALK = 0x88,
    PLAYER_ANIM_N_CARRY_POSE = 0x89,
    PLAYER_ANIM_N_CARRY_PUT = 0x8a,
    PLAYER_ANIM_N_CARRY_LOST = 0x8b,
    PLAYER_ANIM_DOOR_PUSH = 0x8c,
    PLAYER_ANIM_DOOR_PULL = 0x8d,
    PLAYER_ANIM_H_CARRY_START = 0x8e,
    PLAYER_ANIM_H_CARRY_WALK = 0x8f,
    PLAYER_ANIM_H_CARRY_WAIT = 0x90,
    PLAYER_ANIM_H_CARRY_THROW = 0x91,
    PLAYER_ANIM_STAR_OPEN = 0x92,
    PLAYER_ANIM_KEY_OPEN = 0x93,
    PLAYER_ANIM_KEY_GET = 0x94,
    PLAYER_ANIM_COLD_WAIT_START = 0x95,
    PLAYER_ANIM_COLD_WAIT = 0x96,
    PLAYER_ANIM_COLD_WAIT_END = 0x97,
    PLAYER_ANIM_PUTON_T_CAP = 0x98,
    PLAYER_ANIM_FIRST_CHANGE = 0x99,
    PLAYER_ANIM_SCALE_UP = 0x9a,
    PLAYER_ANIM_SU_JUMP_END = 0x9b,
    PLAYER_ANIM_SU_JUMP = 0x9c,
    PLAYER_ANIM_SU_WALK_END = 0x9d,
    PLAYER_ANIM_SU_WALK = 0x9e,
    PLAYER_ANIM_SU_WALK_START = 0x9f,
    PLAYER_ANIM_SU_WAIT = 0xa0,
    PLAYER_ANIM_SU_HIPED = 0xa1,
    PLAYER_ANIM_SU_HIPAT = 0xa2,
    PLAYER_ANIM_SU_HIPSR = 0xa3,
    PLAYER_ANIM_SU_RUN = 0xa4,
    PLAYER_ANIM_RETURN_NOCAP = 0xa5,
    PLAYER_ANIM_SWIM = 0xa6,
    PLAYER_ANIM_SWIM_IN = 0xa7,
    PLAYER_ANIM_SWIM_WAIT = 0xa8,
    PLAYER_ANIM_PADDLE1 = 0xa9,
    PLAYER_ANIM_PADDLE2 = 0xaa,
    PLAYER_ANIM_PADDLE_END = 0xab,
    PLAYER_ANIM_SWIM_STAR_GET = 0xac,
    PLAYER_ANIM_SWIM_DAMAGE = 0xad,
    PLAYER_ANIM_SWIM_ATTACK = 0xae,
    PLAYER_ANIM_SWIM_CARRY = 0xaf,
    PLAYER_ANIM_PADDLE_CARRY = 0xb0,
    PLAYER_ANIM_SWIM_THROW = 0xb1,
    PLAYER_ANIM_OP_GO = 0xb2,
    PLAYER_ANIM_OP_WAIT = 0xb3,
    PLAYER_ANIM_Y_OP_SIT_WAIT = 0xb4,
    PLAYER_ANIM_Y_OP_STAND_WAIT = 0xb5,
    PLAYER_ANIM_W_OP_POINT = 0xb6,
    PLAYER_ANIM_ED_WAIT = 0xb7,
    PLAYER_ANIM_ED_LOOK_LEFT = 0xb8,
    PLAYER_ANIM_ED_LOOK_LEFT_WAIT = 0xb9,
    PLAYER_ANIM_ED_LOOK_LEFT_END = 0xba,
    PLAYER_ANIM_ED_NOD = 0xbb,
    PLAYER_ANIM_ED_PUTUP_WAIT = 0xbc,
    PLAYER_ANIM_ED_CAP_OFF = 0xbd,
    PLAYER_ANIM_ED_CAP_OFF_WAIT = 0xbe,
    PLAYER_ANIM_ED_WAVE = 0xbf,
    PLAYER_ANIM_ED_FLY_START = 0xc0,
    PLAYER_ANIM_ED_FLY = 0xc1,
    PLAYER_ANIM_COUNT = 0xc2
};

/* Why the player lost control: SetNoControlState's first argument, kept in
   mNoCtrlKind while St_NoControl runs. St_NoControl_Init starts each kind
   with its entry of sNoControlStarts. */
enum PlayerNoControlKind {
    PLAYER_NOCTRL_STAR_EXIT = 0x00,         /* star dance, then the level exits */
    PLAYER_NOCTRL_STAR_STAY = 0x01,         /* star dance, the player stays in the level */
    PLAYER_NOCTRL_COLLECT = 0x02,           /* collect pose without the dance (silver, VS and marker stars, MIPS's key) */
    PLAYER_NOCTRL_KEY_EXIT = 0x03,          /* key or star 8: dance cutscene 5, then exits to the castle */
    PLAYER_NOCTRL_FACE_CAMERA = 0x04,       /* daWanwan_c's stump */
    PLAYER_NOCTRL_WATCH_EVENT = 0x05,       /* daDossy_c, daIwante_c */
    PLAYER_NOCTRL_WARP = 0x06,              /* daChScene_c */
    PLAYER_NOCTRL_ENTER_DOOR = 0x07,
    PLAYER_NOCTRL_CHANGE_CAP = 0x08,
    PLAYER_NOCTRL_BOO_CAGE = 0x09,
    PLAYER_NOCTRL_ENTER_STAR_DOOR = 0x0a,
    PLAYER_NOCTRL_UNLOCK_KEY_DOOR = 0x0b,
    PLAYER_NOCTRL_WAIT_BEFORE_WALK = 0x0c,
    PLAYER_NOCTRL_MEGA_GROW = 0x0d,
    PLAYER_NOCTRL_UNLOCK_STAR_DOOR = 0x0e,
    PLAYER_NOCTRL_PUT_CAP_BACK_ON = 0x0f,   /* daObjMarioCap_c::Taken */
    PLAYER_NOCTRL_CHARACTER_INTRO = 0x10,
    PLAYER_NOCTRL_WHITE_DOOR_STAR = 0x11,
    PLAYER_NOCTRL_HEAD_TRACK_TARGET = 0x12, /* daC_Jugem_c */
    PLAYER_NOCTRL_WAIT_FOR_BIG_DOOR = 0x13,
    PLAYER_NOCTRL_KIND_COUNT = 0x14
};

/* The steps of St_NoControl, kept in mStateStep while it runs. */
enum PlayerNoControlStep {
    PLAYER_NOCTRL_STEP_LAND = 0,
    PLAYER_NOCTRL_STEP_STAR_EXIT = 1,
    PLAYER_NOCTRL_STEP_COLLECT_END = 2,
    PLAYER_NOCTRL_STEP_STAND_AFTER_LANDING = 3,
    PLAYER_NOCTRL_STEP_HEAD_TURN = 4,
    PLAYER_NOCTRL_STEP_HEAD_TURN_END = 5,
    PLAYER_NOCTRL_STEP_STAND = 6,
    PLAYER_NOCTRL_STEP_ENTER_DOOR_PUSH = 7,
    PLAYER_NOCTRL_STEP_ENTER_DOOR_PULL = 8,
    PLAYER_NOCTRL_STEP_CHANGE_CAP = 9,
    PLAYER_NOCTRL_STEP_FIRST_CAP_EVENT = 10,
    PLAYER_NOCTRL_STEP_BOO_CAGE_RISE = 11,
    PLAYER_NOCTRL_STEP_BOO_CAGE_SHRINK = 12,
    PLAYER_NOCTRL_STEP_BOO_CAGE_FALL = 13,
    PLAYER_NOCTRL_STEP_WAIT_BEFORE_WALK = 14,
    PLAYER_NOCTRL_STEP_WALK_INTO_STAR_DOOR = 15,
    PLAYER_NOCTRL_STEP_UNLOCK_KEY_DOOR = 16,
    PLAYER_NOCTRL_STEP_MEGA_GROW = 17,
    PLAYER_NOCTRL_STEP_UNLOCK_STAR_DOOR = 18,
    PLAYER_NOCTRL_STEP_WAIT_FOR_BIG_DOOR = 19,
    PLAYER_NOCTRL_STEP_OPEN_MESSAGE = 20,
    PLAYER_NOCTRL_STEP_WAIT_MESSAGE = 21,
    PLAYER_NOCTRL_STEP_PUT_CAP_ON_LAND = 22,
    PLAYER_NOCTRL_STEP_PUT_CAP_ON = 23,
    PLAYER_NOCTRL_STEP_DOOR_REWARD = 24,
    PLAYER_NOCTRL_STEP_FIRST_CHANGE = 25,
    PLAYER_NOCTRL_STEP_HEAD_TRACK = 26
};

/* The steps of St_Talk, kept in mStateStep while it runs. */
enum PlayerTalkStep {
    PLAYER_TALK_STEP_TURN = 0,
    PLAYER_TALK_STEP_OPEN_MESSAGE = 1,
    PLAYER_TALK_STEP_READ = 2,
    PLAYER_TALK_STEP_HELD_BY_ACTOR = 3,
    PLAYER_TALK_STEP_END = 4,
    PLAYER_TALK_STEP_END_DELAYED = 5,
    PLAYER_TALK_STEP_RELEASE = 6,
    PLAYER_TALK_STEP_RELEASE_DELAYED = 7,
    PLAYER_TALK_STEP_FADE_MUSIC = 8
};

/* The steps of St_Wait, the player standing still (mStateStep). */
enum PlayerWaitStep {
    PLAYER_WAIT_STEP_STAND = 0,
    PLAYER_WAIT_STEP_FALL_ASLEEP = 1,  /* the yawn, after 900 idle frames */
    PLAYER_WAIT_STEP_ASLEEP = 2,
    PLAYER_WAIT_STEP_LIE_DOWN = 3,
    PLAYER_WAIT_STEP_LYING = 4,
    PLAYER_WAIT_STEP_SHIVER_START = 5, /* instead of sleeping, in the snow levels */
    PLAYER_WAIT_STEP_SHIVER = 6,
    PLAYER_WAIT_STEP_TIRED_START = 7,  /* low health: 2 or less */
    PLAYER_WAIT_STEP_TIRED = 8,
    PLAYER_WAIT_STEP_END = 9,          /* the getting-up anim, then St_Walk */
    PLAYER_WAIT_STEP_IN_GAS = 10
};

/* The steps of St_Swim (mStateStep). */
enum PlayerSwimStep {
    PLAYER_SWIM_STEP_ENTER = 0,      /* slowing down after diving in */
    PLAYER_SWIM_STEP_IDLE = 1,
    PLAYER_SWIM_STEP_STROKE1 = 2,    /* the first breaststroke (A tapped) */
    PLAYER_SWIM_STEP_KICK = 3,       /* the flutter kick (A held) */
    PLAYER_SWIM_STEP_STROKE2 = 4,
    PLAYER_SWIM_STEP_ATTACK_START = 5,
    PLAYER_SWIM_STEP_ATTACK = 6,
    PLAYER_SWIM_STEP_GRAB = 7,
    PLAYER_SWIM_STEP_CARRY = 8,
    PLAYER_SWIM_STEP_THROW = 9
};

/* The steps of St_YoshiPower, Yoshi's tongue, fire and egg moves. */
enum PlayerYoshiPowerStep {
    PLAYER_YOSHI_STEP_TONGUE_OUT = 0,
    PLAYER_YOSHI_STEP_TONGUE_BACK = 1,    /* pulled back, with or without a catch */
    PLAYER_YOSHI_STEP_TONGUE_REWIND = 2,  /* the eat anim played backwards */
    PLAYER_YOSHI_STEP_SWALLOW = 3,
    PLAYER_YOSHI_STEP_SPIT = 4,
    PLAYER_YOSHI_STEP_BREATHE_FIRE = 5,
    PLAYER_YOSHI_STEP_THROW_EGG = 6
};

/* The steps of St_InYoshiMouth, a player another player's Yoshi has eaten. */
enum PlayerInYoshiMouthStep {
    PLAYER_MOUTH_STEP_EATEN = 0,
    PLAYER_MOUTH_STEP_HIDDEN = 1,
    PLAYER_MOUTH_STEP_SPAT_OUT = 2,
    PLAYER_MOUTH_STEP_IN_EGG = 3      /* mashing buttons to break out */
};

/* The steps of St_GrabBowserTail. */
enum PlayerBowserTailStep {
    PLAYER_KOOPA_STEP_GRAB = 0,
    PLAYER_KOOPA_STEP_SWING = 1,
    PLAYER_KOOPA_STEP_THROW = 2
};

/* The steps of St_Climb, on a pole or a tree. */
enum PlayerClimbStep {
    PLAYER_CLIMB_STEP_GRAB = 0,   /* grabbed at speed: swings round the pole */
    PLAYER_CLIMB_STEP_HOLD = 1
};

/* Sound::PlayCharVoice's voice: an index into the VOICE sequence archive
   that the game offsets by 64 per character (Mario 0, Luigi 64, Wario 128,
   Yoshi 192). Named after Mario's entries in the sound archive's symbol
   block (sound_data.sdat SYMB); the other characters' entries add _L, _W
   and _Y. */
enum PlayerVoiceId {
    NCS_SE_VO_JUMP_S0 = 0x00,
    NCS_SE_VO_JUMP_S1 = 0x01,
    NCS_SE_VO_JUMP_M0 = 0x02,
    NCS_SE_VO_JUMP_M1 = 0x03,
    NCS_SE_VO_JUMP_B0 = 0x04,
    NCS_SE_VO_JUMP_B1 = 0x05,
    NCS_SE_VO_DAMAGE_S = 0x06,
    NCS_SE_VO_DAMAGE_H = 0x07,
    NCS_SE_VO_PUNCH = 0x08,
    NCS_SE_VO_PUNCH2 = 0x09,
    NCS_SE_VO_KICK = 0x0a,
    NCS_SE_VO_DOWN = 0x0b,
    NCS_SE_VO_JUMP_T0 = 0x0c,
    NCS_SE_VO_HOLD_TREE = 0x0d,
    NCS_SE_VO_JUMP_SL0 = 0x0e,
    NCS_SE_VO_JUMP_SL1 = 0x0f,
    NCS_SE_VO_LAND_H = 0x10,
    NCS_SE_VO_FALL_BUT = 0x11,
    NCS_SE_VO_GRASP = 0x12,
    NCS_SE_VO_THROW = 0x13,
    NCS_SE_VO_STEP = 0x14,
    NCS_SE_VO_HIP_ATK = 0x15,
    NCS_SE_VO_HOLD_GRD = 0x16,
    NCS_SE_VO_CLIMB = 0x17,
    NCS_SE_VO_STRADDLE = 0x18,
    NCS_SE_VO_PRESSED = 0x19,
    NCS_SE_VO_CLIMB_S = 0x1a,
    NCS_SE_VO_CALL_NAME = 0x1b,
    NCS_SE_VO_JOY = 0x1c,
    NCS_SE_VO_FALL = 0x1d,
    NCS_SE_VO_DASH0 = 0x1e,
    NCS_SE_VO_DASH1 = 0x1f,
    NCS_SE_VO_DASH2 = 0x20,
    NCS_SE_VO_AFTER_CHG = 0x21,
    NCS_SE_VO_DAMAGE_CHG = 0x22,
    NCS_SE_VO_FIRE = 0x23,
    NCS_SE_VO_OUT = 0x24,
    NCS_SE_VO_ARIJIGOKU = 0x25,
    NCS_SE_VO_TATSUMAKI = 0x26,
    NCS_SE_VO_MAMMAMIA = 0x27,
    NCS_SE_VO_POIN = 0x28,
    NCS_SE_VO_GET_CAP = 0x29,
    NCS_SE_VO_SLEEP0 = 0x2a,
    NCS_SE_VO_SLEEP1 = 0x2b,
    NCS_SE_VO_TIRED = 0x2c,
    NCS_SE_VO_AKUBI = 0x2d,
    NCS_SE_VO_STOP = 0x2e,
    NCS_SE_VO_SLEEP_STOP = 0x2f,
    NCS_SE_VO_DASH_ON = 0x30,
    NCS_SE_VO_DASH_OFF = 0x31,
    NCS_SE_VO_KP_THROW_0 = 0x32,
    NCS_SE_VO_KP_THROW_1 = 0x33,
    NCS_SE_VO_DROWN = 0x34,
    NCS_SE_VO_RETURN = 0x35,
    NCS_SE_VO_UZUSHIO = 0x36,
    NCS_SE_VO_RET_NOCAP = 0x37,
    NCS_SE_VO_JUMP_S0_MG = 0x38,
    NCS_SE_VO_JUMP_B0_MG = 0x39,
    NCS_SE_VO_DAMAGE_H_MG = 0x3a,
    NCS_SE_VO_CLIMB_MG = 0x3b,

    /* Yoshi's own sounds, past the four character blocks. They are played
       as character 0 (no offset), so the value is the archive index. */
    NCS_SE_PT_YOSSY_PERON = 0xfc,
    NCS_SE_PT_YOSSY_GOKUN = 0xfd,
    NCS_SE_PT_YOSSY_PACHIN = 0xfe,
    NCS_SE_PT_YOSSY_HAKU = 0xff,
    NCS_SE_PT_YOSSY_EGG = 0x100,
    NCS_SE_PT_YOSSY_FIRE = 0x101,
    NCS_SE_PT_YOSSY_THROW_EGG = 0x102
};

/* The PLAYER sequence archive (archive 0): Sound::PlayBank0, and PlayLong
   with archive 0. Named after the sound archive's symbol block. */
enum PlayerSoundId {
    NCS_SE_PT_WALK_N = 0x00,
    NCS_SE_PT_JUMP_N = 0x01,
    NCS_SE_PT_WARIO_NECK = 0x02,
    NCS_SE_PT_WARIO_SHOULDER = 0x03,
    NCS_SE_PT_MARIO_TAPWAIST = 0x04,
    NCS_SE_PT_HIPATTACK = 0x05,
    NCS_SE_PT_ROLL = 0x06,
    NCS_SE_PT_PUNCH_SWING = 0x07,
    NCS_SE_PT_KICK_SWING = 0x08,
    NCS_SE_PT_HIT_S = 0x09,
    NCS_SE_PT_HIT_H = 0x0a,
    NCS_SE_PT_DUMMY_7 = 0x0b,
    NCS_SE_PT_FLY_TR = 0x0c,
    NCS_SE_PT_TREE_UP = 0x0d,
    NCS_SE_PT_DUMMY_8 = 0x0e,
    NCS_SE_PT_ROLL_SWING = 0x0f,
    NCS_SE_PT_RUN = 0x10,
    NCS_SE_PT_SIDE_JUMP_ROLL = 0x11,
    NCS_SE_PT_PRESSED_PLAYER = 0x12,
    NCS_SE_PT_WALL_HIT = 0x13,
    NCS_SE_PT_SWIM_HAND = 0x14,
    NCS_SE_PT_SWIM_FOOT = 0x15,
    NCS_SE_PT_DIVE_WATER = 0x16,
    NCS_SE_PT_FACE_UP = 0x17,
    NCS_SE_PT_JUMP_FROM_WATER = 0x18,
    NCS_SE_PT_WARP = 0x19,
    NCS_SE_PT_KAGO = 0x1a,
    NCS_SE_PT_WARIO_SWING = 0x1b,
    NCS_SE_PT_WARIO_SWING_LV = 0x1c,
    NCS_SE_PT_DUMMY_4 = 0x1d,
    NCS_SE_PT_DUMMY_5 = 0x1e,
    NCS_SE_PT_DUMMY_6 = 0x1f,
    NCS_SE_PT_WALK_NOCODE = 0x20,
    NCS_SE_PT_WALK_GROUND = 0x21,
    NCS_SE_PT_WALK_GRASS = 0x22,
    NCS_SE_PT_WALK_WATER = 0x23,
    NCS_SE_PT_WALK_ROCK = 0x24,
    NCS_SE_PT_WALK_WOOD = 0x25,
    NCS_SE_PT_WALK_SNOW = 0x26,
    NCS_SE_PT_WALK_ICE = 0x27,
    NCS_SE_PT_WALK_SAND = 0x28,
    NCS_SE_PT_WALK_FLOWER = 0x29,
    NCS_SE_PT_WALK_LOW = 0x2a,
    NCS_SE_PT_WALK_HIGH = 0x2b,
    NCS_SE_PT_WALK_WIRE = 0x2c,
    NCS_SE_PT_WALK_DUMMY_04 = 0x2d,
    NCS_SE_PT_WALK_DUMMY_05 = 0x2e,
    NCS_SE_PT_WALK_DUMMY_06 = 0x2f,
    NCS_SE_PT_JUMP_NOCODE = 0x30,
    NCS_SE_PT_JUMP_GROUND = 0x31,
    NCS_SE_PT_JUMP_GRASS = 0x32,
    NCS_SE_PT_JUMP_WATER = 0x33,
    NCS_SE_PT_JUMP_ROCK = 0x34,
    NCS_SE_PT_JUMP_WOOD = 0x35,
    NCS_SE_PT_JUMP_SNOW = 0x36,
    NCS_SE_PT_JUMP_ICE = 0x37,
    NCS_SE_PT_JUMP_SAND = 0x38,
    NCS_SE_PT_JUMP_FLOWER = 0x39,
    NCS_SE_PT_JUMP_DUMMY_12 = 0x3a,
    NCS_SE_PT_JUMP_DUMMY_13 = 0x3b,
    NCS_SE_PT_JUMP_WIRE = 0x3c,
    NCS_SE_PT_JUMP_DUMMY_14 = 0x3d,
    NCS_SE_PT_JUMP_DUMMY_15 = 0x3e,
    NCS_SE_PT_JUMP_DUMMY_16 = 0x3f,
    NCS_SE_PT_LAND_NOCODE = 0x40,
    NCS_SE_PT_LAND_GROUND = 0x41,
    NCS_SE_PT_LAND_GRASS = 0x42,
    NCS_SE_PT_LAND_WATER = 0x43,
    NCS_SE_PT_LAND_ROCK = 0x44,
    NCS_SE_PT_LAND_WOOD = 0x45,
    NCS_SE_PT_LAND_SNOW = 0x46,
    NCS_SE_PT_LAND_ICE = 0x47,
    NCS_SE_PT_LAND_SAND = 0x48,
    NCS_SE_PT_LAND_FLOWER = 0x49,
    NCS_SE_PT_LAND_DUMMY_22 = 0x4a,
    NCS_SE_PT_LAND_DUMMY_23 = 0x4b,
    NCS_SE_PT_LAND_WIRE = 0x4c,
    NCS_SE_PT_LAND_DUMMY_24 = 0x4d,
    NCS_SE_PT_LAND_DUMMY_25 = 0x4e,
    NCS_SE_PT_LAND_DUMMY_26 = 0x4f,
    NCS_SE_PT_BOUND_NOCODE = 0x50,
    NCS_SE_PT_BOUND_GROUND = 0x51,
    NCS_SE_PT_BOUND_GRASS = 0x52,
    NCS_SE_PT_BOUND_WATER = 0x53,
    NCS_SE_PT_BOUND_ROCK = 0x54,
    NCS_SE_PT_BOUND_WOOD = 0x55,
    NCS_SE_PT_BOUND_SNOW = 0x56,
    NCS_SE_PT_BOUND_ICE = 0x57,
    NCS_SE_PT_BOUND_SAND = 0x58,
    NCS_SE_PT_BOUND_FLOWER = 0x59,
    NCS_SE_PT_BOUND_DUMMY_32 = 0x5a,
    NCS_SE_PT_BOUND_DUMMY_33 = 0x5b,
    NCS_SE_PT_BOUND_WIRE = 0x5c,
    NCS_SE_PT_BOUND_DUMMY_34 = 0x5d,
    NCS_SE_PT_BOUND_DUMMY_35 = 0x5e,
    NCS_SE_PT_BOUND_DUMMY_36 = 0x5f,
    NCS_SE_PT_DOWN_NOCODE = 0x60,
    NCS_SE_PT_DOWN_GROUND = 0x61,
    NCS_SE_PT_DOWN_GRASS = 0x62,
    NCS_SE_PT_DOWN_WATER = 0x63,
    NCS_SE_PT_DOWN_ROCK = 0x64,
    NCS_SE_PT_DOWN_WOOD = 0x65,
    NCS_SE_PT_DOWN_SNOW = 0x66,
    NCS_SE_PT_DOWN_ICE = 0x67,
    NCS_SE_PT_DOWN_SAND = 0x68,
    NCS_SE_PT_DOWN_FLOWER = 0x69,
    NCS_SE_PT_DOWN_DUMMY_42 = 0x6a,
    NCS_SE_PT_DOWN_DUMMY_43 = 0x6b,
    NCS_SE_PT_DOWN_WIRE = 0x6c,
    NCS_SE_PT_DOWN_DUMMY_44 = 0x6d,
    NCS_SE_PT_DOWN_DUMMY_45 = 0x6e,
    NCS_SE_PT_DOWN_DUMMY_46 = 0x6f,
    NCS_SE_PT_SLOWWALK_NOCODE = 0x70,
    NCS_SE_PT_SLOWWALK_GROUND = 0x71,
    NCS_SE_PT_SLOWWALK_GRASS = 0x72,
    NCS_SE_PT_SLOWWALK_WATER = 0x73,
    NCS_SE_PT_SLOWWALK_ROCK = 0x74,
    NCS_SE_PT_SLOWWALK_WOOD = 0x75,
    NCS_SE_PT_SLOWWALK_SNOW = 0x76,
    NCS_SE_PT_SLOWWALK_ICE = 0x77,
    NCS_SE_PT_SLOWWALK_SAND = 0x78,
    NCS_SE_PT_SLOWWALK_FLOWER = 0x79,
    NCS_SE_PT_SLOWWALK_DUMMY_52 = 0x7a,
    NCS_SE_PT_SLOWWALK_DUMMY_53 = 0x7b,
    NCS_SE_PT_SLOWWALK_WIRE = 0x7c,
    NCS_SE_PT_SLOWWALK_DUMMY_54 = 0x7d,
    NCS_SE_PT_SLOWWALK_DUMMY_55 = 0x7e,
    NCS_SE_PT_SLOWWALK_DUMMY_56 = 0x7f,
    NCS_SE_PT_SINK_NOCODE = 0x80,
    NCS_SE_PT_SINK_GROUND = 0x81,
    NCS_SE_PT_SINK_GRASS = 0x82,
    NCS_SE_PT_SINK_WATER = 0x83,
    NCS_SE_PT_SINK_ROCK = 0x84,
    NCS_SE_PT_SINK_WOOD = 0x85,
    NCS_SE_PT_SINK_SNOW = 0x86,
    NCS_SE_PT_SINK_ICE = 0x87,
    NCS_SE_PT_SINK_SAND = 0x88,
    NCS_SE_PT_SINK_FLOWER = 0x89,
    NCS_SE_PT_SINK_DUMMY_62 = 0x8a,
    NCS_SE_PT_SINK_DUMMY_63 = 0x8b,
    NCS_SE_PT_SINK_WIRE = 0x8c,
    NCS_SE_PT_SINK_DUMMY_64 = 0x8d,
    NCS_SE_PT_SINK_DUMMY_65 = 0x8e,
    NCS_SE_PT_SINK_DUMMY_66 = 0x8f,
    NCS_SE_PT_HIPATTACK_NOCODE = 0x90,
    NCS_SE_PT_HIPATTACK_GROUND = 0x91,
    NCS_SE_PT_HIPATTACK_GRASS = 0x92,
    NCS_SE_PT_HIPATTACK_WATER = 0x93,
    NCS_SE_PT_HIPATTACK_ROCK = 0x94,
    NCS_SE_PT_HIPATTACK_WOOD = 0x95,
    NCS_SE_PT_HIPATTACK_SNOW = 0x96,
    NCS_SE_PT_HIPATTACK_ICE = 0x97,
    NCS_SE_PT_HIPATTACK_SAND = 0x98,
    NCS_SE_PT_HIPATTACK_FLOWER = 0x99,
    NCS_SE_PT_HIPATTACK_DUMMY_72 = 0x9a,
    NCS_SE_PT_HIPATTACK_DUMMY_73 = 0x9b,
    NCS_SE_PT_HIPATTACK_WIRE = 0x9c,
    NCS_SE_PT_HIPATTACK_DUMMY_74 = 0x9d,
    NCS_SE_PT_HIPATTACK_DUMMY_75 = 0x9e,
    NCS_SE_PT_HIPATTACK_DUMMY_76 = 0x9f,
    NCS_SE_PT_METAL_JUMP = 0xa0,
    NCS_SE_PT_METAL_LAND = 0xa1,
    NCS_SE_PT_METAL_WALK = 0xa2,
    NCS_SE_PT_METAL_DOWN = 0xa3,
    NCS_SE_PT_METAL_SLOWWALK = 0xa4,
    NCS_SE_PT_METAL_REBOUND = 0xa5,
    NCS_SE_PT_METAL_HIP_ATTACK = 0xa6,
    NCS_SE_PT_METAL_HIT_WALL = 0xa7,
    NCS_SE_PT_METAL_JUMP_W = 0xa8,
    NCS_SE_PT_METAL_LAND_W = 0xa9,
    NCS_SE_PT_METAL_WALK_W = 0xaa,
    NCS_SE_PT_METAL_DOWN_W = 0xab,
    NCS_SE_PT_METAL_SLOWWALK_W = 0xac,
    NCS_SE_PT_DUMMY_C = 0xad,
    NCS_SE_PT_DUMMY_D = 0xae,
    NCS_SE_PT_DUMMY_E = 0xaf,
    NCS_SE_PT_POLE_UP = 0xb0,
    NCS_SE_PT_HANDRUB = 0xb1,
    NCS_SE_PT_UNTEI = 0xb2,
    NCS_SE_PT_DEEPSANDWALK = 0xb3,
    NCS_SE_PT_OUT_OF_GROUND = 0xb4,
    NCS_SE_PT_ENEMY_HIT = 0xb5,
    NCS_SE_PT_STEP_HIT = 0xb6,
    NCS_SE_PT_PUT_KEY = 0xb7,
    NCS_SE_PT_DOKAN_JUMP = 0xb8,
    NCS_SE_PT_GO_UP = 0xb9,
    NCS_SE_PT_JUGEM_SPUP_0 = 0xba,
    NCS_SE_PT_JUGEM_SPUP_1 = 0xbb,
    NCS_SE_PT_YOSSY_BUBBLE = 0xbc,
    NCS_SE_PT_BALOON_BOUND = 0xbd,
    NCS_SE_PT_BALOON_JUMP = 0xbe,
    NCS_SE_PT_DUMMY_8A = 0xbf,
    NCS_SE_PT_CRAWL_NOCODE = 0xc0,
    NCS_SE_PT_CRAWL_GROUND = 0xc1,
    NCS_SE_PT_CRAWL_GRASS = 0xc2,
    NCS_SE_PT_CRAWL_WATER = 0xc3,
    NCS_SE_PT_CRAWL_ROCK = 0xc4,
    NCS_SE_PT_CRAWL_WOOD = 0xc5,
    NCS_SE_PT_CRAWL_SNOW = 0xc6,
    NCS_SE_PT_CRAWL_ICE = 0xc7,
    NCS_SE_PT_CRAWL_SAND = 0xc8,
    NCS_SE_PT_CRAWL_FLOWER = 0xc9,
    NCS_SE_PT_CRAWL_DUMMY_52 = 0xca,
    NCS_SE_PT_CRAWL_DUMMY_53 = 0xcb,
    NCS_SE_PT_CRAWL_WIRE = 0xcc,
    NCS_SE_PT_CRAWL_DUMMY_54 = 0xcd,
    NCS_SE_PT_CRAWL_DUMMY_55 = 0xce,
    NCS_SE_PT_CRAWL_DUMMY_56 = 0xcf,
    NCS_SE_PT_BIG_WALK = 0xd0,
    NCS_SE_PT_BIG_JUMP = 0xd1,
    NCS_SE_PT_BIG_LAND = 0xd2,
    NCS_SE_PT_BIG_HIPATTACK = 0xd3,
    NCS_SE_PT_BIG_DIVE = 0xd4,
    NCS_SE_PT_BIG_PUNCHKICK = 0xd5,
    NCS_SE_PT_BIG_WALLHIT = 0xd6,
    NCS_SE_PT_BALOON_CHG = 0xd7,
    NCS_SE_PT_BALOON_RET = 0xd8,
    NCS_SE_PT_DEBUT_MARIO = 0xd9,
    NCS_SE_PT_DEBUT_LUIGI = 0xda,
    NCS_SE_PT_DEBUT_WARIO = 0xdb,
    NCS_SE_PT_OP_LETSGO_M = 0xdc,
    NCS_SE_PT_OP_STAMP_L = 0xdd,
    NCS_SE_PT_OP_STAMP_W = 0xde,
    NCS_SE_PT_OP_HIT_H = 0xdf,
    NCS_SE_PT_OP_PUNCH_W = 0xe0,
    NCS_SE_PT_OP_CASTLE_W = 0xe1,
    NCS_SE_PL_SLIP_NOCODE = 0xe2,
    NCS_SE_PL_SLIP_GROUND = 0xe3,
    NCS_SE_PL_SLIP_GRASS = 0xe4,
    NCS_SE_PL_SLIP_WATER = 0xe5,
    NCS_SE_PL_SLIP_ROCK = 0xe6,
    NCS_SE_PL_SLIP_WOOD = 0xe7,
    NCS_SE_PL_SLIP_SNOW = 0xe8,
    NCS_SE_PL_SLIP_ICE = 0xe9,
    NCS_SE_PL_SLIP_SAND = 0xea,
    NCS_SE_PL_SLIP_FLOWER = 0xeb,
    NCS_SE_PL_SLIP_DUMMY_02 = 0xec,
    NCS_SE_PL_SLIP_DUMMY_03 = 0xed,
    NCS_SE_PL_SLIP_WIRE = 0xee,
    NCS_SE_PL_SLIP_DUMMY_04 = 0xef,
    NCS_SE_PL_SLIP_DUMMY_05 = 0xf0,
    NCS_SE_PL_SLIP_DUMMY_06 = 0xf1,
    NCS_SE_PL_KOURA_SLIP_NOCODE = 0xf2,
    NCS_SE_PL_KOURA_SLIP_GROUND = 0xf3,
    NCS_SE_PL_KOURA_SLIP_GRASS = 0xf4,
    NCS_SE_PL_KOURA_SLIP_WATER = 0xf5,
    NCS_SE_PL_KOURA_SLIP_ROCK = 0xf6,
    NCS_SE_PL_KOURA_SLIP_WOOD = 0xf7,
    NCS_SE_PL_KOURA_SLIP_SNOW = 0xf8,
    NCS_SE_PL_KOURA_SLIP_ICE = 0xf9,
    NCS_SE_PL_KOURA_SLIP_SAND = 0xfa,
    NCS_SE_PL_KOURA_SLIP_FLOWER = 0xfb,
    NCS_SE_PL_KOURA_SLIP_DUMMY_12 = 0xfc,
    NCS_SE_PL_KOURA_SLIP_DUMMY_13 = 0xfd,
    NCS_SE_PL_KOURA_SLIP_WIRE = 0xfe,
    NCS_SE_PL_KOURA_SLIP_DUMMY_14 = 0xff,
    NCS_SE_PL_KOURA_SLIP_DUMMY_15 = 0x100,
    NCS_SE_PL_KOURA_SLIP_DUMMY_16 = 0x101,
    NCS_SE_PL_KOURA_SLIP_MAGMA = 0x102,
    NCS_SE_PL_SLIP_N = 0x103,
    NCS_SE_PL_FLY_LV = 0x104,
    NCS_SE_PL_TREE_DOWN = 0x105,
    NCS_SE_PL_SMOKE = 0x106,
    NCS_SE_PL_POLEDOWN = 0x107,
    NCS_SE_PL_DUMMY_0 = 0x108,
    NCS_SE_PL_DUMMY_1 = 0x109,
    NCS_SE_PL_SANDSINK = 0x10a,
    NCS_SE_PL_SPARK = 0x10b,
    NCS_SE_PL_DUMMY_2 = 0x10c,
    NCS_SE_PL_DUMMY_3 = 0x10d,
    NCS_SE_PL_DUMMY_4 = 0x10e,
    NCS_SE_PL_DUMMY_5 = 0x10f,
    NCS_SE_PL_DUMMY_6 = 0x110,
    NCS_SE_PL_DUMMY_7 = 0x111
};

struct daPly_c : dActor_c {
    /* 0x000..0x0d3 is dActor_c's, inherited rather than duplicated. It used to be
       written out inline here -- mParam at 0x008 was fBase_c's param1, mPos.x
       at 0x05c was dActor_c's, and so on. The names were reconciled first so that
       deleting the block is all that happens here. sizeof(dActor_c) is 0xd4, so
       daPly_c's own fields start exactly where the base ends. */

    /* One entry of the player state machine. _ZN7daPly_c7IsStateERNS_5StateE
       and _ZN7daPly_c11ChangeStateERNS_5StateE both take a State&, so the type
       is nested in daPly_c and is named State; the mangling fixes both facts.

       Each member is a POINTER TO MEMBER FUNCTION, not a plain function
       pointer. Both callers use the ARM/Itanium pmf sequence verbatim --
       ChangeState:

           add   r3, r1, #0x10        ; &state->mCleanup
           ldr   r1, [r3, #4]         ; the adjustment word
           add   r0, r5, r1, asr #1   ; this + (adj >> 1)
           ands  r1, r1, #1           ; virtual bit lives in the ADJUSTMENT
           ldrne r2, [r0]             ; ...virtual: load the vtable
           ldrne r1, [r3]
           ldrne r1, [r2, r1]         ; ...and index it by the ptr word
           ldreq r1, [r3]             ; ...non-virtual: ptr IS the address
           blx   r1

       so each member occupies two words, {ptr, adj}, and the offsets below
       are the ptr word. A plain function pointer cannot produce that shape.

       Who calls what, and when:
         mInit     ChangeState, LAST, on the state being entered (+0x00)
         mMain     daPly_c::Behavior, per tick                       (+0x08)
         mCleanup  ChangeState, FIRST, on the state being left     (+0x10)

       mCleanup is a veto, not a notification: ChangeState tests its result
       and returns 0 without transitioning when it is 0. Each of the three is
       null-checked on its ptr word before the call, so all three are
       optional -- which is why the symbol table has _Init/_Main/_Cleanup for
       some states and only _Init/_Main for most.

       The State objects themselves (St_Walk, St_NoControl, ...) live in
       ov002's .bss, one every 0x18 bytes, and the file's static initializer
       fills them member by member from its pointer-to-member constants.
       ST_WAIT and ST_OWL are two of them, declared below as the static
       members whose mangling they match. */
    struct State {
        int (daPly_c::*mInit)();    /* 0x00 */
        int (daPly_c::*mMain)();    /* 0x08 */
        int (daPly_c::*mCleanup)(); /* 0x10 */
    };

    u8  pad_0d4[0x8];
    /* 0x0dc..0x2ac: the models and the texture/material animations drawn on
       them, grouped as one embedded sub-object. The grouping is what the
       constructor proves: retail daPly_c::daPly_c() keeps `this` in
       r5 and `this + 0xdc` in r4, and builds the two dExtAnmModel_c and the
       three animation arrays off r4 (+0x14, +0x98, +0x100, +0x150, +0x178)
       while everything after 0x2ac is built off r5. That second base is the
       inlined implicit constructor of a member whose `this` is daPly_c + 0xdc;
       with these fields flat in daPly_c the constructor comes out one
       instruction short. The bytes require 0x0dc..0x27c inside; the two
       saved-texparam arrays at 0x27c..0x2ac match either way and are kept
       with the models they save state for. The type name is not recovered:
       its constructor and destructor are only ever inlined. Offsets in the
       field comments are daPly_c offsets. */
    struct Models {
        /* FOUR body models, not one pointer plus padding. daPly_c::CleanupResources
           walks this run as `*(this + i * 4 + 0xdc)` for `i < 4` and calls each
           element's deleting destructor; daPly_c::Render indexes it with
           GetBodyModelID(mBodyModelId, 1) and TurnOffToonShading with
           GetBodyModelID(j, 0). The element type is dExtAnm2Model_c, not dExtAnmModel_c:
           LoadModelsAndAnims allocates every slot with operator new(0x78), which
           is sizeof(dExtAnm2Model_c), and builds it with _ZN15dExtAnm2Model_cC1Ev, and the
           only methods called on the elements by their own class are dExtAnm2Model_c's
           (Func_020162C4, Copy). The matched bodies' other accesses all land in
           the dExtAnmModel_c base: +0x08 (dExtSimpleModel_c's ModelComponents), +0x14
           (dExtSimpleModel_c::mat4x3), +0x50 (the dExtFrameCtrl_c base) and +0x58 (its
           currFrame), and vtable slots 5 (Render) and 6 (Virtual18).
           FIVE slots: GetBodyModelID returns 4 while mIsMetal is set, and
           LoadModelsAndAnims builds [4] from wario_metal_model.bmd (arc0 0x54c).
           CleanupResources deletes [4] on its own after the `i < 4` loop. */
        dExtAnm2Model_c *mBodyModels[5]; /* 0x0dc */
        /* ~daPly_c calls _ZN14dExtAnmModel_cD1Ev on this LAST of the two, and dExtAnmModel_c
           asserts 0x64 -- 0x0f0..0x154, closing exactly at mHeadModels. The markers
           this replaces are its own sub-objects: mAnimation1 at 0x140 was the
           dExtFrameCtrl_c base (+0x50) and unk_148 at 0x148 was that base's currFrame
           (+0x58). Both are reachable through the member now. */
        dExtAnmModel_c mAnmModel1; /* 0x0f0 */
        /* EIGHT more models, dExtSimpleModel_c not dExtAnmModel_c: LoadModelsAndAnims news
           [0..2] and [4..7] as 0x50 bytes + _ZN17dExtSimpleModel_cC1Ev and only [3] as 0x64 +
           _ZN14dExtAnmModel_cC1Ev (it alone gets SetAnim, and the Yoshi sites that drive
           its frame downcast it). Every other access is dExtSimpleModel_c-level: data,
           mat4x3, SetPolygonMode, Render. CleanupResources
           destroys `i < 4` and then `i + 4` over this one base, TurnOffToonShading
           indexes it at `j` and `j + 4`, and Render indexes it with
           GetHeadModelID(mBodyModelId, 1). That helper can also return 8 or 9,
           which are "no model" sentinels -- Render loads the slot FIRST and only then
           tests `i != 9 && i != 8`, so the ROM itself reads one word past this run in
           those two cases. Kept as written; the read lands in mAnmModel2 below and
           its result is discarded. [0..3] are the per-character head_cap models
           (Yoshi: yoshi_head) from sHeadCapModelFiles, [4..7] the head_nocap ones
           (Yoshi: yoshi_head_fill) from sHeadNoCapModelFiles; Render pins each to body
           bone 15 (face_1). */
        dExtSimpleModel_c *mHeadModels[8]; /* 0x154 */
        /* The other dExtAnmModel_c, destroyed FIRST of the two. 0x174..0x1d8, closing
           exactly at mSleepBubbleModel; mAnimation2 at 0x1c4 was its dExtFrameCtrl_c base. */
        dExtAnmModel_c mAnmModel2; /* 0x174 */
        /* LoadModelsAndAnims news a 0x50-byte dExtSimpleModel_c here (_ZN17dExtSimpleModel_cC1Ev) and SetFiles it
           from data_ov002_0210da38 (file 0x8004, the bubble d_a_pkn also sleeps
           with); UpdatePlayerMatrices places it in front of the face, Render draws
           it at mSleepBubbleScale while HasSleepBubble (Yoshi, sleep stage 2)
           holds, and CleanupResources deletes it. */
        dExtSimpleModel_c *mSleepBubbleModel; /* 0x1d8 */
        /* The three __cxa_vec_cleanup calls in ~daPly_c, in the order it makes them
           (last array first). Both element types assert 0x14, which is exactly
           the stride the destructor passes. unk_25c and unk_270 were the
           currFrame of mTexSeqPlayer[0] and [1] -- +0x08 into each element. */
        dExtAnmTexPat_c mTexSeqBody[4];   /* 0x1dc */
        dExtAnmMaterial_c mMatChanger[2]; /* 0x22c */
        dExtAnmTexPat_c mTexSeqPlayer[2]; /* 0x254 */
        /* One saved word per material, per model: Player_SaveTexImageParams allocates
           numMaterials words and copies each runtime material's +0x1c
           (TEXIMAGE_PARAM) into them. Player_RestoreTexImageParams writes them back
           (TurnOffToonShading, cap-change phases 3/4) after Player_ClearTexImageParams
           zeroed them for the untextured flash. Each entry holds the int array
           Player_SaveTexImageParams returns for that material. */
        int *mBodyTexParams[4]; /* 0x27c */
        int *mHeadTexParams[8]; /* 0x28c */
    } mModels;                 /* 0x0dc */
    /* ~daPly_c calls _ZN17dExtShadowModel_cD1Ev on this, and dExtShadowModel_c asserts
       0x28 -- which closes exactly at mdCcAcPos_c. */
    dExtShadowModel_c mShadowModel;            /* 0x2ac */
    /* ~daPly_c calls _ZN10dCcAcPos_cD1Ev on this too, and the
       0x40 it asserts closes exactly at mAttackClsn. The four markers it
       absorbs are all dCc_c's own, reached through the base:
       unk_2d8 = radius (+0x04), unk_2dc = height (+0x08),
       mBodyClsnFlags = flags (+0x18), unk_2f0 = vulnFlags (+0x1c).
       mBodyClsnFlags in particular was never a daPly_c field -- it is the
       body collider's flags word, which is why thirteen daPly_c methods
       set and clear bits in it. */
    dCcAcPos_c mdCcAcPos_c;            /* 0x2d4 */
    /* ~daPly_c calls _ZN10dCcAcPos_cD1Ev on this, and that
       type asserts 0x40 -- which closes exactly at mRidingShell. */
    dCcAcPos_c mAttackClsn;            /* 0x314 */
    daShl_c *mRidingShell;             /* 0x354 */
    dActor_c *mHeldObj;                /* 0x358 */
    dActor_c *mGrabbedByActor;         /* 0x35c */
    dActor_c *mObjInMouth;             /* 0x360 */
    dActor_c *mAttachedActor;          /* 0x364 */
    /* An actor pointer, not a byte: StartTalk stores its fBase_c& argument
       here, St_Talk_Cleanup clears a bit in the pointee's +0xb0 (dActor_c's
       mFlags), and every access in the ROM is a full word. */
    fBase_c *mTalkActor; /* 0x368 */
    /* The actor owning the surface CastVerticalLine's vertical line probe
       hit: cleared at entry, then dActor_c::FindWithID(GetClsnID()) on a hit.
       Its caller compares it across two probes to see whether both landed on
       the same actor. */
    dActor_c *mLineClsnActor; /* 0x36c */
    /* IsState compares this pointer for identity and nothing else:
       ldr r0,[r0,#0x370] / cmp r0,r1 / moveq #1 / movne #0. */
    State *mState;            /* 0x370 */
    /* ChangeState saves the outgoing mState here (ldr ip,[r5,#0x370] then
       str ip,[r5,#0x374]) immediately before overwriting it. */
    State *mPrevState;            /* 0x374 */
    /* Written from the argument on ENTRY to ChangeState, before the cleanup
       veto can abort the transition -- so it records what was asked for, not
       what was taken. */
    State *mRequestedState;            /* 0x378 */
    /* The collider being climbed: StartClimb, reached from a dCc_c hit
       callback, stores it and enters St_Climb; St_Headstand_Main stands on its
       top (+0x08 height); ClearClimbCollider clears it. Every access is a word. */
    dCc_c *mClimbClsn; /* 0x37c */
    /* ~daPly_c calls _ZN10dBgCh_ActrD1Ev on this FIRST, and dBgCh_Actr
       asserts 0x1bc -- which closes exactly at mSpawnPos. */
    dBgCh_Actr mMeshClsn;            /* 0x380 */
    /* The spawn point, saved once and restored on death. daPly_c::InitResources
       writes all four from the live values (0x53c..0x544 <- mPos.x/.y/.z, and
       mSpawnAngleY <- mAngle.y); St_Respawn_Init reads them back the other way.
       Two functions, opposite directions, the same four slots -- which is what
       makes these names evidenced rather than guessed. */
    Vector3 mSpawnPos;   /* 0x53c */
    Vector3 mPreClsnPos; /* 0x548 */
    /* Floor normal, fx12 (1.0 == 0x1000 -- already rescaled from KCL's 0x400).
     * Stored as three consecutive words by daPly_c::SetFloorSurfaceInfo,
     * sourced from SurfaceInfo::CopyNormalTo (func_02037dcc).
     * mFloorNormal.y is the slope-test input: func_ov002_020f035c compares it
     * against a per-floor-class cosine threshold. */
    Vector3 mFloorNormal; /* 0x554 */
    /* Wall normal, fx12, and the exact counterpart of the floor normal above.
     * UpdateMeshCollision writes all three from
     * mMeshClsn.GetWallResult()->surface.CopyNormalTo(wn)
     * -- the same helper, the same shape, one surface over. It then pushes the
     * actor out along it (`mPos.x -= mWallNormal.x * 2`, `mPos.z -= mWallNormal.z * 2`).
     * Seven bodies read the pair back as `cstd::atan2(mWallNormal.x, mWallNormal.z)`
     * to get the wall's facing: St_Shell_Main, St_OnWall_Main (twice),
     * St_Balloon_Main, St_CrazedCrate_Main, CheckWallHit,
     * DeflectSlideOffWall and UpdateAirMovement. 0x564 was marked padding until
     * that store was disassembled, exactly as 0x554/0x55c were. */
    Vector3 mWallNormal; /* 0x560 */
    /* The sleep bubble's scale, fx12, the Vector3 Render passes to the bubble
       model's draw. FallAsleep and St_Wait_Main zero all three as
       they enter sleep stage 2; UpdateSleepBubble (Yoshi only) shrinks it by 0x180
       over breath frames 6..0x1c and grows it over 0x24..0x3a, clamped to
       0x400..0x4000. St_Wait_Main wakes the player once X reaches 0x3000, and
       UpdatePlayerMatrices pushes the bubble out by Z * 0x2400. */
    Vector3 mSleepBubbleScale; /* 0x56c */
    /* A 50-entry trail buffer, built by InitResources (new Vector3[50], new
       u8[50]). UpdateYoshiTrail writes entry 0 for Yoshi only: a point 0x78
       behind him, and speed/airborne/moving flags. No other reader in the ROM. */
    Vector3 *mTrailPos; /* 0x578 */
    u8 *mTrailFlags;    /* 0x57c */
    /* Body bone 15's (face_1) final rotation, copied out by UpdateBoneRotations
       after mHeadRotMode is applied; d_a_bmb.cpp's UpdateAttachedPose reads it
       back from the player eating the bomb. Every access is an unsigned halfword. */
    u16 mHeadBoneRot[3]; /* 0x580 */
    u8 pad_586[0x2];
    dActor_c **mHeldObjQueue; /* 0x588 */
    /* Where a held object rides: UpdateBoneMatrices stores body matrix times
       bone 14's transform here while mHeldObj is set, and points mCarryMatrix
       at it. */
    union Matrix4x3 mHeldObjMatrix; /* 0x58c */
    /* The shadow's matrix: UpdatePlayerMatrices builds it from mPos (plus
       mModelOffsetY) and passes it to DropShadowRadHeight; while grabbed, the
       grab path stores the full body matrix here as well. */
    union Matrix4x3 mShadowMatrix; /* 0x5bc */
    /* Body matrix times bone 15 (face_1), stored by UpdateBoneMatrices;
       d_a_bmb.cpp's UpdateAttachedPose copies it out for the eating player. */
    union Matrix4x3 mHeadMatrix; /* 0x5ec */
    /* Yoshi's per-player material word for VS mode. LoadModelsAndAnims sets it
       to word +0x20 of material 0 of Yoshi's body model (GetBodyModelID(3))
       plus mPlayerNo * 2; the draw path copies it into word +0x20 of every
       body and head material when gGameMode == 1 and the player is Yoshi. */
    s32 mVsYoshiMaterialParam;          /* 0x61c */
    s32 mLoopingSoundHandle;            /* 0x620 */
    s32 mSurfaceSoundHandle;   /* 0x624  Sound::PlayLong handle recycled by ApplyCurrentFlow */
    s32 mParticle1;            /* 0x628 */
    s32 mParticle2;            /* 0x62c */
    s32 mParticle3;            /* 0x630 */
    /* Particle handles at the water surface. SpawnWaterSurfaceEffect passes each
       back to Particle::System::NewFitWater at x/z of the player and
       y = gWaterHeight + 0x3000: the first when its speed argument (mHorzSpeed
       or mPrevVertSpeed) is nonzero, the second when it is zero. Leaving Mega
       (EndMega) zeroes both along with mParticle1. */
    s32 mWaterMoveParticle;       /* 0x634 */
    s32 mWaterStillParticle;      /* 0x638 */
    u32 mCharFileBase;            /* 0x63c */
    s32 mPrevVertSpeed;            /* 0x640 */
    s32 mGroundY;            /* 0x644 */
    /* The floor probe in ProbeSurfaces stores its clsnY here
       (0x80000000 on a miss) and copies it to mGroundY; four no-control
       sequences then overwrite mGroundY with mPos.y, but not this copy.
       CheckGroundEvents tests mPos.y against it on a lava floor. */
    s32 mProbedGroundY; /* 0x648 */
    /* Height of the water surface above the player: set from a dBgCh_Gnd
       probe that detects water when the hit's CLPS has the water bit (0x20),
       0x80000000 when there is none, and copied to gWaterHeight. Read by
       St_Swim_Main and SnapToFloor (no floor snap over water). */
    s32 mWaterSurfaceY; /* 0x64c */
    /* Height of the toxic-gas surface: ProbeSurfaces's water/toxic
       probe stores clsnY when the hit's CLPS has the toxic bit (0x02000000).
       More than 0x64000 below it, UpdateToxicDamage hurts the player and
       St_Wait_Init plays anim 5. */
    s32 mToxicSurfaceY; /* 0x650 */
    /* Yoshi's tongue against walls. TongueWallProbe, run by the tongue
       grab CheckTongueHit (mHatCharacter 3), casts a dBgCh_Lin between
       two bones of mHeadModels[3] and stores VEC_Distance's distance from
       the first to the hit point here; Behavior scales that model's bone by
       |dist| >> 3 while it is nonzero, and ChangeState zeroes it. */
    s32 mTongueHitDist; /* 0x654 */
    /* --- Unpacked CLPS (collision property) fields ---------------------
     * daPly_c::SetFloorSurfaceInfo calls one bitfield getter per field on
     * the floor's CLPS and stores each result here. The getters are
     * 3-instruction accessors; the bit extents below are read off them, so the mapping is
     * exact even where the meaning is not yet known.
     *
     * mFloorClass is the slipperiness class, 0..5. It drives five separate
     * tables: the slope threshold (func_ov002_020f035c), slope accel
     * (ApplySlopeAccel), slide accel (func_ov002_020f02c8), slide loss
     * factor (func_ov002_020f030c) and slope decel (GetSlopeDecel).
     * It is the DS equivalent of N64's SURFACE_CLASS_*, but authored per
     * triangle in the collision data rather than derived from a surface ID.
     * NOTE the latch in SetFloorSurfaceInfo: if mFloorClass is already 1 the function
     * returns early, refreshing neither the class nor the floor normal. */
    s32 mFloorClass;          /* 0x658  CLPS bits 12-14, getter CLPS::GetFloorClass */
    s32 mFloorCameraBehavior; /* 0x65c  CLPS bits 15-18, getter CLPS::GetCameraBehavior */
    s32 mFloorViewID;         /* 0x660  CLPS bits 6-11, getter CLPS::GetViewID */
    s32 mSurfaceType; /* 0x664  CLPS bits 19-23, getter CLPS::GetSurfaceType; values 6..9 are the quicksand tiers */
    /* mSurfaceType as ProbeSurfaces's floor probe left it (0 on a
       miss), kept beside mProbedGroundY. CheckGroundEvents tests it == 1,
       the lava floor: within 0x2000 of mProbedGroundY it starts St_BurnLava. */
    s32 mProbedSurfaceType;          /* 0x668 */
    /* The floor's sound code, added to the first sound of a footstep group:
       0 none, 1 ground, 2 grass, 3 water, 4 rock, 5 wood, 6 snow, 7 ice,
       8 sand, 9 flower, 12 wire (NCS_SE_PT_LAND_NOCODE + 0..12). */
    s32 mGroundSoundType;            /* 0x66c  CLPS bits 0-4, getter CLPS::GetSoundType */
    s32 mFloorPathID;                /* 0x670  CLPS word1 bits 0-7, getter CLPS::GetPathID */
    s32 mHurtDamage;            /* 0x674 */
    /* Two music layers over the level music, both Sound::SetMusic ids.
       StartPowerupMusic(id) starts a power-up's music in mPowerupMusic
       (Mega 0x31, Fire Yoshi 0x32, Vanish/Wings 0x33, Metal 0x34, Balloon
       0x30) and EndPowerupMusic ends it; StartStateMusic and
       EndStateMusic do the same for mStateMusic (St_Owl 0x2f, St_Shell
       and St_Swim 0x33). mPlayingMusic is the one SetMusic last started;
       ending a layer restarts the other if it is still set. */
    u32 mPowerupMusic;     /* 0x678 */
    u32 mStateMusic;       /* 0x67c */
    u32 mPlayingMusic;     /* 0x680 */
    s32 mPeakY;            /* 0x684 */
    s32 mAttachOffsetY;            /* 0x688 */
    s32 mSinkDepth;            /* 0x68c */
    /* Body model offset from mPos. UpdatePlayerMatrices builds the model
       matrix from (0, mModelOffsetY - mSinkDepth, mModelOffsetZ) rotated by
       mAngle.y, and GetShadowSize adds mModelOffsetY to the shadow
       height. States set them (balloon 0x64000, swim from mAngle.x, the
       water-run sink); ChangeState zeroes both. */
    s32 mModelOffsetY;           /* 0x690 */
    s32 mModelOffsetZ;           /* 0x694 */
    s16 mSpawnAngleY;            /* 0x698 */
    /* Downhill direction of the current floor, binary angle (0x10000 per turn).
     * daPly_c::SetFloorSurfaceInfo computes it as cstd::atan2(mFloorNormal.x,
     * mFloorNormal.z) and stores it as a halfword. Consumed by daPly_c::ApplySlopeAccel
     * via AngleDiff(mFloorAngle, moveYaw) to decide whether a slope speeds
     * you up or slows you down. */
    s16 mFloorAngle;            /* 0x69a */
    s16 mAngleYSpeed;            /* 0x69c */
    /* X-axis counterpart of mAngleYSpeed. St_Fly_Init zeroes both, and
       UpdateFlyMotion eases this one toward a stick-times-speed target
       and adds it to mPrevAngle.x (clamped to +-0x2aaa) as mAngleYSpeed is
       added to mPrevAngle.y. St_Balloon_Init sets both to 0x100, and
       St_Balloon_Main runs (mAngle.x, mAngleXSpeed) and (mAngle.z,
       mAngleYSpeed) through UpdateBalloonWobble. Other code borrows the
       slot: St_Swim_Main loads it from mAngle.z, UpdateSwimTilt eases
       it toward mAngle.z by 0x200 and writes it back, and TryEnterStarDoor
       stores its `kind` here as the yaw UpdateWalkIntoStarDoor rotates the
       approach offset by. */
    s16 mAngleXSpeed;                /* 0x69e */
    u16 mInvincibleTimer;            /* 0x6a0 */
    u16 mPrevAreaId;            /* 0x6a2 */
    u16 mStateTimer;            /* 0x6a4 */
    u16 mStateWaitTimer;            /* 0x6a6 */
    /* u16, not s16: every load of this slot in the ROM is an ldrh. Declared
       signed, St_Hurt_Main's `!= 0` test compiles to ldrsh and the function
       misses by exactly one word. Nothing anywhere reads it signed -- the
       other five users either store, or cast to u16* first (including
       Behavior's DecIfAbove0_Short(u16*)). Same defect class as the imported
       parameter widths in dActor_c.h: a declared type nothing had checked. */
    u16 mJumpComboTimer;            /* 0x6a8 */
    u16 mPunchKickCooldown;            /* 0x6aa */
    /* UpdateWalkingSpeed sets it to 4 each frame the stick is held,
       Behavior counts it down; the no-stick branch only decelerates (and
       may start mIsBraking) once it reaches 0. */
    u16 mStickGraceTimer;         /* 0x6ac */
    u16 mPowerupTimer;            /* 0x6ae */
    u16 mCrouchTimer;            /* 0x6b0 */
    /* Hold between two steps of the scale animation at mScaleAnimStep:
       UpdateScaleAnim sets it to 10 when step 1 or 6 reaches its
       target and moves on when Behavior has counted it down to 1. */
    u16 mScaleAnimTimer;            /* 0x6b2 */
    u16 mHoldHeavyTimer;            /* 0x6b4 */
    /* Climb re-grab cooldown: St_Climb_Cleanup sets it to 8 when the player
       leaves the climb for a non-climb state, Behavior counts it down, and
       StartClimb (the climb-start collider callback) refuses while
       it is nonzero. */
    u16 mClimbCooldown;        /* 0x6b6 */
    u16 mWalkTimer;            /* 0x6b8 */
    /* Luigi's run-over-liquid windows, both counted down in Behavior.
       ArmWaterRunTimer arms the first (0x3c or 0x1e) on a water floor;
       ArmQuicksandRunTimer arms the second (0x1e), and while it runs the
       quicksand handler skips sinking. */
    u16 mWaterRunTimer;     /* 0x6ba */
    u16 mQuicksandRunTimer; /* 0x6bc */
    /* Fire Yoshi: InitFire sets it to 0x258 with mIsFire and the
       power-up music 0x32; Behavior counts it down and, at 0, calls
       EndFire, which clears all three. While it runs,
       St_YoshiPower_Init refills mFireBreaths to 2. */
    u16 mFireTimer; /* 0x6be */
    /* u16, not s16: every READ of this slot in the ROM is an ldrh --
       PrepareDraw tests `< 0x3f` and `& 1`, Behavior passes it to
       DecIfAbove0_Short(u16*), St_Balloon_Main tests `== 0`. Only the stores
       use short, and a store cannot distinguish the two. Declared signed,
       St_Balloon_Main misses by one word. Same defect as mJumpComboTimer.
       Named for what those five uses do: InitBalloonMario sets it to 0x258,
       Behavior counts it down, St_Balloon_Main exits when it reaches 0, and
       PrepareDraw blinks the balloon below 0x3f. */
    u16 mBalloonTimer;            /* 0x6c0 */
    /* Mega: InitMega sets mIsMega and this to 0x258 (with the
       power-up music 0x31), UpdateMegaGrow resets it to 0x258, and
       when Behavior has counted it down to 0 it calls EndMega,
       which shrinks the player back and ends the music. */
    u16 mMegaTimer; /* 0x6c2 */
    /* Set to 2 by the quicksand handler UpdateQuicksand in the land
       state St_Land unless the previous state was St_JumpQuicksand; Behavior
       counts it down. ApplyQuicksandToJump, run by the jump inits, damps the
       jump out of quicksand only once it is 0; before that it just keeps
       mSinkDepth at least 0xb000. */
    u16 mQuicksandJumpTimer;        /* 0x6c4 */
    u16 mMouthHoldTimer;            /* 0x6c6 */
    u16 mTeleportTimer;            /* 0x6c8 */
    /* UpdateSwimHealth (the water states): counts up while the player is
       0x8c000 below the water surface or in levels 0x13/0x14/0x30, and
       costs 0x100 health on reaching 0xf0 (0x50 in those levels); reset to
       0 otherwise. */
    u16 mAirDrainCounter;   /* 0x6ca */
    /* St_Jump_Init zeroes it; no reader in the matched code. */
    u16 unk_6cc;            /* 0x6cc */
    u16 mStateFlags;            /* 0x6ce */
    u16 mMegaKillCount;            /* 0x6d0 */
    s16 mDesiredAngleY;            /* 0x6d2 */
    s16 mPrevDesiredAngleY;            /* 0x6d4 */
    s16 mPreClsnAngleY;            /* 0x6d6 */
    u8  mPlayerNo;            /* 0x6d8 */
    u8  mCharacter;            /* 0x6d9 */
    u8  pad_6da[0x1];
    u8  mBodyModelId;            /* 0x6db */
    u8  mPrevCharacter;            /* 0x6dc */
    u8  mHatCharacter;            /* 0x6dd */
    u8  mIsAirborne;            /* 0x6de */
    u8  mLandSoundPlayed;            /* 0x6df */
    /* Set by StartBraking when the stick is let go above walking
       speed 0x10000 (anim 0x36, speed capped); while set, St_Walk_Main plays
       the ground-type sound 0xe2 + mGroundSoundType and UpdateWalkingSpeed
       decelerates. Stick input, anim 0x37 ending and ChangeState clear it
       (ClearBraking). */
    u8 mIsBraking;                  /* 0x6e0 */
    u8  mJumpComboStage;            /* 0x6e1 */
    u8  mPunchKickStep;            /* 0x6e2 */
    u8  mStateStep;            /* 0x6e3 */
    u8  mIsSlidingOnGround;            /* 0x6e4 */
    u8  mStateWork;            /* 0x6e5 */
    u8  mStatePhase;            /* 0x6e6 */
    u8  mSlideStoppedTimer;            /* 0x6e7 */
    u8  mTeleportId;            /* 0x6e8 */
    u8  mClsnFlags;            /* 0x6e9 */
    /* Latches for the two timers at 0x6ba/0x6bc: set when the water run is
       armed, cleared on land; bit 0 set by the quicksand handler, 0x80 once
       ArmQuicksandRunTimer has evaluated it. Cap change zeroes both. */
    u8 mWaterRunLatch;      /* 0x6ea */
    u8 mQuicksandRunFlags;  /* 0x6eb */
    /* When set, UpdateMeshCollision makes mMeshClsn detect water, so a water
       surface holds the player up. Only Luigi sets it: St_Walk_Init
       outside shallow water, and ArmWaterRunTimer when he walks on
       non-water ground after a water run. ChangeState clears it. */
    u8 mDetectWater; /* 0x6ec */
    /* 0x1e once UpdateWaitAnim has ramped mStateWork to 0x1e with input
       flag 0x800 (gControllerInputsHeld) held; UpdateWalkingSpeed then counts it
       down while the flag stays set, scaling walk speed by 0x1333 with accel
       0x1e000, and clears it when the flag drops. While it is nonzero,
       St_Walk_Init and St_Crouch_Init play a voice. */
    u8 mDashBoostTimer;     /* 0x6ed */
    /* St_YoshiPower_Main sets it to 1 when the swallowed object's v18() is
       4 or 2, St_YoshiPower_Init clears it; no reader in the matched code. */
    u8  unk_6ee;            /* 0x6ee */
    u8 pad_6ef[0x1];
    /* Turn ramp in UpdateWalkingSpeed's walk turning (input mode byte
       gControllerInputsTouching == 0, stick at least 0xa00): counts up to 0x18 while the
       stick is 0x1000 or more off mPrevAngle.y and drops by 2 otherwise. The
       ApproachAngle divisor is 0x10 - ramp / 2, so the longer a sharp turn is
       held, the faster the player swings round. */
    u16 mTurnRamp; /* 0x6f0 */
    /* A squash-and-stretch on mScale, run each frame by UpdateScaleAnim
       and started by StartScaleAnim(kind), which sets the step to 1 and
       zeroes mScaleAnimTimer. Kinds 0 and 1 step mScale.y through the tables
       sScaleAnimTargets / sScaleAnimRates with X and Z set to
       (0x1000 - Y) / 2 + 0x1000: 0 after a stomp (UpdatePlayerContact),
       1 after St_Squish and a long fall (CheckFallDamage). Kind 2 grows
       the scale to 0x3000, kind 3 shrinks it to 0x1000 (leaving Mega,
       EndMega). Step 0 is idle; starting Mega
       (InitMega), TryEnterSquishState and CrushFromAbove reset it. */
    u8 mScaleAnimStep; /* 0x6f2 */
    u8 mScaleAnimKind; /* 0x6f3 */
    /* Fire breaths Yoshi has left: St_YoshiPower_Init plays the breath
       (anim 0x6d, voice 0x101) instead of the tongue while it is nonzero and
       takes one. Swallowing a type-5 object leaves one (ReleaseMouthful,
       St_YoshiPower_Main), InitFireYoshi's TryBecomeFireYoshi sets 1, and
       mFireTimer refills it to 2; EndFire and the cap change
       clear it. */
    u8 mFireBreaths;         /* 0x6f4 */
    u8  mOpacity;            /* 0x6f5 */
    u8  mIsControlDisabled;            /* 0x6f6 */
    u8  mSwimMusicPushed;            /* 0x6f7 */
    /* Fire Yoshi is on: InitFire sets it with mFireTimer, and
       EndFire does nothing unless it is 1, then clears it,
       mFireTimer and mFireBreaths and ends the music. */
    u8 mIsFire;              /* 0x6f8 */
    u8  mIsMetal;            /* 0x6f9 */
    /* The power-up state as drawn. PrepareDraw copies mIsMetal,
       mIsBalloon, mHasWings and HasNoCap() here after the update (mIsVanish
       goes to mPlayerTexFrame), dropping the power-ups on the off frames of
       the blink when mPowerupTimer or mBalloonTimer is below 0x3f; Render,
       GetBodyModelID(id, true) and GetHeadModelID(id, 1) read these
       copies rather than the live flags. */
    u8 mDrawnIsMetal;         /* 0x6fa */
    u8  mIsVanish;            /* 0x6fb */
    u8  mPlayerTexFrame;            /* 0x6fc */
    u8  mIsBalloon;            /* 0x6fd */
    u8 mDrawnIsBalloon;        /* 0x6fe */
    u8  mHasWings;            /* 0x6ff */
    u8 mDrawnHasWings;        /* 0x700 */
    u8 mDrawnHasNoCap;        /* 0x701 */
    /* PrepareDraw's blink phase: 0, then mPowerupTimer & 1 once the
       timer is below 0x3f; a 0 there drops the wings, vanish and metal from
       that frame's drawn copies. */
    u8 mPowerupBlinkOn;     /* 0x702 */
    u8  mIsMega;            /* 0x703 */
    u8  mEggParams;            /* 0x704 */
    u8  pad_705[0x1];
    u8  mIsUnderwater;            /* 0x706 */
    u8  mIsInShallowWater;            /* 0x707 */
    /* u8, not s8: every read of this slot is an ldrb (TryGrabLedge,
       TryGrabLedgeBehind, daKuriKing, and the raw +0x708 tests). Declared
       signed, those two functions load it with ldrsb and miss. */
    u8 mIsTakingDamage;          /* 0x708 */
    u8  mIsNoControl;            /* 0x709 */
    u8  mNoCtrlKind;            /* 0x70a */
    u8  mIsOpeningBigDoor;            /* 0x70b */
    u8  mStateArg;            /* 0x70c */
    u8  mIsFallScreaming;            /* 0x70d */
    u8  mSlideType;            /* 0x70e */
    /* Set when SnapToFloor snaps mPos.y onto mGroundY on a class-1
       floor; while set, the next call snaps again within the same 0xc8000
       window. Cleared on every other exit. */
    u8 mSnapToFloor;        /* 0x70f */
    /* 1 while the move input asks for a walk rather than a run:
       UpdateWalkAnim sets it each frame from the stick magnitude
       against 0xdc7 (0xe00 in input mode 2) plus 0x80 while it is already
       set, or, in input mode 0, from input flag 0x800 not being held. It
       picks animation 0x48 there, and St_Walk_Main lowers its stop
       threshold by 0x80 while it is set. */
    u8 mIsWalkPace; /* 0x710 */
    /* Set to 1 only by FinishLevelEnter, the last step of St_LevelEnter;
       dScStage_c::RenderVsModeCountdown counts the players that have it. */
    u8 mLevelEntryDone;           /* 0x711 */
    u8  mIsInAirState;            /* 0x712 */
    u8  mIsBodyClsnEnabled;            /* 0x713 */
    u8  mUseAltBodyModel;            /* 0x714 */
    u8  mUseFarCamera;            /* 0x715 */
    /* UpdateGroundCollision runs the floor probe, then returns before
       everything that reacts to it (slide type, floor snap, wall push,
       ground sounds, the lava and water-run checks) while this is set.
       Talk, DeadPit, Squish, Grabbed and the scripted sequences
       (JumboStarCutsceneFalling, StartUnlockKeyDoor and its siblings) set it;
       ChangeState and St_Respawn_Init clear it. */
    u8 mSkipGroundUpdate; /* 0x716 */
    /* UpdatePlayerMatrices skips DropShadowRadHeight while it is set. The
       Headstand, Climb and Grabbed inits set it, UpdatePlayerMatrices itself sets it
       when the player is fully transparent, and ChangeState and the balloon
       blink in PrepareDraw clear it. */
    u8 mHideShadow;                      /* 0x717 */
    u8  mLoadedResourceFlags;            /* 0x718 */
    s8  mKeyModelId;            /* 0x719 */
    u8  mHasNoCap;            /* 0x71a */
    u8  mJumpedFromQuicksand;            /* 0x71b */
    /* UpdateGroundSubSound sets this on mGroundSoundType 0xa/0xb; while it is
       set, each call issues Sound::PlaySub(0x35, ...), and the first one that
       succeeds on any other ground type clears it. */
    u8 mGroundSubSoundActive; /* 0x71c */
    /* UpdateToxicDamage's damage cadence: 0x40 after each Hurt, counted
       down one per call while the hazard persists, cleared when it ends. */
    u8 mDamageTickTimer; /* 0x71d */
    /* A one-shot event sequence. StartEvent(id) latches the id
       (once per save, via a bit in gSaveBlock.file.flags2) and zeroes the step;
       UpdateEvent then walks mEventStep 0..4, holding mEventWait
       ticks before handing sEventMessages[mEventId - 1] to
       OpenMessage. */
    u8 mEventId;                /* 0x71e */
    u8 mEventStep;              /* 0x71f */
    u8 mEventWait;              /* 0x720 */
    u8  mSleepStage;            /* 0x721 */
    /* UpdateUnlockStarDoor holds the music at volume 0x14 while its animation
       runs, then sets this and opens message 0x188 (0x29); St_Talk_Main
       calls Sound::ChangeMusicVolume(0x7f, ...) each frame while it is set
       and clears it once the volume is back. */
    u8 mRestoreMusicVolume; /* 0x722 */
    /* While set, St_Wait_Main skips the two sleep voices (0x2a in step 2,
       0x2b in step 4). daC_Jugem_c::StateArriveMain sets it on the closest
       player at its first tick and clears it at tick 0x82. */
    u8 mMuteSleepVoice; /* 0x723 */
    /* St_Owl_Main sets it in step 1 once mPos.y is below mAttachOffsetY -
       0xed8000, calls OpenMessage(0xa3) and hands the camera to
       SetLookTargetState with no look target; it clears it in step 3 once camera
       flag 0x8000 is clear. That camera state's main, LookTargetState_Main, pulls
       the eye out to 0xd0000 instead of 0x48000 while it is set. */
    u8 mOwlFarCamera; /* 0x724 */
    /* TryStartLevelEntryEvent sets it when it opens the one-time message 0x177;
       St_Talk_Cleanup then calls Sound::LoadAndSetMusic_Layer1(0x39) and
       clears it. */
    u8 mPlayMusicAfterTalk; /* 0x725 */
    /* Set on both players when their attacks meet: ClashAttacks
       (two facing players, actor 0xbf) knocks both back and spawns clash
       particles 0x12a/0x12b, and TakePlayerAttack/HandleAttackHit
       latch it on both sides. While it is set, TakePlayerAttack ignores
       that player's hit and UpdatePunchKickAttack skips the attack update.
       St_PunchKick_Init, St_SweepKick_Init and ChangeState clear it. */
    u8 mAttackClashed; /* 0x726 */
    /* The scripted animation sequence the Kuppa script started. Command
       SetAnimScript stores its parameter byte here (1-based, 0 for
       none) and zeroes mAnimScriptStep, after ChangeAnimScript has
       closed the old one; UpdateAnimScript plays entry mAnimScriptStep of
       sAnimScripts[mAnimScriptId - 1] (anim id, parameter) and steps
       to the next when the animation finishes, until an id of 0. */
    u8 mAnimScriptId;   /* 0x727 */
    u8 mAnimScriptStep; /* 0x728 */
    u8 pad_729[0x3];
    /* A cap (actor 0x10d, the actor daMky_c spawns as the lost cap).
       ChangeAnimScript spawns it when animation script 8, 9 or 10 starts
       (param 0x14..0x16 | param1 << 8) and destroys it when one of those
       scripts is left; UpdateAnimScript keeps it on mPos and the
       player's angles. */
    dActor_c *mCapActor; /* 0x72c */
    /* Super Mario 64's spline animation state (anim_spline_init/poll),
       held per player: the jumbo star flight flies the player along
       gJumboStarKeyframes. mSplineKeyframe is the first of the four rows
       SplineGetWeights blends, mSplineKeyframeFraction the fx12 progress
       through the span, and mSplineState one of the CURVE_* states. */
    u8 mSplineKeyframe; /* 0x730 */
    u8 pad_731[0x3];
    s32 mSplineKeyframeFraction; /* 0x734 */
    s32 mSplineState;            /* 0x738 */
    u16 mCapFlags;            /* 0x73c */
    /* Ticks left in the current mCapFlags phase. The cap-change update loads
       it from a per-phase table, counts it down every frame, and advances
       mCapFlags to the next phase when it reaches 0. */
    u16 mCapTimer; /* 0x73e */
    /* fx12 weight, 0..0x1000: raised by 0x199 a frame in cap phase 2,
       lowered in phase 6, and passed every frame to Player_BlendToonTable,
       which runs Color_Interp over 0x20 palette entries with it. */
    u16 mCapPaletteBlend; /* 0x740 */
    /* How UpdateBoneRotations applies mHeadRot to body bone 15 (face_1):
       0 off, 1 add, 2 set, 3 set swizzled (and mSpineRot to bone 8),
       4 ease back to the animated pose. ResetHeadAndSpineRot zeroes it. */
    u8 mHeadRotMode; /* 0x742 */
    /* Root motion for body bone 1, run by UpdateBoneRotations: 0 off; an odd
       value (1 horizontal, 3 with Y) latches the bone's translation into
       mStateTarget and mStateAnchor and steps to the even value, which then
       moves mPos by the bone's per-frame delta rotated by mAngle.y and zeroes
       the bone. Armed by scripted animations (event case 14 in
       ChangeAnimScript, JumboStarCutsceneFalling, StartUnlockKeyDoor,
       StartEnterDoor) and cleared when they end. */
    u8 mRootMotionMode; /* 0x743 */
    /* A point the current state works with, written per state rather than
       owned by one: the talk/look target (ShowMessage2, SetTalkLookTarget,
       TurnTowardStateTarget, St_Talk_Main's camera focus, daC_Jugem's position),
       the walk-to point (UpdateWalkIntoStarDoor, TryEnterStarDoor), and the
       cage JumpIntoBooCage records. mRootMotionMode reuses it as last frame's
       bone translation and UpdateGrabbedPose as an eased carry offset. */
    Vector3 mStateTarget; /* 0x744 */
    /* The fixed point mStateTarget is derived from: the door position
       TryEnterStarDoor records (the approach point is rotated off it), or
       the bone translation mRootMotionMode latches on its first frame. */
    Vector3 mStateAnchor; /* 0x750 */
    /* Extra rotation for body bone 8 ("spin", the spine): UpdateBoneRotations
       adds [1]/[2] every frame and sets all three in mHeadRotMode 3. */
    s16 mSpineRot[3]; /* 0x75c */
    /* Extra rotation for body bone 15 (face_1, the head), applied per
       mHeadRotMode. Every access is a halfword. */
    s16 mHeadRot[3]; /* 0x762 */
    /* methods */
    /* Two of the State objects, as the static members they are: `ST_WAIT`
       mangles to _ZN7daPly_c7ST_WAITE and `ST_OWL` to _ZN7daPly_c6ST_OWLE,
       which is why they read as ALL_CAPS rather than St_Foo. They are defined
       in d_a_ply_methods.cpp with the other states, aggregate-initialized, so
       mwcc builds them in that file's static initializer. A class member's
       name keeps C++ linkage inside the extern "C" block there ([dcl.link]/4). */
    static State ST_WAIT;
    static State ST_OWL;

    /* --- vtable. _ZTV7daPly_c is dActor_c's 31 slots with
           eight overridden and NO new virtuals; see notes/actor-vtables.md.

           The destructor is declared FIRST on purpose. CW 1.2 emits the vtable
           into the translation unit that DEFINES the first non-inline virtual
           declared -- the key function -- and that copy collides with the one
           the module's gap object supplies from ROM data. Because daPly_c only
           overrides, an override takes its base's slot wherever it is declared,
           so putting ~daPly_c first costs nothing and pins the key function to
           the destructor. src/game/player/d_a_ply_methods.cpp defines it out of line,
           so that TU alone emits _ZTV7daPly_c, and ov002/daPly_c.json
           externalizes the copy to the ROM table. Never define ~daPly_c inline:
           key-function status would pass to InitResources, and the retail D0/D1
           order comes from the out-of-line definition (see its comment there).
           daPly_c() is defined in the same file; the ROM homes only its C1. --- */
    daPly_c();
    virtual ~daPly_c();                 /* slots 16, 17 */
    virtual s32  InitResources();       /* slot  0 */
    virtual s32  CleanupResources();    /* slot  3 */
    virtual s32  Behavior();            /* slot  6 */
    virtual s32  Render();              /* slot  9 */
    virtual void OnPendingDestroy();    /* slot 12 */
    virtual int  OnYoshiTryEat();       /* slot 18 -- int, not u32: it overrides
                                           dActor_c::OnYoshiTryEat and CW rejects a
                                           mismatched return type on an override */

    int Burn();
    int CanEnterDoor(const u8 door);
    int CanPause();
    int CanWarp();
    int DropActor();
    int FinishedAnim();
    int GetHealth();
    int GetHurtState();
    int GetTalkState();
    int HasFinishedTalking();
    int HasNoCap();
    int Heal(const int amt);
    /* Unnamed parameters: a named one advances @NNN in every daPly_c.h consumer. */
    int Hurt(const Vector3 &, const u32, const fx32, const u8, const u8, const u8);
    int IsAnim(const u32 a);
    int IsBeingShotOutOfCannon();
    int IsCollectingCap();
    int IsDiving();
    int IsEnteringLevel();
    int IsFrontSliding();
    int IsInAir();
    int IsInsideOfCannon();
    int IsOnShell();
    int IsOpeningDoorWithStar();
    /* Pointer identity against mState. bool, not int: the ROM normalises with
       a moveq #1 / movne #0 pair rather than returning a raw value. */
    int ChangeState(State &state);
    bool IsState(State &state);
    int IsStateEnteringLevel();
    int JumpIntoBooCage(Vector3 & v_);
    int LostGrabbedObject();
    int SetNoControlState(const u8 a_, const int b, const u8 c_);
    int Shock(const u32 j);
    /* The last two are u8, not u32: both functions read
       their stack-passed arguments with ldrb, and mwcc never fuses a
       narrowing cast into a narrower load. The symbols were imported ending
       jj and are corrected to hh in this commit. */
    int ShowMessage(fBase_c &a_, const u32 b, const Vector3 *v, const u8 d_, const u8 e_);
    int ShowMessage2(fBase_c &actor_, const u32 msg, const Vector3 *pos, const u8 d_, const u8 e_);
    int St_BackFlip_Init();
    int St_Balloon_Cleanup();
    int St_Balloon_Init();
    s32 St_Balloon_Main();
    int St_Bonk_Init();
    int St_Bonk_Main();
    int St_BowserEarthquake_Init();
    int St_BowserEarthquake_Main();
    int St_BurnFire_Init();
    int St_BurnFire_Main();
    int St_BurnLava_Init();
    int St_BurnLava_Main();
    int St_ButtSlide_Init();
    int St_ButtSlide_Main();
    int St_CameraZoom_Cleanup();
    int St_CameraZoom_Init();
    int St_CameraZoom_Main();
    int St_Cannon_Cleanup();
    int St_Cannon_Init();
    int St_Cannon_Main();
    int St_CeilingGrate_Init();
    int St_CeilingGrate_Main();
    /* Offered a collider by dCc_c's player-hit callback; grabs it and enters
       St_Climb. Returns 1 if it did. Coined name. */
    int StartClimb(dCc_c *);
    int St_Climb_Cleanup();
    int St_Climb_Init();
    int St_Climb_Main();
    int St_Crawl_Init();
    int St_Crawl_Main();
    int St_CrazedCrate_Cleanup();
    int St_CrazedCrate_Init();
    int St_CrazedCrate_Main();
    int St_Crouch_Init();
    int St_Crouch_Main();
    int St_DeadHit_Init();
    int St_DeadHit_Main();
    int St_DeadPit_Init();
    int St_DeadPit_Main();
    int St_DebugFly_Init();
    int St_DebugFly_Main();
    int St_Dive_Init();
    int St_DizzyStars_Cleanup();
    int St_DizzyStars_Init();
    int St_DizzyStars_Main();
    int St_Electrocute_Init();
    int St_Electrocute_Main();
    int St_EndingFly_Init();
    /* `int`, not `void`: the ROM body returns 1. */
    int St_EndingFly_Main();
    int St_Fall_Init();
    int St_Fall_Main();
    int St_Fly_Init();
    int St_Fly_Main();
    int St_GrabBowserTail_Cleanup();
    int St_GrabBowserTail_Init();
    int St_GrabBowserTail_Main();
    int St_Grabbed_Cleanup();
    int St_Grabbed_Init();
    int St_Grabbed_Main();
    int St_GroundPound_Cleanup();
    int St_GroundPound_Init();
    int St_GroundPound_Main();
    int St_HeadstandJump_Init();
    int St_Headstand_Init();
    int St_Headstand_Main();
    int St_HoldHeavy_Init();
    int St_HoldHeavy_Main();
    int St_HoldLight_Cleanup();
    int St_HoldLight_Init();
    int St_HoldLight_Main();
    int St_HurtWater_Init();
    int St_HurtWater_Main();
    int St_Hurt_Cleanup();
    int St_Hurt_Init();
    int St_Hurt_Main();
    /* `int`, not `void`: ChangeState TESTS a cleanup's result and a 0 vetoes the
       transition, so this return value is load-bearing. */
    int St_InYoshiMouth_Cleanup();
    int St_InYoshiMouth_Init();
    int St_InYoshiMouth_Main();
    int St_JumpQuicksand_Init();
    int St_JumpQuicksand_Main();
    int St_Jump_Init();
    int St_Jump_Main();
    int St_Land_Init();
    int St_Land_Main();
    /* `return 1` and nothing else: the Init of a state that only succeeds. */
    s32 St_Null_Cleanup();
    int St_Null_Init();
    s32 St_Null_Main();
    int St_LedgeGrab_Init();
    int St_LedgeGrab_Main();
    int St_LedgeHang_Cleanup();
    int St_LedgeHang_Init();
    int St_LedgeHang_Main();
    s32 St_LevelEnter_Cleanup();
    int St_LevelEnter_Init();
    int St_LevelEnter_Main();
    int St_LongJump_Init();
    int St_LongJump_Main();
    int St_MetalWaterGround_Init();
    int St_MetalWaterGround_Main();
    int St_MetalWaterWater_Init();
    int St_MetalWaterWater_Main();
    int St_NoControl_Cleanup();
    int St_NoControl_Init();
    int St_NoControl_Main();
    int St_OnWall_Init();
    int St_OnWall_Main();
    int St_OpeningWakeUp_Init();
    int St_OpeningWakeUp_Main();
    int St_Owl_Cleanup();
    int St_Owl_Init();
    int St_Owl_Main();
    int St_PunchKick_Init();
    int St_PunchKick_Main();
    int St_Respawn_Init();
    int St_Respawn_Main();
    int St_Shell_Cleanup();
    int St_Shell_Init();
    int St_Shell_Main();
    int St_SideFlip_Init();
    int St_SideFlip_Main();
    int St_SlideKickRecover_Init();
    int St_SlideKick_Init();
    int St_SlideKick_Main();
    int St_SlopeJump_Init();
    int St_SlopeJump_Main();
    int St_SmallLaunchUp_Init();
    int St_SmallLaunchUp_Main();
    int St_Spin_Cleanup();
    int St_Spin_Init();
    int St_Spin_Main();
    int St_Squish_Cleanup();
    int St_Squish_Init();
    int St_Squish_Main();
    int St_StomachSlide_Init();
    int St_StomachSlide_Main();
    int St_StuckInGround_Init();
    int St_StuckInGround_Main();
    int St_Swallow_Init();
    int St_Swallow_Main();
    int St_SweepKick_Init();
    int St_SweepKick_Main();
    int St_Swim_Cleanup();
    int St_Swim_Init();
    int St_Swim_Main();
    int St_SwingPlayer_Cleanup();
    int St_SwingPlayer_Init();
    int St_SwingPlayer_Main();
    int St_Talk_Cleanup();
    int St_Talk_Init();
    int St_Talk_Main();
    int St_Teleport_Init();
    int St_Teleport_Main();
    int St_Throw_Init();
    int St_Throw_Main();
    int St_Thrown_Cleanup();
    int St_Thrown_Init();
    int St_Thrown_Main();
    int St_TornadoSpin_Init();
    int St_TornadoSpin_Main();
    int St_TurnAround_Init();
    int St_TurnAround_Main();
    int St_WaitQuicksand_Init();
    int St_WaitQuicksand_Main();
    int St_Wait_Cleanup();
    int St_Wait_Init();
    int St_Wait_Main();
    int St_Walk_Init();
    int St_Walk_Main();
    int St_WallJump_Init();
    int St_WallJump_Main();
    int St_WallSlide_Init();
    int St_WallSlide_Main();
    int St_WaterJump_Init();
    int St_WindCarry_Init();
    int St_WindCarry_Main();
    int St_YoshiPower_Cleanup();
    int St_YoshiPower_Init();
    int St_YoshiPower_Main();
    int StartTalk(fBase_c &actor_, const bool b_);
    int TryEnterStarDoor(Vector3 &pos_, const s16 kind);
    int TryExitWhiteDoorWithStar();
    int TryGrab(dActor_c & actor_);
    int TryTalkToDoor(const u8 a);
    int TryTalkToKeyDoor();
    int ReleaseFromTalk(const u16 x);
    int CrushFromAbove(const u32 arg_);
    int IsInNoControlKind(const u8 h);
    int EndWatchEvent(const u8 a);
    int IsUnlockingKeyDoor();
    int GetCameraZoomState();
    u32 GetBodyModelID(u32 a, bool b_) const;
    void BlowAway(const s16 v);
    /* Unnamed parameters: a named one advances @NNN in every daPly_c.h consumer. */
    void Bounce(const fx32);
    void SpinBounce(const fx32);
    void EnterWhirlpool();
    int EnterTornado(dActor_c *);
    int EatenByBubba(dActor_c *);
    int EatenByYoshi(daPly_c *);
    int IsGroundPounding();
    dExtAnm2Model_c *GetBodyModel();
    void IncMegaKillCount();
    void InitBalloonMario();
    void InitFireYoshi();
    void InitMetalWario();
    void InitVanishLuigi();
    void InitWingFeathers(const bool b_);
    void OpenBigDoor();
    void PlayMammaMiaSound();
    void RegisterEggCoinCount(const u32 count, const bool b2, const bool b3);
    /* Unnamed parameters: a named one advances @NNN in every daPly_c.h consumer. */
    void SetAnim(const u32, const int, const fx32, const u16);
    void SetNewHatCharacter(const u32 p1, const u32 p2, const bool p3);
    void SetRealCharacter(const u32 chr_);
    void TurnOffToonShading(const u32 j);

    /* daPly_c commands of the Kuppa script.
       RunCommand dispatches a command record to one of fourteen of
       these through a table of pointers to members, all of one signature:
       the command's parameter bytes and its begin and end frame.
       ChangeAnimScript is the step change SetAnimScript makes.
       The parameters are left unnamed on purpose: each NAMED parameter here
       advances mwccarm's @NNN counter in every file that includes this
       header (measured: 33 of 258 consumers renumbered their @NNN locals),
       and unnamed they leave all 258 objects byte-identical. */
    int Despawn(u8 *, const int, const int);
    int SetWalkSpeed(u8 *, const int, const int);
    int TurnToAngle(u8 *, const int, const int);
    void ChangeAnimScript(const u32);
    int SetAnimScript(u8 *, const int, const int);
    int KnockAway(u8 *, const int, const int);
    int GiveWingsCommand(u8 *, const int, const int);
    int PressButtons(u8 *, const int, const int);
    int PlayBank3Sound(u8 *, const int, const int);
    int PlayBank0Sound(u8 *, const int, const int);
    int PlayVoice(u8 *, const int, const int);
    int FallAsleepCommand(u8 *, const int, const int);
    int SetActorFlagsCommand(u8 *, const int, const int);
    int WalkToPos(u8 *, const int, const int);
    int SetPoseFromRecord(u8 *, const int, const int);
    int RunCommand(u8 *, const int, const int);

    /* The two music layers documented at mPowerupMusic. The argument is the
       layer id being started or ended. Ending always clears the layer; with
       the other layer empty it stops the music outright, otherwise it switches
       to the other layer only if the id is the one playing and differs from
       it. Unnamed, like the declarations below, so daPly_c.h consumers keep
       their @NNN numbering. */
    void EndStateMusic(const u32);
    void StartStateMusic(const u32);
    void EndPowerupMusic(const u32);
    void StartPowerupMusic(const u32);
    /* daPly_c state helpers, verified against the ROM bodies; parameters stay unnamed so the 258 daPly_c.h consumers keep
       byte-identical objects (see the Kuppa note above). */
    void UpdateWalkAnim();
    int HideInYoshiMouth();
    int TryEnterBurnLavaState();
    int GetEggWobble(u8 *, u8 *);
    int IsInsideEgg();
    int CheckTongueHit();
    dActor_c *FindEatTarget();
    void ClearMouthObject();
    void ResetYoshiMouthAnim();
    int BlowOffCap();
    int DropStar();
    void UpdateDizzyStars();
    int ThrowHeldObj();
    void SetTongueAttackClsn();

    /* Non-virtual helpers that were free functions taking the player as `self`.
       Coined names; parameters stay unnamed because a named parameter in a
       class-scope declaration renumbers @NNN in every consumer TU. */
    void SplineGetWeights(fx32 *);
    void ClearClimbCollider();
    void LeaveShellRide();
    void StartPaddleEnd();
    void StartSwimAttackAnim();
    void StartPaddleStroke2();
    void StartPaddleStroke1();
    void PlayLandingEffects();
    int TongueWallProbe();
    void StartHurtFallAnim();
    int DropHeldObj();
    void UpdateScaleAnim();
    int TryEnterCannonState();
    int TryEnterBigFallLanding();
    void PlayCharacterSound();

    void EndAllPowerups();
    void ReleaseHeldAndMouthObjs(const int);
    void ClearHeldObjQueue();
    void EndMega();
    void EndMetal();
    void EndVanish();
    void InitMega();
    void UpdateCharacterChange();
    int IsChangingCap();
    void StartCapChange();
    int CountMashInputs();
    int GetHeadModelID(const int, const int);
    void UpdateYoshiTrail();
    void SetVertSpeedByCharFactor(const fx32);
    void UpdatePosWithSurfaceForces(dCc_c *);
    int LoopEndlessStairs();
    void SpawnMegaFootstep();
    void SpawnGroundDust();
    void PlaySlideSoundAndDust();
    void SpawnMegaLandingPuff();
    int ApplyCurrentFlow();
    int UpdateQuicksand();
    int ApplyFloorPathPush(const int);
    int GetFloorClass();
    void BeginSliding(const u32);
    int ShouldBeginSliding();
    int IsFacingDownhill();
    int ApplySlopeAccel();
    int SnapToSlideGround();
    int UpdateSliding(const int);
    int FloorIsSlippery();
    int CheckWaterEntry(const int);
    int CheckGroundEvents();

    void UpdateGroundSubSound();
    void UpdateToxicDamage();
    void ProbeSurfaces();
    /* Unnamed parameter on purpose; see the Kuppa note above. */
    void SetFloorSurfaceInfo(const dBgPi &);
    int IsWallAhead(const int, const int);
    int TryEnterOnWall(const int);
    int TryEnterWallSlide(const int);
    void StartWallBonk(const int);
    int TryWallBonk(const int);
    int CheckWallHit();
    int SnapToFloor();
    void UpdateMeshCollision(const int);
    void ArmQuicksandRunTimer();
    void ArmWaterRunTimer();
    void UpdateGroundCollision();
    void CheckWarpRequest();
    void PlayLandingSoundOnce();
    int AnimSplinePoll(int *);
    void AnimSplineInit();
    void SpawnJumboStarFlyParticles(const Vector3 *);
    void JumboStarCutsceneFlying();
    int JumboStarCutsceneTakingOff();
    void JumboStarCutsceneFalling();
    void AdvanceCutsceneStep();
    int StartOpeningWait();
    int UpdateEvent();
    void StartEvent(const u32);
    int TryStartLevelEntryEvent();
    int TurnTowardStateTarget();
    void SpawnStuckInGroundParticles();
    int CheckDeathBarrier();
    void CheckFellOutOfWorld();
    int Die(const int);
    int CastVerticalLine(const int, const int, int *);
    int TryEnterSquishState();
    int GetCeilingHeight(const int);
    int TrySnapToGround();
    int CheckSquishGround();
    int TryEnterTeleportState();
    void UpdateLevelEnterShowKey();

    void LaunchLevelEnter();
    void UpdateLevelEnterFlyIn();
    void FinishLevelEnter();
    void UpdateLevelEnterLanding();
    void UpdateLevelEnterFall();
    int TryLoadReturnedKeyModel();
    void StartLevelEntry(const int);
    int TryNoControlSplash();
    void StartNoControlCamera();
    u8 UpdateHeadTrackTarget();
    int UpdateFirstChange();
    int UpdateDoorReward();
    int UpdateUnlockKeyDoor();
    int UpdateWalkIntoStarDoor();
    int UpdateWaitBeforeWalk();
    int UpdateUnlockStarDoor();
    int UpdateEnterDoor();
    int UpdateMegaGrow();
    int UpdateBooCageFall();
    int UpdateBooCageShrink();
    int UpdateBooCageRise();
    int UpdateNoControlHeadTurn();
    int WaitNoControlMessage();

    int OpenNoControlMessage();
    int UpdateFirstCapEvent();
    int UpdateCollectEnd();
    int UpdateStarExit();
    int WaitForNoControlLanding();
    void FloatToWaterSurface();
    void StartWaitForBigDoor();
    void StartHeadTrackTarget();
    void StartWhiteDoorReward();
    void StartCharacterIntro();
    void StartPutOnCap();
    void StartUnlockStarDoor();
    void StartMegaGrow();
    void StartUnlockKeyDoor();
    void StartWaitBeforeWalk();
    void StartEnterStarDoor();
    void StartBooCageJump();
    void StartChangeCap();
    void StartEnterDoor();
    void StartWarp();
    void StartWatchEvent();
    void StartNoControlFacingCamera();
    void ClearNoControl();
    void FinishDoorSequence();
    int IsWaterBelowSurface();
    void PlayBalloonBounceSound();
    int ReleaseOwl();
    int GrabOwl(dActor_c *, Vector3 *);

    /* Helpers that were free functions taking the player as their first
       argument. A melonDS `this` sweep saw only the player in r0, and each
       body uses r0 as the player, except two that never read `this` (every
       caller passes the player and they sit among the daPly_c members).
       (ScaleByCharFactor was Player_ScaleByCharFactor.) Parameters unnamed (see the Kuppa note
       above). */
    int HasControl();
    void ApplyPendingHatCharacter();
    void ReleaseVsAnimFiles();
    void LoadVsAnimFiles();
    void SetSignAnim(const u32, const int, const fx32, const u16);
    void AdvanceAnims();
    int ScaleByStickMag(const int, const int);
    int ScaleGravityByCharFactor(const int);
    fx32 ScaleByCharFactor(const fx32);
    void AddClamped(int *, const int, const int);
    int GetSlopeDecel(const int);
    void SpawnCurrentFlowParticle(const Vector3_16f);
    int GetSlopeAngle(const int);
    void TiltToFloor(const int);
    int SnapToFloorAlongLine(Vector3 *, Vector3 *);
    int TryUnusedCancel();
    int ShowStarCountMessage();
    void DisableInteraction();
    int IsFallingOutOfLevel();
    void UpdateCameraMode();
    void TryEnterCameraZoomState();
    int TryEnterEndingFromZoom();
    void LookAtCamera();
    int PlayClimbStepSound();
    int PlayClimbSlideSound();
    void SpawnClimbSlideParticle();
    int PushApartClimbingPlayers();
    int TryFallOffClimb();
    void UpdateClimbTurn(const u16);
    void UpdateShellLean(const int);
    void SplitSpeedByPitch(const int, int *, int *);
    void StartSwimAttack();
    void UpdateSwimTilt();
    void UpdateSwimPitch();
    void UpdateSwimTurn();
    int TryEnterWaterJumpState();
    int UpdateSwimWaterSurface();
    void ClampSwimHeight();
    void SpawnWaterSurfaceEffect(const int);
    void SpawnWaterSplash();
    int GetWaterIdleVertSpeed();
    int IsHeadUnderwater();
    void UpdateWaterCamera();
    int UpdateSwimHealth();
    fx32 ScaleSwimSpeed(const fx32);
    int CheckCeilingHit();
    int GetCeilingGrateY();
    void UpdateCeilingGrateMove();
    void StopMoving();
    int HasLedgeWall();
    int CheckLedgeHangFall();
    int LineHitsActorCollider(Vector3 *, Vector3 *);
    int IsLedgeUnstable();
    int FindLedge(const int, const int);
    int TryGrabLedge();
    int TryGrabLedgeBehind();
    void DropFromLedge();
    int IsHangingFromLedge();
    int HasLowCeiling();
    int CheckCrouchJump();
    int TryCrouchAttack();
    void UpdateCarryWalkAnim(const u32);
    int HasSleepBubble();
    void FallAsleep();
    int CheckWaitCancels(const int);
    int CheckWakeUpInput();
    void UpdateSleepBubble();
    int UpdateWaitAnim();
    void TurnAround();
    int CheckGroundCancels(const int);
    int UpdateWalkingSpeed();
    void TiltBodyWalking(const int);
    void ClearBraking();
    void StartBraking();
    void UpdateRunDust();
    int UpdateGroundSpeed(const int, const int);
    int TryResumeMouthful();
    int AddToHeldObjQueue(dActor_c *);
    void SpawnEgg();
    int HasSwallowableMouthObj();
    int ReleaseMouthful();
    int TrySwallowPlayer(daPly_c *);
    int TakeIntoMouth(dActor_c *);
    void EndTongue(const int);
    void EndFire();
    void InitFire();
    void TryBecomeFireYoshi();
    int IsVulnerable();
    int TakePlayerAttack(daPly_c *, const u32);
    int IsOpenToAttackFrom(dActor_c *);
    int UpdatePlayerContact();
    void HandleAttackHit();
    int ClashAttacks(daPly_c *, daPly_c *);
    void UpdatePunchKickAttack(const int);
    void SpawnAttackHitEffect(Vector3 *);
    void PlayHurtVoice(const int);
    int TakeDamage(const int, const int);
    void CheckHurtLandFrame();
    void UpdateHurtKnockback();
    void ThrowSwungObj();
    int TryStartSwingPlayer();
    int DropHeldObject();
    int ReleaseHeldActor();
    int StartHolding(dActor_c *);
    void StartScaleAnim(const u8);
    void SetStomachSlideAttackClsn();
    void SetSlideKickAttackClsn();
    void SetSweepKickAttackClsn();
    void SetGroundPoundAttackClsn();
    void SetKickAttackClsn();
    void SetSecondPunchAttackClsn();
    void SetFirstPunchAttackClsn();
    void SetPunchAttackClsn();
    void SetAttackClsn(const Vector3 *, const fx32, const fx32, const u32, const u32);
    void UpdateSlideSteering();
    void TiltBodyButtSlide();
    int DeflectSlideOffWall();
    void StartPunchKickStep();
    int TryEnterDizzyStarsState();
    void FallOffClimb();
    void KnockOffClimbingPlayers();
    int BeginAttack();
    void UpdateBalloonWobble(s16 *, s16 *);
    void EndBalloon();
    int TryEnterWindCarry();
    void EndWings();
    int IsFlying();
    void SpawnLandingRunDust();
    int GetLandingAnim();
    int TryEnterCrazedCrateState(dActor_c *);
    void BounceOnCrazedCrate(const int);
    void UpdateYoshiFlutter();
    void PlayJumpSound(const int);
    int CheckAirCancels();
    void UpdateAirMovement(const int, const int);
    void ApplyQuicksandToJump();
    int TryQuicksandJump();
    int TryMegaJump();
    int TrySteepJump();
    int CheckFallDamage();
    void ShakeCameraOnWarioLanding();
    int WasState(void *);
    int UpdateGrabbedPose();
    void GetShadowSize(int *, int *);
    void UpdatePlayerMatrices();
    void UpdateBoneMatrices();
    int UpdateCarryHandPose();
    void PrepareDraw();
    void LoadModelsAndAnims();
    void LoadCharacterVoices();
    void InitBodyClsn();
    void UpdateBoneRotations();
    void ResetHeadAndSpineRot();

    void UpdateAnimScript();
    int IsSignAnim(unsigned int);
    void StartEndingFly();
    void StartWalk();
    void StartOpeningWakeUp();
    int SetTalkLookTarget(Vector3 *);
    int HitByBowserLanding(unsigned char);
    int IsStateNoControl();
    int TryStartCharacterIntro();
    int StartShellRide(daShl_c *);
    void UpdateMegaWaterSurfaceEffect();
    int StartSwimCarry();
    int IsHangingFromCeiling();
    void PlayYoshiWakeUpEffect();
    int TurnIntoYoshiEgg();
    int BeSpitOut();
    int IsHiddenInYoshiMouth();
    int TryGrabbedByWario(daPly_c *, int);
    void MarkHitLevelObject();
    int BounceOffPlayer();
    void BeThrown(int, int, short);
    int GrabbedBy(dActor_c *);
    int KnockBack(int, int, int);
    void SetFireBreathAttackClsn();
    int IsTornadoSpinning();
    int GetOwlGripState();
    void UpdateFlyMotion();
    int IsSpinning();
    void PlayLandVoice();
};

/* Hold both claims with the compiler rather than a comment. State's 0x18 is
   the load-bearing one: it is three pointers-to-member at 8 bytes each, and
   if this toolchain represented a pmf any other way the offsets above --
   +0x00, +0x08, +0x10, read straight off ChangeState and Behavior -- would
   not line up and this would refuse to compile. */
typedef char Player_size_must_be_0x768[sizeof(struct daPly_c) == 0x768 ? 1 : -1];
typedef char Player_Models_size_must_be_0x1d0[sizeof(daPly_c::Models) == 0x1d0 ? 1 : -1];
typedef char Player_State_size_must_be_0x18[sizeof(daPly_c::State) == 0x18 ? 1 : -1];

/* Offsets seen through this-pointer but far outside the object (sizeof(daPly_c)
 * is 0x768). These are NOT daPly_c fields and must not be typed as such.
 *
 *   0x4eb0, 0x4eb4, 0x4ee5  -- FIXED. St_WallJump_Init and St_Null_Init had
 *     been attached to ov006 code at the same addresses (ov002 and ov006
 *     overlap); both now name their ov002 bodies, reached from the State
 *     pointer-to-member constants. See notes/overlay-ambiguous-references.md.
 *
 *   0x62ad, 0x62af  -- still unexplained; source not yet traced. Needs semantic
 *     review before they can be typed.
 */


/* Actor-table factory. C linkage keeps the bare `daPly_c_classInit` symbol
   that the PLAYER registry profile refers to. */
extern "C" daPly_c *daPly_c_classInit();

#endif
