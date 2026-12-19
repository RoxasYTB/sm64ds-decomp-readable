//cpp
#define TRMP2_BG2_PRIORITY      2
#define TRMP2_BRUSH_LAYER       3 /* BG layer the lines are drawn on */
#define TRMP2_FOG_SHIFT         2 /* fog is off; the shift and offset are the usual defaults */
#define TRMP2_FOG_OFFSET        0x1000
#define TRMP2_HALF_FOV_INDEX    128 /* sin/cos table index of half the field of view, 11.25 degrees */
#define TRMP2_BLEND_EVA         0x2e /* G2_SetBlendAlpha arguments: the blended planes and the two coefficients */
#define TRMP2_BLEND_EV1         0x10
#define TRMP2_BLEND_EV2         0x10
#define TRMP2_INTRO_FRAMES      90
#define TRMP2_RESULTS_FRAMES    90
#define TRMP2_EXIT_FRAMES       180
#define TRMP2_WAVE_DELAY        120 /* frames between two item waves */
#define TRMP2_FIRST_SCORE_GATE  1000
#define TRMP2_LINE_WIDTH        2 /* Mg_DrawLine width and colour of the line being drawn */
#define TRMP2_LINE_COLOUR_INTRO 0xc
#define TRMP2_LINE_COLOUR       4
#define TRMP2_DRAG_SOUND_TRACKS 2
#define TRMP2_BRUSH_ROW_BYTES   4   /* one tile row: 8 pixels of 4 bits */
#define TRMP2_PIXEL_MASK        0xf /* one 4-bit pixel */
#define TRMP2_NUM_LIVES         3
#define TRMP2_SCREEN_W         256
#define TRMP2_LIVES_X           0x6e /* x of the first life icon, px; 4 less in Spanish and Italian */
#define TRMP2_LIVES_X_SHIFT     4
#define TRMP2_LIVES_Y           12
#define TRMP2_LIVES_PITCH       0x12
#define TRMP2_SCORE_DIGITS      6
#define TRMP2_TUNING_PER_TEN    64 /* Trmp2Mario_SetTuning: 64 more per ten items hit, on top of 1.0 */
#define TRMP2_ITEMS_FOR_PROMPT  3
#define TRMP2_NUM_SCORE_GATES   4
#define TRMP2_NUM_PATTERNS      6 /* scripted waves; after them the waves are drawn at random */
#define TRMP2_RANDOM_WAVE_STEPS 4
#define TRMP2_NUM_KINDS         11 /* item positions a random wave can use */
#define TRMP2_RARE_KIND_A       7
#define TRMP2_RARE_KIND_B       10
#define TRMP2_MAX_WAVE_ITEMS    7
#define TRMP2_EDGE_MARGIN       0x18 /* px: a line may not start and end within this strip of the same screen edge */
#define TRMP2_ARROW_SCALE       0xA00
#define TRMP2_EMIT_PARTICLE_LIFE 0xf0
#define TRMP2_BRUSH_FIRST_TILE  0x7000
#define TRMP2_TILE_ROW_BYTES    4  /* one pixel row of an 8x8 4-bit tile */
#define TRMP2_TILE_BYTES        32
#define TRMP2_TILES_PER_ROW     32
#define TRMP2_TILE_COORD_MASK   7   /* pixel coordinate within an 8x8 tile */
#define TRMP2_FIRST_SIDE_KIND   5   /* kinds 0-4 sit on the centre line, 5-10 on the left and right edges */
#define TRMP2_PIXEL_MASK        0xf

#include "dFdBrightness_c.h"
#include "nitro/hw/registers.h"
#include "nitro/gx/g3imm_light.h"
#include "nitro/gx/gx_bgcnt.h"
#include "nitro/gx/g2.h"
#include "nitro/gx/gx_load.h"
#include "math/Approach.h"
#include "nitro/fx/fx.h"
#include "nitro/gx/g3x.h"
#include "nitro/fx/fx_cp.h"
/* Runtime asset handles resolved through the overlay 0 file table. */
enum d_s_mg_trampoline2_AssetId {
    ASSET_D_2D_MG_BG_TRAMPOLINE_HARD_NCG_BIN = 0x00a2,
    ASSET_D_2D_MG_BG_TRAMPOLINE_HARD_NCL_BIN = 0x00a3,
    ASSET_D_2D_MG_BG_TRAMPOLINE_HARD_NSC_BIN = 0x00a4,
    ASSET_D_2D_MG_TRAMPOLINE_NCL_BIN = 0x0108,
    ASSET_MINI_STAR_BMD = 0x0219
};

#pragma opt_loop_invariants off
/* dScMgTrampoline2_c -- Trampoline Terror. Draw lines on the touch screen
 * so Mario can bounce through the shapes that drop in.
 *
 * Functions are in reverse ROM order; do not reorder.
 * opt_loop_invariants is off for the whole file. Measured 2026-11-06:
 * PaintSquare is the only function in the TU whose bytes move when
 * invariants are hoisted, and the setting still cannot be narrowed to it --
 * this TU leaves codegen deferred, so mwccarm reads the state at the end of
 * the file and an `on` placed after PaintSquare (or after the function
 * following it) puts hoisting back for PaintSquare as well.
 * Kept, re-measured (#821, 2026-11-16): without the pragma the other 41
 * functions still match and PaintSquare is 0x188 of 0x170 (hoisted
 * constants spill past the ROM's five stack words). dScMgTrampoline_c's
 * spelling of the same body 0x188; for loops with x and y as products of
 * the counters 0x184-0x18c; the layer read once before the loops 0x188.
 * The siblings in d_s_mg_trampoline.cpp and d_s_mg_teresa.cpp keep the
 * same pragma. Kept (#821 r79): y recomputed from the row counter, the
 * inner loop as a do-while and a row pointer are 0x180/0x180/0x18c.
 * TUBUILD CONFLICT
 * lines stay; the manifest pairs them.
 *
 * leftovers:
 * - 0x7acc has no matched read.
 * - The 0x78-element pool helpers stay free functions over char *; they
 *   read the record through Trmp2Spinner.h's view.
 * - TrmpItem's +0x1a8 array (five Vector2s, mUnusedVec) has no known role.
 */

#include "common.h"
#include "types.h"
#include "dScMgTrampoline2_c.h"
#include "SpawnInfo.h"
#include "SharedFilePtr.h"
#include "Particle__System.h"
#include "TrmpItem.h"
#include "TrmpLine.h"
#include "Trmp2Spinner.h"
#include "decl_common.h"
#include "dMgTrmplnShared.h"
#include "PlayerInput.h"
#include "Sound.h"
#include "math/MtxStack.h"
#include "LevelRng.h"
#include "nitro/mi/memory.h"
#include "math/CalcLib.h"
#include "sound_data.h"
#include "owner_language_ids.h"
extern const s16 FX_SinCosTable_[];


