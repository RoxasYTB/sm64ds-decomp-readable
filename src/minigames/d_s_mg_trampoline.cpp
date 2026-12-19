//cpp
#define TRMP_NUM_MARIOS             4      /* size of the mMarios pool */
#define TRMP_NUM_SCORE_POPUPS       5
#define TRMP_START_SCROLL_Y         0x20   /* BG2 scroll at level 0 */
#define TRMP_MAX_SCROLL_Y           0x50   /* BG2 scroll at the top level */
#define TRMP_COMBO_PER_LEVEL        10
#define TRMP_BG2_CHAR_CLEAR_BYTES   0x4000 /* blank tiles before the LZ16 tiles */
#define TRMP_BG3_CHAR_CLEAR_BYTES   0x6000 /* the whole BG3 tile area */
#define TRMP_DOOR_SWITCH_FRAMES     0x2d0  /* 720: minimum, and random range, of the door switch delay */
#define TRMP_DOOR_BLINK_START       60     /* the door sign blinks for the last second */
#define TRMP_DOOR_BLINK_FRAMES      10
#define TRMP_SCROLL_HOLD_FRAMES     120
#define TRMP_MARIO_INTERVAL_FRAMES  360    /* between two Marios walking in */
#define TRMP_MARIO_INTERVAL_SPEEDUP 180    /* most the combo can shave off */
#define TRMP_LEVELS_PER_HEIGHT_CYCLE 5 /* the scroll height climbs over 5 levels, then restarts */
#define TRMP_STROKE_COLOUR          2
#define TRMP_STROKE_WIDTH           0xc    /* Mg_DrawLine size of the live stroke */
#define TRMP_STROKE_WIDTH_FINE      4
#define TRMP_DRAG_SOUND_TRACK       2
#define TRMP_SCROLL_SPEED           2
#define TRMP_SIGN_PRIORITY          2      /* OAM priority of the door signs and arrows */
#define TRMP_BRUSH_ROW_BYTES        4      /* one tile row: 8 pixels of 4 bits */
#define TRMP_TILE_COORD_MASK        7      /* pixel coordinate within an 8x8 tile */
#define TRMP_PIXEL_MASK             0xf    /* one 4-bit pixel */
#define TRMP_MAX_LIVES              3
#define TRMP_LIFE_ICON_X            0x6e
#define TRMP_LIFE_ICON_STEP         0x12
#define TRMP_LIFE_ICON_Y            12
#define TRMP_SIGN_X                 240
#define TRMP_SIGN_ABOVE_ARROW       32
#define TRMP_BG_PLTT_OFFSET         0x1a0
#define TRMP_PLTT_BYTES             0x60
#define TRMP_BRUSH_LAYER            3      /* the BG the stylus brush paints on */
#define TRMP_TOP_SCREEN_Y_OFFSET    0x10
#define TRMP_BLEND_EV               0x10
#define TRMP_PHASE_FRAMES           90     /* intro and results phases */
#define TRMP_PLAY_START_FRAMES      30
#define TRMP_EXIT_WAIT_FRAMES       180
#define TRMP_PROMPT_COMBO           3      /* the stylus prompt is hidden at this combo */
#define TRMP_FULL_COMBO             5      /* from this combo a Mario walks in whenever the timer is done */
#define TRMP_MIN_MARIOS             3      /* ... or when fewer than this many Marios are in play */
#define TRMP_ARROW_REST_X           0x20
#define TRMP_BG2_BASE_Y             0xc0
#define TRMP_EDGE_LEFT              0x24   /* strokes starting and ending beyond these x (px) are rejected with the buzzer */
#define TRMP_EDGE_RIGHT             0xd4
#define TRMP_BRUSH_SCREEN_TILES     768    /* 32x24 tiles */
#define TRMP_BRUSH_PLTT_OFFSET      0xe0
#define TRMP_BRUSH_PLTT_BYTES       0x20
#define TRMP_SCREEN_W               0x100
#define TRMP_SCREEN_H               0xc0
#define TRMP_POPUP_LIFE_FRAMES      0x80
#define TRMP_ROW_MARKER_X           208
#define TRMP_ROW_MARKER_DY          8

#include "dFdBrightness_c.h"
#include "nitro/hw/registers.h"
#include "math/Approach.h"
#include "math/CalcLib.h"
#include "nitro/gx/g3x.h"
#include "nitro/fx/fx_cp.h"
/* dScMgTrampoline_c -- Trampoline Time. Draw a line on the touch screen
 * (up to three at once) and bounce Mario to the lit door. Three misses
 * end the round.
 *
 * Functions are written in reverse of ROM order; do not reorder.
 * `opt_loop_invariants off` above PaintSquare has no matching `on`, so it
 * applies to the whole file. Measured 2026-11-06: PaintSquare is the only
 * function in the TU whose bytes move when invariants are hoisted, and the
 * setting still cannot be narrowed to it -- this TU leaves codegen deferred,
 * so mwccarm reads the state at the end of the file and an `on` placed after
 * PaintSquare (or after the function following it) puts hoisting back for
 * PaintSquare as well.
 *
 * leftovers:
 * - TrmpFx_Spawn, ClearAll, UpdateAll and DrawAll stay free: no object
 *   receiver. InitPool, Link and Unlink are TrmpScorePopup methods.
 *   TrmpFx_Spawn is the entry dMgTrmpln2Mario_c calls.
 * - ov004 helpers and most data symbols are unnamed.
 */

/* Runtime asset handles resolved through the overlay 0 file table. */
enum d_s_mg_trampoline_AssetId {
    ASSET_D_2D_MG_BG_TRAMPOLINE_NCG_BIN = 0x00a5,
    ASSET_D_2D_MG_BG_TRAMPOLINE_NCL_BIN = 0x00a6,
    ASSET_D_2D_MG_BG_TRAMPOLINE_NSC_BIN = 0x00a7,
    ASSET_D_2D_MG_TRAMPOLINE_NCL_BIN = 0x0108
};

