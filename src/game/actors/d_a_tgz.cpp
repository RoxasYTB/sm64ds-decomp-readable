//cpp
/* daTgz_c -- the Spiny on the castle roof, ov077.
 *
 * Six PMF state records (SetState picks one): 0 Spin, 1 Walk, 2 Knockback,
 * 3 YoshiMouth, 4 Spit, 5 KnockedAway. State 0 is the
 * spinning bounce that settles back into the walk (state 1); state 4 spins
 * the same way after its carrier lets go. State 5 is the knock-away: it springs
 * up at vertical speed 40.0, flips backward 0x1000 a frame, and on landing
 * (or 45 frames later) drops a coin, poofs and is destroyed. It caches the
 * water surface under it once, splashes on entry, and poofs away if it sinks
 * too far or drops below course 0x1c's floor. Outside states 4 and 5, while
 * it is more than 1500.0 from the player it stops updating and counts
 * mDespawnTimer down from 44 frames, then is destroyed with no poof.
 *
 * Load-bearing:
 *   Function order is ROM-ascending. `#pragma defer_codegen off` makes
 *   CodeWarrior emit each definition where it stands, and the destructor pair
 *   comes out D1 then D0. One ~daTgz_c() emits both; a hand-mangled D0 next
 *   to it is the mwccarm ICE (ELFgen.c:483).
 *
 * deslop leftovers:
 * - St_Spit_Init and St_YoshiMouth_Main: carrier->mPos.x/.y/.z is -4
 *   (0x17c->0x178, 0xac->0xa8). The ROM keeps add #0x5c then [0]/[4]/[8].
 */
#include "decl_common.h"
#include "ParticleIds.h"
#include "Particle__System.h"
#include "nitro/fx/fx.h"
#include "daTgz_c.h"
#include "daPly_c.h"
#include "SharedFilePtr.h"
#include "Sound.h"
#include "dBgCh_Gnd.h"
#include "decl_Particle.h"
#include "dBgCh_Actr.h"
#include "math/Approach.h"
#include "math/CalcLib.h"
#include "SpawnInfo.h"
#include "math/MtxStack.h"
#include "LevelRng.h"
#include "nitro/fx/fx_cp.h"
#include "nitro/fx/fx_trig.h"
#include "sound_data.h"
#include "Sublevel.h"

#define TGZ_HURT_DAMAGE 2  /* second argument of daPly_c::Hurt for this actor's attacks */

/* Timer lengths and thresholds, named after the function and the timer member they belong to. */
#define TGZ_ST_KNOCKED_AWAY_INIT_ACTION_TIMER_FRAMES 45
#define TGZ_INIT_RESOURCES_DESPAWN_TIMER_FRAMES 44

/* Positions are shifted right by this to build a model or shadow matrix translation. */
#define TGZ_POS_SHIFT 3

/* Collider masks: hit flags this actor reacts to / tests for (see DCC_* in dCc_c.h). */
#define TGZ_VULN_FLAGS (DCC_MEGA_CHARACTER | DCC_PUNCH | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK | DCC_EGG | DCC_YOSHI_TONGUE | DCC_FIRE)

/* Opacity (0..31) of the drop shadow. */
#define TGZ_SHADOW_ALPHA 15
#define TGZ_GROUND_PROBE_HEIGHT FX32_CONST(200) /* the ground probe starts this far above it */
#define TGZ_TUMBLE_SPEED 0x4e20 /* mAngle.x advance per frame while it tumbles after a hit */
#define TGZ_DROP_BOUNCE_PERCENT 60 /* the knocked-away and spit-out bounces keep this share of the fall speed */
#define TGZ_KNOCKBACK_BOUNCE_PERCENT 50 /* the knockback bounce keeps this share */
#define TGZ_PERCENT 100
#define TGZ_DROWN_DEPTH FX32_CONST(200) /* it disappears this far below the water surface */
#define TGZ_TURN_RATE 0x64 /* ApproachLinear step of its yaw toward mTurnTarget, angle units per frame */
#define TGZ_WALK_SPEED 0x1b33 /* mHorzSpeed once it starts walking: ~1.7 units per frame */
#define TGZ_PROFILE_FLAG_10000000 0x10000000 /* profile-authored mFlags bit (consumer not recovered), set when it lands from the spit state */

#pragma defer_codegen off