/* local: the ROM re-reads the slot byte at each use here, so keep the read volatile. */
#define TRMP2_POOL_MARIOS    5
#define TRMP2_POOL_ITEMS     10
#define TRMP2_POOL_POPUPS    10
#define TRMP2_POOL_SPINNERS  0x14
#define TRMP2_SPINNER_SIZE   0x78 /* sizeof(Trmp2Spinner) */
#define TRMP2_SPINNER_LIFE_FRAMES 240
#define TRMP2_MAX_LEVEL      9998
#define TRMP2_RAND_MASK      0x7fffffff /* RandomIntInternal result without the sign bit */

/* Screen: the brush layer is drawn on BG2, 4bpp, 8x8 tiles. */
#define TRMP2_SCREEN_W       0x100
#define TRMP2_SCREEN_H       0xc0
#define TRMP2_SCREEN_TILES   768 /* 32 x 24 tiles */
#define TRMP2_BG2_BYTES      0x6000
#define TRMP2_BG2_CHAR_OFFSET 0x4000
#define TRMP2_BG_PLTT_OFFSET 0x1a0
#define TRMP2_BG_PLTT_BYTES  0x60
#define TRMP2_OBJ_PLTT_BYTES 0x60
#define TRMP2_BRUSH_PLTT_OFFSET 0xe0
#define TRMP2_BRUSH_PLTT_BYTES  0x20
#define TRMP2_TOP_SCREEN_Y_OFFSET 0x10

#define ACTIVE_SLOT (gActivePlayerSlot)

/* The forward declarations below are local stand-ins for types that have
 * no header yet (issue #2497). */

struct BMD_File;

struct Vector3_16f;


struct Tbl {
    int a, b, c;
};

typedef unsigned char u8;

typedef unsigned short u16;

/* A scripted wave supplies one position and three parameters per item.
 * Positions are Q12; angles rotate the item's forward vector in the XY plane. */
struct Trampoline2WaveDef {
    int count;
    const VecFx32 *positions;
    const short *angles;
    const short *itemTypes;
    const short *motionTypes;
};

/* TUBUILD CONFLICT -- alternate body of struct 'dExtSimpleModel_c', from the legacy file for Trmp2Spinner_Destruct, NOT applied:
struct dExtSimpleModel_c { ~dExtSimpleModel_c(); };
*/

void Trmp2Spinner_Update(char *obj);
void Trmp2Spinner_Init(void *obj, int hitCount);
void Trmp2Spinner_SetModel(void *self);
int Trmp2_ColumnForKind(int kind);
unsigned short Trmp2_OccupancyBits(int column, int side);
int Trmp2_PickFaceA(int kind);
int Trmp2_PickFaceB(int kind);
dScMgTrampoline2_c *dScMgTrampoline2_c_classInit(void);

extern "C" {
extern void Trmp2Spinner_UpdateMatrix(char *c);
extern ModelFileA sTrmp2StarModelFile;
extern int sTrmp2SpinnerCount;
extern char *sTrmp2Spinners;
extern int sTrmp2BrushWord[];
extern const u16 sTrmp2BrushPltt[];
extern dFdBrightness_c *gSceneFader;
extern int sTrmp2TouchBlocked;
void Jump2Popup_UpdateAll(void);
extern const VecFx32 sTrmp2RandomSpawnPositions[];
extern int sTrmpItemsHit;
extern int sTrmp2Lives;
extern int sTrmp2Score;
extern int sTrmp2MarioCount;
extern int sTrmpItemsActive;
extern int sTrmp2ScoreGates[];
extern const Trampoline2WaveDef sTrmp2SpawnDefs[];
extern s16 sTrmp2IntroFromX;
extern s16 sTrmp2IntroToX;
extern s16 sTrmpStartTouchY;
extern short sTrmpStartTouchX;
/* The stylus origin (0, 0) a round starts from. StartRound copies the whole
   pair into mTouchStart and mTouch, and the two struct copies are what keep
   retail's second pair of reads (field-by-field halfword copies would be
   folded into one). */
extern Vec2s gShort2Zero;
extern u8 gMainScreenLayers;
extern void *LoadFile(int handle);
extern void DecompressLZ16(void *src, void *dst);
extern void Deallocate(void *ptr);
extern int sTrmp2NcgByLanguage[];
extern OamAttr *sTrmpPuffEnglish[];
extern OamAttr *sTrmpPuffSpanish[];
extern OamAttr *sTrmpPuffFrench[];
extern OamAttr *sTrmpPuffGerman[];
extern OamAttr *sTrmpPuffItalian[];
extern OamAttr *sMgTextSpritesEnglish[];
extern OamAttr *sMgTextSpritesSpanish[];
extern OamAttr *sMgTextSpritesFrench[];
extern OamAttr *sMgTextSpritesGerman[];
extern OamAttr *sMgTextSpritesItalian[];
/* Both callers use the existing ov006 helpers' void(void) contracts. The
 * unrelated daPly_c::St_Null_Init at the same RAM address belongs to ov002. */

/* Data owned by this production TU; the original TU grouping is inferred. */
int sTrmp2TouchBlocked = 1;
BaseSpawnInfo<dScMgTrampoline2_c> g_profile_MG_TRAMPOLINE2 = {
    dScMgTrampoline2_c_classInit,
    0x181,
    0x181,
};
Tbl sTrmp2SpinnerSpeeds = {0x600, 0xc00, 0xe00};

int sTrmp2ScoreGates[] = {1000, 5000, 10000, 20000};
OamAttr **sTrmp2PuffXByLanguage[] = {sTrmpPuffEnglish, sTrmpPuffSpanish, sTrmpPuffFrench,
                                     sTrmpPuffGerman, sTrmpPuffItalian};
int sTrmp2NcgByLanguage[] = {0x107, 0x109, 0x104, 0x105, 0x106};
OamAttr **sTrmp2TextSpritesByLanguage[] = {sMgTextSpritesEnglish, sMgTextSpritesSpanish,
                                           sMgTextSpritesFrench, sMgTextSpritesGerman,
                                           sMgTextSpritesItalian};
}

extern "C" void Mg_CommitRecords(void);
extern "C" int GetGameLanguage(void);
extern "C" void DrawOamSprite(OamAttr *attr, int x, int y, Matrix2x2 *mtx);
extern "C" void RenderOamMainScreen(OamAttr *a0, int a1, int a2, int a3, int a4);
int ScreenXToPan(int a);
int Sound_KeepLoopingWithTrackParams(int a, int b, int c, int d, int e, int f, int g, short h);

/* The three models, mTexAnim and mUnusedVec are all built before the
   empty body, in declaration order. */
TrmpItem::TrmpItem() {}

dScMgTrampoline2_c *dScMgTrampoline2_c_classInit(void) {
    return new dScMgTrampoline2_c;
}

