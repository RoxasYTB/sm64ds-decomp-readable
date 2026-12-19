enum daObjHatenaBlock_c_AssetId {
    ASSET_HATENA_BOX_BMD = 0x0463,
    ASSET_HATENA_KARABOX_BCA = 0x0464,
    ASSET_HATENA_KARABOX_BMD = 0x0465,
    ASSET_OBJ_CAP_BOX_L_BMD = 0x0466,
    ASSET_OBJ_CAP_BOX_M_BMD = 0x0467,
    ASSET_OBJ_CAP_BOX_W_BMD = 0x0468,
    ASSET_HATENA_BOX_KCL = 0x800d,
    ASSET_OBJ_HATENA_Y_BOX_BMD = 0x800e
};

#include "game/game_common.h"
#include "game/game_mode.h"
#include "game/actor/spawn_params.h"
#include "base_types.h"
#include "game/actors/object/question_block.h"
#include "engine/collision/terrain_query_ground.h"
#include "game/player/player_actor.h"
#include "engine/file/shared_file_ref.h"
#include "audio/sound_player.h"
#include "engine/save/save_file.h"
#include "game/actors/trigger/secret_spot.h"
#include "game/camera/camera.h"
#include "game/actors/item/koopa_shell.h"
#include "game/actors/enemy/bob_omb.h"
#include "nitro/fx/fx_types.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "engine/math/course_random.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "audio/sound_ids.h"
#include "game/stage/area_ids.h"

#define OBJ_HATENA_BLOCK_NUM_PRIZE_KINDS 4

#define OBJ_HATENA_BLOCK_STAR_MARKER_TYPE 2

#define OBJ_HATENA_BLOCK_HATENA_KARABOX_POLYGON_ID 0x19

#define OBJ_HATENA_BLOCK_ENTER_BOUNCING_BOUNCE_TIMER_FRAMES 7
#define OBJ_HATENA_BLOCK_ENTER_POPPED_BOUNCE_TIMER_FRAMES 300
#define OBJ_HATENA_BLOCK_SPAWN_PRIZE_SHELL_DESPAWN_TIMER_FRAMES 180

#define OBJ_HATENA_BLOCK_COUNT_PARAM_SHIFT 8
#define OBJ_HATENA_BLOCK_COUNT_PARAM_MASK 0xff
#define OBJ_HATENA_BLOCK_CONTENT_UNSET 0xff
#define OBJ_HATENA_BLOCK_COUNT_UNSET 0xff
#define OBJ_HATENA_BLOCK_SQUASH_Y 0x999
#define OBJ_HATENA_BLOCK_SQUASH_Y_BASE 0x666
#define OBJ_HATENA_BLOCK_BOUNCE_UP 13
#define OBJ_HATENA_BLOCK_CAP_PARAM 0x12
#define OBJ_HATENA_BLOCK_SHELL_SPEED 0x3320
#define OBJ_HATENA_BLOCK_SPRAY_SPREAD 0x1800
#define OBJ_HATENA_BLOCK_STAR_PARAM_FLAG 0x40
#define OBJ_HATENA_BLOCK_BOMB_PARAM 4
#define OBJ_HATENA_BLOCK_BOMB_FUSE_FRAMES 60
#define OBJ_HATENA_BLOCK_COIN_PARAM 2
#define OBJ_HATENA_BLOCK_NO_DIRECTION 0xff
#define OBJ_HATENA_BLOCK_COIN_SPEED_BASE 100
#define OBJ_HATENA_BLOCK_COIN_SPEED_RANGE 50
#define OBJ_HATENA_BLOCK_PERCENT 100

#define OBJ_HATENA_BLOCK_CLSN_SCALE 0x199

#define OBJ_HATENA_BLOCK_SHADOW_ALPHA 15

#define MFLAG_OFF_SCREEN 0x8

#define BLOCK_KIND_HATENA 0
#define BLOCK_KIND_ITEM 1
#define BLOCK_KIND_VS_ITEM 2
#define BLOCK_KIND_CAP_M 3
#define BLOCK_KIND_CAP_W 4
#define BLOCK_KIND_CAP_L 5

struct CLPS_Block;
struct KCL_File;
struct BCA_File;

typedef void (daObjHatenaBlock_c::*PMF)();
struct Entry { PMF pmf[2]; };

enum {
    ACTOR_HATENA_BLOCK = 20,
    ACTOR_ITEM_BLOCK = 21,
    ACTOR_VS_ITEM_BLOCK = 22,
    ACTOR_CAP_BLOCK_M = 23,
    ACTOR_CAP_BLOCK_W = 24,
    ACTOR_CAP_BLOCK_L = 25,
    ACTOR_STAR = 178,
    ACTOR_BOMBHEI = 206,
    ACTOR_OBJ_MARIO_CAP = 269,
    ACTOR_ONEUPKINOKO = 276,
    ACTOR_SCALEUP_KINOKO = 277,
    ACTOR_SHELL = 285,
    ACTOR_COIN = 288,
    ACTOR_POWER_UP_ITEM = 306,
    ACTOR_SECRET_COIN = 329,
    ACTOR_FEATHER = 345
};

