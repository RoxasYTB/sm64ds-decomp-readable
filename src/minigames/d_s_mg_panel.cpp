//cpp
/* Functions run in ROM order under `#pragma defer_codegen off`; do not
 * reorder or drop the pragma.
 *
 * The destructor is out of line and written first, so this file owns the
 * key function and emits the vtable and typeinfo; the compiler emits D1 and
 * D0 from the one body in cartridge order.
 *
 * The 62 helpers that take the scene as their first argument are members
 * (the address is the method name; no ROM spelling survives), declared in
 * dScMgPanel_c.h. The three empty handlers Shake_StateIdle, Banner_StateIdle
 * and IntroCard_StateDone are members too; the state tables point at them.
 *
 * Every helper reads the scene through plain member access: mFace[i],
 * mShake[index].timer, (this->*table[mKind[i]])(i). Earlier drafts reached
 * these through stepped scene pointers, layout views, volatile and long-long
 * launders and hand-expanded member-pointer calls; each was re-measured and
 * the member spelling is byte-identical (#821). The named locals those drafts
 * carried shifted the per-TU @NNN uniquifier, which the manifest re-keys.
 *
 * ResetRound zeroes 0x4ec2 and 0x466c and nothing else reads or writes
 * them, so they keep the neutral names mUnusedDelay and mUnusedSlideWord.
 */

/* Runtime asset handles resolved through the overlay 0 file table. */
enum dScMgPanel_c_AssetId {
    ASSET_D_2D_MG_BG_PAZZLE_PANEL_DOWN_NSC_BIN = 0x0069,
    ASSET_D_2D_MG_BG_PAZZLE_PANEL_NCG_BIN = 0x006a,
    ASSET_D_2D_MG_BG_PAZZLE_PANEL_NCL_BIN = 0x006b,
    ASSET_D_2D_MG_BG_PAZZLE_PANEL_UP_NSC_BIN = 0x006c,
    ASSET_D_2D_MG_PAZZLE_PANEL_F_NCG_BIN = 0x00e2,
    ASSET_D_2D_MG_PAZZLE_PANEL_G_NCG_BIN = 0x00e3,
    ASSET_D_2D_MG_PAZZLE_PANEL_I_NCG_BIN = 0x00e4,
    ASSET_D_2D_MG_PAZZLE_PANEL_NCG_BIN = 0x00e5,
    ASSET_D_2D_MG_PAZZLE_PANEL_NCL_BIN = 0x00e6,
    ASSET_D_2D_MG_PAZZLE_PANEL_S_NCG_BIN = 0x00e7,
    ASSET_D_2D_YOSIFINX_BIKKURI_NSC_BIN = 0x01e5,
    ASSET_D_2D_YOSIFINX_NORMAL_NSC_BIN = 0x01e6
};

#define PANEL_ANSWER_BUTTON_X      0xe8 /* the on-screen reset button's centre, and its half size */
#define PANEL_ANSWER_BUTTON_Y      0x10
#define PANEL_ANSWER_BUTTON_HALF_W 15
#define PANEL_ANSWER_BUTTON_HALF_H 12
#define PANEL_CELL_HIT_HALF        0x10 /* a touch this close to a cell's centre flips it */
#define PANEL_FLIP_DELAY_FRAMES    8
#define PANEL_RESULT_LONG_FRAMES   80
#define PANEL_RESULT_SHORT_FRAMES  64

#pragma defer_codegen off /* .text in source order */

#include "types.h"
#include "nitro/hw/registers.h"
#include "dScMgPanel_c.h"
#include "LevelRng.h"
#include "SpawnInfo.h"
#include "mg_banner_ids.h"
#include "mg_limits.h"

#define PANEL_NUM_PARTICLES   64
#define PANEL_NUM_CELLS       36 /* the board is at most 6 x 6 */
#define PANEL_PARTICLE_FRAME_TICKS 4 /* frames per particle animation frame */
#define PANEL_PARTICLE_FRAMES 5
#define PANEL_PARTICLE_COLUMNS 7 /* the side particles start in one of 7 columns, 5 px apart, from either edge */
#define PANEL_PARTICLE_COLUMN_W 5
#define PANEL_PARTICLE_ROW_Y  0xb0 /* the particles start in a 16 px band from this y (px) */
#define PANEL_PARTICLE_ROW_Y_ABOVE 0x20
#define PANEL_SPAWN_DELAY_SIDES 3
#define PANEL_SPAWN_DELAY_FALL  2
#define PANEL_SCROLL_PHASE_FRAMES 60
#define PANEL_SHAKE_FRAMES    32
#define PANEL_BANNER_SETTLE_FRAMES 8
#define PANEL_BANNER_POP_FRAMES 4
#define PANEL_BANNER_SHOW_FRAMES 48
#define PANEL_CURSOR_X        0xf0
#define PANEL_CURSOR_Y        0x24
#define PANEL_HUD_ICON_DX     44  /* x of the move icon relative to the move counter, px */
#define PANEL_INTRO_OFFSCREEN_X 0x40
#define PANEL_INTRO_HOLD_X    0x58 /* x (px) where the sliding intro card stops */
#define PANEL_INTRO_HOLD_FRAMES 0x80
#define PANEL_DELAY_32        32  /* mDelay values of the scene states, in frames */
#define PANEL_DELAY_48        48
#define PANEL_DELAY_64        64
#define PANEL_CHECK_DELAY_FRAMES 40
#define PANEL_MIN_WIDTH       4   /* boards are 4 to 5 cells wide */
#define PANEL_MAX_WIDTH       5
#define PANEL_NUM_PUZZLES     15  /* scramble tables of the IsAltVariant mode */
#define PANEL_NUM_PUZZLES_ALT 25  /* scramble tables of the other mode */
#define PANEL_NUM_FACE_SETS   8
#define PANEL_HISTORY_ROWS    5   /* past pick sets remembered by HasDuplicateRows */
#define PANEL_HISTORY_COLS    10
#define PANEL_FALL_END_Y      0xd0
#define PANEL_ANIM_FRAMES     64
#define PANEL_FAST_FLIP_TICKS 4
#define PANEL_FLIP_TICKS      8
#define PANEL_RESULT_PAUSE_FRAMES 16
#define PANEL_GOAL_LAST_FRAME 2
#define PANEL_GOAL_FRAME_TICKS 8
#define PANEL_FLIP_LOG_SIZE   32
#define PANEL_TOUCH_LOG_SIZE  16
#define PANEL_NONE            0xff
#define PANEL_FLIP_LARGE      3 /* a flip covers 3 x 3 cells, or 2 x 2 on the small boards */
#define PANEL_FLIP_SMALL      2
#define PANEL_FLIP_FRAMES     5 /* frames of a cell's flip animation */
#define PANEL_FACE_FRAMES     3 /* sprites per goal face */
#define PANEL_START_CREDITS   3
#define PANEL_MAX_LEVEL       9998
#define PANEL_RAND_MASK       0x7fff /* RandomIntInternal gives 15 usable bits */

/* Screen layout, px. */
#define PANEL_SCREEN_W        0x100
#define PANEL_SCREEN_H        0xc0
#define PANEL_TALLY_X         0xe0
#define PANEL_TALLY_Y         0x14
#define PANEL_BANNER_X        0x80
#define PANEL_BANNER_Y        0x40

/* Resource loading. */
#define PANEL_BG3_CHAR_OFFSET 0x4000
#define PANEL_BG_PLTT_OFFSET  0x1a0
#define PANEL_BG_PLTT_BYTES   0x60
#define PANEL_SCREEN_BYTES    0x800 /* one 32x32 BG screen */
#define PANEL_BG_FILL         0xf361
#define PANEL_FILL_BYTES      0x1000
#define PANEL_OBJ_PLTT_BYTES  0x100
#define PANEL_TOP_SCREEN_Y_OFFSET 0x20

/* Indices into sPanelShakeStateTable, named after the state each row runs. */
#define SHAKE_IDLE     0
#define SHAKE_SHAKE    1
#define SHAKE_LOSE_TRY 2


/* Indices into sPanelBannerStateTable, named after the state each row runs. */
#define BANNER_POP_UP 0
#define BANNER_SETTLE 1
#define BANNER_IDLE   2


/* Indices into sPanelIntroCardStateTable, named after the state each row runs. */
#define INTRO_CARD_START     0
#define INTRO_CARD_SLIDE_IN  1
#define INTRO_CARD_HOLD      2
#define INTRO_CARD_SLIDE_OUT 3
#define INTRO_CARD_DONE      4


/* Indices into sPanelAnswerStateTable, named after the state each row runs. */
#define ANSWER_WAIT_BUTTON   0
#define ANSWER_RESET_BOARD   1
#define ANSWER_FIND_SOLUTION 2
#define ANSWER_FLIP_SOLUTION 3


/* Indices into sPanelPanelStateTable, named after the state each row runs. */
#define PANEL_KIND_IDLE  0
#define PANEL_KIND_FLIP  1
#define PANEL_KIND_BLINK 2
#define PANEL_KIND_FALL  3