void dScMgTrampoline2_c::InitDisplay() {
    void *objChar, *objPltt, *bgChar, *bgScr, *bgPltt;
    volatile u16 fill;

    objChar = LoadFile(sTrmp2NcgByLanguage[GetGameLanguage()]);
    objPltt = LoadFile(ASSET_D_2D_MG_TRAMPOLINE_NCL_BIN);
    bgChar = LoadFile(ASSET_D_2D_MG_BG_TRAMPOLINE_HARD_NCG_BIN);
    bgScr = LoadFile(ASSET_D_2D_MG_BG_TRAMPOLINE_HARD_NSC_BIN);
    bgPltt = LoadFile(ASSET_D_2D_MG_BG_TRAMPOLINE_HARD_NCL_BIN);

    G2_SetBG2Priority(TRMP2_BG2_PRIORITY);
    G2_SetBG2ControlText(GX_BG_SCRSIZE_TEXT_256x512, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x8800,
                         GX_BG_CHARBASE_0x10000);
    G2_BG2Mosaic(0);

    {
        char *dst = (char *)G2_GetBG2CharPtr();
        fill = 0;
        MI_CpuFill16(dst, fill, TRMP2_BG2_CHAR_OFFSET);
    }
    DecompressLZ16(bgChar, ((char *)G2_GetBG2CharPtr() + TRMP2_BG2_CHAR_OFFSET));
    DecompressLZ16(bgScr, G2_GetBG2ScrPtr());
    GX_LoadBGPltt(bgPltt, TRMP2_BG_PLTT_OFFSET, TRMP2_BG_PLTT_BYTES);

    G2_SetBG3Priority(1);
    G2_SetBG3ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x9800,
                         GX_BG_CHARBASE_0x18000);
    G2_BG3Mosaic(0);

    DecompressLZ16(objChar, G2_GetOBJCharPtr());
    GX_LoadOBJPltt(objPltt, 0, TRMP2_OBJ_PLTT_BYTES);

    Deallocate(bgChar);
    Deallocate(bgScr);
    Deallocate(bgPltt);
    Deallocate(objChar);
    Deallocate(objPltt);

    InitBrush(TRMP2_BRUSH_LAYER);
}

/* Vtable slot 0 (the name is inferred): load the screens, set up both
 * cameras and the object pools, then start a round through StartRound. */
s32 dScMgTrampoline2_c::InitResources() {
    s32 fov;

    InitDisplay();
    gMainScreenLayers =
        DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG2 | DISPLAY_LAYER_BG3 | DISPLAY_LAYER_OBJ;
    G3X_SetFog(false, 0, TRMP2_FOG_SHIFT, TRMP2_FOG_OFFSET);
    G3X_AlphaBlend(true);
    InitialiseVramGlobals();
    G2_SetBG0Priority(1);
    fov = FX_Div(FX32_CONST(192), FX_SinCosTable_[TRMP2_HALF_FOV_INDEX * 2]);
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
    if (Trmp2Mario_InitPool(mMarios, TRMP2_POOL_MARIOS) == 0)
        return 0;
    mScorePopups->TrmpFx_InitPool(TRMP2_POOL_MARIOS);
    TrmpLine::LoadTextures();
    TrmpItem::LoadAll((char *)mItems, TRMP2_POOL_ITEMS);
    Jump2Popup_InitPool((int)mPopups, TRMP2_POOL_POPUPS);
    sJump2PopupDigitBase = 0;
    Trmp2Spinner_LoadAll((int)mSpinners, TRMP2_POOL_SPINNERS);
    Mg_SetTopScreenYOffset(TRMP2_TOP_SCREEN_Y_OFFSET);
    StartRound(-1);
    return 1;
}

/* Vtable slot 18: reset the round. */
void dScMgTrampoline2_c::StartRound(int /* arg */) {
    G2_SetBlendAlpha(1, TRMP2_BLEND_EVA, TRMP2_BLEND_EV1, TRMP2_BLEND_EV2);

    mTouchStart = gShort2Zero;
    mTouch = gShort2Zero;

    mLevel = 0;
    if (mLevel > TRMP2_MAX_LEVEL)
        mLevel = TRMP2_MAX_LEVEL;

    Trmp2Mario_SetTuning(FX32_CONST(1));
    Trmp2Mario_ResetAll(mLevel);
    sTrmp2MarioCount = 1;
    TrmpLine::ClearAll(mLevel);
    TrmpItem::HideAll(mLevel);
    Jump2Popup_ClearAll();
    Trmp2Spinner_HideAll();
    TrmpFx_ClearAll();
    Puff_ClearAll(0, sTrmp2PuffXByLanguage[GetGameLanguage()]);

    mInputEnabled = 0;
    mRoundOver = 0;
    mPattern = 0;
    mScriptDone = 0;
    mWaveStep = 0;
    mRamp = FX32_CONST(20);

    {
        volatile u16 z;
        char *dst = (char *)G2_GetBG3CharPtr();
        z = 0;
        MI_CpuFill16(dst, z, TRMP2_BG2_BYTES);
    }

    BeginIntro();
}

/* CanEndState: the vtable slot is this class's own; the name is inferred. */
int dScMgTrampoline2_c::CanEndState(int /* mode */) {
    Puff_ClearAll(0, sTrmp2PuffXByLanguage[GetGameLanguage()]);
    return 1;
}

void dScMgTrampoline2_c::BeginIntro() {
    short a, b;
    mTimer = TRMP2_INTRO_FRAMES;
    a = sTrmpStartTouchX;
    mTouchStart.x = a;
    b = sTrmpStartTouchY;
    mTouchStart.y = b;
    mTouch.x = a;
    mTouch.y = b;
    mDragSoundHandle = 0;
    mScoreGate = TRMP2_FIRST_SCORE_GATE;
    mState = &dScMgTrampoline2_c::StateIntro;
}

void dScMgTrampoline2_c::StateIntro() {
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
            MI_CpuFill16((void *)dst, fill, TRMP2_BG2_BYTES);
        }

        TrmpLine::CreateStartLineT2();
        PlayBank2AtScreenX(NCS_SE_MGS_TRPOL2, FX32_CONST(8));
        BeginPlay();
        return;
    }

    {
        int t = FX_Div(counter << 12, FX32_CONST(90));
        /* Kept volatile: the ROM spills the previous point to the stack
           across the random draw, as in dScMgTrampoline_c::StateIntro.
           Measured 2026-11-16 (#821 r22): plain s16 locals shrink it
           to 0x198 of 0x1a0; a whole-struct copy `Vec2s prev = mTouch`
           keeps the stack slot but loads it with ldrh, not ldrsh
           (10/104). Kept (#821 r79): memberwise Vec2s prev, an s16 prev[2]
           array, int locals and `prev = mTouch` assigned after declaration
           are 0x198. */
        volatile s16 old9c = mTouch.x;
        volatile s16 old9e = mTouch.y;
        int mixRaw = sTrmp2IntroToX * t + sTrmp2IntroFromX * (FX32_ONE - t);
        mTouch.x = (mixRaw >> 12);
        mTouch.y = sTrmpStartTouchY;

        mTouch.y += ((RAND_FX() - FX32_CONST(0.5)) << 2) >> 12;

        Mg_DrawLine(old9c, old9e, mTouch.x, mTouch.y, TRMP2_LINE_WIDTH, TRMP2_LINE_COLOUR_INTRO);

        mDragSoundHandle =
            Sound_KeepLoopingWithTrackParams(mDragSoundHandle, NCS_SEQARC_SYSTEM, NCS_SE_MGS_MAKETRP, TRMP2_DRAG_SOUND_TRACKS, 0, ScreenXToPan(mixRaw), 0, 0);
    }
}