#include "dScMgTrampoline_c.h"
#include "TrmpScorePopup.h"
#include "TrmpLine.h"
#include "SpawnInfo.h"
#include "types.h"
#include "OamAttr.h"
#include "nitro/gx/g2.h"
#include "Sound.h"
#include "PlayerInput.h"
#include "nitro/fx/fx.h"
#include "LevelRng.h"
#include "decl_common.h"
#include "Vector2.h"
#include "dMgTrmplnShared.h"
#include "nitro/gx/gx_bgcnt.h"
#include "nitro/gx/gx_load.h"
#include "nitro/mi/memory.h"
#include "sound_data.h"
extern const s16 FX_SinCosTable_[];
extern "C" void Mg_RenderSpriteBoth(OamAttr *a0, int, int, int, int);
extern "C" void DrawOamSprite(OamAttr *attr, int, int, Matrix2x2 *mtx);
extern "C" void RenderOamMainScreen(OamAttr *oam, int, int, int, int);
extern "C" void Mg_CommitRecords(void);
extern "C" s32 GetGameLanguage(void);

/* Screen Y of the two trampoline rows. Read-only, so this is rodata. */
extern const int sTrmpRowScreenY[2] = {-48, 120};

OamAttr sTrmpRowMarkerOam[1] = {{0x00f0, 0x81f0, 0x101c, 0xffff}};
OamAttr *sTrmpRowMarkerSprite = sTrmpRowMarkerOam;
/* Named parameters keep the PMF @NNN literals stable once these are methods. */
void TrmpFx_Link(TrmpScorePopup *entry);

extern TrmpScorePopup *sTrmpFxList;

extern int sTrmpFxCount;

extern TrmpScorePopup *sTrmpFxPool;

extern int sTrmpBrushWord[];

/* 32-byte BG palette loaded at offset 0xe0. Color 2 is 0x7fff. */
extern const unsigned char sTrmpBrushPltt[32] = {
    0x00, 0x00, 0x00, 0x00, 0xff, 0x7f, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};

extern dFdBrightness_c *gSceneFader;

int sTrmpTouchBlocked = 1;
extern "C" {
void SetBg2Offset(int a, int b);
}

extern unsigned char gMainScreenLayers;
struct OamAttr;

struct Matrix2x2;
extern int ScreenXToPan(int a);

extern int Sound_KeepLoopingWithTrackParams(int a, int b, int c, int d, int e, int f, int g, short h);

extern short sTrmpGoalRow[];

extern int sTrmpComboCount;

extern int sTrmp3DLives;

extern int sTrmpMariosInPlay;

extern int sTrmpAnyOnLedge[];
void TrmpLine_UpdateAll(void);
void TrmpLine_CreateStartLineT1(void);

extern s16 sTrmpIntroFromX;

extern s16 sTrmpStartTouchX;

extern s16 sTrmpStartTouchY;
extern "C" {
extern void *LoadFile(int handle);

extern void DecompressLZ16(void *src, void *dst);
}

extern "C" void Deallocate(void *ptr);

extern int sTrmpNcgByLanguage[];

extern "C" void InitialiseVramGlobals(void);

extern "C" int Trmp3DMario_InitPool(unsigned char *a0, int a1);
void TrmpFx_InitPool(TrmpScorePopup *records, int count);
void TrmpLine_LoadTextures(void);
extern "C" void Trmp3DMario_ResetAll(unsigned int n, int spawnHeight);
void TrmpFx_ClearAll(void);


extern "C" void PlayBank2AtScreenX(int, int);
void TrmpFx_UpdateAll(void);
void TrmpFx_DrawAll(void);
OamAttr sTrmpDoorSignSprite0[1] = {{0x40fc, 0x01f8, 0x1078, 0xffff}};
OamAttr sTrmpDoorSignSprite1[1] = {{0x40fc, 0x01f8, 0x107a, 0xffff}};
OamAttr *sTrmpDoorSignSprites[] = {sTrmpDoorSignSprite0, sTrmpDoorSignSprite1};

OamAttr sTrmpArrowOam[3] = {
    {0x00e0, 0x81f0, 0x1014, 0x0000},
    {0x4000, 0x81f0, 0x1018, 0x0000},
    {0x4010, 0x41f0, 0x1058, 0xffff},
};
OamAttr *sTrmpArrowSprite = sTrmpArrowOam;
extern "C" void Trmp3DMario_DrawAll(void);
void TrmpLine_DrawAll(void);
dScMgTrampoline_c *dScMgTrampoline_c_classInit(void);

OamAttr sTrmpPuffGermanSprite1[3] = {
    {0x40f8, 0x81d8, 0x0002, 0x0000},
    {0x40f8, 0x81f8, 0x0006, 0x0000},
    {0x00f8, 0x4018, 0x0040, 0xffff},
};
OamAttr sTrmpPuffGermanSprite2[3] = {
    {0x40f8, 0x81d8, 0x0002, 0x0000},
    {0x40f8, 0x81f8, 0x0006, 0x0000},
    {0x00f8, 0x4018, 0x0044, 0xffff},
};
OamAttr sTrmpPuffItalianSprite1[3] = {
    {0x40f8, 0x81d8, 0x0082, 0x0000},
    {0x40f8, 0x81f8, 0x0086, 0x0000},
    {0x00f8, 0x4018, 0x0040, 0xffff},
};
OamAttr sTrmpPuffFrenchSprite1[3] = {
    {0x40f8, 0x81d8, 0x0002, 0x0000},
    {0x40f8, 0x81f8, 0x0006, 0x0000},
    {0x00f8, 0x4018, 0x0040, 0xffff},
};
OamAttr sTrmpPuffEnglishSprite0[3] = {
    {0x00f8, 0x4018, 0x0000, 0x0000},
    {0x40f8, 0x81d8, 0x0002, 0x0000},
    {0x40f8, 0x81f8, 0x0006, 0xffff},
};
OamAttr sTrmpPuffFrenchSprite0[3] = {
    {0x40f8, 0x81d8, 0x0002, 0x0000},
    {0x40f8, 0x81f8, 0x0006, 0x0000},
    {0x00f8, 0x4018, 0x0000, 0xffff},
};
OamAttr sTrmpPuffFrenchSprite2[3] = {
    {0x40f8, 0x81d8, 0x0002, 0x0000},
    {0x40f8, 0x81f8, 0x0006, 0x0000},
    {0x00f8, 0x4018, 0x0044, 0xffff},
};
OamAttr sTrmpPuffSpanishSprite2[3] = {
    {0x40f8, 0x81e8, 0x0082, 0x0000},
    {0x40f8, 0x8008, 0x0086, 0x0000},
    {0x00f8, 0x41d8, 0x0044, 0xffff},
};
OamAttr sTrmpPuffSpanishSprite1[3] = {
    {0x40f8, 0x81e8, 0x0082, 0x0000},
    {0x40f8, 0x8008, 0x0086, 0x0000},
    {0x00f8, 0x41d8, 0x0040, 0xffff},
};
OamAttr sTrmpPuffEnglishSprite2[3] = {
    {0x00f8, 0x4018, 0x0044, 0x0000},
    {0x40f8, 0x81d8, 0x0002, 0x0000},
    {0x40f8, 0x81f8, 0x0006, 0xffff},
};
OamAttr sTrmpPuffSpanishSprite0[3] = {
    {0x40f8, 0x81e8, 0x0002, 0x0000},
    {0x40f8, 0x8008, 0x0006, 0x0000},
    {0x00f8, 0x41d8, 0x0000, 0xffff},
};
OamAttr sTrmpPuffGermanSprite0[3] = {
    {0x40f8, 0x81d8, 0x0002, 0x0000},
    {0x40f8, 0x81f8, 0x0006, 0x0000},
    {0x00f8, 0x4018, 0x0000, 0xffff},
};
OamAttr sTrmpPuffEnglishSprite1[3] = {
    {0x40f8, 0x81d8, 0x0002, 0x0000},
    {0x40f8, 0x81f8, 0x0006, 0x0000},
    {0x00f8, 0x4018, 0x0040, 0xffff},
};
OamAttr sTrmpPuffItalianSprite0[3] = {
    {0x40f8, 0x81d8, 0x0002, 0x0000},
    {0x40f8, 0x81f8, 0x0006, 0x0000},
    {0x00f8, 0x4018, 0x0000, 0xffff},
};
OamAttr sTrmpPuffItalianSprite2[3] = {
    {0x40f8, 0x81d8, 0x0082, 0x0000},
    {0x40f8, 0x81f8, 0x0086, 0x0000},
    {0x00f8, 0x4018, 0x0044, 0xffff},
};

