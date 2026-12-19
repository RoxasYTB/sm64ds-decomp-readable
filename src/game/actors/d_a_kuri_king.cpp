//cpp
/* Goomboss (KURI_KING). Members are named from their bodies and callers.
 * All but six take the object as arg0 and touch only daKuriKing_c state, so
 * they are declared as ordinary out-of-line members here; member form is
 * byte-identical.
 *
 * State machine (sKuriKingStateTable): ChangeState sets mState and
 * runs the entry's first handler (enter); Behavior runs the second (tick)
 * every frame for the main boss (not param1 0x1111) through
 * UpdateState. The roles below are read off the
 * tick bodies.
 *   0  intro cutscene and first talk           UpdateIntroTalk
 *   1  wait for the talk to close, boss music  UpdateIntroTalkEnd
 *   2  summon a wave of Goombas                Enter/UpdateSummonGoombas
 *   3  walk the arena ring                     Enter/UpdateWalk
 *   4  player close behind: clip 5, then 3/2   UpdatePlayerBehind
 *   5  knocked back by a hit (mSizeIndex--)    Enter/UpdateKnockback
 *   6  shrink one size step                    Enter/UpdateScaleChange
 *   7  defeat: talk, vanish wave and shrink,   Enter/UpdateDefeat
 *      burst, then spawns actor 0x11a (key)
 *   8  hit by a Mega player, slides to a stop  UpdateMegaKnockback
 * States 0, 1 and 4 enter through empty free stubs; state 8's enter is the
 * empty member EnterMegaKnockback.
 *
 * The compiler-numbered statics (the PMF descriptors and the static
 * initializer's registration nodes) are pinned by name in the TU manifest.
 * mwcc's counter for them advances on every named variable and named
 * parameter before them (prototypes included) and on some compiler
 * temporaries, so an edit here must keep that count unchanged or re-pin the
 * manifest's defined_symbol_renames.
 *
 * deslop leftovers:
 * - GoombaSpawnPos and KuriKing_GetBoneWorldPos take the object as arg1 (out
 *   param in arg0), and KuriKing_EnterPlayerBehind/IntroTalkEnd/IntroTalk are (void)
 *   stubs whose data records don't carry `this`. Those five stay free.
 * - State dispatch stays a pointer-to-member on a non-virtual stand-in:
 *   daKuriKing_c has virtuals, so its own member pointers are wider than the
 *   8-byte records the sinit copies in.
 */

/* Runtime asset handles resolved through the overlay 0 file table. */
enum daKuriKing_c_AssetId {
    ASSET_KURIKING_ANGER_BCA = 0x038f,
    ASSET_KURIKING_ANGER_BTP = 0x0390,
    ASSET_KURIKING_DAMAGE_B_BCA = 0x0391,
    ASSET_KURIKING_DAMAGE_F_BCA = 0x0392,
    ASSET_KURIKING_DOWN_BCA = 0x0393,
    ASSET_KURIKING_DOWN_START_BCA = 0x0394,
    ASSET_KURIKING_MODEL_BMD = 0x0395,
    ASSET_KURIKING_SERCH_WAIT_BCA = 0x0396,
    ASSET_KURIKING_SPAWN_BCA = 0x0397,
    ASSET_KURIKING_TURN_BCA = 0x0398,
    ASSET_KURIKING_WAIT_BCA = 0x0399,
    ASSET_KURIKING_WALK_BCA = 0x039a,
    ASSET_KURIKING_WALK_END_BCA = 0x039b,
    ASSET_KURIKING_WALK_START_BCA = 0x039c
};

#include "common.h"
#include "daKuriKing_c.h"
#include "types.h"
#include "SharedFilePtr.h"
#include "SpawnInfo.h"
#include "dExtAnmMaterial_c.h"
#include "dExtAnmTexPat_c.h"
#include "dBgCh_Gnd.h"
#include "daPly_c.h"
#include "daKrb_c.h"
#include "dCamera_c.h"
#include "Message.h"
#include "nitro/fx/fx.h"
#include "cstd.h"
#include "Particle__System.h"
#include "ParticleIds.h"
#include "LevelRng.h"
#include "nitro/fx/fx_cp.h"
#include "nitro/fx/fx_trig.h"
#include "math/MtxStack.h"
#include "math/CalcLib.h"
#include "sound_data.h"
#include "player_talk_ids.h"

#define KURI_KING_NO_FLOOR_Y 0x80000000 /* clsnY of a floor probe that found no floor */

/* Message ids, named after the function that shows each; a _BASE id is added to the player's param1. */
#define KURI_KING_MSG_UPDATE_DEFEAT_BASE 0xd7
#define KURI_KING_MSG_UPDATE_INTRO_TALK_BASE 0xd3

/* Timer lengths and thresholds, named after the function and the timer member they belong to. */
#define KURI_KING_SPAWN_VANISH_COPY_TIMER_FRAMES 2
#define KURI_KING_UPDATE_SUMMON_GOOMBAS_TIMER_FRAMES 2
#define KURI_KING_BEHAVIOR_VANISH_TIMER_FRAMES_LIMIT 96

#define KURI_KING_NUM_MINION_ANIMS 7     /* sKurikingMinionAnimationFiles entries */
#define KURI_KING_NUM_ANIMS 12           /* sKurikingAnimationFiles entries */
#define KURI_KING_NUM_FEET 3             /* mShadowModels and mCylClsnPos entries, one per foot */
#define KURI_KING_NUM_COLLIDERS 4        /* mdCc_cs entries */
#define KURI_KING_INITIAL_SIZE_INDEX 3   /* mSizeIndex at spawn, the largest size */
#define KURI_KING_COPY_LIFETIME_FRAMES 48 /* mTimer of a vanish copy launched by LaunchVanishCopies */
#define KURI_KING_COPY_SPEED_RAND_MASK 0xf /* random 0..15 added to the copy's horizontal speed */
#define KURI_KING_COPY_LAUNCH_RAND_MASK 0x1f /* random 0..31 added to the copy's upward speed */
#define KURI_KING_COPY_SPIN_RAND_MASK 0x1000 /* a random half-turn bit added to the copy's yaw */
#define KURI_KING_TALK_CAMERA_FLAG_3 2 /* ShowMessage's camera argument: the player calls the camera's SetFlag_3 */
#define KURI_KING_TALK_AFTER_HELD 1 /* ShowMessage's after-talk argument: the player stays held by the actor */
#define KURI_KING_COPY_POOF_TIMER_FRAMES 2 /* mTimer after a copy has been poofed away */
#define KURI_KING_DEFEAT_WAIT_FRAMES 15 /* mTimer before the defeat sequence moves on to the key */
#define KURI_KING_KEY_SPAWN_PARAM 2 /* spawnParam of the ACTOR_OBJ_KEY he drops */
#define KURI_KING_NUM_SCALE_STEPS 3 /* mScaleSteps: frames over which a size change is blended */
#define KURI_KING_MAX_SCALE_TEXTURE_FRAME 2 /* largest texture frame of a size change */
#define KURI_KING_MAX_SIZE_INDEX 5 /* mSizeIndex is clamped to this after a knockback */
#define KURI_KING_WALK_DIV 0xa /* ApproachAngle divisor for his walk speed */
#define KURI_KING_WALK_STOP_DIV 0x1e /* ApproachAngle divisor of the walk speed when it slows down at the end of a state */
#define KURI_KING_WALK_STEP 0x20 /* ApproachAngle maximum step of the walk speed, angle units */
#define KURI_KING_SCALE_DIV 0x78 /* ApproachAsymptoticMinStep divisor of the size change */
#define KURI_KING_SCALE_STEP 0x20 /* ApproachAsymptoticMinStep last argument of the size change */
#define KURI_KING_SLOTS_SMALL 3 /* Goombas per row in the small sizes; also how often the summon animation restarts */
#define KURI_KING_SLOTS_MEDIUM 5 /* the same at size index 1 */
#define KURI_KING_MEDIUM_SIZE_INDEX 1 /* the size at which the Goomba ring has 5 slots */
#define KURI_KING_RING_SLOTS 3 /* Goombas per row; the ring position is n / 3 and n % 3 */
#define KURI_KING_SIZE_LARGEST 3 /* mSizeIndex with the widest ring (1350 units) */
#define KURI_KING_SIZE_BIG 2 /* mSizeIndex values from here up use the big-size paths */
#define KURI_KING_CRUSH_ARG 2 /* argument of CrushFromAbove for his stomp */
#define KURI_KING_HURT_FRAMES 16 /* mHurtTimer after a body hit */
#define KURI_KING_WALK_TO_ARC 0x646 /* mWalkSpeed times this / 4096 is the Goombas' arc speed */
#define KURI_KING_FACE_TURN_DIV 0xa /* ApproachAngle divisor of his facing */
#define KURI_KING_FACE_TURN_MIN_STEP 0x10 /* minimum step of that turn, angle units */
#define KURI_KING_SPAWN_SOUND_FRAME 8 /* spawn animation frame that plays the generate sound */
#define KURI_KING_COPY_DONE_SUBSTATE 3 /* a launched vanish copy is poofed once its mSubState reaches this */

/* Full music volume (of 127), SOUND_VOLUME_MAX in Sound.h. */
#define KURI_KING_MUSIC_VOLUME_MAX 0x7f

/* Positions are shifted right by this to build a model or shadow matrix translation. */
#define KURI_KING_POS_SHIFT 3

/* Collider masks: hit flags this actor reacts to / tests for (see DCC_* in dCc_c.h). */
#define KURI_KING_VULN_FLAGS (DCC_GROUND_POUND | DCC_PUNCH | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK | DCC_DIVE | DCC_EGG | DCC_EXPLOSION | 0x20800)
#define KURI_KING_HIT_MASK (DCC_EGG | 0x20000)

/* Opacity (0..31) of the drop shadow. */
#define KURI_KING_SHADOW_ALPHA 15

#define KURI_KING_COPY_MIN_SPEED FX32_CONST(22)  /* horizontal speed a launched vanish copy gets, plus a random 0 to 15/4096 */
#define KURI_KING_COPY_MIN_LAUNCH FX32_CONST(96) /* upward speed of a launched vanish copy, plus a random 0 to 31/4096 */
#define KURI_KING_OUTER_RING_LAST 6    /* mSpawnedCount of the last Goomba of the outer ring of 7 */
#define KURI_KING_MIDDLE_RING_FIRST 7
#define KURI_KING_MIDDLE_RING_LAST 0xb /* the middle ring holds 5 */
#define KURI_KING_INNER_RING_FIRST 0xc
#define KURI_KING_INNER_RING_LAST 0xe  /* the inner ring holds 3 */
#define KURI_KING_OUTER_RING_STEP 0x2492  /* angle between Goombas of the outer ring: 1/7 turn */
#define KURI_KING_MIDDLE_RING_STEP 0x3333 /* 1/5 turn */
#define KURI_KING_INNER_RING_STEP 0x5555  /* 1/3 turn */
#define KURI_KING_MUSIC_FADE FX32_CONST(21.4) /* ChangeMusicVolume's fade argument */
#define KURI_KING_FACE_ANGLE_OFFSET 0x4500 /* mDirection times this, plus mWalkAngle, is the angle he faces */
#define KURI_KING_SCALE_OVERSHOOT 0x11e    /* extra scale the squash-and-stretch swings over the target */
#define KURI_KING_SCALE_PHASE_STEP 0x1230  /* angle units per frame of the squash-and-stretch phase */
#define KURI_KING_GOOMBA_ARC_PER_SCALE 0x350 /* angle offset of the Goomba ring per unit of mScale */
#define KURI_KING_GOOMBA_ARC_BASE_LARGE 0x500
#define KURI_KING_GOOMBA_ARC_BASE_SMALL 0x250
#define KURI_KING_GOOMBA_ARC_STEP 0x600
#define KURI_KING_ARENA_RADIUS FX32_CONST(1350) /* distance from the arena center at which he walks */
#define KURI_KING_GOOMBA_RING_SPACING 100       /* units added per Goomba around the ring */
#define KURI_KING_GOOMBA_RING_BASE FX32_CONST(1250)
#define KURI_KING_MEGA_KNOCKBACK_SPEED 0xc8
#define KURI_KING_KNOCKBACK_SPEED 0x190
#define KURI_KING_HURT_COOLDOWN_FRAMES 30 /* mHurtTimer after crushing the player */
#define KURI_KING_NUM_KEY_MODELS 2        /* LoadKeyModels / UnloadKeyModels count */
#define KURI_KING_CLSN_UNITS_PER_SCALE 10 /* collider radius and height, units per unit of mScale */

