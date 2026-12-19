//cpp
/* The Mad Piano (PIANO), ov063/daPiano_c in Big Boo's Haunt.
 * ROM RTTI names daPiano_c; g_profile_PIANO selects its factory, which
 * constructs the existing 0x6e4-byte class and its render/collision members.
 * Two PMF states search for a moving player and then lunge and bite.
 *
 * This promoted TU owns seventeen text functions, its initializer, ctor
 * word, four PMF descriptors, resource handles, destructor nodes and state
 * table. The manifest records their exact extents and external RTTI homes.
 * The inline destructor preserves the retail D1/D0 order.
 *
 * What stays:
 * - Vec3_Sub stays a local extern: no shared header declares it.
 * - The CLPS payload and external g_profile_PIANO are not reconstructed
 *   here.
 * - PlayBank3SoundAt is an enrolled Sound.cpp forwarder to Sound::Play;
 *   this TU retains its existing free-function call.
 */
#include "CLPS.h"
#include "daPiano_c.h"
#include "daPiano_c_resources.h"
#include "SharedFilePtr.h"
#include "daPly_c.h"
#include "nitro/fx/fx.h"
#include "nitro/fx/fx_trig.h"
#include "Sound.h"
#include "math/Approach.h"
#include "math/CalcLib.h"
#include "math/MtxStack.h"
#include "sound_data.h"

#define PIANO_DIST_NONE 0x7fffffff /* initial distance: nothing measured yet */

#define PIANO_HURT_DAMAGE 3  /* second argument of daPly_c::Hurt for this actor's attacks */

/* Loop bounds: the number of entries each loop walks, named after the array it indexes. */
#define PIANO_NUM_CYLINDER_CLSN 2

/* Timer lengths and thresholds, named after the function and the timer member they belong to. */
#define PIANO_INIT_STATE_ATTACK_ATTACK_TIMER_FRAMES 30

/* Scale handed to the mesh collider's SetFile: 0x199 / 4096, a little under 0.1. */
#define PIANO_CLSN_SCALE 0x199

/* Opacity (0..31) of the drop shadow. */
#define PIANO_SHADOW_ALPHA 15
#define PIANO_CLSN_REACH FX32_CONST(36) /* the second cylinder sits this far ahead of the piano along its heading */
#define PIANO_TURN_STEP 0x200 /* per-frame step of the turn toward the target (about 2.8 degrees) */

/* Actor ids, from symbols/actor_debug_names.tsv. */
#define ACTOR_PLAYER 191

extern ModelFile sPianoModelFile;
extern ClsnFile sPianoCollisionFile;
extern AnimFile sPianoAttackAnimationFile;
CLPS_Block sPianoClpsBlock = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x0001,
    {{CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 0, CLPS_CAMERA_PASS_THROUGH), CLPS_NO_PATH}, CLPS_UNUSED_ENTRY, CLPS_UNUSED_ENTRY},
};

daPiano_c *daPiano_c_classInit() {
    return new daPiano_c();
}

/* Load the piano's three shared assets, initialize its typed render/collision
 * members, and snapshot its home position. */
int daPiano_c::InitResources() {
    int i;
    dCcAcPos_c *cylinder;
    void *f;

    f = dExtSimpleModel_c::LoadFile(sPianoModelFile);
    mAnmModel.SetFile((BMD_File *)f, 1, -1);
    mShadowModel1.InitCuboid();
    mShadowModel2.InitCuboid();
    mShadowModel3.InitCylinder();
    f = dExtFrameCtrl_c::LoadFile(sPianoAttackAnimationFile);
    mAnmModel.SetAnim((BCA_File *)f, ANIM_LOOP, FX32_ONE, 0);
    mVertAccel = -FX32_CONST(2);
    mTerminalVelocity = -FX32_CONST(60);
    mHomePos.x = mPos.x;
    mHomePos.y = mPos.y;
    mHomePos.z = mPos.z;
    mWithMeshClsn.Init(this, FX32_CONST(345), FX32_CONST(345), 0, 0);
    for (i = 0, cylinder = mCylinderClsn; i < PIANO_NUM_CYLINDER_CLSN; i++) {
        /* Sensor cylinders, 155.0 radius by 250.0 tall, tracking mPos.
         * 0x200004 is enemy | char-projectile: what can hit the piano.
         * Players are Hurt manually (StateAttack), not via dCc. */
        cylinder->Init(this, mPos, FX32_CONST(155), FX32_CONST(250), DCC_CHAR_PROJECTILE | DCC_ENEMY, 0);
        cylinder++;
    }
    f = dBgW_Kc::LoadFile(sPianoCollisionFile);
    mMeshCollider.SetFile((KCL_File *)f, mClsnMat, PIANO_CLSN_SCALE, mAngle.y, sPianoClpsBlock);
    UpdateModelMatrix();
    UpdateClsnMatrix();
    UpdateShadows();
    return 1;
}

