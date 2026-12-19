//cpp
/**
 * daObjHatenaBlock_c -- the ? block and its relatives, ov102: HATENA_BLOCK 20,
 * ITEM_BLOCK 21, VS_ITEM_BLOCK 22, CAP_BLOCK_M / W / L 23-25.
 *
 * One class, six registry factories. Hit from below, kicked, ground-pounded,
 * hit by a mega player or attacked, the block bounces (squash and stretch),
 * then pops and spawns its prize. HATENA_BLOCK / ITEM_BLOCK take the prize
 * from a content-type table (mContentType, the low byte of param1): a spray
 * of COINs, a STAR, a ONEUPKINOKO, a SHELL, a SCALEUP_KINOKO, or a
 * FEATHER / POWER_UP_ITEM / BOMBHEI chosen by the hitter's param1
 * (daObjHatenaBlock_c.h, Content); VS_ITEM_BLOCK uses a one-row table of
 * FEATHERs; each CAP_BLOCK spawns an OBJ_MARIO_CAP for one character
 * (M / L / W = 0 / 1 / 2), or a BOMBHEI when SaveData::HasPlayerLostCap()
 * is non-zero. A popped block that survives its prize (coins, the star
 * and the 1-up kill it) is not drawn and returns to IDLE after 300 frames
 * once the player is more than 100 units away.
 *
 * STATES. mState (daObjHatenaBlock_c::State) indexes the {enter, update}
 * table at sHatenaBlockStates: ChangeState enters a state,
 * CallStateUpdate (top of Behavior) runs its update:
 *   IDLE      EnterIdle      UpdateIdle      (mega-player check)
 *   BOUNCING  EnterBouncing  UpdateBouncing  (squash, then the prize)
 *   POPPED    EnterPopped    UpdatePopped    (300-frame wait)
 * The names are descriptive; the ROM stores none. Prize rows are
 * sHatenaBlockPrizeSpawners (rows 0..7 by content, 4 columns by hitter) and
 * sHatenaBlockVsPrizeSpawners (VS); the spawners are the func_ov102_02149xxx
 * routines below, each commented with what it spawns.
 *
 * daObjHatenaBlock_c_classInit_* are reconstructed names (RTTI
 * daObjHatenaBlock_c, the six registry IDs above); retail does not store
 * them. Historical aliases: QuestionBlock_Spawn, ExclamationBlock_Spawn,
 * ExclamationBlockVs_Spawn, CapBlockMario/Wario/Luigi_Spawn.
 *
 * DO NOT "TIDY" THESE -- each one is load-bearing:
 *
 *   The destructor stays inline; out of line, mwccarm emits D0 before D1.
 *
 *   `return new` emits a homeless _ZN10dBgActor_cD2Ev. That is a licensed
 *   deadstrip, the same helper ov045/daObjKm2_Ami_Bou_c records.
 *
 *   The spawn helpers' prize points are Vector3 locals. The TU already
 *   emits Vector3 D1 (licensed deadstrip-duplicates), so they cost nothing.
 *
 *   OnAttacked1 / OnHitFromUnderneath keep their valueless nested-if exits;
 *   C++ rejects a valueless return in a non-void function.
 *
 * Known limits:
 *   The helpers carry role names (symbols/actor_renames.tsv records the evidence for each);
 *   GetPrizeSpawnPos is descriptive too. All take the block as arg0 and are declared as members on
 *   daObjHatenaBlock_c except GetPrizeSpawnPos, which takes it as arg1
 *   (the out-param is arg0) and stays free. The state and prize tables use
 *   native daObjHatenaBlock_c member pointers. All observed callers discard
 *   the three corrected handlers' return values.
 *   None is coined.
 *   Unrecovered meanings: SaveData::flags1 bit 31 (SAVE_FLAGS1_BIT31); the
 *   LEVEL_ID values 0x1c / 0x1f / 0x21 this class special-cases (0x15 is
 *   Wet-Dry World per dActor_c::GetWaterHeightWDW); the
 *   particle IDs 9 / 0xb / 0xc / 0xd / 0x10 and sound 0 used at the pop; the
 *   spawn parameters handed to the prizes (STAR |0x40, COIN 2, BOMBHEI 4);
 *   what dBgActor_c::IsClsnInRange's two arguments and
 *   the two mesh-collider words poked in Behavior are; the files loaded at
 *   gFeatherModelFile, gLuigiCapModelFile, gWarioCapModelFile and
 *   gMarioCapModelFile; why
 *   the hitter's param1 picks the prize column (it is clamped to 0..3 and
 *   the table has no column names); and why a lost cap swaps the prize for a
 *   BOMBHEI.
 *
 * Native file-handle and dispatch-table storage is owned in .bss and
 * initialized by this TU. Its complete RTTI, six SpawnInfo profiles and
 * vtable are owned in .data, together with all 42 native member-pointer
 * descriptors. Their address labels remain configuration identities.
 *
 * NOT OWNED BY THIS TU (named where they live, not here):
 *   ChaseClosestPlayer / LightFuse -- daBmb_c helpers, called by
 *     SpawnPrizeBobOmb on the Bob-omb it spawns.
 *   daSCoin_c::Collect -- ov002; the bounce end calls it on a held
 *     SECRET_COIN (actorID 0x149).
 *   data_ov002_0210d9* / da40 / d954 -- ov002 BMD/CLPS handles loaded for
 *     the caps and contents.
 *   FX_SinCosTable_ -- NitroSDK's sin/cos table; the bounce squash indexes it
 *     by mBounceAng.
 *   gSaveBlock, gGameMode, gCurrentSublevel, gWaterHeight, gCamera,
 *     gActorRng, gZeroRotation -- arm9 globals.
 *
 * deslop leftovers:
 * - GetPrizeSpawnPos stays free: it writes the prize point into a
 *   caller's buffer in arg0 and takes the block in arg1, so member form
 *   would swap the register operands.
 * - GetPrizeSpawnPos takes int * (its symbol is mangled with Pi), so
 *   the Vector3 prize points reach it through (int *) casts.
 */