/* Indices into sPanelSceneStateTable, named after the state each row runs. */
#define SCENE_INIT        0
#define SCENE_INTRO       1
#define SCENE_PLAY        2
#define SCENE_SHOW_MISSES 3
#define SCENE_REWIND      4
#define SCENE_SHOW_ANSWER 5
#define SCENE_RESULT      6
#define SCENE_GAME_OVER   7


#include "Sound.h"
#include "OamAttr.h"
#include "nitro/gx/gx_bgcnt.h"
#include "nitro/gx/g2.h"
#include "nitro/gx/gx_load.h"
#include "nitro/mi/memory.h"
#include "math/CalcLib.h"
#include "PlayerInput.h"
#include "sound_data.h"
#include "owner_language_ids.h"

/* Callees of the member helpers. Declared here, not in the bodies: a
   declaration inside a member body gets C++ linkage and names a symbol the ROM
   doesn't have. */
extern "C" {
void SetBg2Offset(int x, int y);
void SetSubBg2Offset(int x, int y);
void SetSubBg0Offset(int a, int b);
void FreeGfxSlotsById(int arg);
struct Matrix2x2;
void DrawOamSprite(OamAttr *attr, int x, int y, Matrix2x2 *mtx);
void Hud_RenderSprite(OamAttr *a, int b, int c, int d, int e);
void Mg_SubmitScore(int a);
void Mg_RenderSubSpriteMtx(OamAttr *a, int b, int c, Matrix2x2 *d);
void Mg_RenderSpriteBoth(OamAttr *a, int b, int c, int d, int e);
void Mg_SetSharedState(int a);
void Mg_RenderSubSpritePalMtx(void *a0, int a1, int a2, int a3, int a4, Matrix2x2 *a5);
void Mg_DrawBigNumber(int a0, int a1, int a2, int a3, int a4, int a5, int a6);
}

/* The state tables are arrays of member-function pointers, defined at the end
   of this file. Each dispatcher calls through one of them. */
typedef void (dScMgPanel_c::*PanelStateFn)();
typedef void (dScMgPanel_c::*PanelStateFnI)(int);

/* The complete-object destructor (D1).  Nothing this class owns needs
   destroying, so the whole 0x24 bytes are the compiler's own-vtable write and
   the tail call into ~dScMgBase_c -- the same empty body dScMgCurling_c has. */
dScMgPanel_c::~dScMgPanel_c() {}

/* dScMgPanel_c::~dScMgPanel_c (D0, deleting destructor).  There is no second
   definition to write: mwcc emits D0 from the ONE definition above, and
   dScMgBase_c's own operator delete covers the deallocation.  Under
   `#pragma defer_codegen off` the variants come out D1, D0, D2, which is the
   cartridge order; the trailing D2 is homeless and is deadstripped. */

/* Draw the live particles: 64 slots of 0x18 bytes, sprite chosen by the
   slot's kind byte and positioned from its fx32 x/y. */
void dScMgPanel_c::Particle_DrawAll() {
    extern OamAttr *sPanelParticleSprites[];
    int i;
    for (i = 0; i < PANEL_NUM_PARTICLES; i++) {
        if (mParticles[i].visible != 0) {
            Mg_RenderSpriteBoth(sPanelParticleSprites[mParticles[i].kind], mParticles[i].x >> 12,
                                mParticles[i].y >> 12, -1, -1);
        }
    }
}

/* Advance the 64 particles one frame: gravity on the free ones, a spin/fade
   counter on all of them, and retire a slot once its counter runs out. */
void dScMgPanel_c::Particle_UpdateAll() {
    int i;
    for (i = 0; i < PANEL_NUM_PARTICLES; i++) {
        if (mParticles[i].active != 0) {
            if (mParticles[i].stuck == 0) {
                mParticles[i].x += mParticles[i].vx;
                mParticles[i].y += mParticles[i].vy;
                mParticles[i].vy -= FX32_CONST(0.1875);
                if (mParticles[i].vx > 0)
                    mParticles[i].vx += FX32_CONST(0.75);
                else
                    mParticles[i].vx -= FX32_CONST(0.75);
            }
            mParticles[i].tick += 1;
            if (mParticles[i].tick >= PANEL_PARTICLE_FRAME_TICKS) {
                mParticles[i].frame += 1;
                if (mParticles[i].frame >= PANEL_PARTICLE_FRAMES) {
                    mParticles[i].active = 0;
                    mParticles[i].visible = 0;
                }
            }
        }
    }
}

/* Spawn one particle in the first free slot, at (x, y).  `mode` picks the
   fixed-drift variant over the random one. */
void dScMgPanel_c::Particle_Spawn(int x, int y, int mode) {
    int i;
    for (i = 0; i < PANEL_NUM_PARTICLES; i++) {
        if (mParticles[i].active == 0) {
            mParticles[i].active = 1;
            mParticles[i].visible = 1;
            mParticles[i].tick = 0;
            mParticles[i].kind = 0;
            mParticles[i].frame = 0;
            mParticles[i].stuck = mode;
            mParticles[i].vx = 0;
            mParticles[i].vy = 0;
            mParticles[i].x = x;
            mParticles[i].y = y;
            if (mode != 0) {
                mParticles[i].drift = 0;
            } else {
                mParticles[i].drift =
                    ((((u32)RandomIntInternal(&gMinigameRng.value) >> 16) & PANEL_RAND_MASK) << 1) >> 15;
            }
            if (x >= FX32_CONST(128))
                mParticles[i].vx = -FX32_CONST(0.0625);
            else
                mParticles[i].vx = FX32_CONST(0.0625);
            return;
        }
    }
}

/* Retire every particle in the 64-slot pool. */
void dScMgPanel_c::Particle_ClearAll() {
    int i;
    for (i = 0; i < PANEL_NUM_PARTICLES; i++) {
        mParticles[i].active = 0;
        mParticles[i].visible = 0;
    }
}

void dScMgPanel_c::Scroll_Update() {
    int x;
    int y;
    u32 r;
    u32 r2;

    if (mScroll.phase == 0) {
        mScroll.timer += 1;
        if (((mScroll.timer >> 1) & 1) != 0)
            mScroll.x = FX32_CONST(2);
        else
            mScroll.x = -FX32_CONST(2);

        if (mScroll.spawnDelay != 0) {
            mScroll.spawnDelay -= 1;
        } else {
            r = ((u32)RandomIntInternal(&gMinigameRng.value) >> 16) & PANEL_RAND_MASK;
            x = ((r * PANEL_PARTICLE_COLUMNS) >> 15) * PANEL_PARTICLE_COLUMN_W;
            r = ((u32)RandomIntInternal(&gMinigameRng.value) >> 16) & PANEL_RAND_MASK;
            y = ((r << 4) >> 15) + PANEL_PARTICLE_ROW_Y;
            Particle_Spawn(x << 12, y << 12, 0);

            r = RandomIntInternal(&gMinigameRng.value);
            r2 = RandomIntInternal(&gMinigameRng.value);
            x = (((r >> 16 & PANEL_RAND_MASK) * PANEL_PARTICLE_COLUMNS) >> 15) * PANEL_PARTICLE_COLUMN_W;
            y = ((((r2 >> 16) & PANEL_RAND_MASK) << 4) >> 15) + PANEL_PARTICLE_ROW_Y;
            Particle_Spawn((PANEL_SCREEN_W - x) << 12, y << 12, 0);
            mScroll.spawnDelay = PANEL_SPAWN_DELAY_SIDES;
        }

        if (mScroll.timer >= PANEL_SCROLL_PHASE_FRAMES) {
            mScroll.phase += 1;
            mScroll.timer = 0;
            mScroll.spawnDelay = 0;
            mScroll.x = 0;
            mScroll.vel = FX32_CONST(1.0);
        }
    } else if (mScroll.y < FX32_CONST(512)) {
        mScroll.y += mScroll.vel;
        mScroll.vel += FX32_CONST(0.125);
        if (mScroll.y >= FX32_CONST(512))
            mScroll.y = FX32_CONST(512);

        if (mScroll.spawnDelay != 0) {
            mScroll.spawnDelay -= 1;
        } else {
            y = mScroll.y >> 12;
            if (y >= 0 && y <= PANEL_SCREEN_H)
                y = (PANEL_SCREEN_H - y) << 12;
            else if (y >= PANEL_SCREEN_W)
                y = (-PANEL_PARTICLE_ROW_Y_ABOVE - (y - PANEL_SCREEN_W)) << 12;

            x = (((((u32)RandomIntInternal(&gMinigameRng.value) >> 16) & PANEL_RAND_MASK) * PANEL_PARTICLE_COLUMNS) >> 15) * PANEL_PARTICLE_COLUMN_W;
            Particle_Spawn(x << 12, y, 1);
            x = (((((u32)RandomIntInternal(&gMinigameRng.value) >> 16) & PANEL_RAND_MASK) * PANEL_PARTICLE_COLUMNS) >> 15) * PANEL_PARTICLE_COLUMN_W;
            Particle_Spawn((PANEL_SCREEN_W - x) << 12, y, 1);
            mScroll.spawnDelay = PANEL_SPAWN_DELAY_FALL;
        }
    }

    x = mScroll.x >> 12;
    y = mScroll.y >> 12;
    SetBg2Offset(x, y);
    if (y >= PANEL_SCREEN_W)
        y = PANEL_SCREEN_W;
    SetSubBg2Offset(x, y);
}