enum { SAVE_FLAGS1_BIT31 = 0x80000000 };

extern "C" {
extern signed char gCurrentSublevel;
extern int gWaterHeight;
extern unsigned char gGameMode;
extern dCamera_c *gCamera;
extern char gZeroRotation[];

extern ModelFile gLuigiCapModelFile;
extern ModelFile gWarioCapModelFile;
extern ModelFile gOneUpMushroomModelFile;
extern ModelFile gBombheiModelFile;
extern ModelFile gShellGreenModelFile;
extern ModelFile gScaleUpKinokoModelFile;
extern ModelFile gMarioCapModelFile;
extern ModelFile gFeatherModelFile;
extern ModelFile gPFlowerOpenModelFile;
extern ModelFile gPFlowerCloseModelFile;

extern CLPS_Block gHatenaBlockClps;

extern void hold_d_a_obj_hatena_block(void *thiz, void *kcl, void *mtx, int fix, short s,
                                      void *clps);
}
void GetPrizeSpawnPos(Vector3 *dst, daObjHatenaBlock_c *src);

static inline int IsVsMode(void) {
    return gGameMode == GAME_MODE_VS;
}

static inline int IsOffScreen(dActor_c *actor) {
    return (actor->mFlags & MFLAG_OFF_SCREEN) != 0;
}

static inline int IsActorID(dActor_c *actor, int id) {
    return actor->actorID == id;
}

ModelFile gObjHatenaYBoxModelFile(ASSET_OBJ_HATENA_Y_BOX_BMD);
ModelFile gHatenaBoxModelFile(ASSET_HATENA_BOX_BMD);
ModelFile gHatenaKaraboxModelFile(ASSET_HATENA_KARABOX_BMD);
ModelFile gObjCapBoxMModelFile(ASSET_OBJ_CAP_BOX_M_BMD);
ModelFile gObjCapBoxLModelFile(ASSET_OBJ_CAP_BOX_L_BMD);
ModelFile gObjCapBoxWModelFile(ASSET_OBJ_CAP_BOX_W_BMD);
AnimFile gHatenaKaraboxAnimationFile(ASSET_HATENA_KARABOX_BCA);
ClsnFile gHatenaBoxCollisionFile(ASSET_HATENA_BOX_KCL);

Entry sHatenaBlockStates[3] = {
    {&daObjHatenaBlock_c::EnterIdle, &daObjHatenaBlock_c::UpdateIdle},
    {&daObjHatenaBlock_c::EnterBouncing, &daObjHatenaBlock_c::UpdateBouncing},
    {&daObjHatenaBlock_c::EnterPopped, &daObjHatenaBlock_c::UpdatePopped},
};
PMF sHatenaBlockPrizeSpawners[8][4] = {
    {&daObjHatenaBlock_c::SpawnPrizeCoins, &daObjHatenaBlock_c::SpawnPrizeCoins,
     &daObjHatenaBlock_c::SpawnPrizeCoins, &daObjHatenaBlock_c::SpawnPrizeCoins},
    {&daObjHatenaBlock_c::SpawnPrizeStar, &daObjHatenaBlock_c::SpawnPrizeStar,
     &daObjHatenaBlock_c::SpawnPrizeStar, &daObjHatenaBlock_c::SpawnPrizeStar},
    {&daObjHatenaBlock_c::SpawnPrize1Up, &daObjHatenaBlock_c::SpawnPrize1Up,
     &daObjHatenaBlock_c::SpawnPrize1Up, &daObjHatenaBlock_c::SpawnPrize1Up},
    {&daObjHatenaBlock_c::SpawnPrizeShell, &daObjHatenaBlock_c::SpawnPrizeShell,
     &daObjHatenaBlock_c::SpawnPrizeShell, &daObjHatenaBlock_c::SpawnPrizeShell},
    {&daObjHatenaBlock_c::SpawnPrizeScaleUpKinoko, &daObjHatenaBlock_c::SpawnPrizeScaleUpKinoko,
     &daObjHatenaBlock_c::SpawnPrizeScaleUpKinoko, &daObjHatenaBlock_c::SpawnPrizeScaleUpKinoko},
    {&daObjHatenaBlock_c::SpawnPrizeFeather, &daObjHatenaBlock_c::SpawnPrizePowerUpItem,
     &daObjHatenaBlock_c::SpawnPrizePowerUpItem, &daObjHatenaBlock_c::SpawnPrizePowerUpItem},
    {&daObjHatenaBlock_c::SpawnPrizePowerUpItem, &daObjHatenaBlock_c::SpawnPrizePowerUpItem,
     &daObjHatenaBlock_c::SpawnPrizePowerUpItem, &daObjHatenaBlock_c::SpawnPrizePowerUpItem},
    {&daObjHatenaBlock_c::SpawnPrizeBobOmb, &daObjHatenaBlock_c::SpawnPrizePowerUpItem,
     &daObjHatenaBlock_c::SpawnPrizePowerUpItem, &daObjHatenaBlock_c::SpawnPrizePowerUpItem},
};
PMF sHatenaBlockVsPrizeSpawners[1][4] = {
    {&daObjHatenaBlock_c::SpawnPrizeFeather, &daObjHatenaBlock_c::SpawnPrizeFeather,
     &daObjHatenaBlock_c::SpawnPrizeFeather, &daObjHatenaBlock_c::SpawnPrizeFeather},
};

