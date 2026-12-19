//cpp
/* daKpaFire_c -- Bowser's fire (KOOPAFIRE, ov060).
 *
 * Eight variants, param1 & 7. Behavior runs sUpdateByVariant.
 * InitResources runs sInitByVariant, then finishes setup.
 *   0  rides Bowser's mouth and spits variant 5
 *   1  grows, then splits into variant 2
 *   2  flies, then lands as variant 7 or 3
 *   3  one frame: spawns three variant 4
 *   4  bounces; vanishes within 150 units of Bowser while his hold state is
 *      idle, or after 150 frames
 *   5  sprays on a pitch and heading, then lands as variant 6
 *   6  falls, burns on the ground, ends in a burst
 *   7  same handler as 6, tossed straight up
 * FIRE_PARAM packs variant in bits 0..2 and the sub-variant in bits 4..5.
 *
 * Actor creation, lookup, movement and destruction use the native
 * interfaces, as do the ground predicate and daPly_c::Burn. Spawn still
 * views the base actor's contiguous scalar position/angle fields as
 * vectors; that inherited flat-field layout is not reconstructed here.
 *
 * leftovers:
 * - BurnPlayer and UpdateShadow are members; UpdateShadow copies the
 *   scratch matrix into mShadowMat with a Matrix4x3 assignment.
 * - Particle::System::callbackScale and callbackVelocity are named.
 *   The word at +0x44 is Particle::System::emitRadius.
 * - Sound 0x180, player param1 == 3, and the particle kind pairs are
 *   named only by the use-site enums below.
 * - sInitByVariant and sUpdateByVariant are this TU's owned
 *   eight-entry InitResources and Behavior PMF tables, respectively.
 *   sTerminalVelocityBySubVariant / sFlightParticleBySubVariant / sMouthPoseRows and g_profile_KOOPAFIRE
 *   remain external to this TU.
 */

#include "daKpaFire_c.h"
#include "SpawnInfo.h"
#include "types.h"
#include "common.h"
#include "decl_common.h"
#include "dBgCh_Actr.h"
#include "dBgCh_Gnd.h"
#include "dActor_c.h"
#include "daKpa_c.h"
#include "daPly_c.h"
#include "SaveData.h"
#include "Particle__System.h"
#include "ParticleIds.h"
#include "nitro/fx/fx.h"
#include "nitro/fx/fx_trig.h"
#include "math/MtxStack.h"
#include "LevelRng.h"
#include "math/CalcLib.h"
#include "Sound.h"

/* Values this file writes to the same member from several places, named after the member. */
#define KPA_FIRE_SHADOW_RADIUS_MUL 0x10

/* Fields of the spawn parameters (param1 etc.), named after the member each one fills. */
#define KPA_FIRE_VARIANT_PARAM_MASK 7
#define KPA_FIRE_SUB_VARIANT_PARAM_SHIFT 4
#define KPA_FIRE_SUB_VARIANT_PARAM_MASK 3

/* Opacity (0..31) of the drop shadow. */
#define KPA_FIRE_SHADOW_ALPHA 15
#define KPA_FIRE_WOBBLE_PERIOD_MASK 0x3f /* mTickCount + mPhaseOffset wraps every 64 frames */
#define KPA_FIRE_PARTICLE_SCALE 0xc      /* particle scale per unit of mFireScale */
#define KPA_FIRE_CALLBACK_SCALE 0x7fff   /* ParticleSystem callbackScale: full */
#define KPA_FIRE_BOWSER_STATE_BREATH_ANIM 0xf /* Bowser's mState while he plays his fire-breath animation (mouth fire rides along) */
#define KPA_FIRE_CAP_DROP_CHANCE 2       /* out of 10: chance the burning-out fire drops a cap */
#define KPA_FIRE_FLIGHT_MAX_FRAMES 0x1c2 /* a flying fire gives up after this many frames */
#define KPA_FIRE_BOUNCE_MAX_FRAMES 0x96  /* a bouncing fire burns out after this many frames */
#define KPA_FIRE_SPLIT_DELAY_FRAMES 0x14 /* frames the growing fire waits before it splits */
#define KPA_FIRE_SPRAY_PITCH_FRAMES 60   /* frames during which a spray fire keeps pitching downward */
#define KPA_FIRE_SPRAY_LANDING_ODDS 17   /* a landing spray fire spawns a falling fire unless a roll of this is 0 */
#define KPA_FIRE_TOSS_HORZ_SPEED 30      /* mHorzSpeed of a tossed-up fire */
#define KPA_FIRE_CAP_MASK 0xff           /* mask of the characters whose cap may still drop */
#define KPA_FIRE_SOUND_BANK 3            /* Sound::PlayLong's bank argument (the bank PlayBank3SoundAt* use) */
#define KPA_FIRE_MOUTH_ROW_SHORTS 5      /* halfwords per row of sMouthPoseRows */
#define KPA_FIRE_MOUTH_FORWARD 0x14      /* units added to a row's forward offset t[2] */
#define KPA_FIRE_MOUTH_UP 0x5a           /* units subtracted from a row's height t[1] */
#define KPA_FIRE_MOUTH_PITCH 0x818       /* angle units added to a row's pitch t[4] (about 11.4 degrees) */
#define KPA_FIRE_MOUTH_YAW 0x4700        /* angle units subtracted from a row's yaw t[3] + Bowser's yaw (about 100 degrees) */
#define KPA_FIRE_NUM_CHARACTERS 3        /* playable characters: the cap that drops is one of them */
#define KPA_FIRE_CAP_TYPE 0xb            /* OBJ_MARIO_CAP type 11: slides, then times out */
#define KPA_FIRE_CAP_CHARACTER_SHIFT 8   /* the cap's character is param bits 8..11 */
#define KPA_FIRE_RAND_RANGE 10           /* random rolls here are r % 10 */
#define KPA_FIRE_RAND_FRAC_MASK 0xfff    /* random fraction of FX32_ONE, from the low 12 bits of a roll */
#define KPA_FIRE_FRAMES_PER_SCALE 10     /* a growing fire splits after mFireScale * 10 / FX32_ONE + 5 frames */
#define KPA_FIRE_MIN_GROW_FRAMES 5
#define KPA_FIRE_SPRAY_GROWTH 0x255      /* mFireScale gained per frame while spraying, fx32 (about 0.146) */
#define KPA_FIRE_SPRAY_DIVISOR 896       /* divides the horizontal spray speed after the sin/cos factors */
#define KPA_FIRE_SPLIT_COUNT 3           /* fires a plain growing fire splits into; also the ring of three spawned after a landing */
#define KPA_FIRE_SUB_SPLIT_A 1           /* sub-variants of the two flights a sub-variant-1 fire splits into */
#define KPA_FIRE_SUB_SPLIT_B 2
#define PARTICLE_FLAME_A2 0xa2           /* flame particle id that is spawned without a resize */