/* daKuriKing_c::mSubState in the defeat state. */
#define DEFEAT_STEP_MESSAGE 0
#define DEFEAT_STEP_CLEAR_GOOMBAS 1
#define DEFEAT_STEP_SPAWN_COPIES 2
#define DEFEAT_STEP_WAIT_TALK_END 3
#define DEFEAT_STEP_SPAWN_KEY 4

/* daKuriKing_c::mSubState in the scale change. */
#define GROW_STEP_TURN 0
#define GROW_STEP_GROW 1

/* param1 of the vanishing copies SpawnVanishCopy spawns (BehaviorVanish runs them). */
#define KURI_KING_VANISH_PARAM 0x1111

/* daKuriKing_c::mState, the index into sKuriKingStateTable that ChangeState takes. */
#define STATE_INTRO_TALK 0
#define STATE_INTRO_TALK_END 1
#define STATE_SUMMON_GOOMBAS 2
#define STATE_WALK 3
#define STATE_PLAYER_BEHIND 4
#define STATE_KNOCKBACK 5
#define STATE_SCALE_CHANGE 6
#define STATE_DEFEAT 7
#define STATE_MEGA_KNOCKBACK 8

/* Indices into sKuriKingAnims, the clips PlayAnim and IsAnimPlaying take. */
#define ANIM_ANGER 0
#define ANIM_DAMAGE_B 1
#define ANIM_DAMAGE_F 2
#define ANIM_DOWN_START 3
#define ANIM_DOWN 4
#define ANIM_SEARCH_WAIT 5
#define ANIM_TURN 6
#define ANIM_WAIT 7
#define ANIM_WALK 8
#define ANIM_WALK_END 9
#define ANIM_WALK_START 10
#define ANIM_SPAWN 11
#define ANIM_WAIT_ONCE 12

/* dActor_c::mFlags bits, after the bit table in include/dActor_c.h. */
#define MFLAG_OFF_SCREEN 0x8
#define MFLAG_YOSHI_MOUTH_B 0x40000


/* Actor ids, from symbols/actor_debug_names.tsv. */
#define ACTOR_PLAYER 191
#define ACTOR_KURIKING_VANISH 199
#define ACTOR_KURIBO 200
#define ACTOR_SCALEUP_KINOKO 277
#define ACTOR_OBJ_KEY 282

typedef void (daKuriKing_c::*KuriKingStateFn)();

/* Three state slots target free (void) stubs, not members, so those
 * descriptors are function-pointer/PMF pairs. The first word carries the
 * code relocation; the second is zero, like every other descriptor. */
union KuriKingFreeState {
    void (*fn)();
    KuriKingStateFn pmf;
};

extern dCamera_c *gCamera;
void PlayBank3SoundAtPosition(u32 a, const Vector3 *b);

/* local extern: include/Sound.h does not declare the layer-3 pair yet. */
namespace Sound {
void StopLoadedMusic_Layer3();
void LoadAndSetMusic_Layer3(unsigned int musicId);
}
extern "C" void Sound_SetRange0();
namespace Sound {
void ChangeMusicVolume(u32 a, int f);
}
extern unsigned short sMaterialFrames[];
extern "C" int __aeabi_idiv(int a, int b);
extern "C" int AngleDiff(int a, int b);
extern "C" int ApproachAsymptoticMinStep(int* p, int a, int b, int d, int e);
extern unsigned short sMaxWalkSpeedBySize[];
extern const int sQuakeBySize[4] = {0, 0x320000, 0x258000, 0x190000};
extern const int sWalkAnimDivisorBySize[4] = {0, 0, 0x70000, 0};
extern float sScaleBySize[];
extern union Matrix4x3 gScratchMtx;
struct KuriKingBoneIdx {
    int v[3];
};
KuriKingBoneIdx sCylinderBones = {{1, 8, 10}};

/* Body scales, largest first, in the order the defeat sequence walks them. */
float sScaleBySize[4] = {12288.0f, 9557.0f, 6826.0f, 4096.0f};


static inline int IsInYoshiMouth(dActor_c *actor) {
    return (actor->mFlags & MFLAG_YOSHI_MOUTH_B) != 0;
}

static inline int IsOffScreen(dActor_c *actor) {
    return (actor->mFlags & MFLAG_OFF_SCREEN) != 0;
}

static inline int IsPlayerActor(dActor_c *actor) {
    return actor->actorID == ACTOR_PLAYER;
}

static inline int IsActorID(dActor_c *actor, int id) {
    return actor->actorID == id;
}
void UnloadKeyModels(int i);
void LoadKeyModels(int idx);
/* Goomboss resources held by the level overlay this actor bank loads with
   (ov053, the Goomboss arena); ov074's image has no copy, so they bind there. */
extern BMA_File gKurikingMaterialAnimationFile;
extern BTA_File gKurikingWalkTexSrtAnimation;
extern BTA_File gKurikingAngerTexSrtAnimation;
extern BTA_File gKurikingDamageTexSrtAnimation;
extern BTA_File gKurikingUnplayedTexSrtAnimation;
extern BTA_File gKurikingDownTexSrtAnimation;
extern BTA_File gKurikingDownStartTexSrtAnimation;
extern BTA_File gKurikingSerchWaitTexSrtAnimation;
/* The seven texture-SRT animations InitResources prepares on the king's model. */
BTA_File *sKurikingTexSrtAnimations[7] = {
    &gKurikingAngerTexSrtAnimation, &gKurikingDamageTexSrtAnimation, &gKurikingUnplayedTexSrtAnimation, &gKurikingDownTexSrtAnimation,
    &gKurikingDownStartTexSrtAnimation, &gKurikingSerchWaitTexSrtAnimation, &gKurikingWalkTexSrtAnimation,
};
extern "C" int CLPS_IsToxic(int *p);
extern "C" unsigned int Sound_PlayBank3_2D(unsigned int a);
u8 sGoombasToSummonBySize[4] = {16, 9, 6, 3};
extern ModelFile gScaleUpKinokoModelFile;
extern ModelFile gKuriboModelModelFile;
extern BMA_File sKuriboTumbleMaterialAnimation;
extern AnimFile gKuriboWaitAnimationFile;
extern ModelFile gKurikingModelModelFile;
extern TexSeqFile gKurikingAngerTextureSequenceFile;
extern AnimFile gKurikingWaitAnimationFile;
extern AnimFile gKurikingAngerAnimationFile;
extern AnimFile gKurikingDamageBAnimationFile;
extern AnimFile gKurikingDamageFAnimationFile;
extern AnimFile gKurikingDownStartAnimationFile;
extern AnimFile gKurikingDownAnimationFile;
extern AnimFile gKurikingSerchWaitAnimationFile;
extern AnimFile gKurikingTurnAnimationFile;
extern AnimFile gKurikingWalkAnimationFile;
extern AnimFile gKurikingWalkEndAnimationFile;
extern AnimFile gKurikingWalkStartAnimationFile;
extern AnimFile gKurikingSpawnAnimationFile;
extern SharedFilePtr *const sKurikingMinionAnimationFiles[7];
extern SharedFilePtr *const sKurikingAnimationFiles[12];

/* Intra-TU forward decls: calls run both ways across the file. */
void KuriKing_GetBoneWorldPos(Vector3 *, daKuriKing_c *, int);
void KuriKing_EnterIntroTalk(void);
void KuriKing_EnterIntroTalkEnd(void);
void KuriKing_EnterPlayerBehind(void);

/* sKuriKingStateTable is copied as 8-byte records (__sinit_ov074). daKuriKing_c
 * has virtuals, so a daKuriKing_c::* is wider than that; the call stays on this
 * stand-in. The word it reads is mState. */
struct KuriKingPmf;
typedef void (KuriKingPmf::*KuriKingPMF)();
struct KuriKingPmfEntry { KuriKingPMF pmf[2]; };

extern KuriKingFreeState sPlayerBehindEnter;
extern KuriKingFreeState sIntroTalkEnter;
extern KuriKingFreeState sIntroTalkEndEnter;

/* The state table this TU's static initializer fills. Nine entries of two
 * PMFs, copied in slot order. The constructor is defined inline so it
 * expands directly into the initializer, like the descriptors it
 * materializes; an out-of-line copy leaves a call the ROM does not have.
 * Fifteen slots target daKuriKing_c members (named inline, the compiler
 * materializes those as temporaries); three target free stubs and stay
 * named below. */
struct KuriKingStateTable {
    KuriKingPmfEntry entries[9];
    u8 tailFill[0x18];

    KuriKingStateTable()
    {
        entries[STATE_INTRO_TALK].pmf[0] = reinterpret_cast<KuriKingPMF>(sIntroTalkEnter.pmf);
        entries[STATE_INTRO_TALK].pmf[1] = reinterpret_cast<KuriKingPMF>(&daKuriKing_c::UpdateIntroTalk);
        entries[STATE_INTRO_TALK_END].pmf[0] = reinterpret_cast<KuriKingPMF>(sIntroTalkEndEnter.pmf);
        entries[STATE_INTRO_TALK_END].pmf[1] = reinterpret_cast<KuriKingPMF>(&daKuriKing_c::UpdateIntroTalkEnd);
        entries[STATE_SUMMON_GOOMBAS].pmf[0] = reinterpret_cast<KuriKingPMF>(&daKuriKing_c::EnterSummonGoombas);
        entries[STATE_SUMMON_GOOMBAS].pmf[1] = reinterpret_cast<KuriKingPMF>(&daKuriKing_c::UpdateSummonGoombas);
        entries[STATE_WALK].pmf[0] = reinterpret_cast<KuriKingPMF>(&daKuriKing_c::EnterWalk);
        entries[STATE_WALK].pmf[1] = reinterpret_cast<KuriKingPMF>(&daKuriKing_c::UpdateWalk);
        entries[STATE_PLAYER_BEHIND].pmf[0] = reinterpret_cast<KuriKingPMF>(sPlayerBehindEnter.pmf);
        entries[STATE_PLAYER_BEHIND].pmf[1] = reinterpret_cast<KuriKingPMF>(&daKuriKing_c::UpdatePlayerBehind);
        entries[STATE_KNOCKBACK].pmf[0] = reinterpret_cast<KuriKingPMF>(&daKuriKing_c::EnterKnockback);
        entries[STATE_KNOCKBACK].pmf[1] = reinterpret_cast<KuriKingPMF>(&daKuriKing_c::UpdateKnockback);
        entries[STATE_SCALE_CHANGE].pmf[0] = reinterpret_cast<KuriKingPMF>(&daKuriKing_c::EnterScaleChange);
        entries[STATE_SCALE_CHANGE].pmf[1] = reinterpret_cast<KuriKingPMF>(&daKuriKing_c::UpdateScaleChange);
        entries[STATE_DEFEAT].pmf[0] = reinterpret_cast<KuriKingPMF>(&daKuriKing_c::EnterDefeat);
        entries[STATE_DEFEAT].pmf[1] = reinterpret_cast<KuriKingPMF>(&daKuriKing_c::UpdateDefeat);
        entries[STATE_MEGA_KNOCKBACK].pmf[0] = reinterpret_cast<KuriKingPMF>(&daKuriKing_c::EnterMegaKnockback);
        entries[STATE_MEGA_KNOCKBACK].pmf[1] = reinterpret_cast<KuriKingPMF>(&daKuriKing_c::UpdateMegaKnockback);
    }
};