daObjHatenaBlock_c *daObjHatenaBlock_c_classInit_VS_ITEM_BLOCK() {
    return new daObjHatenaBlock_c();
}

daObjHatenaBlock_c *daObjHatenaBlock_c_classInit_HATENA_BLOCK() {
    return new daObjHatenaBlock_c();
}

daObjHatenaBlock_c *daObjHatenaBlock_c_classInit_ITEM_BLOCK() {
    return new daObjHatenaBlock_c();
}

daObjHatenaBlock_c *daObjHatenaBlock_c_classInit_CAP_BLOCK_M() {
    return new daObjHatenaBlock_c();
}

daObjHatenaBlock_c *daObjHatenaBlock_c_classInit_CAP_BLOCK_L() {
    return new daObjHatenaBlock_c();
}

daObjHatenaBlock_c *daObjHatenaBlock_c_classInit_CAP_BLOCK_W() {
    return new daObjHatenaBlock_c();
}

int daObjHatenaBlock_c::InitResources()
{
    void *modelFile = 0;
    switch (actorID - ACTOR_HATENA_BLOCK) {
    case BLOCK_KIND_HATENA:
        modelFile = dExtSimpleModel_c::LoadFile(gHatenaBoxModelFile);
        mAnmModel.SetFile(dExtSimpleModel_c::LoadFile(gHatenaKaraboxModelFile), 1, OBJ_HATENA_BLOCK_HATENA_KARABOX_POLYGON_ID);
        mAnmModel.SetAnim(dExtFrameCtrl_c::LoadFile(gHatenaKaraboxAnimationFile), ANIM_LOOP, FX32_ONE, 0);
        dExtSimpleModel_c::LoadFile(gBombheiModelFile);
        break;
    case BLOCK_KIND_ITEM:
    case BLOCK_KIND_VS_ITEM:
        modelFile = dExtSimpleModel_c::LoadFile(gObjHatenaYBoxModelFile);
        break;
    case BLOCK_KIND_CAP_M:
        modelFile = dExtSimpleModel_c::LoadFile(gObjCapBoxMModelFile);
        dExtSimpleModel_c::LoadFile(gMarioCapModelFile);
        dExtSimpleModel_c::LoadFile(gBombheiModelFile);
        break;
    case BLOCK_KIND_CAP_L:
        modelFile = dExtSimpleModel_c::LoadFile(gObjCapBoxLModelFile);
        dExtSimpleModel_c::LoadFile(gLuigiCapModelFile);
        dExtSimpleModel_c::LoadFile(gBombheiModelFile);
        break;
    case BLOCK_KIND_CAP_W:
        modelFile = dExtSimpleModel_c::LoadFile(gObjCapBoxWModelFile);
        dExtSimpleModel_c::LoadFile(gWarioCapModelFile);
        dExtSimpleModel_c::LoadFile(gBombheiModelFile);
        break;
    }

    mModel.SetFile((BMD_File *)modelFile, 1, -1);
    mShadowModel.InitCuboid();
    ChangeState(STATE_IDLE);
    mTerminalVelocity = -FX32_CONST(60);
    mScale.x = FX32_ONE;
    mScale.y = FX32_ONE;
    mScale.z = FX32_ONE;
    UpdateModelMatrix();
    UpdateMeshCollider();
    mShadowMat = mModel.mat4x3;
    {
        KCL_File *kcl = dBgW_Kc::LoadFile(gHatenaBoxCollisionFile);
        mMeshCollider.SetFile(kcl, mClsnMat, OBJ_HATENA_BLOCK_CLSN_SCALE, mAngle.y, gHatenaBlockClps);
    }
    mHomePosY = mPos.y;
    mContentType = (unsigned char)param1;
    if (mContentType == OBJ_HATENA_BLOCK_CONTENT_UNSET)
        mContentType = 0;
    if (mContentType == CONTENT_STAR) {
        mStarId = (unsigned char)(param1 >> 8);
        if (mStarId == STAR_ID_NONE)
            mStarId = 0;
        mStarTracked = TrackStar(mStarId, OBJ_HATENA_BLOCK_STAR_MARKER_TYPE);
    }

    if (IsActorID(this, ACTOR_VS_ITEM_BLOCK)) {
        mContentType = 0;
        dExtSimpleModel_c::LoadFile(gFeatherModelFile);
    }

    if (IsActorID(this, ACTOR_HATENA_BLOCK) || IsActorID(this, ACTOR_ITEM_BLOCK)) {
        switch (mContentType) {
        case CONTENT_COINS:
        case CONTENT_STAR:
            break;
        case CONTENT_SHELL:
            dExtSimpleModel_c::LoadFile(gShellGreenModelFile);
            break;
        case CONTENT_ONEUP:
            dExtSimpleModel_c::LoadFile(gOneUpMushroomModelFile);
            break;
        case CONTENT_SCALEUP_KINOKO:
            dExtSimpleModel_c::LoadFile(gScaleUpKinokoModelFile);
            break;
        case CONTENT_POWER_UP_7:
            dExtSimpleModel_c::LoadFile(gPFlowerOpenModelFile);
            dExtSimpleModel_c::LoadFile(gPFlowerCloseModelFile);
            dExtSimpleModel_c::LoadFile(gBombheiModelFile);
            break;
        case CONTENT_POWER_UP_5:
            dExtSimpleModel_c::LoadFile(gFeatherModelFile);
            dExtSimpleModel_c::LoadFile(gPFlowerOpenModelFile);
            dExtSimpleModel_c::LoadFile(gPFlowerCloseModelFile);
            break;
        case CONTENT_POWER_UP_6:
            dExtSimpleModel_c::LoadFile(gPFlowerOpenModelFile);
            dExtSimpleModel_c::LoadFile(gPFlowerCloseModelFile);
            break;
        }
    }
    return 1;
}

