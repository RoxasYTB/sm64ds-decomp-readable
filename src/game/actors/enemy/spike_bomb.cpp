enum daKirai_c_AssetId { ASSET_KOOPA_BOMB_BMD = 0x0382 };

#include "game/actors/enemy/spike_bomb.h"
#include "game/actor/spawn_params.h"
#include "game/game_common.h"
#include "engine/file/shared_file_ref.h"
#include "game/player/player_actor.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/calc.h"
#include "nitro/fx/fx_types.h"
#include "audio/sound_ids.h"

#define KIRAI_HURT_DAMAGE 2

#define KIRAI_NUM_OTHER_BOMB_IDS 8

#define KIRAI_STATE_EXPLODING_TIMER_FRAMES_LIMIT 28
#define KIRAI_STATE_SWELLING_TIMER_FRAMES_LIMIT 28

#define KIRAI_OPACITY_FULL 0xff
#define KIRAI_ACTOR_ID 0x11c
#define KIRAI_HOME_HORZ_MARGIN FX32_CONST(300)
#define KIRAI_SCALE_GROWTH_NUM 9
#define KIRAI_SCALE_GROWTH_DEN 14
#define KIRAI_FADE_STEP 10
#define KIRAI_MIN_VISIBLE_OPACITY 8

#define STATE_ARMED 0
#define STATE_SWELLING 1
#define STATE_SPENT 3

#define MFLAG_OFF_SCREEN 0x8

#define ACTOR_PLAYER 191

#pragma defer_codegen off

typedef void (daKirai_c::*KiraiState)();

void ClearSpikeBomb(int idx);
extern "C" int AddSpikeBomb(dActor_c *p);
void PlayBank3SoundAtPosition(unsigned int a, const Vector3 *b);

extern ModelFile gKoopaBombModelFile;
extern KiraiState sKiraiStates[4];

static inline int IsOffScreen(dActor_c *actor) {
    return (actor->mFlags & MFLAG_OFF_SCREEN) != 0;
}

static inline int IsPlayerActor(dActor_c *actor) {
    return actor->actorID == ACTOR_PLAYER;
}

daKirai_c::~daKirai_c() {}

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

void daKirai_c::UpdateModelTransform() {
    Matrix4x3_FromTranslation(&mModel.mat4x3, mPos.x >> 3, mPos.y >> 3, mPos.z >> 3);
    mModel.ApplyOpacity((u8)(mOpacity >> 3), 1);
}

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

ModelFile gKoopaBombModelFile(ASSET_KOOPA_BOMB_BMD);

KiraiState sKiraiStates[4] = {
    &daKirai_c::StateArmed,
    &daKirai_c::StateSwelling,
    &daKirai_c::StateExploding,
    &daKirai_c::StateSpent,
};

daKirai_c *daKirai_c_classInit(void) {
    return new daKirai_c;
}

extern "C" SpawnInfo<daKirai_c> g_profile_KIRAI = {
    daKirai_c_classInit, 0x011c, 0x0093, 0x00000002, 0, 400 * FX32_ONE, 24000 * FX32_ONE, 0};