extern KuriKingStateTable sKuriKingStateTable;
struct KuriKingPmf { char pad[0x5cc]; s32 mState; };

#pragma defer_codegen off

daKuriKing_c::~daKuriKing_c() {}

void daKuriKing_c::SetDefeatTalkCamera() {
    struct Vector3 look, pos, in, out;
    dCamera_c* cam;
    cam = gCamera;
    cam->SetFlag_3();
    in.x = 0; in.y = 0; in.z = 0;
    out.x = 0; out.y = 0; out.z = 0;
    look.x = this->mPos.x;
    look.y = this->mPos.y;
    look.z = this->mPos.z;
    pos.x = this->mPos.x;
    pos.y = this->mPos.y;
    pos.z = this->mPos.z;
    look.y += FX32_CONST(416);
    in.z = FX32_CONST(1436);
    Matrix4x3_FromRotationY(&gScratchMtx, this->mAngle.y);
    MTX_MultVec43(&in, &gScratchMtx, &out);
    pos.x = pos.x + out.x;
    pos.y = pos.y + FX32_CONST(768);
    pos.z = pos.z + out.z;
    cam->SetLookAt(look);
    cam->SetPos(pos);
}

void daKuriKing_c::LaunchVanishCopies() {
    daKuriKing_c *a = (daKuriKing_c *)dActor_c::FindWithActorID(ACTOR_KURIKING_VANISH, 0);
    if (a == 0) return;
    do {
        if (a != this) {
            daKuriKing_c *t = a;
            t->mVertAccel = -FX32_CONST(10);
            int rv = (unsigned int)RandomIntInternal(&gActorRng.value) >> 8;
            t->mTimer = KURI_KING_COPY_LIFETIME_FRAMES;
            t->mHorzSpeed = ((rv & KURI_KING_COPY_SPEED_RAND_MASK) << 0xc) + KURI_KING_COPY_MIN_SPEED;
            t->mSpeed.x = 0;
            t->mSpeed.y = ((rv & KURI_KING_COPY_LAUNCH_RAND_MASK) << 0xc) + KURI_KING_COPY_MIN_LAUNCH;
            t->mSpeed.z = 0;
            Vector3_16 pos = t->mPrevAngle;
            rv &= KURI_KING_COPY_SPIN_RAND_MASK;
            pos.y = (short)(pos.y + rv);
            short x = pos.x + 0;
            t->mPrevAngle.x = x;
            short y = pos.y + 0;
            t->mPrevAngle.y = y;
            short z = pos.z + 0;
            t->mPrevAngle.z = z;
            t->mAngle.x = x;
            t->mAngle.y = y;
            t->mAngle.z = z;
            t->mLaunched = 1;
        }
        a = (daKuriKing_c *)dActor_c::FindWithActorID(ACTOR_KURIKING_VANISH, a);
    } while (a != 0);
}

void daKuriKing_c::SetOtherCopiesShouldRender(u8 value) {
    daKuriKing_c *other = (daKuriKing_c *)dActor_c::FindWithActorID(ACTOR_KURIKING_VANISH, 0);
    while (other) {
        if (other != this)
            other->mShouldRender = value;
        other = (daKuriKing_c *)dActor_c::FindWithActorID(ACTOR_KURIKING_VANISH, other);
    }
}

/* Release one KURIKING_VANISH copy (actor 0xc7, param 0x1111, drawn with the
   ov084 Goomba model) on a timer during the defeat (state 7, substate 2 of
   daKuriKing_c::UpdateDefeat), and report whether the whole wave has been released.  This is
   not state 2's Goomba wave (daKuriKing_c::UpdateSummonGoombas, actor 0xc8).  The wave is built in
   three tiers: the first seven copies ring the base, the next five sit higher
   on a narrower ring, the next three higher and narrower still, and the
   sixteenth onward spawns dead centre, highest of all.  The spawn count needed is a table lookup on mSizeIndex, with one
   extra on size 1 unless the closest player's param1 reads 3. */
int daKuriKing_c::SpawnVanishCopy() {
    struct Vector3 spawnPos, basePos;
    struct Vector3_16 spawnAngle;
    int radius;
    int spawnTarget;
    daPly_c *player;
    spawnPos.x=0; spawnPos.y=0; spawnPos.z=0;
    spawnAngle.x=0; spawnAngle.y=0; spawnAngle.z=0;
    spawnPos.x = this->mPos.x;
    spawnPos.y = this->mPos.y;
    spawnPos.z = this->mPos.z;
    spawnPos.y+=FX32_CONST(228);
    basePos.x=spawnPos.x;
    basePos.y=spawnPos.y;
    basePos.z=spawnPos.z;
    spawnAngle.y = this->mAngle.y;
    if(DecIfAbove0_Short(&this->mTimer)==0){
        u8 spawned=this->mSpawnedCount;
        if(spawned<=KURI_KING_OUTER_RING_LAST){
            spawnAngle.y=(short)(spawned*KURI_KING_OUTER_RING_STEP+spawnAngle.y);
            radius=FX32_CONST(396);
        } else if(spawned<=KURI_KING_MIDDLE_RING_LAST){
            spawnPos.y+=FX32_CONST(196);
            spawnAngle.y=(short)((this->mSpawnedCount-KURI_KING_MIDDLE_RING_FIRST)*KURI_KING_MIDDLE_RING_STEP+spawnAngle.y);
            radius=FX32_CONST(264);
        } else if(spawned>KURI_KING_INNER_RING_LAST){
            spawnPos.y+=FX32_CONST(588);
            radius=0;
        } else {
            spawnPos.y+=FX32_CONST(392);
            spawnAngle.y=(short)((this->mSpawnedCount-KURI_KING_INNER_RING_FIRST)*KURI_KING_INNER_RING_STEP+spawnAngle.y);
            radius=FX32_CONST(132);
        }
        spawnPos.x += FX_MUL(radius, FX_SinIdx((u16)spawnAngle.y >> 4));
        spawnPos.z += FX_MUL(radius, FX_CosIdx((u16)spawnAngle.y >> 4));
        spawnAngle.x=Vec3_VertAngle(&basePos, &spawnPos);
        dActor_c::Spawn(ACTOR_KURIKING_VANISH, KURI_KING_VANISH_PARAM, spawnPos, &spawnAngle, this->mAreaId, -1);
        this->mSpawnedCount += 1;
        this->mTimer = KURI_KING_SPAWN_VANISH_COPY_TIMER_FRAMES;
    }
    spawnTarget=sGoombasToSummonBySize[this->mSizeIndex];
    player=this->ClosestPlayer();
    if (this->mSizeIndex == 1) {
        if (player->param1 != PLAYER_CHAR_YOSHI)
            spawnTarget += 1;
    }
    return this->mSpawnedCount >= spawnTarget;
}

void daKuriKing_c::UpdateDefeat() {
    Vector3 vzero;
    Vector3 vmsg;
    daPly_c *player;
    s32 state;
    dCamera_c* cam;

    vzero.x = 0;
    vzero.y = 0;
    vzero.z = 0;
    vmsg = mPos;
    vmsg.y += FX32_CONST(120);
    cam = gCamera;
    player = this->mTalkPlayer;

    if (this->mAnmModel.Finished() != 0) {
        PlayAnim(ANIM_DOWN);
    }

    switch (this->mSubState) {
    case DEFEAT_STEP_MESSAGE:
        SetDefeatTalkCamera();
        {
            u16 msgId = (u16)((s32)player->param1 + KURI_KING_MSG_UPDATE_DEFEAT_BASE);
            state = player->GetTalkState();
            if (state != PLAYER_TALK_STARTING) {
                if (state == PLAYER_TALK_ACTIVE)
                    return;
                if (state != PLAYER_TALK_HELD)
                    return;
            } else {
                if (player->ShowMessage(*this, (s16)msgId, &vmsg, KURI_KING_TALK_AFTER_HELD, KURI_KING_TALK_CAMERA_FLAG_3) == 0)
                    return;
                Sound_PlayBank3_2D(NCS_SE_SCT_KRK_MESSAGE);
                return;
            }
        }
        this->mSubState += 1;
        return;
    case DEFEAT_STEP_CLEAR_GOOMBAS:
        if (DecIfAbove0_Short(&this->mTimer) == 0) {
            dActor_c *actor = dActor_c::FindWithActorID(ACTOR_KURIBO, 0);
            if (actor != 0) {
                while (1) {
                    if (!IsInYoshiMouth(actor)) {
                        Vector3 v2;
                        s32 *src = &actor->mPos.x;
                        v2.x = src[0];
                        v2.y = src[1];
                        v2.z = src[2];
                        this->PoofDustAt(v2);
                        actor->fBase_c::MarkForDestruction();
                        this->mTimer = KURI_KING_COPY_POOF_TIMER_FRAMES;
                        return;
                    }
                    actor = dActor_c::FindWithActorID(ACTOR_KURIBO, actor);
                    if (actor == 0)
                        break;
                }
            }
        }
        if (this->mSpawnedCount == 1) {
            dActor_c *a2 = dActor_c::FindWithActorID(ACTOR_KURIBO, 0);
            if (a2 != 0) {
                s32 flag2;
                if (a2->mFlags & MFLAG_YOSHI_MOUTH_B)
                    flag2 = 1;
                else
                    flag2 = 0;
                if (flag2 != 0) {
                    this->mSpawnedCount -= 1;
                }
            }
        }
        if (this->mSpawnedCount != 0)
            return;
        PlayBank3SoundAtPosition(NCS_SE_SCT_KRK_BIG, &this->mCamSpacePos);
        this->mSubState += 1;
        this->mSpawnedCount = 0;
        return;
    case DEFEAT_STEP_SPAWN_COPIES:
        if (this->mWaveFinished == 0 && SpawnVanishCopy() != 0) {
            this->mWaveFinished = 1;
        }
        {
            s32 r4 = AdvanceMaterialChanger();
            if (StepScaleTransition() == 0)
                return;
            if (r4 == 0)
                return;
        }
        this->mSpawnedCount = 0;
        this->mSubState += 1;
        return;
    case DEFEAT_STEP_WAIT_TALK_END:
        if (player->HasFinishedTalking() == 0)
            return;
        this->mShouldRender = 0;
        vzero = mPos;
        vzero.y += FX32_CONST(400);
        Particle::System::NewSimple(kPtclGoombossVanishA, vzero.x, vzero.y, vzero.z);
        Particle::System::NewSimple(kPtclGoombossVanishB, vzero.x, vzero.y, vzero.z);
        PlayBank3SoundAtPosition(NCS_SE_SCT_KRK_DOWN, &this->mCamSpacePos);
        SetOtherCopiesShouldRender(1);
        LaunchVanishCopies();
        cam->mFlags &= ~CAMERA_FLAG_SCRIPT_HOLD;
        Message::EndTalk();
        Sound::StopLoadedMusic_Layer3();
        Sound_SetRange0();
        Sound::ChangeMusicVolume(KURI_KING_MUSIC_VOLUME_MAX, KURI_KING_MUSIC_FADE);
        this->mNoShadow = 1;
        this->mTimer = KURI_KING_DEFEAT_WAIT_FRAMES;
        this->mSubState += 1;
        return;
    case DEFEAT_STEP_SPAWN_KEY:
        vzero.x = this->mPos.x;
        vzero.y = this->mPos.y;
        vzero.z = this->mPos.z;
        vzero.y = vzero.y + FX32_CONST(300);
        dActor_c::Spawn(ACTOR_OBJ_KEY, KURI_KING_KEY_SPAWN_PARAM, vzero, 0, this->mAreaId, -1);
        PlayBank3SoundAtPosition(NCS_SE_SCT_KUPPA_KEYFALL, &this->mCamSpacePos);
        this->fBase_c::MarkForDestruction();
        return;
    default:
        return;
    }
}