int daObjHatenaBlock_c::Behavior()
{
    CallStateUpdate();
    if (mState != STATE_POPPED) {
        UpdatePos(0);
        if (mPos.y <= mHomePosY)
            mPos.y = mHomePosY;
        UpdateModelMatrix();
        UpdateDropShadow();
    }
    mMeshCollider.SetClipRadius(FX32_CONST(140));
    mMeshCollider.SetClipOffsetY(FX32_CONST(70));
    if (mState != STATE_IDLE) {
        if (mMeshCollider.IsEnabled() != 0) {
            mMeshCollider.Disable();
        }
    } else if ((gSaveBlock.file.flags1 & SAVE_FLAGS1_BIT31) == 0 &&
               IsActorID(this, ACTOR_HATENA_BLOCK)) {
        mAnmModel.Advance();
        if (mMeshCollider.IsEnabled() != 0) {
            mMeshCollider.Disable();
        }
    } else if (IsVsMode()) {
        if (mMeshCollider.IsEnabled() == 0) {
            mMeshCollider.Enable(this);
        }
    } else if (gCurrentSublevel == SUBLEVEL_RAINBOW_CRUISE) {
        if (IsClsnInRange(FX32_CONST(1120), FX32_CONST(70)) != 0) {
            UpdateMeshCollider();
        }
    } else if (IsClsnInRange(FX32_CONST(280), FX32_CONST(70)) != 0) {
        UpdateMeshCollider();
    }
    return 1;
}

int daObjHatenaBlock_c::Render()
{
    if (mState != STATE_POPPED) {
        if ((gSaveBlock.file.flags1 & SAVE_FLAGS1_BIT31) == 0 &&
            IsActorID(this, ACTOR_HATENA_BLOCK))
            mAnmModel.Render(0);
        else
            mModel.Render(&mScale);
    }
    return 1;
}

int daObjHatenaBlock_c::CleanupResources()
{
    if (mMeshCollider.IsEnabled())
        mMeshCollider.Disable();

    if (IsActorID(this, ACTOR_VS_ITEM_BLOCK))
        gFeatherModelFile.Release();

    if (IsActorID(this, ACTOR_HATENA_BLOCK) || IsActorID(this, ACTOR_ITEM_BLOCK)) {
        switch (mContentType) {
        case CONTENT_STAR:
            UntrackStar(mStarTracked);
            break;
        case CONTENT_SHELL:
            gShellGreenModelFile.Release();
            break;
        case CONTENT_ONEUP:
            gOneUpMushroomModelFile.Release();
            break;
        case CONTENT_SCALEUP_KINOKO:
            gScaleUpKinokoModelFile.Release();
            break;
        case CONTENT_POWER_UP_7:
            gPFlowerOpenModelFile.Release();
            gPFlowerCloseModelFile.Release();
            gBombheiModelFile.Release();
            break;
        case CONTENT_POWER_UP_5:
            gFeatherModelFile.Release();
            gPFlowerOpenModelFile.Release();
            gPFlowerCloseModelFile.Release();
            break;
        case CONTENT_POWER_UP_6:
            gPFlowerOpenModelFile.Release();
            gPFlowerCloseModelFile.Release();
            break;
        }
    }

    switch (actorID - ACTOR_HATENA_BLOCK) {
    case BLOCK_KIND_HATENA:
        gHatenaBoxModelFile.Release();
        gHatenaKaraboxModelFile.Release();
        gHatenaKaraboxAnimationFile.Release();
        gBombheiModelFile.Release();
        break;
    case BLOCK_KIND_ITEM:
    case BLOCK_KIND_VS_ITEM:
        gObjHatenaYBoxModelFile.Release();
        break;
    case BLOCK_KIND_CAP_M:
        gObjCapBoxMModelFile.Release();
        gMarioCapModelFile.Release();
        gBombheiModelFile.Release();
        break;
    case BLOCK_KIND_CAP_L:
        gObjCapBoxLModelFile.Release();
        gLuigiCapModelFile.Release();
        gBombheiModelFile.Release();
        break;
    case BLOCK_KIND_CAP_W:
        gObjCapBoxWModelFile.Release();
        gWarioCapModelFile.Release();
        gBombheiModelFile.Release();
    }
    gHatenaBoxCollisionFile.Release();
    return 1;
}