void dScMgPanel_c::Scroll_Start() {
    mScroll.on = 1;
    mScroll.x = 0;
    mScroll.y = 0;
    mScroll.z = 0;
    mScroll.vel = 0;
    mScroll.timer = 0;
    mScroll.spawnDelay = 0;
    mScroll.phase = 0;
    Sound::PlayBank2_2D(NCS_SE_MGS_PNLYOSI2);
}

void dScMgPanel_c::Scroll_Stop() {
    mScroll.on = 0;
    SetBg2Offset(0, 0);
    SetSubBg2Offset(0, 0);
}

void dScMgPanel_c::EnableOverlayLayer() {
    extern u8 gSubScreenLayers[];
    if (mShake[0].state != SHAKE_IDLE)
        return;
    mShake[0].state = SHAKE_SHAKE;
    mShake[0].timer = 0;
    gSubScreenLayers[0] |= 1;
}

extern const int sPanelShakeOffsets[5] = {2, -2, 2, -2, 2};
u8 sPanelFlipFrameSprites[12] = {3, 4, 5, 1, 0, 0, 1, 2, 4, 3, 0, 0};
extern const int sPanelLoseShakeOffsets[5] = {1, -1, 1, -1, 1};

void dScMgPanel_c::Shake_StateLoseTry(int index) {
    extern u8 gSubScreenLayers;
    mShake[index].timer++;
    if (mShake[index].timer >= PANEL_SHAKE_FRAMES) {
        mShake[index].timer = 0;
        mShake[index].state = SHAKE_IDLE;
        SetSubBg0Offset(0, 0);
        gSubScreenLayers &= ~DISPLAY_LAYER_BG0;
        Sound_PlayBank2_2D(NCS_SE_MGM_HERU_HEART);
        mCredits--;
        return;
    }
    mShake[index].offset = sPanelLoseShakeOffsets[mShake[index].timer >> 3];
    if (mShake[index].timer == 1 || mShake[index].timer == PANEL_SHAKE_FRAMES / 2 + 1) /* sound at the start of each half */
        Sound::PlayBank2_2D(NCS_SE_MGS_PNLYOSI);
    SetSubBg0Offset(0, mShake[index].offset);
}

extern "C" {
void SetSubBg0Offset(int a, int b);
}
void dScMgPanel_c::Shake_StateShake(int index) {
    mShake[index].timer++;
    if (mShake[index].timer >= PANEL_SHAKE_FRAMES) {
        mShake[index].timer = 0;
        mShake[index].state = SHAKE_LOSE_TRY;
        return;
    }
    mShake[index].offset = sPanelShakeOffsets[mShake[index].timer >> 3];
    if (mShake[index].timer == 1 || mShake[index].timer == PANEL_SHAKE_FRAMES / 2 + 1) /* sound at the start of each half */
        Sound::PlayBank2_2D(NCS_SE_MGS_PNLYOSI);
    SetSubBg0Offset(0, mShake[index].offset);
}

void dScMgPanel_c::Shake_StateIdle(int index) {}

void dScMgPanel_c::Shake_Update() {
    extern PanelStateFnI sPanelShakeStateTable[];
    if (mShake[0].active == 0)
        return;
    int state = mShake[0].state;
    (this->*sPanelShakeStateTable[state])(0);
}

void dScMgPanel_c::Shake_Start() {
    mShake[0].active = 1;
    mShake[0].unusedWord = 0;
    mShake[0].offset = 0;
    mShake[0].timer = 0;
    mShake[0].state = SHAKE_IDLE;
}

void dScMgPanel_c::Shake_Stop() {
    mShake[0].active = 0;
}

void dScMgPanel_c::Banner_Draw() {
    extern OamAttr *sPanelBannerSprites[];
    if (mBanner.visible == 0)
        return;
    Mg_RenderSubSpriteMtx(sPanelBannerSprites[0], mBanner.x >> 12, mBanner.y >> 12, 0);
}

void dScMgPanel_c::Banner_StateIdle() {}

void dScMgPanel_c::Banner_StateSettle() {
    mBanner.hold++;
    if (mBanner.hold < PANEL_BANNER_SETTLE_FRAMES)
        return;
    mBanner.hold = 0;
    mBanner.y += FX32_CONST(4);
    mBanner.state = BANNER_IDLE;
}

void dScMgPanel_c::Banner_StatePopUp() {
    mBanner.hold++;
    if (mBanner.hold < PANEL_BANNER_POP_FRAMES)
        return;
    mBanner.hold = 0;
    mBanner.y -= FX32_CONST(4);
    mBanner.state = BANNER_SETTLE;
}

void dScMgPanel_c::Banner_Update() {
    extern PanelStateFn sPanelBannerStateTable[];
    if (mBanner.active == 0)
        return;
    mBanner.timer--;
    if ((s16)mBanner.timer <= 0) {
        mBanner.timer = 0;
        mBanner.active = 0;
        mBanner.visible = 0;
        return;
    }
    (this->*sPanelBannerStateTable[mBanner.state])();
}

void dScMgPanel_c::Banner_Show(int i) {
    mBanner.active = 1;
    mBanner.visible = 1;
    mBanner.x = mX[i];
    mBanner.y = mY[i] + FX32_CONST(8);
    mBanner.timer = PANEL_BANNER_SHOW_FRAMES;
    mBanner.hold = 0;
    mBanner.state = BANNER_POP_UP;
}

void dScMgPanel_c::DrawCursor() {
    extern OamAttr *sPanelCursorSprites[];
    if (mCreditsOn == 0)
        return;
    Hud_RenderSprite(sPanelCursorSprites[mCredits], PANEL_CURSOR_X, PANEL_CURSOR_Y, -1, -1);
}

void dScMgPanel_c::DrawHud() {
    extern OamAttr *sPanelHudSprites[];
    extern OamAttr *sPanelFlipCountdownSprites[];
    if (mSlideFlag == 0)
        return;
    if (mSlideStep != INTRO_CARD_DONE) {
        int a = mSlide >> 12;
        int b = mSlideY >> 12;
        int index;
        Mg_DrawBigNumber(a, b, mFlipCount, -1, -1, 0, 0);
        index = 1;
        if (mFlipCount >= PANEL_FLIP_SMALL)
            index = 0;
        Mg_RenderSpriteBoth(sPanelHudSprites[index], a + PANEL_HUD_ICON_DX, b, -1, -1);
    } else {
        int x = mSlideLeft;
        Hud_RenderSprite(sPanelFlipCountdownSprites[x], mSlide >> 12, mSlideY >> 12, -1, -1);
    }
}

void dScMgPanel_c::ReloadSlideDelay() {
    mSlideLeft = mFlipCount;
}

// If mSlideLeft (self+0x4677) is set, decrement it: the ROM's predicated
// ldrbne/subne/strbne tail.
void dScMgPanel_c::TickSlideDelay() {
    if (mSlideLeft)
        mSlideLeft -= 1;
}

void dScMgPanel_c::ClearSlideFlag() {
    mSlideFlag = 0;
}

void dScMgPanel_c::SetSlideFlag() {
    mSlideFlag = 1;
}

void dScMgPanel_c::IntroCard_StateDone() {}

void dScMgPanel_c::IntroCard_StateSlideOut() {
    mSlide += mSlideVel;
    mSlideVel -= FX32_CONST(0.25);
    if ((mSlide >> 12) > -PANEL_INTRO_OFFSCREEN_X) /* x (px) past which the intro card has left the screen */
        return;
    mIntro++;
    mSlideStep = INTRO_CARD_DONE;
    mSlide = FX32_CONST(16);
    mSlideY = FX32_CONST(36);
    FreeGfxSlotsById(MG_BANNER_NONE);
    if (mPromptBlinkCount == 0) {
        mPromptEnabled = 1;
        mPromptBlinkCount = 1;
        mPromptBlinkTimer = 0;
    }
    mCreditsOn = 1;
    mSlideLeft = mFlipCount;
    mHold = 0;
    ShowAllPanels();
    Sound::PlayBank2_2D(NCS_SE_MGS_PNLBACK);
}

void dScMgPanel_c::IntroCard_StateHold() {
    if (mHold != 0) {
        mHold--;
        if ((s16)mHold < 0)
            mHold = 0;
    } else {
        mSlideVel = -FX32_CONST(3);
        mSlideStep = INTRO_CARD_SLIDE_OUT;
    }
}

void dScMgPanel_c::IntroCard_StateSlideIn() {
    mSlide += mSlideVel;
    mSlideVel -= FX32_CONST(0.25);
    if (mSlide >> 12 > PANEL_INTRO_HOLD_X)
        return;
    mSlide = FX32_CONST(88);
    mSlideStep = INTRO_CARD_HOLD;
    mHold = PANEL_INTRO_HOLD_FRAMES;
}

