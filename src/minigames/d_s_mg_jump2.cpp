//cpp
/* ov006/dScMgJump2_c -- the second jump minigame, 30 functions, ending with the factory
 * dScMgJump2_c_classInit and the Jump2Popup constructor it registers.
 *
 * Functions run in REVERSE of ROM order (highest address first); do not
 * reorder. The legacy file for State_Play had
 * `#pragma opt_propagation off`; it is not needed, and carried here it
 * would apply to every function in the file.
 *
 * leftovers:
 *   - Jump2Popup_InitPool, ..ef05c, ..eeff0, ..eef90, ..eef58 and ..ef2b8
 *     stay free: none takes the object (they walk the element list globals
 *     or program the light registers), so a receiver exists only to be
 *     passed, not used. Jump2Popup's empty constructor and destructor
 *     are also dScMgTrampoline2_c's: its hand-built factory and array
 *     cleanup register them by their mangled names.
 *   - The func_ov006_020cNNN and func_ov004_* externs are foreign callees
 *     (the board objects' TUs and the minigame base), not this TU's own.
 */

/* Runtime asset handles resolved through the overlay 0 file table. */
enum d_s_mg_jump2_AssetId {
    ASSET_D_2D_MG_JUMP_NCL_BIN = 0x00d1,
    ASSET_JUMP_BACK01_BMD = 0x0203,
    ASSET_JUMP_BACK02_BMD = 0x0204
};

#include "dScMgJump2_c.h"

#define JUMP2_START_HEYHOS      3  /* Heyhos in play when a round starts; more join at combos 3, 10 and 20 */
#define JUMP2_MAX_HEYHOS        6
#define JUMP2_NUM_POPUPS        0x10
#define JUMP2_NUM_PLAYERS       3
#define JUMP2_MAX_LIVES         3
#define JUMP2_OBJ_PLTT_BYTES    0x80
#define JUMP2_TOP_SCREEN_Y_OFFSET 0x10
#define JUMP2_INTRO_FRAMES      120
#define JUMP2_SETTLE_FRAMES     240 /* frames between two settle steps at combo 0 */
#define JUMP2_SETTLE_SPEEDUP    6   /* frames shaved off per combo */
#define JUMP2_MIN_SETTLE_FRAMES 0x3c
#define JUMP2_TUNING_BASE       0x1600 /* Jump3D_SetTuning: base value plus 16 per combo, capped */
#define JUMP2_TUNING_MAX        0x2200
#define JUMP2_COMBO_FOURTH      3
#define JUMP2_COMBO_FIFTH       0xa
#define JUMP2_COMBO_SIXTH       0x14
#define JUMP2_END_FRAMES        32
#define JUMP2_PARTICLE_LIFE_FRAMES 0xf0
#define JUMP2_PARTICLE_INTERVAL 0x2c
#define JUMP2_LIFE_X            0x6e /* x of the first life icon, then JUMP2_LIFE_STEP apart */
#define JUMP2_LIFE_Y            12
#define JUMP2_LIFE_STEP         0x12
#define JUMP2_POPUP_LIFE_FRAMES 0x80
#include "nitro/hw/registers.h"
#include "nitro/gx/g3imm_cmd.h"
#include "nitro/gx/g3imm_light.h"
#include "dExtSimpleModel_c.h"
#include "SharedFilePtr.h"
#include "types.h"
#include "decl_common.h"
#include "Vector2.h"
#include "Particle__System.h"
#include "math/Approach.h"
#include "math/CalcLib.h"
#include "math/MtxStack.h"
#include "nitro/gx/gx_load.h"
#include "nitro/gx/g3x.h"
#include "nitro/fx/fx_cp.h"
#include "nitro/gx/gx_bgcnt.h"
#include "SpawnInfo.h"
extern const s16 FX_SinCosTable_[];

typedef void (dScMgJump2_c::*dScMgJump2_cState)();

/* File-scope objects at the end of this file construct the two model
 * handles (files 0x203 and 0x204). mwcc emits __sinit_d_s_mg_jump2.cpp
 * from those definitions. */

extern ModelFile gOV006JumpBack01ModelFile; /* model file 0x203 */
extern ModelFile sJump2Back02ModelFile;     /* model file 0x204 */