OamAttr *sTrmpPuffItalian[3] = {sTrmpPuffItalianSprite0, sTrmpPuffItalianSprite1, sTrmpPuffItalianSprite2};
OamAttr *sTrmpPuffGerman[3] = {sTrmpPuffGermanSprite0, sTrmpPuffGermanSprite1, sTrmpPuffGermanSprite2};
OamAttr *sTrmpPuffEnglish[3] = {sTrmpPuffEnglishSprite0, sTrmpPuffEnglishSprite1, sTrmpPuffEnglishSprite2};
OamAttr *sTrmpPuffSpanish[3] = {sTrmpPuffSpanishSprite0, sTrmpPuffSpanishSprite1, sTrmpPuffSpanishSprite2};
OamAttr *sTrmpPuffFrench[3] = {sTrmpPuffFrenchSprite0, sTrmpPuffFrenchSprite1, sTrmpPuffFrenchSprite2};

extern OamAttr *sMgTextSpritesEnglish[];

extern OamAttr *sMgTextSpritesSpanish[];

extern OamAttr *sMgTextSpritesFrench[];

extern OamAttr *sMgTextSpritesGerman[];

extern OamAttr *sMgTextSpritesItalian[];

/* Data owned by the same original TU. */
BaseSpawnInfo<dScMgTrampoline_c> g_profile_MG_TRAMPOLINE = {
    dScMgTrampoline_c_classInit,
    0x180,
    0x180,
};

int sTrmpNcgByLanguage[] = {0x107, 0x109, 0x104, 0x105, 0x106};

OamAttr **sTrmpTextSpritesByLanguage[] = {sMgTextSpritesEnglish, sMgTextSpritesSpanish,
                                          sMgTextSpritesFrench, sMgTextSpritesGerman,
                                          sMgTextSpritesItalian};

OamAttr **sTrmpPuffXByLanguage[] = {sTrmpPuffEnglish, sTrmpPuffSpanish, sTrmpPuffFrench,
                                    sTrmpPuffGerman, sTrmpPuffItalian};

TrmpScorePopup::TrmpScorePopup() {}

/* `new dScMgTrampoline_c` reproduces it: the inline dScMgD3DBase_c
   constructor, then this class's vtable, the three element arrays and the
   door mark's clear. */
dScMgTrampoline_c *dScMgTrampoline_c_classInit(void) {
    return new dScMgTrampoline_c;
}

void dScMgTrampoline_c::InitDisplay() {
    void *bgChar, *bgScr, *bgPltt, *objChar, *objPltt;
    volatile u16 fill;

    bgChar = LoadFile(ASSET_D_2D_MG_BG_TRAMPOLINE_NCG_BIN);
    bgScr = LoadFile(ASSET_D_2D_MG_BG_TRAMPOLINE_NSC_BIN);
    bgPltt = LoadFile(ASSET_D_2D_MG_BG_TRAMPOLINE_NCL_BIN);
    objChar = LoadFile(sTrmpNcgByLanguage[GetGameLanguage()]);
    objPltt = LoadFile(ASSET_D_2D_MG_TRAMPOLINE_NCL_BIN);

    G2_SetBG2Priority(2); /* behind BG3 (priority 1) */
    G2_SetBG2ControlText(GX_BG_SCRSIZE_TEXT_256x512, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x8800,
                         GX_BG_CHARBASE_0x10000);
    G2_BG2Mosaic(0);

    {
        char *dst = (char *)G2_GetBG2CharPtr();
        fill = 0;
        MIi_CpuClear16(fill, dst, TRMP_BG2_CHAR_CLEAR_BYTES);
    }
    DecompressLZ16(bgChar, ((char *)G2_GetBG2CharPtr() + TRMP_BG2_CHAR_CLEAR_BYTES));
    DecompressLZ16(bgScr, (void *)G2_GetBG2ScrPtr());
    GX_LoadBGPltt(bgPltt, TRMP_BG_PLTT_OFFSET, TRMP_PLTT_BYTES);

    G2_SetBG3Priority(1);
    G2_SetBG3ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x9800,
                         GX_BG_CHARBASE_0x18000);
    G2_BG3Mosaic(0);

    DecompressLZ16(objChar, G2_GetOBJCharPtr());
    GX_LoadOBJPltt(objPltt, 0, TRMP_PLTT_BYTES);

    Deallocate(bgChar);
    Deallocate(bgScr);
    Deallocate(bgPltt);
    Deallocate(objChar);
    Deallocate(objPltt);

    InitBrush(TRMP_BRUSH_LAYER);
}