/* Advance the piano and its collision, constrain it to its home area, and
 * disable the inherited moving mesh while the nearest player is vanished. */
int daPiano_c::Behavior() {
    CallStateBehavior();
    UpdatePos(0);
    if (Vec3_HorzDist(&mHomePos, &mPos) > FX32_CONST(384)) {
        mPos.x = mPrevPos.x;
        mPos.y = mPrevPos.y;
        mPos.z = mPrevPos.z;
    }
    if (mPos.y <= mMinPosY)
        mPos.y = mMinPosY;
    dBgCh_Actr_UpdateContinuous_Veneer(&mWithMeshClsn);
    mWithMeshClsn.SetRadius(FX32_CONST(345));
    mWithMeshClsn.SetHeight(FX32_CONST(345));
    if (ClosestPlayer()->mIsVanish != 0) {
        if (mMeshCollider.IsEnabled())
            mMeshCollider.Disable();
    } else {
        IsClsnInRange(FX32_CONST(500), 0);
    }
    UpdateModelMatrix();
    UpdateClsnMatrix();
    UpdateShadows();
    return 1;
}

/* dExtAnmModel_c's real virtual API expresses the same slot-5 dispatch as the ROM. */
int daPiano_c::Render() {
    mAnmModel.Render(0);
    return 1;
}

/* Release the three shared assets after removing the inherited moving mesh
 * collider from the collision world. */
int daPiano_c::CleanupResources() {
    if (mMeshCollider.IsEnabled()) {
        mMeshCollider.Disable();
    }
    sPianoModelFile.Release();
    sPianoAttackAnimationFile.Release();
    sPianoCollisionFile.Release();
    return 1;
}

/* The piano's two-state dispatch table (sPianoStates, filled by
 * __sinit_d_a_piano.cpp from the four ROM {ptr, adj} records): per state,
 * an entry routine and a body routine. Bound to daPiano_c itself. An earlier
 * draft routed this through a non-polymorphic shadow layout on the theory
 * that a PMF of the real class does not carry the ROM's plain {ptr, adj}
 * representation; that is false for this TU -- under 2004/b56 the real class
 * gives byte-identical bodies and relocation records for all 17 functions. */
typedef void (daPiano_c::*PianoPMF)();
struct PianoStateEntry {
    PianoPMF pmf[2];
};
extern PianoStateEntry sPianoStates[2];
/* State 0 searches (InitStateSearch, then StateSearch every frame); state 1
 * attacks (InitStateAttack, then StateAttack). Proven by who calls SetState
 * with what and which routine runs per-frame. */
enum PianoState { kStateSearch = 0, kStateAttack = 1 };

/* Run the current state's body routine (pmf[1]) every frame. */
void daPiano_c::CallStateBehavior() {
    int cur = mStateIdx;
    (this->*sPianoStates[cur].pmf[1])();
}

/* Switch to `state` and run its entry routine (pmf[0]) once. The idx
 * re-read after the store is ROM-true. */
void daPiano_c::SetState(int state) {
    mStateIdx = state;
    int cur = mStateIdx;
    (this->*sPianoStates[cur].pmf[0])();
}

/* True when the candidate target is moving (either speed above 20.0). The
 * piano itself is not read. */
int daPiano_c::IsTargetMoving(dActor_c *cand) {
    if (cand->mSpeed.y > FX32_CONST(20) || cand->mHorzSpeed > FX32_CONST(20))
        return 1;
    return 0;
}

/* State-0 entry, reached via the PMF table: stop dead. */
void daPiano_c::InitStateSearch() {
    this->mHorzSpeed = 0;
}

/* State-0 body, run every frame: scan the player slots for a moving target
 * within 500.0 and attack it; otherwise refresh the idle cylinder sweep
 * (current position plus a 36.0 lookahead along the facing). */
