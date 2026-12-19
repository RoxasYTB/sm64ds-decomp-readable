#pragma defer_codegen off

#include "game/game_common.h"
#include "game/actors/item/power_flower.h"
#include "game/actor/spawn_params.h"
#include "engine/file/shared_file_ref.h"
#include "engine/save/save_file.h"
#include "game/framework/process_root.h"
#include "engine/collision/hitbox.h"
#include "game/game_decls.h"
#include "engine/collision/terrain_query_ground.h"
#include "game/player/player_actor.h"
#include "game/camera/camera.h"
#include "nitro/fx/fx_types.h"
#include "engine/math/approach_helpers.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "nitro/fx/fx_coprocessor.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "audio/sound_ids.h"

#define OBJ_POWER_UP_ITEM_BEGIN_OPENING_WOBBLE_TIMER_FRAMES 27
#define OBJ_POWER_UP_ITEM_CHECK_PICKUP_LIFE_TIMER_FRAMES 100
#define OBJ_POWER_UP_ITEM_INIT_RESOURCES_LIFE_TIMER_FRAMES 180

#define OBJ_POWER_UP_ITEM_SHADOW_ALPHA 15

#define MFLAG_YOSHI_MOUTH_A 0x20000
#define MFLAG_YOSHI_MOUTH_B 0x40000

typedef void (daObjPowerUpItem_c::*FlowerPMF)();
struct FlowerEntry { FlowerPMF pmf[2]; const char *name; };
extern FlowerEntry sPowerUpItemStates[3];

enum {
    FLOWER_STATE_LAUNCHED = 0,
    FLOWER_STATE_OPENING = 1,
    FLOWER_STATE_RESTING = 2
};

#define FLOWER_PARAM_PERSISTENT 0xffff

#define FLOWER_SCALE 0xfa0
#define FLOWER_WOBBLE_AMPLITUDE 0x332
#define FLOWER_WOBBLE_CENTER 0xffa
#define FLOWER_WOBBLE_ANGLE_STEP 0x2000
#define FLOWER_SETTLE_STEP 0x199
#define FLOWER_SPIN_BASE 0x250
#define FLOWER_LAUNCH_DROP_LIMIT FX32_CONST(100)
#define FLOWER_GRAVITY -0x668
#define FLOWER_BLINK_FRAMES 45
enum {
    ACTOR_PLAYER = 0xbf,
    ACTOR_MONKEY_THIEF = 0x10b,
    ACTOR_MONKEY_STAR = 0x10c
};

enum {
    CHARACTER_MARIO = 0,
    CHARACTER_LUIGI = 1,
    CHARACTER_WARIO = 2,
    CHARACTER_YOSHI = 3
};

extern "C" {
extern dCamera_c *gCamera;
extern ModelFile gPFlowerCloseModelFile;
extern ModelFile gPFlowerOpenModelFile;
}
extern void PlayBank3SoundAtPosition(unsigned int id, const Vector3 *v);

daObjPowerUpItem_c::~daObjPowerUpItem_c()
{
}

static inline int IsBeingEaten(dActor_c *actor) {
    return (actor->mFlags & MFLAG_YOSHI_MOUTH_A) != 0;
}

static inline int IsInYoshiMouth(dActor_c *actor) {
    return (actor->mFlags & MFLAG_YOSHI_MOUTH_B) != 0;
}

void daObjPowerUpItem_c::StateResting()
{
    VecFx32 pos;

    if (param1 != FLOWER_PARAM_PERSISTENT && DecIfAbove0_Byte(&mLifeTimer) == 0 &&
        !IsInYoshiMouth(this) && !IsBeingEaten(this))
        MarkForDestruction();

    {
        int z = mPos.z;
        int x = mPos.x;
        int y = mPos.y + FX32_CONST(130);
        pos.x = x;
        pos.y = y;
        pos.z = z;
        mEffectHandle =
            Particle::System::New(mEffectHandle, kPtclPowerFlowerResting, ((int *)&pos)[0],
                                  ((int *)&pos)[1], ((int *)&pos)[2], 0, 0);
    }
}

void daObjPowerUpItem_c::BeginResting()
{
    mEffectHandle = 0;
}