/* Runtime asset handles: below 0x8000 resolved through the overlay 0 file table,
 * from 0x8000 file n of ARCHIVE/arc0.narc. */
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

#include "common.h"
#include "GameMode.h"
#include "SpawnInfo.h"
#include "types.h"
#include "daObjHatenaBlock_c.h"
#include "dBgCh_Gnd.h"
#include "daPly_c.h"
#include "SharedFilePtr.h"
#include "Sound.h"
#include "SaveData.h"
#include "daSCoin_c.h"
#include "dCamera_c.h"
#include "daShl_c.h"
#include "daBmb_c.h"
#include "nitro/fx/fx.h"
#include "Particle__System.h"
#include "ParticleIds.h"
#include "LevelRng.h"
#include "nitro/fx/fx_trig.h"
#include "math/CalcLib.h"
#include "math/MtxStack.h"
#include "sound_data.h"
#include "Sublevel.h"

#define OBJ_HATENA_BLOCK_NUM_PRIZE_KINDS 4   /* entries of sHatenaBlockPrizeSpawners / sHatenaBlockVsPrizeSpawners rows */

#define OBJ_HATENA_BLOCK_STAR_MARKER_TYPE 2 /* TrackStar's marker type */

/* The last argument of each model's SetFile. */
#define OBJ_HATENA_BLOCK_HATENA_KARABOX_POLYGON_ID 0x19 /* SetFile: the model's polygon ID */

/* Timer lengths and thresholds, named after the function and the timer member they belong to. */
#define OBJ_HATENA_BLOCK_ENTER_BOUNCING_BOUNCE_TIMER_FRAMES 7
#define OBJ_HATENA_BLOCK_ENTER_POPPED_BOUNCE_TIMER_FRAMES 300
#define OBJ_HATENA_BLOCK_SPAWN_PRIZE_SHELL_DESPAWN_TIMER_FRAMES 180

/* Fields of the spawn parameters (param1 etc.), named after the member each one fills. */
#define OBJ_HATENA_BLOCK_COUNT_PARAM_SHIFT 8
#define OBJ_HATENA_BLOCK_COUNT_PARAM_MASK 0xff
#define OBJ_HATENA_BLOCK_CONTENT_UNSET 0xff /* mContentType value read as content 0 */
#define OBJ_HATENA_BLOCK_COUNT_UNSET 0xff /* coin count byte read as one coin */
#define OBJ_HATENA_BLOCK_SQUASH_Y 0x999 /* the bounce stretches y by this (fx32, about 0.6) times (1 + sine) */
#define OBJ_HATENA_BLOCK_SQUASH_Y_BASE 0x666 /* plus this (fx32, about 0.4) */
#define OBJ_HATENA_BLOCK_BOUNCE_UP 13 /* units the block rises per unit of (1 - sine) while it bounces */
#define OBJ_HATENA_BLOCK_CAP_PARAM 0x12 /* OBJ_MARIO_CAP type 18: slides, then times out */
#define OBJ_HATENA_BLOCK_SHELL_SPEED 0x3320 /* mHorzSpeed of a spawned shell (fx32, about 3.2) */
#define OBJ_HATENA_BLOCK_SPRAY_SPREAD 0x1800 /* SpawnCoinSpray's spread argument, angle units (about 34 degrees) */
#define OBJ_HATENA_BLOCK_STAR_PARAM_FLAG 0x40 /* or-ed into the star's spawnParam */
#define OBJ_HATENA_BLOCK_BOMB_PARAM 4 /* spawnParam of the Bob-omb prize */
#define OBJ_HATENA_BLOCK_BOMB_FUSE_FRAMES 60 /* LightFuse argument of that Bob-omb */
#define OBJ_HATENA_BLOCK_COIN_PARAM 2 /* spawnParam of each sprayed coin */
#define OBJ_HATENA_BLOCK_NO_DIRECTION 0xff /* prevDir before the first coin: matches no direction */
#define OBJ_HATENA_BLOCK_COIN_SPEED_BASE 100 /* sprayed coin speed is its base times (this + a random 0..49) percent */
#define OBJ_HATENA_BLOCK_COIN_SPEED_RANGE 50
#define OBJ_HATENA_BLOCK_PERCENT 100

/* Scale handed to the mesh collider's SetFile: 0x199 / 4096, a little under 0.1. */
#define OBJ_HATENA_BLOCK_CLSN_SCALE 0x199

/* Opacity (0..31) of the drop shadow. */
#define OBJ_HATENA_BLOCK_SHADOW_ALPHA 15

