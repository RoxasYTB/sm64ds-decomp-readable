//cpp
/* daKirai_c: the spike bomb (ov060). Every live bomb registers with the
 * spike-bomb slot table (AddSpikeBomb) and remembers the uniqueIDs of its
 * siblings (actor 0x11c) so that, once they have all gone off, the one
 * nearest the player can re-arm.
 *
 * Behavior dispatches mStateIndex through a table of member pointers at
 * sKiraiStates, filled at static-init time from {fn, 0} records in
 * .data: StateArmed, StateSwelling, StateExploding, StateSpent.
 * The registry factory daKirai_c_classInit closes the file.
 */
/* Notes:
 * - gKoopaBombModelFile is the model handle (LoadFile / Release).
 * - The armed state tests IsPlayerActor, an int-returning predicate: a bool
 *   local there misses.
 * - PlayBank3SoundAtPosition plays sound 0x2f at mCamSpacePos.
 */

/* Runtime asset handles resolved through the overlay 0 file table. */
enum daKirai_c_AssetId { ASSET_KOOPA_BOMB_BMD = 0x0382 };

#include "daKirai_c.h"
#include "SpawnInfo.h"
#include "common.h"
#include "SharedFilePtr.h"
#include "daPly_c.h"
#include "Particle__System.h"
#include "ParticleIds.h"
#include "math/MtxStack.h"
#include "math/CalcLib.h"
#include "nitro/fx/fx.h"
#include "sound_data.h"

#define KIRAI_HURT_DAMAGE 2  /* second argument of daPly_c::Hurt for this actor's attacks */

/* Loop bounds: the number of entries each loop walks, named after the array it indexes. */
#define KIRAI_NUM_OTHER_BOMB_IDS 8

/* Timer lengths and thresholds, named after the function and the timer member they belong to. */
#define KIRAI_STATE_EXPLODING_TIMER_FRAMES_LIMIT 28
#define KIRAI_STATE_SWELLING_TIMER_FRAMES_LIMIT 28

/* mOpacity of a fully opaque actor. */
#define KIRAI_OPACITY_FULL 0xff
#define KIRAI_ACTOR_ID 0x11c /* the spike bombs it looks for to disarm */
#define KIRAI_HOME_HORZ_MARGIN FX32_CONST(300) /* horizontal margin around mHomeHorzDist inside which a bomb counts as home */
#define KIRAI_SCALE_GROWTH_NUM 9 /* while swelling or exploding the scale is FX32_ONE + mTimer * 9 / 14 */
#define KIRAI_SCALE_GROWTH_DEN 14
#define KIRAI_FADE_STEP 10 /* mOpacity lost per frame while exploding */
#define KIRAI_MIN_VISIBLE_OPACITY 8 /* the model is not drawn below this opacity */

/* sKiraiStates indices: the state mStateIndex holds. */
#define STATE_ARMED 0
#define STATE_SWELLING 1
#define STATE_SPENT 3

/* dActor_c::mFlags bits, after the bit table in include/dActor_c.h. */
#define MFLAG_OFF_SCREEN 0x8


/* Actor ids, from symbols/actor_debug_names.tsv. */
#define ACTOR_PLAYER 191

/* Per-member opt brackets bind only when codegen is not deferred, and that
 * also lays .text down in source order. The file is therefore ROM-ascending. */
#pragma defer_codegen off

typedef void (daKirai_c::*KiraiState)();

/* arm9 C helpers with no shared header. */
void ClearSpikeBomb(int idx);
extern "C" int AddSpikeBomb(dActor_c *p);
void PlayBank3SoundAtPosition(unsigned int a, const Vector3 *b);

extern ModelFile gKoopaBombModelFile;
extern KiraiState sKiraiStates[4];

/* mFlags 0x08 is the framework's off-screen bit (dActor_c.h bit table). */
static inline int IsOffScreen(dActor_c *actor) {
    return (actor->mFlags & MFLAG_OFF_SCREEN) != 0;
}

/* Actor 0xbf is the player. */
static inline int IsPlayerActor(dActor_c *actor) {
    return actor->actorID == ACTOR_PLAYER;
}

daKirai_c::~daKirai_c() {}

/* Disarm: give up the spike-bomb slot, stop colliding, and remember every
   other bomb still in the level. */
void daKirai_c::Disarm() {
    int i;
    int j;
    unsigned int id;
    dActor_c *a;

    ClearSpikeBomb(mSlotIndex);
    mdCcAcPos_c.flags |= DCC_DISABLED;
    mStateIndex = STATE_SPENT;
    a = 0;
    for (i = 0; i < KIRAI_NUM_OTHER_BOMB_IDS; i++)
        mOtherBombIDs[i] = 0;
    j = 0;
    id = KIRAI_ACTOR_ID;
    while (1) {
        a = dActor_c::FindWithActorID(id, a);
        if (a == 0)
            break;
        if (a != this) {
            mOtherBombIDs[j] = a->uniqueID;
            j++;
            if (j == KIRAI_NUM_OTHER_BOMB_IDS)
                break;
        }
    }
}