extern "C" {
extern struct Jump2PopupLink *sJump2PopupList;
extern int sJump2PopupCount;
extern struct Jump2Popup *sJump2Popups;
extern SharedFilePtr *sJump2BackFile;
void Mg_CommitRecords(void);
int GetGameLanguage(void);
struct OamAttr;
struct Matrix2x2;
void DrawOamSprite(OamAttr *attr, int x, int y, Matrix2x2 *mtx);
void RenderOamMainScreen(OamAttr *a0, int a1, int a2, int a3, int a4);
extern void Mg_SubmitScore(int);
extern void Mg_SetSharedState(int);
extern int sJumpComboCount;
extern int sHeyhoUnsettledCount;
extern int sHeyhoCount;
extern int sJump3DMariosLeft;
extern void *LoadFile(int handle);
extern void DecompressLZ16(void *src, void *dst);

/* Per-language NCG handles, in GetGameLanguage order. */
int sJump2NcgByLanguage[5] = {208, 210, 205, 206, 207};
extern OamAttr *sMgTextSpritesEnglish[];
extern OamAttr *sMgTextSpritesSpanish[];
extern OamAttr *sMgTextSpritesFrench[];
extern OamAttr *sMgTextSpritesGerman[];
extern OamAttr *sMgTextSpritesItalian[];
OamAttr **sJump2TextSpritesByLanguage[] = {sMgTextSpritesEnglish, sMgTextSpritesSpanish,
                                           sMgTextSpritesFrench, sMgTextSpritesGerman,
                                           sMgTextSpritesItalian};
extern int Mg_GetTopScreenYOffset(void);
extern int Jump3D_InitPool(void *base, int count);
extern u8 gMainScreenLayers;
}
void Jump2Popup_UpdateAll(void);
extern int Jump3D_AllIdle(void);
extern int Heyho_AllIdle(void);
extern void Heyho_SeparateAll(void);
extern void Jump3D_UpdateAll(void);
extern void Heyho_SettleAll(void);
extern void Jump3D_SetTuning(int a);
extern void Jump3D_StartRoundLayout(void);
extern void Jump3D_SetLowGravity(void);
extern void Heyho_ReactAll(void);
extern int Heyho_InitPool(Heyho *ptr, int n);

/* Empty and out of line: mPopups' element constructor, which the factory
 * below registers with __cxa_vec_ctor (dScMgTrampoline2_c's factory reuses
 * it). Written above the factory because this TU emits .text in reverse
 * source order, and the ROM has it directly after the factory. */
Jump2Popup::Jump2Popup() {}

dScMgJump2_c *dScMgJump2_c_classInit() {
    return new dScMgJump2_c;
}

/* The MG_JUMP2 profile. It shares one .data run
 * with the {fn, 0} member-pointer constants the state functions below emit
 * for each `mState = &dScMgJump2_c::State_*`. */
BaseSpawnInfo<dScMgJump2_c> g_profile_MG_JUMP2 = {
    dScMgJump2_c_classInit,
    0x175,
    0x175,
};

/* Slot 18: resets the round and arms the start countdown. */
void dScMgJump2_c::StartRound(int /* arg */) {
    Jump3D_DisableInput();
    Jump3D_Arrange(0, 0);
    sHeyhoCount = JUMP2_START_HEYHOS;
    Heyho_SpawnAll(0, 0);
    Jump2Popup_ClearAll();
    BeginIntro();
}

/* Slot 19. */
int dScMgJump2_c::CanEndState(int /* mode */) {
    Puff_ClearAll(0, 0);
    return 1;
}