void daObjPowerUpItem_c::StateOpening()
{
    if (DecIfAbove0_Byte(&mWobbleTimer)) {
        int a = mWobbleTimer << 12;
        int fdivResult = FX_Div(a, FX32_CONST(28));
        unsigned short hw = mWobbleAngle;
        signed short odd = FX_CosIdx(hw >> 4);
        int t1 = FX_MUL(odd, fdivResult);
        int u1 = FX_MUL(t1, FLOWER_WOBBLE_AMPLITUDE);
        int v1 = u1 + FLOWER_WOBBLE_CENTER;
        int w1 = FX_MUL(v1, FLOWER_SCALE);
        mScale.y = w1;
        signed short even = FX_SinIdx(hw >> 4);
        int t2 = FX_MUL(even, fdivResult);
        int u2 = FX_MUL(t2, FLOWER_WOBBLE_AMPLITUDE);
        int v2 = u2 + FLOWER_WOBBLE_CENTER;
        int w2 = FX_MUL(v2, FLOWER_SCALE);
        mScale.x = w2;
        short* p = (short*)(((int)this + 0x3c8));
        *p = *p + FLOWER_WOBBLE_ANGLE_STEP;
    } else {
        int ret = ApproachLinear(mScale.y, FLOWER_SCALE, FLOWER_SETTLE_STEP);
        if (ret) {
            SetState(FLOWER_STATE_RESTING);
        }
    }
}

void daObjPowerUpItem_c::BeginOpening()
{
    Vector3 pos;
    int x = mPos.x;
    int y = mPos.y + FX32_CONST(130);
    int z = mPos.z;
    pos.x = x;
    pos.y = y;
    pos.z = z;
    Particle::System::NewSimple(kPtclPowerFlowerOpen, pos.x, pos.y, pos.z);
    PlayBank3SoundAtPosition(NCS_SE_FLOWER_BLOOM, &mCamSpacePos);
    mEffectHandle = 0;
    mAngle.y = gCamera->mAngleY;
    mWobbleTimer = OBJ_POWER_UP_ITEM_BEGIN_OPENING_WOBBLE_TIMER_FRAMES;
}

void daObjPowerUpItem_c::StateLaunched()
{
    Vector3 pos;
    int a;
    int mag;
    int y;
    s16 delta;
    s16 X;
    int gy;
    int diff;

    mEffectHandle = Particle::System::New(mEffectHandle, kPtclPowerFlowerLaunched, mPos.x, mPos.y,
                                          mPos.z, 0, 0);

    a = mSpeed.y;
    mag = (a < 0) ? -a : a;
    y = FX_MUL(mag, FX32_CONST(288));
    X = (s16)(y / 0x1000);
    delta = FLOWER_SPIN_BASE;
    if (X > 0)
        delta += X;
    if (a > 0)
        mAngle.y += delta;
    else
        mAngle.y -= delta;

    mWithMeshClsn.SetRadius(FX32_CONST(60));
    mWithMeshClsn.SetHeight(FX32_CONST(60));
    UpdatePos(&mdCcAc_c);
    dBgCh_Actr_UpdateContinuous_Veneer(&mWithMeshClsn);

    if (mWithMeshClsn.TouchesWater()) {
        pos.x = mPos.x;
        pos.y = mPos.y;
        pos.z = mPos.z;
        dBgCh_Gnd rg;
        rg.SetObjAndPos(pos, 0);
        if (rg.DetectClsn()) {
            gy = rg.clsnY;
            pos.y = gy;
            diff = mPos.y - gy;
            if (diff < 0)
                diff = -diff;
            if (diff > FLOWER_LAUNCH_DROP_LIMIT) {
                SmallPoofDust();
                MarkForDestruction();
                return;
            }
            mWithMeshClsn.StopDetectingWater();
        } else {
            SmallPoofDust();
            MarkForDestruction();
            return;
        }
        return;
    }

    if (!mWithMeshClsn.IsOnGround())
        return;
    SpawnGroundPuffHere(1);
    SetState(FLOWER_STATE_OPENING);
}