/* Is `pos` close enough to set this bomb off? */
int daKirai_c::IsInTriggerRange(Vector3 *pos) {
    int horz, homeHorz;
    if (mStateIndex != STATE_ARMED)
        return 0;
    horz = Vec3_HorzLen(pos);
    homeHorz = mHomeHorzDist;
    if (horz >= homeHorz - KIRAI_HOME_HORZ_MARGIN && horz <= homeHorz + KIRAI_HOME_HORZ_MARGIN) {
        if (Vec3_Dist(&mHomePos, pos) < mHomeYOffset)
            return 1;
    }
    return 0;
}

/* Explode. */
void daKirai_c::Explode() {
    Vector3 v;
    mStateIndex = STATE_SWELLING;
    Particle::System::NewSimple(kPtclSpikeBombExplodeA, mPos.x, mPos.y, mPos.z);
    Particle::System::NewSimple(kPtclSpikeBombExplodeB, mPos.x, mPos.y, mPos.z);
    Particle::System::NewSimple(kPtclSpikeBombExplodeC, mPos.x, mPos.y, mPos.z);
    Particle::System::NewSimple(kPtclSpikeBombExplodeD, mPos.x, mPos.y, mPos.z);
    Particle::System::NewSimple(kPtclSpikeBombExplodeE, mPos.x, mPos.y, mPos.z);
    PlayBank3SoundAtPosition(NCS_SE_SCT_KUPPABOMB, &mCamSpacePos);
    v.x = mPos.x;
    v.y = mPos.y;
    v.z = mPos.z;
    Earthquake(v, FX32_CONST(2000));
    mTimer = 0;
    Disarm();
}

/* Place the model and fade it. */
void daKirai_c::UpdateModelTransform() {
    Matrix4x3_FromTranslation(&mModel.mat4x3, mPos.x >> 3, mPos.y >> 3, mPos.z >> 3);
    mModel.ApplyOpacity((u8)(mOpacity >> 3), 1);
}

/* Re-arm. */
void daKirai_c::Rearm() {
    mScale.x = FX32_ONE;
    mScale.y = FX32_ONE;
    mScale.z = FX32_ONE;
    mOpacity = KIRAI_OPACITY_FULL;
    mStateIndex = STATE_ARMED;
    mdCcAcPos_c.flags &= ~DCC_DISABLED;
    mTimer = 0;
    mSlotIndex = AddSpikeBomb(this);
}

/* Spent: wait until every sibling has gone off, then re-arm whichever bomb
   (this one or a sibling) is nearest the player. */
void daKirai_c::StateSpent() {
    Vector3 v;
    daPly_c *player;
    daKirai_c *bestActor;
    daKirai_c *actor;
    int best;
    int i;

    player = ClosestPlayer();
    if (!IsOffScreen(this))
        return;
    if (player == 0)
        return;

    {
        Vector3 *pp = &player->mPos;
        v.x = pp->x;
        v.y = pp->y;
        v.z = pp->z;
    }
    best = Vec3_Dist(&mPos, &v);
    bestActor = this;

    for (i = 0; i < KIRAI_NUM_OTHER_BOMB_IDS; i++) {
        int id = mOtherBombIDs[i];
        if (id == 0)
            continue;
        actor = (daKirai_c *)dActor_c::FindWithID(id);
        if (actor != 0) {
            if (actor->mStateIndex != STATE_SPENT)
                return;
            if (!IsOffScreen(actor))
                continue;
            {
                int d = Vec3_Dist(&v, &actor->mPos);
                if (d < best) {
                    best = d;
                    bestActor = actor;
                }
            }
        } else {
            mOtherBombIDs[i] = 0;
        }
    }
    bestActor->Rearm();
}

/* Exploding: swell, fade and rise for 0x1c frames, then disarm. */
void daKirai_c::StateExploding() {
    int scale = (mTimer * KIRAI_SCALE_GROWTH_NUM << 12) / KIRAI_SCALE_GROWTH_DEN + FX32_ONE;
    mScale.x = scale;
    mScale.y = scale;
    mScale.z = scale;
    mOpacity -= KIRAI_FADE_STEP;
    if (mOpacity < KIRAI_FADE_STEP)
        mOpacity = 0;
    mPos.y += mSpeed.y;
    if (mTimer == KIRAI_STATE_EXPLODING_TIMER_FRAMES_LIMIT)
        Disarm();
    mTimer++;
}

/* Swell for 0x1c frames without colliding, then disarm. */
void daKirai_c::StateSwelling() {
    int scale;
    mdCcAcPos_c.flags |= DCC_DISABLED;
    scale = (mTimer * KIRAI_SCALE_GROWTH_NUM << 12) / KIRAI_SCALE_GROWTH_DEN + FX32_ONE;
    mScale.x = scale;
    mScale.y = scale;
    mScale.z = scale;
    if (mTimer == KIRAI_STATE_SWELLING_TIMER_FRAMES_LIMIT)
        Disarm();
    mTimer++;
}