/* gTgzStates indices: the state SetState installs. */
#define STATE_SPIN 0
#define STATE_WALK 1
#define STATE_KNOCKBACK 2
#define STATE_YOSHI_MOUTH 3
#define STATE_SPIT 4
#define STATE_KNOCKED_AWAY 5

/* dActor_c::mFlags bits, after the bit table in include/dActor_c.h. */
#define MFLAG_YOSHI_MOUTH_A 0x20000
#define MFLAG_YOSHI_MOUTH_B 0x40000


/* Actor ids, from symbols/actor_debug_names.tsv. */
#define ACTOR_PLAYER 191

/* The BCA gTgzWalkAnimFile has loaded. */
#define TGZ_BCA (gTgzWalkAnimFile.filePtr)

/* Runtime asset handle, distinct from the NitroFS file ID. */
enum daTgz_c_AssetId { ASSET_TOGEZO_WALK_BCA = 0x042b };

AnimFile gTgzWalkAnimFile(ASSET_TOGEZO_WALK_BCA);

/* One {enter, update} record per state; SetState selects one and
 * CallStateEnter and CallStateUpdate call through it. State 1's entry returns
 * nothing, so its pointer is cast to the shared record type. */
typedef daTgz_c::StateFunc TgzState;
typedef daTgz_c::State TgzStateRecord;

TgzStateRecord gTgzStates[6] = {
    {&daTgz_c::St_Spin_Init, &daTgz_c::St_Spin_Main},
    {(TgzState)&daTgz_c::St_Walk_Init, &daTgz_c::St_Walk_Main},
    {&daTgz_c::St_Knockback_Init, &daTgz_c::St_Knockback_Main},
    {&daTgz_c::St_YoshiMouth_Init, &daTgz_c::St_YoshiMouth_Main},
    {&daTgz_c::St_Spit_Init, &daTgz_c::St_Spit_Main},
    {&daTgz_c::St_KnockedAway_Init, &daTgz_c::St_KnockedAway_Main},
};

extern "C" {
/* Lakitu's model handles, owned and constructed by d_a_jgm.cpp's static init. */
extern ModelFile gPaipoModelFile;
extern ModelFile gTogezoModelFile;

extern int gWaterHeight;
extern signed char gCurrentSublevel;
}
int SurfaceInfo_TestFlag0x20(int *p);
void PlayBank3SoundAtPosition(unsigned int id, const Vector3 *pos);

/* Vtable slot 16. The compiler writes the whole body: one vtable store, the
 * members in reverse, then ~dActor_c. Slot 17 (D0) is the deleting variant of
 * this same definition. */
daTgz_c::~daTgz_c()
{
}

/* Vtable slot 18. */
int daTgz_c::OnYoshiTryEat()
{
    return YOSHI_EAT_HOLD;
}

/* Vtable slot 29: the height an egg aims at (30.0). */
int daTgz_c::OnAimedAtWithEgg()
{
    return FX32_CONST(30);
}

/* Until one is found, probe for a water surface below the Spiny and cache
 * its height in mWaterY. Returns how far above it the Spiny is (0 while
 * nothing has been found). */
int daTgz_c::GetHeightAboveWater() {
    if (this->mWaterY == 0) {
        dBgCh_Gnd rg;
        Vector3 pos;
        {
            int y = this->mPos.y;
            int z = this->mPos.z;
            int y2 = y + FX32_CONST(200);
            int x = this->mPos.x;
            pos.x = x;
            pos.y = y2;
            pos.z = z;
        }
        rg.SetObjAndPos(pos, this);
        rg.StartDetectingWater();
        if (rg.DetectClsn() != 0 && SurfaceInfo_TestFlag0x20((int *)&rg.surface) != 0)
            this->mWaterY = rg.clsnY;
        else
            return 0;
        rg.StopDetectingWater();
    }
    return this->mPos.y - this->mWaterY;
}

/* Is the Spiny below the cached water surface? */
int daTgz_c::IsUnderwater() {
    int waterY = this->mWaterY;
    if (waterY == 0)
        return 0;
    return waterY > this->mPos.y;
}

/* Toxic floor destroys the Spiny. A sloped floor rewrites vertical speed
 * from mSpeed.x/mSpeed.z and pitches mAngle.x/mAngle.z to the normal. */