/* dActor_c::mFlags bits, after the bit table in include/dActor_c.h. */
#define MFLAG_OFF_SCREEN 0x8

/* actorID - ACTOR_HATENA_BLOCK: which of the six block actors this is. */
#define BLOCK_KIND_HATENA 0
#define BLOCK_KIND_ITEM 1
#define BLOCK_KIND_VS_ITEM 2
#define BLOCK_KIND_CAP_M 3
#define BLOCK_KIND_CAP_W 4
#define BLOCK_KIND_CAP_L 5

struct CLPS_Block;
struct KCL_File;
struct BCA_File;

/* State entries pair enter/update handlers; prize rows contain four handlers.
 * All dispatches discard results. These native member pointers are eight
 * bytes under the pinned compiler, including the this-adjustment word. */
typedef void (daObjHatenaBlock_c::*PMF)();
struct Entry { PMF pmf[2]; };

/* Actor IDs, as symbols/actor_debug_names.tsv lists them. */
enum {
    ACTOR_HATENA_BLOCK = 20,
    ACTOR_ITEM_BLOCK = 21,
    ACTOR_VS_ITEM_BLOCK = 22,
    ACTOR_CAP_BLOCK_M = 23,
    ACTOR_CAP_BLOCK_W = 24,
    ACTOR_CAP_BLOCK_L = 25,
    ACTOR_STAR = 178,         /* 0xb2 */
    ACTOR_BOMBHEI = 206,      /* 0xce */
    ACTOR_OBJ_MARIO_CAP = 269, /* 0x10d */
    ACTOR_ONEUPKINOKO = 276,  /* 0x114 */
    ACTOR_SCALEUP_KINOKO = 277, /* 0x115 */
    ACTOR_SHELL = 285,        /* 0x11d */
    ACTOR_COIN = 288,         /* 0x120 */
    ACTOR_POWER_UP_ITEM = 306, /* 0x132 */
    ACTOR_SECRET_COIN = 329,  /* 0x149 */
    ACTOR_FEATHER = 345       /* 0x159 */
};

/* SaveData::flags1 (gSaveBlock.file.flags1) bit 31. Its meaning is not named in
   the tree; this class only tests it. While it is CLEAR, an actor 20
   (HATENA_BLOCK) is drawn as the animated model (mAnmModel), Behavior only
   advances that animation (while IDLE) and keeps the collider off, and the mega-player
   trigger (UpdateIdle) does not run for it. */
enum { SAVE_FLAGS1_BIT31 = 0x80000000 };

extern "C" {

extern signed char gCurrentSublevel;
extern int gWaterHeight;
extern unsigned char gGameMode;
extern dCamera_c *gCamera;
extern char gZeroRotation[];

/* The ov002 model-file handles (src/ov002_handles.cpp defines all of them). */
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

/* Free: the block is its second argument (dst, src), so member form would
   swap the register operands. */
}
void GetPrizeSpawnPos(Vector3 *dst, daObjHatenaBlock_c *src);

/* gGameMode is 1 in VS mode: PrepareVsMode stores it. These int-returning
   predicates are what make the ROM materialize 0/1 before testing it. */
static inline int IsVsMode(void) {
    return gGameMode == GAME_MODE_VS;
}

static inline int IsOffScreen(dActor_c *actor) {
    return (actor->mFlags & MFLAG_OFF_SCREEN) != 0;
}

static inline int IsActorID(dActor_c *actor, int id) {
    return actor->actorID == id;
}

/* -------------------------------------------------------------------------- */
/* The six model handles, the animation handle and the collision handle, in
   static-initializer order: the initializer constructs each and registers
   its destructor. InitResources feeds the models to dExtSimpleModel_c::LoadFile, the
   animation to dExtFrameCtrl_c::LoadFile and the collision one to
   dBgW_Kc::LoadFile. */
/* -------------------------------------------------------------------------- */
ModelFile gObjHatenaYBoxModelFile(ASSET_OBJ_HATENA_Y_BOX_BMD);                   /* ITEM/VS BMD */
ModelFile gHatenaBoxModelFile(ASSET_HATENA_BOX_BMD);     /* HATENA_BLOCK BMD */
ModelFile gHatenaKaraboxModelFile(ASSET_HATENA_KARABOX_BMD); /* HATENA anim BMD */
ModelFile gObjCapBoxMModelFile(ASSET_OBJ_CAP_BOX_M_BMD);  /* CAP_BLOCK_M BMD */
ModelFile gObjCapBoxLModelFile(ASSET_OBJ_CAP_BOX_L_BMD);  /* CAP_BLOCK_L BMD */
ModelFile gObjCapBoxWModelFile(ASSET_OBJ_CAP_BOX_W_BMD);  /* CAP_BLOCK_W BMD */
AnimFile gHatenaKaraboxAnimationFile(ASSET_HATENA_KARABOX_BCA);  /* HATENA BCA */
ClsnFile gHatenaBoxCollisionFile(ASSET_HATENA_BOX_KCL);                    /* KCL */

/* The initializer copies native member-pointer constants into the tables
   below. Their complete .data contribution is. */

/* The three PMF tables, in static-initializer order: the mState {enter,
   update} rows, the per-content spawner grid (eight rows of four columns,
   each column pair copied from one record), then the VS rows. */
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