void daObjHatenaBlock_c::UpdateModelMatrix() {
    Matrix4x3_FromRotationY(&mModel.mat4x3, mAngle.y);
    mModel.mat4x3.t.x = mPos.x >> 3;
    mModel.mat4x3.t.y = (mPos.y + mBounceYOffs) >> 3;
    mModel.mat4x3.t.z = mPos.z >> 3;
    if (gSaveBlock.file.flags1 & SAVE_FLAGS1_BIT31)
        return;
    if (!IsActorID(this, ACTOR_HATENA_BLOCK))
        return;
    mAnmModel.mat4x3 = mModel.mat4x3;
}

void daObjHatenaBlock_c::UpdateDropShadow() {
    int shadowScale, height, paddedHeight;

    if (!IsOffScreen(this) || IsVsMode())
        mFloorY = GetFloorY();
    height = mPos.y - mFloorY;
    if (height <= FX32_CONST(1.0)) height = FX32_CONST(1.0);
    shadowScale = FX_MUL(height, FX32_CONST(0.09375));
    shadowScale = FX32_CONST(180.0) - shadowScale;
    paddedHeight = height + FX32_CONST(532);
    if (shadowScale < FX32_CONST(10.0)) shadowScale = FX32_CONST(10.0);
    if (paddedHeight < FX32_CONST(512)) paddedHeight = FX32_CONST(512);
    mClipOffsetY = -((int)((height + FX32_CONST(20)) + ((unsigned)(height + FX32_CONST(20)) >> 31)) >> 1);
    mClipRadius = (int)(paddedHeight + ((unsigned)paddedHeight >> 31)) >> 4;
    shadowScale = FX_MUL(shadowScale, mScale.x);
    Matrix4x3_FromRotationY(&mShadowMat, mAngle.y);
    mShadowMat.t.x = mPos.x >> 3;
    mShadowMat.t.y = (mPos.y - FX32_CONST(32)) >> 3;
    mShadowMat.t.z = mPos.z >> 3;
    DropShadowScaleXYZ(mShadowModel, mShadowMat, shadowScale, height + FX32_CONST(20), shadowScale, OBJ_HATENA_BLOCK_SHADOW_ALPHA);
}

void daObjHatenaBlock_c::UpdateMeshCollider() {
    mClsnMat = mModel.mat4x3;
    mClsnMat.t.x = mPos.x;
    mClsnMat.t.y = mPos.y + mBounceYOffs;
    mClsnMat.t.z = mPos.z;
    mMeshCollider.Transform(mClsnMat, mAngle.y);
}

void daObjHatenaBlock_c::CallStateUpdate() {
    int j = mState;
    (this->*sHatenaBlockStates[j].pmf[1])();
}

void daObjHatenaBlock_c::ChangeState(int i) {
    mState = i;
    int j = mState;
    (this->*sHatenaBlockStates[j].pmf[0])();
}

void daObjHatenaBlock_c::EnterIdle() {
    mBounceYOffs = 0;
    mScale.x = FX32_ONE;
    mScale.y = FX32_ONE;
    mScale.z = FX32_ONE;
    mVertAccel = -FX32_CONST(8);
}

void daObjHatenaBlock_c::UpdateIdle() {
    daPly_c *player;
    if (!(gSaveBlock.file.flags1 & SAVE_FLAGS1_BIT31)) {
        if (IsActorID(this, ACTOR_HATENA_BLOCK))
            return;
    }
    player = ClosestPlayer();
    if (player->mIsMega == 0)
        return;
    if (Vec3_HorzDist(&mPos, &player->mPos) >= FX32_CONST(200))
        return;
    if (mPos.y <= player->mPos.y)
        return;
    OnHitByMegaChar(*player);
}

void daObjHatenaBlock_c::EnterBouncing() {
    Vector3 pos = mPos;
    Earthquake(pos, FX32_CONST(1500));
    mBounceAng = DEG(90);
    mBounceTimer = OBJ_HATENA_BLOCK_ENTER_BOUNCING_BOUNCE_TIMER_FRAMES;
}