void daKuriKing_c::EnterDefeat() {
    this->mSizeIndex = 0;
    int v = sScaleBySize[1];
    this->mScale.x = v;
    this->mScale.y = v;
    this->mScale.z = v;
    this->mTextureSequence.currFrame = FX32_CONST(2);
    this->mMaterialChanger.currFrame = sMaterialFrames[1] << 0xc;
    this->mSubState = DEFEAT_STEP_MESSAGE;
    PlayAnim(ANIM_DOWN_START);
    this->mScaleSteps = KURI_KING_NUM_SCALE_STEPS;
}

void daKuriKing_c::UpdateScaleChange() {
    /* 0x603 does not fit an ARM immediate, so the increment is an address
     * materialized from the pool. A plain mSubState++ drops that and comes
     * out 0x14 short. */
    int b;
    switch (this->mSubState) {
    case GROW_STEP_TURN:
        if (IsAnimPlaying(ANIM_TURN) != 0) {
            unsigned char* p;
            b = FinishTurnAround();
            if (b == 0) return;
            p = (unsigned char*)(((int)&this->mSubState));
            *p = *p + 1;
            PlayAnim(ANIM_ANGER);
            PlayBank3SoundAtPosition(NCS_SE_SCT_KRK_BIG, &this->mCamSpacePos);
            return;
        }
        {
            unsigned char* p = (unsigned char*)(((int)&this->mSubState));
            *p = *p + 1;
        }
        PlayAnim(ANIM_ANGER);
        PlayBank3SoundAtPosition(NCS_SE_SCT_KRK_BIG, &this->mCamSpacePos);
        return;
    case GROW_STEP_GROW:
        {
        b = AdvanceMaterialChanger();
        if (StepScaleTransition() == 0)
            return;
        if (b == 0)
            return;
        ChangeState(STATE_SUMMON_GOOMBAS);
        }
        return;
    }
}

void daKuriKing_c::EnterScaleChange() {
    TurnIfPlayerBehind();
    this->mScalePhase = 0;
    this->mSubState = GROW_STEP_TURN;
    unsigned short t = KURI_KING_INITIAL_SIZE_INDEX - this->mSizeIndex;
    if (t > KURI_KING_MAX_SCALE_TEXTURE_FRAME)
        t = KURI_KING_MAX_SCALE_TEXTURE_FRAME;
    this->mTextureSequence.currFrame = t << 12;
    this->mScaleSteps = KURI_KING_NUM_SCALE_STEPS;
}

void daKuriKing_c::UpdateMegaKnockback() {
    if(ApproachAngle(&this->mWalkSpeed, 0, KURI_KING_WALK_DIV, DEG(1.40625), 1)==0)
        ChangeState(STATE_WALK);
    else
        WalkAlongRing();
}

void daKuriKing_c::EnterMegaKnockback()
{
}

void daKuriKing_c::UpdateKnockback() {
    if (ApproachAngle(&this->mWalkSpeed, 0, KURI_KING_WALK_DIV, DEG(1.40625), 1) == 0) {
        if (this->mAnmModel.Finished() == 0)
            return;
        if (this->mSizeIndex == 0) {
            daPly_c *player = this->ClosestPlayer();
            if (player->StartTalk(*this, 1) == 0)
                return;
            Message::PrepareTalk();
            if (IsAnimPlaying(ANIM_DAMAGE_B) != 0 || IsAnimPlaying(ANIM_DAMAGE_F) != 0) {
                PlayAnim(ANIM_WAIT_ONCE);
                return;
            }
            ChangeState(STATE_DEFEAT);
            this->mTalkPlayer = player;
            return;
        }
        ChangeState(STATE_SCALE_CHANGE);
        return;
    }
    WalkAlongRing();
}

void daKuriKing_c::EnterKnockback() {
    unsigned char value;

    this->mSizeIndex--;
    value = this->mSizeIndex;
    if (value > KURI_KING_MAX_SIZE_INDEX)
        value = KURI_KING_MAX_SIZE_INDEX;
    this->mSizeIndex = value;
}

void daKuriKing_c::UpdateSummonGoombas() {
    if (IsAnimPlaying(ANIM_TURN) != 0) {
        if (FinishTurnAround() == 0)
            return;
        PlayAnim(ANIM_SPAWN);
        return;
    }
    if (IsAnimPlaying(ANIM_SPAWN) == 0) {
        if (StopWalking() == 0)
            return;
        PlayAnim(ANIM_SPAWN);
        return;
    }

    int spawnTarget = sGoombasToSummonBySize[this->mSizeIndex];
    daPly_c *pl = this->ClosestPlayer();
    if (this->mSizeIndex == 1 && pl->param1 != PLAYER_CHAR_YOSHI)
        spawnTarget = spawnTarget + 1;

    if (this->mAnmModel.Finished() == 0)
        return;
    if (DecIfAbove0_Short(&this->mTimer) != 0) return;

    Vector3 pos = this->GoombaSpawnPos(this->mSpawnedCount);
    Vector3 pp;
    pp.x = pos.x;
    pp.y = pos.y;
    pp.z = pos.z;
    this->DisappearPoofDustAt(pp);

    u32 sid = KURIBO_PARAM_KING_MINION_NO_COIN;
    if (pl->param1 != PLAYER_CHAR_YOSHI) {
        if (this->mSpawnedCount % 2 == 0) sid = KURIBO_PARAM_KING_MINION;
    }

    daKrb_c *minion = (daKrb_c *)dActor_c::Spawn(ACTOR_KURIBO, sid, pos, &this->mAngle, this->mAreaId, -1);
    minion->mTargetUniqueID = this->uniqueID;
    Vector3 v2;
    v2.x = this->mSpawnPosX;
    v2.y = this->mSpawnPosY;
    v2.z = this->mSpawnPosZ;
    minion->SetHomePos(&v2);

    minion->mMinionIndex = this->mSpawnedCount;
    /* Same pool-address increment as mSubState: 0x602 is not an ARM immediate. */
    u8* spawnedCount = (u8*)(((int)&this->mSpawnedCount));
    *spawnedCount = (u8)(*spawnedCount + 1);
    this->mTimer = KURI_KING_UPDATE_SUMMON_GOOMBAS_TIMER_FRAMES;

    daPly_c *pl2 = this->ClosestPlayer();
    int dv = KURI_KING_SLOTS_SMALL;
    if (pl2->param1 != PLAYER_CHAR_YOSHI) {
        if (this->mSizeIndex == KURI_KING_MEDIUM_SIZE_INDEX) dv = KURI_KING_SLOTS_MEDIUM;
    }
    if (this->mSpawnedCount % dv == 0)
        this->mAnmModel.currFrame = 0;

    if (this->mSpawnedCount < spawnTarget) return;
    ChangeState(STATE_WALK);
}

void daKuriKing_c::EnterSummonGoombas() {
    TurnIfPlayerBehind();
    this->mTimer = 0;
}

void daKuriKing_c::UpdatePlayerBehind() {
    if (IsAnimPlaying(ANIM_SEARCH_WAIT) == 0) {
        if (StopWalking() == 0)
            return;
        PlayAnim(ANIM_SEARCH_WAIT);
        return;
    }
  if (this->DistToCPlayer() >= FX32_CONST(1200)) {
      ChangeState(STATE_WALK);
  } else {
      if (AngleDiff(this->HorzAngleToCPlayer(), this->mAngle.y) < DEG(67.5)) {
          ChangeState(STATE_WALK);
          return;
      }
  }
  if (this->mSpawnedCount != 0) return;
  ChangeState(STATE_SUMMON_GOOMBAS);
}

void KuriKing_EnterPlayerBehind(void) {}

void daKuriKing_c::UpdateWalk() {
    if (this->mSpawnedCount == 0) {
        ChangeState(STATE_SUMMON_GOOMBAS);
        return;
    }
    if (IsAnimPlaying(ANIM_WALK_START) != 0) {
        if (this->mAnmModel.Finished() == 0)
            return;
        PlayAnim(ANIM_WALK);
        return;
    }
    ApproachAngle(&this->mWalkSpeed, this->mMaxWalkSpeed, KURI_KING_WALK_DIV, KURI_KING_WALK_STEP, 1);
    WalkAlongRing();
    if (this->DistToCPlayer() >= FX32_CONST(1200))
        return;
    if (AngleDiff(this->HorzAngleToCPlayer(), this->mAngle.y) <= DEG(90))
        return;
    ChangeState(STATE_PLAYER_BEHIND);
}

void daKuriKing_c::EnterWalk() {
    PlayAnim(ANIM_WALK_START);
    UpdateMaxWalkSpeed();
}

void Sound_SetRange5(void);
void daKuriKing_c::UpdateIntroTalkEnd() {
    if (this->mTalkPlayer->GetTalkState() != PLAYER_TALK_NONE)
        return;
    gCamera->mFlags &= ~CAMERA_FLAG_SCRIPT_HOLD;
    Sound::LoadAndSetMusic_Layer3(NCS_BGM_BOSS);
    Sound_SetRange5();
    Message::EndTalk();
    ChangeState(STATE_SUMMON_GOOMBAS);
}

void KuriKing_EnterIntroTalkEnd(void) {}

/* daKuriKing_c state-0 tick -- the intro cutscene.
 *
 * Frames the boss for the opening conversation: pins the camera to a fixed
 * look-at/eye pair derived from the boss position, turns the closest player
 * around to face him (angle + 0x7fff), snaps the boss's own facing to
 * mDirection * 0x4500 + mWalkAngle, then runs the talk handshake. daPly_c::StartTalk
 * and daPly_c::ShowMessage each gate the rest of the tick, so a refused talk
 * simply retries next frame; on success the music layer flips once (guarded
 * by mMusicStarted) and the state advances to 1.
 */
void daKuriKing_c::UpdateIntroTalk() {
    struct Vector3 look, pos;
    struct Vector3 msgpos[2];
    daPly_c *player;
    dCamera_c* cam;
    short msg;

    player = this->ClosestPlayer();
    cam = gCamera;
    cam->SetFlag_3();

    look.x = this->mPos.x;
    look.y = this->mPos.y;
    look.z = this->mPos.z;
    pos.x = this->mPos.x;
    pos.y = this->mPos.y;
    pos.z = this->mPos.z;
    look.x += FX32_CONST(304);
    look.y = FX32_CONST(461);
    look.z -= FX32_CONST(672);
    pos.x -= FX32_CONST(752);
    pos.y += FX32_CONST(32);
    pos.z += FX32_CONST(596);
    cam->SetLookAt(look);
    cam->SetPos(pos);

    Vector3_16 ang = this->mAngle;
    ang.y += DEG(180) - 1;
    player->mAngle = ang;

    {
        const Vector3 *pv = &player->mPos;
        msgpos[0].x = pv->x;
        msgpos[0].y = pv->y;
        msgpos[0].z = pv->z;
    }
    msgpos[1].x = this->mPos.x;
    msgpos[1].y = this->mPos.y;
    msgpos[1].z = this->mPos.z;
    msgpos[1].y += FX32_CONST(120);

    this->mAngle.y = this->mDirection * KURI_KING_FACE_ANGLE_OFFSET + this->mWalkAngle;
    this->mTalkPlayer = player;
    if (player->StartTalk(*this, 1) == 0) return;
    Message::PrepareTalk();
    if (this->mMusicStarted == 0) {
        Sound::LoadAndSetMusic_Layer3(NCS_BGM_BOSSINTRO);
        this->mMusicStarted = 1;
    }
    msg = (unsigned short)((int)player->param1 + KURI_KING_MSG_UPDATE_INTRO_TALK_BASE);
    if (player->ShowMessage(*this, msg, &msgpos[1], 0, KURI_KING_TALK_CAMERA_FLAG_3) == 0) return;
    PlayBank3SoundAtPosition(NCS_SE_SCT_KRK_MESSAGE, &this->mCamSpacePos);
    ChangeState(STATE_INTRO_TALK_END);
}

void KuriKing_EnterIntroTalk(void) {}

