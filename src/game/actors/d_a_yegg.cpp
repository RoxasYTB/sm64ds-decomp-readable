//cpp
/* daYegg_c -- the Yoshi egg (registry profile YOSHI_EGG).
 *
 * It replaces the one-function sources for _ZN8daYegg_cD1Ev,
 * _ZN8daYegg_cD0Ev, HasStarPayout .. HandleCylinderHit,
 * _ZN8daYegg_c16CleanupResourcesEv, _ZN8daYegg_c6RenderEv,
 * _ZN8daYegg_c8BehaviorEv, _ZN8daYegg_c13InitResourcesEv and
 * daYegg_c_classInit. Each member keeps the provenance notes its source
 * carried.
 *
 * `#pragma defer_codegen off` keeps this file in ROM order.
 *
 * The twenty-four self-first helpers are real daYegg_c members; the two
 * called from daPly_c code (ChangeYeggState by St_YoshiPower_Init,
 * BurstAndPayOut by d_a_ply_methods.cpp) stay free. All keep their address-based
 * names; the comments say what each does, not what the original called it.
 *
 * Actor targeting uses dActor_c's existing virtual interfaces: slot 30 returns
 * the aim position, and slot 20 supplies the integer query used by the variant.
 * The shadow ground probe is a real dBgCh_Gnd, constructed after the opacity
 * guard and position setup, with its result read through clsnY. These interface
 * names are reconstructed; this slice does not recover original method names.
 */

#pragma defer_codegen off

#include "daYegg_c.h"
#include "Particle__System.h"
#include "ParticleIds.h"
#include "types.h"
#include "nitro/fx/fx.h"
#include "nitro/fx/fx_trig.h"
#include "common.h"
#include "SharedFilePtr.h"
#include "daPly_c.h"
#include "dBgCh_Gnd.h"
#include "dActor_c.h"
#include "dBgCh_Actr.h"
#include "dCc_c.h"
#include "Sound.h"
#include "daStar_c.h"
#include "daBtn_c.h"
#include "daDsn_c.h"
#include "math/Approach.h"
#include "LevelRng.h"
#include "nitro/fx/fx_cp.h"
#include "math/MtxStack.h"
#include "math/CalcLib.h"
#include "nitro/fx/fx_mtx43.h"
#include "sound_data.h"

/* dActor_c::mFlags bits, after the bit table in include/dActor_c.h. */
#define YEGG_NUM_TARGETS 5               /* mTargetedIds / mPayoutDone entries; the egg bursts once this many are hit */
#define YEGG_COIN_COUNT_SHIFT 2          /* mParamHigh bits 2-5: blue coins to pay out */
#define YEGG_COIN_COUNT_MASK 0xf
#define YEGG_VARIANT_MASK 3              /* mParamHigh / param1 bits 0-1 */
#define YEGG_TARGET_FLAG 0x10000000      /* mFlags bit (profile-authored) of the actors the egg homes in on */
#define YEGG_SHADOW_ALPHA 15
#define YEGG_ALPHA_FULL 0x1f             /* ApplyOpacity: 5-bit alpha, opaque */
#define YEGG_FAINT_PLAYER_OPACITY 0xa    /* below this mPlayer->mOpacity the egg leaves the seek state */
#define YEGG_STALL_FRAMES 15             /* mStallTimer after a stall or at spawn */
#define YEGG_ROLL_PER_SPEED 0xe39        /* angle per unit of speed/32 the egg tilts by */
#define YEGG_MAX_ROLL_SPEED FX32_CONST(32) /* mSpeed.x / .z clamp */
#define YEGG_NO_PREV_ANGLE 0xff          /* SpawnBlueCoins: no previous coin angle yet (the random angle is never 0xff) */
#define YEGG_COIN_SPAWN_BEHAVIOR 2       /* param1 of the blue coins: coin behavior 2 */
#define YEGG_COIN_SPEED_BASE_PERCENT 100 /* each coin's speed is the last one's times 100..149 percent */
#define YEGG_COIN_SPEED_SPREAD_PERCENT 50
#define YEGG_HOLD_MIN_STEP FX32_CONST(1000) /* ApproachAsymptoticMinStep limit while the egg is held */
#define YEGG_HOLD_STEP 4
#define YEGG_ANGLE_EASE_DIVISOR 8           /* ApproachAngle divisor of the egg's eased tilt */
#define YEGG_TILT_DIVISOR 4                 /* UpdateAngle divisor of the egg's roll toward the slope */
#define YEGG_ANIM_SPEED_MASK 0x3f        /* the run animation's speed is a 6-bit step of 1/16 above 1.0 */
#define YEGG_CARRY_OFFSET_X 0x3f         /* offset from the carrier's matrix, in matrix units (position >> 3) */
#define YEGG_CARRY_OFFSET_Y 9
#define YEGG_CARRY_OFFSET_Z 0xb
#define YEGG_CARRY_ROT_Z 0xffffb60b      /* carried egg rotation, ZXY order */
#define YEGG_CARRY_ROT_X 0xfffff3e9
#define YEGG_CARRY_ROT_Y 0xffffd6c1
#define YEGG_SILVER_STAR_PARAM 0x10      /* param1 of the silver star: star kind 1 */
#define YEGG_PLAYER_ATTACK_MASK (DCC_GROUND_POUND | DCC_PUNCH | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK | DCC_DIVE | 0x800 | DCC_EGG | DCC_EXPLOSION | 0x20000) /* a player touching the egg with none of these hit flags (not attacking) is hurt by it */
#define YEGG_LARGE_VARIANT 2             /* param1 & 3: the double-size egg */
#define MFLAG_OFF_SCREEN 0x8
#define MFLAG_YOSHI_MOUTH_B 0x40000


struct dBgPi;

/* Actor registry IDs this file tests or spawns (symbols/actor_debug_names.tsv). */
enum {
    ACTOR_DOSUN       = 0xa1,
    ACTOR_BATAN       = 0xa4,
    ACTOR_BATANKING   = 0xa5,
    ACTOR_SILVER_STAR = 0xb3,
    ACTOR_BOMBKING    = 0xbd,
    ACTOR_HOLHEI      = 0xbe,
    ACTOR_PLAYER      = 0xbf,
    ACTOR_KURIKING    = 0xc6,
    ACTOR_KURIBO_L    = 0xca,
    ACTOR_WANWAN      = 0xdb,
    ACTOR_BLUE_COIN   = 0x122,
    ACTOR_WANWAN2     = 0x151
};

typedef void (daYegg_c::*PMF)();
struct Entry { PMF pmf[2]; };
extern Entry sYeggStates[];

extern "C" {
/* Defined below. */

extern AnimFile gYEggRunAnimationFile;
extern AnimFile gYEggWaitAnimationFile;
extern const s16 sEggWobbleDirections[];
/* local extern: math/MtxStack.h's spellings of the Matrix4x3_ calls below
   clash with these. */

extern int dBgCh_Actr_IsOnCeiling(dBgCh_Actr *clsn);
extern ModelFile gYoshiEggModelFile;
extern ModelFile gYoshiCubeEggModelFile;
extern SharedFilePtr *const sEggModelFiles[2];
extern int ApproachAsymptoticMinStep(void *ptr, int target, int rate, int limit, int step);
}

/* One native destructor definition emits both ROM variants. D1 is one vtable
 * store and five destructor calls, every one a consequence of
 * `struct daYegg_c : dEnemyBase_c` and the four members that declaration
 * types, destroyed in reverse declaration order, then dEnemyBase_c; the
 * class adds no member with a destructor of its own -- a daPly_c pointer and
 * scalars. D0 is the same destruction followed by the inherited actor-heap
 * operator delete. Being the first out-of-line virtual, it makes this file the
 * key function's home, so the vtable and RTTI are emitted here too. */