/* The variant tables. Behavior calls sUpdateByVariant[mVariant].pmf and
 * InitResources calls sInitByVariant[mVariant]. Both hold
 * pointer-to-member on dActor_c, which is what the sinit records store. */
typedef void (dActor_c::*PMF)();
struct Entry { PMF pmf; };

/* Actor ids, symbols/actor_debug_names.tsv. */
enum {
    ACTOR_PLAYER = 191,
    ACTOR_OBJ_MARIO_CAP = 269,
    ACTOR_KOOPA = 279,        /* daKpa_c, the registry profile that classInit names KOOPA */
    ACTOR_KOOPAFIRE = 280,    /* this class */
    ACTOR_COIN = 288
};

/* mVariant values the code compares against directly: 0 (InitResources) and 4
   (Behavior) have names here; UpdateFallAndBurn also tests for 7 and still
   spells it as a bare literal. The rest are told apart only by which handler
   the tables pick (see the banner). */
enum {
    VARIANT_MOUTH = 0,        /* cylinder disabled, no shadow, rides Bowser's mouth (its handler starts no particle) */
    VARIANT_GROW = 1,         /* UpdateGrowAndSplit */
    VARIANT_FLIGHT = 2,       /* UpdateFlight */
    VARIANT_SCATTER = 3,      /* UpdateScatter */
    VARIANT_BOUNCING = 4,     /* the one whose Behavior keeps its gravity after touching ground */
    VARIANT_SPRAY = 5,        /* UpdateSpray */
    VARIANT_FALL = 6,         /* UpdateFallAndBurn */
    VARIANT_TOSS_UP = 7       /* UpdateFallAndBurn too, after InitTossUp */
};

/* The param1 word a spawner hands to a new fire: variant in bits 0..2,
   sub-variant in bits 4..5 (what InitResources reads back out). */
#define FIRE_PARAM(variant, sub) (((sub) << 4) | (variant))

enum {
    /* variants 1 and 5; the one id that also gets the extra +0x44 / +0x4c sizing */
    PARTICLE_SCALED_9A = 0x9a,
    PARTICLE_VARIANT_4 = 0xa6 /* variant 4 */
};

/* Sound id variant 0 plays through its mSoundHandle; named by use site, not decoded. */
enum { SOUND_ID_MOUTH = 0x180 };

extern "C" {
/* This file's own helpers, defined further down. */
extern Entry sUpdateByVariant[];
extern PMF sInitByVariant[];

/* ov060 tables indexed by mSubVariant (sFlightParticleBySubVariant, sTerminalVelocityBySubVariant) and the mouth-pose
 * rows variant 0 reads (sMouthPoseRows); see the handlers below. */
extern const int sTerminalVelocityBySubVariant[] = {-0x8000, -0x6000, -0x6000};
extern const int sFlightParticleBySubVariant[] = {0xa2, 0xa4, 0xa4};
extern const u16 sMouthPoseRows[] = {
    0x0000, 0x00e5, 0x008b, 0xffff, 0x0803, 0x0000, 0x00e0, 0x0090, 0xffff, 0x08c0, 0x0000, 0x00de,
    0x0093, 0xffff, 0x0928, 0x0000, 0x00dd, 0x0094, 0xffff, 0x099d, 0x0000, 0x00dd, 0x0095, 0xffff,
    0x0a16, 0x0000, 0x00dd, 0x0096, 0xffff, 0x0a8d, 0x0000, 0x00dd, 0x0096, 0xffff, 0x0af6, 0x0000,
    0x00de, 0x0096, 0xffff, 0x0b4a, 0x0000, 0x00de, 0x0096, 0xffff, 0x0b84, 0x0000, 0x00de, 0x0095,
    0x020a, 0x0ba0, 0x0000, 0x00df, 0x0095, 0x0524, 0x0b9e, 0x0000, 0x00e1, 0x0094, 0x07ec, 0x0b84,
    0x0000, 0x00e2, 0x0093, 0x0a3f, 0x0b57, 0x0000, 0x00e3, 0x0091, 0x0bfb, 0x0b1f, 0x0000, 0x00e4,
    0x0090, 0x0d00, 0x0ae5, 0x0000, 0x00e6, 0x008e, 0x0d6f, 0x0aa0, 0x0000, 0x00e8, 0x008c, 0x0d8b,
    0x0a48, 0x0000, 0x00e9, 0x008a, 0x0d5d, 0x09de, 0x0000, 0x00ec, 0x0088, 0x0ced, 0x096a, 0x0000,
    0x00ee, 0x0086, 0x0c49, 0x08ea, 0x0000, 0x00ef, 0x0084, 0x0b76, 0x0863, 0x0000, 0x00f1, 0x0082,
    0x0a80, 0x07d9, 0x0000, 0x00f4, 0x0080, 0x0970, 0x074e, 0x0000, 0x00f6, 0x007d, 0x084e, 0x06c7,
    0x0000, 0x00f8, 0x007a, 0x0723, 0x0649, 0x0000, 0x00fb, 0x0078, 0x05f8, 0x05d7, 0x0000, 0x00fd,
    0x0075, 0x04d6, 0x0579, 0x0000, 0x00fe, 0x0072, 0x03c3, 0x0532, 0x0000, 0x0100, 0x006f, 0x02c9,
    0x0509, 0x0000, 0x0103, 0x006c, 0x01f0, 0x0504, 0x0000, 0x0105, 0x0069, 0x0141, 0x0525, 0x0000,
    0x0106, 0x0067, 0x00c3, 0x0572, 0x0000, 0x0108, 0x0064, 0x006e, 0x0619, 0x0000, 0x010b, 0x0061,
    0x0032, 0x0734, 0x0000, 0x010c, 0x005f, 0x000c, 0x08af, 0x0000, 0x010d, 0x005d, 0xffff, 0x0a74,
    0x0000, 0x0110, 0x005a, 0xffff, 0x0c70, 0x0000, 0x0111, 0x0058, 0xffff, 0x0e8e, 0x0000, 0x0112,
    0x0056, 0x0014, 0x10b6, 0x0000, 0x0113, 0x0054, 0x0032, 0x12da, 0x0000, 0x0114, 0x0052, 0x006e,
    0x14b0, 0x0000, 0x0116, 0x0050, 0x00c3, 0x1694, 0x0000, 0x0118, 0x004e, 0x0111, 0x1870, 0x0000,
};
}