void dScMgTrampoline2_c::BeginPlay() {
    mTimer = TRMP2_EXIT_FRAMES;
    mInputEnabled = 1;
    /* The callee ignores r0; this + 0x7b00 lands mid-element in mScorePopups. */
    Trmp2Mario_PlaceAtStart();
    mState = &dScMgTrampoline2_c::StatePlay;
}

void dScMgTrampoline2_c::StatePlay() {
    int old;

    old = sTrmpItemsHit;
    TrmpLine::UpdateAll();
    TrmpItem::UpdateAll();
    Trmp2Mario_UpdateAll();
    if (old < sTrmpItemsHit) {
        int n = sTrmpItemsHit - old;
        int i;
        for (i = 0; i < n; i++)
            ApproachLinear(mRamp, FX32_CONST(7), -FX32_CONST(0.5));
        if (sTrmpItemsHit == TRMP2_ITEMS_FOR_PROMPT)
            mPromptEnabled = 0;
    }
    Trmp2Mario_SetTuning((sTrmpItemsHit / 10) * TRMP2_TUNING_PER_TEN + FX32_ONE); /* one step per ten items hit */
    if (sTrmp2Lives == 0) {
        mInputEnabled = 0;
        BeginResults();
        return;
    }
    if (sTrmp2Score >= mScoreGate && sTrmp2MarioCount < TRMP2_POOL_MARIOS) {
        unsigned int v;
        Trmp2Mario_MoveToStart();
        mLevel++;
        if (mLevel > TRMP2_MAX_LEVEL)
            mLevel = TRMP2_MAX_LEVEL;
        v = mLevel;
        if (v < TRMP2_NUM_SCORE_GATES)
            mScoreGate = sTrmp2ScoreGates[v];
        else
            mScoreGate = TRMP2_RAND_MASK;
        return;
    }
    if (sTrmpItemsActive != 0)
        return;
    if (ApproachLinear(mTimer, 0, 1) == 0)
        return;
    if (mScriptDone == 0) {
        const Trampoline2WaveDef *d = &sTrmp2SpawnDefs[mPattern];
        int i;
        Vector3 vecA;
        for (i = 0; i < d->count; i++) {
            vecA.x = 0;
            vecA.y = FX32_ONE;
            vecA.z = 0;
            Vec3_RotateZ(&vecA, d->angles[i]);
            TrmpItem::Spawn(&d->positions[i], &vecA, d->itemTypes[i], d->motionTypes[i]);
        }
        if (ApproachLinear(mPattern, TRMP2_NUM_PATTERNS, 1)) {
            mScriptDone = 1;
            mWaveStep = 0;
        }
    } else {
        if (ApproachLinear(mWaveStep, TRMP2_RANDOM_WAVE_STEPS, 1)) {
            unsigned int rnd = RandomIntInternal(&gActorRng.value) & TRMP2_RAND_MASK;
            const Trampoline2WaveDef *d = &sTrmp2SpawnDefs[(int)((rnd >> 19) * TRMP2_NUM_PATTERNS) >> 12];
            int i;
            Vector3 vecB;
            for (i = 0; i < d->count; i++) {
                vecB.x = 0;
                vecB.y = FX32_ONE;
                vecB.z = 0;
                Vec3_RotateZ(&vecB, d->angles[i]);
                TrmpItem::Spawn(&d->positions[i], &vecB, d->itemTypes[i], d->motionTypes[i]);
            }
            mWaveStep = 0;
        } else {
            SpawnWave();
        }
    }
    mTimer = TRMP2_WAVE_DELAY;
}

void dScMgTrampoline2_c::BeginResults() {
    Trmp2Mario_EnterAll();
    mTimer = TRMP2_RESULTS_FRAMES;
    mState = &dScMgTrampoline2_c::StateResults;
}

void dScMgTrampoline2_c::StateResults() {
    TrmpItem::UpdateAll();
    Trmp2Mario_UpdateAll();
    if (ApproachLinear(mTimer, 0, 1) == 0)
        return;
    if (Trmp2Mario_Hide() == 0)
        return;
    Mg_SetSharedState(MG_STATE_GAME_OVER);
    mPromptEnabled = 0;
    mTimer = TRMP2_EXIT_FRAMES;
    mState = &dScMgTrampoline2_c::StateWaitExit;
}

void dScMgTrampoline2_c::StateWaitExit() {
    int idx, b;
    mTimer -= 1;
    if (mTimer != 0) {
        idx = ACTIVE_SLOT;
        b = 0;
        if (gTouchInfo[idx].held != 0 && gTouchInfo[idx].edge != 0)
            b = 1;
        if (b == 0)
            return;
    }
    {
        int r;
        volatile unsigned short h;
        r = (int)G2_GetBG3CharPtr();
        h = 0;
        MI_CpuFill16((void *)r, h, TRMP2_BG2_BYTES);
    }
    mRoundOver = 1;
    mState = &dScMgTrampoline2_c::StateDone;
}

void dScMgTrampoline2_c::StateDone() {}

void dScMgTrampoline2_c::UpdateTouchInput() {
    int i;
    int b;

    if (mInputEnabled == 0 || mTouchReleased != 0) {
        mTouching = 0;
        return;
    }

    i = ACTIVE_SLOT;
    b = (gTouchInfo[i].held != 0 && gTouchInfo[i].edge != 0);
    if (b) {
        mTouch.x = gTouchInfo[i].x;
        mTouchStart.x = mTouch.x;
        mTouch.y = gTouchInfo[i].y;
        mTouchStart.y = mTouch.y;
        mTouching = 1;
        mDragSoundHandle = 0;
    }

    if (mTouching != 1)
        return;

    i = ACTIVE_SLOT;
    if (gTouchInfo[i].held != 0) {
        Mg_DrawLine(mTouch.x, mTouch.y, gTouchInfo[i].x, gTouchInfo[i].y, TRMP2_LINE_WIDTH, TRMP2_LINE_COLOUR);
        i = ACTIVE_SLOT;
        mTouch.x = gTouchInfo[i].x;
        mTouch.y = gTouchInfo[i].y;
        mDragSoundHandle =
            Sound_KeepLoopingWithTrackParams(mDragSoundHandle, NCS_SEQARC_SYSTEM, NCS_SE_MGS_MAKETRP, TRMP2_DRAG_SOUND_TRACKS, 0, ScreenXToPan(mTouch.x << 12), 0, 0);
    } else {
        b = (gTouchInfo[i].held == 0 && gTouchInfo[i].edge != 0);
        if (b != 0) {
            mTouchReleased = 1;
        }
    }
}