void daKuriKing_c::ChangeState(int i) {
    mState = i;
    int j = mState;
    KuriKingPmf *c = (KuriKingPmf *)this;
    (c->*sKuriKingStateTable.entries[j].pmf[0])();
}

void daKuriKing_c::UpdateState() {
    KuriKingPmf *c = (KuriKingPmf *)this;
    int j = mState;
    (c->*sKuriKingStateTable.entries[j].pmf[1])();
}

int daKuriKing_c::AdvanceMaterialChanger() {
    this->mMaterialChanger.Advance();
    unsigned char idx = this->mSizeIndex;
    unsigned int val = this->mMaterialChanger.currFrame;
    unsigned short tbl = sMaterialFrames[idx];
    unsigned int v = (val << 4) >> 0x10;
    if (v >= tbl) {
        this->mMaterialChanger.currFrame = tbl << 0xc;
        return 1;
    }
    return 0;
}

/* daKuriKing_c shrink/grow interpolation tick.
 *
 * Called from UpdateDefeat and UpdateScaleChange. sScaleBySize holds
 * the boss's four sizes as floats (3.0, 2.333, 1.666 and 1.0 in fx32 units);
 * mTargetScale is the next size plus the gap back to the current one,
 * divided by the steps left in mScaleSteps. ApproachAsymptoticMinStep eases
 * mCurrentScale toward that target; unless the last step has just finished,
 * the scale triple then gets a wobble from the sine and cosine of
 * mScalePhase, which advances 0x1230 per frame. In state 6, each finished
 * step except the last also spits particle 0xb1 at 400.0 * mCurrentScale
 * above the boss.
 */
int daKuriKing_c::StepScaleTransition() {
    struct Vector3 v;
    int d, k;

    mTargetScale = sScaleBySize[mSizeIndex + 1] +
                   FX_Div(sScaleBySize[mSizeIndex] - sScaleBySize[mSizeIndex + 1],
                          mScaleSteps << 12);

    if (ApproachAsymptoticMinStep(&this->mCurrentScale, this->mTargetScale, KURI_KING_SCALE_DIV, FX32_CONST(0.0625), KURI_KING_SCALE_STEP) == 0) {
        if (this->mScalePhase == 0) {
            this->mScale.x = this->mCurrentScale;
            this->mScale.y = this->mCurrentScale;
            this->mScale.z = this->mCurrentScale;
        }
        if (this->mScaleSteps <= 1) return 1;
        this->mScaleSteps--;
        if (this->mState == STATE_SCALE_CHANGE) {
            v.x = this->mPos.x;
            v.y = this->mPos.y;
            v.z = this->mPos.z;
            v.y += FX_MUL(this->mCurrentScale, FX32_CONST(400));
            Particle::System::NewSimple(kPtclHugeLandingDust, v.x, v.y, v.z);
        }
    }
    k = ((u16)mScalePhase >> 4) * 2;
    d = mTargetScale - mCurrentScale + KURI_KING_SCALE_OVERSHOOT;
    mScale.y = mCurrentScale + FX_MUL(d, FX_SinCosTable_[k]);
    mScale.x = mCurrentScale;
    mScale.x = mCurrentScale + FX_MUL(d, FX_SinCosTable_[k + 1]);
    this->mScale.z = this->mScale.x;
    this->mScalePhase += KURI_KING_SCALE_PHASE_STEP;
    return 0;
}

int daKuriKing_c::StopWalking() {
    if (IsAnimPlaying(ANIM_WALK) != 0) {
        if (ApproachAngle(&this->mWalkSpeed, 0, KURI_KING_WALK_STOP_DIV, KURI_KING_WALK_STEP, 1) == 0) {
            if ((unsigned short)(this->mAnmModel.currFrame >> 12) == 0) {
                PlayAnim(ANIM_WALK_END);
            }
        } else {
            WalkAlongRing();
        }
    } else if (IsAnimPlaying(ANIM_WALK_START) != 0) {
        PlayAnim(ANIM_WALK_END);
    } else if (IsAnimPlaying(ANIM_WALK_END) != 0) {
        if (this->mAnmModel.Finished() != 0)
            return 1;
    } else {
        return 1;
    }
    return 0;
}

/* If anim 6 is current and mAnmModel has finished, flip mAngle.y by half
 * a turn and return 1. Otherwise return 0.
 */
int daKuriKing_c::FinishTurnAround() {
    if (IsAnimPlaying(ANIM_TURN)) {
        if (this->mAnmModel.Finished()) {
            this->mAngle.y += DEG(180);
            return 1;
        }
    }
    return 0;
}

void daKuriKing_c::TurnIfPlayerBehind() {
    int ang = (short)(this->mWalkAngle + this->mDirection * KURI_KING_FACE_ANGLE_OFFSET);
    if (AngleDiff(ang, this->HorzAngleToCPlayer()) <= DEG(90))
        return;
    PlayAnim(ANIM_TURN);
    this->mDirection *= -1;
}

Vector3 daKuriKing_c::GoombaSpawnPos(int n_) {
    Vector3 result;
    Vector3 *out = &result;
    int n;

    n = n_;

    out->x = mPos.x;
    out->y = mPos.y;
    out->z = mPos.z;

    if (ClosestPlayer()->param1 == PLAYER_CHAR_YOSHI) {
        int rem;
        int quo;
        int scale;
        int q;
        int sum;
        int prod;
        int diff;
        u8 mode;

        rem = n % KURI_KING_RING_SLOTS;
        quo = n / KURI_KING_RING_SLOTS;
        mode = mSizeIndex;
        if (mode == KURI_KING_SIZE_LARGEST) {
            scale = FX32_CONST(1350.0);
        } else if (mode == KURI_KING_SIZE_BIG) {
            scale = quo * FX32_CONST(180) + FX32_CONST(1260);
        } else {
            scale = quo * FX32_CONST(180) + FX32_CONST(1080);
        }

        q = mScale.x / 0x1000;
        sum = (s16)(q * KURI_KING_GOOMBA_ARC_PER_SCALE + KURI_KING_GOOMBA_ARC_BASE_LARGE) + (s16)(rem * KURI_KING_GOOMBA_ARC_STEP);
        prod = mDirection * sum;
        diff = (mWalkAngle + mMaxWalkSpeed) - prod;
        out->x = FX_MUL(scale, FX_SinIdx((u16)(s16)diff >> 4));
        out->y += FX32_CONST(50);
        out->z = FX_MUL(scale, FX_CosIdx((u16)(s16)diff >> 4));
    } else {
        int lim;
        int one;
        int sign;
        int rem2;
        int scale2;
        int q2;
        int sum2;
        int prod2;
        int prod3;
        int diff2;

        lim = KURI_KING_SLOTS_SMALL;
        if (mSizeIndex == KURI_KING_MEDIUM_SIZE_INDEX)
            lim = KURI_KING_SLOTS_MEDIUM;

        if (n < lim) {
            one = 1;
            sign = -1;
            rem2 = n % lim;
            scale2 = KURI_KING_GOOMBA_RING_BASE + (rem2 * KURI_KING_GOOMBA_RING_SPACING << 12);
        } else {
            one = 1;
            sign = one;
            rem2 = n % lim;
            scale2 = KURI_KING_GOOMBA_RING_BASE + (rem2 * KURI_KING_GOOMBA_RING_SPACING << 12);
        }

        q2 = mScale.x / 0x1000;
        sum2 = (s16)(q2 * KURI_KING_GOOMBA_ARC_PER_SCALE + KURI_KING_GOOMBA_ARC_BASE_SMALL) + (s16)(one * KURI_KING_GOOMBA_ARC_STEP);
        prod2 = mDirection * sum2;
        prod3 = sign * prod2;
        diff2 = (mWalkAngle + mWalkSpeed) - prod3;
        out->x = FX_MUL(scale2, FX_SinIdx((u16)(s16)diff2 >> 4));
        out->y += FX32_CONST(50);
        out->z = FX_MUL(scale2, FX_CosIdx((u16)(s16)diff2 >> 4));
    }
    return result;
}

int daKuriKing_c::CalcWalkAnimSpeed() {
    int num = this->mWalkSpeed << 12;
    int den;
    int r;
    if (num < 0) num = -num;
    den = sWalkAnimDivisorBySize[this->mSizeIndex] + (sMaxWalkSpeedBySize[3] << 12) + 1;
    r = FX_Div(num, den);
    if (r < FX32_CONST(1.0)) return FX32_CONST(1.0);
    if (r > FX32_CONST(3)) return FX32_CONST(3);
    return r;
}

void daKuriKing_c::UpdateMaxWalkSpeed() {
    int idx = this->mSizeIndex;
    int base = this->mDirection;
    unsigned short scale = sMaxWalkSpeedBySize[idx];
    this->mMaxWalkSpeed = base * scale;
}

void daKuriKing_c::SpawnHitParticles(dActor_c *other, dCcAcPos_c *clsn, int mode) {
    Vector3 v, dst, src, delta;
    s32 aX, aY;
    s32 iX, iY;
    s32 s, w;

    dst.x = this->mPos.x;
    dst.y = this->mPos.y;
    dst.z = this->mPos.z;
    {
        Vector3 *pv = &other->mPos;
        src.x = pv->x;
        src.y = pv->y;
        src.z = pv->z;
    }
    {
        s32 dy = clsn->height;
        w = clsn->radius;
        dst.y += dy;
    }
    src.y += FX32_CONST(70);
    Vec3_Sub(&delta, &src, &dst);

    v.x = delta.x;
    v.y = delta.y;
    v.z = delta.z;
    aX = cstd::atan2(v.x, v.z);
    aY = cstd::atan2(v.y, Vec3_HorzLen(&v));

    s = FX_MUL(w, FX_CosIdx((u16)aY >> 4));
    dst.x += FX_MUL(s, FX_SinIdx((u16)aX >> 4));
    dst.y += FX_MUL(w, FX_SinIdx((u16)aY >> 4));
    dst.z += FX_MUL(s, FX_CosIdx((u16)aX >> 4));

    switch (mode) {
    case 0:
        Particle::System::NewSimple(kPtclEnemyHit, dst.x, dst.y, dst.z);
        break;
    case 1:
        Particle::System::NewSimple(kPtclKnockAwayA, dst.x, dst.y, dst.z);
        Particle::System::NewSimple(kPtclKnockAwayB, dst.x, dst.y, dst.z);
        break;
    }
}