void daTgz_c::UpdateGroundCollision(dBgCh_Actr *clsn) {
    Vector3 pos;
    Vector3 normal;
    Vector3 wallnormal;

    dBgCh_Actr_UpdateDiscreteNoLava_veneer(clsn);
    if (clsn->IsOnGround()) {
        dBgCh_Gnd rc;
        {
            int actorY = this->mPos.y;
            int pz = this->mPos.z;
            int py = actorY + TGZ_GROUND_PROBE_HEIGHT;
            pos.x = this->mPos.x;
            pos.y = py;
            pos.z = pz;
        }
        rc.StartDetectingToxic();
        rc.SetObjAndPos(pos, this);
        if (rc.DetectClsn()) {
            if (CLPS_IsToxic((int *)&rc.surface) != 0 && this->mPos.y < rc.clsnY) {
                this->PoofDust();
                PlayBank3SoundAtPosition(NCS_SE_SCT_ENEMYDOWN, &this->mCamSpacePos);
                this->MarkForDestruction();
                return;
            }
            {
                dBgPi *fr = clsn->GetFloorResult();
                fr->surface.CopyNormalTo(normal);
            }
            if (normal.y != 0) {
                this->mSpeed.y =
                    -(FX_Div(FX_MUL(normal.x, this->mSpeed.x) + FX_MUL(normal.z, this->mSpeed.z),
                             normal.y) +
                      FX32_CONST(8));
            }
            this->mAngle.x = this->GetPitchAlongHeading(&normal, this->mAngle.y);
            this->mAngle.z = this->GetPitchAlongHeading(&normal, (this->mAngle.y - DEG(90)));
        }
    }
    if (clsn->IsOnWall()) {
        dBgPi *wr = clsn->GetWallResult();
        wr->surface.CopyNormalTo(wallnormal);
    }
}

/* Hit response while walking or spinning. Egg and the knock-up destroy or
 * launch; a shell / metal / attack hit in state 1 starts the chase. */
void daTgz_c::HandlePlayerCollision() {
    daPly_c *player;
    int b;

    if (this->FindEgg(this->mdCcAc_c) != 0) {
        Vector3 v;
        v.x = this->mPos.x;
        v.y = this->mPos.y;
        v.z = this->mPos.z;
        this->SpawnCoins(v, 1, FX32_CONST(2), 0);
        this->PoofDust();
        PlayBank3SoundAtPosition(NCS_SE_SCT_ENEMYDOWN, &this->mCamSpacePos);
        this->MarkForDestruction();
        return;
    }

    {
        unsigned int id = this->mdCcAc_c.otherOwner;
        if (id == 0)
            return;
        player = (daPly_c *)dActor_c::FindWithID(id);
    }
    if (player == 0)
        return;

    b = (player->actorID == ACTOR_PLAYER);
    if (b == 0)
        return;

    b = ((this->mFlags & MFLAG_YOSHI_MOUTH_A) != 0);
    if (b != 0) {
        this->SetState(STATE_YOSHI_MOUTH);
        return;
    }

    if ((this->mdCcAc_c.hitFlags & (DCC_PUNCH | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK | DCC_FIRE)) || player->IsOnShell() != 0 || player->mIsMetal != 0) {
        if (this->mState != STATE_WALK)
            return;
        Sound::PlayBank0(NCS_SE_PT_ENEMY_HIT, this->mCamSpacePos);
        this->mChasePlayer = player;
        this->SetState(STATE_KNOCKBACK);
        return;
    }

    if (this->mdCcAc_c.hitFlags & DCC_MEGA_CHARACTER) {
        this->mPrevAngle.y = Vec3_HorzAngle(&player->mPos, &this->mPos);
        player->IncMegaKillCount();
        this->SetState(STATE_KNOCKED_AWAY);
        return;
    }

    if (this->mState == STATE_SPIT)
        return;

    {
        Vector3 v;
        v.x = this->mPos.x;
        v.y = this->mPos.y;
        v.z = this->mPos.z;
        player->Hurt(v, TGZ_HURT_DAMAGE, FX32_CONST(12), 1, 0, 1);
    }
}

static inline int IsPlayerActor(dActor_c *actor) {
    return actor->actorID == ACTOR_PLAYER;
}

static inline int IsBeingEaten(dActor_c *actor) {
    return (actor->mFlags & MFLAG_YOSHI_MOUTH_A) != 0;
}

/* Hit response during the spin. Mega sets the heading away from the player
 * (Vec3_HorzAngle takes the angle from its first point to its second) and
 * turns the model the other way to face him, then knocks it away; fire is
 * ignored; anything else hurts the player. */