/* Slot 0. Sets up the two cameras and the fog, then ends with a virtual
 * call to StartRound(-1), the scene's reset hook. */
s32 dScMgTrampoline_c::InitResources() {
    s32 fov;

    this->mScrollY = TRMP_START_SCROLL_Y;
    this->mScrollTargetY = this->mScrollY;
    InitDisplay();
    gMainScreenLayers =
        DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG2 | DISPLAY_LAYER_BG3 | DISPLAY_LAYER_OBJ;
    G3X_SetFog(false, 0, 2, 0x1000); /* fog off; slope 2, offset 0x1000 kept for when it is enabled */
    REG_DISP3DCNT = (REG_DISP3DCNT & ~0x3000) | 8; /* set bit 3 (alpha blending), clear bits 12-13 (the RDLINES underflow and RAM overflow flags) */
    InitialiseVramGlobals();
    G2_SetBG0Priority(1);
    fov = FX_Div(FX32_CONST(192), FX_SinCosTable_[128 * 2]); /* sine of 11.25 deg: entry 128 of the 4096-entry table, two fx32 per entry */
    this->mCameras[0].mLookAt.x = 0;
    this->mCameras[0].mLookAt.y = -FX32_CONST(100);
    this->mCameras[0].mLookAt.z = 0;
    this->mCameras[0].mPos.x = 0;
    this->mCameras[0].mPos.y = 0;
    this->mCameras[0].mPos.z = fov;
    this->mCameras[0].mFovAngle = DEG(5.625);
    Camera_UpdateMatrices(&mCameras[0]);
    this->mCameras[1].mLookAt.x = 0;
    this->mCameras[1].mLookAt.y = FX32_CONST(130);
    this->mCameras[1].mLookAt.z = 0;
    this->mCameras[1].mPos.x = 0;
    this->mCameras[1].mPos.y = 0;
    this->mCameras[1].mPos.z = fov;
    this->mCameras[1].mFovAngle = DEG(5.625);
    Camera_UpdateMatrices(&mCameras[1]);
    if (Trmp3DMario_InitPool((unsigned char *)mMarios, TRMP_NUM_MARIOS) == 0)
        return 0;
    mScorePopups->TrmpFx_InitPool(TRMP_NUM_SCORE_POPUPS);
    TrmpLine::LoadTextures();
    Mg_SetTopScreenYOffset(TRMP_TOP_SCREEN_Y_OFFSET);
    StartRound(-1);
    return 1;
}
void TrmpLine_ClearAll(u32);

/* The stylus origin (0, 0) a round starts from. StartRound copies the whole
   pair into mTouchStart and mTouch, and the two struct copies are what keep
   retail's second pair of reads (field-by-field halfword copies would be
   folded into one). */
extern Vec2s gShort2Zero;

void dScMgTrampoline_c::StartRound(int /* arg */) {
    volatile unsigned short fill;
    int heightMix;

    G2_SetBlendAlpha(1, 0x3e /* second target: BG1-BG3, OBJ and the backdrop */, TRMP_BLEND_EV, TRMP_BLEND_EV);

    mTouchStart = gShort2Zero;
    mTouch = gShort2Zero;

    sTrmpAnyOnLedge[0] = 0;
    mLevel = 0;
    if (mLevel > FX32_CONST(2.4409179688))
        mLevel = FX32_CONST(2.4409179688);
    /* mLevel is u32 on dScMgBase_c (dScMg3DEsp_c's evidence). This function
       divides and takes a remainder of it, where signedness IS codegen -- it
       reads the field SIGNED, which is what this header used to declare
       locally. Cast at the use site rather than retype the shared base. */
    heightMix = (((s32)mLevel % TRMP_LEVELS_PER_HEIGHT_CYCLE) << 12) / (TRMP_LEVELS_PER_HEIGHT_CYCLE - 1);
    mScrollY = FX_MUL(FX32_ONE - heightMix, TRMP_START_SCROLL_Y) + FX_MUL(heightMix, TRMP_MAX_SCROLL_Y);
    mScrollTargetY = mScrollY;
    mScrollHoldTimer = 0;
    Trmp3DMario_ResetAll(mLevel, mScrollY);

    TrmpLine::ClearAll(mLevel);
    TrmpFx_ClearAll();
    Puff_ClearAll(0, sTrmpPuffXByLanguage[GetGameLanguage()]);

    mDoorMark.Hide();

    mInputEnabled = 0;
    mRoundOver = 0;
    mDoorSwitchTimer = RAND_FX_SCALE(TRMP_DOOR_SWITCH_FRAMES) + TRMP_DOOR_SWITCH_FRAMES;
    mDoorBlinkTimer = 0;
    mDoorBlinkPhase = 1;
    mArrow1X = 0;
    mArrow2X = 0;

    SetDoorSide(0);

    {
        char *dst = (char *)G2_GetBG3CharPtr();
        fill = 0;
        MIi_CpuClear16(fill, dst, TRMP_BG3_CHAR_CLEAR_BYTES);
    }

    BeginIntro();
}

/* dScMgTrampoline_c::CanEndState, from its vtable slot. */
int dScMgTrampoline_c::CanEndState(int /* mode */) {
    Puff_ClearAll(0, sTrmpPuffXByLanguage[GetGameLanguage()]);
    return 1;
}

void dScMgTrampoline_c::BeginIntro() {
    short startX;
    short startY;

    mTimer = TRMP_PHASE_FRAMES;
    startX = sTrmpStartTouchX;
    mTouchStart.x = startX;
    startY = sTrmpStartTouchY;
    mTouchStart.y = startY;
    mTouch.x = startX;
    mTouch.y = startY;
    mDragSoundHandle = 0;
    mState = &dScMgTrampoline_c::StateIntro;
}