/* Loads the shared files for this block type, then sets the block up.
 *
 *  1. Per actor ID (the switch on actorID - 20): the block's model, plus the
 *     extra shared files that type needs (HATENA_BLOCK also its animated
 *     model and animation; the three CAP_BLOCKs the matching cap file; both
 *     also load gBombheiModelFile, which daBmb_c loads as the Bob-omb
 *     model).
 *  2. Sets the model, a cuboid shadow, state IDLE, terminal velocity
 *     -0x3c000 (-60 units), unit scale, the model and collider matrices, and
 *     the mesh collider (scale 0x199, about 0.1; heading mAngle.y).
 *  3. mHomePosY = mPos.y. mContentType = low byte of param1 (0xff reads as 0);
 *     for CONTENT_STAR, mStarId = param1 bits 8..15 (0xff reads as 0) and the
 *     star is tracked.
 *  4. The VS block (22) forces mContentType to 0 and loads the file at
 *     gFeatherModelFile.
 *  5. For HATENA_BLOCK / ITEM_BLOCK only: load the shared files the chosen
 *     content type needs (1-up, shell, mushroom, the Power Flower models, and the Bob-omb model for CONTENT_POWER_UP_7).
 *     CleanupResources releases the same set. Always returns 1. */
int daObjHatenaBlock_c::InitResources()
{
    void *modelFile = 0;
    switch (actorID - ACTOR_HATENA_BLOCK) {
    case BLOCK_KIND_HATENA:   /* HATENA_BLOCK */
        modelFile = dExtSimpleModel_c::LoadFile(gHatenaBoxModelFile);
        mAnmModel.SetFile(dExtSimpleModel_c::LoadFile(gHatenaKaraboxModelFile), 1, OBJ_HATENA_BLOCK_HATENA_KARABOX_POLYGON_ID);
        mAnmModel.SetAnim(dExtFrameCtrl_c::LoadFile(gHatenaKaraboxAnimationFile), ANIM_LOOP, FX32_ONE, 0);
        dExtSimpleModel_c::LoadFile(gBombheiModelFile);
        break;
    case BLOCK_KIND_ITEM:   /* ITEM_BLOCK */
    case BLOCK_KIND_VS_ITEM:   /* VS_ITEM_BLOCK */
        modelFile = dExtSimpleModel_c::LoadFile(gObjHatenaYBoxModelFile);
        break;
    case BLOCK_KIND_CAP_M:   /* CAP_BLOCK_M */
        modelFile = dExtSimpleModel_c::LoadFile(gObjCapBoxMModelFile);
        dExtSimpleModel_c::LoadFile(gMarioCapModelFile);
        dExtSimpleModel_c::LoadFile(gBombheiModelFile);
        break;
    case BLOCK_KIND_CAP_L:   /* CAP_BLOCK_L */
        modelFile = dExtSimpleModel_c::LoadFile(gObjCapBoxLModelFile);
        dExtSimpleModel_c::LoadFile(gLuigiCapModelFile);
        dExtSimpleModel_c::LoadFile(gBombheiModelFile);
        break;
    case BLOCK_KIND_CAP_W:   /* CAP_BLOCK_W */
        modelFile = dExtSimpleModel_c::LoadFile(gObjCapBoxWModelFile);
        dExtSimpleModel_c::LoadFile(gWarioCapModelFile);
        dExtSimpleModel_c::LoadFile(gBombheiModelFile);
        break;
    }

    mModel.SetFile((BMD_File *)modelFile, 1, -1);
    mShadowModel.InitCuboid();
    ChangeState(STATE_IDLE);
    mTerminalVelocity = -FX32_CONST(60);   /* -60 units */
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

/* Per frame:
 *  1. Run the state's update routine (CallStateUpdate).
 *  2. Unless POPPED: move (UpdatePos), clamp mPos.y up to mHomePosY, rebuild
 *     the model matrix and the shadow / clip volume.
 *  3. Poke two words of the mesh collider (dBgW::SetClipRadius / dBgW::SetClipOffsetY)
 *     with 0x8c000 (140 units) and 0x46000 (70 units).
 *  4. In any state but IDLE keep the collider disabled and return.
 *  5. In IDLE: a HATENA_BLOCK with SAVE_FLAGS1_BIT31 clear just advances its
 *     animation with the collider off. Otherwise, when gGameMode
 *     (CURRENT_GAMEMODE in symbols/verified.tsv) is 1, the collider is
 *     enabled and that is all. Otherwise dBgActor_c::IsClsnInRange is asked
 *     with (0x460000, 0x46000) in level 0x1c, else (0x118000, 0x46000); a
 *     non-zero answer refreshes the collider (UpdateMeshCollider). The
 *     meaning of its two arguments is not recovered here. Always returns 1. */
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
    } else if (gCurrentSublevel == SUBLEVEL_RAINBOW_CRUISE) { /* LEVEL_ID 0x1c */
        if (IsClsnInRange(FX32_CONST(1120), FX32_CONST(70)) != 0) {
            UpdateMeshCollider();
        }
    } else if (IsClsnInRange(FX32_CONST(280), FX32_CONST(70)) != 0) {
        UpdateMeshCollider();
    }
    return 1;
}