daKpaFire_c *daKpaFire_c_classInit(void) {
    return new daKpaFire_c;
}

extern "C" SpawnInfo<daKpaFire_c> g_profile_KOOPAFIRE = {daKpaFire_c_classInit,
                                                         0x0118,
                                                         0x0090,
                                                         0x00000002,
                                                         0x00050000,
                                                         0x00050000,
                                                         0x01000000,
                                                         0x00800000};

/* Sets up collision and state (no files of its own; daKpa_c owns the fight's).
 * The ground probe uses the real dBgCh_Gnd (clsnY is seed on entry, hit on
 * exit); the variant dispatch through sInitByVariant measured
 * byte-identical with the real dActor_c. The `|= 1` sets dCc_c::flags bit 0
 * inside mdCcAc_c when the variant is mouth. The doubled pos.y store is the
 * ROM's own shape. */
int daKpaFire_c::InitResources()
{
    Vector3 pos;

    if (this->mShadowModel.InitCylinder() == 0)
        return 0;

    this->mdCcAc_c.Init(this, FX32_CONST(40), FX32_CONST(80), DCC_CHAR_MOVEMENT | DCC_ENEMY,
                        0); /* radius 40, height 80 units; flags 0x200002, vulnFlags 0 */
    this->mWithMeshClsn.Init(
        this, FX32_CONST(50), FX32_CONST(50), 0,
        0); /* radius and height 50 units; the two Vector3_16 * args are null */

    /* fx32: gravity -4.0 units per frame per frame, fall speed floor -30.0
       units per frame. The variant's init (below) may overwrite both. */
    this->mVertAccel = -FX32_CONST(4);
    this->mTerminalVelocity = -FX32_CONST(30);
    this->mVariant = this->param1 & KPA_FIRE_VARIANT_PARAM_MASK;
    this->mFrameCount = 0;
    if (this->mVariant == VARIANT_MOUTH)
        this->mDropsShadow = 0;
    else
        this->mDropsShadow = 1;
    this->mLanded = 0;
    this->mSubVariant = (this->param1 >> KPA_FIRE_SUB_VARIANT_PARAM_SHIFT) & KPA_FIRE_SUB_VARIANT_PARAM_MASK;
    /* flags bit 0 set = this cylinder is disabled (dCc_c::flags). */
    if (this->mVariant == VARIANT_MOUTH)
        this->mdCcAc_c.flags |= DCC_DISABLED;
    this->mFireScale = FX32_CONST(2.0);      /* 2.0 */
    this->mParticleHandle2 = 0;
    this->mParticleHandle = this->mParticleHandle2;
    this->mKpaUniqueID = 0;

    /* constructed here (not at function top: the ROM constructs after the
       collider setup), destroyed at the single exit below -- both synthesized */
    dBgCh_Gnd gnd;
    {
        int y;
        pos.x = this->mPos.x;
        y = this->mPos.y;
        pos.y = y;
        pos.z = this->mPos.z;
        pos.y = y + FX32_CONST(50);        /* search seed: 50 units above the fire */
    }
    gnd.SetObjAndPos(pos, 0);
    if (gnd.DetectClsn())
        this->mGroundY = gnd.clsnY;
    else
        this->mGroundY = this->mPos.y;

    /* the variant's init, from the ROM-filled table */
    (this->*sInitByVariant[this->mVariant])();

    this->mSoundHandle = 0;
    this->mSoundID = 0;
    return 1;
}

/* Once per frame: bump mTickCount, run the variant's handler from the
 * sUpdateByVariant table, bump mFrameCount, then -- while gravity is still
 * on -- step the mesh collision and, for every variant but the bouncing one,
 * stop the fall (speed and accel zero) the first frame it is on the ground.
 * Then the daPly_c-burn check, the shadow update, and the cylinder's Clear /
 * Update. Always returns 1. */
int daKpaFire_c::Behavior()
{
    mTickCount += 1;
    (this->*sUpdateByVariant[mVariant].pmf)();
    mFrameCount += 1;
    if (mVertAccel != 0) {
        dBgCh_Actr_UpdateDiscreteNoLava_veneer(&mWithMeshClsn);
        if (mVariant != VARIANT_BOUNCING) {
            if (mWithMeshClsn.IsOnGround() != 0) {
                mSpeed.y = 0;
                mVertAccel = 0;
            }
        }
    }
    BurnPlayer();
    UpdateShadow();
    mdCcAc_c.Clear();
    mdCcAc_c.Update();
    return 1;
}

/* The flame is drawn by the particle system. This slot only reports success. */
int daKpaFire_c::Render()
{
    return 1;
}

/* No files of its own. daKpa_c loads and releases the fight's models. */
int daKpaFire_c::CleanupResources()
{
    return 1;
}

/* Per-frame drop shadow. Does nothing when mDropsShadow is 0. Otherwise it
 * builds a translation matrix in the shared scratch matrix gScratchMtx at
 * the fire's x, its mGroundY and its z (each >> 3), copies it into the
 * Matrix4x3 at 0x32c of the actor, and draws the dExtShadowModel_c at 0x304 with
 * radius mShadowRadiusMul * mFireScale, the second fx32 argument (dActor_c.h
 * calls it `depth`) 30 units (0x1e000), and the `opacity` argument 0xf (what
 * that value means is not decoded; every caller passes 0xf). */
void daKpaFire_c::UpdateShadow() {
    if (mDropsShadow == 0)
        return;
    Matrix4x3_FromTranslation(&gScratchMtx, mPos.x >> 3, mGroundY >> 3, mPos.z >> 3);
    mShadowMat = gScratchMtx;
    DropShadowRadHeight(mShadowModel, mShadowMat, mShadowRadiusMul * mFireScale, FX32_CONST(30), KPA_FIRE_SHADOW_ALPHA);
}

/* Variant 0 Behavior: ride Bowser's mouth.
 *
 * Looks up the daKpa_c by mKpaUniqueID; if it is gone, destroys this fire.
 * Otherwise it does nothing unless Bowser's mState is 0xf (d_a_kpa.cpp's
 * BOWSER_STATE_ANIM_CHAIN) and GetMouthFireRow returns a row number n --
 * from his animation 8 only once its frame is 0x31 or later (n = frame - 0x31),
 * from his animation 6 always (n = frame + 0xb) -- or -1 when neither is
 * playing. n wraps to 0 when it reaches the frame count of the
 * dExtFrameCtrl_c at Bowser +0x124.
 *
 * Row n of the u16 table sMouthPoseRows (five halfwords per row, t[0..4])
 * gives the mouth pose. In whole units, turned by Bowser's yaw (mAngle.y >> 4,
 * times two, indexes the sine table; s0 and s1 are the two entries there):
 * t[0] sideways, t[2] + 20 forward, and t[1] - 90 up. t[4] + 0x818 becomes
 * the fire's pitch word (0x92) and t[3] + yaw - 0x4700 its heading word
 * (0x94). The fire moves to Bowser's position plus that offset and plays
 * sound SOUND_ID_MOUTH on mSoundHandle (the handle is reset when the id
 * changes). On every second row (n even) it also spawns a variant 5 fire at
 * its own position, passing its own pitch/heading words as the spawn rotation.
 *
 * Bowser's position is copied into kpaPos after the sine entries are read.
 * Yaw is the unsigned half of mAngle.y. Frame count is the dExtFrameCtrl_c
 * inside mAnmModel. */