void dScMgPanel_c::IntroCard_StateStart() {
    mSlide = FX32_CONST(272);
    mSlideY = FX32_CONST(96);
    mSlideVel = -FX32_CONST(3);
    mSlideFlag = 1;
    mSlideStep = INTRO_CARD_SLIDE_IN;
}

void dScMgPanel_c::IntroCard_Update() {
    extern PanelStateFn sPanelIntroCardStateTable[];
    if (!mSlideOn)
        return;
    (this->*sPanelIntroCardStateTable[mSlideStep])();
}

void dScMgPanel_c::IntroCard_Start() {
    mSlideOn = 1;
    mSlideStep = INTRO_CARD_START;
    mSlideLeft = 0;
}

void dScMgPanel_c::StartSolveCheck() {
    if (mBusy != 0)
        return;
    if (mState == SCENE_RESULT)
        return;
    if (mMovesUsed < mFlipCount)
        return;

    Sound_PlayBank2_2D(NCS_SE_SYS_BUZZER);
    EnableOverlayLayer();

    if (mCredits > 1) {
        mState = SCENE_SHOW_MISSES;
        CountMatches();
    } else {
        mSolved = 0;
        CountMatches();
        mState = SCENE_RESULT;
        mResultTimer = PANEL_RESULT_LONG_FRAMES;
    }
}

void dScMgPanel_c::Answer_StateFlipSolution() {
    int index;
    int w;
    int col;
    int row;
    int hq;
    int wq;
    int y;
    int x;

    if (mDelay != 0) {
        mDelay--;
        if ((s16)mDelay < 0)
            mDelay = 0;
        return;
    }

    if (mReplayStep >= mFlipCount) {
        mResultTimer = PANEL_RESULT_LONG_FRAMES;
        mState = SCENE_RESULT;
        mSolved = 0;
        return;
    }

    index = mFlipAt[mReplayStep];
    w = mWidth;
    hq = PANEL_FLIP_LARGE;
    wq = hq;

    col = index % w;
    row = index / w;

    if (col == 0 || col == w - 1)
        wq = PANEL_FLIP_SMALL;
    if (row == 0 || row == w - 1)
        hq = PANEL_FLIP_SMALL;

    if (--col < 0)
        col = 0;
    if (--row < 0)
        row = 0;

    for (y = 0; y < hq; y++) {
        for (x = 0; x < wq; x++) {
            int cell = mWidth * (row + y) + (col + x);

            mKind[cell] = PANEL_KIND_FLIP;
            mFace[cell] ^= 1;
            mFlipDelay[cell] = PANEL_FLIP_DELAY_FRAMES;
        }
    }

    Banner_Show(index);
    mFlipDelay[index] = 0;
    mDelay = PANEL_DELAY_48;
    mReplayStep++;
}

void dScMgPanel_c::Answer_StateFindSolution() {
    extern u8 *sPanelPuzzles[];
    extern u8 *sPanelPuzzlesAlt[];
    int found;
    int i;
    int j;
    int li;
    int arr[PANEL_NUM_CELLS];
    int idx;
    int wq;
    int hq;
    int col;
    int row;
    int y;
    int x;

    if (mDelay != 0) {
        mDelay--;
        if ((s16)mDelay < 0) {
            mDelay = 0;
        }
        return;
    }

    found = 0;
    for (i = 0; i < mCount; i++) {
        if (mKind[i] != PANEL_KIND_IDLE) {
            found++;
            break;
        }
    }
    if (found) {
        return;
    }

    for (i = 0; i < PANEL_NUM_CELLS; i++) {
        arr[i] = 0;
    }

    for (j = 0; j < mCount; j++) {
        idx = mFaceSet;
        if (IsAltVariant() != 0) {
            arr[j] = sPanelPuzzlesAlt[idx][j];
        } else {
            arr[j] = sPanelPuzzles[idx][j];
        }
    }

    for (li = 0; li < mFlipCount; li++) {
        idx = mFlipAt[li];
        wq = PANEL_FLIP_LARGE;
        hq = PANEL_FLIP_LARGE;
        col = idx % mWidth;
        row = idx / mWidth;
        if (col == 0 || col == mWidth - 1) {
            wq = PANEL_FLIP_SMALL;
        }
        if (row == 0 || row == mWidth - 1) {
            hq = PANEL_FLIP_SMALL;
        }
        if (--col < 0) {
            col = 0;
        }
        if (--row < 0) {
            row = 0;
        }
        for (y = 0; y < hq; y++) {
            for (x = 0; x < wq; x++) {
                arr[mWidth * (row + y) + (col + x)] ^= 1;
            }
        }
    }

    for (j = 0; j < mCount; j++) {
        if (mFace[j] != arr[j]) {
            mKind[j] = PANEL_KIND_FLIP;
            mFace[j] ^= 1;
            mFastFlip[j] = 1;
        }
    }

    mDelay = PANEL_DELAY_64;
    mInputState = ANSWER_FLIP_SOLUTION;
    mReplayStep = 0;
}

void dScMgPanel_c::Answer_StateResetBoard() {
    if (mDelay != 0) {
        mDelay--;
        if ((s16)mDelay < 0) {
            mDelay = 0;
        }
        return;
    } else {
        int k;
        for (k = 0; k < mCount; k++) {
            mKind[k] = PANEL_KIND_FLIP;
            mFace[k] ^= 1;
            mFastFlip[k] = 1;
        }
        mInputState = ANSWER_FIND_SOLUTION;
        mDelay = PANEL_DELAY_32;
    }
}

void dScMgPanel_c::Answer_StateWaitButton() {
    u8 idx;
    s32 b;
    s32 dx;
    s32 dy;

    if (mBusy != 0) {
        return;
    }
    idx = gActivePlayerSlot;
    b = 0;
    if (gTouchInfo[idx].held != 0) {
        b = (gTouchInfo[idx].edge != 0);
    }
    if (b == 0) {
        return;
    }
    dx = gTouchInfo[idx].x - PANEL_ANSWER_BUTTON_X;
    dy = gTouchInfo[idx].y - PANEL_ANSWER_BUTTON_Y;
    if (dx < -PANEL_ANSWER_BUTTON_HALF_W) {
        return;
    }
    if (dx > PANEL_ANSWER_BUTTON_HALF_W) {
        return;
    }
    if (dy < -PANEL_ANSWER_BUTTON_HALF_H) {
        return;
    }
    if (dy > PANEL_ANSWER_BUTTON_HALF_H) {
        return;
    }
    mInputState = ANSWER_RESET_BOARD;
    mState = SCENE_SHOW_ANSWER;
    mDelay = PANEL_DELAY_32;
}

void dScMgPanel_c ::Answer_Update() {
    extern PanelStateFn sPanelAnswerStateTable[];
    if (IsAltVariant() != 0)
        return;
    (this->*sPanelAnswerStateTable[mInputState])();
    Banner_Update();
}

void dScMgPanel_c::UpdateMoves() {
    if (mDelay != 0) {
        mDelay--;
        if ((s16)mDelay < 0)
            mDelay = 0;
        return;
    }

    {
        int found = 0;
        int i;
        int n = mCount;
        for (i = 0; i < n; i++) {
            if (mKind[i] != PANEL_KIND_IDLE) {
                found++;
                break;
            }
        }
        if (found)
            return;
    }

    if (mTouchCount == PANEL_NONE) {
        mTouchCount = 0;
        mState = SCENE_PLAY;
        SetSlideFlag();
        ReloadSlideDelay();
        return;
    }

    mTouchCount--;

    if (mTouchCount == PANEL_NONE) {
        mTouchCount = 0;
        mState = SCENE_PLAY;
        mMovesUsed = 0;
        SetSlideFlag();
        ReloadSlideDelay();
        return;
    }

    {
        u8 slot = mTouchCount;
        int hq = PANEL_FLIP_LARGE;
        int index = mTouchLog[slot];
        int w = mWidth;
        int wq = PANEL_FLIP_LARGE;
        int col = index % w;
        int row = index / w;
        int x, y;

        if (col == 0 || col == w - 1)
            wq = PANEL_FLIP_SMALL;
        if (row == 0 || row == w - 1)
            hq = PANEL_FLIP_SMALL;
        if (--col < 0)
            col = 0;
        if (--row < 0)
            row = 0;

        for (y = 0; y < hq; y++) {
            for (x = 0; x < wq; x++) {
                int cell = mWidth * (row + y) + (col + x);
                mKind[cell] = PANEL_KIND_FLIP;
                mFace[cell] ^= 1;
                mFlipDelay[cell] = PANEL_FLIP_DELAY_FRAMES;
                mFastFlip[cell] = 1;
            }
        }
        mFlipDelay[index] = 0;
        Sound::PlayBank2_2D(NCS_SE_MGS_PNLBACK);
    }
}

