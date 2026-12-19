//cpp
/* ov006/dScMgJump_c -- all 18 of the class's functions.
 *
 * Functions run in REVERSE of ROM order (highest address first); do not
 * reorder. The destructor is inline in the header, which makes
 * InitResources the key function that emits the vtable.
 *
 * leftovers:
 * - mLevel (dScMgBase_c) and mDrawSubScreen (dScMgD3DBase_c) are read here
 *   as the `mLevel % 5` egg check and the Render flag test.
 * - gMgScene is the live dScMgBase_c (its mHudScore and mBestHudScore are
 *   read by name).
 * - the func_ov006_020c and func_ov004 externs are other TUs' workers; they
 *   keep address names until their owners name them.
 */

#include "dScMgJump_c.h"

#define JUMP_FIRST_RANDOM_LEVEL 0xf /* from this level the layout is picked at random (never the same twice) */
#define JUMP_NUM_RANDOM_LAYOUTS 10
#define JUMP_LEVEL_FIFTH_HEYHO  20 /* levels from which the 5th and 6th Heyho join (the 4th joins at 15) */
#define JUMP_LEVEL_SIXTH_HEYHO  25
#define JUMP_BONUS_PERIOD       5
#define JUMP_MAX_LIVES          3
#define JUMP_MAX_HEYHOS         6
#define JUMP_RESTORE_FRAMES     60
#define JUMP_OBJ_PLTT_BYTES     0x80
#define JUMP_TOP_SCREEN_Y_OFFSET 0x10
#define JUMP_INTRO_FRAMES       120
#define JUMP_LEVEL_BANNER_FRAME 0x77 /* mStateTimer value at which the level banner is shown */
#define JUMP_BANNER_X           0x80
#define JUMP_BANNER_Y           0x60
#define JUMP_END_FRAMES         32
#define JUMP_TALLY_X            0xe0
#define JUMP_TALLY_Y            0x14
#define JUMP_LIFE_X             0x6e /* x of the first life icon, then JUMP_LIFE_STEP apart */
#define JUMP_LIFE_Y             12
#define JUMP_LIFE_STEP          0x12
#include "nitro/hw/registers.h"
#include "nitro/gx/g3imm_light.h"
#include "decl_common.h"
#include "SharedFilePtr.h"
#include "types.h"
#include "Sound.h"
#include "math/Approach.h"
#include "nitro/gx/g3x.h"
#include "nitro/fx/fx_cp.h"
#include "math/CalcLib.h"
#include "SpawnInfo.h"
#include "mg_banner_ids.h"
#include "mg_limits.h"

/* File ids of the models, animations and texture sequences loaded below. */
#define ASSET_JUMP_BACK01_BMD 0x0203
#define ASSET_JUMP_BACK02_BMD 0x0204

/* Asset ids loaded by id, with the names the other loaders of the same file give them. */
#define ASSET_D_2D_MG_JUMP_NCL_BIN 0x00d1


dScMgJump_c *dScMgJump_c_classInit();

/* Each `mState = &dScMgJump_c::State_*` below emits an eight-byte {fn, 0}
 * member-pointer constant into .data; the cartridge keeps them in one run
 * with this profile among them. */
BaseSpawnInfo<dScMgJump_c> g_profile_MG_JUMP = {
    dScMgJump_c_classInit,
    0x174,
    0x174,
};

/* Whole-matrix copies go through this so they stay one block move. */
#include "LevelRng.h"
#include "nitro/gx/gx_load.h"
#include "nitro/gx/gx_bgcnt.h"
#include "math/MtxStack.h"
#include "sound_data.h"
extern const s16 FX_SinCosTable_[];

/* The 0x30-byte runtime material ModelComponents::materials points at
   (ModelComponents.cpp's MaterialState; dExtModel_c.h types the pointer as
   the file's BMD_Material, whose layout it does not share). Render scrolls
   the first material's texture T offset. */
struct MaterialState {
    u32 textureId;     /* 0x00 */
    u32 paletteId;     /* 0x04 */
    fx32 texScaleS;    /* 0x08 */
    fx32 texScaleT;    /* 0x0c */
    u16 texRotation;   /* 0x10 */
    u16 pad_12;        /* 0x12 */
    fx32 texTransS;    /* 0x14 */
    fx32 texTransT;    /* 0x18 */
    u32 texImageParam; /* 0x1c */
    u32 texPlttBase;   /* 0x20 */
    u32 polygonAttr;   /* 0x24 */
    u32 difAmb;        /* 0x28 */
    u32 speEmi;        /* 0x2c */
};
typedef char MaterialState_size_must_be_0x30[sizeof(MaterialState) == 0x30 ? 1 : -1];