void daKpaFire_c::UpdateRideMouth() {
    daKpa_c *koopa;
    int n;
    int yaw;
    const u16 *t;
    int s1;
    int s0;
    Vector3 kpaPos;
    int side;
    int fwd;

    koopa = (daKpa_c *)dActor_c::FindWithID(this->mKpaUniqueID);
    if (koopa == 0) {
        this->MarkForDestruction();
        return;
    }

    if (koopa->mState != KPA_FIRE_BOWSER_STATE_BREATH_ANIM)
        return;

    n = koopa->GetMouthFireRow();
    if (n < 0)
        return;

    yaw = (u16)koopa->mAngle.y;
    s1 = FX_CosIdx(yaw >> 4);
    s0 = FX_SinIdx(yaw >> 4);
    {
        const Vector3 &p = koopa->mPos;
        kpaPos = p;
    }
    t = sMouthPoseRows;

    if (n == koopa->mAnmModel.GetFrameCount())
        n = 0;

    t += n * KPA_FIRE_MOUTH_ROW_SHORTS;

    if (this->mSoundID != SOUND_ID_MOUTH)
        this->mSoundHandle = 0;
    this->mSoundID = SOUND_ID_MOUTH;
    this->mSoundHandle =
        Sound::PlayLong(this->mSoundHandle, KPA_FIRE_SOUND_BANK, this->mSoundID, this->mCamSpacePos, 0);

    side = t[0];
    fwd = t[2] + KPA_FIRE_MOUTH_FORWARD;
    this->mPos.x = kpaPos.x + (fwd * s0 + side * s1);
    this->mPos.y = kpaPos.y + ((t[1] - KPA_FIRE_MOUTH_UP) << 12);
    this->mPos.z = kpaPos.z + (fwd * s1 - side * s0);
    this->mPrevAngle.x = (short)(t[4] + KPA_FIRE_MOUTH_PITCH); /* t[4]: the row's pitch halfword */
    this->mPrevAngle.y = (short)(t[3] + yaw - KPA_FIRE_MOUTH_YAW);

    if (n & 1)
        return;

    dActor_c::Spawn(ACTOR_KOOPAFIRE, FIRE_PARAM(VARIANT_SPRAY, 0), this->mPos, &this->mPrevAngle, this->mAreaId,
                    -1);
}

/* End of a variant 6/7 fire, called once its mFireScale has burnt down to 0 or
 * below: plays the one-shot particle kPtclFlameOutPuff at the fire's position
 * and destroys the fire. Then, with a 2 in 10 chance (random >> 16, % 10 < 2),
 * it leaves something behind:
 *   - if the nearest player's param1 is 3 (not decoded; daFPknBall_c and
 *     daJango_c make the same test), a daKpa_c exists and its mCapActorAlive
 *     is 0: it spawns a Mario-cap object (param = character << 8 | 0xb, the
 *     character drawn at random among those of the first three that are
 *     unlocked), sets the daKpa_c's mCapActorAlive to 1 if the spawn worked,
 *     and stops -- this branch returns whether or not the spawn worked;
 *   - otherwise it spawns a coin and zeroes the coin's three velocity words. */
void daKpaFire_c::EndBurnOut() {
    Particle::System::NewSimple(kPtclFlameOutPuff, mPos.x, mPos.y, mPos.z);
    this->MarkForDestruction();

    if ((((u32)RandomIntInternal(&gActorRng.value) >> 0x10) % 10) >= KPA_FIRE_CAP_DROP_CHANCE) { /* 2 in 10 drop a cap */
        return;
    }

    {
        daPly_c *player = this->ClosestPlayer();
        daKpa_c* koopa;
        if (player != 0 && player->param1 == PLAYER_CHAR_YOSHI &&
            (koopa = (daKpa_c*)dActor_c::FindWithActorID(ACTOR_KOOPA, 0)) != 0 &&
            koopa->mCapActorAlive == 0) {
            int chr;
            int idx;
            int mask = 0;
            for (chr = 0; chr < KPA_FIRE_NUM_CHARACTERS; chr++) {
                if (SaveData::IsCharacterUnlocked(chr) != 0) {
                    mask = (mask | (1 << chr)) & KPA_FIRE_CAP_MASK;
                }
            }
            do {
                idx = ((u32)RandomIntInternal(&gActorRng.value) >> 0x10) % KPA_FIRE_NUM_CHARACTERS;
            } while ((mask & (1 << idx)) == 0);
            {
                dActor_c *spawned = dActor_c::Spawn(ACTOR_OBJ_MARIO_CAP, (idx << KPA_FIRE_CAP_CHARACTER_SHIFT) | KPA_FIRE_CAP_TYPE,
                                                    this->mPos, &this->mAngle, this->mAreaId, -1);
                if (spawned != 0) {
                    koopa->mCapActorAlive = 1;
                }
            }
            return;
        }
    }

    {
        dActor_c *spawned = dActor_c::Spawn(ACTOR_COIN, 0, this->mPos, 0, this->mAreaId, -1);
        if (spawned != 0) {
            spawned->mSpeed.x = 0;
            spawned->mSpeed.y = 0;
            spawned->mSpeed.z = 0;
        }
    }
}

/* 1 if more than n Behavior frames have passed (mFrameCount > n), else 0. */
int daKpaFire_c::FrameCountExceeds(unsigned int n) {
    return mFrameCount > n;
}

/* Variant 6 init: random heading (16 random bits); vertical speed 30.0 units
 * with a 2 in 10 chance, else 10.0; horizontal speed 5.0 (0x5000); gravity
 * -1.0 (-0x1000) per frame per frame; mFireScale 1.0 plus a random 0..0xfff
 * (so from 1.0 to just under 2.0); shadow multiplier 0x10. */