void dScMgPanel_c::DrawPanels() {
    extern OamAttr *sPanelSprites[];
    int x;
    int y;
    int spritePriority;
    int kind;
    int face;
    int spriteIndex;
    int panel;

    for (panel = 0; panel < mCount; panel++) {
        if (mVisible[panel] != 0) {
            spritePriority = 0;

            if (mState == SCENE_RESULT) {
                spritePriority = 1;
            }

            kind = mKind[panel];
            face = mFace[panel];
            x = mX[panel] >> 12;
            y = mY[panel] >> 12;

            spriteIndex = face * PANEL_FACE_FRAMES;
            if (kind == 1) {
                int flipFrame = mFlipFrame[panel];
                spriteIndex = sPanelFlipFrameSprites[face * PANEL_FLIP_FRAMES + flipFrame];
            }

            Mg_RenderSubSpritePalMtx(sPanelSprites[spriteIndex], x, y, -1, spritePriority, 0);

            if (mState == SCENE_INTRO) {
                int goalFace = mGoal[panel];
                int goalFrame = mGoalFrame;
                DrawOamSprite(sPanelSprites[goalFace * PANEL_FACE_FRAMES + goalFrame], x, y, 0);
            } else {
                int goalFace = mGoal[panel];
                DrawOamSprite(sPanelSprites[goalFace * PANEL_FACE_FRAMES], x, y, 0);
            }
        }
    }
}

void dScMgPanel_c::CountMatches() {
    int i;

    for (i = 0; i < mCount; i++) {
        if (mFace[i] != mGoal[i]) {
            mKind[i] = PANEL_KIND_BLINK;
            mAnimTimer[i] = 0;
        }
    }
}

void dScMgPanel_c::CountFlipping() {
    int cnt;
    int i;
    cnt = 0;
    if (mBusy != 0)
        return;

    for (i = 0; i < mCount; i++) {
        if (mFace[i] != mGoal[i]) {
            cnt++;
            break;
        }
    }
    if (cnt != 0)
        return;

    mState = SCENE_RESULT;
    mSolved = 1;
    mResultTimer = PANEL_RESULT_SHORT_FRAMES;
}

void dScMgPanel_c::CheckSolved() {
    int found;
    int i;
    if (mBusy == 0)
        return;
    if (mCheckDelay == 0)
        return;
    mCheckDelay--;
    if (mCheckDelay != 0)
        return;
    found = 0;
    for (i = 0; i < mCount; i++) {
        if (mFace[i] != mGoal[i]) {
            found++;
            break;
        }
    }
    if (found != 0)
        return;
    Sound::PlayBank2_2D(NCS_SE_MGS_SITAHIT);
}

/* Accept a new touch within 16 pixels of a panel centre, flip its clipped
   3x3 neighbourhood, and record the move. */
void dScMgPanel_c::UpdateTouch() {
    u8 playerSlot;
    int n;
    int i;
    int touchX, touchY;

    if (mBusy != 0)
        return;

    playerSlot = gActivePlayerSlot;
    n = 0;
    if (gTouchInfo[playerSlot].held != 0)
        n = gTouchInfo[playerSlot].edge != 0;
    if (n == 0)
        return;

    i = 0;
    n = mCount;
    if (n <= 0)
        return;

    {
        TouchInfo *touch = &gTouchInfo[playerSlot];
        touchX = touch->x;
        touchY = touch->y;
    }

    do {
        int dx = touchX - (mX[i] >> 12);
        int dy = touchY - (mY[i] >> 12);
        if (dx >= -PANEL_CELL_HIT_HALF && dx <= PANEL_CELL_HIT_HALF && dy >= -PANEL_CELL_HIT_HALF &&
            dy <= PANEL_CELL_HIT_HALF) {
            int flipWidth = PANEL_FLIP_LARGE;
            int flipHeight = PANEL_FLIP_LARGE;
            int gridWidth, col, row;

            mTouchLog[mTouchCount] = i;
            mTouchCount++;
            gridWidth = mWidth;
            col = i % gridWidth;
            row = i / gridWidth;

            if (col == 0 || col == gridWidth - 1)
                flipWidth = PANEL_FLIP_SMALL;
            if (row == 0 || row == gridWidth - 1)
                flipHeight = PANEL_FLIP_SMALL;

            if (--col < 0)
                col = 0;
            if (--row < 0)
                row = 0;

            {
                int y;
                for (y = 0; y < flipHeight; y++) {
                    int x;
                    for (x = 0; x < flipWidth; x++) {
                        int index = mWidth * (row + y) + (col + x);
                        mKind[index] = PANEL_KIND_FLIP;
                        mFace[index] ^= 1;
                        mFlipDelay[index] = PANEL_FLIP_DELAY_FRAMES;
                    }
                }
            }

            mFlipDelay[i] = 0;
            mCheckDelay = PANEL_CHECK_DELAY_FRAMES;
            mMovesUsed++;
            Sound::PlayBank2_2D(NCS_SE_MGS_PNLTURN);
            TickSlideDelay();
            return;
        }
    } while (++i < n);
}

/* Show every panel (intro end). */
void dScMgPanel_c::ShowAllPanels() {
    int i;
    for (i = 0; i < mCount; i++) {
        mVisible[i] = 1;
    }
}

/* Flip the faces in the 3x3 neighbourhood centred on panel `idx`, clipped at
   the board edges.  The same walk appears in Answer_StateFlipSolution,
   UpdateMoves and UpdateTouch; only this one touches the face
   table alone. */
void dScMgPanel_c::FlipAt(int index) {
    int w = mWidth;
    int wq = PANEL_FLIP_LARGE;
    int hq = PANEL_FLIP_LARGE;
    int col = index % w;
    int row = index / w;
    if (col == 0 || col == w - 1)
        wq = PANEL_FLIP_SMALL;
    if (row == 0 || row == w - 1)
        hq = PANEL_FLIP_SMALL;
    col = col - 1;
    if (col < 0)
        col = 0;
    row = row - 1;
    if (row < 0)
        row = 0;
    int y, x;
    for (y = 0; y < hq; y++) {
        for (x = 0; x < wq; x++) {
            mFace[mWidth * (row + y) + (col + x)] ^= 1;
        }
    }
}

/* Layout pass: reads the panel layout (x and y from the layout tables,
   face from the face table picked by IsAltVariant), draws mFlips random picks
   through FlipAt, and retries the whole thing until
   HasDuplicateRows accepts it, at least one panel face differs from its
   copy, and no two picks are the same panel.

   Register shape: the loop-1 counter and the loop-2 counter are DIFFERENT
   locals (i, j); a single `i` for both loops colours out of the callee-saved
   band (r5) no matter where it is declared. With them split, the declaration
   order i, v, cnt2, j, cnt1, pd, pe is what puts i and j on r7, v on sb, cnt2
   on r8, cnt1 on r6 and the ded0 table pointer on r5; every other slot for j
   rotates loop 2 or loop 1. The pd/pe pointer locals keep the byte tables
   hoisted above the do-loop and the [idx4] reload inside it. */
void dScMgPanel_c::DealPuzzle() {
    extern u16 *sPanelPuzzleXPerMode[];
    extern u16 *sPanelPuzzleYPerMode[];
    extern u8 *sPanelPuzzlesAlt[];
    extern u8 *sPanelPuzzles[];
    int i;
    int v;
    int cnt2;
    int j;
    int cnt1;
    u8 **pd;
    u8 **pe;
    int mismatch, dup, a, b, k;
    do {
        mFlipCount = 0;
        for (i = 0; i < (cnt1 = mCount); i++) {
            int m = mWidth - PANEL_MIN_WIDTH;
            int idx4 = mFaceSet;
            mX[i] = sPanelPuzzleXPerMode[m][i] << 12;
            mY[i] = sPanelPuzzleYPerMode[m][i] << 12;
            pe = sPanelPuzzles;
            pd = sPanelPuzzlesAlt;
            if (IsAltVariant()) {
                mFace[i] = pd[idx4][i];
                mGoal[i] = pd[idx4][i];
            } else {
                mFace[i] = pe[idx4][i];
                mGoal[i] = pe[idx4][i];
            }
        }
        cnt2 = mFlips;
        for (j = 0; j < cnt2; j++) {
            u32 rnd = RandomIntInternal(&gMinigameRng.value);
            u32 s = (rnd >> 16) & PANEL_RAND_MASK;
            v = (cnt1 * s) >> 15;
            FlipAt(v);
            mFlipAt[mFlipCount] = v;
            mFlipCount++;
        }
        mismatch = 0;
        for (k = 0; k < mCount; k++) {
            if (mFace[k] != mGoal[k]) {
                mismatch++;
                break;
            }
        }
        dup = 0;
        for (a = 0; a < cnt2; a++) {
            for (b = a + 1; b < cnt2; b++) {
                if (mFlipAt[a] == mFlipAt[b]) {
                    dup++;
                    break;
                }
            }
        }
        if (dup != 0)
            mismatch = 0;
    } while (HasDuplicateRows() == 0 || mismatch == 0);
}

/* The 15-bit random draw, used a dozen times below. */
#define PANEL_RAND ((((u32)RandomIntInternal(&gMinigameRng.value)) >> 16) & 0x7fff)