void dScMgTrampoline_c::StateIntro() {
    int counter;

    TrmpLine::UpdateAll();
    mTimer -= 1;
    counter = mTimer;

    if (counter == 0) {
        if (mPromptBlinkCount == 0) {
            mPromptEnabled = 1;
            mPromptBlinkCount = 1;
            mPromptBlinkTimer = 0;
        }

        {
            int dst = (int)G2_GetBG3CharPtr();
            volatile u16 fill = 0;
            MIi_CpuClear16(fill, (char *)dst, TRMP_BG3_CHAR_CLEAR_BYTES);
        }

        TrmpLine::CreateStartLineT1();
        PlayBank2AtScreenX(NCS_SE_MGS_TRPOL2, FX32_CONST(8) /* x = 8 px, 20.12 */);
        BeginPlay();
        return;
    }

    {
        int t = FX_Div(counter << 12, FX32_CONST(90));
        /* Kept volatile: the ROM spills the previous point to the stack
           across the random draw; plain locals DIFF (measured 2026-11-08).
           Re-measured 2026-11-16 (#821 r22): a whole-struct copy
           `Vec2s prev = mTouch` keeps the stack slot but loads it with
           ldrh, not ldrsh (10/104); member-wise Vec2s, s16[2] (assigned
           or brace-initialised) and (&prev)->x are all kept in registers.
           Kept (#821 r79): `const Vec2s prev = mTouch`, `Vec2s prev(mTouch)`
           and the copy's fields cast back to s16 are 10 words off (ldrh);
           the copy taken before the FX_Div is 0x1a4. */
        volatile s16 prevX = mTouch.x;
        volatile s16 prevY = mTouch.y;
        int penX = sTrmpStartTouchX * t + sTrmpIntroFromX * (FX32_CONST(1.0) - t);

        mTouch.x = (s16)(penX >> 12);
        mTouch.y = sTrmpStartTouchY;

        mTouch.y += ((RAND_FX() - FX32_CONST(0.5)) << 2) >> 12;

        Mg_DrawLine(prevX, prevY, mTouch.x, mTouch.y, TRMP_STROKE_COLOUR, TRMP_STROKE_WIDTH);

        mDragSoundHandle =
            Sound_KeepLoopingWithTrackParams(mDragSoundHandle, NCS_SEQARC_SYSTEM, NCS_SE_MGS_MAKETRP, TRMP_DRAG_SOUND_TRACK, 0, ScreenXToPan(penX), 0, 0);
    }
}

void dScMgTrampoline_c::BeginPlay() {
    mTimer = TRMP_PLAY_START_FRAMES;
    mInputEnabled = 1;
    mDoorMark.Show(mDoorSide);
    mDragSoundHandle = 0;
    Sound::PlayBank2_2D(NCS_SE_MGS_GOLDOR);
    mState = &dScMgTrampoline_c::StatePlay;
}

void dScMgTrampoline_c::UpdateScroll() {
    int level = sTrmpComboCount / TRMP_COMBO_PER_LEVEL;
    int oldLevel = mLevel;
    Trmp3DMario_SetSpawnHeight(mScrollY);
    Trmp3DMario_SetTuning((level << 8) + FX32_CONST(1));
    if (oldLevel != level) {
        mLevel = level;
        if (mLevel > FX32_CONST(2.4409179688))
            mLevel = FX32_CONST(2.4409179688);
        if (mScrollTargetY < DEG(0.44)) {
            mScrollHoldTimer = TRMP_SCROLL_HOLD_FRAMES;
            Sound::PlayBank2_2D(NCS_SE_MGS_TGRNDUP);
        }
    }
    if (ApproachLinear(mScrollHoldTimer, 0, 1) != 0) {
        if (mScrollY == mScrollTargetY) {
            int target;
            mScrollTargetY = (level << 3) + FX32_CONST(0.0078125);
            target = mScrollTargetY;
            if (target > TRMP_MAX_SCROLL_Y)
                target = TRMP_MAX_SCROLL_Y;
            mScrollTargetY = target;
        }
        ApproachLinear(mScrollY, mScrollTargetY, TRMP_SCROLL_SPEED);
        mScrollOffsetY = 0;
    } else {
        mScrollOffsetY = (mScrollHoldTimer & 2) >> 1; /* 1 px shake, toggling every 2 frames */
    }
}

void dScMgTrampoline_c::StatePlay() {
    int oldCombo = sTrmpComboCount;
    TrmpLine::UpdateAll();
    Trmp3DMario_UpdateAll();
    if (sTrmpComboCount > oldCombo) {
        if (sTrmpComboCount == TRMP_PROMPT_COMBO)
            mPromptEnabled = 0;
    }
    UpdateScroll();

    if (sTrmp3DLives == 0) {
        mInputEnabled = 0;
        BeginResults();
    } else {
        if (ApproachLinear(mTimer, 0, 1)) {
            if (sTrmpComboCount >= TRMP_FULL_COMBO || sTrmpMariosInPlay < TRMP_MIN_MARIOS) {
                int i;
                for (i = 0; i < TRMP_NUM_MARIOS; i++) {
                    if (Trmp3DMario_IsOffstage(&mMarios[i])) {
                        mMarios[i].Trmp3DMario_EnterWalkIn();
                        break;
                    }
                }
            }
            mTimer = TRMP_MARIO_INTERVAL_FRAMES;
            {
                int speedUp = sTrmpComboCount * 2; /* 2 frames shaved per combo */
                if (speedUp > TRMP_MARIO_INTERVAL_SPEEDUP)
                    speedUp = TRMP_MARIO_INTERVAL_SPEEDUP;
                mTimer -= speedUp;
            }
        }
    }

    if (sTrmpAnyOnLedge[0] == 0) {
        if (ApproachLinear2(mDoorSwitchTimer, 0, 1)) {
            if (GetDoorSide()) {
                SetDoorSide(0);
                mDoorMark.Show(mDoorSide);
            } else {
                SetDoorSide(1);
                mDoorMark.Show(mDoorSide);
            }
            Sound::PlayBank2_2D(NCS_SE_MGS_GOLDOR);
            {
                unsigned int rnd = RandomIntInternal(&gActorRng.value) & 0x7fffffff; /* 31-bit random */
                int scaled = (rnd >> 19) * TRMP_DOOR_SWITCH_FRAMES;
                mDoorSwitchTimer = (s16)((scaled >> 12) + TRMP_DOOR_SWITCH_FRAMES);
                mDoorBlinkTimer = 0;
                mDoorBlinkPhase = 1;
            }
        }
    }

    if (mDoorSwitchTimer <= TRMP_DOOR_BLINK_START) {
        if (ApproachLinear2(mDoorBlinkTimer, 0, 1)) {
            mDoorBlinkTimer = TRMP_DOOR_BLINK_FRAMES;
            if (mDoorBlinkPhase != 0)
                mDoorBlinkPhase = 0;
            else
                mDoorBlinkPhase = 1;
        }
    }

    if (mDoorSide != 0) {
        ApproachLinear(mArrow1X, 0, 1);
        ApproachLinear(mArrow2X, TRMP_ARROW_REST_X, 1);
    } else {
        ApproachLinear(mArrow1X, TRMP_ARROW_REST_X, 1);
        ApproachLinear(mArrow2X, 0, 1);
    }
}