void daKuriKing_c::HandleCylinderHits() {
    struct Vector3 v0;
    struct Vector3 v1;
    struct Vector3 v2;
    struct Vector3 v3;
    int i;
    dActor_c *player;
    dCcAcPos_c *cur;
    dCcAcPos_c *p;
    int hit;
    int dir;
    int dir2;
    u32 s;
    u32 flags;

    DecIfAbove0_Byte(&this->mHurtTimer);
    s = this->mState;
    if (s == 1)
        return;
    if (s == STATE_SUMMON_GOOMBAS)
        return;
    if (s - STATE_KNOCKBACK <= STATE_MEGA_KNOCKBACK - STATE_KNOCKBACK)
        return;

    player = 0;
    i = 0;
    p = this->mdCc_cs;
    do {
        cur = p;
        if (cur->otherOwner != 0)
            player = dActor_c::FindWithID(cur->otherOwner);
        if (player != 0)
            break;
        i++;
        p += 1;
    } while (i < KURI_KING_NUM_COLLIDERS);
    if (player == 0)
        return;

    flags = cur->hitFlags;
    hit = 0;
    if (flags & DCC_EGG) {
        hit = 1;
    } else {
        if (IsPlayerActor(player)) {
            daPly_c *pl = (daPly_c *)player;
            if (this->mHurtTimer == 0) {
                if (!(flags & KURI_KING_VULN_FLAGS) && pl->mIsTakingDamage == 0) {
                    if (cur == &this->mdCc_cs[2]) {
                        if (this->mWalkSpeed != 0) {
                            pl->CrushFromAbove(KURI_KING_CRUSH_ARG);
                            this->mHurtTimer = KURI_KING_HURT_COOLDOWN_FRAMES;
                        } else {
                            v1.x = this->mPos.x;
                            v1.y = this->mPos.y;
                            v1.z = this->mPos.z;
                            pl->Hurt(v1, 1, FX32_CONST(5), 1, 0, 1);
                        }
                    } else if (cur == &this->mdCc_cs[3]) {
                        if (this->mWalkSpeed != 0) {
                            pl->CrushFromAbove(KURI_KING_CRUSH_ARG);
                            this->mHurtTimer = KURI_KING_HURT_COOLDOWN_FRAMES;
                        } else {
                            v2.x = this->mPos.x;
                            v2.y = this->mPos.y;
                            v2.z = this->mPos.z;
                            pl->Hurt(v2, 1, FX32_CONST(5), 1, 0, 1);
                        }
                    } else {
                        v3.x = this->mPos.x;
                        v3.y = this->mPos.y;
                        v3.z = this->mPos.z;
                        pl->Hurt(v3, 1, FX32_CONST(5), 1, 0, 1);
                        this->mHurtTimer = KURI_KING_HURT_FRAMES;
                    }
                }
                if (pl->mIsMega != 0) {
                    if (cur->hitFlags & (DCC_PUNCH | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK)) {
                        hit = 1;
                    } else {
                        int ang = Vec3_HorzAngle(&this->mPos, &pl->mPos);
                        dir = 1;
                        if (AngleDiff(ang, this->mAngle.y) > DEG(90))
                            dir = -1;
                        PlayAnim(ANIM_WAIT);
                        ChangeState(STATE_MEGA_KNOCKBACK);
                        SpawnHitParticles(pl, cur, 0);
                        PlayBank3SoundAtPosition(NCS_SE_SCT_KRK_MESSAGE, &this->mCamSpacePos);
                        this->mWalkSpeed = dir * (this->mDirection * -KURI_KING_MEGA_KNOCKBACK_SPEED);
                    }
                } else {
                    if (cur == &this->mdCc_cs[1]) {
                        if (cur->hitFlags & DCC_KICK) {
                            if (this->mState == STATE_PLAYER_BEHIND)
                                ChangeState(STATE_SUMMON_GOOMBAS);
                            else
                                ChangeState(STATE_PLAYER_BEHIND);
                            if (pl->param1 == PLAYER_CHAR_MARIO) {
                                v0.x = this->mPos.x;
                                v0.y = this->mPos.y;
                                v0.z = this->mPos.z;
                                if (this->mMegaMushroomID == 0 &&
                                    dActor_c::FindWithID(this->mMegaMushroomID) == 0) {
                                    int k =
                                        ((u16)(s16)(this->mDirection *
                                                        ((s16)((this->mScale.x / FX32_CONST(1)) * KURI_KING_GOOMBA_ARC_PER_SCALE +
                                                               KURI_KING_GOOMBA_ARC_BASE_LARGE) +
                                                         KURI_KING_GOOMBA_ARC_STEP) +
                                                    (this->mWalkAngle + this->mMaxWalkSpeed))) >>
                                        4; /* angle to FX_SinIdx's 12-bit index */
                                    v0.x = FX_MUL(FX_SinIdx(k), FX32_CONST(1350));
                                    v0.y += FX32_CONST(50);
                                    v0.z = FX_MUL(FX_CosIdx(k), FX32_CONST(1350));
                                    this->mMegaMushroomID =
                                        dActor_c::Spawn(ACTOR_SCALEUP_KINOKO, 0, v0, 0, this->mAreaId, -1)
                                            ->uniqueID;
                                }
                            }
                        }
                    }
                }
            }
        } else {
            if (IsActorID(player, ACTOR_KURIBO)) {
                if (flags & KURI_KING_HIT_MASK)
                    hit = 1;
            }
        }
    }
    if (hit == 0)
        return;
    PlayBank3SoundAtPosition(NCS_SE_SCT_KRK_DAMAGE, &this->mCamSpacePos);
    {
        int ang2 = Vec3_HorzAngle(&this->mPos, &player->mPos);
        dir2 = 1;
        if (AngleDiff(ang2, this->mAngle.y) > DEG(90)) {
            PlayAnim(dir2);
            dir2 = -1;
        } else {
            PlayAnim(ANIM_DAMAGE_F);
        }
    }
    this->mWalkSpeed = dir2 * (this->mDirection * -KURI_KING_KNOCKBACK_SPEED);
    ChangeState(STATE_KNOCKBACK);
    SpawnHitParticles(player, cur, 1);
}

/* World position of model bone `bone`: that bone's transform composed with
 * mBodyMatrix, translation row out, shifted back up from model
 * space (<< 3). */
void KuriKing_GetBoneWorldPos(Vector3 *out, daKuriKing_c *self, int bone) {
    Vector3 *v = out;
    Matrix4x3 *boneMat;
    v->x = 0;
    v->y = 0;
    v->z = 0;
    gScratchMtx = self->mBodyMatrix;
    boneMat = self->mAnmModel.data.transforms + bone;
    MTX_Concat43(boneMat, &gScratchMtx, &gScratchMtx);
    v->x = gScratchMtx.t.x;
    v->y = gScratchMtx.t.y;
    v->z = gScratchMtx.t.z;
    Vec3_LslInPlace(v, KURI_KING_POS_SHIFT);
}

extern "C" union Matrix4x3 gScratchMtx;
void daKuriKing_c::UpdateBodyMatrix() {
    struct Vector3 v;
    Vec3_Asr(&v, &this->mPos, KURI_KING_POS_SHIFT);
    Matrix4x3_FromTranslation(&gScratchMtx, v.x, v.y, v.z);
    Matrix4x3_ApplyInPlaceToRotationY(&gScratchMtx, this->mAngle.y);
    Matrix4x3_ApplyInPlaceToScale(&gScratchMtx, this->mScale.x, this->mScale.y, this->mScale.z);
    this->mBodyMatrix = gScratchMtx;
}

/* Sizes the four collision cylinders from the current scale and places the
 * three foot cylinders under the model's bone positions, then works out which
 * feet are touching the ground this frame: a foot counts as stepped-on only
 * on the frame its ground test first reads below the body. */
void daKuriKing_c::UpdateCylindersAndFootsteps() {
    KuriKingBoneIdx bone = sCylinderBones;
    int yoff[3], rad[3], hgt[3];
    Vector3 v[3];
    int i;
    int h0, r0, y0;
    int d, a, b;
    int tx, ty, tz;

    y0 = FX_MUL(this->mScale.y, FX32_CONST(64));
    rad[1] = FX_MUL(this->mScale.x, FX32_CONST(80));
    hgt[1] = FX_MUL(this->mScale.y, FX32_CONST(64));
    yoff[1] = FX_MUL(this->mScale.y, -FX32_CONST(16));
    rad[2] = FX_MUL(this->mScale.x, FX32_CONST(80));
    hgt[2] = FX_MUL(this->mScale.y, FX32_CONST(64));
    yoff[2] = FX_MUL(this->mScale.y, -FX32_CONST(16));
    h0 = FX_MUL(this->mScale.y, FX32_CONST(150));
    r0 = FX_MUL(this->mScale.x, FX32_CONST(90));
    yoff[0] = FX_MUL(this->mScale.y, FX32_CONST(20));
    rad[0] = FX_MUL(this->mScale.x, FX32_CONST(180));
    hgt[0] = FX_MUL(this->mScale.y, FX32_CONST(260));
    for (i = 0; i < KURI_KING_NUM_FEET; i++) {
        int ax, ay, az;
        KuriKing_GetBoneWorldPos(&v[2], this, bone.v[i]);
        this->mCylClsnPos[i].x = v[2].x;
        this->mCylClsnPos[i].y = v[2].y;
        this->mCylClsnPos[i].z = v[2].z;
        ax = this->mCylClsnPos[i].x;
        az = this->mCylClsnPos[i].z;
        ay = this->mCylClsnPos[i].y + yoff[i];
        this->mdCc_cs[i + 1].radius = rad[i];
        this->mdCc_cs[i + 1].height = hgt[i];
        this->mdCc_cs[i + 1].pos.x = ax;
        this->mdCc_cs[i + 1].pos.y = ay;
        this->mdCc_cs[i + 1].pos.z = az;
    }

    tx = this->mPos.x;
    ty = this->mPos.y + y0;
    tz = this->mPos.z;
    this->mdCc_cs[0].radius = r0;
    this->mdCc_cs[0].height = h0;
    this->mdCc_cs[0].pos.x = tx;
    this->mdCc_cs[0].pos.y = ty;
    this->mdCc_cs[0].pos.z = tz;

    d = FX_MUL(this->mScale.y, -FX32_CONST(74));
    a = this->mCylClsnPos[2].y + d;
    b = this->mCylClsnPos[1].y + d;
    if (a < this->mPos.y) {
        if (this->mFoot2Latch == 0) {
            this->mLeftFootSteppedOnGround = 1;
        } else {
            this->mLeftFootSteppedOnGround = 0;
        }
        this->mFoot2Latch = 1;
    } else {
        this->mFoot2Latch = 0;
        this->mLeftFootSteppedOnGround = 0;
    }
    if (b < this->mPos.y) {
        if (this->mFoot1Latch == 0) {
            this->mRightFootSteppedOnGround = 1;
        } else {
            this->mRightFootSteppedOnGround = 0;
        }
        this->mFoot1Latch = 1;
    } else {
        this->mFoot1Latch = 0;
        this->mRightFootSteppedOnGround = 0;
    }
    if (this->mFoot1Latch == 0) {
        this->mdCc_cs[2].flags |= DCC_GROUND_POUND;
    } else {
        this->mdCc_cs[2].flags &= ~DCC_GROUND_POUND;
    }
    if (this->mFoot2Latch == 0) {
        this->mdCc_cs[3].flags |= DCC_GROUND_POUND;
    } else {
        this->mdCc_cs[3].flags &= ~DCC_GROUND_POUND;
    }
}

/* Advances mWalkAngle by mWalkSpeed while on the ground and re-derives the
 * walk velocity from the sine table, then eases mAngle.y toward the
 * direction-scaled heading. */
void daKuriKing_c::WalkAlongRing() {
    if (this->mWithMeshClsn.IsOnGround()) {
        this->mWalkAngle += this->mWalkSpeed;
        this->mPos.x = FX_MUL(FX_SinIdx(((u16)this->mWalkAngle) >> 4), KURI_KING_ARENA_RADIUS);
        this->mPos.z = FX_MUL(FX_CosIdx(((u16)this->mWalkAngle) >> 4), KURI_KING_ARENA_RADIUS);
    }
    ApproachAngle(&this->mAngle.y, (this->mDirection * KURI_KING_FACE_ANGLE_OFFSET) + this->mWalkAngle, KURI_KING_FACE_TURN_DIV, DEG(11.25),
                  KURI_KING_FACE_TURN_MIN_STEP);
}

void daKuriKing_c::UpdateShadows() {
    Matrix4x3 mtx;
    int i, height, rad;

    if (mNoShadow != 0)
        return;

    mtx = IDENTITY_MATRIX4X3;
    for (i = 0; i < KURI_KING_NUM_FEET; i++) {
        height = mPos.y - mSpawnPosY;
        if (height <= FX32_CONST(1.0))
            height = FX32_CONST(1.0);
        rad = (mdCc_cs[i + 1].radius << 1) - FX_MUL(height, FX32_CONST(0.09375));
        if (rad < FX32_CONST(10))
            rad = FX32_CONST(10);
        mShadowMatrices[i] = mtx;
        mShadowMatrices[i].t.x = mCylClsnPos[i].x >> 3;
        mShadowMatrices[i].t.y = mPos.y >> 3;
        height += FX32_CONST(40);
        mShadowMatrices[i].t.z = mCylClsnPos[i].z >> 3;
        DropShadowRadHeight(mShadowModels[i], mShadowMatrices[i], rad, height, KURI_KING_SHADOW_ALPHA);
    }
}