/* The band (0-4, roughly top to bottom) of a random-wave spawn point; each band has a left and a right slot in SpawnWave's occupancy mask. */
int Trmp2_ColumnForKind(int x) {
    switch (x) {
    case 0:
    case 1:
    case 2: /* kinds 0-2: the three upper points of the centre line */
        return 0; /* the kinds sharing column 0 */
    case 5: /* kind 5: left edge, upper */
    case 8: /* kind 8: right edge, upper (same height as 5) */
        return 1;
    case 3: /* kind 3: centre line, fourth point */
    case 4: /* kind 4: centre line, lowest point */
        return 2; /* band 2 */
    case 6: /* kind 6: left edge, middle */
    case 9: /* kind 9: right edge, middle */
        return 3; /* band 3 */
    case 7: /* kind 7: left edge, below the floor line */
    case 10: /* kind 10: right edge, below the floor line */
        return 4; /* band 4 */
    }
    return 0;
}

unsigned short Trmp2_OccupancyBits(int sel, int b) {
    unsigned short r = 0;
    switch (sel) {
    case 0:
        if (b == 0)
            r |= 4; /* bit 2 */
        break;
    case 1:
        if (b == 0)
            r |= 0x60; /* bits 5 and 6 */
        else
            r |= 2; /* bit 1 */
        break;
    case 2: /* band 2 */
        if (b == 0)
            r |= 0x48; /* bits 3 and 6 */
        break;
    case 3: /* band 3 */
        if (b == 0)
            r |= 0x100; /* bit 8 */
        else
            r |= 0x28; /* bits 3 and 5 */
        break;
    case 4: /* band 4: only the right slot blocks anything */
        if (b == 1)
            r |= 0x80; /* bit 7 */
        break;
    }
    return r;
}

int Trmp2_PickFaceA(int x) {
    fx32 r;
    if (x < 5) { /* kinds 0-4 take faces 4 or 5, the others 6 or 7: 3 in 4 get the first */
        r = RAND_FX();
        return r < FX32_CONST(0.75) ? TRMP_MOTION_SWAY : TRMP_MOTION_SPIN_SWAY;
    }
    r = RAND_FX();
    return r < FX32_CONST(0.75) ? TRMP_MOTION_HOVER : TRMP_MOTION_SPIN_HOVER;
}

int Trmp2_PickFaceB(int a) {
    fx32 r;
    if (a < TRMP2_FIRST_SIDE_KIND) {
        r = RAND_FX();
        if (r < FX32_CONST(0.75))
            return TRMP_MOTION_SWAY;
        if (r < FX32_CONST(0.875))
            return TRMP_MOTION_SPIN_SWAY;
        return TRMP_MOTION_SPIN_DRIFT;
    }
    r = RAND_FX();
    if (r < FX32_CONST(0.75))
        return TRMP_MOTION_HOVER;
    if (r < FX32_CONST(0.875))
        return TRMP_MOTION_SPIN_DRIFT;
    return TRMP_MOTION_SPIN_HOVER;
}

void dScMgTrampoline2_c::SpawnWave() {
    u32 occupancy;
    int column;
    int kind;
    int kinds[TRMP2_MAX_WAVE_ITEMS];
    short faces[TRMP2_MAX_WAVE_ITEMS];
    Vector3 up;
    int i;
    int j;
    int variant;

    occupancy = 0;
    for (i = 0; i < TRMP2_POOL_MARIOS; i++) {
        do {
            kind = RAND_FX_SCALE(TRMP2_NUM_KINDS);
        } while ((kind == TRMP2_RARE_KIND_A || kind == TRMP2_RARE_KIND_B) &&
                 (int)RAND_FX() > FX32_CONST(0.25));

        for (;;) {
            for (j = 0; j < i; j++) {
                if (kind == kinds[j]) {
                    kind = RAND_FX_SCALE(TRMP2_NUM_KINDS);
                    j = -1;
                }
            }

            column = Trmp2_ColumnForKind(kind);
            {
                int shift = column * 2;
                int rightBit = 2 << shift; /* each column owns two occupancy bits: left, then right */
                int leftBit = 1 << shift;
                int savedOccupancy;

                if ((occupancy & rightBit) != 0 && (occupancy & leftBit) != 0) {
                    do {
                        if (ApproachLinear(kind, TRMP2_NUM_KINDS, 1) != 0)
                            kind = 0;
                    } while ((kind == TRMP2_RARE_KIND_A || kind == TRMP2_RARE_KIND_B) &&
                             (int)RAND_FX() > FX32_CONST(0.5));
                    continue;
                }

                if ((savedOccupancy = occupancy, (savedOccupancy & rightBit) != 0)) {
                    kinds[i] = kind;
                    faces[i] = TRMP_MOTION_SPIN_DRIFT;
                    occupancy |= Trmp2_OccupancyBits(column, 1);
                } else if ((savedOccupancy & leftBit) != 0) {
                    kinds[i] = kind;
                    faces[i] = Trmp2_PickFaceA(kind);
                    occupancy |= Trmp2_OccupancyBits(column, 0);
                } else {
                    kinds[i] = kind;
                    faces[i] = Trmp2_PickFaceB(kind);
                    switch (faces[i]) {
                    case TRMP_MOTION_SWAY:
                    case TRMP_MOTION_SPIN_SWAY:
                    case TRMP_MOTION_HOVER:
                    case TRMP_MOTION_SPIN_HOVER:
                        occupancy |= Trmp2_OccupancyBits(column, 0);
                        break;
                    default:
                        occupancy |= Trmp2_OccupancyBits(column, 1);
                        break;
                    }
                }
            }
            break;
        }

        up.x = 0;
        up.y = FX32_ONE;
        up.z = 0;
        if (kind >= TRMP2_FIRST_SIDE_KIND || ((kind & 1) != 0 && (faces[i] == TRMP_MOTION_SPIN_DRIFT || faces[i] == TRMP_MOTION_SPIN_SWAY))) {
            Vec3_RotateZ(&up, DEG(90));
        }

        variant = TRMP_ITEM_RING_B;
        if (faces[i] == TRMP_MOTION_HOVER)
            variant = TRMP_ITEM_RING_C;
        TrmpItem::Spawn(&sTrmp2RandomSpawnPositions[kinds[i]], &up, variant, faces[i]);
    }
}

/* Steps the score-pop list, the particle, and the current state.
   mRamp is written into the particle's byte at +0x58. */
s32 dScMgTrampoline2_c::Behavior() {
    int saved = sTrmp2Score;

    TrmpFx_UpdateAll();
    Jump2Popup_UpdateAll();
    Trmp2Spinner_UpdateAll();
    mParticleID =
        Particle::System::NewCleanParticle(mParticleID, TRMP2_EMIT_PARTICLE_LIFE, FX32_CONST(640), FX32_CONST(1792), -FX32_CONST(1408), 0);
    Particle::System *trail = Particle::System::FromUniqueID(mParticleID);
    if (trail != 0) {
        trail->emitInterval = mRamp >> 12;
        ApproachLinear(mRamp, FX32_CONST(20), FX32_CONST(0.125));
    }
    (this->*mState)();
    UpdateTouchInput();
    if (saved != sTrmp2Score) {
        Mg_SubmitScore(sTrmp2Score);
    }
    return 1;
}