void daKpaFire_c::InitFall() {
    unsigned int r;
    this->mPrevAngle.y = (short)((unsigned int)RandomIntInternal(&gActorRng.value) >> 0x10);
    r = (unsigned int)RandomIntInternal(&gActorRng.value) >> 0x10;
    if (r % KPA_FIRE_RAND_RANGE < KPA_FIRE_CAP_DROP_CHANCE)
        this->mSpeed.y = FX32_CONST(30);
    else
        this->mSpeed.y = FX32_CONST(10);
    this->mHorzSpeed = FX32_CONST(5);
    this->mVertAccel = -FX32_CONST(1.0);
    this->mFireScale =
        (int)(((unsigned int)RandomIntInternal(&gActorRng.value) >> 16) & KPA_FIRE_RAND_FRAC_MASK) + FX32_CONST(1);
    this->mShadowRadiusMul = KPA_FIRE_SHADOW_RADIUS_MUL;
}

/* Variant 7 init: random heading, vertical speed 10.0 units (0xa000), no
 * horizontal speed, mFireScale 6.0 (0x6000), shadow multiplier 0x10. Gravity
 * is left at the InitResources default. */
void daKpaFire_c::InitTossUp() {
    unsigned int r = RandomIntInternal(&gActorRng.value);
    this->mPrevAngle.y = r >> 0x10;
    this->mSpeed.y = FX32_CONST(10);
    this->mHorzSpeed = 0;
    this->mFireScale = FX32_CONST(6.0);
    this->mShadowRadiusMul = KPA_FIRE_SHADOW_RADIUS_MUL;
}

/* Sideways wobble, called by the variant 2 handler and the variant 6/7
 * handler. Forms a phase angle ((mTickCount + mPhaseOffset) & KPA_FIRE_WOBBLE_PERIOD_MASK) << 10 --
 * 64 steps of a full turn (0x10000) -- and nudges x by sin(heading) *
 * sin(phase) and z by cos(heading) * cos(phase), each `<< 2` then `/ 0x1000`
 * (the heading is mPrevAngle.y). */
void daKpaFire_c::ApplySideWobble() {
    s16 phase = ((mTickCount + mPhaseOffset) & KPA_FIRE_WOBBLE_PERIOD_MASK) << 10;
    mPos.x += ((FX_SinIdx((u16)mPrevAngle.y >> 4) * FX_SinIdx((u16)phase >> 4)) << 2) / 0x1000;
    mPos.z += ((FX_CosIdx((u16)mPrevAngle.y >> 4) * FX_CosIdx((u16)phase >> 4)) << 2) / 0x1000;
}

/* Variant 6 and 7 Behavior: a flame that falls, lands, burns down and bursts.
 *
 * Every frame it moves (UpdatePos), clamps its vertical speed to at least
 * -4.0 (-0x4000), and destroys itself once its y is below 0.
 *
 * While mLanded is 0 (airborne): keeps the kPtclFlameSmall particle at the
 * fire's position, 55 units up (0x37000); sets cylinder flags bit 0 (cylinder
 * disabled); runs the wobble. On the first frame the mesh collision reports the
 * ground it sets mLanded, picks mFireScale (6.0 for variant 7, else 6.0 plus
 * a random even number from 0 to 0x1ffe, so up to just under 8.0), zeroes the
 * horizontal speed, vertical speed and gravity, and forgets both particle
 * handles.
 *
 * Once mLanded is set: shows kPtclFlame scaled by mFireScale (y
 * offset 12 * scale), clears flags bit 0 (cylinder enabled), and once
 * mFrameCount exceeds mFireScale * 10 / 0x1000 + 5 it shrinks mFireScale by
 * 0x266 (about 0.15) per frame; at 0 or below it ends in EndBurnOut. */
void daKpaFire_c::UpdateFallAndBurn() {
    this->UpdatePos(0);
    if (this->mSpeed.y < -FX32_CONST(4))
        this->mSpeed.y = -FX32_CONST(4);

    if (this->mLanded == 0) {
        this->mParticleHandle =
            Particle::System::NewCleanParticle(this->mParticleHandle, kPtclFlameSmall, this->mPos.x,
                                               this->mPos.y + FX32_CONST(55), this->mPos.z, 0);
        this->mdCcAc_c.flags |= DCC_DISABLED;
        ApplySideWobble();
        if (this->mWithMeshClsn.IsOnGround()) {
            this->mLanded++;
            if (this->mVariant == VARIANT_TOSS_UP) {
                this->mFireScale = FX32_CONST(6.0);
            } else {
                this->mFireScale =
                    ((u32)RandomIntInternal(&gActorRng.value) >> 16 & KPA_FIRE_RAND_FRAC_MASK) * 2 + FX32_CONST(6);
            }
            this->mHorzSpeed = 0;
            this->mSpeed.y = 0;
            this->mVertAccel = 0;
            this->mParticleHandle2 = 0;
            this->mParticleHandle = this->mParticleHandle2;
        }
    } else {
        KeepParticlePair(kPtclFlame, 1, this->mFireScale * KPA_FIRE_PARTICLE_SCALE);
        this->mdCcAc_c.flags &= ~DCC_DISABLED;
        if (this->mFrameCount > this->mFireScale * KPA_FIRE_FRAMES_PER_SCALE / FX32_CONST(1) + KPA_FIRE_MIN_GROW_FRAMES) {
            this->mFireScale -= FX32_CONST(0.15);
            if (this->mFireScale <= 0)
                EndBurnOut();
        }
    }
    if (this->mPos.y < 0)
        this->MarkForDestruction();
}

/* Variant 5 init: horizontal speed is stored as the raw integer 30 (not
 * 30.0 units; variant 5's handler multiplies it straight into the sine
 * table values), mFireScale 2.0 (8192 = 0x2000), shadow multiplier 16. */
void daKpaFire_c::InitSpray() {
    this->mHorzSpeed = KPA_FIRE_TOSS_HORZ_SPEED;
    this->mFireScale = FX32_CONST(2.0);
    this->mShadowRadiusMul = KPA_FIRE_SHADOW_RADIUS_MUL;
}

/* Variant 5 Behavior: a spray flame that is thrown along a pitch and heading
 * (the words spawners leave in 0x92 and 0x94, which dActor_c names
 * mPrevAngle.x/.y). It never calls UpdatePos; it moves itself by the three
 * velocity words it writes (the mesh collision step in Behavior is separate).
 *
 * Each frame: mFireScale grows by 0x255 (about 0.146) while below 5.0 (0x5000),
 * and the pitch word (mPrevAngle.x, signed) loses 0x200 while above 0x800.
 * The three velocity words come from the speed (mHorzSpeed), the pitch and the
 * heading: mSpeed.y is -speed * sin(pitch), and mSpeed.x and mSpeed.z are
 * speed * sin(pitch) times cos and -sin of the heading, divided by 896 (0x380,
 * not decoded). Position moves by those velocities. Shows
 * PARTICLE_SCALED_9A scaled by mFireScale (y offset 12 * scale). When the mesh
 * collision reports ground it spawns a variant 6 fire with a 16 in 17 chance
 * (random >> 16, % 17 != 0) and destroys this one; after 60 frames
 * (mFrameCount >= 0x3c) it destroys itself as well. */