void dScMgTrampoline_c::BeginResults() {
    Trmp3DMario_StartAll();
    mTimer = TRMP_PHASE_FRAMES;
    mState = &dScMgTrampoline_c::StateResults;
}

void dScMgTrampoline_c::StateResults() {
    Trmp3DMario_UpdateAll();
    if (ApproachLinear(mTimer, 0, 1) == 0)
        return;
    if (Trmp3DMario_CountFinished() == 0)
        return;
    Mg_SetSharedState(MG_STATE_GAME_OVER);
    mPromptEnabled = 0;
    mTimer = TRMP_EXIT_WAIT_FRAMES;
    mState = &dScMgTrampoline_c::StateWaitExit;
}

void dScMgTrampoline_c::StateWaitExit() {
    int slot, tapped;
    mTimer -= 1;
    if (mTimer != 0) {
        slot = gActivePlayerSlot;
        tapped = 0;
        if (gTouchInfo[slot].held != 0 && gTouchInfo[slot].edge != 0)
            tapped = 1;
        if (tapped == 0)
            return;
    }
    {
        int dst;
        volatile unsigned short fill;
        dst = (int)G2_GetBG3CharPtr();
        fill = 0;
        MIi_CpuClear16(fill, (char *)dst, TRMP_BG3_CHAR_CLEAR_BYTES);
    }
    mRoundOver = 1;
    mState = &dScMgTrampoline_c::StateDone;
}

void dScMgTrampoline_c::StateDone() {}

s16 dScMgTrampoline_c::GetDoorSide() {
    return mDoorSide;
}

void dScMgTrampoline_c::SetDoorSide(short value) {
    sTrmpGoalRow[0] = value;
    mDoorSide = value;
}

void dScMgTrampoline_c::UpdateTouchInput() {
    int slot;
    int edge;

    if (mInputEnabled == 0) {
        mTouching = 0;
        return;
    }

    slot = gActivePlayerSlot;
    edge = (gTouchInfo[slot].held != 0 && gTouchInfo[slot].edge != 0);
    if (edge) {
        mTouch.x = gTouchInfo[slot].x;
        mTouchStart.x = mTouch.x;
        mTouch.y = gTouchInfo[slot].y;
        mTouchStart.y = mTouch.y;
        mTouching = 1;
        mDragSoundHandle = 0;
    }

    if (mTouching != 1)
        return;

    slot = gActivePlayerSlot;
    if (gTouchInfo[slot].held != 0) {
        Mg_DrawLine(mTouch.x, mTouch.y, gTouchInfo[slot].x, gTouchInfo[slot].y, TRMP_STROKE_COLOUR, TRMP_STROKE_WIDTH_FINE);
        slot = gActivePlayerSlot;
        mTouch.x = gTouchInfo[slot].x;
        mTouch.y = gTouchInfo[slot].y;
        mDragSoundHandle =
            Sound_KeepLoopingWithTrackParams(mDragSoundHandle, NCS_SEQARC_SYSTEM, NCS_SE_MGS_MAKETRP, TRMP_DRAG_SOUND_TRACK, 0, ScreenXToPan(mTouch.x << 12), 0, 0);
    } else {
        edge = (gTouchInfo[slot].held == 0 && gTouchInfo[slot].edge != 0);
        if (edge != 0) {
            mTouchReleased = 1;
        }
    }
}

/* Slot 6. The field at 0x5004 is a pointer to member function: the current
 * state, one of the five State functions. The header keeps it as two raw
 * words, so it is cast to dScMgTrampoline_c::State here to dispatch. */
s32 dScMgTrampoline_c::Behavior() {
    int saved = sTrmpComboCount;
    TrmpFx_UpdateAll();
    (this->*mState)();
    UpdateTouchInput();
    mDoorMark.Update();
    if (saved != sTrmpComboCount)
        Mg_SubmitScore(sTrmpComboCount);
    return 1;
}

/* Draws the three miss icons, the two door arrows, and the flashing mark.
   The arrows slide in mArrow1X / mArrow2X; mDoorBlinkPhase picks the frame
   on the lit side. */
s32 dScMgTrampoline_c::Render() {
    int lives;
    int iconX;
    int i;
    int side;
    int door0Frame, door1Frame;
    int rowY;

    mDoorMark.Render(mScrollY);
    TrmpFx_DrawAll();

    if (mDrawSubScreen == 1) {
        lives = sTrmp3DLives;
        iconX = TRMP_LIFE_ICON_X;
        for (i = 0; i < TRMP_MAX_LIVES; i++) {
            if (i >= lives) {
                int language = GetGameLanguage();
                DrawOamSprite(sTrmpTextSpritesByLanguage[language][1], iconX, TRMP_LIFE_ICON_Y, 0);
            } else {
                RenderOamMainScreen(sTrmpLifeIconSprite, iconX, TRMP_LIFE_ICON_Y, -1, -1);
            }
            iconX += TRMP_LIFE_ICON_STEP;
        }
    }

    Mg_DrawTopRightCounter(sTrmpComboCount, 4 /* digits */);

    side = mDoorSide;
    door0Frame = 1;
    door1Frame = 1;
    if (side == 0) {
        if (mDoorBlinkPhase != 0)
            door0Frame = 0;
    }
    if (side != 0) {
        if (mDoorBlinkPhase != 0)
            door1Frame = 0;
    }

    rowY = sTrmpRowScreenY[0] - (mScrollY + mScrollOffsetY);
    Mg_RenderSpriteBoth(sTrmpArrowSprite, mArrow1X + TRMP_SIGN_X, rowY, -1, TRMP_SIGN_PRIORITY);
    Mg_RenderSpriteBoth(sTrmpDoorSignSprites[door0Frame], TRMP_SIGN_X, rowY - TRMP_SIGN_ABOVE_ARROW, -1, TRMP_SIGN_PRIORITY);

    rowY = sTrmpRowScreenY[1] - (mScrollY + mScrollOffsetY);
    Mg_RenderSpriteBoth(sTrmpArrowSprite, mArrow2X + TRMP_SIGN_X, rowY, -1, TRMP_SIGN_PRIORITY);
    Mg_RenderSpriteBoth(sTrmpDoorSignSprites[door1Frame], TRMP_SIGN_X, rowY - TRMP_SIGN_ABOVE_ARROW, -1, TRMP_SIGN_PRIORITY);

    if (mRoundOver == 0) {
        Trmp3DMario_DrawAll();
        TrmpLine::DrawAll();
    }
    return 1;
}