void daObjHatenaBlock_c::UpdateBouncing() {
    Vector3 pos;
    int ch;
    u16 typ;
    dActor_c *held;
    GetPrizeSpawnPos(&pos, this);
    if (DecIfAbove0_Short(&mBounceTimer) != 0) {
        mScale.y = FX_MUL(FX_SinIdx((u16)mBounceAng >> 4) + FX32_ONE, OBJ_HATENA_BLOCK_SQUASH_Y) + OBJ_HATENA_BLOCK_SQUASH_Y_BASE;
        mScale.x = FX_MUL(FX32_ONE - FX_SinIdx((u16)mBounceAng >> 4), FX32_ONE) + FX32_CONST(1.0);
        mScale.z = mScale.x;
        mBounceYOffs = (FX32_ONE - FX_SinIdx((u16)mBounceAng >> 4)) * OBJ_HATENA_BLOCK_BOUNCE_UP;
        mBounceAng += DEG(22.5);

        return;
    }
    held = mHeldActor;
    if (held != 0) {
        if (held->actorID == ACTOR_SECRET_COIN)
            ((daSCoin_c *)held)->Collect();
        mHeldActor = 0;
    }
    Sound::PlayBank3(NCS_SE_SCT_BIGSWITCH, mCamSpacePos);
    Particle::System::NewSimple(kPtclBlockBreakA, pos.x, pos.y, pos.z);
    Particle::System::NewSimple(kPtclBlockBreakB, pos.x, pos.y, pos.z);
    typ = actorID;
    switch (typ - ACTOR_HATENA_BLOCK) {
    case BLOCK_KIND_ITEM: case BLOCK_KIND_VS_ITEM:
        Particle::System::NewSimple(kPtclItemBlockBreak, pos.x, pos.y, pos.z);
        break;
    case BLOCK_KIND_HATENA:
        Particle::System::NewSimple(kPtclHatenaBlockBreak, pos.x, pos.y, pos.z);
        break;
    case BLOCK_KIND_CAP_M: case BLOCK_KIND_CAP_W: case BLOCK_KIND_CAP_L:
        Particle::System::NewSimple(kPtclCapBlockBreak, pos.x, pos.y, pos.z);
        break;
    }
    ch = mHitterParam;
    if (ch < 0) ch = 0; else if (ch > OBJ_HATENA_BLOCK_NUM_PRIZE_KINDS - 1) ch = OBJ_HATENA_BLOCK_NUM_PRIZE_KINDS - 1;
    typ = actorID;
    switch (typ - ACTOR_HATENA_BLOCK) {
    case BLOCK_KIND_ITEM: {
        PMF (*tbl)[OBJ_HATENA_BLOCK_NUM_PRIZE_KINDS] = sHatenaBlockPrizeSpawners;
        u8 content = mContentType;
        (this->*tbl[content][0])();
        break;
    }
    case BLOCK_KIND_VS_ITEM: {
        PMF (*tbl)[OBJ_HATENA_BLOCK_NUM_PRIZE_KINDS] = sHatenaBlockVsPrizeSpawners;
        u8 content = mContentType;
        if (ch >= OBJ_HATENA_BLOCK_NUM_PRIZE_KINDS) ch = 0;
        (this->*tbl[content][ch])();
        break;
    }
    case BLOCK_KIND_HATENA:
        if (SaveData::HasPlayerLostCap() == 0 || gCurrentSublevel == SUBLEVEL_HABATAKE) {
            PMF (*tbl)[OBJ_HATENA_BLOCK_NUM_PRIZE_KINDS] = sHatenaBlockPrizeSpawners;
            u8 content = mContentType;
            if (ch >= OBJ_HATENA_BLOCK_NUM_PRIZE_KINDS) ch = 0;
            (this->*tbl[content][ch])();
        } else {
            SpawnPrizeBobOmb();
        }
        break;
    case BLOCK_KIND_CAP_M:
        if (SaveData::HasPlayerLostCap() == 0)
            SpawnPrizeMarioCap(0, OBJ_HATENA_BLOCK_CAP_PARAM);
        else
            SpawnPrizeBobOmb();
        break;
    case BLOCK_KIND_CAP_L:
        if (SaveData::HasPlayerLostCap() == 0)
            SpawnPrizeMarioCap(1, OBJ_HATENA_BLOCK_CAP_PARAM);
        else
            SpawnPrizeBobOmb();
        break;
    case BLOCK_KIND_CAP_W:
        if (SaveData::HasPlayerLostCap() == 0)
            SpawnPrizeMarioCap(2 , OBJ_HATENA_BLOCK_CAP_PARAM);
        else
            SpawnPrizeBobOmb();
        break;
    }
    ChangeState(STATE_POPPED);
}

void daObjHatenaBlock_c::EnterPopped() {
    mBounceTimer = OBJ_HATENA_BLOCK_ENTER_POPPED_BOUNCE_TIMER_FRAMES;
    mVertAccel = -FX32_CONST(8);
}

void daObjHatenaBlock_c::UpdatePopped() {
    int r = DecIfAbove0_Short(&mBounceTimer);
    if (r != 0)
        return;
    r = DistToCPlayer();
    if (r <= FX32_CONST(100))
        return;
    ChangeState(STATE_IDLE);
}

void daObjHatenaBlock_c::OnGroundPounded(dActor_c &other)
{
    if (mState == STATE_BOUNCING) return;
    int r = IsHitBlocked();
    if (r != 0) return;
    mHitterParam = other.param1;
    ChangeState(STATE_BOUNCING);
}