/* The two model file handles InitResources swaps between through
 * sJumpBackFile. */
extern ModelFile gJumpBack02ModelFile;
extern ModelFile gJumpBack01ModelFile;
extern SharedFilePtr *sJumpBackFile;

/* Everything below that decl_common.h does not declare. Keep it above the
 * first function: tools/tiers.py charges text between two functions to the
 * earlier one. */
extern "C" {
void Mg_CommitRecords(void);
void Mg_DrawScoreTally(void *a, int b, int c, int d);
int GetGameLanguage(void);
struct OamAttr;
struct Matrix2x2;
void DrawOamSprite(OamAttr *attr, int x, int y, Matrix2x2 *mtx);
void RenderOamMainScreen(OamAttr *a0, int a1, int a2, int a3, int a4);
void FreeGfxSlotsById(int arg);
void *LoadFile(int handle);
void DecompressLZ16(void *src, void *dst);

int Jump3D_InitPool(void *base, int count);

int sJumpLastPick = -1;
VecFx32 sJumpRenderScale = {0x2800, 0x2800, 0x1000};
extern u8 gMainScreenLayers;
extern int sJump3DMarioCount;
extern int sHeyhoUnsettledCount;
extern int sJump3DRisenOutCount;

/* Per-language NCG handles, in GetGameLanguage order. */
int sJumpNcgByLanguage[5] = {208, 210, 205, 206, 207};
extern OamAttr *sMgTextSpritesEnglish[];
extern OamAttr *sMgTextSpritesSpanish[];
extern OamAttr *sMgTextSpritesFrench[];
extern OamAttr *sMgTextSpritesGerman[];
extern OamAttr *sMgTextSpritesItalian[];
OamAttr **sJumpTextSpritesByLanguage[] = {sMgTextSpritesEnglish, sMgTextSpritesSpanish,
                                          sMgTextSpritesFrench, sMgTextSpritesGerman,
                                          sMgTextSpritesItalian};
}
void Heyho_ReactAll(void);
void Heyho_SeparateAll(void);
void Jump3D_UpdateAll(void);
void Jump3D_SetLowGravity(void);
void Jump3D_StopGravity(void);
void Jump3D_StartRoundLayout(void);
int Jump3D_AllIdle(void);
int Heyho_AllIdle(void);
int Heyho_InitPool(Heyho *ptr, int n);
void Jump3D_EnableInput(void);

dScMgJump_c *dScMgJump_c_classInit(void) {
    return new dScMgJump_c;
}

/* Slot 18. 0 is an eat (one more egg, capped like the HUD score), 0x12 a
 * miss that clears the count and the shared scene's copy of it; anything
 * else just publishes the count. From the fifteenth egg on the next egg is
 * drawn at random, redrawn while it repeats the previous draw.
 *
 * The draw is written `if (mLevel < 15) idx = mLevel; else { redraw }`
 * rather than `idx = mLevel; if (idx >= 15) { redraw }`. The two are the
 * same code to a reader, but only the first reproduces the ROM: with the
 * guard directly ahead of the loop mwccarm hoists the seed address, the
 * previous-draw address and the 10 into r6-r8 and the function comes out a
 * word short. The if-converted then-arm sits between the guard and the loop
 * header, which keeps the three in the loop body, as the cartridge has them. */