void daTgz_c::HandlePlayerCollisionSpinning() {
    unsigned int id = this->mdCcAc_c.otherOwner;
    if (id == 0)
        return;
    daPly_c *player = (daPly_c *)dActor_c::FindWithID(id);
    if (player == 0)
        return;
    if (!IsPlayerActor(player))
        return;
    if (IsBeingEaten(this)) {
        this->SetState(STATE_YOSHI_MOUTH);
        return;
    }
    int flags = this->mdCcAc_c.hitFlags;
    if ((flags & DCC_MEGA_CHARACTER) != 0) {
        this->mPrevAngle.y = Vec3_HorzAngle(&player->mPos, &this->mPos);
        this->mAngle.y = this->mPrevAngle.y + DEG(180);
        player->IncMegaKillCount();
        this->SetState(STATE_KNOCKED_AWAY);
        return;
    }
    if ((flags & DCC_FIRE) != 0)
        return;
    Vector3 v;
    v.x = this->mPos.x;
    v.y = this->mPos.y;
    v.z = this->mPos.z;
    player->Hurt(v, TGZ_HURT_DAMAGE, FX32_CONST(12), 1, 0, 1);
}

/* Tumble matrix: translate to pos>>3, up by the egg-aim height, rotate, then
 * back down by that height, and keep the result on the anim model's matrix. */
void daTgz_c::UpdateTumbleMatrix() {
    int v[3];
    Vec3_Asr(reinterpret_cast<Vector3 *>(v), &this->mPos, TGZ_POS_SHIFT);
    Matrix4x3_FromTranslation(&gScratchMtx, v[0], v[1], v[2]);
    int aimHeight = this->OnAimedAtWithEgg();
    Matrix4x3_ApplyInPlaceToTranslation(&gScratchMtx, 0, aimHeight >> 3, 0);
    Matrix4x3_ApplyInPlaceToRotationZXYExt(&gScratchMtx, this->mAngle.x, this->mAngle.y,
                                           this->mAngle.z);
    int aimHeightAgain = this->OnAimedAtWithEgg();
    Matrix4x3_ApplyInPlaceToTranslation(&gScratchMtx, 0, (-aimHeightAgain) >> 3, 0);
    this->mAnmModel.mat4x3 = gScratchMtx;
}

/* Upright matrix on the still model in states 0 and 4, otherwise on the anim. */
void daTgz_c::UpdateModelMatrix() {
    int v = this->mState;
    int b = 1;
    Matrix4x3 *m;
    if (v != 0)
        b = (v == STATE_SPIT);
    if (b)
        m = &this->mModel.mat4x3;
    else
        m = &this->mAnmModel.mat4x3;
    Matrix4x3_FromRotationZXYExt(m, this->mAngle.x, this->mAngle.y, this->mAngle.z);
    m->t.x = this->mPos.x >> 3;
    m->t.y = this->mPos.y >> 3;
    m->t.z = this->mPos.z >> 3;
}

static inline int IsInYoshiMouth(dActor_c *actor) {
    return (actor->mFlags & MFLAG_YOSHI_MOUTH_B) != 0;
}

void daTgz_c::UpdateMatrixAndShadow() {
    if (IsInYoshiMouth(this))
        return;
    if (this->mState == STATE_KNOCKED_AWAY)
        this->UpdateTumbleMatrix();
    else
        this->UpdateModelMatrix();
    this->mShadowMatrix.t.x = this->mPos.x >> 3;
    this->mShadowMatrix.t.y = this->mPos.y >> 3;
    this->mShadowMatrix.t.z = this->mPos.z >> 3;
    this->DropShadowRadHeight(this->mShadowModel, this->mShadowMatrix, FX32_CONST(80), FX32_CONST(800), TGZ_SHADOW_ALPHA);
}