void daPiano_c::StateSearch() {
    extern unsigned char gNumPlayers;
    extern daPly_c *gPlayers[];

    Vector3 tip;
    Vector3 v;
    int bestDist;
    int i;
    daPly_c *cand;
    int dist;
    int j;

    bestDist = PIANO_DIST_NONE;
    for (i = 0; i < gNumPlayers; i++) {
        cand = gPlayers[i];
        if (cand == 0)
            continue;
        Vec3_Sub(&v, &this->mPos, &cand->mPos);
        dist = VEC_Mag(&v);
        if (IsTargetMoving(cand) != 0 && dist < FX32_CONST(500) && dist < bestDist) {
            this->mTarget = cand;
            SetState(kStateAttack);
            return;
        }
    }

    tip = this->mPos;
    tip.x += FX_MUL(FX_SinIdx((u16)this->mAngle.y >> 4), PIANO_CLSN_REACH);
    tip.z += FX_MUL(FX_CosIdx((u16)this->mAngle.y >> 4), PIANO_CLSN_REACH);

    this->mCylinderClsn[0].pos = this->mPos;
    this->mCylinderClsn[1].pos = tip;

    for (j = 0; j < PIANO_NUM_CYLINDER_CLSN; j++) {
        this->mCylinderClsn[j].radius = FX32_CONST(155);
        this->mCylinderClsn[j].Clear();
    }
}

/* State-1 entry, reached via the PMF table: full-speed animation and a
 * 30-frame windup before the bite. */
void daPiano_c::InitStateAttack() {
    this->mAnmModel.speed = FX32_ONE;
    this->mAttackTimer = PIANO_INIT_STATE_ATTACK_ATTACK_TIMER_FRAMES;
}

static inline int IsPlayerActor(dActor_c *actor) {
    return actor->actorID == ACTOR_PLAYER;
}

/* State-1 body, run every frame: lunge at the target and bite any player
 * caught by the cylinders. Gives up (back to state 0) when the target is
 * gone or farther than 939.0 at a frame boundary. */
void daPiano_c::StateAttack() {
    daPly_c *victim;
    int i;
    Vector3 tip;
    Vector3 hurtPos;
    Vector3 diff;
    int dist;
    dActor_c *target;
    int k;

    if (DecIfAbove0_Byte(&this->mAttackTimer) != 0)
        return;

    this->mHorzSpeed = FX32_CONST(5);
    victim = 0;
    for (i = 0; i < PIANO_NUM_CYLINDER_CLSN; i++) {
        int id = this->mCylinderClsn[i].otherOwner;
        if (id != 0) {
            victim = static_cast<daPly_c *>(dActor_c::FindWithID(id));
            if (victim != 0) {
                /* The actor profile is PLAYER before the daPly_c-specific call. */
                if (IsPlayerActor(victim)) {
                    hurtPos = this->mPos;
                    victim->Hurt(hurtPos, PIANO_HURT_DAMAGE, FX32_CONST(12), 1, 0, 1);
                }
            }
        }
        if (victim != 0)
            break;
    }

    if ((u16)(this->mAnmModel.currFrame >> 12) == 0)
        PlayBank3SoundAt(NCS_SE_SCT_PIA_ATTACK, &this->mCamSpacePos);

    target = this->mTarget;
    if (target != 0) {
        Vec3_Sub(&diff, &this->mPos, &target->mPos);
        dist = VEC_Mag(&diff);
        ApproachLinear(this->mPrevAngle.y, Vec3_HorzAngle(&this->mPos, &this->mTarget->mPos),
                       PIANO_TURN_STEP);
        this->mAngle.y = this->mPrevAngle.y;
        if (dist > FX32_CONST(939)) {
            if ((u16)(this->mAnmModel.currFrame >> 12) == 0) {
                SetState(kStateSearch);
                return;
            }
        }
    } else {
        if ((u16)(this->mAnmModel.currFrame >> 12) == 0) {
            SetState(kStateSearch);
            return;
        }
    }

    this->mAnmModel.Advance();

    tip = this->mPos;
    tip.x += FX_MUL(FX_SinIdx((u16)this->mAngle.y >> 4), PIANO_CLSN_REACH);
    tip.z += FX_MUL(FX_CosIdx((u16)this->mAngle.y >> 4), PIANO_CLSN_REACH);

    this->mCylinderClsn[0].pos = this->mPos;
    this->mCylinderClsn[1].pos = tip;

    for (k = 0; k < PIANO_NUM_CYLINDER_CLSN; k++) {
        this->mCylinderClsn[k].radius = FX32_CONST(155);
        this->mCylinderClsn[k].Clear();
        if (this->ClosestPlayer()->mIsVanish == 0)
            this->mCylinderClsn[k].Update();
    }
}

/* Sync the model matrix from the facing and position (eighths). */
void daPiano_c::UpdateModelMatrix() {
    Matrix4x3_FromRotationY(&mAnmModel.mat4x3, mAngle.y);
    mAnmModel.mat4x3.t.x = mPos.x >> 3;
    mAnmModel.mat4x3.t.y = mPos.y >> 3;
    mAnmModel.mat4x3.t.z = mPos.z >> 3;
}

/* Refresh the collision matrix from the model matrix and position, then
 * refit the mesh collider to it. */