daYegg_c::~daYegg_c() {}

static inline int IsFlagSet(dActor_c *actor, u32 bit) {
    return (actor->mFlags & bit) != 0;
}

static inline int IsOffScreen(dActor_c *actor) {
    return (actor->mFlags & MFLAG_OFF_SCREEN) != 0;
}

static inline int IsInYoshiMouth(dActor_c *actor) {
    return (actor->mFlags & MFLAG_YOSHI_MOUTH_B) != 0;
}

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* Reads mParamHigh bit 7 (param1 bit 11): nonzero when the egg pays out the
 * tracked star when it bursts. */
int daYegg_c::HasStarPayout() {
    return ((mParamHigh >> 7) & 1) != 0;
}

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* Reads mParamHigh bit 6 (param1 bit 10): nonzero when the egg pays out a
 * blue coin. InitResources loads the blue-coin model for it and
 * CleanupResources unloads it. */
int daYegg_c::HasBlueCoinPayout() {
    return ((mParamHigh >> 6) & 1) != 0;
}

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* Reads mParamHigh bits 2-5 (param1 bits 6-9): the number of coins to pay out,
 * 0 to 15. */
unsigned char daYegg_c::GetCoinPayoutCount() {
    return (mParamHigh >> YEGG_COIN_COUNT_SHIFT) & YEGG_COIN_COUNT_MASK;
}

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* The egg's variant bit: reads mParamHigh bits 0-1 (param1 bits 4-5) and is
 * nonzero when that value is 0 or 2, zero when it is 1 or 3. It chooses the
 * model, the shadow shape (cylinder when zero, cuboid when nonzero), the
 * flight handler in state 1 and the state-1 enter's gravity, target-search
 * range and ground-collision setup (the cylinder it builds is the same for
 * both). What the two variants are in the game is not recovered. */
int daYegg_c::IsEvenParamVariant() {
    return (((mParamHigh & YEGG_VARIANT_MASK) - 1) & 1) != 0;
}

static inline int IsActorID(dActor_c *actor, int id) {
    return actor->actorID == id;
}

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* What the egg did to the wall it hit. `arg` is the egg's dBgCh_Actr as an
 * integer; dBgCh_Actr::GetSphereResult turns it into a dBgPi, whose collision ID names the
 * actor owning the surface hit. Returns without doing anything if there is no
 * such ID or actor. A DOSUN gets mTriggered set; a BATAN or
 * BATANKING is handed the egg through daBtn_c's hit reaction. Any other actor
 * is left alone. */
void daYegg_c::HandleWallHit(int arg) {
    struct dBgPi* cr;
    struct dActor_c* actor;

    cr = ((dBgCh_Actr *)arg)->GetSphereResult();
    if (cr->GetClsnID() == -1)
        return;

    actor = dActor_c::FindWithID(cr->GetClsnID());
    if (actor == 0) return;

    if (IsActorID(actor, ACTOR_DOSUN)) {
        ((daDsn_c *)actor)->mTriggered = 1;
        return;
    }
    if (!IsActorID(actor, ACTOR_BATAN) && !IsActorID(actor, ACTOR_BATANKING))
        return;
    ((daBtn_c *)actor)->OnHitByEgg(this);
}

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* recovered: shared common types, declarations from a shared header */
/* recovered: shared common types */
/* Pays out once for the current payout slot (mPayoutIdx). Does nothing if the
 * index is already 5 or the slot is already marked paid. Otherwise it spawns
 * the coin count from GetCoinPayoutCount as coins, and one blue coin if
 * HasBlueCoinPayout says so, both at the egg's position raised by 0x28000
 * (40 units), then marks the slot paid. The 0x2000 handed on is 2.0 in
 * fx32; what that argument controls is not recovered here. */
void daYegg_c::PayOut() {
    unsigned int idx = mPayoutIdx;
    unsigned int n;
    struct Vector3 vec;
    if (idx >= YEGG_NUM_TARGETS) return;
    if (mPayoutDone[idx] != 0) return;
    n = GetCoinPayoutCount();
    {
        int tx = mPos.x;
        int tz = mPos.z;
        int ty = mPos.y + FX32_CONST(40);
        vec.x = tx;
        vec.y = ty;
        vec.z = tz;
    }
    if (n != 0) {
        struct Vector3 v2;
        v2.x = vec.x;
        v2.y = vec.y;
        v2.z = vec.z;
        SpawnCoins(v2, n, FX32_CONST(2), 0);
    }
    if (HasBlueCoinPayout()) {
        struct Vector3 v3;
        v3.x = vec.x;
        v3.y = vec.y;
        v3.z = vec.z;
        SpawnBlueCoins(&v3, 1, FX32_CONST(2), 0);
    }
    mPayoutDone[mPayoutIdx] = 1;
}

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* Spawns `count` blue coins (actor BLUE_COIN, param1 2) at *b in the egg's
 * area. When more than one is asked for, the speed `sl` is raised to at least
 * 0x4000 (4 units). Each coin is headed at `heading` plus a random multiple
 * of 0x800 (a 32nd of a turn) that differs from the previous coin's, and a
 * speed of `sl` scaled by a random 100 to 149 percent. The scaling compounds,
 * because the product is stored back into `sl`. The four fields written at
 * +0x92, +0x94, +0x96 and +0x98 of each new actor (three halfwords and a
 * word) are dActor_c's
 * mPrevAngle.x/.y/.z and mHorzSpeed; whether the coin reads them as spawn
 * arguments is not shown here. */
void daYegg_c::SpawnBlueCoins(const Vector3 *b, int count, int sl, short heading) {
    unsigned int r;
    int zero;
    dActor_c *coin;
    int rv;
    int prev;
    int i;
    prev = YEGG_NO_PREV_ANGLE;
    if (count > 1) {
        if (sl < FX32_CONST(4.0))
            sl = FX32_CONST(4.0);
    }
    i = 0;
    if (count <= 0)
        return;
    zero = i;
    do {
        coin = dActor_c::Spawn(ACTOR_BLUE_COIN, YEGG_COIN_SPAWN_BEHAVIOR, *b, 0, mAreaId, -1);
        if (coin != 0) {
            do {
                rv = (int)(((unsigned int)RandomIntInternal(&gActorRng.value) >> 16) << 27) >>
                     16;
            } while (rv == prev);
            r = RandomIntInternal(&gActorRng.value);
            r = r >> 16;
            coin->mPrevAngle.x = zero;
            sl = sl * ((r % YEGG_COIN_SPEED_SPREAD_PERCENT) + YEGG_COIN_SPEED_BASE_PERCENT) / YEGG_COIN_SPEED_BASE_PERCENT;
            prev = rv;
            coin->mPrevAngle.y = heading + rv;
            coin->mPrevAngle.z = zero;
            coin->mHorzSpeed = sl;
        }
        i++;
    } while (i < count);
}

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* State 3 (DROP), execute: moves the egg by its speed and gravity, bursts it
 * if it is on the ground, then runs the ground collision and clears the
 * cylinder's hit record. */
void daYegg_c::ExecuteDrop() {
    UpdatePos(&mdCcAc_c);
    if (mWithMeshClsn.IsOnGround())
        this->BurstAndPayOut();
    dBgCh_Actr_UpdateContinuous_Veneer(&mWithMeshClsn);
    mdCcAc_c.Clear();
}

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* State 3 (DROP), enter: plays the idle animation at normal
 * speed, zeroes the horizontal speed and sets gravity to -0x2000 (-2 units
 * per frame squared). */