/* Slot 3. */
s32 dScMgTrampoline_c::CleanupResources() {
    Mg_CommitRecords();
    return 1;
}

/* dScMgTrampoline_c::OnGraphCallback2, from its vtable slot. */
int dScMgTrampoline_c::OnGraphCallback2() {
    if (!dScMgD3DBase_c::OnGraphCallback2())
        return 0;
    if (mMenuOpen == 0) {
        if (mDrawSubScreen == 0) {
            gMainScreenLayers &= ~DISPLAY_LAYER_BG3;
            SetBg2Offset(0, mScrollY + mScrollOffsetY);
            G2_SetBG2Offset(0, mScrollY + mScrollOffsetY);
        } else {
            gMainScreenLayers |= DISPLAY_LAYER_BG3;
            SetBg2Offset(0, mScrollY + DEG(1.0546875) + mScrollOffsetY + Mg_GetTopScreenYOffset());
            G2_SetBG2Offset(0, mScrollY + TRMP_BG2_BASE_Y + mScrollOffsetY + Mg_GetTopScreenYOffset());
        }
    }
    return 1;
}

/* dScMgTrampoline_c::OnGraphCallback3, from its vtable slot. */
int dScMgTrampoline_c::OnGraphCallback3() {
    return dScMgD3DBase_c::OnGraphCallback3() != 0;
}

/* dScMgTrampoline_c::OnGraphCallback0, from its vtable slot. */
int dScMgTrampoline_c::OnGraphCallback0() {
    volatile u16 fill;
    Vec2s from;
    Vec2s to;
    s16 startX;
    int dst;

    if (!dScMgBase_c::OnGraphCallback0())
        return 0;

    if (gSceneFader->IsAtStart()) {
        sTrmpTouchBlocked = 0;
    } else if (gSceneFader->IsBetweenStartAndEnd()) {
        sTrmpTouchBlocked = 1;
    }

    if (sTrmpTouchBlocked != 0)
        return 0;

    if (mMenuOpen != 0)
        return 0;

    if (mTouchReleased != 0) {
        startX = mTouchStart.x;
        if ((startX < TRMP_EDGE_LEFT && mTouch.x < TRMP_EDGE_LEFT) || (startX > TRMP_EDGE_RIGHT && mTouch.x > TRMP_EDGE_RIGHT)) {
            Sound_PlayBank2_2D(NCS_SE_SYS_BUZZER);
        } else {
            from = mTouchStart;
            to = mTouch;
            if (TrmpLine::Create(&from.x, &to.x)) {
                PlayBank2AtScreenX(NCS_SE_MGS_TRPOL2, (mTouchStart.x + mTouch.x) << 11);
            } else {
                Sound_PlayBank2_2D(NCS_SE_SYS_BUZZER);
            }
        }
        dst = (int)G2_GetBG3CharPtr();
        fill = 0;
        MIi_CpuClear16(fill, (char *)dst, TRMP_BG3_CHAR_CLEAR_BYTES);
        mTouching = 0;
        mTouchReleased = 0;
    }
    return 1;
}

void dScMgTrampoline_c::InitBrush(int layer) {
    volatile unsigned short t0;
    volatile unsigned short t1;
    int tile = 0x7000; /* screen entry: palette 7, tile 0 */
    char *scrPtr;
    char *charPtr;
    int i;

    mBrushOnMain = 1;
    mBrushLayer = layer;

    switch (mBrushLayer) {
    case MG_BRUSH_BG0:
        scrPtr = (char *)G2_GetBG0ScrPtr();
        charPtr = (char *)G2_GetBG0CharPtr();
        break;
    case MG_BRUSH_BG1:
        scrPtr = (char *)G2_GetBG1ScrPtr();
        charPtr = (char *)G2_GetBG1CharPtr();
        break;
    case MG_BRUSH_BG2:
        scrPtr = (char *)G2_GetBG2ScrPtr();
        charPtr = (char *)G2_GetBG2CharPtr();
        break;
    case MG_BRUSH_BG3:
        scrPtr = (char *)G2_GetBG3ScrPtr();
        charPtr = (char *)G2_GetBG3CharPtr();
        break;
    default:
        return;
    }

    for (i = 0; i < TRMP_BRUSH_SCREEN_TILES; i++) {
        t0 = tile;
        MIi_CpuClear16(t0, scrPtr, sizeof(u16));
        tile = (unsigned short)(tile + 1);
        scrPtr += sizeof(u16);
    }

    t1 = 0;
    MIi_CpuClear16(t1, charPtr, TRMP_BG3_CHAR_CLEAR_BYTES);
    GX_LoadBGPltt(sTrmpBrushPltt, TRMP_BRUSH_PLTT_OFFSET, TRMP_BRUSH_PLTT_BYTES);
}

/* Kept for PaintSquare: see the file comment above for why it reaches the
   whole TU instead of just that function. Kept (#821 r79): y recomputed
   from the row counter and the inner loop as a do-while are 0x180, a
   tile local 0x188, against 0x170. */
#pragma opt_loop_invariants off

/* Slot 34, the brush stamp. dScMgD3DBase_c does not override this slot,
   so each trampoline class has its own; they differ only in the shape
   table (sTrmpBrushWord here, _02142f78 in dScMgTrampoline2_c).
   bgLayer (+0x6c, in the base padding) picks the character base. No
   wrapped-region branch: a 3D minigame owns the top screen. */