void daKpaFire_c::UpdateSpray() {
    if (mFireScale < FX32_CONST(5.0))
        mFireScale += KPA_FIRE_SPRAY_GROWTH;
    if (mPrevAngle.x > DEG(11.25))
        mPrevAngle.x -= DEG(2.8125);

    mSpeed.x =
        FX_CosIdx((u16)mPrevAngle.y >> 4) * (mHorzSpeed * FX_SinIdx((u16)mPrevAngle.x >> 4)) / KPA_FIRE_SPRAY_DIVISOR;
    mSpeed.y = -mHorzSpeed * FX_SinIdx((u16)mPrevAngle.x >> 4);
    mSpeed.z =
        FX_SinIdx((u16)mPrevAngle.y >> 4) * (-mHorzSpeed * FX_SinIdx((u16)mPrevAngle.x >> 4)) / KPA_FIRE_SPRAY_DIVISOR;
    mPos.x += mSpeed.x;
    mPos.y += mSpeed.y;
    mPos.z += mSpeed.z;

    KeepParticlePair(PARTICLE_SCALED_9A, 1, mFireScale * KPA_FIRE_PARTICLE_SCALE);
    if (mWithMeshClsn.IsOnGround() != 0) {
        u32 rnd = RandomIntInternal(&gActorRng.value);
        unsigned int roll = rnd >> 16;
        if (roll % KPA_FIRE_SPRAY_LANDING_ODDS != 0)
            dActor_c::Spawn(ACTOR_KOOPAFIRE, FIRE_PARAM(VARIANT_FALL, 0), mPos, 0, mAreaId, -1);
        MarkForDestruction();
    }
    if (mFrameCount < KPA_FIRE_SPRAY_PITCH_FRAMES)
        return;
    MarkForDestruction();
}

/* Variant 2 init: random heading (16 random bits) and phase; horizontal speed
 * random (r % 10 in 0.5-unit steps, up to 4.5, when mSubVariant is non-zero;
 * in 3.5-unit steps (0x3800), up to 31.5, when it is 0); vertical speed random 0..9
 * whole units; gravity -1.0 (-0x1000); terminal velocity from
 * sTerminalVelocityBySubVariant[mSubVariant] (-8.0, -6.0, -6.0 for sub-variants 0..2);
 * mFireScale 2.0 (0x2000); shadow multiplier 0x10. */
void daKpaFire_c::InitFlight() {
    unsigned int r;
    this->mPrevAngle.y = (short)(((unsigned int)RandomIntInternal(&gActorRng.value)) >> 0x10);
    if (this->mSubVariant != 0) {
        r = ((unsigned int)RandomIntInternal(&gActorRng.value)) >> 0x10;
        this->mHorzSpeed = (int)((r % KPA_FIRE_RAND_RANGE) << 0xc) >> 1;
    } else {
        r = ((unsigned int)RandomIntInternal(&gActorRng.value)) >> 0x10;
        this->mHorzSpeed = (int)((r % KPA_FIRE_RAND_RANGE) * FX32_CONST(7)) >> 1;
    }

    r = ((unsigned int)RandomIntInternal(&gActorRng.value)) >> 0x10;
    this->mSpeed.y = (r % KPA_FIRE_RAND_RANGE) << 0xc;
    this->mVertAccel = -FX32_CONST(1.0);

    this->mPhaseOffset = (short)(((unsigned int)RandomIntInternal(&gActorRng.value)) >> 0x10);
    this->mTerminalVelocity = sTerminalVelocityBySubVariant[this->mSubVariant];
    this->mFireScale = FX32_CONST(2.0);
    this->mShadowRadiusMul = KPA_FIRE_SHADOW_RADIUS_MUL;
}

/* Variant 2 Behavior: a flame in flight. Shows the particle id that
 * sFlightParticleBySubVariant[mSubVariant] picks (0xa2, 0xa4, 0xa4 for sub-variants 0..2)
 * 70 units up (0x46000), unscaled; wobbles; destroys itself once mFrameCount
 * exceeds 450 (0x1c2); moves (UpdatePos). When the mesh collision reports
 * ground it spawns a variant 7 fire (mSubVariant 0) or a variant 3 fire
 * (otherwise) at its position and destroys itself; while still airborne it
 * destroys itself once its y is below 0. */
void daKpaFire_c::UpdateFlight() {
    KeepParticlePair(sFlightParticleBySubVariant[this->mSubVariant], 0, FX32_CONST(70));
    ApplySideWobble();
    if (this->FrameCountExceeds(KPA_FIRE_FLIGHT_MAX_FRAMES))
        this->MarkForDestruction();
    this->UpdatePos(0);
    if (this->mWithMeshClsn.IsOnGround()) {
        if (this->mSubVariant == 0)
            dActor_c::Spawn(ACTOR_KOOPAFIRE, FIRE_PARAM(VARIANT_TOSS_UP, 0), this->mPos, 0, this->mAreaId, -1);
        else
            dActor_c::Spawn(ACTOR_KOOPAFIRE, FIRE_PARAM(VARIANT_SCATTER, 0), this->mPos, 0, this->mAreaId, -1);
        this->MarkForDestruction();
    } else {
        if (this->mPos.y >= 0)
            return;
        this->MarkForDestruction();
    }
}

/* Variant 1 init: vertical speed 7.0 units (0x7000), horizontal speed 17.5
 * (0x11800), gravity +1.0 (0x1000, upward -- unlike the InitResources
 * default), mFireScale 2.0, random phase, shadow multiplier 0x10. */
void daKpaFire_c::InitGrow() {
    this->mSpeed.y = FX32_CONST(7);
    this->mHorzSpeed = FX32_CONST(17.5);
    this->mFireScale = FX32_CONST(2.0);
    this->mVertAccel = FX32_CONST(1.0);
    this->mPhaseOffset = (unsigned int)RandomIntInternal(&gActorRng.value) >> 0x10;
    this->mShadowRadiusMul = KPA_FIRE_SHADOW_RADIUS_MUL;
}