void dScMgJump_c::StartRound(int arg)
{
    u32 idx;

    if (arg == MG_STATE_ROUND_CLEAR) {
        mLevel = mLevel + 1;
        if (mLevel > FX32_CONST(2.4409179688)) mLevel = FX32_CONST(2.4409179688);
    } else if (arg == MG_STATE_GAME_OVER) {
        mLevel = 0;
        if (mLevel > FX32_CONST(2.4409179688)) mLevel = FX32_CONST(2.4409179688);
        if (gMgScene != 0)
            gMgScene->mHudScore = 0;
        Mg_SubmitScore(mHudScore);
    } else {
        u32 count = mLevel;
        if (gMgScene != 0)
            gMgScene->mHudScore = count;
    }

    if (mLevel != 0)
        Jump3D_DisableInput();
    else
        Jump3D_EnableInput();

    if (mLevel < JUMP_FIRST_RANDOM_LEVEL) {
        idx = mLevel;
    } else {
        do {
            idx = RAND_FX_SCALE(JUMP_NUM_RANDOM_LAYOUTS);
        } while (idx == sJumpLastPick);
        sJumpLastPick = idx;
    }

    Jump3D_Arrange(mLevel, idx);

    if (mLevel < JUMP_FIRST_RANDOM_LEVEL)
        sHeyhoCount = 3; /* levels below JUMP_FIRST_RANDOM_LEVEL: the starting three Heyhos */
    else if (mLevel < JUMP_LEVEL_FIFTH_HEYHO)
        sHeyhoCount = 4; /* the fourth Heyho joins at level 15 */
    else if (mLevel < JUMP_LEVEL_SIXTH_HEYHO)
        sHeyhoCount = 5; /* the fifth joins at JUMP_LEVEL_FIFTH_HEYHO */
    else
        sHeyhoCount = JUMP_MAX_HEYHOS;

    Heyho_SpawnAll((void *)mLevel, idx);
    BeginIntro();
}

/* Slot 19. mStateTimer is the same countdown the state functions below use. */
int dScMgJump_c::CanEndState(int sel)
{
    if (sel == MG_STATE_ROUND_CLEAR) {
        if (mLevel % JUMP_BONUS_PERIOD == JUMP_BONUS_PERIOD - 1) { /* every fifth level restores a lost Mario */
            if (ApproachLinear2(mStateTimer, 0, 1) != 0) {
                if (sJump3DMariosLeft < JUMP_MAX_LIVES) {
                    Jump3D_RestoreCount();
                    Sound_PlayBank2_2D(NCS_SE_SYS_CORRECT_CHIME);
                    mStateTimer = JUMP_RESTORE_FRAMES;
                    return 0;
                }
            } else {
                return 0;
            }
        }
    }
    Puff_ClearAll(0, 0);
    return 1;
}

/* Slot 0, and the key function (see the banner). */
s32 dScMgJump_c::InitResources()
{
    s32 idx;
    void *buf1, *buf2;
    s32 fov;
    void *modelFile;
    int r;

    idx = GetGameLanguage();
    buf1 = LoadFile(sJumpNcgByLanguage[idx]);
    buf2 = LoadFile(ASSET_D_2D_MG_JUMP_NCL_BIN);
    DecompressLZ16(buf1, G2_GetOBJCharPtr());
    GX_LoadOBJPltt(buf2, 0, JUMP_OBJ_PLTT_BYTES);
    Deallocate(buf1);
    Deallocate(buf2);

    gMainScreenLayers = DISPLAY_LAYER_BG0 | DISPLAY_LAYER_OBJ;
    G3X_SetFog(false, 0, 2, 0x1000); /* fog off; slope 2, offset 0x1000 kept for when it is enabled */
    InitialiseVramGlobals();
    G2_SetBG0Priority(1);
    fov = FX_Div(FX32_CONST(192), FX_SinCosTable_[256 * 2]); /* sine of 22.5 deg: entry 256 of the 4096-entry table, two fx32 per entry */

    this->mCameras[0].mLookAt.x = 0;
    this->mCameras[0].mLookAt.y = -FX32_CONST(100);
    this->mCameras[0].mLookAt.z = 0;
    this->mCameras[0].mPos.x = 0;
    this->mCameras[0].mPos.y = 0;
    this->mCameras[0].mPos.z = fov;
    this->mCameras[0].mFovAngle = DEG(11.25);
    Camera_UpdateMatrices(&mCameras[0]);

    this->mCameras[1].mLookAt.x = 0;
    this->mCameras[1].mLookAt.y = FX32_CONST(130);
    this->mCameras[1].mLookAt.z = 0;
    this->mCameras[1].mPos.x = 0;
    this->mCameras[1].mPos.y = 0;
    this->mCameras[1].mPos.z = fov;
    this->mCameras[1].mFovAngle = DEG(11.25);
    Camera_UpdateMatrices(&mCameras[1]);

    if (Heyho_InitPool(mHeyhos, JUMP_MAX_HEYHOS) == 0)
        return 0;
    if (Jump3D_InitPool(mPlayers, JUMP_MAX_LIVES) == 0)
        return 0;

    if (param1 & 1) {
        sJumpBackFile = &gJumpBack02ModelFile;
    } else {
        sJumpBackFile = &gJumpBack01ModelFile;
    }
    modelFile = dExtSimpleModel_c::LoadFile(*sJumpBackFile);
    r = mModel.SetFile((BMD_File *)modelFile, 1, -1);
    if (r == 0) {
        Matrix4x3_FromTranslation(&gScratchMtx, 0, 0, 0);
        mModel.mat4x3 = gScratchMtx;
        return 0;
    }
    Mg_SetTopScreenYOffset(JUMP_TOP_SCREEN_Y_OFFSET);
    StartRound(-1);
    return 1;
}