void daObjPowerUpItem_c::BeginLaunched()
{
    PlayBank3SoundAtPosition(NCS_SE_FLOWER_LAND, &mCamSpacePos);
    mEffectHandle = 0;
    mVertAccel = FLOWER_GRAVITY;
    mTerminalVelocity = -FX32_CONST(15);
    mSpeed.y = FX32_CONST(13);
}

void daObjPowerUpItem_c::SetState(int i) {
  mState = i;
  int j = mState;
  (this->*sPowerUpItemStates[j].pmf[0])();
}

void daObjPowerUpItem_c::UpdateState() {
  int j = mState;
  (this->*sPowerUpItemStates[j].pmf[1])();
}

static inline int IsActorID(dActor_c *actor, int id) {
    return actor->actorID == id;
}

static inline int IsHoldingObject(daPly_c *player) {
    return player->mHeldObj != 0;
}

static inline int IsPlayerActor(dActor_c *actor) {
    return actor->actorID == ACTOR_PLAYER;
}

void daObjPowerUpItem_c::CheckPickup() {
    daPly_c *player;
    u32 id = mdCcAc_c.otherOwner;
    if (id == 0) return;

    player = (daPly_c *)dActor_c::FindWithID(id);
    if (player == 0) return;

    if (!IsPlayerActor(player))
        return;

    if (player->IsCollectingCap() != 0) return;

    if (IsHoldingObject(player)) {
        if (IsActorID(player->mHeldObj, ACTOR_MONKEY_THIEF))
            return;
    }

    if (IsBeingEaten(this)) {
        mLifeTimer = OBJ_POWER_UP_ITEM_CHECK_PICKUP_LIFE_TIMER_FRAMES;
        return;
    }

    switch (player->param1) {
    case CHARACTER_MARIO:
        if (param1 == 1) {
            player->InitWingFeathers(1);
        } else {
            player->InitBalloonMario();
        }
        MarkForDestruction();
        return;
    case CHARACTER_WARIO:
        player->InitMetalWario();
        MarkForDestruction();
        return;
    case CHARACTER_LUIGI:
        player->InitVanishLuigi();
        MarkForDestruction();
        return;
    case CHARACTER_YOSHI:
        if (player->mObjInMouth != 0) {
            dActor_c *inMouth = player->mObjInMouth;
            if (inMouth->actorID == ACTOR_MONKEY_STAR) return;
        }
        player->InitFireYoshi();
        MarkForDestruction();
        return;
    }
}

void daObjPowerUpItem_c::DropShadow() {
    int r3;
    if (IsInYoshiMouth(this))
        return;
    mShadowMat = mOpenModel.mat4x3;
    mShadowMat.t.y = mGroundY >> 3;
    r3 = FX32_CONST(120);
    if (mState == FLOWER_STATE_LAUNCHED) {
        int d = mPos.y - mGroundY;
        if (d <= FX32_CONST(1)) d = FX32_CONST(1);
        r3 = FX32_CONST(100) - FX_MUL(d, FX32_CONST(0.09375));
        if (r3 < FX32_CONST(60)) r3 = FX32_CONST(60);
    }
    DropShadowRadHeight(mShadowModel, mShadowMat, r3, FX32_CONST(60), OBJ_POWER_UP_ITEM_SHADOW_ALPHA);
}

void daObjPowerUpItem_c::UpdateMatrices(){
    Matrix4x3_FromRotationY(&mOpenModel.mat4x3, mAngle.y);
    mOpenModel.mat4x3.t.x = mPos.x >> 3;
    mOpenModel.mat4x3.t.y = mPos.y >> 3;
    mOpenModel.mat4x3.t.z = mPos.z >> 3;
    mCloseModel.mat4x3 = mOpenModel.mat4x3;
}

s32 daObjPowerUpItem_c::CleanupResources()
{
    gPFlowerCloseModelFile.Release();
    gPFlowerOpenModelFile.Release();
    return 1;
}

int daObjPowerUpItem_c::Render()
{
    if (IsInYoshiMouth(this))
        return 1;
    unsigned char st = mLifeTimer;
    if (st < FLOWER_BLINK_FRAMES && (st & 1))
        return 1;
    switch (mState) {
    case FLOWER_STATE_LAUNCHED:
        mCloseModel.Render(&mScale);
        break;
    case FLOWER_STATE_OPENING:
        mOpenModel.Render(&mScale);
        break;
    case FLOWER_STATE_RESTING:
        mOpenModel.Render(&mScale);
        break;
    }
    return 1;
}