/* Draws nothing while POPPED. A HATENA_BLOCK with SAVE_FLAGS1_BIT31 clear
   draws mAnmModel; every other case draws mModel, passing the Vector3 at
   mScale.x. Always returns 1. */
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

/* Switches the collider off, then releases what InitResources loaded, in
   the same three groups: the VS block's gFeatherModelFile file; for
   HATENA_BLOCK / ITEM_BLOCK the per-content files (a CONTENT_STAR block also
   untracks its star); and the per-actor-ID files plus the shared KCL.
   Always returns 1. */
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
    case BLOCK_KIND_HATENA:   /* HATENA_BLOCK */
        gHatenaBoxModelFile.Release();
        gHatenaKaraboxModelFile.Release();
        gHatenaKaraboxAnimationFile.Release();
        gBombheiModelFile.Release();
        break;
    case BLOCK_KIND_ITEM:   /* ITEM_BLOCK */
    case BLOCK_KIND_VS_ITEM:   /* VS_ITEM_BLOCK */
        gObjHatenaYBoxModelFile.Release();
        break;
    case BLOCK_KIND_CAP_M:   /* CAP_BLOCK_M */
        gObjCapBoxMModelFile.Release();
        gMarioCapModelFile.Release();
        gBombheiModelFile.Release();
        break;
    case BLOCK_KIND_CAP_L:   /* CAP_BLOCK_L */
        gObjCapBoxLModelFile.Release();
        gLuigiCapModelFile.Release();
        gBombheiModelFile.Release();
        break;
    case BLOCK_KIND_CAP_W:   /* CAP_BLOCK_W */
        gObjCapBoxWModelFile.Release();
        gWarioCapModelFile.Release();
        gBombheiModelFile.Release();
    }
    gHatenaBoxCollisionFile.Release();
    return 1;
}

/* Rebuilds the model matrix: a Y rotation by mAngle.y, with the translation
   set to (mPos.x, mPos.y + mBounceYOffs, mPos.z) >> 3. A HATENA_BLOCK with
   SAVE_FLAGS1_BIT31 clear then copies the matrix into mAnmModel as well. */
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

/* The drop shadow and the clip volume, both sized by the drop to the floor.
 *
 * mFloorY is refreshed (GetFloorY) unless mFlags bit 8 (dActor_c's
 * off-screen bit) is set and gGameMode is not 1. height = mPos.y - mFloorY,
 * at least 0x1000 (1 unit).
 *   horizontal shadow scale = 0xb4000 (180 units) - height * 0x180 / 0x1000
 *                   (about 0.094 * height), at least 0xa000 (10 units), then
 *                   times mScale.x (an fx32 multiply)
 *   shadow Y scale = height + 0x14000 (20 units)
 *   mClipOffsetY  = -(height + 0x14000) / 2 (signed divide by 2)
 *   mClipRadius   = max(height + 0x214000, 0x200000) / 16 (signed divide)
 * The shadow matrix is a Y rotation by mAngle.y with the translation set to
 * (mPos.x, mPos.y - 0x20000 (32 units), mPos.z) >> 3. The drop-shadow call is
 * (shadow, matrix, scale X = horizontal, scale Y, scale Z = horizontal) with
 * opacity 0xf. */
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

/* Puts the mesh collider where the model is: the model matrix with the
   translation overwritten by (mPos.x, mPos.y + mBounceYOffs, mPos.z) (not
   shifted), and heading mAngle.y. */
void daObjHatenaBlock_c::UpdateMeshCollider() {
    mClsnMat = mModel.mat4x3;
    mClsnMat.t.x = mPos.x;
    mClsnMat.t.y = mPos.y + mBounceYOffs;
    mClsnMat.t.z = mPos.z;
    mMeshCollider.Transform(mClsnMat, mAngle.y);
}

/* Runs the update routine (column 1) of mState's row in the state table. */
void daObjHatenaBlock_c::CallStateUpdate() {
    int j = mState;
    (this->*sHatenaBlockStates[j].pmf[1])();
}

/* Enters state i: stores it in mState, then runs that row's enter routine
   (column 0). */
void daObjHatenaBlock_c::ChangeState(int i) {
    mState = i;
    int j = mState;
    (this->*sHatenaBlockStates[j].pmf[0])();
}

/* STATE_IDLE enter routine: no bounce offset, unit scale, vertical
   acceleration -0x8000 (-8 units). */
void daObjHatenaBlock_c::EnterIdle() {
    mBounceYOffs = 0;
    mScale.x = FX32_ONE;
    mScale.y = FX32_ONE;
    mScale.z = FX32_ONE;
    mVertAccel = -FX32_CONST(8);
}

/* STATE_IDLE update routine. Returns without effect for a HATENA_BLOCK while
   SAVE_FLAGS1_BIT31 is clear. Otherwise, when the closest player is mega
   (daPly_c::mIsMega), less than 0xc8000 (200 units) away horizontally and
   below the block (mPos.y is greater than the player's), treats it as a hit
   by a mega character: virtual OnHitByMegaChar. */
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

/* STATE_BOUNCING enter routine: an Earthquake at the block's position
   (argument 0x5dc000, 1500 units), then the bounce begins: mBounceAng =
   0x4000 (a quarter turn) and mBounceTimer = 7 frames. */