/* Slot 0. */
s32 dScMgJump2_c::InitResources() {
    void *tiles, *palette;
    s32 fov;
    void *bmdFile;

    tiles = LoadFile(sJump2NcgByLanguage[GetGameLanguage()]);
    palette = LoadFile(ASSET_D_2D_MG_JUMP_NCL_BIN);
    DecompressLZ16(tiles, G2_GetOBJCharPtr());
    GX_LoadOBJPltt(palette, 0, JUMP2_OBJ_PLTT_BYTES);
    Deallocate(tiles);
    Deallocate(palette);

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

    if (Heyho_InitPool(mHeyhos, JUMP2_MAX_HEYHOS) == 0)
        return 0;

    Jump2Popup_InitPool((int)mPopups, JUMP2_NUM_POPUPS);

    sHeyhoScorePopups = 1;
    if (Jump3D_InitPool(mPlayers, JUMP2_NUM_PLAYERS) == 0)
        return 0;

    sJump2BackFile = &sJump2Back02ModelFile;
    bmdFile = dExtSimpleModel_c::LoadFile(sJump2Back02ModelFile);

    if (mModel.SetFile((BMD_File *)bmdFile, 1, -1) == 0) {
        Matrix4x3_FromTranslation(&gScratchMtx, 0, 0, 0);
        mModel.mat4x3 = gScratchMtx;
        return 0;
    }

    Mg_SetTopScreenYOffset(JUMP2_TOP_SCREEN_Y_OFFSET);
    StartRound(-1);
    return 1;
}

/* The state functions: five run through mState (see the header's
 * state-machine note); the other three are the transitions that install
 * one and arm mStateTimer. mTextureOffsetT accumulates
 * mTextureScrollRate >> 12 each tick and wraps at 0x1000.
 *
 * This one arms the countdown and installs the next state. */
void dScMgJump2_c::BeginIntro() {
    mStateTimer = JUMP2_INTRO_FRAMES;
    mTextureOffsetT = 0;
    mTextureScrollRate = DEG(90);
    mState = &dScMgJump2_c::State_Intro;
}

void dScMgJump2_c::State_Intro() {
    mStateTimer--;
    if (mStateTimer == 0) {
        if (mPromptBlinkCount == 0) {
            mPromptEnabled = 1;
            mPromptBlinkCount = 1;
            mPromptBlinkTimer = 0;
        }
        Jump3D_StartRoundLayout();
        BeginPlay();
    }
    Heyho_SeparateAll();
}

void dScMgJump2_c::BeginPlay() {
    mStateTimer = JUMP2_SETTLE_FRAMES;
    mState = &dScMgJump2_c::State_Play;
}

void dScMgJump2_c::State_Play() {
    s16 done;
    int prevScore = sJumpComboCount;
    int mode;

    mTextureOffsetT += mTextureScrollRate >> 12;
    if (mTextureOffsetT > FX32_CONST(1.0))
        mTextureOffsetT -= FX32_CONST(1.0);

    done = 0;
    mode = sHeyhoUnsettledCount;
    switch (mode) {
    case 0:
        done = 1;
        break;
    case 1:
        if (ApproachLinear2(mStateTimer, 0, 2)) /* one unsettled Heyho left: the settle timer runs twice as fast */
            done = 1;
        break;
    default:
        if (ApproachLinear2(mStateTimer, 0, 1))
            done = 1;
        break;
    }

    if (done != 0 && sHeyhoUnsettledCount < sHeyhoCount) {
        int value;
        s16 countdown;
        Heyho_SettleAll();
        mStateTimer = JUMP2_SETTLE_FRAMES - sJumpComboCount * JUMP2_SETTLE_SPEEDUP;
        countdown = mStateTimer;
        if (countdown < JUMP2_MIN_SETTLE_FRAMES)
            countdown = JUMP2_MIN_SETTLE_FRAMES;
        mStateTimer = countdown;
        value = (sJumpComboCount << 4) + JUMP2_TUNING_BASE;
        if (value > JUMP2_TUNING_MAX)
            value = JUMP2_TUNING_MAX;
        Jump3D_SetTuning(value);
    }

    Heyho_SeparateAll();
    Jump3D_UpdateAll();

    if (prevScore != sJumpComboCount) {
        switch (sJumpComboCount) {
        case JUMP2_COMBO_FOURTH:
            sHeyhoCount = 4; /* the fourth Heyho joins */
            mPromptEnabled = 0;
            break;
        case JUMP2_COMBO_FIFTH:
            sHeyhoCount = 5; /* the fifth joins */
            break;
        case JUMP2_COMBO_SIXTH:
            sHeyhoCount = JUMP2_MAX_HEYHOS;
            break;
        }
        Mg_SubmitScore(sJumpComboCount);
    }

    if (sJump3DMariosLeft != 0)
        return;
    BeginEnd();
}