void daObjHatenaBlock_c::OnAttacked1(dActor_c &other) {
    int v = mState;
    if (v != STATE_BOUNCING) {
        if (!IsHitBlocked()) {
            int val = other.param1;
            mHitterParam = val;
            ChangeState(STATE_BOUNCING);
        }
    }
}

void daObjHatenaBlock_c::OnKicked(dActor_c &other)
{
    if (mState == STATE_BOUNCING) return;
    int r = IsHitBlocked();
    if (r != 0) return;
    mHitterParam = other.param1;
    ChangeState(STATE_BOUNCING);
}

void daObjHatenaBlock_c::OnHitByMegaChar(daPly_c &player) {
    if (mState == STATE_BOUNCING) return;
    if (IsHitBlocked() != 0)
        return;
    player.IncMegaKillCount();
    mHitterParam = player.param1;
    ChangeState(STATE_BOUNCING);
}

void daObjHatenaBlock_c::OnHitFromUnderneath(dActor_c &other) {
    if (mState != STATE_BOUNCING) {
        mVertAccel = -FX32_CONST(8);
        mSpeed.y = FX32_CONST(30);
        if (!IsHitBlocked()) {
            mHitterParam = other.param1;
            ChangeState(STATE_BOUNCING);
        }
    }
}

void GetPrizeSpawnPos(Vector3 *dst, daObjHatenaBlock_c *src) {
    int z = src->mPos.z;
    int liftedY = src->mPos.y + FX32_CONST(50);
    dst->x = src->mPos.x;
    dst->y = liftedY;
    dst->z = z;
}

int daObjHatenaBlock_c::GetFloorY() {
    Vector3 pos(mPos.x, mPos.y + FX32_CONST(40), mPos.z);
    dBgCh_Gnd rg;
    rg.SetObjAndPos(pos, 0);
    rg.mProbeHeight = FX32_CONST(1000);
    int r = mPos.y;
    if (rg.DetectClsn())
        r = rg.clsnY;
    return r;
}

void daObjHatenaBlock_c::SpawnPrizeMarioCap(int p1, int p2) {
    Vector3 pos;
    int rnd;
    dActor_c* o;
    dCamera_c* g;
    GetPrizeSpawnPos(&pos, this);
    o = dActor_c::Spawn(ACTOR_OBJ_MARIO_CAP, p2 | (p1 << 8), pos, 0, mAreaId, -1);
    if (o == 0) return;
    g = gCamera;
    Vector3 vel(0, FX32_CONST(17), 0);
    rnd = RandomIntInternal(&gActorRng.value);
    {
        int vsum = rnd + (g->mAngleY + DEG(180));
        o->mPrevAngle.x = 0;
        o->mPrevAngle.y = (short)vsum;
        o->mPrevAngle.z = 0;
        o->mHorzSpeed = OBJ_HATENA_BLOCK_SHELL_SPEED;
        o->mSpeed.x = vel.x;
        o->mSpeed.y = vel.y;
        o->mSpeed.z = vel.z;
    }
}

void daObjHatenaBlock_c::SpawnPrizeCoins() {
    Vector3 pos;
    GetPrizeSpawnPos(&pos, this);
    int count = (param1 >> OBJ_HATENA_BLOCK_COUNT_PARAM_SHIFT) & OBJ_HATENA_BLOCK_COUNT_PARAM_MASK;
    if (count == OBJ_HATENA_BLOCK_COUNT_UNSET)
        count = 1;
    Vector3 from = pos;
    SpawnCoinSpray(&from, count, OBJ_HATENA_BLOCK_SPRAY_SPREAD, 0);
    KillAndTrackInDeathTable();
}

void daObjHatenaBlock_c::SpawnPrizeStar() {
    Vector3 pos;
    GetPrizeSpawnPos(&pos, this);
    dActor_c::Spawn(ACTOR_STAR, mStarId | OBJ_HATENA_BLOCK_STAR_PARAM_FLAG, pos, 0, mAreaId, -1);
    MarkForDestruction();
}

void daObjHatenaBlock_c::SpawnPrize1Up() {
    struct Vector3 pos;
    GetPrizeSpawnPos(&pos, this);
    dActor_c::Spawn(ACTOR_ONEUPKINOKO, 0, pos, 0, mAreaId, -1);
    KillAndTrackInDeathTable();
}

void daObjHatenaBlock_c::SpawnPrizeScaleUpKinoko() {
    Vector3 v;
    GetPrizeSpawnPos(&v, this);
    signed char cc = mAreaId;
    dActor_c::Spawn(ACTOR_SCALEUP_KINOKO, 0, v, (const Vector3_16*)0, cc, -1);
}

void daObjHatenaBlock_c::SpawnPrizeShell() {
    Vector3 v;
    GetPrizeSpawnPos(&v, this);
    void *a = dActor_c::Spawn(ACTOR_SHELL, 0, v, 0, mAreaId, -1);
    if (a)
        ((daShl_c *)a)->mDespawnTimer = OBJ_HATENA_BLOCK_SPAWN_PRIZE_SHELL_DESPAWN_TIMER_FRAMES;
}