/* Fills the model matrix from mAngle.y and the position (model space is
 * world >> 3). */
void daKuriKing_c::UpdateModelMatrix() {
    Matrix4x3_FromRotationY(&mAnmModel.mat4x3, mAngle.y);
    mAnmModel.mat4x3.t.x = mPos.x >> 3;
    mAnmModel.mat4x3.t.y = mPos.y >> 3;
    mAnmModel.mat4x3.t.z = mPos.z >> 3;
}

void daKuriKing_c::UpdateAnimation() {
    if (IsAnimPlaying(ANIM_WALK)) {
        mAnmModel.speed = CalcWalkAnimSpeed();
    } else if (IsAnimPlaying(ANIM_SPAWN)) {
        if ((((unsigned int)mAnmModel.currFrame << 4) >> 0x10) == KURI_KING_SPAWN_SOUND_FRAME) {
            PlayBank3SoundAtPosition(NCS_SE_SCT_KRK_GENERATE, &mCamSpacePos);
        }
    } else {
        mAnmModel.speed = FX32_ONE;
    }
    mAnmModel.Advance();
    mTextureTransformer.Advance();
}

/* The animation table behind sKuriKingAnims: one record per clip --
 * the SharedFilePtr that holds the BCA_File, the matching BTA_File for the
 * texture transformer, and SetAnim's animation index. */
struct KuriKingAnimEntry {
    SharedFilePtr *anim;
    BTA_File *btaFile;
    int animArg;
};
/* One record per clip, in the order PlayAnim indexes them. The last record is
   the null terminator. */
KuriKingAnimEntry sKuriKingAnims[14] = {
    {&gKurikingAngerAnimationFile, &gKurikingAngerTexSrtAnimation, 0x40000000},
    {&gKurikingDamageBAnimationFile, &gKurikingDamageTexSrtAnimation, 0x40000000},
    {&gKurikingDamageFAnimationFile, &gKurikingDamageTexSrtAnimation, 0x40000000},
    {&gKurikingDownStartAnimationFile, &gKurikingDownStartTexSrtAnimation, 0x40000000},
    {&gKurikingDownAnimationFile, &gKurikingDownTexSrtAnimation, 0},
    {&gKurikingSerchWaitAnimationFile, &gKurikingSerchWaitTexSrtAnimation, 0},
    {&gKurikingTurnAnimationFile, &gKurikingWalkTexSrtAnimation, 0x40000000},
    {&gKurikingWaitAnimationFile, &gKurikingWalkTexSrtAnimation, 0},
    {&gKurikingWalkAnimationFile, &gKurikingWalkTexSrtAnimation, 0},
    {&gKurikingWalkEndAnimationFile, &gKurikingWalkTexSrtAnimation, 0x40000000},
    {&gKurikingWalkStartAnimationFile, &gKurikingWalkTexSrtAnimation, 0x40000000},
    {&gKurikingSpawnAnimationFile, &gKurikingAngerTexSrtAnimation, 0x40000000},
    {&gKurikingWaitAnimationFile, &gKurikingWalkTexSrtAnimation, 0x40000000},
    {0, 0, 0},
};

/* Is clip `idx` the one currently playing: compare its file pointer with the
 * dExtAnmModel_c's. */
int daKuriKing_c::IsAnimPlaying(int idx) {
    SharedFilePtr *anim = sKuriKingAnims[idx].anim;
    return this->mAnmModel.file == anim->filePtr;
}

/* Start clip `idx`: its BCA on the dExtAnmModel_c and its BTA on the texture
 * transformer. */
void daKuriKing_c::PlayAnim(int idx) {
    void *file1 = sKuriKingAnims[idx].anim->filePtr;
    int flags = sKuriKingAnims[idx].animArg;
    this->mAnmModel.SetAnim((BCA_File *)file1, flags, FX32_ONE, 0);
    this->mTextureTransformer.SetFile(*sKuriKingAnims[idx].btaFile, ANIM_LOOP, FX32_ONE, 0);
}

int daKuriKing_c::CleanupResources()
{
    int i;

    if (param1 == KURI_KING_VANISH_PARAM) {
        return CleanupVanishResources();
    }
    gScaleUpKinokoModelFile.Release();
    UnloadKeyModels(KURI_KING_NUM_KEY_MODELS);
    gKuriboModelModelFile.Release();
    for (i = 0; i < KURI_KING_NUM_MINION_ANIMS; i++)
        sKurikingMinionAnimationFiles[i]->Release();
    gKurikingModelModelFile.Release();
    for (i = 0; i < KURI_KING_NUM_ANIMS; i++)
        sKurikingAnimationFiles[i]->Release();
    gKurikingAngerTextureSequenceFile.Release();
    return 1;
}

int daKuriKing_c::Render()
{
    if (param1 == KURI_KING_VANISH_PARAM)
        return RenderVanish();
    if (mShouldRender == 0) return 1;
    mAnmModel.Render(&mScale);
    mTextureSequence.Update(mAnmModel.data);
    mMaterialChanger.Update(mAnmModel.data);
    mTextureTransformer.Update(mAnmModel.data);
    return 1;
}

int daKuriKing_c::Behavior()
{
    int t;
    int u;
    int quake;

    if (param1 == KURI_KING_VANISH_PARAM) {
        return BehaviorVanish();
    }

    t = FX_MUL(mWalkSpeed, KURI_KING_WALK_TO_ARC);
    u = FX_MUL(t, FX32_CONST(1350));
    mGoombaTargetSpeed = u < 0 ? -u : u;

    /* The camera frames the main boss (not param1 0x1111) every frame
       except in state 7 (defeat). */
    if (mState != STATE_DEFEAT) {
        gCamera->mFramedActor = this;
    }

    UpdateAnimation();
    UpdateState();
    UpdatePos(0);
    UpdateWMClsn(mWithMeshClsn, 0);
    HandleCylinderHits();
    UpdateCylindersAndFootsteps();

    {
        int i;
        dCcAcPos_c *p = mdCc_cs;
        for (i = 0; i < KURI_KING_NUM_COLLIDERS; i++) {
            p->Clear();
            p->Update();
            p += 1;
        }
    }

    if (mState != STATE_INTRO_TALK_END && mState != STATE_INTRO_TALK) {
        quake = sQuakeBySize[mSizeIndex];

        if (mLeftFootSteppedOnGround != 0) {
            if (mSizeIndex >= KURI_KING_SIZE_BIG) {
                Vector3 v;
                v.x = mCylClsnPos[2].x;
                v.y = mCylClsnPos[2].y;
                v.z = mCylClsnPos[2].z;
                HugeLandingDustAt(v, 1);
            } else {
                Vector3 v;
                v.x = mCylClsnPos[2].x;
                v.y = mCylClsnPos[2].y;
                v.z = mCylClsnPos[2].z;
                LandingDustAt(v, 1);
            }
            PlayBank3SoundAtPosition(NCS_SE_SCT_KRK_WALK, &mCamSpacePos);
            {
                Vector3 v;
                v.x = mCylClsnPos[2].x;
                v.y = mCylClsnPos[2].y;
                v.z = mCylClsnPos[2].z;
                Earthquake(v, quake);
            }
        }

        if (mRightFootSteppedOnGround != 0) {
            if (mSizeIndex >= KURI_KING_SIZE_BIG) {
                Vector3 v;
                v.x = mCylClsnPos[1].x;
                v.y = mCylClsnPos[1].y;
                v.z = mCylClsnPos[1].z;
                HugeLandingDustAt(v, 1);
            } else {
                Vector3 v;
                v.x = mCylClsnPos[1].x;
                v.y = mCylClsnPos[1].y;
                v.z = mCylClsnPos[1].z;
                LandingDustAt(v, 1);
            }
            PlayBank3SoundAtPosition(NCS_SE_SCT_KRK_WALK, &mCamSpacePos);
            {
                Vector3 v;
                v.x = mCylClsnPos[1].x;
                v.y = mCylClsnPos[1].y;
                v.z = mCylClsnPos[1].z;
                Earthquake(v, quake);
            }
        }
    }

    UpdateBodyMatrix();
    UpdateModelMatrix();
    UpdateShadows();
    return 1;
}