void dScMgPanel_c::ScramblePanels() {
    extern u8 sPanelScrambleFlipEnabled[];
    extern u8 sPanelScrambleFlips[];
    extern u8 sPanelScrambleWidths[];
    extern u8 sPanelScrambleFlipEnabledAlt[];
    extern u8 sPanelScrambleFlipsAlt[];
    extern u8 sPanelPuzzleSizes[];
    int t = mLevel;
    if (IsAltVariant() != 0) {
        int nv;
        if (t >= PANEL_NUM_PUZZLES) {
            t = (PANEL_RAND * PANEL_NUM_PUZZLES) >> 15;
            if (t == mLastPuzzle) {
                t += ((PANEL_RAND * (PANEL_NUM_PUZZLES - 1)) >> 15) + 1;
                if (t >= PANEL_NUM_PUZZLES)
                    t -= PANEL_NUM_PUZZLES;
            }
        }
        if (sPanelScrambleFlipEnabled[t] != 0 || mDealt == 0) {
            if (mDealt == 0)
                mDealt += 1;
            nv = (PANEL_RAND * PANEL_NUM_FACE_SETS) >> 15;
            if (nv == mFaceSet) {
                nv = (nv + (((PANEL_RAND * (PANEL_NUM_FACE_SETS - 1)) >> 15) + 1)) & (PANEL_NUM_FACE_SETS - 1);
            }
            mFaceSet = nv;
        }
        mWidth = sPanelScrambleWidths[t];
        mCount = mWidth * mWidth;
        mFlips = sPanelScrambleFlips[t];
        mLastPuzzle = t;
    } else {
        int nv;
        while (t >= PANEL_NUM_PUZZLES_ALT)
            t -= PANEL_NUM_PUZZLES_ALT;
        if (sPanelScrambleFlipEnabledAlt[t] != 0 || mDealt == 0) {
            if (mDealt == 0)
                mDealt += 1;
            nv = (PANEL_RAND * 4) >> 15;
            if (sPanelPuzzleSizes[t] == PANEL_MAX_WIDTH) {
                nv = ((PANEL_RAND * PANEL_MAX_WIDTH) >> 15) + PANEL_MIN_WIDTH; /* face sets 4..8 for the 5-wide boards */
            }
            if (nv == mFaceSet) {
                if (sPanelPuzzleSizes[t] == PANEL_MIN_WIDTH) {
                    nv = (nv + (((PANEL_RAND * 3) >> 15) + 1)) & 3; /* adds 1..3, wraps at 4 */
                } else {
                    nv = nv + (((PANEL_RAND * 4) >> 15) + 1);
                    if (nv >= PANEL_MAX_WIDTH + PANEL_MIN_WIDTH)
                        nv -= PANEL_MAX_WIDTH;
                }
            }
            mFaceSet = nv;
        }
        mWidth = sPanelPuzzleSizes[t];
        mCount = mWidth * mWidth;
        mFlips = sPanelScrambleFlipsAlt[t];
    }
}
#undef PANEL_RAND

int dScMgPanel_c::HasDuplicateRows() {
    int i, bad, j;

    /* Refuse a pick set that repeats any of the last five. */
    for (i = 0; i < PANEL_HISTORY_ROWS; i++) {
        bad = 0;
        for (j = 0; j < PANEL_HISTORY_COLS; j++) {
            if (mFlipAt[j] != mPastFlips[i][j]) {
                bad = 1;
                break;
            }
        }
        if (bad == 0)
            return 0;
    }
    /* Shift the history down one row, then record this pick set as row 0. */
    {
        int r, k;
        for (r = 0; r < PANEL_HISTORY_ROWS - 1; r++) {
            for (k = 0; k < PANEL_HISTORY_COLS; k++) {
                mPastFlips[r + 1][k] = mPastFlips[r][k];
            }
        }
    }
    for (i = 0; i < PANEL_HISTORY_COLS; i++) {
        mPastFlips[0][i] = mFlipAt[i];
    }
    return 1;
}

void dScMgPanel_c::ClearGrid() {
    int i, j;
    for (i = 0; i < PANEL_HISTORY_ROWS; i++) {
        for (j = 0; j < PANEL_HISTORY_COLS; j++) {
            mPastFlips[i][j] = PANEL_NONE;
        }
    }
}

/* Clear the whole board back to its start-of-round state: the 36 parallel
   panel arrays, the state word, the pick list (0xff = no pick) and the
   cursor, then hand off to the three subsystem resets. */
void dScMgPanel_c::ResetRound() {
    int i;
    for (i = 0; i < PANEL_NUM_CELLS; i++) {
        mX[i] = 0;
        mY[i] = 0;
        mFlipFrame[i] = 0;
        mAnimTimer[i] = 0;
        mFlipDelay[i] = 0;
        mFace[i] = 0;
        mKind[i] = PANEL_KIND_IDLE;
        mGoal[i] = 0;
        mVisible[i] = 0;
        mFastFlip[i] = 0;
    }
    mState = SCENE_INIT;
    mBusy = 0;
    mResultTimer = 0;
    mUnusedDelay = 0;
    mFlipCount = 0;
    mMovesUsed = 0;
    mCredits = 0;
    for (i = 0; i < PANEL_FLIP_LOG_SIZE; i++) {
        mFlipAt[i] = PANEL_NONE;
    }
    for (i = 0; i < PANEL_TOUCH_LOG_SIZE; i++) {
        mTouchLog[i] = 0;
    }
    mTouchCount = 0;
    mInputState = ANSWER_WAIT_BUTTON;
    mSlide = 0;
    mSlideY = 0;
    mSlideVel = 0;
    mUnusedSlideWord = 0;
    mHold = 0;
    mSlideStep = INTRO_CARD_START;
    mSlideFlag = 0;
    mSlideOn = 0;
    mBanner.x = 0;
    mBanner.y = 0;
    mBanner.timer = 0;
    mBanner.active = 0;
    mBanner.visible = 0;
    mBanner.state = BANNER_POP_UP;
    mSolved = 0;
    mScrollFrames = 0;
    Shake_Stop();
    Scroll_Stop();
    Particle_ClearAll();
}

void dScMgPanel_c::Panel_StartAll() {
    int i;
    for (i = 0; i < mWidth; i++) {
        mKind[i] = PANEL_KIND_FALL;
    }
}

void dScMgPanel_c::Panel_StateFall(int index) {
    int old = mY[index];
    mY[index] = old + FX32_CONST(16);
    if ((mY[index] >> 12) >= PANEL_FALL_END_Y) {
        mKind[index] = PANEL_KIND_IDLE;
        mVisible[index] = 0;
    }

    /* Hand the fall on to the panel directly below, unless this one is already
       on the bottom row or the one below has not come far enough down yet.
       The row/column split is a subtract loop, not a divide, and the nested
       blocks are what keep it that way -- flattening them costs 18 words. */
    {
        u8 *flag = &mFastFlip[index];
        if (*flag != 0)
            return;
        {
            int col = index;
            int row = 0;
            int div = mWidth;
            if (index >= div) {
                do {
                    col -= div;
                    row++;
                } while (col >= div);
            }
            if (row == div - 1) {
                *flag = 1;
                return;
            }
            {
                int nxt = (row + 1) * div + col;
                if (((mY[nxt] - mY[index]) >> 12) > 0)
                    return;
                *flag = 1;
                mKind[nxt] = PANEL_KIND_FALL;
            }
        }
    }
}

void dScMgPanel_c::Panel_StateBlink(int idx) {
    mAnimTimer[idx]++;
    if ((mAnimTimer[idx] >> 3) & 1) {
        mVisible[idx] = 1;
    } else {
        mVisible[idx] = 0;
    }
    if (mAnimTimer[idx] < PANEL_ANIM_FRAMES)
        return;
    mAnimTimer[idx] = 0;
    mKind[idx] = PANEL_KIND_IDLE;
    mVisible[idx] = 1;
}

/*
 * Per-panel flip tick for one panel (index).
 * Bumps mBusy.  If the panel's mFlipDelay is running, count it down and
 * clamp at zero; otherwise advance its mAnimTimer and, once it reaches
 * the limit (4 while mFastFlip is set, else 8), reset it, step mFlipFrame
 * and end the flip past 5 by clearing mKind.
 */
void dScMgPanel_c::Panel_StateFlip(int index) {
    mBusy++;
    if (mFlipDelay[index] != 0) {
        mFlipDelay[index]--;
        if ((s16)mFlipDelay[index] < 0) {
            mFlipDelay[index] = 0;
        }
    } else {
        mAnimTimer[index]++;
        u32 limit = mFastFlip[index] != 0 ? PANEL_FAST_FLIP_TICKS : PANEL_FLIP_TICKS;
        if (mAnimTimer[index] < limit) {
            return;
        }
        mAnimTimer[index] = 0;
        mFlipFrame[index]++;
        if (mFlipFrame[index] >= PANEL_FLIP_FRAMES) {
            mFlipFrame[index] = 0;
            mKind[index] = PANEL_KIND_IDLE;
        }
    }
}

void dScMgPanel_c::Panel_StateIdle(int index) {
    mFastFlip[index] = 0;
}

void dScMgPanel_c::Scene_StateGameOver() {
    extern PanelStateFnI sPanelPanelStateTable[];
    int i;
    for (i = 0; i < mCount; i++) {
        (this->*sPanelPanelStateTable[mKind[i]])(i);
    }
    if (mResultTimer == 0)
        return;
    mResultTimer--;
    if ((s16)mResultTimer > 0)
        return;
    mResultTimer = 0;
    Mg_SetSharedState(MG_STATE_GAME_OVER);
    mPromptEnabled = 0;
    mCreditsOn = 0;
    ClearSlideFlag();
}

