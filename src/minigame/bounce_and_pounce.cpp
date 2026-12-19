#include "minigame/bounce_and_pounce.h"

#define JUMP_FIRST_RANDOM_LEVEL 0xf
#define JUMP_NUM_RANDOM_LAYOUTS 10
#define JUMP_LEVEL_FIFTH_HEYHO  20
#define JUMP_LEVEL_SIXTH_HEYHO  25
#define JUMP_BONUS_PERIOD       5
#define JUMP_MAX_LIVES          3
#define JUMP_MAX_HEYHOS         6
#define JUMP_RESTORE_FRAMES     60
#define JUMP_OBJ_PLTT_BYTES     0x80
#define JUMP_TOP_SCREEN_Y_OFFSET 0x10
#define JUMP_INTRO_FRAMES       120
#define JUMP_LEVEL_BANNER_FRAME 0x77
#define JUMP_BANNER_X           0x80
#define JUMP_BANNER_Y           0x60
#define JUMP_END_FRAMES         32
#define JUMP_TALLY_X            0xe0
#define JUMP_TALLY_Y            0x14
#define JUMP_LIFE_X             0x6e
#define JUMP_LIFE_Y             12
#define JUMP_LIFE_STEP          0x12
#include "nitro/hw/io_registers.h"
#include "nitro/gx/gx_3d_immediate_light.h"
#include "game/game_decls.h"
#include "engine/file/shared_file_ref.h"
#include "base_types.h"
#include "audio/sound_player.h"
#include "engine/math/approach_helpers.h"
#include "nitro/gx/gx_3d_engine.h"
#include "nitro/fx/fx_coprocessor.h"
#include "engine/math/calc.h"
#include "game/actor/spawn_params.h"
#include "minigame/minigame_banner_ids.h"
#include "minigame/minigame_limits.h"

#define ASSET_JUMP_BACK01_BMD 0x0203
#define ASSET_JUMP_BACK02_BMD 0x0204

#define ASSET_D_2D_MG_JUMP_NCL_BIN 0x00d1

dScMgJump_c *dScMgJump_c_classInit();

BaseSpawnInfo<dScMgJump_c> g_profile_MG_JUMP = {
    dScMgJump_c_classInit,
    0x174,
    0x174,
};

#include "engine/math/course_random.h"
#include "nitro/gx/gx_vram_load.h"
#include "nitro/gx/gx_background_control.h"
#include "engine/math/matrix_stack.h"
#include "audio/sound_ids.h"
extern const s16 FX_SinCosTable_[];

struct MaterialState {
    u32 textureId;
    u32 paletteId;
    fx32 texScaleS;
    fx32 texScaleT;
    u16 texRotation;
    u16 pad_12;
    fx32 texTransS;
    fx32 texTransT;
    u32 texImageParam;
    u32 texPlttBase;
    u32 polygonAttr;
    u32 difAmb;
    u32 speEmi;
};
typedef char MaterialState_size_must_be_0x30[sizeof(MaterialState) == 0x30 ? 1 : -1];

extern ModelFile gJumpBack02ModelFile;
extern ModelFile gJumpBack01ModelFile;
extern SharedFilePtr *sJumpBackFile;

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
        sHeyhoCount = 3;
    else if (mLevel < JUMP_LEVEL_FIFTH_HEYHO)
        sHeyhoCount = 4;
    else if (mLevel < JUMP_LEVEL_SIXTH_HEYHO)
        sHeyhoCount = 5;
    else
        sHeyhoCount = JUMP_MAX_HEYHOS;

    Heyho_SpawnAll((void *)mLevel, idx);
    BeginIntro();
}

int dScMgJump_c::CanEndState(int sel)
{
    if (sel == MG_STATE_ROUND_CLEAR) {
        if (mLevel % JUMP_BONUS_PERIOD == JUMP_BONUS_PERIOD - 1) {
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
    G3X_SetFog(false, 0, 2, 0x1000);
    InitialiseVramGlobals();
    G2_SetBG0Priority(1);
    fov = FX_Div(FX32_CONST(192), FX_SinCosTable_[256 * 2]);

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

void dScMgJump_c::BeginIntro()
{
    mStateTimer = JUMP_INTRO_FRAMES;
    mAccum = 0;
    mAccumStep = DEG(90);
    mState = &dScMgJump_c::State_Intro;
}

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

void dScMgJump_c::State_Final()
{
  mAccum += mAccumStep >> 12;
  mAccumStep += DEG(8.4375) ;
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

void dScMgJump_c::State_Idle()
{
}

s32 dScMgJump_c::Behavior()
{
    (this->*mState)();
    return 1;
}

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

s32 dScMgJump_c::CleanupResources()
{
    sJumpBackFile->Release();
    sJumpBackFile = 0;
    Mg_CommitRecords();
    return 1;
}

ModelFile gJumpBack01ModelFile(ASSET_JUMP_BACK01_BMD);
ModelFile gJumpBack02ModelFile(ASSET_JUMP_BACK02_BMD);

unsigned char sHanaPopups[0x144];
int sJump2Popups[5];