void dScMgJump2_c::BeginEnd() {
    mStateTimer = JUMP2_END_FRAMES;
    mState = &dScMgJump2_c::State_End;
}

void dScMgJump2_c::State_End() {
    mTextureOffsetT += mTextureScrollRate >> 12;
    if (mTextureOffsetT > FX32_CONST(1.0))
        mTextureOffsetT -= FX32_CONST(1.0);
    Heyho_SeparateAll();
    Jump3D_UpdateAll();
    if (ApproachLinear2(mStateTimer, 0, 1) == 0) {
        return;
    }
    Jump3D_SetLowGravity();
    Heyho_ReactAll();
    mState = &dScMgJump2_c::State_Result;
}

void dScMgJump2_c::State_Result() {
    if (Jump3D_AllIdle()) {
        if (Heyho_AllIdle()) {
            Mg_SubmitScore(sJumpComboCount);
            Mg_SetSharedState(MG_STATE_GAME_OVER);
            mPromptEnabled = 0;
            mState = &dScMgJump2_c::State_Idle;
        }
    }
    Heyho_SeparateAll();
    Jump3D_UpdateAll();
}

void dScMgJump2_c::State_Idle() {}

/* Slot 6. mParticleID is a particle system's unique ID, handed to
 * NewCleanParticle and back each frame. The object FromUniqueID returns is
 * a Particle::System. */
s32 dScMgJump2_c::Behavior() {
    mParticleID =
        Particle::System::NewCleanParticle(mParticleID, JUMP2_PARTICLE_LIFE_FRAMES, FX32_CONST(1024), FX32_CONST(2048), -FX32_CONST(1152), 0);
    Particle::System *system = Particle::System::FromUniqueID(mParticleID);
    if (system != 0) {
        system->callbackScale = FX32_CONST(4.0);
        system->emitInterval = JUMP2_PARTICLE_INTERVAL;
    }
    Jump2Popup_UpdateAll();
    (this->*mState)();
    return 1;
}


void Jump2_SetLights(void) {
    Vector3 light0;
    Vector3 light1;
    G3_LightColor(GX_LIGHTID_0, GX_RGB(31, 31, 31));
    G3_LightColor(GX_LIGHTID_1, GX_RGB(31, 31, 31));
    light0.x = 0;
    light0.y = 0;
    light0.z = -FX32_CONST(0.998);
    Vec3_RotateX(&light0, DEG(45));
    Vec3_RotateY(&light0, 0);
    G3_LightVector(GX_LIGHTID_0, light0.x, light0.y, light0.z);
    light1.z = -FX32_CONST(0.998);
    light1.x = 0;
    light1.y = 0;
    G3_MtxMode(GX_MTXMODE_POSITION_VECTOR);
    G3_Identity();
    Vec3_RotateX(&light1, DEG(45));
    Vec3_RotateY(&light1, 0);
    G3_LightVector(GX_LIGHTID_1, light1.x, light1.y, light1.z);
}

/* Slot 9. */
// Consumed runtime-material prefix; this is not the BMD file record.
struct MaterialScrollView {
    u8 prefix[0x18];
    s32 textureOffsetT;
};

s32 dScMgJump2_c::Render() {
    MaterialScrollView *material;
    int count;
    int x;
    int i;

    Mg_DrawTopRightCounter(sJumpComboCount, 4 /* digits */);
    Jump2Popup_DrawAll();
    Jump2_SetLights();
    Matrix4x3_FromTranslation(&gScratchMtx, 0, -FX32_CONST(339), -FX32_CONST(160));
    mModel.mat4x3 = gScratchMtx;

    /* The ROM copy-initializes the scale with one ldm/stm block move, which
       only a POD VecFx32 gives (a Vector3 copy is memberwise). */
    VecFx32 scale = sJump2RenderScale;

    {
        ModelComponents *components = &mModel.data;
        material = (MaterialScrollView *)components->materials;
        components->SetMaterialTexCoordGen(1, 0);
    }
    material->textureOffsetT = mTextureOffsetT;
    mModel.Render(&scale);

    Jump3D_DrawAll();
    Heyho_DrawAll();

    if (mDrawSubScreen == 1) {
        x = JUMP2_LIFE_X;
        count = sJump3DMariosLeft;
        for (i = 0; i < JUMP2_MAX_LIVES; i++) {
            if (i >= count) {
                int idx = GetGameLanguage();
                DrawOamSprite(sJump2TextSpritesByLanguage[idx][1], x, JUMP2_LIFE_Y, 0);
            } else {
                RenderOamMainScreen(sJumpLifeIconSprite, x, JUMP2_LIFE_Y, -1, -1);
            }
            x += JUMP2_LIFE_STEP;
        }
    }

    return 1;
}