/* Vtable slot 9. Light 0 points down -z tilted -0x4000 about x; lights 0 and
 * 1 are white. */
s32 dScMgTrampoline2_c::Render() {
    Vector3 m;
    int count;
    int a1v;
    int i;

    m.x = 0;
    m.y = 0;
    m.z = -FX32_CONST(0.998);
    Vec3_RotateX(&m, -DEG(90));

    G3_LightVector(GX_LIGHTID_0, m.x, m.y, m.z);
    G3_LightColor(GX_LIGHTID_0, GX_RGB(31, 31, 31));
    G3_LightColor(GX_LIGHTID_1, GX_RGB(31, 31, 31));

    TrmpFx_DrawAll();
    Jump2Popup_DrawAll();

    if (mDrawSubScreen == 1) {
        count = sTrmp2Lives;
        a1v = TRMP2_LIVES_X;
        if (GetOwnerLanguage() == OWNER_LANGUAGE_SPANISH || GetOwnerLanguage() == OWNER_LANGUAGE_ITALIAN)
            a1v -= TRMP2_LIVES_X_SHIFT;
        for (i = 0; i < TRMP2_NUM_LIVES; i++) {
            if (i >= count) {
                int idx = GetGameLanguage();
                DrawOamSprite(sTrmp2TextSpritesByLanguage[idx][1], a1v, TRMP2_LIVES_Y, 0);
            } else {
                RenderOamMainScreen(sTrmpLifeIconSprite, a1v, TRMP2_LIVES_Y, -1, -1);
            }
            a1v += TRMP2_LIVES_PITCH;
        }
    }

    Mg_DrawTopRightCounter(sTrmp2Score, TRMP2_SCORE_DIGITS);

    if (mRoundOver == 0) {
        Trmp2Mario_DrawAll();
        TrmpLine::DrawAll();
        TrmpItem::UpdateMatricesAll();
    }
    Trmp2Spinner_UpdateMatricesAll();
    return 1;
}

/* Vtable slot 3: two teardown calls. */
s32 dScMgTrampoline2_c::CleanupResources() {
    TrmpItem::ReleaseFiles();
    Mg_CommitRecords();
    return 1;
}

/* OnGraphCallback2: the vtable slot is this class's own; the name is inferred. */
int dScMgTrampoline2_c::OnGraphCallback2() {
    if (!dScMgD3DBase_c::OnGraphCallback2())
        return 0;
    if (mMenuOpen == 0) {
        if (mDrawSubScreen == 0) {
            gMainScreenLayers = gMainScreenLayers & ~DISPLAY_LAYER_BG3;
            SetBg2Offset(0, 0);
            G2_SetBG2Offset(0, 0);
        } else {
            gMainScreenLayers = gMainScreenLayers | DISPLAY_LAYER_BG3;
            SetBg2Offset(0, TRMP2_SCREEN_H);
            G2_SetBG2Offset(0, TRMP2_SCREEN_H);
        }
    }
    return 1;
}

/* OnGraphCallback3: the vtable slot is this class's own; the name is inferred. */
int dScMgTrampoline2_c::OnGraphCallback3() {
    return dScMgD3DBase_c::OnGraphCallback3() != 0;
}

/* A stylus point's x. Read through this accessor, OnGraphCallback0
   loads mTouchStart.x again for the line it creates, as the cartridge
   does, after the edge test has already read it. */
static inline s16 PointX(const Vec2s *point) {
    return point->x;
}

/* OnGraphCallback0: the vtable slot is this class's own; the name is inferred. */
int dScMgTrampoline2_c::OnGraphCallback0() {

    s16 buf[5]; /* buf[0] is the fill value that clears the layer; buf[1..4] hold the line as x0, y0, x1, y1 */

    if (!dScMgBase_c::OnGraphCallback0())
        return 0;

    if (gSceneFader->IsAtStart()) {
        sTrmp2TouchBlocked = 0;
    } else if (gSceneFader->IsBetweenStartAndEnd()) {
        sTrmp2TouchBlocked = 1;
    }

    if (sTrmp2TouchBlocked != 0)
        return 0;

    if (mMenuOpen != 0)
        return 0;

    if (mTouchReleased != 0) {
        s16 a = PointX(&mTouchStart);
        if ((a < TRMP2_EDGE_MARGIN && mTouch.x < TRMP2_EDGE_MARGIN) || (a > TRMP2_SCREEN_W - TRMP2_EDGE_MARGIN && mTouch.x > TRMP2_SCREEN_W - TRMP2_EDGE_MARGIN)) {
            Sound_PlayBank2_2D(NCS_SE_SYS_BUZZER);
        } else {
            buf[1] = mTouchStart.x;
            buf[2] = mTouchStart.y;
            buf[3] = mTouch.x;
            buf[4] = mTouch.y; /* end y of the line (buf[1..4] = x0, y0, x1, y1) */
            if (TrmpLine::Create(&buf[1], &buf[3])) {
                PlayBank2AtScreenX(NCS_SE_MGS_TRPOL2, (mTouchStart.x + mTouch.x) << 11);
            } else {
                Sound_PlayBank2_2D(NCS_SE_SYS_BUZZER);
            }
        }
        {
            char *dst = (char *)G2_GetBG3CharPtr();
            buf[0] = 0;
            MI_CpuFill16(dst, buf[0], TRMP2_BG2_BYTES);
        }
        mTouching = 0;
        mTouchReleased = 0;
    }
    return 1;
}

void dScMgTrampoline2_c::InitBrush(int layer) {
    volatile unsigned short t0;
    volatile unsigned short t1;
    int v = TRMP2_BRUSH_FIRST_TILE;
    char *scrPtr;
    char *charPtr;
    int i;

    mBrushOnMain = 1;
    mBrushLayer = layer;

    switch (mBrushLayer) {
    case 0:
        scrPtr = (char *)G2_GetBG0ScrPtr();
        charPtr = (char *)G2_GetBG0CharPtr();
        break;
    case 1:
        scrPtr = (char *)G2_GetBG1ScrPtr();
        charPtr = (char *)G2_GetBG1CharPtr();
        break;
    case 2: /* BG2 */
        scrPtr = (char *)G2_GetBG2ScrPtr();
        charPtr = (char *)G2_GetBG2CharPtr();
        break;
    case 3: /* BG3 */
        scrPtr = (char *)G2_GetBG3ScrPtr();
        charPtr = (char *)G2_GetBG3CharPtr();
        break;
    default:
        return;
    }

    for (i = 0; i < TRMP2_SCREEN_TILES; i++) {
        t0 = v;
        MI_CpuFill16(scrPtr, t0, sizeof(u16));
        v = (unsigned short)(v + 1);
        scrPtr += sizeof(u16);
    }

    t1 = 0;
    MI_CpuFill16(charPtr, t1, TRMP2_BG2_BYTES);
    GX_LoadBGPltt(sTrmp2BrushPltt, TRMP2_BRUSH_PLTT_OFFSET, TRMP2_BRUSH_PLTT_BYTES);
}