/* Armed: if the thing that touched us is a player (actor 0xbf), blow up in
   its face. */
void daKirai_c::StateArmed() {
    dActor_c *a;
    Vector3 quakePos, hurtPos;
    unsigned int id;
    id = mdCcAcPos_c.otherOwner;
    if (id == 0)
        return;
    a = dActor_c::FindWithID(id);
    if (a == 0)
        return;
    if (!IsPlayerActor(a))
        return;
    Particle::System::NewSimple(kPtclSpikeBombExplodeA, mPos.x, mPos.y, mPos.z);
    Particle::System::NewSimple(kPtclSpikeBombExplodeB, mPos.x, mPos.y, mPos.z);
    Particle::System::NewSimple(kPtclSpikeBombExplodeC, mPos.x, mPos.y, mPos.z);
    Particle::System::NewSimple(kPtclSpikeBombExplodeD, mPos.x, mPos.y, mPos.z);
    Particle::System::NewSimple(kPtclSpikeBombExplodeE, mPos.x, mPos.y, mPos.z);
    PlayBank3SoundAtPosition(NCS_SE_SCT_KUPPABOMB, &mCamSpacePos);
    quakePos.x = mPos.x;
    quakePos.y = mPos.y;
    quakePos.z = mPos.z;
    Earthquake(quakePos, FX32_CONST(2000));
    hurtPos.x = mPos.x;
    hurtPos.y = mPos.y;
    hurtPos.z = mPos.z;
    ((daPly_c *)a)->Hurt(hurtPos, KIRAI_HURT_DAMAGE, FX32_CONST(12), 1, 0, 1);
    Disarm();
}

int daKirai_c::CleanupResources() {
    gKoopaBombModelFile.Release();
    return 1;
}

int daKirai_c::Render() {
    if (mStateIndex != STATE_ARMED)
        return 1;
    if (mOpacity < KIRAI_MIN_VISIBLE_OPACITY)
        return 1;
    mModel.Render(0);
    return 1;
}

int daKirai_c::Behavior() {
    (this->*sKiraiStates[mStateIndex])();
    UpdateModelTransform();
    mdCcAcPos_c.Clear();
    Vector3 v;
    v.x = 0;
    v.y = -FX32_CONST(150);
    v.z = 0;
    mdCcAcPos_c.SetPosRelativeToActor(v);
    mdCcAcPos_c.Update();
    return 1;
}

int daKirai_c::InitResources() {
    Vector3 v;
    Vector3 z;

    mModel.SetFile(dExtSimpleModel_c::LoadFile(gKoopaBombModelFile), 1, -1);
    v.x = 0;
    v.y = -FX32_CONST(150);
    v.z = 0;
    mdCcAcPos_c.Init(this, v, FX32_CONST(150), FX32_CONST(300), DCC_CHAR_PROJECTILE | DCC_EXPLOSION | DCC_ENEMY, 0);
    mScale.x = FX32_ONE;
    mScale.y = FX32_ONE;
    mScale.z = FX32_ONE;
    mOpacity = KIRAI_OPACITY_FULL;
    z.x = 0;
    z.y = 0;
    z.z = 0;
    Vec3_HorzAngle(&z, &mPos);
    mHomeYOffset = FX32_CONST(750);
    mHomePos.x = mPos.x;
    mHomePos.y = mPos.y;
    mHomePos.z = mPos.z;
    mHomePos.y += mHomeYOffset >> 3;
    mHomeHorzDist = Vec3_HorzLen(&mPos);
    mStateIndex = STATE_ARMED;
    mSlotIndex = AddSpikeBomb(this);
    return 1;
}

/* The model handle and the state table are this TU's static-init globals:
 * mwcc emits the initializer that constructs the handle (file 0x382),
 * registers its destructor, and copies the four pointer-to-member records. */
ModelFile gKoopaBombModelFile(ASSET_KOOPA_BOMB_BMD);

KiraiState sKiraiStates[4] = {
    &daKirai_c::StateArmed,
    &daKirai_c::StateSwelling,
    &daKirai_c::StateExploding,
    &daKirai_c::StateSpent,
};

/* `new daKirai_c` is the whole sequence the loose factory spelled by hand:
 * fBase_c::operator new(0x1b0), dActor_c's base constructor, the vptr store,
 * then the dExtSimpleModel_c and dCcAcPos_c member constructors. */
daKirai_c *daKirai_c_classInit(void) {
    return new daKirai_c;
}

extern "C" SpawnInfo<daKirai_c> g_profile_KIRAI = {
    daKirai_c_classInit, 0x011c, 0x0093, 0x00000002, 0, 400 * FX32_ONE, 24000 * FX32_ONE, 0};