void dScMgTrampoline_c::PaintSquare(int cx, int cy, int colour, int size) {
    int half;
    int left;
    int j;
    int x;
    int *addr;
    int i;
    int y;

    half = size / 2;
    j = 0;
    if (j < size) {
        y = cy - half;
        left = cx - half;
        do {
            for (i = 0; i < size; i++) {
                x = i + left;
                if (x >= 0 && x < TRMP_SCREEN_W) {
                    if (y >= 0 && y < TRMP_SCREEN_H) {
                        void *charBase;
                        switch (mBrushLayer) {
                        case MG_BRUSH_BG0:
                            charBase = G2_GetBG0CharPtr();
                            break;
                        case MG_BRUSH_BG1:
                            charBase = G2_GetBG1CharPtr();
                            break;
                        case MG_BRUSH_BG2:
                            charBase = G2_GetBG2CharPtr();
                            break;
                        case MG_BRUSH_BG3:
                            charBase = (void *)G2_GetBG3CharPtr();
                            break;
                        default:
                            return;
                        }

                        addr =
                            (int *)((char *)charBase + ((x / 8) + (y / 8) * 32) * 32 + (y & TRMP_TILE_COORD_MASK) * 4 /* 4bpp tile row address: 32 tiles per row, 32 bytes per tile, 4 bytes per pixel row */);

                        MIi_CpuCopy32(addr, sTrmpBrushWord, TRMP_BRUSH_ROW_BYTES);
                        /* Kept as `-1 ^`: the `~` spelling DIFFs here (measured 2026-11-08). */
                        sTrmpBrushWord[0] = (sTrmpBrushWord[0] & (-1 ^ (TRMP_PIXEL_MASK << ((x & TRMP_TILE_COORD_MASK) * 4)))) | /* 8 pixels of 4 bits per tile row */
                                            (colour << ((x & TRMP_TILE_COORD_MASK) * 4));
                        MIi_CpuCopy32(sTrmpBrushWord, addr, TRMP_BRUSH_ROW_BYTES);
                    }
                }
            }
            y++;
            j++;
        } while (j < size);
    }
}

void TrmpScorePopup::TrmpFx_InitPool(int count) {
    sTrmpFxPool = this;
    sTrmpFxCount = count;
}

/* .c-derived member: C linkage for the whole block */
void TrmpFx_Spawn(int x, int y) {
    int i;
    for (i = sTrmpFxCount - 1; i >= 0; i--) {
        if (sTrmpFxPool[i].active == 0) {
            sTrmpFxPool[i].Spawn(x, y);
            return;
        }
    }
}

/* .c-derived member: C linkage for the whole block */
void TrmpFx_ClearAll(void) {
    int i;
    for (i = 0; i < sTrmpFxCount; i++) {
        sTrmpFxPool[i].active = 0;
    }
    sTrmpFxList = 0;
}

/* .c-derived member: C linkage for the whole block */
void TrmpFx_UpdateAll(void) {
    int i;
    for (i = 0; i < sTrmpFxCount; i++) {
        sTrmpFxPool[i].Update();
    }
}

/* .c-derived member: C linkage for the whole block */
void TrmpFx_DrawAll(void) {
    TrmpScorePopup *node = sTrmpFxList;
    if (node == 0)
        return;
    do {
        node->Render();
        node = node->next;
    } while (node != 0);
}

void TrmpScorePopup::TrmpFx_Link() {
    TrmpScorePopup *node;
    next = sTrmpFxList;
    sTrmpFxList = this;
    node = next;
    int targetY = y - FX32_CONST(16);
    while (node) {
        node->targetY = targetY;
        node = node->next;
        targetY -= FX32_CONST(16);
    }
}

void TrmpScorePopup::TrmpFx_Unlink() {
    TrmpScorePopup *prev = sTrmpFxList;
    if (prev == this) {
        sTrmpFxList = next;
        return;
    }
    TrmpScorePopup *cur = prev->next;
    while (cur) {
        if (cur == this) {
            prev->next = next;
            return;
        }
        prev = cur;
        cur = cur->next;
    }
}

/* Fills a slot with fixed parameters and tail-calls TrmpFx_Link. */
void TrmpScorePopup::Spawn(int y, int number) {
    x = FX32_CONST(272);
    this->y = y;
    speed.x = -FX32_CONST(4);
    speed.y = 0;
    targetX = FX32_CONST(192);
    targetY = y;
    life = TRMP_POPUP_LIFE_FRAMES;
    active = 1;
    this->number = number;
    this->TrmpFx_Link();
}

void TrmpScorePopup::Update() {
    if (active == 0) {
        return;
    }
    if (ApproachLinear2(life, 0, 1)) {
        this->TrmpFx_Unlink();
        active = 0;
    }
    x += speed.x;
    ApproachLinear(y, targetY, FX32_CONST(1.5));
    speed.Scale(FX32_CONST(0.9375));
}

void TrmpScorePopup::Render() {
    if (active == 0)
        return;
    Mg_DrawBigNumber(x >> 12, y >> 12, number, -1, -1, 0, 0);
}

void dScMgTrampoline_DoorMark::Init() {
    active = 0;
    shown = 0;
}

void dScMgTrampoline_DoorMark::Hide() {
    active = 0;
    shown = 0;
}

void dScMgTrampoline_DoorMark::Show(int side) {
    row = (s16)side;
    timer = TRMP_DOOR_BLINK_START;
    shown = 1;
    active = 1;
    Sound::PlayBank2_2D(NCS_SE_MGS_GOLSIG);
}

void dScMgTrampoline_DoorMark::Update() {
    if (active == 0)
        return;
    if (ApproachLinear2(timer, 0, 1) != 0) {
        active = 0;
    }
    if (((timer / TRMP_DOOR_BLINK_FRAMES) & 1) != 0) {
        shown = 0;
    } else {
        shown = 1;
    }
}

void dScMgTrampoline_DoorMark::Render(int scrollY) {
    if (active == 0)
        return;
    if (shown == 0)
        return;
    Mg_RenderSpriteBoth(sTrmpRowMarkerSprite, TRMP_ROW_MARKER_X, sTrmpRowScreenY[row] - scrollY - TRMP_ROW_MARKER_DY, -1, -1);
}

TrmpScorePopup::~TrmpScorePopup() {}