void daPiano_c::UpdateClsnMatrix() {
    mClsnMat = mAnmModel.mat4x3;
    mClsnMat.t.x = mPos.x;
    mClsnMat.t.y = mPos.y;
    mClsnMat.t.z = mPos.z;
    mMeshCollider.Transform(mClsnMat, mAngle.y);
}

/* Pose the three drop shadows: rotate a body-frame offset by the facing,
 * add the actor position, and drop one shadow per dExtShadowModel_c.
 * gScratchMtx is the shared scratch matrix. */
void daPiano_c::UpdateShadows() {
    Vector3 in, out;

    in.x = FX32_CONST(64);
    in.y = 0;
    out.x = 0;
    out.y = 0;
    out.z = 0;
    in.z = -FX32_CONST(16);
    Matrix4x3_FromRotationY(&gScratchMtx, mAngle.y);
    MTX_MultVec43(&in, &gScratchMtx, &out);
    VEC_Add(&out, &mPos, &out);
    Matrix4x3_FromRotationY(&mShadowMats[2], mAngle.y);
    mShadowMats[2].t.x = out.x >> 3;
    mShadowMats[2].t.y = mPos.y >> 3;
    mShadowMats[2].t.z = out.z >> 3;

    out.x = 0;
    out.y = 0;
    out.z = 0;
    in.y = 0;
    in.z = 0;
    in.x = -FX32_CONST(96);
    Matrix4x3_FromRotationY(&gScratchMtx, mAngle.y);
    MTX_MultVec43(&in, &gScratchMtx, &out);
    VEC_Add(&out, &mPos, &out);
    Matrix4x3_FromRotationY(&mShadowMats[0], mAngle.y);
    mShadowMats[0].t.x = out.x >> 3;
    mShadowMats[0].t.y = mPos.y >> 3;
    mShadowMats[0].t.z = out.z >> 3;

    out.x = 0;
    out.y = 0;
    out.z = 0;
    in.x = 0;
    in.y = 0;
    in.z = -FX32_CONST(16);
    Matrix4x3_FromRotationY(&gScratchMtx, mAngle.y);
    MTX_MultVec43(&in, &gScratchMtx, &out);
    VEC_Add(&out, &mPos, &out);
    Matrix4x3_FromRotationY(&mShadowMats[1], mAngle.y);
    mShadowMats[1].t.x = out.x >> 3;
    mShadowMats[1].t.y = mPos.y >> 3;
    mShadowMats[1].t.z = out.z >> 3;

    DropShadowRadHeight(mShadowModel3, mShadowMats[2], FX32_CONST(240), FX32_CONST(80), PIANO_SHADOW_ALPHA);
    DropShadowScaleXYZ(mShadowModel1, mShadowMats[0], FX32_CONST(160), FX32_CONST(80), FX32_CONST(272), PIANO_SHADOW_ALPHA);
    DropShadowScaleXYZ(mShadowModel2, mShadowMats[1], FX32_CONST(128), FX32_CONST(80), FX32_CONST(240), PIANO_SHADOW_ALPHA);
}

/* _ZN9daPiano_cD1Ev and _ZN9daPiano_cD0Ev are NOT
 * written here on purpose: the inline destructor
 * in include/daPiano_c.h emits D1 then D0 -- the cartridge's order -- and no
 * D2, ahead of every function written below. tools/tiers.py scores both
 * through that inline definition. Their pre-promotion one-line sources lived
 * directly under src/ and no longer exist; the manifest entry
 * config/tu_manifest.d/ov063/daPiano_c.json keeps their full paths in the two
 * legacy_source rows. */

/* The TU's static-init globals in retail initializer order: the three
 * resource handles (model 0x40a, mesh collision 0x40b, attack animation
 * 0x40c) each construct and register a destructor node, then the two-state
 * PMF table copies its four {ptr, adj} records. mwcc emits all of it as
 * __sinit_d_a_piano.cpp in .init; the handwritten __sinit_ov063_0211e5fc.c
 * is retired. */
ModelFile sPianoModelFile(MAD_PIANO_MODEL_ASSET);
ClsnFile sPianoCollisionFile(MAD_PIANO_COLLISION_ASSET);
AnimFile sPianoAttackAnimationFile(MAD_PIANO_ATTACK_ANIMATION_ASSET);

PianoStateEntry sPianoStates[2] = {
    {&daPiano_c::InitStateSearch, &daPiano_c::StateSearch},
    {&daPiano_c::InitStateAttack, &daPiano_c::StateAttack},
};

/* Tail word of the piano unit's bss; no source reference. */
u32 sPianoBssTail[1];