int daObjPowerUpItem_c::Behavior()
{
    if (IsInYoshiMouth(this))
        return 1;
    mScale.x = FLOWER_SCALE;
    mScale.y = FLOWER_SCALE;
    mScale.z = FLOWER_SCALE;
    UpdateState();
    CheckPickup();
    UpdateMatrices();
    DropShadow();
    mdCcAc_c.Clear();
    mdCcAc_c.Update();
    if (SaveData::HasPlayerLostCap()) {
        SmallPoofDust();
        MarkForDestruction();
    }
    return 1;
}

int daObjPowerUpItem_c::InitResources()
{
    struct Vector3 pos;

    dExtSimpleModel_c::LoadFile(gPFlowerCloseModelFile);
    dExtSimpleModel_c::LoadFile(gPFlowerOpenModelFile);
    if (mOpenModel.SetFile((BMD_File *)gPFlowerOpenModelFile.filePtr, 1, -1) == 0)
        return 0;
    if (mCloseModel.SetFile((BMD_File *)gPFlowerCloseModelFile.filePtr, 1, -1) == 0)
        return 0;
    if (mShadowModel.InitCylinder() == 0)
        return 0;

    mVertAccel = FLOWER_GRAVITY;
    mTerminalVelocity = -FX32_CONST(15);
    UpdateMatrices();

    mScale.x = FLOWER_SCALE;
    mScale.y = FLOWER_SCALE;
    mScale.z = FLOWER_SCALE;

    mdCcAc_c.Init(this, FX32_CONST(50), FX32_CONST(100), DCC_CHAR_MOVEMENT | DCC_PLAYER_INTERACT, DCC_YOSHI_TONGUE);
    mWithMeshClsn.Init(this, FX32_CONST(60), FX32_CONST(60), 0, 0);
    mWithMeshClsn.StartDetectingWater();

    pos.x = mPos.x;
    pos.y = mPos.y;
    pos.z = mPos.z;
    pos.y += FX32_CONST(20);
    dBgCh_Gnd ground;
    ground.SetObjAndPos(pos, 0);
    mGroundY = pos.y;
    if (ground.DetectClsn())
        mGroundY = ground.clsnY;
    mLifeTimer = OBJ_POWER_UP_ITEM_INIT_RESOURCES_LIFE_TIMER_FRAMES;

    if (param1 == FLOWER_PARAM_PERSISTENT) {
        if (ClosestPlayer()->param1 == CHARACTER_LUIGI && SaveData::HasPlayerLostCap() == 0) {
            SetState(FLOWER_STATE_RESTING);
        } else {
            return 0;
        }
    } else {
        SetState(FLOWER_STATE_LAUNCHED);
    }
    mAngle.y -= DEG(90);
    return 1;
}

s32 daObjPowerUpItem_c::OnYoshiTryEat()
{
    return YOSHI_EAT_FIRE;
}

daObjPowerUpItem_c *daObjPowerUpItem_c_classInit() {
    return new daObjPowerUpItem_c();
}

extern "C" SpawnInfo<daObjPowerUpItem_c> g_profile_POWER_UP_ITEM = {
    daObjPowerUpItem_c_classInit,
    0x0132,
    0x0125,
    2,
    0x00060000,
    0x00200000,
    0x01000000,
    0x01000000,
};

static char s_closeName[8] = "CLOSE";
static char s_openName[8] = "OPEN";
static char s_openWaitName[12] = "OPEN_WAIT";

FlowerEntry sPowerUpItemStates[3] = {
    {&daObjPowerUpItem_c::BeginLaunched, &daObjPowerUpItem_c::StateLaunched, s_closeName},
    {&daObjPowerUpItem_c::BeginOpening,  &daObjPowerUpItem_c::StateOpening,  s_openName},
    {&daObjPowerUpItem_c::BeginResting,  &daObjPowerUpItem_c::StateResting,  s_openWaitName},
};