/* Variant 1 Behavior: grows, then splits and vanishes. mFireScale grows by
 * 0x200 per frame while below 5.0 (0x5000); it moves (UpdatePos) and shows
 * PARTICLE_SCALED_9A at a 120 unit (0x78000) y offset. Once mFrameCount is
 * above 20 (0x14): with mSubVariant 0 it spawns three variant 2 fires
 * (param 2), each with mFireScale set to 5.0; otherwise two, with sub-variants 1
 * and 2 (params 0x12 and 0x22), each with mFireScale 8.0 (0x8000). The
 * children get this fire's pitch/heading words as their spawn rotation and
 * their mFireScale is set after the spawn returns. Then it destroys itself.
 * Before frame 21 it only grows and moves. */
void daKpaFire_c::UpdateGrowAndSplit() {
    int i;
    daKpaFire_c* child;
    if (this->mFireScale < FX32_CONST(5.0)) {
        this->mFireScale += FX32_CONST(0.125);
    }
    this->UpdatePos(0);
    KeepParticlePair(PARTICLE_SCALED_9A, 1, FX32_CONST(120));
    if (this->mFrameCount <= KPA_FIRE_SPLIT_DELAY_FRAMES)
        return;
    if (this->mSubVariant == 0) {
        for (i = 0; i < KPA_FIRE_SPLIT_COUNT; i++) {
            child = (daKpaFire_c *)dActor_c::Spawn(ACTOR_KOOPAFIRE, FIRE_PARAM(VARIANT_FLIGHT, 0), this->mPos,
                                                   &this->mPrevAngle, this->mAreaId, -1);
            child->mFireScale = FX32_CONST(5.0);
        }
    } else {
        child = (daKpaFire_c *)dActor_c::Spawn(ACTOR_KOOPAFIRE, FIRE_PARAM(VARIANT_FLIGHT, KPA_FIRE_SUB_SPLIT_A), this->mPos,
                                               &this->mPrevAngle, this->mAreaId, -1);
        child->mFireScale = FX32_CONST(8.0);
        child = (daKpaFire_c *)dActor_c::Spawn(ACTOR_KOOPAFIRE, FIRE_PARAM(VARIANT_FLIGHT, KPA_FIRE_SUB_SPLIT_B), this->mPos,
                                               &this->mPrevAngle, this->mAreaId, -1);
        child->mFireScale = FX32_CONST(8.0);
    }
    this->MarkForDestruction();
}

/* Variant 4 init. Vertical speed 30.0, horizontal speed 15.0, random
 * phase, SetLimMovFlag on the mesh collision, shadow multiplier 0x10. */
void daKpaFire_c::InitBounce() {
    this->mSpeed.y = FX32_CONST(30);
    this->mHorzSpeed = FX32_CONST(15);
    this->mPhaseOffset = (unsigned int)RandomIntInternal(&gActorRng.value) >> 16;
    this->mWithMeshClsn.SetLimMovFlag();
    this->mShadowRadiusMul = KPA_FIRE_SHADOW_RADIUS_MUL;
}

/* Variant 4 Behavior: a bouncing flame that is called off near Bowser.
 *
 * On its first frame it finds the daKpa_c by actor id and remembers its
 * uniqueID in mKpaUniqueID; later frames look it up by that id. Whenever the
 * mesh collision reports it has just hit the ground its vertical speed is
 * set to 30.0 units (0x1e000) -- the bounce. Moves (UpdatePos), shows
 * PARTICLE_VARIANT_4 at a 50 unit (0x32000) y offset, destroys itself once
 * mFrameCount exceeds 150 (0x96). It also destroys itself when Bowser is
 * still there, his hold state is idle, and he is within 150 units.
 */
void daKpaFire_c::UpdateBounce() {
    daKpa_c* koopa;
    if (this->mFrameCount == 0) {
        dActor_c* found = dActor_c::FindWithActorID(ACTOR_KOOPA, 0);
        koopa = (daKpa_c*)found;
        this->mKpaUniqueID = koopa->uniqueID;
    } else {
        koopa = (daKpa_c *)dActor_c::FindWithID(this->mKpaUniqueID);
    }
    if (this->mWithMeshClsn.JustHitGround() != 0) {
        this->mSpeed.y = FX32_CONST(30);
    }
    this->UpdatePos(0);
    KeepParticlePair(PARTICLE_VARIANT_4, 0, FX32_CONST(50));
    if (this->FrameCountExceeds(KPA_FIRE_BOUNCE_MAX_FRAMES) != 0) {
        this->MarkForDestruction();
    }
    if (koopa == 0) return;
    if (koopa->mHoldState != 0) return;
    if (Vec3_HorzDist(&this->mPos, &koopa->mPos) >= FX32_CONST(150))
        return;
    this->MarkForDestruction();
}

/* Variant 3 Behavior: acts on its first frame only (mFrameCount 0; after that
 * it does nothing, and it also does nothing if there is no player). Aims at
 * the nearest player (heading = Vec3_HorzAngle to the player), sets mFireScale
 * to 5.0 (0x5000), spawns three variant 4 fires at its position, each with
 * heading = that heading + 0, 0x5555, 0xaaaa (a third of a turn apart, 0x10000
 * being a full turn) and mFireScale copied from this one, then destroys itself.
 * The children are spawned with no rotation and have their pitch/heading words
 * written afterwards. */
void daKpaFire_c::UpdateScatter() {
    dActor_c* player;
    if (this->mFrameCount != 0)
        return;
    player = this->ClosestPlayer();
    if (player == 0) return;
    this->mPrevAngle.y = Vec3_HorzAngle(&this->mPos, &player->mPos);
    this->mFireScale = FX32_CONST(5.0);
    {
        int i = 0;
        int ang = 0;
        do {
            daKpaFire_c *child = (daKpaFire_c *)dActor_c::Spawn(ACTOR_KOOPAFIRE, FIRE_PARAM(VARIANT_BOUNCING, 0),
                                                                this->mPos, 0, this->mAreaId, -1);
            short heading = this->mPrevAngle.y + ang;
            child->mPrevAngle.x = 0;
            child->mPrevAngle.y = heading;
            child->mPrevAngle.z = 0;
            child->mFireScale = this->mFireScale;
            i++;
            ang += DEG(120);
        } while (i < KPA_FIRE_SPLIT_COUNT);
    }
    this->MarkForDestruction();
}

/* Init shared by variants 0 and 3: cylinder flags bit 0 set (cylinder
 * disabled), mFireScale 2.0 (0x2000), shadow multiplier 0x10. */
void daKpaFire_c::InitNoCylinder() {
    this->mdCcAc_c.flags |= DCC_DISABLED;
    this->mFireScale = FX32_CONST(2.0);
    this->mShadowRadiusMul = KPA_FIRE_SHADOW_RADIUS_MUL;
}