/* Slot 3. sJump2BackFile points at the model's file handle; it is
 * released and cleared. */
s32 dScMgJump2_c::CleanupResources() {
    sJump2BackFile->Release();
    sJump2BackFile = 0;
    Mg_CommitRecords();
    return 1;
}

void Jump2Popup_InitPool(int table, int count) {
    sJump2Popups = (struct Jump2Popup *)table;
    sJump2PopupCount = count;
    sJump2PopupDigitBase = 0;
}

void Jump2Popup_Spawn(int x, int y, int number) {
    int i;
    for (i = sJump2PopupCount - 1; i >= 0; i--) {
        if (sJump2Popups[i].active == 0) {
            sJump2Popups[i].Spawn(x, y, number);
            return;
        }
    }
}

void Jump2Popup_ClearAll(void) {
    int i;
    for (i = 0; i < sJump2PopupCount; i++) {
        sJump2Popups[i].active = 0;
    }
    sJump2PopupList = 0;
}

void Jump2Popup_UpdateAll(void) {
    int i;
    for (i = 0; i < sJump2PopupCount; i++) {
        sJump2Popups[i].Tick();
    }
}

void Jump2Popup_DrawAll(void) {
    Jump2PopupLink *node;
    for (node = sJump2PopupList; node != 0; node = node->next)
        ((Jump2Popup *)node)->DrawNumber();
}

void Jump2PopupLink::Link() {
    next = sJump2PopupList;
    sJump2PopupList = this;
}

void Jump2PopupLink::Unlink() {
    struct Jump2PopupLink *prev = sJump2PopupList;
    if (prev == this) {
        sJump2PopupList = this->next;
        return;
    }
    struct Jump2PopupLink *cur = prev->next;
    while (cur) {
        if (cur == this) {
            prev->next = this->next;
            return;
        }
        prev = cur;
        cur = cur->next;
    }
}

void Jump2Popup ::Spawn(int startX, int startY, int value) {
    x = startX;
    y = startY;
    speed.x = 0;
    speed.y = FX32_CONST(4);
    targetX = startX;
    targetY = startY - FX32_CONST(64);
    if (targetY < FX32_CONST(8) && targetY > -(Mg_GetTopScreenYOffset() << 12))
        targetY = FX32_CONST(8);
    else if (targetY < -FX32_CONST(184) - (Mg_GetTopScreenYOffset() << 12))
        targetY = -FX32_CONST(184) - (Mg_GetTopScreenYOffset() << 12);
    life = JUMP2_POPUP_LIFE_FRAMES;
    active = 1;
    number = (short)value;
    Link();
}

void Jump2Popup::Tick() {
    if (active == 0)
        return;
    if (ApproachLinear2(life, 0, 1) != 0) {
        Unlink();
        active = 0;
    }
    ApproachLinear(x, targetX, speed.x);
    ApproachLinear(y, targetY, speed.y);
    speed.Scale(FX32_CONST(0.9375));
}

void Jump2Popup::DrawNumber() {
    if (active == 0)
        return;
    Mg_DrawBigNumber(x >> 12, y >> 12, number, -1, -1, 0, sJump2PopupDigitBase);
}

/* Empty and out of line, the partner of the constructor above. */
Jump2Popup::~Jump2Popup() {}

/* Generated from the destructor below. */

/* Defined in the class body in include/dScMgJump2_c.h, which explains why.
   mwccarm emits D1 and D0 from it, in this order. */

/* Static-init globals (was the handwritten __sinit_ov006_02130f00 shard).
 * Definition order is the retail initializer's construction order: the
 * 0x203 model handle, then the 0x204 model handle. */
ModelFile gOV006JumpBack01ModelFile(ASSET_JUMP_BACK01_BMD);
ModelFile sJump2Back02ModelFile(ASSET_JUMP_BACK02_BMD);