void daYegg_c::EnterDrop() {
    mAnmModel.SetAnim((BCA_File *)gYEggWaitAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    mHorzSpeed = 0;
    mVertAccel = -FX32_CONST(2);
}

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* State 2 (WOBBLE), execute. While mWobbling is set it steps the X and Z tilt
 * (mAngle.x, mAngle.z) toward 0 by 0x400 a frame (a 64th of a turn) and clears
 * mWobbling once the X tilt and the Y angle are both 0. Otherwise it asks
 * GetEggWobble about the daPly_c; on a yes, it sets the tilt from
 * the answer and sets mWobbling. Then, every frame: destroys the egg if
 * IsInsideEgg says no for the daPly_c, clears and updates the
 * cylinder, moves the egg when it is not on the ground, and runs the ground
 * collision. */
void daYegg_c::ExecuteWobble() {
    if (mWobbling != 0) {
        ApproachLinear2(mAngle.x, 0, DEG(5.625));
        ApproachLinear2(mAngle.z, 0, DEG(5.625));
        if (mAngle.x == 0) {
            if (mAngle.y == 0)
                mWobbling = 0;
        }
    } else {
        unsigned char a, b;
        if (mPlayer->GetEggWobble(&a, &b)) {
            unsigned char ip;
            a = a * 2;
            ip = a;
            mAngle.x = b * sEggWobbleDirections[ip];
            mAngle.z = b * sEggWobbleDirections[ip + 1];
            mWobbling = 1;
        }
    }
    if (!mPlayer->IsInsideEgg())
        MarkForDestruction();
    mdCcAc_c.Clear();
    mdCcAc_c.Update();
    if (!mWithMeshClsn.IsOnGround())
        UpdatePos(&mdCcAc_c);
    dBgCh_Actr_UpdateContinuous_Veneer(&mWithMeshClsn);
}

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* State 2 (WOBBLE), enter: zeroes the horizontal speed and plays the idle
 * animation at normal speed. */
void daYegg_c::EnterWobble() {
    mHorzSpeed = 0;
    mAnmModel.SetAnim((BCA_File *)gYEggWaitAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
}

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* State 1 (SEEK), execute, for the egg variant IsEvenParamVariant calls
 * nonzero (see ecf94). If the actor it is seeking (mTargetId) exists and no
 * longer has profile bit 0x10000000, it pays out and re-enters state 1 so a
 * new target is picked. Otherwise, unless daYegg_FLAG_ATTACHED is set: with
 * daYegg_FLAG_DROPPED it enters state 3; with daYegg_FLAG_FLYING it feeds
 * its saved handles back into Particle::System::New (0x2c) and
 * Sound::PlayLong (3, 0x93), runs UpdateTilt (tilt), returns if
 * HandleCylinderHit handled a contact (nonzero), and bursts if IsOnWall is
 * set or bit 0x10 of the same result byte is. The particle's rotation pair comes from the sine
 * table indexed by mAngle.y >> 4 (sin then cos). Every pass that gets this far
 * bursts if IsStalled reports the egg stalled, and otherwise clears
 * and, if flying, updates the cylinder, moves the egg and runs the ground
 * collision. */
void daYegg_c::SeekStraight() {
    dActor_c *o;
    u32 id;
    s32 flag;
    s32 b;
    u32 fb0;
    s32 onwall;
    Vector3_16f rot;

    id = mTargetId;
    o = 0;
    if (id != 0)
        o = dActor_c::FindWithID(id);
    if (o != 0) {
        b = ((o->mFlags & YEGG_TARGET_FLAG) != 0);
        if (b == 0) {
            PayOut();
            this->ChangeYeggState(daYegg_STATE_SEEK);
            return;
        }
    }
    fb0 = mFlags;
    flag = 0;
    b = ((fb0 & daYegg_FLAG_ATTACHED) != 0);
    if (b == 0) {
        b = ((fb0 & daYegg_FLAG_DROPPED) != 0);
        if (b != 0) {
            this->ChangeYeggState(daYegg_STATE_DROP);
        } else {
            b = ((fb0 & daYegg_FLAG_FLYING) != 0);
            if (b != 0) {
                Vector3 pos(mPos.x, mPos.y + FX32_CONST(40), mPos.z);
                rot.x = FX_SinIdx((u16)mAngle.y >> 4);
                rot.y = 0;
                rot.z = FX_CosIdx((u16)mAngle.y >> 4);
                mParticleHandle = Particle::System::New(mParticleHandle, kPtclYoshiEggTrail, pos.x,
                                                        pos.y, pos.z, &rot, 0);
                mSoundHandle = Sound::PlayLong(mSoundHandle, NCS_SEQARC_SCENE, NCS_SE_SCL_BOXSLIDE_S, mCamSpacePos, 0);
                flag = 1;
                UpdateTilt();
                if (HandleCylinderHit() != 0)
                    return;
                onwall = mWithMeshClsn.IsOnWall();
                if ((onwall | dBgCh_Actr_IsOnCeiling(&mWithMeshClsn)) != 0) {
                    this->BurstAndPayOut();
                    return;
                }
            }
        }
    }
    if (IsStalled() != 0) {
        this->BurstAndPayOut();
        return;
    }
    mdCcAc_c.Clear();
    if (flag == 1)
        mdCcAc_c.Update();
    UpdatePos(&mdCcAc_c);
    dBgCh_Actr_UpdateContinuous_Veneer(&mWithMeshClsn);
}

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* State 1 (SEEK), execute, for the other egg variant (see ecf94). `o` is the
 * actor being sought (mTargetId). If it is gone, or has lost profile bit
 * 0x10000000, the egg re-enters state 1 to pick again. Unless
 * daYegg_FLAG_ATTACHED is set: with daYegg_FLAG_DROPPED it enters state 3; with
 * daYegg_FLAG_FLYING it checks the wall hit record first (HandleWallHit,
 * then bursts), then, if it has a target, moves toward the position that
 * actor's vtable slot 30 returns, at mHorzSpeed per step. Having arrived, it
 * bursts when the target is one of the six burst actors (BOMBKING, HOLHEI,
 * KURIKING, KURIBO_L, WANWAN, WANWAN2) and otherwise pays out and re-enters
 * state 1; if not yet there it turns to face the target. Flying then kicks up
 * sliding dust at its position and runs HandleCylinderHit (a nonzero result
 * ends the frame). Every pass bursts if IsStalled reports the egg
 * stalled, otherwise clears and, if flying, updates the cylinder, moves the
 * egg only when it has no target, and runs the ground collision. */
void daYegg_c::SeekHoming() {
    dActor_c *o;
    s32 flag;
    s32 b;
    u32 fb0;

    o = 0;
    if (mTargetId != 0)
        o = dActor_c::FindWithID(mTargetId);
    if (o != 0) {
        b = ((o->mFlags & YEGG_TARGET_FLAG) != 0);
        if (b == 0) {
            this->ChangeYeggState(daYegg_STATE_SEEK);
            return;
        }
    }
    if (mTargetId != 0 && o == 0) {
        this->ChangeYeggState(daYegg_STATE_SEEK);
        return;
    }
    fb0 = mFlags;
    flag = 0;
    b = ((fb0 & daYegg_FLAG_ATTACHED) != 0);
    if (b == 0) {
        b = ((fb0 & daYegg_FLAG_DROPPED) != 0);
        if (b != 0) {
            this->ChangeYeggState(daYegg_STATE_DROP);
        } else {
            b = ((fb0 & daYegg_FLAG_FLYING) != 0);
            if (b != 0) {
                if (mWithMeshClsn.GetResultFlag1() != 0) {
                    HandleWallHit((int)&mWithMeshClsn);
                    this->BurstAndPayOut();
                    return;
                }
                if (o != 0) {
                    Vector3 aimPos = o->OnAimedAtWithEggReturnVec();
                    if (ApproachLinear(mPos, aimPos, mHorzSpeed) != 0) {
                        switch (o->actorID) {
                        case ACTOR_BOMBKING:
                        case ACTOR_HOLHEI:
                        case ACTOR_KURIKING:
                        case ACTOR_KURIBO_L:
                        case ACTOR_WANWAN:
                        case ACTOR_WANWAN2:
                            this->BurstAndPayOut();
                            return;
                        default:
                            PayOut();
                            this->ChangeYeggState(daYegg_STATE_SEEK);
                            return;
                        }
                    }
                    mAngle.y = Vec3_HorzAngle(&mPos, &aimPos);
                }
                Particle::RunningSlidingDustAt(mPos.x, mPos.y, mPos.z);
                flag = 1;
                if (HandleCylinderHit() != 0)
                    return;
            }
        }
    }
    if (IsStalled() != 0) {
        this->BurstAndPayOut();
        return;
    }
    mdCcAc_c.Clear();
    if (flag == 1)
        mdCcAc_c.Update();
    if (o == 0)
        UpdatePos(&mdCcAc_c);
    dBgCh_Actr_UpdateContinuous_Veneer(&mWithMeshClsn);
}

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* State 1 (SEEK), execute: picks the variant's handler. */
void daYegg_c::ExecuteSeek() {
    if (IsEvenParamVariant())
        SeekStraight();
    else
        SeekHoming();
}

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* recovered: shared common types, declarations from a shared header */
/* recovered: shared common types */
/* State 1 (SEEK), enter. Clears the target, plays the moving animation at normal speed and sets the horizontal speed to 0x64000 (100
 * units). For the variant IsEvenParamVariant calls zero: no gravity, a
 * target search within 0x7d0000 (2000 units) and the ground
 * collision's radius set to 0x2a000 (42 units). For the other variant: gravity -0xa000
 * (-10 units per frame squared) and a search within 0xfa0000 (4000 units). If
 * a target is found the egg turns to face it; if not, and it has already
 * targeted at least one actor, the zero variant bursts at once. Finally the
 * cylinder is re-initialised with radius 0x64000 (100 units), height 0xc8000
 * (200 units), own flags 0x202000 and hit mask 0 -- in dCc_c.h's bit table
 * that is the enemy and egg bits, with nothing able to hit it. */
void daYegg_c::EnterSeek() {
    dActor_c *r5;
    mTargetId = 0;
    mAnmModel.SetAnim((BCA_File *)gYEggRunAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    mHorzSpeed = FX32_CONST(100);
    if (!IsEvenParamVariant()) {
        mVertAccel = 0;
        r5 = (dActor_c *)FindTarget(0, 0x7d0000); /* search radius, 500 units in fx32 */
        mWithMeshClsn.SetRadius(FX32_CONST(42));
    } else {
        mVertAccel = -FX32_CONST(10);
        r5 = (dActor_c *)FindTarget(0, 0xfa0000); /* search radius, 1000 units in fx32 */
    }
    if (r5) {
        mAngle.y = Vec3_HorzAngle(&mPos, &r5->mPos);
    } else {
        if (mTargetedCount) {
            if (!IsEvenParamVariant())
                this->BurstAndPayOut();
        }
    }
    mdCcAc_c.Init(this, FX32_CONST(100), FX32_CONST(200), DCC_EGG | DCC_ENEMY, 0);
    mPrevAngle.y = mAngle.y;
}

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* recovered: shared common types, renamed to Class_Method, declarations from a shared header */
/* recovered: shared common types, renamed to Class_Method */
/* (obsolete provenance) daWarpkun_c::Kill - recovered from vtable slot identity */
/* State 0 (FOLLOW_PLAYER), execute. `com` is the followed daPly_c. Each call:
 *  - copies the daPly_c's 0xa4/0xa8/0xac words and its horizontal speed;
 *  - while mHoldFreezeTimer is zero (nothing in this file sets it nonzero, so every
 *    call) rebuilds the hold target and the goal angles. The target is the
 *    daPly_c's position plus the vector (0, 0, mHoldOffsetZ = -104 units)
 *    rotated by the egg's eased angles. If the daPly_c's word at +0x37c or
 *    IsHangingFromCeiling or IsHangingFromLedge is nonzero, the goal X/Z
 *    angles are the daPly_c's when the egg is on the ground and -0x4000 (a
 *    quarter turn) and 0 when it is not. Otherwise they are the daPly_c's, and
 *    the goal Y angle becomes the direction from the daPly_c's previous to its
 *    current position when those are at least 0x5000 (5 units) apart
 *    horizontally;
 *  - eases mPos toward the hold target (ApproachAsymptoticMinStep: a third of
 *    the remaining distance per call, at most 1000 units) and each eased
 *    angle toward its goal (ApproachAngle: an eighth of the remaining angle,
 *    at most 0x4000 a call, at least 0x100), then copies the eased Y angle
 *    into mAngle.y;
 *  - sets the animation: the moving one when mHorzSpeed is
 *    nonzero, else the idle one, at a speed of 1.0 to 2.0 that
 *    grows with mHorzSpeed and saturates at 0x20000 (32 units); the speed is
 *    0 while the daPly_c's mIsAirborne is set;
 *  - for the variant IsEvenParamVariant calls zero, rewrites the 0xa4/0xac
 *    words as absolute values capped at 0x20000 (32 units) and tilts mAngle.x
 *    (negative) and mAngle.z by up to 0xe39 (20 degrees) in proportion to
 *    them; for the other variant it runs UpdateTilt instead;
 *  - clears the cylinder, and runs the discrete ground collision unless the
 *    daPly_c's mIsNoControl is set or the daPly_c is 0x190000 (400 units) or
 *    more away. */
void daYegg_c::ExecuteFollowPlayer() {
    Vector3 in, out;
    daPly_c *com;
    const Vector3 *p;
    Vector3 t1, t2;
    Vector3 v1, v2;
    Vector3 sumA, sumB, sumC;

    com = mPlayer;
    mHoldOffsetZ = -FX32_CONST(104);
    p = &com->mSpeed;
    mSpeed.x = p->x;
    mSpeed.y = p->y;
    mSpeed.z = p->z;
    mHorzSpeed = com->mHorzSpeed;

    if (DecIfAbove0_Byte(&mHoldFreezeTimer) == 0) {
        in.x = 0; in.y = 0; in.z = 0;
        out.x = 0; out.y = 0; out.z = 0;
        in.z = mHoldOffsetZ;

        Matrix4x3_FromRotationZXYExt(&gScratchMtx, mEasedAngleX, mEasedAngleY, mEasedAngleZ);
        MTX_MultVec43(&in, &gScratchMtx, &out);

        if (mPlayer->mClimbClsn != 0 || (mPlayer)->IsHangingFromCeiling() != 0 ||
            mPlayer->IsHangingFromLedge() != 0) {
            if (mWithMeshClsn.IsOnGround() != 0) {
                mGoalAngleX = mPlayer->mAngle.x;
                mGoalAngleZ = mPlayer->mAngle.z;
                {
                    const Vector3 &a = com->mPrevPos;
                    const Vector3 &b = com->mPos;
                    t1 = a;
                    t2 = b;
                }
                Vec3_Add(&sumA, &com->mPos, &out);
                mHoldTarget.x = sumA.x;
                mHoldTarget.y = sumA.y;
                mHoldTarget.z = sumA.z;
            } else {
                mGoalAngleX = -DEG(90);
                mGoalAngleZ = 0;
                Vec3_Add(&sumB, &com->mPos, &out);
                mHoldTarget.x = sumB.x;
                mHoldTarget.y = sumB.y;
                mHoldTarget.z = sumB.z;
            }
        } else {
            mGoalAngleX = com->mAngle.x;
            mGoalAngleZ = com->mAngle.z;
            {
                const Vector3 &a = com->mPrevPos;
                const Vector3 &b = com->mPos;
                v1 = a;
                v2 = b;
            }
            if (Vec3_HorzDist(&v1, &v2) >= FX32_CONST(5)) {
                mGoalAngleY = Vec3_HorzAngle(&v1, &v2);
            }
            Vec3_Add(&sumC, &com->mPos, &out);
            mHoldTarget.x = sumC.x;
            mHoldTarget.y = sumC.y;
            mHoldTarget.z = sumC.z;
        }
        mHoldFreezeTimer = 0;
    }

    {
        /* 0x1000 / 0x3000 as fx32: a third. */
        int fd = FX_Div(FX32_ONE, FX32_CONST(3));
        ApproachAsymptoticMinStep(&mPos.x, mHoldTarget.x, fd, YEGG_HOLD_MIN_STEP, YEGG_HOLD_STEP);
        ApproachAsymptoticMinStep(&mPos.y, mHoldTarget.y, fd, YEGG_HOLD_MIN_STEP, YEGG_HOLD_STEP);
        ApproachAsymptoticMinStep(&mPos.z, mHoldTarget.z, fd, YEGG_HOLD_MIN_STEP, YEGG_HOLD_STEP);
    }

    ApproachAngle(&mEasedAngleX, mGoalAngleX, YEGG_ANGLE_EASE_DIVISOR, DEG(90), DEG(1.40625));
    ApproachAngle(&mEasedAngleY, mGoalAngleY, YEGG_ANGLE_EASE_DIVISOR, DEG(90), DEG(1.40625));
    ApproachAngle(&mEasedAngleZ, mGoalAngleZ, YEGG_ANGLE_EASE_DIVISOR, DEG(90), DEG(1.40625));

    mAngle.y = mEasedAngleY;

    {
        int v98 = mHorzSpeed;
        int t = v98 >> 5;
        if (t > FX32_ONE) t = FX32_ONE;
        if (t < 0) t = 0;
        t = (t + FX32_ONE) >> 8;
        unsigned char byteVal = t;
        int idx = byteVal & YEGG_ANIM_SPEED_MASK;
        int speed = idx << 8;
        if (mPlayer->mIsAirborne != 0) speed = 0;
        if (v98 != 0) {
            mAnmModel.SetAnim((BCA_File *)gYEggRunAnimationFile.filePtr, ANIM_LOOP, speed, 0);
        } else {
            mAnmModel.SetAnim((BCA_File *)gYEggWaitAnimationFile.filePtr, ANIM_LOOP, speed, 0);
        }
    }

    if (IsEvenParamVariant() == 0) {
        int a4 = mSpeed.x;
        if (a4 < 0) a4 = -a4;
        mSpeed.x = a4;
        int ac = mSpeed.z;
        if (ac < 0) ac = -ac;
        mSpeed.z = ac;
        a4 = mSpeed.x;
        if (a4 > YEGG_MAX_ROLL_SPEED) {
            a4 = YEGG_MAX_ROLL_SPEED;
            mSpeed.x = a4;
        }
        a4 = mSpeed.x;
        {
            int fd1 = FX_Div(a4, FX32_CONST(32));
            int r1 = FX_MUL(fd1, YEGG_ROLL_PER_SPEED);
            short a4ang = (-r1);
            ac = mSpeed.z;
            if (ac > YEGG_MAX_ROLL_SPEED) {
                ac = YEGG_MAX_ROLL_SPEED;
                mSpeed.z = ac;
            }
            ac = mSpeed.z;
            {
                int fd2 = FX_Div(ac, FX32_CONST(32));
                int r2 = FX_MUL(fd2, YEGG_ROLL_PER_SPEED);
                mAngle.x = a4ang;
                mAngle.z = r2;
            }
        }
    } else {
        UpdateTilt();
    }

    mdCcAc_c.Clear();
    {
        int dist = Vec3_Dist(&mPos, &com->mPos);
        if (mPlayer->mIsNoControl != 0) return;
        if (dist >= FX32_CONST(400)) return;
        dBgCh_Actr_UpdateDiscreteNoLava_veneer(&mWithMeshClsn);
    }
}

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
// State 0 (FOLLOW_PLAYER), enter. Snaps this object to the actor it follows
// (mPlayer): copies its position (mPos.x/.y/.z) and Y angle (mAngle.y), mirrors
// the position into mHoldTarget, and copies its rotation triple (mAngle.x/.y/.z)
// into both the goal angles and the eased angles.
void daYegg_c::EnterFollowPlayer() {
    daPly_c *src;
    int* sp;
    short* m;
    src = mPlayer;
    sp = &src->mPos.x;
    mPos.x = sp[0];
    mPos.y = sp[1];
    mPos.z = sp[2];
    src = mPlayer;
    mAngle.y = src->mAngle.y;
    mHoldTarget.x = mPos.x;
    mHoldTarget.y = mPos.y;
    mHoldTarget.z = mPos.z;
    src = mPlayer;
    m = &src->mAngle.x;
    mGoalAngleX = m[0];
    mGoalAngleY = m[1];
    mGoalAngleZ = m[2];
    src = mPlayer;
    m = &src->mAngle.x;
    mEasedAngleX = m[0];
    mEasedAngleY = m[1];
    mEasedAngleZ = m[2];
}

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* Switches to state `i` and runs that state's enter handler. daPly_c's
 * St_YoshiPower_Init calls it with state 1 on the egg it holds. */
void daYegg_c::ChangeYeggState(int i) {
    mState = i;
    int j = mState;
    (this->*sYeggStates[j].pmf[0])();
}

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* Runs the current state's execute handler. */
void daYegg_c::RunState() {
    int j = mState;
    (this->*sYeggStates[j].pmf[1])();
}

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* recovered: shared common types */
/* Stall detector. Measures the horizontal distance from the position saved
 * on the previous call (mLastPos) to the current one, then saves the current
 * position. A move of 0x32000 (50 units) or more reloads mStallTimer to 0xf
 * and returns 0. A shorter move counts the timer down, and the function
 * returns 1 whenever the timer is zero after the countdown (first reached
 * after 15 shorter moves in a row; it stays 1 while the egg stays put), else
 * 0. */
int daYegg_c::IsStalled() {
    fx32 d = Vec3_HorzDist(&mLastPos, &mPos);
    mLastPos.x = mPos.x;
    mLastPos.y = mPos.y;
    mLastPos.z = mPos.z;
    if (d < FX32_CONST(50)) {
        if (DecIfAbove0_Byte(&mStallTimer) == 0)
            return 1;
    } else {
        mStallTimer = YEGG_STALL_FRAMES;
    }
    return 0;
}

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* recovered: shared common types */
/* Eases the X and Z tilt (mAngle.x, mAngle.z) toward a target pair, each by a
 * quarter of the remaining angle, at most 0x1000 (a 16th of a turn) a call
 * (UpdateAngle). On the ground the pair comes from the floor normal
 * (GetPitchAlongHeading evaluated at the Y angle and at the Y angle minus 0x4000, a
 * quarter turn). In the air it is the daPly_c's own X and Z angles when mState
 * is 0 and there is a daPly_c, and 0 otherwise. */
void daYegg_c::UpdateTilt() {
    short e4 = 0;
    short e6 = 0;
    if (mWithMeshClsn.IsOnGround()) {
        struct Vector3 n;
        dBgPi *fr = mWithMeshClsn.GetFloorResult();
        fr->surface.CopyNormalTo(n);
        e4 = GetPitchAlongHeading(&n, mAngle.y);
        e6 = GetPitchAlongHeading(&n, (mAngle.y - DEG(90)));
    } else {
        if (mState == 0) {
            daPly_c *p = mPlayer;
            if (p != 0) {
                e4 = p->mAngle.x;
                e6 = p->mAngle.z;
            }
        }
    }
    UpdateAngle(mAngle.x, e4, YEGG_TILT_DIVISOR, DEG(22.5));
    UpdateAngle(mAngle.z, e6, YEGG_TILT_DIVISOR, DEG(22.5));
}

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* Drop shadow, called from Behavior. Skipped when the followed daPly_c's
 * mOpacity is below 1. It probes the floor with a dBgCh_Gnd from 0x28000 (40
 * units) above the egg (its +0x44 is the floor height, dBgCh_Gnd's clsnY);
 * r5 is the egg's height over that floor when one was found (the probe's start
 * point otherwise), at least 0x1000 (1 unit), and r4 the
 * shadow size, 0x50000 (80 units) less 3/32 of r5 and never below 0xa000 (10
 * units). It fills mShadowMtx with a Y rotation and the position >> 3, then
 * draws the shadow, cylinder or cuboid by the variant bit, unless the egg's
 * flags have 0x40000 (dActor_c.h lists 0x020000 / 0x040000 as yoshi-mouth
 * states written by actor code), or the daPly_c's word at +0x37c is nonzero, or either of
 * IsHangingFromCeiling / IsHangingFromLedge says so for the daPly_c. */
void daYegg_c::UpdateShadow() {
    Vector3 v;
    int r5;
    int r4;

    if (mPlayer->mOpacity < 1)
        return;

    v.x = mPos.x;
    v.y = mPos.y;
    v.z = mPos.z;
    v.y += FX32_CONST(40);
    dBgCh_Gnd rg;
    rg.SetObjAndPos(v, 0);
    r4 = v.y;
    if (rg.DetectClsn())
        r4 = rg.clsnY;
    r5 = mPos.y - r4;
    if (r5 <= FX32_CONST(1)) r5 = FX32_CONST(1);
    r4 = FX32_CONST(80) - FX_MUL(r5, FX32_CONST(0.09375));
    if (r4 < FX32_CONST(10)) r4 = FX32_CONST(10);
    Matrix4x3_FromRotationY(&mShadowMtx, mAngle.y);
    mShadowMtx.t.x = mPos.x >> 3;
    mShadowMtx.t.y = mPos.y >> 3;
    mShadowMtx.t.z = mPos.z >> 3;
    if (!IsInYoshiMouth(this) && mPlayer->mClimbClsn == 0 && !(mPlayer)->IsHangingFromCeiling() &&
        !mPlayer->IsHangingFromLedge()) {
        if (IsEvenParamVariant() == 0) {
            DropShadowRadHeight(mShadowModel, mShadowMtx, r4, r5 + FX32_CONST(40), YEGG_SHADOW_ALPHA);
        } else {
            DropShadowScaleXYZ(mShadowModel, mShadowMtx, r4, r5 + FX32_CONST(40), r4, YEGG_SHADOW_ALPHA);
        }
    }
}

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* Places the egg's model matrix, called from Behavior. With
 * daYegg_FLAG_ATTACHED set and a daPly_c, it copies the 12-word matrix
 * pointed to by the daPly_c's mCarryMatrix, shifts
 * its translation by (0x3f, 9, 0xb) and applies a ZXY rotation of
 * (-0x49f5, -0xc17, -0x293f), then moves the egg's mPos to the resulting
 * translation << 3 and returns; matrix units are mPos >> 3 throughout.
 * Otherwise it builds the matrix from the egg's own pose: the translation is
 * mPos with 0x14000 (20 units) added to Y, scaled by 1/8 (x << 9 >> 12, rounded),
 * rotated by (mAngle.x, mAngle.y, mAngle.z), and stored into the model's own
 * matrix (mAnmModel.mat4x3). */
void daYegg_c::UpdateModelMatrix() {
    int on = (mFlags & daYegg_FLAG_ATTACHED) != 0;
    if (on && mPlayer) {
        Vector3 v(0, 0, 0);
        gScratchMtx = *mPlayer->mCarryMatrix;
        Matrix4x3_ApplyInPlaceToTranslation(&gScratchMtx, YEGG_CARRY_OFFSET_X, YEGG_CARRY_OFFSET_Y, YEGG_CARRY_OFFSET_Z);
        Matrix4x3_ApplyInPlaceToRotationZXYExt(&gScratchMtx, YEGG_CARRY_ROT_Z, YEGG_CARRY_ROT_X, YEGG_CARRY_ROT_Y);
        v.x = gScratchMtx.t.x;
        v.y = gScratchMtx.t.y;
        v.z = gScratchMtx.t.z;
        mPos.x = v.x << 3;
        mPos.y = v.y << 3;
        mPos.z = v.z << 3;
        return;
    }
    Matrix4x3_FromTranslation(&gScratchMtx, FX_MUL(mPos.x, FX32_CONST(0.125)),
                              FX_MUL(mPos.y + FX32_CONST(20), FX32_CONST(0.125)),
                              FX_MUL(mPos.z, FX32_CONST(0.125)));
    Matrix4x3_ApplyInPlaceToRotationXYZExt(&gScratchMtx, mAngle.x, mAngle.y, mAngle.z);
    mAnmModel.mat4x3 = gScratchMtx;
}

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* Target search. If five actors have already been targeted it bursts the egg
 * (for the variant IsEvenParamVariant calls zero) and returns 0. Otherwise it
 * walks the actor list for the nearest actor, closer than `best` (the
 * caller's range), that is not the egg or the followed daPly_c, has profile
 * bit 0x10000000 and not the off-screen bit 0x8, is not in mTargetedIds and,
 * for the other variant, answers nonzero to vtable slot 20. The winner's
 * uniqueID is appended to mTargetedIds, becomes mTargetId and bumps
 * mTargetedCount; the winner is returned, or 0 if none qualified. `a1` is
 * not used. */
int daYegg_c::FindTarget(int a1, int best) {
    dActor_c *found;
    dActor_c *actor;
    int matched;
    /* Kept. The ROM reserves 0x10 bytes of frame it never
       touches; without this the function is 0x15c against 0x168. An unused
       `Vector3 pos;` reproduces it exactly, but a dead local only sizes the
       frame too, so it buys nothing over this one. A used copy, `Vector3 pos
       = actor->mPos;` in the loop or `= mPos;` at the top, keeps its stores:
       0x180. */
    struct P { int a, b, c, d; };
    /* Kept: a const Vector3 & to actor->mPos, a Vector3 temporary argument, and a
       VecFx32 copy are 0x15c, 0x184 and 0x178 against 0x168. */
    volatile struct P _p;
    struct P *_q = const_cast<struct P *>(&_p);

    if (mTargetedCount >= YEGG_NUM_TARGETS) {
        if (IsEvenParamVariant() == 0) {
            this->BurstAndPayOut();
        }
        return 0;
    }

    found = 0;
    for (actor = dActor_c::Next(0); actor != 0; actor = dActor_c::Next(actor)) {
        if (actor == this)
            continue;
        if (actor == (dActor_c *)mPlayer)
            continue;
        if (!IsFlagSet(actor, YEGG_TARGET_FLAG))
            continue;
        if (IsOffScreen(actor))
            continue;
        matched = 0;
        for (int i = 0; i < YEGG_NUM_TARGETS; i++) {
            int bv = mTargetedIds[i];
            if (bv == actor->uniqueID)
                matched = 1;
        }
        if (matched != 0)
            continue;
        if (IsEvenParamVariant() != 0) {
            if (actor->Virtual50() == 0)
                continue;
        }
        {
            int d = Vec3_Dist(&mPos, &actor->mPos);
            if (d < best) {
                best = d;
                found = actor;
            }
        }
    }
    if (found != 0) {
        int idx = mTargetedCount;
        mTargetedIds[idx] = found->uniqueID;
        mTargetId = found->uniqueID;
        mTargetedCount += 1;
    }
    return (int)found;
}

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* recovered: shared common types, declarations from a shared header */
/* recovered: shared common types */
/* The burst. Does nothing if mBurstDone is already set. Otherwise it pays out
 * (PayOut), and when the star bit is set gives up the tracked
 * star slot and spawns a SILVER_STAR (param1 0x10) 40 units above the egg,
 * which SeekNewMarker then takes together with the daPly_c. It then
 * starts four particle effects (ids 0x3f to 0x42) at the egg, marks the egg
 * for destruction, plays Sound::PlayCharVoice id 0x103 at its camera-space
 * position and sets mBurstDone. d_a_ply_methods.cpp still calls the free
 * function on the held egg. */
void daYegg_c::BurstAndPayOut() {
    struct Vector3 pos;
    char* spawned;
    int xv, zv, yv, sy;

    if (mBurstDone != 0)
        return;

    PayOut();

    yv = mPos.y;
    zv = mPos.z;
    sy = yv + FX32_CONST(40);
    xv = mPos.x;
    pos.x = xv;
    pos.y = sy;
    pos.z = zv;
    if (HasStarPayout() != 0) {
        UntrackStar(mStarSlot);

        spawned = (char *)dActor_c::Spawn(ACTOR_SILVER_STAR, YEGG_SILVER_STAR_PARAM, pos, 0, mPlayer->mAreaId, -1);
        if (spawned != 0) {
            ((daStar_c *)spawned)->SeekNewMarker(mPlayer, 1);
        }
    }

    Particle::System::NewSimple(kPtclYoshiEggBreakA, mPos.x, mPos.y, mPos.z);
    Particle::System::NewSimple(kPtclYoshiEggBreakB, mPos.x, mPos.y, mPos.z);
    Particle::System::NewSimple(kPtclYoshiEggBreakC, mPos.x, mPos.y, mPos.z);
    Particle::System::NewSimple(kPtclYoshiEggBreakD, mPos.x, mPos.y, mPos.z);
    MarkForDestruction();
    Sound::PlayCharVoice(0, NCS_SE_PT_YOSSY_EGG_BURST, mCamSpacePos);

    mBurstDone = 1;
}

static inline int IsPlayerActor(dActor_c *actor) {
    return actor->actorID == ACTOR_PLAYER;
}

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* recovered: shared common types, declarations from a shared header */
/* recovered: shared common types */
/* Matched byte-for-byte with mwccarm 1.2/sp2p3 (ov002).
 */
/* Contact handling, run each frame the egg is flying. The actor that touched
 * the egg's cylinder is looked up from the cylinder's otherOwner
 * (mdCcAc_c.otherOwner, +0x134); the answer is 0 and nothing happens if
 * there is none or it is the followed daPly_c. When it is some other actor of
 * type PLAYER (any daPly_c-type actor except the followed one):
 * if the cylinder's hit flags (mdCcAc_c.hitFlags, +0x130) have bit 0x8000 the
 * egg enters state 3 and returns 1; if none of the bits 0x26fe0 are set, the
 * daPly_c is hurt (daPly_c::Hurt at the egg's position with 1, 12 units in
 * fx32, 1, 0, 1). When the touched actor is one of the six burst actors
 * (BOMBKING, HOLHEI, KURIKING, KURIBO_L, WANWAN, WANWAN2) the egg bursts and
 * returns 1. When it is the actor currently sought (mTargetId) the egg pays
 * out, re-enters state 1 and returns 1. Any other case returns 0. */
int daYegg_c::HandleCylinderHit() {
    daPly_c *actor;
    struct dActor_c* other;
    u32 id;
    u32 flags;
    u16 type;

    id = mdCcAc_c.otherOwner;
    if (id != 0) {
        actor = static_cast<daPly_c *>(dActor_c::FindWithID(id));
        if (actor != 0 && actor != (struct dActor_c *)mPlayer) {
            {
                if (IsPlayerActor(actor)) {
                    flags = mdCcAc_c.hitFlags;
                    if (flags & DCC_YOSHI_TONGUE) {
                        this->ChangeYeggState(daYegg_STATE_DROP);
                        return 1;
                    }
                    if (!(flags & YEGG_PLAYER_ATTACK_MASK)) {
                        struct Vector3 pos;
                        pos.x = mPos.x;
                        pos.y = mPos.y;
                        pos.z = mPos.z;
                        actor->Hurt(pos, 1, FX32_CONST(12), 1, 0, 1);
                    }
                }
            }

            type = actor->actorID;
            switch (type) {
            case ACTOR_BOMBKING:
            case ACTOR_HOLHEI:
            case ACTOR_KURIKING:
            case ACTOR_KURIBO_L:
            case ACTOR_WANWAN:
            case ACTOR_WANWAN2:
                this->BurstAndPayOut();
                return 1;
            }

            other = 0;
            id = mTargetId;
            if (id != 0) {
                other = dActor_c::FindWithID(id);
            }
            if (other == actor) {
                PayOut();
                this->ChangeYeggState(daYegg_STATE_SEEK);
                return 1;
            }
        }
    }
    return 0;
}

/* recovered: named members + shared header, real C++ method */
/* Releases the two shared animation files and, if the egg pays a blue coin,
   unloads the blue-coin model InitResources loaded. */
int daYegg_c::CleanupResources()
{
    gYEggRunAnimationFile.Release();
    gYEggWaitAnimationFile.Release();
    if (HasBlueCoinPayout() != 0)
        UnloadBlueCoinModel();
    return 1;
}

/* recovered: named members + shared header, real C++ method -- vtable slot 9 */
/* Draws the egg's model unless it is hidden: skipped when mFlags has 0x40000,
   when the followed daPly_c is inside a cannon, or when the daPly_c's opacity
   is below 1. */
int daYegg_c::Render()
{
    if (IsInYoshiMouth(this))
        return 1;

    if (mPlayer->IsInsideOfCannon())
        return 1;
    if (mPlayer->mOpacity < 1)
        return 1;
    mAnmModel.Render(0);
    return 1;
}

/* recovered: named members + shared header, real C++ method, declarations from a shared header */
/* recovered: named members + shared header, real C++ method */
/* Per-frame update: runs the current state's execute handler and advances the
 * model animation. In every state but 1 the egg takes the followed daPly_c's
 * opacity; while that opacity is below 10 it is also pinned to the daPly_c's
 * position plus the vector (0, 0, -104 units) rotated by the daPly_c's angles.
 * In state 1 it is fully opaque (31). Then it places the model matrix
 * (UpdateModelMatrix), draws the drop shadow (UpdateShadow), moves to
 * the next payout slot once the current one is paid, and bursts when all five
 * slots are used. */
int daYegg_c::Behavior()
{
    Vector3 vin;
    Vector3 vmid;
    Vector3 vout;
    RunState();
    mAnmModel.Advance();
    if (mState != daYegg_STATE_SEEK) {
        if (mPlayer->mOpacity < YEGG_FAINT_PLAYER_OPACITY) {
            /* BOTH oddities below are load-bearing, measured one at a time.

               `ang` must stay a pointer: reading the three angles as
               mPlayer->mAngle.x/.y/.z instead reloads mPlayer per field and
               changes the function's size.

               `vin.z` really is written twice. Dropping the dead first store
               also changes the size, so the ROM's own source had it. */
            s16 *ang;
            vin.z = 0;
            vin.z = -FX32_CONST(104);
            vin.x = 0;
            vin.y = 0;
            vmid.x = 0;
            vmid.y = 0;
            vmid.z = 0;
            ang = &mPlayer->mAngle.x;
            Matrix4x3_FromRotationZXYExt(&gScratchMtx, ang[0], ang[1], ang[2]);
            MTX_MultVec43(&vin, &gScratchMtx, &vmid);
            Vec3_Add(&vout, &mPlayer->mPos, &vmid);
            mPos.x = vout.x;
            mPos.y = vout.y;
            mPos.z = vout.z;
        }
        mAnmModel.ApplyOpacity(mPlayer->mOpacity, 0);
    } else {
        mAnmModel.ApplyOpacity(YEGG_ALPHA_FULL, 0);
    }
    UpdateModelMatrix();
    UpdateShadow();
    if (mPayoutDone[mPayoutIdx] != 0)
        mPayoutIdx++;
    if (mPayoutIdx >= YEGG_NUM_TARGETS) {
        this->BurstAndPayOut();
    }
    return 1;
}

/* recovered: named members + shared header, real C++ method
 *
 * Vtable slot 0. This was the last daYegg_c function still written as a C free
 * function reaching every field through a raw offset -- it named not one member,
 * which is why it could not even include its own header once daYegg_c became a
 * real dEnemyBase_c subclass.
 *
 * Sets up the egg: mParamHigh from param1; the model by the variant
 * (IsEvenParamVariant picks which of the two models at sEggModelFiles
 * and whether the shadow is a cylinder or a cuboid); the idle animation;
 * gravity -0x2000 (-2 units per frame squared) and a terminal velocity of
 * -0x3c000 (-60 units per frame); and the starting state from param1 & 3. The
 * same two bits choose the size: states 0 and 1 are normal size (scale 1.0,
 * collision cylinder 0x46000 by 0x8c000, i.e. 70 by 140 units, ground-collision
 * radius and height 0x28000 = 40 units), state 2 is the big egg (scale 2.0,
 * 0x78000 by 0xa0000 = 120 by 160 units, ground-collision radius and height
 * 0x64000 = 100 units), state 3 gets neither.
 * The cylinder's own flags 0x200002 and hit mask 0xa08000 are left as raw
 * numbers. It then clears the targeted-ID list, seeds both angle triples from
 * the actor's own angles, arms mStallTimer, loads the blue-coin model if the
 * egg pays one and tracks a star slot if it pays the star. */
int daYegg_c::InitResources()
{
    int idx;
    int i;

    mParamHigh = (param1 >> 4);

    idx = 0;
    if (IsEvenParamVariant() != 0)
        idx = 1;

    dExtFrameCtrl_c::LoadFile(gYEggRunAnimationFile);
    dExtFrameCtrl_c::LoadFile(gYEggWaitAnimationFile);
    if (mAnmModel.SetFile((BMD_File *)sEggModelFiles[idx]->filePtr, 1, -1) == 0)
        return 0;

    if (IsEvenParamVariant() == 0) {
        if (mShadowModel.InitCylinder() == 0)
            return 0;
    } else {
        if (mShadowModel.InitCuboid() == 0)
            return 0;
    }

    mAnmModel.SetAnim((BCA_File *)gYEggWaitAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);

    mAreaId = -1;
    mSpawnPos.x = mPos.x;
    mSpawnPos.y = mPos.y;
    mSpawnPos.z = mPos.z;
    mVertAccel = -FX32_CONST(2);
    mTerminalVelocity = -FX32_CONST(60);
    mState = param1 & YEGG_VARIANT_MASK;

    switch (mState) {
    case 0:
    case 1:
        mScale.x = FX32_ONE;
        mScale.y = FX32_ONE;
        mScale.z = FX32_ONE;
        mdCcAc_c.Init(this, FX32_CONST(70), FX32_CONST(140), DCC_CHAR_MOVEMENT | DCC_ENEMY, DCC_YOSHI_TONGUE | DCC_ENEMY | DCC_PLAYER_INTERACT);
        mWithMeshClsn.Init(this, FX32_CONST(40), FX32_CONST(40), 0, 0);
        break;
    case YEGG_LARGE_VARIANT:
        mScale.x = FX32_CONST(2);
        mScale.y = FX32_CONST(2);
        mScale.z = FX32_CONST(2);
        mdCcAc_c.Init(this, FX32_CONST(120), FX32_CONST(160), DCC_CHAR_MOVEMENT | DCC_ENEMY, DCC_YOSHI_TONGUE | DCC_ENEMY | DCC_PLAYER_INTERACT);
        mWithMeshClsn.Init(this, FX32_CONST(100), FX32_CONST(100), 0, 0);
        break;
    default:
        break;
    }

    for (i = 0; i < YEGG_NUM_TARGETS; i++)
        mTargetedIds[i] = 0;

    mEasedAngleX = mAngle.x;
    mEasedAngleY = mAngle.y;
    mEasedAngleZ = mAngle.z;
    mGoalAngleX = mAngle.x;
    mGoalAngleY = mAngle.y;
    mGoalAngleZ = mAngle.z;
    mStallTimer = YEGG_STALL_FRAMES;

    if (HasBlueCoinPayout() != 0)
        LoadBlueCoinModel();
    if (HasStarPayout() != 0)
        mStarSlot = TrackStar(0, 1);
    return 1;
}

/* -------------------------------------------------------------------------- */
/* -------------------------------------------------------------------------- */
/* recovered: vtable identified, globals resolved */
/* `new daYegg_c` is the whole sequence the loose factory spelled by hand:
 * fBase_c::operator new(0x42c), dEnemyBase_c's base constructor, the vptr
 * store, then the four member constructors in declaration order. */
daYegg_c *daYegg_c_classInit(void) {
    return new daYegg_c;
}

/* The state table ChangeYeggState / RunState dispatch
   through: two member-function pointers per state, enter then execute.
   Retail stores the records as compiler temporaries in .data
 and the live table in .bss. */
Entry sYeggStates[4] = {
    {&daYegg_c::EnterFollowPlayer, &daYegg_c::ExecuteFollowPlayer},
    {&daYegg_c::EnterSeek, &daYegg_c::ExecuteSeek},
    {&daYegg_c::EnterWobble, &daYegg_c::ExecuteWobble},
    {&daYegg_c::EnterDrop, &daYegg_c::ExecuteDrop},
};

/* The two egg models, normal then the other variant. */
SharedFilePtr *const sEggModelFiles[2] = {
    &gYoshiEggModelFile,
    &gYoshiCubeEggModelFile,
};

/* Initialized data this file is the only complete referrer for. */
const short sEggWobbleDirections[8] = {0x800, 0x0, -0x800, 0x0, 0x0, 0x800, 0x0, -0x800};