void daObjHatenaBlock_c::EnterBouncing() {
    Vector3 pos = mPos;
    Earthquake(pos, FX32_CONST(1500));
    mBounceAng = DEG(90);
    mBounceTimer = OBJ_HATENA_BLOCK_ENTER_BOUNCING_BOUNCE_TIMER_FRAMES;
}

/* STATE_BOUNCING update routine.
 *
 * pos = the block's position, 50 units up (GetPrizeSpawnPos).
 *
 * While mBounceTimer is still counting down (DecIfAbove0_Short returns the
 * new value; non-zero means it has not reached 0), squash and stretch, with
 * s = sin(mBounceAng) as fx16 from FX_SinCosTable_ (0x1000 = 1.0):
 *   mScale.y      = (1 + s) * 0x999/0x1000 + 0x666/0x1000
 *                 = 0.4 + 0.6 * (1 + s)
 *   mScale.x, .z  = (1 - s) + 1.0
 *   mBounceYOffs  = (1 - s) * 13 (units)
 * then mBounceAng += 0x1000 (1/16 turn). The first frame starts at 0x4000
 * (s = 1: scale Y 1.6, X and Z 1.0, no offset).
 *
 * On the first update where the countdown returns 0 (the seventh after the
 * bounce begins, since mBounceTimer starts at 7) the block pops:
 *  - a SECRET_COIN that registered itself in mHeldActor gets
 *    daSCoin_c::Collect; mHeldActor is cleared;
 *  - sound 0 through Sound::PlayBank3 at the camera-space position, and
 *    particles 0xb and 0xd at pos, plus one that depends on the block (0xc
 *    for HATENA_BLOCK, 0x10 for ITEM / VS, 9 for the caps; IDs unnamed here);
 *  - the prize, per actor ID:
 *      ITEM_BLOCK     row mContentType of sHatenaBlockPrizeSpawners, column 0
 *      VS_ITEM_BLOCK  row mContentType of sHatenaBlockVsPrizeSpawners, column
 *                     mHitterParam clamped to 0..3
 *      HATENA_BLOCK   the same row/column of sHatenaBlockPrizeSpawners, unless
 *                     SaveData::HasPlayerLostCap() is non-zero and LEVEL_ID
 *                     is not 0x1f; then it spawns a BOMBHEI
 *                     (SpawnPrizeBobOmb) instead
 *      CAP_BLOCK_M/L/W  an OBJ_MARIO_CAP (SpawnPrizeMarioCap) for character
 *                     0 / 1 / 2 when HasPlayerLostCap() is 0; otherwise a
 *                     BOMBHEI
 *  - enters STATE_POPPED.
 * The `ch >= 4` tests below cannot fire: ch was clamped to 3 above. */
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
    case BLOCK_KIND_ITEM: case BLOCK_KIND_VS_ITEM:   /* ITEM_BLOCK, VS_ITEM_BLOCK */
        Particle::System::NewSimple(kPtclItemBlockBreak, pos.x, pos.y, pos.z);
        break;
    case BLOCK_KIND_HATENA:           /* HATENA_BLOCK */
        Particle::System::NewSimple(kPtclHatenaBlockBreak, pos.x, pos.y, pos.z);
        break;
    case BLOCK_KIND_CAP_M: case BLOCK_KIND_CAP_W: case BLOCK_KIND_CAP_L:   /* CAP_BLOCK_M, W, L */
        Particle::System::NewSimple(kPtclCapBlockBreak, pos.x, pos.y, pos.z);
        break;
    }
    ch = mHitterParam;
    if (ch < 0) ch = 0; else if (ch > OBJ_HATENA_BLOCK_NUM_PRIZE_KINDS - 1) ch = OBJ_HATENA_BLOCK_NUM_PRIZE_KINDS - 1;
    typ = actorID;
    switch (typ - ACTOR_HATENA_BLOCK) {
    case BLOCK_KIND_ITEM: {   /* ITEM_BLOCK */
        PMF (*tbl)[OBJ_HATENA_BLOCK_NUM_PRIZE_KINDS] = sHatenaBlockPrizeSpawners;
        u8 content = mContentType;
        (this->*tbl[content][0])();
        break;
    }
    case BLOCK_KIND_VS_ITEM: {   /* VS_ITEM_BLOCK */
        PMF (*tbl)[OBJ_HATENA_BLOCK_NUM_PRIZE_KINDS] = sHatenaBlockVsPrizeSpawners;
        u8 content = mContentType;
        if (ch >= OBJ_HATENA_BLOCK_NUM_PRIZE_KINDS) ch = 0;
        (this->*tbl[content][ch])();
        break;
    }
    case BLOCK_KIND_HATENA:     /* HATENA_BLOCK */
        if (SaveData::HasPlayerLostCap() == 0 || gCurrentSublevel == SUBLEVEL_HABATAKE) {
            PMF (*tbl)[OBJ_HATENA_BLOCK_NUM_PRIZE_KINDS] = sHatenaBlockPrizeSpawners;
            u8 content = mContentType;
            if (ch >= OBJ_HATENA_BLOCK_NUM_PRIZE_KINDS) ch = 0;
            (this->*tbl[content][ch])();
        } else {
            SpawnPrizeBobOmb();
        }
        break;
    case BLOCK_KIND_CAP_M:     /* CAP_BLOCK_M: character 0 */
        if (SaveData::HasPlayerLostCap() == 0)
            SpawnPrizeMarioCap(0, OBJ_HATENA_BLOCK_CAP_PARAM);
        else
            SpawnPrizeBobOmb();
        break;
    case BLOCK_KIND_CAP_L:     /* CAP_BLOCK_L: character 1 */
        if (SaveData::HasPlayerLostCap() == 0)
            SpawnPrizeMarioCap(1, OBJ_HATENA_BLOCK_CAP_PARAM);
        else
            SpawnPrizeBobOmb();
        break;
    case BLOCK_KIND_CAP_W:     /* CAP_BLOCK_W: character 2 */
        if (SaveData::HasPlayerLostCap() == 0)
            SpawnPrizeMarioCap(2 /* Wario */, OBJ_HATENA_BLOCK_CAP_PARAM);
        else
            SpawnPrizeBobOmb();
        break;
    }
    ChangeState(STATE_POPPED);
}