/* The state functions below are unnamed in the ROM. mState is the current
 * state (see Behavior), mAccum gains mAccumStep >> 12 each tick and
 * mStateTimer counts down to the change.
 *
 * This one arms the countdown; its only caller is StartRound. */
void dScMgJump_c::BeginIntro()
{
    mStateTimer = JUMP_INTRO_FRAMES;
    mAccum = 0;
    mAccumStep = DEG(90);
    mState = &dScMgJump_c::State_Intro;
}

/* Counts down mStateTimer, then shows the prompt and moves to the next state.
 * The legacy file's `#pragma optimize_for_size on` is not needed here and
 * would leak into every function in this file if carried. */
void dScMgJump_c::State_Intro()
{
    int left;
    mStateTimer--;
    left = mStateTimer;
    if (left == 0) {
        FreeGfxSlotsById(MG_BANNER_NONE);
        if (mPromptBlinkCount == 0) {
            mPromptEnabled = 1;
            mPromptBlinkCount = 1;
            mPromptBlinkTimer = 0;
        }
        Jump3D_StartRoundLayout();
        BeginPlay();
    } else if (left == JUMP_LEVEL_BANNER_FRAME) {
        Mg_ShowBanner(MG_BANNER_LEVEL, JUMP_BANNER_X, JUMP_BANNER_Y, 1, -1, MG_BANNER_STYLE_AUTO);
    }
    Heyho_SeparateAll();
}

void dScMgJump_c::BeginPlay()
{
    mState = &dScMgJump_c::State_Play;
}

void dScMgJump_c::State_Play()
{
    mAccum += mAccumStep >> 12;
    if (mAccum > FX32_CONST(1.0)) {
        mAccum -= FX32_CONST(1.0);
    }
    Heyho_SeparateAll();
    Jump3D_UpdateAll();
    if (sJump3DMariosLeft == 0) {
        BeginEnd();
        return;
    }
    if (sHeyhoUnsettledCount != 0)
        return;
    BeginFinal();
}

void dScMgJump_c::BeginEnd()
{
    mStateTimer = JUMP_END_FRAMES;
    mState = &dScMgJump_c::State_End;
}

void dScMgJump_c::State_End() {
    mAccum += mAccumStep >> 12;
    if (mAccum > FX32_CONST(1.0)) {
        mAccum -= FX32_CONST(1.0);
    }
    Heyho_SeparateAll();
    Jump3D_UpdateAll();
    if (ApproachLinear2(mStateTimer, 0, 1) == 0) {
        return;
    }
    Jump3D_SetLowGravity();
    Heyho_ReactAll();
    mState = &dScMgJump_c::State_Result;
}

void dScMgJump_c::State_Result()
{
    int ready = Jump3D_AllIdle();
    if (ready) {
        ready = Heyho_AllIdle();
        if (ready) {
            Mg_SetSharedState(MG_STATE_GAME_OVER);
            mPromptEnabled = 0;
            mStateTimer = 0;
            mState = &dScMgJump_c::State_Idle;
        }
    }
    Heyho_SeparateAll();
    Jump3D_UpdateAll();
}

void dScMgJump_c::BeginFinal()
{
    Jump3D_StopGravity();
    mState = &dScMgJump_c::State_Final;
}

static inline int AllMariosRisenOut() {
    return sJump3DRisenOutCount == sJump3DMarioCount;
}

/* Its writes to 0x5004 and 0x5014 are what bound dScMgD3DBase_c's size
 * from above. `shared` is the ov004 scene data; its type is not recovered. */