/* State 5 update: tumble backward until the ground or the 45-frame timer. */
int daTgz_c::St_KnockedAway_Main() {
    mAngle.x = mAngle.x - DEG(22.5);
    mAnmModel.dExtFrameCtrl_c::Advance();
    UpdatePos(&mdCcAc_c);

    if (mHorzSpeed >= mWithMeshClsn.mRadius || mSpeed.y >= mWithMeshClsn.mRadius)
        dBgCh_Actr_UpdateContinuous_Veneer(&mWithMeshClsn);
    else
        dBgCh_Actr_UpdateDiscreteNoLava_veneer(&mWithMeshClsn);

    if (mWithMeshClsn.JustHitGround() || DecIfAbove0_Byte(&mActionTimer) == 0) {
        Vector3 v;
        v.x = mPos.x;
        v.y = mPos.y;
        v.z = mPos.z;
        SpawnCoins(v, 1, FX32_CONST(2), 0);
        PoofDust();
        PlayBank3SoundAtPosition(NCS_SE_SCT_ENEMYDOWN, &mCamSpacePos);
        MarkForDestruction();
    }
    return 1;
}

/* State 5 entry: launch upward at 40.0 and arm the 45-frame tumble. */
int daTgz_c::St_KnockedAway_Init() {
    Sound::PlayBank0(NCS_SE_PT_HIT_S, mCamSpacePos);
    mHorzSpeed = FX32_CONST(10);
    mSpeed.y = FX32_CONST(40);
    mAngle.x = 0;
    mAngle.z = 0;
    mActionTimer = TGZ_ST_KNOCKED_AWAY_INIT_ACTION_TIMER_FRAMES;
    mAnmModel.SetAnim((BCA_File *)TGZ_BCA, ANIM_LOOP, FX32_ONE, 0);
    mAnmModel.speed = FX32_CONST(4);
    int aimHeight = OnAimedAtWithEgg();
    Particle::System::NewSimple(kPtclKnockAwayA, mPos.x, mPos.y + aimHeight, mPos.z);
    int aimHeightAgain = OnAimedAtWithEgg();
    Particle::System::NewSimple(kPtclKnockAwayB, mPos.x, mPos.y + aimHeightAgain, mPos.z);
    mState = STATE_KNOCKED_AWAY;
    return 1;
}

/* State 4 update: the same spin as state 0, after the carrier lets go. */
int daTgz_c::St_Spit_Main() {
    Vector3 vec;
    int x, y, z;
    int d;

    mAngle.x = mAngle.x + TGZ_TUMBLE_SPEED;

    if (mHorzSpeed >= mWithMeshClsn.mRadius || mSpeed.y >= mWithMeshClsn.mRadius)
        dBgCh_Actr_UpdateContinuous_Veneer(&mWithMeshClsn);
    else
        dBgCh_Actr_UpdateDiscreteNoLava_veneer(&mWithMeshClsn);

    if (mWithMeshClsn.JustHitGround()) {
        mSpeed.y = mSpeed.y * -TGZ_DROP_BOUNCE_PERCENT / TGZ_PERCENT;
        if (mSpeed.y > FX32_CONST(8)) {
            x = mPos.x;
            y = mPos.y + FX32_CONST(40);
            z = mPos.z;
            vec.x = x;
            vec.y = y;
            vec.z = z;
            Particle::System::NewSimple(kPtclLandingDust, vec.x, vec.y, vec.z);
            PlayBank3SoundAt(NCS_SE_SCT_TGZ_BOUND, &mCamSpacePos);
        } else {
            mSpeed.y = 0;
            mAngle.x = 0;
            mWithMeshClsn.ClearLimMovFlag();
            this->SetState(STATE_WALK);
        }
    }

    d = mWaterY ? mPos.y - mWaterY : 0;
    if (d < -FX32_CONST(200)) {
        PoofDust();
        PlayBank3SoundAtPosition(NCS_SE_SCT_DISAPPEAR, &mCamSpacePos);
        MarkForDestruction();
    }

    UpdatePos(&mdCcAc_c);
    this->HandlePlayerCollision();
    mdCcAc_c.Clear();
    mdCcAc_c.Update();
    return 1;
}