void dScMgPanel_c::Scene_StateResult() {
    extern PanelStateFnI sPanelPanelStateTable[];
    int found;
    int i;

    IntroCard_Update();
    found = 0;
    for (i = 0; i < mCount; i++) {
        (this->*sPanelPanelStateTable[mKind[i]])(i);
        if (mKind[i] != PANEL_KIND_IDLE)
            found++;
    }
    if (found != 0)
        return;

    if (mResultTimer != 0) {
        mResultTimer--;
        if (mSolved == 0) {
            int hit;
            u8 index;
            hit = 0;
            index = gActivePlayerSlot;
            if (gTouchInfo[index].held != 0) {
                if (gTouchInfo[index].edge != 0)
                    hit = 1;
            }
            if (hit)
                mResultTimer = 0;
        }
        if ((s16)mResultTimer > 0)
            return;
        mResultTimer = 0;
        if (mSolved != 0) {
            dScMgBase_c *g;
            Scroll_Start();
            Mg_SetSharedState(MG_STATE_ROUND_CLEAR);
            ClearSlideFlag();
            mCreditsOn = 0;
            mPromptEnabled = 0;
            g = gMgScene;
            if (g != 0) {
                if (g->mHudScore < MG_COUNTER_MAX)
                    g->mHudScore++;
                if (g->mHudScore > g->mBestHudScore)
                    g->mBestHudScore = g->mHudScore;
            }
            Mg_SubmitScore(gMgScene != 0 ? gMgScene->mHudScore : 0);
            return;
        }
        mResultTimer = PANEL_RESULT_PAUSE_FRAMES;
        mState = SCENE_GAME_OVER;
        Panel_StartAll();
        return;
    }
    Scroll_Update();
    mScrollFrames++;
}

void dScMgPanel_c::Scene_StateShowAnswer() {
    extern PanelStateFnI sPanelPanelStateTable[];
    int i;
    IntroCard_Update();
    Answer_Update();
    for (i = 0; i < mCount; i++) {
        (this->*sPanelPanelStateTable[mKind[i]])(i);
    }
}

void dScMgPanel_c::Scene_StateRewind() {
    extern PanelStateFnI sPanelPanelStateTable[];
    int i;
    IntroCard_Update();
    mBusy = 1;
    UpdateMoves();
    for (i = 0; i < mCount; i++) {
        (this->*sPanelPanelStateTable[mKind[i]])(i);
    }
}

void dScMgPanel_c::Scene_StateShowMisses() {
    extern PanelStateFnI sPanelPanelStateTable[];
    u8 index;
    int found;
    int i;
    IntroCard_Update();
    found = 0;
    mBusy = 1;
    for (i = 0; i < mCount; i++) {
        index = mKind[i];
        (this->*sPanelPanelStateTable[index])(i);
        if (index != 0)
            found++;
    }
    if (found == 0) {
        mState = SCENE_REWIND;
        mClear = 1;
        mDelay = PANEL_DELAY_64;
    }
}

void dScMgPanel_c::Scene_StatePlay() {
    extern PanelStateFnI sPanelPanelStateTable[];
    int i;
    UpdateTouch();
    IntroCard_Update();
    mBusy = 0;
    for (i = 0; i < mCount; i++) {
        (this->*sPanelPanelStateTable[mKind[i]])(i);
    }
    CheckSolved();
    CountFlipping();
    StartSolveCheck();
}

void dScMgPanel_c::Scene_StateIntro() {
    if (mIntro == 0) {
        IntroCard_Update();
        mGoalTimer = 0;
        mGoalFrame = PANEL_GOAL_LAST_FRAME;
        return;
    }
    mGoalTimer += 1;
    if (mGoalTimer >= PANEL_GOAL_FRAME_TICKS) {
        mGoalTimer = 0;
        mGoalFrame -= 1;
    }
    if (mGoalFrame == 0)
        mState = SCENE_PLAY;
}

void dScMgPanel_c::Scene_StateInit() {
    IntroCard_Start();
    mState = SCENE_INTRO;
    mIntro = 0;
}

/* The four class methods can't sit in an `extern "C"` region, so a
 * declaration inside them would get C++ linkage and name a symbol the ROM
 * doesn't have. Their callees are declared here instead, below every helper,
 * so the helpers' own declarations are untouched. Data declarations are not
 * mangled, so those stay in the bodies. */
extern "C" {

extern void Deallocate(void *);
extern int GetOwnerLanguage(void);
extern void *LoadFile(int handle);
extern void DecompressLZ16(void *src, void *dst);
extern void FreeGfxSlotsById(int arg);
extern void SetSubBg0Offset(int, int);
/* local extern: nitro/gx/gx_load.h leaves GX_LoadBG3Scr out until
 * decl_common.h's non-const spelling of it goes. */
extern void GX_LoadBG3Scr(void *, u32, u32);
extern void Mg_SubmitScore(int);
extern void Mg_SetTopScreenYOffset(int);
extern void Mg_ShowBanner(int, int, int, int, int, s16);
extern void Mg_DrawScoreTally(void *a, int b, int c, int d);

} /* extern "C" */

/* Vtable slot 18, an override of dScMgBase_c::StartRound(int).  The
   signature has to repeat the base declaration exactly or mwcc appends a new
   slot instead of overriding it. */

void dScMgPanel_c::StartRound(int flag) {
    extern u8 gSubScreenLayers;

    if (flag == MG_STATE_ROUND_CLEAR) {
        mLevel++;
        if (mLevel > PANEL_MAX_LEVEL)
            mLevel = PANEL_MAX_LEVEL;
    } else {
        mUnusedFlag = 0;
        mLevel = 0;
        if (mLevel > PANEL_MAX_LEVEL)
            mLevel = PANEL_MAX_LEVEL;

        if (gMgScene != 0)
            gMgScene->mHudScore = 0;

        Mg_SubmitScore(gMgScene != 0 ? gMgScene->mHudScore : 0);
    }

    FreeGfxSlotsById(MG_BANNER_NONE);
    ResetRound();
    ScramblePanels();
    DealPuzzle();
    Shake_Start();

    mCredits = PANEL_START_CREDITS;
    mState = SCENE_INIT;
    Mg_ShowBanner(MG_BANNER_LEVEL, PANEL_BANNER_X, PANEL_BANNER_Y, 0, -1, MG_BANNER_STYLE_AUTO);
    SetSubBg0Offset(0, 0);

    gSubScreenLayers &= ~DISPLAY_LAYER_BG0;
}

/* Vtable slot 9. */
s32 dScMgPanel_c::Render() {
    DrawScoreTally(PANEL_TALLY_X, PANEL_TALLY_Y, 1);
    DrawCursor();
    DrawHud();
    Particle_DrawAll();
    Banner_Draw();
    DrawPanels();
    return 1;
}

/* Vtable slot 6.  One frame of the current state, dispatched through the
   descriptor pair at sPanelSceneStateTable. */
s32 dScMgPanel_c::Behavior() {
    extern PanelStateFn sPanelSceneStateTable[];
    (this->*sPanelSceneStateTable[mState])();
    Shake_Update();
    Particle_UpdateAll();
    return 1;
}

/* Vtable slot 0.  Brings up both screens' backgrounds, loads the panel and
   message graphics for the owner's language, then resets the board. */