static inline int IsPlayerActor(dActor_c *actor) {
    return actor->actorID == ACTOR_PLAYER;
}

/* Burn the player the fire's cylinder touched. Reads mdCcAc_c.otherOwner (the
 * dCc_c field Clear zeroes; here it is used as an actor uniqueID, 0 for none)
 * and looks that actor up; if it is the daPly_c (actor id 0xbf = ACTOR_PLAYER)
 * and neither daPly_c::mIsMetal nor daPly_c::mIsVanish is set it calls
 * daPly_c::Burn. */
void daKpaFire_c::BurnPlayer() {
    unsigned int id = mdCcAc_c.otherOwner;
    if (id == 0)
        return;
    daPly_c *player = (daPly_c *)dActor_c::FindWithID(id);
    if (player == 0) return;
    /* Measured: folding this temp into `if (player->actorID != ACTOR_PLAYER)`
       makes the function 12 bytes shorter than the ROM size, 0x88. */
    if (!IsPlayerActor(player))
        return;
    if (player->mIsMetal != 0) return;
    if (player->mIsVanish != 0) return;
    player->Burn();
}

/* Particle helper. Keeps two particles alive at the fire's position, y raised
 * by yOffset (fx32): `kind` in mParticleHandle and `kind + 1` in
 * mParticleHandle2 (each handle is passed back in, so a live particle is
 * presumably refreshed rather than duplicated). Kinds 0xa2 and 0xa4 start the
 * first one through the NewCleanParticle form of Particle::System::New; the rest use
 * the plain New.
 *
 * With resize non-zero each live particle is resized. callbackScale becomes
 * mFireScale as a halfword (0x7fff once mFireScale reaches 0x8000). Kind
 * 0x9a also writes emitRadius and callbackVelocity from
 * mFireScale * 0x2800 and mFireScale * 0xa66.
 */
void daKpaFire_c::KeepParticlePair(u32 kind, int resize, int yOffset) {
    Particle::System *sys;

    if (kind == PARTICLE_FLAME_A2 || kind == kPtclFlameBlue) {
        this->mParticleHandle = Particle::System::NewCleanParticle(
            this->mParticleHandle, kind, this->mPos.x, this->mPos.y + yOffset, this->mPos.z, 0);
    } else {
        this->mParticleHandle = Particle::System::New(this->mParticleHandle, kind, this->mPos.x,
                                                      this->mPos.y + yOffset, this->mPos.z, 0, 0);
    }

    if (this->mParticleHandle != 0 && resize != 0) {
        sys = Particle::System::FromUniqueID(this->mParticleHandle);
        if (this->mFireScale >= FX32_CONST(8.0)) {
            sys->callbackScale = KPA_FIRE_CALLBACK_SCALE;
        } else {
            sys->callbackScale = (short)this->mFireScale;
        }

        if (kind == PARTICLE_SCALED_9A) {
            sys->emitRadius = FX_MUL((this->mFireScale), FX32_CONST(2.5));
            sys->callbackVelocity = (short)FX_MUL((this->mFireScale), FX32_CONST(0.65));
        }
    }

    this->mParticleHandle2 = Particle::System::New(this->mParticleHandle2, kind + 1, this->mPos.x,
                                                   this->mPos.y + yOffset, this->mPos.z, 0, 0);
    if (this->mParticleHandle2 == 0)
        return;
    if (resize == 0)
        return;

    sys = Particle::System::FromUniqueID(this->mParticleHandle2);
    if (this->mFireScale >= FX32_CONST(8.0)) {
        sys->callbackScale = KPA_FIRE_CALLBACK_SCALE;
    } else {
        sys->callbackScale = (short)this->mFireScale;
    }

    if (kind != PARTICLE_SCALED_9A)
        return;

    sys->emitRadius = FX_MUL((this->mFireScale), FX32_CONST(2.5));
    sys->callbackVelocity = (short)FX_MUL((this->mFireScale), FX32_CONST(0.65));
}

extern PMF sInitBouncePmf; /* InitBounce (variant 4 init) */
extern PMF sInitFlightPmf; /* InitFlight (variant 2 init) */
extern PMF sUpdateFallAndBurnPmf; /* UpdateFallAndBurn (variant 6 Behavior) */
extern PMF sInitNoCylinderPmf; /* InitNoCylinder (variant 3 init) */
extern PMF sInitGrowPmf; /* InitGrow (variant 1 init) */
extern PMF sInitNoCylinderPmf2; /* InitNoCylinder (variant 0 init) */
extern PMF sUpdateBouncePmf; /* UpdateBounce (variant 4 Behavior) */
extern PMF sUpdateFlightPmf; /* UpdateFlight (variant 2 Behavior) */
extern PMF sUpdateSprayPmf; /* UpdateSpray (variant 5 Behavior) */
extern PMF sUpdateScatterPmf; /* UpdateScatter (variant 3 Behavior) */
extern PMF sUpdateFallAndBurnPmf2; /* UpdateFallAndBurn (variant 7 Behavior) */
extern PMF sUpdateGrowAndSplitPmf; /* UpdateGrowAndSplit (variant 1 Behavior) */
extern PMF sUpdateRideMouthPmf; /* UpdateRideMouth (variant 0 Behavior) */
extern PMF sInitTossUpPmf; /* InitTossUp (variant 7 init) */
extern PMF sInitFallPmf; /* InitFall (variant 6 init) */
extern PMF sInitSprayPmf; /* InitSpray (variant 5 init) */

/* One definition emits D1, then D0, then a D2 the cartridge does not keep.
 * The PMF declarations above stay between the last member function and the
 * pragma: with a function body directly before it, the pragma takes effect
 * early and mwccarm emits every deferred function ahead of the destructor,
 * so D1/D0 no longer come first in .text as they do in the ROM. */
#pragma defer_codegen off
daKpaFire_c::~daKpaFire_c() {}
#pragma defer_codegen on

/* Behavior handler table (mVariant 0..7); one Entry{PMF} per slot. */
extern "C" Entry sUpdateByVariant[8] = {
    {sUpdateRideMouthPmf}, {sUpdateGrowAndSplitPmf}, {sUpdateFlightPmf}, {sUpdateScatterPmf},
    {sUpdateBouncePmf}, {sUpdateSprayPmf}, {sUpdateFallAndBurnPmf}, {sUpdateFallAndBurnPmf2}};
/* InitResources handler table (mVariant 0..7); one PMF per slot. */
extern "C" PMF sInitByVariant[8] = {
    sInitNoCylinderPmf2, sInitGrowPmf, sInitFlightPmf, sInitNoCylinderPmf,
    sInitBouncePmf, sInitSprayPmf, sInitFallPmf, sInitTossUpPmf};