void daObjHatenaBlock_c::SpawnPrizeFeather() {
    struct Vector3 pos;
    struct Vector3_16 rot;
    GetPrizeSpawnPos(&pos, this);

    rot.x = *(u16 *)(gZeroRotation);
    rot.y = *(u16 *)(gZeroRotation + 2);
    rot.z = *(u16 *)(gZeroRotation + 4);
    if (IsVsMode()) {
        rot.y = mAngle.y;
    } else {
        rot.y = gCamera->mAngleY + DEG(90);
    }
    dActor_c::Spawn(ACTOR_FEATHER, 0, pos, &rot, mAreaId, -1);
}

void daObjHatenaBlock_c::SpawnPrizePowerUpItem() {
    Vector3 v;
    GetPrizeSpawnPos(&v, this);
    dActor_c::Spawn(ACTOR_POWER_UP_ITEM, 0u, v, 0, mAreaId, -1);
}

void daObjHatenaBlock_c::SpawnPrizeBobOmb() {
    Vector3 v;
    GetPrizeSpawnPos(&v, this);
    daBmb_c *a = (daBmb_c *)dActor_c::Spawn(ACTOR_BOMBHEI, OBJ_HATENA_BLOCK_BOMB_PARAM, v, 0, mAreaId, -1);
    if (a == 0)
        return;
    a->ChaseClosestPlayer();
    a->LightFuse(OBJ_HATENA_BLOCK_BOMB_FUSE_FRAMES);
}

void daObjHatenaBlock_c::SpawnCoinSpray(Vector3 *pos, int n, unsigned int speed, short baseAngle) {
    dActor_c *a;
    int dir;
    unsigned int rnd;
    unsigned int q;
    int prevDir = OBJ_HATENA_BLOCK_NO_DIRECTION;
    int i = 0;

    if (n <= 0) return;

    do {
        a = dActor_c::Spawn(ACTOR_COIN, OBJ_HATENA_BLOCK_COIN_PARAM, *pos, 0, mAreaId, -1);
        if (a != 0) {
            do {
                rnd = RandomIntInternal(&gActorRng.value);
                dir = (int)((rnd >> 0x10) << 0x1b) >> 0x10;
            } while (dir == prevDir);
            rnd = RandomIntInternal(&gActorRng.value);
            a->mPrevAngle.x = 0;
            q = rnd >> 0x10;
            speed = (speed * (q % OBJ_HATENA_BLOCK_COIN_SPEED_RANGE + OBJ_HATENA_BLOCK_COIN_SPEED_BASE)) / OBJ_HATENA_BLOCK_PERCENT;
            prevDir = dir;
            a->mPrevAngle.y = baseAngle + dir;
            a->mPrevAngle.z = 0;
            a->mHorzSpeed = speed;
        }
        i++;
    } while (i < n);
}

int daObjHatenaBlock_c::IsHitBlocked() {
    if (gCurrentSublevel == SUBLEVEL_WATER_CITY) {
        if ((mHomePosY - FX32_CONST(50)) <= gWaterHeight)
            return 1;
    } else {
        if (gCurrentSublevel == SUBLEVEL_METAL_SWITCH)
            return 0;
        if (ClosestPlayer()->mIsUnderwater)
            return 1;
    }
    return 0;
}

extern "C" SpawnInfo<daObjHatenaBlock_c> g_profile_VS_ITEM_BLOCK = {
    daObjHatenaBlock_c_classInit_VS_ITEM_BLOCK,
    0x16,
    0x28,
    0x2,
    0x60000,
    0x100000,
    0x1000000,
    0x1000000};

extern "C" SpawnInfo<daObjHatenaBlock_c> g_profile_HATENA_BLOCK = {
    daObjHatenaBlock_c_classInit_HATENA_BLOCK,
    0x14,
    0x26,
    0x2,
    0x60000,
    0x100000,
    0x1000000,
    0x1000000};

extern "C" SpawnInfo<daObjHatenaBlock_c> g_profile_ITEM_BLOCK = {
    daObjHatenaBlock_c_classInit_ITEM_BLOCK,
    0x15,
    0x27,
    0x2,
    0x60000,
    0x100000,
    0x1000000,
    0x1000000};

extern "C" SpawnInfo<daObjHatenaBlock_c> g_profile_CAP_BLOCK_M = {
    daObjHatenaBlock_c_classInit_CAP_BLOCK_M,
    0x17,
    0x29,
    0x2,
    0x60000,
    0x100000,
    0x1000000,
    0x1000000};

extern "C" SpawnInfo<daObjHatenaBlock_c> g_profile_CAP_BLOCK_L = {
    daObjHatenaBlock_c_classInit_CAP_BLOCK_L,
    0x19,
    0x2b,
    0x2,
    0x60000,
    0x100000,
    0x1000000,
    0x1000000};

extern "C" SpawnInfo<daObjHatenaBlock_c> g_profile_CAP_BLOCK_W = {
    daObjHatenaBlock_c_classInit_CAP_BLOCK_W,
    0x18,
    0x2a,
    0x2,
    0x60000,
    0x100000,
    0x1000000,
    0x1000000};