/* State 4 entry: leave the carrier, pop up in front of it, and start spinning. */
int daTgz_c::St_Spit_Init() {
    dActor_c *carrier;
    s16 sinv;
    s16 cosv;
    s16 carrierYaw;
    Vector3 v;
    int one;

    mFlags &= ~ACTOR_FLAG_SPAT_OUT;
    mHorzSpeed = FX32_CONST(10);
    mSpeed.y = 0;

    carrier = mEatingPlayer;
    carrierYaw = carrier->mAngle.y;
    mAngle.x = 0;
    mAngle.y = carrierYaw;
    mAngle.z = 0;

    mPrevAngle.y = mAngle.y;

    carrier = mEatingPlayer;
    one = 1;
    int *src = &carrier->mPos.x;
    mPos.x = src[0];
    mPos.y = src[1];
    mPos.z = src[2];

    sinv = FX_SinIdx((u16)mAngle.y >> 4);
    mPos.x = mPos.x + FX_MUL(sinv, FX32_CONST(60));
    mPos.y = mPos.y + FX32_CONST(133);
    cosv = FX_CosIdx((u16)mAngle.y >> 4);
    mPos.z = mPos.z + FX_MUL(cosv, FX32_CONST(60));

    carrier = mEatingPlayer;
    {
        int ty = carrier->mPos.y;
        int tz = carrier->mPos.z;
        int ty2 = ty + FX32_CONST(80);
        int tx = carrier->mPos.x;
        v.x = tx;
        v.y = ty2;
        v.z = tz;
    }

    DetectRaycastClsn(v, mPos, one);

    mEatingPlayer = 0;
    mWithMeshClsn.SetLimMovFlag();

    mState = STATE_SPIT;
    return 1;
}

static inline int IsFlagSet(dActor_c *actor, u32 bit) {
    return (actor->mFlags & bit) != 0;
}

/* Held update: stick to the carrier, or on release enter state 4 / the walk. */
int daTgz_c::St_YoshiMouth_Main() {
    if (IsInYoshiMouth(this)) {
        dActor_c *carrier = mEatingPlayer;
        /* Address of the triple, then [0]/[4]/[8]. Three field loads fold the
           0x5c into the ldr and drop the add the ROM kept. */
        int *src = &carrier->mPos.x;
        mPos.x = src[0];
        mPos.y = src[1];
        mPos.z = src[2];
    }
    if (IsFlagSet(this, ACTOR_FLAG_SPAT_OUT))
        this->SetState(STATE_SPIT);
    else if (!IsBeingEaten(this) && !IsInYoshiMouth(this)) {
        mEatingPlayer = 0;
        this->SetState(STATE_WALK);
    }
    return 1;
}

/* State 3 (held) entry. */
int daTgz_c::St_YoshiMouth_Init() {
    mHorzSpeed = 0;
    mdCcAc_c.Clear();
    mState = STATE_YOSHI_MOUTH;
    return 1;
}

/* State 2 update: bounce, then stand up into the walk. */
int daTgz_c::St_Knockback_Main() {
    int v;

    dBgCh_Actr_UpdateDiscreteNoLava_veneer(&mWithMeshClsn);
    if (mWithMeshClsn.JustHitGround() != 0)
        mSpeed.y = mSpeed.y * -TGZ_KNOCKBACK_BOUNCE_PERCENT / TGZ_PERCENT;
    else if (mWithMeshClsn.IsOnGround() != 0) {
        mSpeed.y = 0;
        mWithMeshClsn.ClearLimMovFlag();
        mChasePlayer = 0;
        mPrevAngle.y = mAngle.y;
        this->SetState(STATE_WALK);
    }

    if (mWaterY != 0)
        v = mPos.y - mWaterY;
    else
        v = 0;

    if (v < -TGZ_DROWN_DEPTH) {
        PoofDust();
        PlayBank3SoundAtPosition(NCS_SE_SCT_DISAPPEAR, &mCamSpacePos);
        MarkForDestruction();
    }

    mAnmModel.dExtFrameCtrl_c::Advance();
    UpdatePos(&mdCcAc_c);
    this->HandlePlayerCollision();
    mdCcAc_c.Clear();
    mdCcAc_c.Update();
    return 1;
}

/* State 2 entry: hop away from the player that just hit us. mPrevAngle.y is
 * the heading dActor_c::UpdatePos integrates mHorzSpeed along, and
 * Vec3_HorzAngle(hitter, self) points from the hitter to us. */
int daTgz_c::St_Knockback_Init() {
    mHorzSpeed = FX32_CONST(5);
    mSpeed.y = FX32_CONST(13);
    short ang = Vec3_HorzAngle(&mChasePlayer->mPos, &mPos);
    mPrevAngle.y = ang;
    mWithMeshClsn.SetLimMovFlag();
    mState = STATE_KNOCKBACK;
    return 1;
}