s32 dScMgPanel_c::InitResources() {
    extern u8 gMainScreenLayers;
    extern u8 gSubScreenLayers;
    char *b;
    volatile u16 mainFill;
    volatile u16 subFill;
    void *file;
    void *msgFile;

    gMainScreenLayers |= DISPLAY_LAYER_BG3;
    G2_SetBG3Priority(1);
    G2_BG3Mosaic(false);
    G2_SetBG3Offset(0, 0);
    G2_SetBG3Priority(1);
    G2_SetBG3ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x9000,
                         GX_BG_CHARBASE_0x10000);

    file = LoadFile(ASSET_D_2D_MG_BG_PAZZLE_PANEL_NCG_BIN);
    DecompressLZ16(file, (void *)((int)G2_GetBG3CharPtr() + PANEL_BG3_CHAR_OFFSET));
    Deallocate(file);

    file = LoadFile(ASSET_D_2D_MG_BG_PAZZLE_PANEL_NCL_BIN);
    GX_LoadBGPltt(file, PANEL_BG_PLTT_OFFSET, PANEL_BG_PLTT_BYTES);
    Deallocate(file);

    file = LoadFile(ASSET_D_2D_MG_BG_PAZZLE_PANEL_UP_NSC_BIN);
    GX_LoadBG3Scr(file, 0, PANEL_SCREEN_BYTES);
    Deallocate(file);

    gMainScreenLayers |= DISPLAY_LAYER_BG2;
    G2_BG2Mosaic(false);
    G2_SetBG2Offset(0, 0);
    G2_SetBG2Priority(1);
    G2_SetBG2ControlText(GX_BG_SCRSIZE_TEXT_256x512, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0xa000,
                         GX_BG_CHARBASE_0x10000);

    b = (char *)G2_GetBG2ScrPtr();
    mainFill = PANEL_BG_FILL;
    MI_CpuFill16(b, mainFill, PANEL_FILL_BYTES);

    file = LoadFile(ASSET_D_2D_YOSIFINX_NORMAL_NSC_BIN);
    GX_LoadBG2Scr(file, PANEL_SCREEN_BYTES, PANEL_SCREEN_BYTES);
    Deallocate(file);

    msgFile = LoadFile(ASSET_D_2D_MG_PAZZLE_PANEL_NCG_BIN);
    if (GetOwnerLanguage() == OWNER_LANGUAGE_SPANISH) {
        msgFile = LoadFile(ASSET_D_2D_MG_PAZZLE_PANEL_S_NCG_BIN);
    } else if (GetOwnerLanguage() == OWNER_LANGUAGE_ITALIAN) {
        msgFile = LoadFile(ASSET_D_2D_MG_PAZZLE_PANEL_I_NCG_BIN);
    } else if (GetOwnerLanguage() == OWNER_LANGUAGE_GERMAN) {
        msgFile = LoadFile(ASSET_D_2D_MG_PAZZLE_PANEL_G_NCG_BIN);
    } else if (GetOwnerLanguage() == OWNER_LANGUAGE_FRENCH) {
        msgFile = LoadFile(ASSET_D_2D_MG_PAZZLE_PANEL_F_NCG_BIN);
    }

    file = LoadFile(ASSET_D_2D_MG_PAZZLE_PANEL_NCL_BIN);
    DecompressLZ16(msgFile, G2_GetOBJCharPtr());
    GX_LoadOBJPltt(file, 0, PANEL_OBJ_PLTT_BYTES);

    gSubScreenLayers |= DISPLAY_LAYER_BG3;
    G2S_SetBG3Priority(1);
    G2S_BG3Mosaic(false);
    G2S_SetBG3Offset(0, 0);
    G2S_SetBG3Priority(1);
    G2S_SetBG3ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x1000,
                          GX_BG_CHARBASE_0x10000);

    {
        void *subFile = LoadFile(ASSET_D_2D_MG_BG_PAZZLE_PANEL_NCG_BIN);
        DecompressLZ16(subFile, ((char *)G2S_GetBG3CharPtr() + PANEL_BG3_CHAR_OFFSET));
        Deallocate(subFile);

        subFile = LoadFile(ASSET_D_2D_MG_BG_PAZZLE_PANEL_NCL_BIN);
        GXS_LoadBGPltt(subFile, PANEL_BG_PLTT_OFFSET, PANEL_BG_PLTT_BYTES);
        Deallocate(subFile);

        subFile = LoadFile(ASSET_D_2D_MG_BG_PAZZLE_PANEL_DOWN_NSC_BIN);
        GXS_LoadBG3Scr(subFile, 0, PANEL_SCREEN_BYTES);
        Deallocate(subFile);

        gSubScreenLayers |= DISPLAY_LAYER_BG2;
        G2S_BG2Mosaic(false);
        G2S_SetBG2Offset(0, 0);
        G2S_SetBG2Priority(1);
        G2S_SetBG2ControlText(GX_BG_SCRSIZE_TEXT_256x512, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x2000,
                              GX_BG_CHARBASE_0x10000);

        b = (char *)G2S_GetBG2ScrPtr();
        subFill = PANEL_BG_FILL;
        MI_CpuFill16(b, subFill, PANEL_FILL_BYTES);

        subFile = LoadFile(ASSET_D_2D_YOSIFINX_NORMAL_NSC_BIN);
        GXS_LoadBG2Scr(subFile, 0, PANEL_SCREEN_BYTES);
        Deallocate(subFile);

        G2S_SetBG0Priority(0);
        G2S_SetBG0Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x3000,
                          GX_BG_CHARBASE_0x10000, GX_BG_EXTPLTT_01);

        subFile = LoadFile(ASSET_D_2D_YOSIFINX_BIKKURI_NSC_BIN);
        GXS_LoadBG0Scr(subFile, 0, PANEL_SCREEN_BYTES);
        Deallocate(subFile);
    }

    DecompressLZ16(msgFile, G2S_GetOBJCharPtr());
    GXS_LoadOBJPltt(file, 0, PANEL_OBJ_PLTT_BYTES);
    Deallocate(msgFile);
    Deallocate(file);

    FreeGfxSlotsById(MG_BANNER_NONE);
    ResetRound();
    ClearGrid();

    mDealt = 0;
    mUnusedFlag = 0;
    mFaceSet = PANEL_NONE;

    ScramblePanels();
    DealPuzzle();
    IntroCard_Start();
    Shake_Start();

    mState = SCENE_INTRO;
    mIntro = 0;
    mCredits = PANEL_START_CREDITS;

    Mg_SetTopScreenYOffset(PANEL_TOP_SCREEN_Y_OFFSET);
    Mg_ShowBanner(MG_BANNER_LEVEL, PANEL_BANNER_X, PANEL_BANNER_Y, 0, -1, MG_BANNER_STYLE_AUTO);
    mHudScore = 0;
    return 1;
}

dScMgPanel_c *dScMgPanel_c_classInit() {
    return new dScMgPanel_c;
}

/* The state tables, in the order the static initializer fills them. Each
   entry's {function, 0} record is a compiler temporary in .data. The two
   sprite triples (OamAttr lists) are copied whole from sPanelFace0Sprites and
   sPanelFace1Sprites. */
extern "C" OamAttr *sPanelFace0Sprites[3];
extern "C" OamAttr *sPanelFace1Sprites[3];

OamAttr *sPanelSprites[6] = {
    sPanelFace0Sprites[0], sPanelFace0Sprites[1], sPanelFace0Sprites[2],
    sPanelFace1Sprites[0], sPanelFace1Sprites[1], sPanelFace1Sprites[2],
};
PanelStateFn sPanelSceneStateTable[8] = {
    &dScMgPanel_c::Scene_StateInit,   &dScMgPanel_c::Scene_StateIntro,
    &dScMgPanel_c::Scene_StatePlay,   &dScMgPanel_c::Scene_StateShowMisses,
    &dScMgPanel_c::Scene_StateRewind, &dScMgPanel_c::Scene_StateShowAnswer,
    &dScMgPanel_c::Scene_StateResult, &dScMgPanel_c::Scene_StateGameOver,
};
PanelStateFnI sPanelPanelStateTable[4] = {
    &dScMgPanel_c::Panel_StateIdle,
    &dScMgPanel_c::Panel_StateFlip,
    &dScMgPanel_c::Panel_StateBlink,
    &dScMgPanel_c::Panel_StateFall,
};
PanelStateFn sPanelAnswerStateTable[4] = {
    &dScMgPanel_c::Answer_StateWaitButton,
    &dScMgPanel_c::Answer_StateResetBoard,
    &dScMgPanel_c::Answer_StateFindSolution,
    &dScMgPanel_c::Answer_StateFlipSolution,
};
PanelStateFn sPanelIntroCardStateTable[5] = {
    &dScMgPanel_c::IntroCard_StateStart, &dScMgPanel_c::IntroCard_StateSlideIn,
    &dScMgPanel_c::IntroCard_StateHold,  &dScMgPanel_c::IntroCard_StateSlideOut,
    &dScMgPanel_c::IntroCard_StateDone,
};
PanelStateFn sPanelBannerStateTable[3] = {
    &dScMgPanel_c::Banner_StatePopUp,
    &dScMgPanel_c::Banner_StateSettle,
    &dScMgPanel_c::Banner_StateIdle,
};
PanelStateFnI sPanelShakeStateTable[3] = {
    &dScMgPanel_c::Shake_StateIdle,
    &dScMgPanel_c::Shake_StateShake,
    &dScMgPanel_c::Shake_StateLoseTry,
};

/* The six-column board's y coordinate per cell (mWidth - 4 == 2). It is
   the third row of sPanelPuzzleYPerMode. */
u16 sPanelPuzzleYMode2[36] = {
    0x0010, 0x0010, 0x0010, 0x0010, 0x0010, 0x0010, // row 0
    0x0030, 0x0030, 0x0030, 0x0030, 0x0030, 0x0030, // row 1
    0x0050, 0x0050, 0x0050, 0x0050, 0x0050, 0x0050, // row 2
    0x0070, 0x0070, 0x0070, 0x0070, 0x0070, 0x0070, // row 3
    0x0090, 0x0090, 0x0090, 0x0090, 0x0090, 0x0090, // row 4
    0x00b0, 0x00b0, 0x00b0, 0x00b0, 0x00b0, 0x00b0, // row 5
};

/* MG_PANEL's base profile: the factory, then the same priority in both
   halfwords. */
BaseSpawnInfo<dScMgPanel_c> g_profile_MG_PANEL = {
    dScMgPanel_c_classInit,
    0x17c,
    0x17c,
};
unsigned int sPanelParticleSprite7[2] = {0x01fc00fc, 0xffff2099};
int sPanelPuzzle7[7];