int daKuriKing_c::InitResources()
{
    s32 i;
    s32 j;
    s32 k;
    void *p;
    Vector3 pos;

    if (param1 == KURI_KING_VANISH_PARAM) {
        return InitVanishResources();
    }

    dExtSimpleModel_c::LoadFile(gScaleUpKinokoModelFile);
    LoadKeyModels(KURI_KING_NUM_KEY_MODELS);
    dExtSimpleModel_c::LoadFile(gKuriboModelModelFile);

    i = 0;
    do {
        dExtFrameCtrl_c::LoadFile(*sKurikingMinionAnimationFiles[i]);
        i++;
    } while (i < KURI_KING_NUM_MINION_ANIMS);

    i = 0;
    do {
        dExtFrameCtrl_c::LoadFile(*sKurikingAnimationFiles[i]);
        i++;
    } while (i < KURI_KING_NUM_ANIMS);

    dExtAnmTexPat_c::LoadFile(gKurikingAngerTextureSequenceFile);
    p = dExtSimpleModel_c::LoadFile(gKurikingModelModelFile);
    mAnmModel.SetFile((BMD_File *)p, 1, -1);

    j = 0;
    do {
        mShadowModels[j].InitCylinder();
        j++;
    } while (j < KURI_KING_NUM_FEET);

    mSizeIndex = KURI_KING_INITIAL_SIZE_INDEX;
    p = (void *)(s32)sScaleBySize[mSizeIndex];
    mScale.x = (s32)p;
    mScale.y = (s32)p;
    mScale.z = (s32)p;
    mVertAccel = -FX32_CONST(10);
    mTerminalVelocity = -FX32_CONST(60);

    mSpawnPosX = mPos.x;
    mSpawnPosY = mPos.y;
    mSpawnPosZ = mPos.z;

    k = 0;
    do {
        mdCc_cs[k].Init(this, mPos, mScale.x * KURI_KING_CLSN_UNITS_PER_SCALE, mScale.y * KURI_KING_CLSN_UNITS_PER_SCALE, DCC_CHAR_PROJECTILE | DCC_ENEMY, KURI_KING_VULN_FLAGS);
        k++;
    } while (k < KURI_KING_NUM_COLLIDERS);

    mAnmModel.SetAnim((BCA_File *)gKurikingWaitAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    dExtAnmTexPat_c::Prepare(*(BMD_File *)gKurikingModelModelFile.filePtr,
                             *(BTP_File *)gKurikingAngerTextureSequenceFile.filePtr);
    dExtAnmMaterial_c::Prepare(*(BMD_File *)gKurikingModelModelFile.filePtr, gKurikingMaterialAnimationFile);

    i = 0;
    do {
        dExtAnmTexSRT_c::Prepare(*(BMD_File *)gKurikingModelModelFile.filePtr,
                                 *sKurikingTexSrtAnimations[i]);
        i++;
    } while (i < KURI_KING_NUM_MINION_ANIMS);

    mTextureSequence.SetFile(*(BTP_File *)gKurikingAngerTextureSequenceFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    mMaterialChanger.SetFile(gKurikingMaterialAnimationFile, ANIM_PLAY_ONCE, FX32_ONE, 0);
    mTextureTransformer.SetFile(gKurikingWalkTexSrtAnimation, ANIM_LOOP, FX32_ONE, 0);

    mTextureSequence.speed = 0;
    mMaterialChanger.currFrame = sMaterialFrames[mSizeIndex] << 0xc;

    mWithMeshClsn.Init(this, FX32_CONST(20), FX32_CONST(20), 0, 0);

    mDirection = -1;
    mMaxWalkSpeed = (s16)(mDirection * sMaxWalkSpeedBySize[mSizeIndex]);
    mWalkSpeed = 0;
    mWalkAngle = DEG(22.5);
    mWalkAngle += mWalkSpeed;

    mPos.x = FX_MUL(FX_SinIdx((u16)mWalkAngle >> 4), KURI_KING_ARENA_RADIUS);
    mPos.z = FX_MUL(FX_CosIdx((u16)mWalkAngle >> 4), KURI_KING_ARENA_RADIUS);

    {
        s32 a2;
        s32 a1;
        s32 a0;
        s32 a3;
        a2 = mPos.y;
        a1 = mPos.z;
        a0 = mPos.x;
        a3 = a2 + FX32_CONST(100);
        pos.x = a0;
        pos.y = a3;
        pos.z = a1;
    }

    dBgCh_Gnd ground;
    ground.SetObjAndPos(pos, 0);
    if (ground.DetectClsn() != 0) {
        mPos.y = ground.clsnY;
    }

    UpdateBodyMatrix();
    UpdateModelMatrix();

    mMegaMushroomID = 0;
    mShouldRender = 1;
    mCurrentScale = FX32_CONST(1.0);

    return 1;
}

/* The vanish variant's file teardown, from CleanupResources. */
int daKuriKing_c::CleanupVanishResources() {
    gKuriboModelModelFile.Release();
    int i = 0;
    do {
        sKurikingMinionAnimationFiles[i]->Release();
        i++;
    } while (i < KURI_KING_NUM_MINION_ANIMS);
    return 1;
}

/* The vanish variant's render: build the model matrix out of the shared
 * scratch matrix -- position, then +0x6400 up, rotate by the Euler angles,
 * then back down -- and draw the model if visible. */
int daKuriKing_c::RenderVanish() {
    Vector3 v;
    Vec3_Asr(&v, &this->mPos, KURI_KING_POS_SHIFT);
    Matrix4x3_FromTranslation(&gScratchMtx, v.x, v.y, v.z);
    Matrix4x3_ApplyInPlaceToTranslation(&gScratchMtx, 0, FX32_CONST(6.25), 0);
    Matrix4x3_ApplyInPlaceToRotationZXYExt(&gScratchMtx, this->mAngle.x, this->mAngle.y,
                                           this->mAngle.z);
    Matrix4x3_ApplyInPlaceToTranslation(&gScratchMtx, 0, -FX32_CONST(6.25), 0);
    this->mAnmModel.mat4x3 = gScratchMtx;

    if (this->mShouldRender == 0) return 1;

    this->mAnmModel.Render(0);
    this->mMaterialChanger.Update(this->mAnmModel.data);
    return 1;
}

/* The vanish variant's tick: once mLaunched the clone is a thrown projectile --
 * it bounces on the ground (0x13a/0x13b), dies on water/toxic floor or when
 * mTimer runs out, and tumbles while airborne. */
int daKuriKing_c::BehaviorVanish() {
    Vector3 pos;

    if (this->mLaunched == 0) {
        return 1;
    }

    if (DecIfAbove0_Short(&this->mTimer) == 0 || this->mSubState >= KURI_KING_COPY_DONE_SUBSTATE) {
        if (!IsOffScreen(this)) {
            this->PoofDust();
        }
        this->MarkForDestruction();
        return 1;
    }

    if (this->mWithMeshClsn.JustHitGround()) {
        if (!IsOffScreen(this)) {
            if (this->mSubState == 0) {
                PlayBank3SoundAtPosition(NCS_SE_SCT_KRB_BOUND, &this->mCamSpacePos);
            } else {
                PlayBank3SoundAtPosition(NCS_SE_SCT_KRB_BOUND_S, &this->mCamSpacePos);
            }
        }
        this->mSubState++;

        this->mSpeed.y = this->mHorzSpeed + FX32_CONST(10);
    }

    {
        int yy = this->mPos.y;
        int zz = this->mPos.z;
        int xx = this->mPos.x;
        int py = yy + FX32_CONST(400);
        pos.x = xx;
        pos.y = py;
        pos.z = zz;
    }

    dBgCh_Gnd rg;
    rg.StartDetectingWater();
    rg.StartDetectingToxic();
    rg.StopDetectingOrdinary();
    rg.SetObjAndPos(pos, this);

    if (rg.DetectClsn() != 0 && CLPS_IsToxic((int *)&rg.surface) != 0 &&
        rg.clsnY != KURI_KING_NO_FLOOR_Y && this->mPos.y < rg.clsnY) {
        this->PoofDust();
        this->MarkForDestruction();
        return 1;
    }

    if (this->mTimer < KURI_KING_BEHAVIOR_VANISH_TIMER_FRAMES_LIMIT) {
        this->UpdatePos(0);
        this->UpdateWMClsn(this->mWithMeshClsn, 0);

        this->mAngle.x += DEG(33.75);
    }

    /* One drop shadow, through the first shadow matrix. */
    mShadowMatrices[0] = IDENTITY_MATRIX4X3;

    mShadowMatrices[0].t.x = this->mPos.x >> 3;
    mShadowMatrices[0].t.y = this->mPos.y >> 3;
    mShadowMatrices[0].t.z = this->mPos.z >> 3;

    DropShadowRadHeight(this->mShadowModels[0], mShadowMatrices[0], FX32_CONST(140), FX32_CONST(1000), KURI_KING_SHADOW_ALPHA);

    return 1;
}

/* The vanish variant's InitResources: loads the seven shared animation files,
 * binds the model, a single shadow cylinder, material and texture animators,
 * then seeds the rest angles and the actor-cylinder Init. */
int daKuriKing_c::InitVanishResources() {
    int i;

    dExtSimpleModel_c::LoadFile(gKuriboModelModelFile);
    for (i = 0; i < KURI_KING_NUM_MINION_ANIMS; i++)
        dExtFrameCtrl_c::LoadFile(*sKurikingMinionAnimationFiles[i]);

    if (this->mAnmModel.SetFile((BMD_File *)gKuriboModelModelFile.filePtr, 1, 1) == 0)
        return 0;

    if (this->mShadowModels[0].InitCylinder() == 0)
        return 0;

    dExtAnmMaterial_c::Prepare(*(BMD_File *)gKuriboModelModelFile.filePtr, sKuriboTumbleMaterialAnimation);

    this->mMaterialChanger.SetFile(sKuriboTumbleMaterialAnimation, ANIM_PLAY_ONCE, FX32_ONE, 0);

    this->mAnmModel.SetAnim((BCA_File *)gKuriboWaitAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);

    this->mPrevAngle.x = this->mAngle.x;
    this->mPrevAngle.y = this->mAngle.y;
    this->mPrevAngle.z = this->mAngle.z;
    this->mTerminalVelocity = -FX32_CONST(60);
    this->mMegaMushroomID = 0;

    this->mWithMeshClsn.Init(this, FX32_CONST(20), FX32_CONST(20), (Vector3_16 *)0, 0);

    return 1;
}

/* Static-resource ownership (was the handwritten __sinit_ov074_02122978 shard,
 * 0x3f8). Definition order is the retail initializer's construction order:
 * the model handle (file 0x395), the texture-sequence handle (file 0x390),
 * then the twelve animation handles. Their registration nodes are compiler
 * temporaries, like the PMF descriptors the table initializer below
 * materializes. */
ModelFile gKurikingModelModelFile(ASSET_KURIKING_MODEL_BMD);
TexSeqFile gKurikingAngerTextureSequenceFile(ASSET_KURIKING_ANGER_BTP);
AnimFile gKurikingAngerAnimationFile(ASSET_KURIKING_ANGER_BCA);
AnimFile gKurikingDamageBAnimationFile(ASSET_KURIKING_DAMAGE_B_BCA);
AnimFile gKurikingDamageFAnimationFile(ASSET_KURIKING_DAMAGE_F_BCA);
AnimFile gKurikingDownStartAnimationFile(ASSET_KURIKING_DOWN_START_BCA);
AnimFile gKurikingDownAnimationFile(ASSET_KURIKING_DOWN_BCA);
AnimFile gKurikingSerchWaitAnimationFile(ASSET_KURIKING_SERCH_WAIT_BCA);
AnimFile gKurikingTurnAnimationFile(ASSET_KURIKING_TURN_BCA);
AnimFile gKurikingWaitAnimationFile(ASSET_KURIKING_WAIT_BCA);
AnimFile gKurikingWalkAnimationFile(ASSET_KURIKING_WALK_BCA);
AnimFile gKurikingWalkEndAnimationFile(ASSET_KURIKING_WALK_END_BCA);
AnimFile gKurikingWalkStartAnimationFile(ASSET_KURIKING_WALK_START_BCA);
AnimFile gKurikingSpawnAnimationFile(ASSET_KURIKING_SPAWN_BCA);

/* The three descriptors that target free stubs, not members, stay named
 * here in ROM address order. The fifteen member descriptors are named
 * inline in the table initializer above; the compiler materializes those
 * as temporaries (a same-TU member PMF is not a static initializer). */
KuriKingFreeState sPlayerBehindEnter = { (void (*)())KuriKing_EnterPlayerBehind };
KuriKingFreeState sIntroTalkEnter = { (void (*)())KuriKing_EnterIntroTalk };

/* Size-indexed material parameters, in ROM order. Retail words are
 * 0x00d00000/0x00500080 here and 0x003c0059/0x0001001e below. */
unsigned short sMaxWalkSpeedBySize[4] = {0x0000, 0x00d0, 0x0080, 0x0050};
unsigned short sMaterialFrames[4] = {0x0059, 0x003c, 0x001e, 0x0001};

KuriKingFreeState sIntroTalkEndEnter = { (void (*)())KuriKing_EnterIntroTalkEnd };

KuriKingStateTable sKuriKingStateTable;

/* The two registry factories close the unit, KURIKING_VANISH first. Both construct the same 0x610-byte
 * class; the registry profile selects the actor variant. */

daKuriKing_c *daKuriKing_c_classInit_KURIKING_VANISH(void) {
    return new daKuriKing_c;
}

daKuriKing_c *daKuriKing_c_classInit_KURIKING(void) {
    return new daKuriKing_c;
}
extern AnimFile gKuriboWalkAnimationFile;
extern AnimFile gKuriboRollingAnimationFile;
extern AnimFile gKuriboStretchAnimationFile;
extern AnimFile gKuriboUnbalanceAnimationFile;
extern AnimFile gKuriboRecoverAnimationFile;
extern AnimFile gKuriboRunAnimationFile;

SharedFilePtr *const sKurikingMinionAnimationFiles[7] = {
    &gKuriboWalkAnimationFile,         &gKuriboRollingAnimationFile, &gKuriboStretchAnimationFile, &gKuriboUnbalanceAnimationFile,
    &gKuriboRecoverAnimationFile, &gKuriboWaitAnimationFile, &gKuriboRunAnimationFile,
};

SharedFilePtr *const sKurikingAnimationFiles[12] = {
    &gKurikingAngerAnimationFile,     &gKurikingDamageBAnimationFile,
    &gKurikingDamageFAnimationFile,   &gKurikingDownStartAnimationFile,
    &gKurikingDownAnimationFile,      &gKurikingSerchWaitAnimationFile,
    &gKurikingTurnAnimationFile,      &gKurikingWaitAnimationFile,
    &gKurikingWalkAnimationFile,      &gKurikingWalkEndAnimationFile,
    &gKurikingWalkStartAnimationFile, &gKurikingSpawnAnimationFile,
};

/* The two registry entries share the class, with distinct factories and flags.
 * SpawnInfo field names describe the framework consumers, not original names. */
SpawnInfo<daKuriKing_c> g_profile_KURIKING = {daKuriKing_c_classInit_KURIKING,
                                              0x00c6,
                                              0x0016,
                                              0x34800000,
                                              0,
                                              0x00100000,
                                              0x03000000,
                                              0x03000000};

SpawnInfo<daKuriKing_c> g_profile_KURIKING_VANISH = {daKuriKing_c_classInit_KURIKING_VANISH,
                                                     0x00c7,
                                                     0x0017,
                                                     0x24800002,
                                                     0,
                                                     0x00100000,
                                                     0x03000000,
                                                     0x03000000};