/* State 1 update: walk, turning toward mTurnTarget, until the timer expires. */
int daTgz_c::St_Walk_Main() {
    int d;
    ApproachLinear(mAngle.y, mTurnTarget, TGZ_TURN_RATE);
    mPrevAngle.y = mAngle.y;
    mAnmModel.dExtFrameCtrl_c::Advance();
    this->HandlePlayerCollision();
    if (mWaterY)
        d = mPos.y - mWaterY;
    else
        d = 0;
    if (d < -FX32_CONST(200)) {
        PoofDust();
        PlayBank3SoundAtPosition(NCS_SE_SCT_DISAPPEAR, &mCamSpacePos);
        MarkForDestruction();
    }
    UpdatePos(&mdCcAc_c);
    this->UpdateGroundCollision(&mWithMeshClsn);
    mdCcAc_c.Clear();
    mdCcAc_c.Update();
    if (DecIfAbove0_Byte(&mActionTimer) == 0)
        this->SetState(STATE_WALK);
    return 1;
}

/* State 1 entry. */
void daTgz_c::St_Walk_Init() {
    mVertAccel = -FX32_CONST(2);
    mTerminalVelocity = -FX32_CONST(60);
    mAnmModel.SetAnim((BCA_File *)TGZ_BCA, ANIM_LOOP, FX32_ONE, 0);
    mAnmModel.speed = FX32_ONE;
    mWithMeshClsn.SetHeight(FX32_CONST(40));
    mHorzSpeed = TGZ_WALK_SPEED;
    mTurnTarget = RandomIntInternal(&gActorRng.value);
    mActionTimer = RandomIntInternal(&gActorRng.value);
    mState = STATE_WALK;
}

/* State 0 update: spin, splash, and settle into the walk. */
int daTgz_c::St_Spin_Main() {
    int underwater;
    int d;
    int x, y, z;
    Vector3 vec;

    mAngle.x = mAngle.x + TGZ_TUMBLE_SPEED;
    UpdatePos(&mdCcAc_c);
    this->HandlePlayerCollisionSpinning();
    mWithMeshClsn.SetLimMovFlag();
    dBgCh_Actr_UpdateContinuous_Veneer(&mWithMeshClsn);

    underwater = this->IsUnderwater();
    if (underwater) {
        if (mInWater == 0) {
            PlayBank3SoundAtPosition(NCS_SE_SCT_DIVE, &mCamSpacePos);
            Particle::System::NewBigSplash(mPos.x, gWaterHeight, mPos.z);
            mRippleId =
                Particle::System::New(mRippleId, kPtclRipple, mPos.x, gWaterHeight, mPos.z, 0, 0);
        }
        mVertAccel = -FX32_CONST(0.25);
        mTerminalVelocity = -FX32_CONST(5);
        mHorzSpeed = FX32_CONST(2);
    } else {
        mVertAccel = -FX32_CONST(2);
        mTerminalVelocity = -FX32_CONST(60);
        mHorzSpeed = FX32_CONST(4);
    }
    mInWater = underwater;

    if (mWithMeshClsn.JustHitGround()) {
        mSpeed.y = (mSpeed.y * -TGZ_DROP_BOUNCE_PERCENT) / TGZ_PERCENT;
        d = mWaterY ? mPos.y - mWaterY : 0;
        if (d < -FX32_CONST(200)) {
            PoofDust();
            PlayBank3SoundAtPosition(NCS_SE_SCT_DISAPPEAR, &mCamSpacePos);
            MarkForDestruction();
        } else if (mSpeed.y < FX32_CONST(10)) {
            mSpeed.y = 0;
            mAngle.x = mPrevAngle.x;
            mAngle.y = mPrevAngle.y;
            mAngle.z = mPrevAngle.z;
            mWithMeshClsn.ClearLimMovFlag();
            mFlags |= TGZ_PROFILE_FLAG_10000000;
            this->SetState(STATE_WALK);
        } else {
            x = mPos.x;
            y = mPos.y + FX32_CONST(40);
            z = mPos.z;
            vec.x = x;
            vec.y = y;
            vec.z = z;
            Particle::System::NewSimple(kPtclLandingDust, vec.x, vec.y, vec.z);
            PlayBank3SoundAt(NCS_SE_SCT_TGZ_BOUND, &mCamSpacePos);
        }
    }

    mdCcAc_c.Clear();
    mdCcAc_c.Update();
    return 1;
}

/* State 0 entry. */
int daTgz_c::St_Spin_Init() {
    mVertAccel = -FX32_CONST(2);
    mTerminalVelocity = -FX32_CONST(60);
    mHorzSpeed = FX32_CONST(4);
    mSpeed.y = FX32_CONST(25);
    mWithMeshClsn.SetLimMovFlag();
    mState = STATE_SPIN;
    return 1;
}