/* STATE_POPPED enter routine: mBounceTimer = 0x12c (300 frames) and vertical
   acceleration -0x8000 (-8 units). */
void daObjHatenaBlock_c::EnterPopped() {
    mBounceTimer = OBJ_HATENA_BLOCK_ENTER_POPPED_BOUNCE_TIMER_FRAMES;
    mVertAccel = -FX32_CONST(8);
}

/* STATE_POPPED update routine. Counts mBounceTimer down; once it reads 0 and
   the closest player is 0x64000 (100 units) away or less, returns
   without changing state; farther than that, the block re-enters STATE_IDLE.
   The state dispatcher does not consume a return value. */
void daObjHatenaBlock_c::UpdatePopped() {
    int r = DecIfAbove0_Short(&mBounceTimer);
    if (r != 0)
        return;
    r = DistToCPlayer();
    if (r <= FX32_CONST(100))
        return;
    ChangeState(STATE_IDLE);
}

/* Ground-pounded: ignored while BOUNCING or when IsHitBlocked says
   the block cannot be hit; otherwise records the pounder's param1 and starts
   the bounce. */
void daObjHatenaBlock_c::OnGroundPounded(dActor_c &other)
{
    if (mState == STATE_BOUNCING) return;
    int r = IsHitBlocked();
    if (r != 0) return;
    mHitterParam = other.param1;
    ChangeState(STATE_BOUNCING);
}

/* Attacked: the same accept test and bounce start as OnGroundPounded (declared
   int, but with no return statement on any path, like OnHitFromUnderneath). */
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

/* Kicked: the same accept test and bounce start as OnGroundPounded. */
void daObjHatenaBlock_c::OnKicked(dActor_c &other)
{
    if (mState == STATE_BOUNCING) return;
    int r = IsHitBlocked();
    if (r != 0) return;
    mHitterParam = other.param1;
    ChangeState(STATE_BOUNCING);
}

/* Hit by a mega player: the same accept test as OnGroundPounded; when
   accepted, counts the hit (daPly_c::IncMegaKillCount), records the player's
   param1 and starts the bounce. */
void daObjHatenaBlock_c::OnHitByMegaChar(daPly_c &player) {
    if (mState == STATE_BOUNCING) return;
    if (IsHitBlocked() != 0)
        return;
    player.IncMegaKillCount();
    mHitterParam = player.param1;
    ChangeState(STATE_BOUNCING);
}

/* Hit from underneath: unless already BOUNCING, first sets mVertAccel to
   -0x8000 (-8 units) and mSpeed.y to 0x1e000 (30 units), whether or not
   the hit is then accepted; the accept test and bounce start are the same as
   OnGroundPounded's. */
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

/* dst = the block's position with Y raised by 0x32000 (50 units): the point
   the prizes spawn at. */
void GetPrizeSpawnPos(Vector3 *dst, daObjHatenaBlock_c *src) {
    int z = src->mPos.z;
    int liftedY = src->mPos.y + FX32_CONST(50);
    dst->x = src->mPos.x;
    dst->y = liftedY;
    dst->z = z;
}

/* Floor height under the block: a ground raycast (dBgCh_Gnd) from 0x28000 (40
   units) above the block, with probe height 0x3e8000 (1000 units). Returns
   the hit height, or mPos.y when nothing is hit. */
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

/* Cap prize: spawns an OBJ_MARIO_CAP at the prize point with param1 =
   p2 | (p1 << 8) (cap type 0x12 for character p1) and no rotation. If it
   spawned, the cap gets heading (RandomIntInternal() + camera mAngle.y +
   0x8000, truncated to 16 bits) in its mPrevAngle.y, speed 0x3320 (about 3.2
   units) in mHorzSpeed, and a velocity vector (0, 0x11000, 0) in
   mSpeed.x / mSpeed.y / mSpeed.z (0x11000 = 17 units up). */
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

/* CONTENT_COINS prize: count = param1 bits 8..15 (0xff reads as 1); sprays
   that many coins from the prize point (SpawnCoinSpray, speed 0x1800 =
   1.5 units, base angle 0), then KillAndTrackInDeathTable. */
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

/* CONTENT_STAR prize: spawns a STAR at the prize point with param mStarId |
   0x40 (the 0x40 bit is not interpreted here), then MarkForDestruction. */