/* Vtable slot 34 (name not evidenced): plot an n by n square of 4-bit pixels
 * into the current touch-screen layer. The same body as dScMgTrampoline_c's,
 * with its own scratch buffer. */
void dScMgTrampoline2_c::PaintSquare(int x_base, int y, int val, int n) {
    int half;
    int x0;
    int j;
    int x;
    int *addr;
    int i;
    int yy;

    half = n / 2;
    j = 0;
    if (j < n) {
        yy = y - half;
        x0 = x_base - half;
        do {
            for (i = 0; i < n; i++) {
                x = i + x0;
                if (x >= 0 && x < TRMP2_SCREEN_W) {
                    if (yy >= 0 && yy < TRMP2_SCREEN_H) {
                        void *ret;
                        switch (mBrushLayer) {
                        case 0:
                            ret = G2_GetBG0CharPtr();
                            break;
                        case 1:
                            ret = G2_GetBG1CharPtr();
                            break;
                        case 2: /* BG2 */
                            ret = (char *)G2_GetBG2CharPtr();
                            break;
                        case 3: /* BG3 */
                            ret = G2_GetBG3CharPtr();
                            break;
                        default:
                            return;
                        }

                        addr = (int *)((char *)ret + ((x / 8) + (yy / 8) * TRMP2_TILES_PER_ROW) * TRMP2_TILE_BYTES + (yy & TRMP2_TILE_COORD_MASK) * TRMP2_TILE_ROW_BYTES);

                        MI_CpuCopy32(addr, sTrmp2BrushWord, TRMP2_BRUSH_ROW_BYTES);
                        sTrmp2BrushWord[0] = (sTrmp2BrushWord[0] & (-1 ^ (TRMP2_PIXEL_MASK << ((x & TRMP2_TILE_COORD_MASK) * 4)))) |
                                             (val << ((x & TRMP2_TILE_COORD_MASK) * 4));
                        MI_CpuCopy32(sTrmp2BrushWord, addr, TRMP2_BRUSH_ROW_BYTES);
                    }
                }
            }
            yy++;
            j++;
        } while (j < n);
    }
}

#define SPINNER(p) ((Trmp2Spinner *)(p))

Trmp2Spinner::Trmp2Spinner() {
    mLifeTimer = 0;
}

/* mModel's destructor runs after the body. */
Trmp2Spinner::~Trmp2Spinner() {
    sTrmp2StarModelFile.Release();
}

extern "C" {
void Trmp2Spinner_LoadAll(int x, int count) {
    int i;
    sTrmp2Spinners = (char *)x;
    sTrmp2SpinnerCount = count;
    for (i = 0; i < sTrmp2SpinnerCount; i++) {
        Trmp2Spinner_SetModel((sTrmp2Spinners + i * TRMP2_SPINNER_SIZE));
    }
}
}

extern "C" {
void Trmp2Spinner_InitAll(int hitCount) {
    int i = 0;
    int n = sTrmp2SpinnerCount;
    char *base;
    char *p;
    if (n <= 0) {
        return;
    }
    base = sTrmp2Spinners;
    p = base;
    do {
        if (((Trmp2Spinner *)p)->mLifeTimer == 0) {
            Trmp2Spinner_Init(base + (i * TRMP2_SPINNER_SIZE), hitCount);
            return;
        }
        i++;
        p += TRMP2_SPINNER_SIZE;
    } while (i < sTrmp2SpinnerCount);
}
}

extern "C" {
void Trmp2Spinner_HideAll(void) {
    int i = 0;
    if (sTrmp2SpinnerCount > 0) {
        int off = 0;
        do {
            ((Trmp2Spinner *)(sTrmp2Spinners + off))->mLifeTimer = 0;
            i++;
            off += TRMP2_SPINNER_SIZE;
        } while (i < sTrmp2SpinnerCount);
    }
}
}

extern "C" {
void Trmp2Spinner_UpdateAll(void) {
    int i;
    for (i = 0; i < sTrmp2SpinnerCount; i++) {
        char *obj = sTrmp2Spinners + i * TRMP2_SPINNER_SIZE;
        if (((Trmp2Spinner *)obj)->mLifeTimer != 0) {
            Trmp2Spinner_Update(obj);
        }
    }
}
}

extern "C" {
void Trmp2Spinner_UpdateMatricesAll(void) {
    int i;
    for (i = 0; i < sTrmp2SpinnerCount; i++) {
        char *obj = sTrmp2Spinners + i * TRMP2_SPINNER_SIZE;
        if (((Trmp2Spinner *)obj)->mLifeTimer != 0) {
            Trmp2Spinner_UpdateMatrix(obj);
        }
    }
}
}

void Trmp2Spinner_SetModel(void *raw) {
    BMD_File *file = dExtSimpleModel_c::LoadFile(sTrmp2StarModelFile);
    ((dExtModel_c *)raw)->SetFile(file, 1, -1);
}

extern "C" {
extern struct Tbl sTrmp2SpinnerSpeeds;
extern const u16 sTrmp2SpinnerColors[];
}

void Trmp2Spinner_Init(void *r0, int value) {
    Trmp2Spinner *spinner = (Trmp2Spinner *)r0;
    struct Tbl t = sTrmp2SpinnerSpeeds;
    fx32 rnd = RAND_FX();
    int idx;
    if (rnd < t.a) {
        idx = 0;
    } else if (rnd < t.b) {
        idx = 1;
    } else if (rnd < t.c) {
        idx = 2; /* colour 2 of sTrmp2SpinnerColors: random roll between thresholds b and c */
    } else {
        idx = 3; /* colour 3 of sTrmp2SpinnerColors: random roll at or above threshold c */
    }
    spinner->mModel.SetEmissionColor(sTrmp2SpinnerColors[idx]);
    int scale = value * TRMP2_ARROW_SCALE;
    spinner->mLifeTimer = TRMP2_SPINNER_LIFE_FRAMES;
    if (scale > FX32_CONST(4.0)) {
        scale = FX32_CONST(4.0);
    }
    int size = scale + FX32_CONST(4.0);
    spinner->mScale.x = size;
    spinner->mScale.y = size;
    spinner->mScale.z = size;
    spinner->mPos.x = FX32_CONST(96);
    spinner->mPos.y = FX32_CONST(256);
    spinner->mPos.z = FX32_CONST(24);
    spinner->mVel.x = -FX32_CONST(1.75);
    spinner->mVel.y = -FX32_CONST(1.75);
    spinner->mVel.z = 0;
    spinner->mPos.x += (RAND_FX() - FX32_CONST(0.5)) * 0x40;
    spinner->mVel.x -= RAND_FX() >> 1;
    spinner->mVel.y -= RAND_FX() >> 1;
    spinner->mModel.SetDiffuseColor(0);
    spinner->mModel.SetAmbientColor(0);
}