void dScMgJump_c::State_Final()
{
  mAccum += mAccumStep >> 12;
  mAccumStep += DEG(8.4375) /* the spin accelerates by this angle each frame */;
  Jump3D_UpdateAll();
  if (!AllMariosRisenOut())
      return;
  dScMgBase_c *shared = gMgScene;
  if(shared != 0){
    if(shared->mHudScore < MG_COUNTER_MAX){
      shared->mHudScore += 1;
    }
    if(shared->mHudScore > shared->mBestHudScore){
      shared->mBestHudScore = shared->mHudScore;
    }
  }
  Mg_SubmitScore(mHudScore);
  Mg_SetSharedState(MG_STATE_ROUND_CLEAR);
  mPromptEnabled = 0;
  mStateTimer = 0;
  mState = &dScMgJump_c::State_Idle;
}

/* An empty state. */
void dScMgJump_c::State_Idle()
{
}

/* Slot 6: run the current state. */
s32 dScMgJump_c::Behavior()
{
    (this->*mState)();
    return 1;
}

/* Slot 9. Draws the instruction rows while mDrawSubScreen == 1, then sets
 * lights 0 and 1 (white, both tilted by -0x2000 about x) and renders the
 * model. The row
 * sprites and the ov006 draw helpers are unnamed in symbols.txt. */
s32 dScMgJump_c::Render()
{

    if (mDrawSubScreen == 1) {
        int count;
        int y;
        int i;

        DrawScoreTally(JUMP_TALLY_X, JUMP_TALLY_Y, 1);

        count = sJump3DMariosLeft;
        y = JUMP_LIFE_X;
        for (i = 0; i < JUMP_MAX_LIVES; i++) {
            if (i >= count) {
                int idx = GetGameLanguage();
                DrawOamSprite(sJumpTextSpritesByLanguage[idx][1], y, JUMP_LIFE_Y, 0);
            } else {
                RenderOamMainScreen(sJumpLifeIconSprite, y, JUMP_LIFE_Y, -1, -1);
            }
            y += JUMP_LIFE_STEP;
        }
    }

    {
        Vector3 m;
        m.x = 0;
        m.y = 0;
        m.z = -FX32_CONST(0.998);
        Vec3_RotateX(&m, -DEG(45));
        G3_LightVector(GX_LIGHTID_0, m.x, m.y, m.z);
        G3_LightColor(GX_LIGHTID_0, GX_RGB(31, 31, 31));
        G3_LightColor(GX_LIGHTID_1, GX_RGB(31, 31, 31));
        Matrix4x3_FromTranslation(&gScratchMtx, 0, -FX32_CONST(239), 0);
    }
    {
        Vector3 m;
        m.x = 0;
        m.y = 0;
        m.z = -FX32_CONST(0.998);
        Vec3_RotateX(&m, -DEG(45));
        G3_LightVector(GX_LIGHTID_1, m.x, m.y, m.z);
    }

    mModel.mat4x3 = gScratchMtx;

    {
        /* The ROM copy-initializes the scale with one ldm/stm block move,
           which only a POD VecFx32 gives. */
        VecFx32 t = sJumpRenderScale;
        ModelComponents *obj;
        MaterialState *mat;


        obj = &mModel.data;
        mat = (MaterialState *)obj->materials;
        obj->SetMaterialTexCoordGen(1, 0);
        mat->texTransT = mAccum;

        mModel.Render(&t);
    }

    Jump3D_DrawAll();
    Heyho_DrawAll();

    return 1;
}

/* Slot 3. Releases the model file; `this` is never read. */
s32 dScMgJump_c::CleanupResources()
{
    sJumpBackFile->Release();
    sJumpBackFile = 0;
    Mg_CommitRecords();
    return 1;
}

/* The destructor is defined inline in
 * dScMgJump_c.h; defining it here would emit D0 before D1 and break the
 * ROM order. */

ModelFile gJumpBack01ModelFile(ASSET_JUMP_BACK01_BMD);
ModelFile gJumpBack02ModelFile(ASSET_JUMP_BACK02_BMD);

/* Sixteen HanaPopup records, then sJumpBackFile. sJump2Popups heads the next gap. */
unsigned char sHanaPopups[0x144];
int sJump2Popups[5];