void daObjHatenaBlock_c::SpawnPrizeStar() {
    Vector3 pos;
    GetPrizeSpawnPos(&pos, this);
    dActor_c::Spawn(ACTOR_STAR, mStarId | OBJ_HATENA_BLOCK_STAR_PARAM_FLAG, pos, 0, mAreaId, -1);
    MarkForDestruction();
}

/* CONTENT_ONEUP prize: spawns a ONEUPKINOKO at the prize point, then
   KillAndTrackInDeathTable. */
void daObjHatenaBlock_c::SpawnPrize1Up() {
    struct Vector3 pos;
    GetPrizeSpawnPos(&pos, this);
    dActor_c::Spawn(ACTOR_ONEUPKINOKO, 0, pos, 0, mAreaId, -1);
    KillAndTrackInDeathTable();
}

/* CONTENT_SCALEUP_KINOKO prize: spawns a SCALEUP_KINOKO at the prize point.
   Does not kill the block. */
void daObjHatenaBlock_c::SpawnPrizeScaleUpKinoko() {
    Vector3 v;
    GetPrizeSpawnPos(&v, this);
    signed char cc = mAreaId;
    dActor_c::Spawn(ACTOR_SCALEUP_KINOKO, 0, v, (const Vector3_16*)0, cc, -1);
}

/* CONTENT_SHELL prize: spawns a SHELL at the prize point and, if it spawned,
   sets the new shell's mDespawnTimer to 0xb4 (180). */
void daObjHatenaBlock_c::SpawnPrizeShell() {
    Vector3 v;
    GetPrizeSpawnPos(&v, this);
    void *a = dActor_c::Spawn(ACTOR_SHELL, 0, v, 0, mAreaId, -1);
    if (a)
        ((daShl_c *)a)->mDespawnTimer = OBJ_HATENA_BLOCK_SPAWN_PRIZE_SHELL_DESPAWN_TIMER_FRAMES;
}

/* FEATHER prize: spawns a FEATHER at the prize point with rotation taken
   from the three u16 words at gZeroRotation, except Y: the block's own
   mAngle.y when gGameMode (CURRENT_GAMEMODE) is 1, else the camera's
   mAngle.y + 0x4000. */
void daObjHatenaBlock_c::SpawnPrizeFeather() {
    struct Vector3 pos;
    struct Vector3_16 rot;
    GetPrizeSpawnPos(&pos, this);
    /* Raw: as Vector3_16 the three loads become ldrsh where the ROM has ldrh
       (copy and field-wise both, measured 2026-11-14). */
    rot.x = *(u16 *)(gZeroRotation);
    rot.y = *(u16 *)(gZeroRotation + 2); /* byte offset 2 */
    rot.z = *(u16 *)(gZeroRotation + 4); /* byte offset 4 */
    if (IsVsMode()) {
        rot.y = mAngle.y;
    } else {
        rot.y = gCamera->mAngleY + DEG(90);
    }
    dActor_c::Spawn(ACTOR_FEATHER, 0, pos, &rot, mAreaId, -1);
}

/* POWER_UP_ITEM prize: spawns a POWER_UP_ITEM (param 0) at the prize point. */
void daObjHatenaBlock_c::SpawnPrizePowerUpItem() {
    Vector3 v;
    GetPrizeSpawnPos(&v, this);
    dActor_c::Spawn(ACTOR_POWER_UP_ITEM, 0u, v, 0, mAreaId, -1);
}

/* Bob-omb prize: spawns a BOMBHEI (param 4) at the prize point; if it
   spawned, ChaseClosestPlayer (daBmb_c: stores ClosestPlayer as its chase
   target) and LightFuse(0x3c) (daBmb_c.h: only shortens the
   fuse). Callers discard the result of that helper. */
void daObjHatenaBlock_c::SpawnPrizeBobOmb() {
    Vector3 v;
    GetPrizeSpawnPos(&v, this);
    daBmb_c *a = (daBmb_c *)dActor_c::Spawn(ACTOR_BOMBHEI, OBJ_HATENA_BLOCK_BOMB_PARAM, v, 0, mAreaId, -1);
    if (a == 0)
        return;
    a->ChaseClosestPlayer();
    a->LightFuse(OBJ_HATENA_BLOCK_BOMB_FUSE_FRAMES);
}

/* Spawns n COINs (param 2) at *pos. Each coin gets a heading baseAngle + dir
   in its mPrevAngle.y, where dir is a 5-bit signed value times 0x800 (-0x8000
   .. 0x7800, a full turn is 0x10000) drawn from RandomIntInternal, re-drawn
   while it equals the previous coin's dir. The speed (initially the caller's
   `speed`) is scaled by (random % 50 + 100) / 100 for each coin, and the
   scaled value carries over to the next coin. */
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

/* Whether the block cannot be hit right now: returns 1 in level 0x15 when
   mHomePosY - 0x32000 (50 units) is at or below gWaterHeight
   (WATER_HEIGHT in symbols/verified.tsv); in any other level except 0x21 (0
   there) when the closest player's mIsUnderwater is non-zero; otherwise 0.
   The levels are LEVEL_ID values (gCurrentSublevel); 0x15 is Wet-Dry World per
   dActor_c::GetWaterHeightWDW, the tree does not name 0x21. */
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