void Trmp2Spinner_Update(char *raw) {
    ApproachLinear2(SPINNER(raw)->mLifeTimer, 0, 1);
    SPINNER(raw)->mAngleZ += DEG(5.625);
    VEC_Add(&SPINNER(raw)->mPos, &SPINNER(raw)->mVel, &SPINNER(raw)->mPos);
}

extern "C" void Trmp2Spinner_UpdateMatrix(char *raw) {
    Matrix4x3_FromTranslation(&gScratchMtx, SPINNER(raw)->mPos.x, SPINNER(raw)->mPos.y,
                              SPINNER(raw)->mPos.z);
    Matrix4x3_ApplyInPlaceToRotationZ(&gScratchMtx, SPINNER(raw)->mAngleZ);
    SPINNER(raw)->mModel.mat4x3 = gScratchMtx;
    SPINNER(raw)->mModel.Render(&SPINNER(raw)->mScale);
}

/* The body is empty; mUnusedVec, mTexAnim and the models are destroyed
   after it, in reverse declaration order. */
TrmpItem::~TrmpItem() {}

/* D1 and D0 come from the inline destructor in dScMgTrampoline2_c.h. */

/* sTrmp2StarModelFile is the spinners' star model, file ID 537:
 * Trmp2Spinner_SetModel loads it and ~Trmp2Spinner releases it. */
ModelFileA sTrmp2StarModelFile(ASSET_MINI_STAR_BMD);

/* Scripted wave constants and random-wave positions. The array lengths follow
 * the observed consumers; original declaration grouping is not recovered.
 * The pinned linker's ALIGNALL(4) separates odd-length short arrays naturally.
 * Palette and spinner colors use the native 16-bit DS palette format. */
extern const short sTrmp2Wave3MotionTypes[2] = {2, 2};
extern const short sTrmp2Wave3Angles[2] = {0x4000, 0x4000};
extern const short sTrmp2Wave3ItemTypes[2] = {2, 2};
extern const short sTrmp2Wave4Angles[3] = {0, 0, 0};
extern const short sTrmp2Wave4MotionTypes[3] = {3, 3, 3};
extern const short sTrmp2Wave0Angles[3] = {0x4000, 0x4000, 0x4000};
extern const short sTrmp2Wave0ItemTypes[3] = {2, 1, 2};
extern const short sTrmp2Wave1ItemTypes[3] = {2, 1, 2};
extern const short sTrmp2Wave4ItemTypes[3] = {1, 1, 1};
extern const short sTrmp2Wave0MotionTypes[3] = {0, 0, 0};
extern const short sTrmp2Wave1MotionTypes[3] = {0, 0, 0};
extern const short sTrmp2Wave1Angles[3] = {0x4000, 0x4000, 0x4000};
extern const u16 sTrmp2SpinnerColors[4] = {0x7fff, 0x03ff, 0x001f, 0x7c00};
extern const short sTrmp2Wave2Angles[5] = {0, 0, 0, 0, 0};
extern const short sTrmp2Wave5Angles[5] = {-0x2000, -0x2000, -0x2000, -0x2000, -0x2000};
extern const short sTrmp2Wave2ItemTypes[5] = {2, 1, 2, 1, 0};
extern const short sTrmp2Wave5ItemTypes[5] = {2, 2, 2, 2, 2};
extern const short sTrmp2Wave2MotionTypes[5] = {1, 1, 1, 1, 1};
extern const short sTrmp2Wave5MotionTypes[5] = {0, 0, 0, 0, 0};
extern const VecFx32 sTrmp2Wave3Positions[2] = {{0x54000, 0x70000, 0x0}, {-0x54000, 0x70000, 0x0}};
extern const u16 sTrmp2BrushPltt[16] = {0x0000, 0x0000, 0x7fff, 0x0000, 0x0000, 0x0000,
                                        0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
                                        0x0000, 0x0000, 0x0000, 0x0000};
extern const VecFx32 sTrmp2Wave0Positions[3] = {
    {0x40000, 0x48000, 0x0}, {0x40000, 0xb0000, 0x0}, {0x40000, -0x30000, 0x0}};
extern const VecFx32 sTrmp2Wave1Positions[3] = {
    {-0x40000, 0x48000, 0x0}, {-0x40000, 0xb0000, 0x0}, {-0x40000, -0x30000, 0x0}};
extern const VecFx32 sTrmp2Wave4Positions[3] = {
    {-0x40000, 0x50000, 0x0}, {0x0, 0x88000, 0x0}, {0x40000, 0x50000, 0x0}};
extern const VecFx32 sTrmp2Wave2Positions[5] = {{-0x38000, 0x30000, 0x0},
                                                {0x40000, 0x48000, 0x0},
                                                {-0x38000, 0x60000, 0x0},
                                                {0x40000, 0x78000, 0x0},
                                                {-0x48000, 0x90000, 0x0}};
extern const VecFx32 sTrmp2Wave5Positions[5] = {{-0x3c000, 0x38000, 0x0},
                                                {-0x1e000, 0x56000, 0x0},
                                                {0x0, 0x74000, 0x0},
                                                {0x1e000, 0x92000, 0x0},
                                                {0x3c000, 0xb0000, 0x0}};
extern const VecFx32 sTrmp2RandomSpawnPositions[11] = {
    {0x0, 0xc0000, 0x0},      {0x0, 0x9a000, 0x0},       {0x0, 0x74000, 0x0},
    {0x0, 0x4e000, 0x0},      {0x0, 0x28000, 0x0},       {-0x50000, 0x98000, 0x0},
    {-0x50000, 0x3c000, 0x0}, {-0x50000, -0x20000, 0x0}, {0x50000, 0x98000, 0x0},
    {0x50000, 0x3c000, 0x0},  {0x50000, -0x20000, 0x0}};
extern const Trampoline2WaveDef sTrmp2SpawnDefs[6] = {
    {3, sTrmp2Wave0Positions, sTrmp2Wave0Angles, sTrmp2Wave0ItemTypes, sTrmp2Wave0MotionTypes},
    {3, sTrmp2Wave1Positions, sTrmp2Wave1Angles, sTrmp2Wave1ItemTypes, sTrmp2Wave1MotionTypes},
    {5, sTrmp2Wave2Positions, sTrmp2Wave2Angles, sTrmp2Wave2ItemTypes, sTrmp2Wave2MotionTypes},
    {2, sTrmp2Wave3Positions, sTrmp2Wave3Angles, sTrmp2Wave3ItemTypes, sTrmp2Wave3MotionTypes},
    {3, sTrmp2Wave4Positions, sTrmp2Wave4Angles, sTrmp2Wave4ItemTypes, sTrmp2Wave4MotionTypes},
    {5, sTrmp2Wave5Positions, sTrmp2Wave5Angles, sTrmp2Wave5ItemTypes, sTrmp2Wave5MotionTypes}};

/* Ledge flag, then the effect and spinner words through sTrmp2Spinners. */
int sTrmpAnyOnLedge[8];