void daTgz_c::CallStateUpdate() {
    TgzState *p = &this->mStateDesc->update;
    (this->**p)();
}

void daTgz_c::CallStateEnter() {
    TgzState *p = &this->mStateDesc->enter;
    (this->**p)();
}

void daTgz_c::SetState(int i) {
    this->mStateDesc = &gTgzStates[i];
    this->CallStateEnter();
}

int daTgz_c::CleanupResources()
{
    gPaipoModelFile.Release();
    gTogezoModelFile.Release();
    gTgzWalkAnimFile.Release();
    return 1;
}

void daTgz_c::OnPendingDestroy()
{
}

int daTgz_c::Render()
{
    if (IsInYoshiMouth(this))
        return 1;
    int s = mState;
    if (s == STATE_SPIN || s == STATE_SPIT)
        mModel.Render(0);
    else
        mAnmModel.Render(0);
    return 1;
}

int daTgz_c::Behavior()
{
    if ((mState != STATE_WALK || mWithMeshClsn.IsOnGround()) && mState != STATE_SPIT && mState != STATE_KNOCKED_AWAY &&
        IsTooFarAwayFromPlayer(FX32_CONST(1500))) {
        if (DecIfAbove0_Byte(&mDespawnTimer) == 0) {
            MarkForDestruction();
            return 1;
        }
    } else {
        this->GetHeightAboveWater();
        this->CallStateUpdate();
        MakeVanishLuigiWork(mdCcAc_c);
        this->UpdateMatrixAndShadow();
        if (gCurrentSublevel == SUBLEVEL_RAINBOW_CRUISE && mPos.y <= -FX32_CONST(5632)) {
            PoofDust();
            PlayBank3SoundAtPosition(NCS_SE_SCT_ENEMYDOWN, &mCamSpacePos);
            MarkForDestruction();
        }
    }
    return 1;
}

int daTgz_c::InitResources()
{
    BMD_File *bmd;
    bmd = dExtSimpleModel_c::LoadFile(gPaipoModelFile);
    mModel.SetFile(bmd, 1, -1);
    bmd = dExtSimpleModel_c::LoadFile(gTogezoModelFile);
    mAnmModel.SetFile(bmd, 1, -1);
    dExtFrameCtrl_c::LoadFile(gTgzWalkAnimFile);
    mAnmModel.SetAnim((BCA_File *)TGZ_BCA, ANIM_LOOP, FX32_ONE, 0);
    if (!mShadowModel.InitCylinder())
        return 0;
    mdCcAc_c.Init(this, FX32_CONST(45), FX32_CONST(60), DCC_ENEMY, TGZ_VULN_FLAGS);
    mWithMeshClsn.Init(this, FX32_CONST(45.0), 0, &mPrevAngle, &mAngle);
    mScale.x = FX32_ONE;
    mScale.y = FX32_ONE;
    mScale.z = FX32_ONE;
    mDespawnTimer = TGZ_INIT_RESOURCES_DESPAWN_TIMER_FRAMES;
    this->SetState(STATE_SPIN);
    mShadowMatrix = IDENTITY_MATRIX4X3;
    this->UpdateMatrixAndShadow();
    return 1;
}

/* Vtable slot 19. Yoshi's egg is worth one coin -- paid directly while the
 * player is collecting a cap, otherwise counted as an egg coin. */
void daTgz_c::OnTurnIntoEgg(daPly_c &player) {
    if (player.IsCollectingCap())
        GivePlayerCoins(player, 1, 0);
    else
        player.RegisterEggCoinCount(1, 0, 0);
    MarkForDestruction();
}

daTgz_c *daTgz_c_classInit() {
    return new daTgz_c;
}

/* The actor profile, in SpawnInfo's layout (include/SpawnInfo.h). The
 * retail values are unchanged. */
SpawnInfo<daTgz_c> g_profile_TOGEZO = {
    daTgz_c_classInit, /* classInit */
    0x0104,            /* behaviorPriority */
    0x0076,            /* renderPriority */
    0x10000002,        /* actorFlags */
    0,                 /* clipOffsetY */
    0x3c000,           /* clipRadius */
    0x01000000,        /* clipDistance */
    0x007d0000         /* farDistance */
};
