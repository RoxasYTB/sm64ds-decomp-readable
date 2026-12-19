//cpp
/* dMeter_c -- the in-game HUD (METER), ov002.
 *
 * One translation unit, twenty functions, the way the cartridge's own build
 * had it: nineteen members, which replaced nineteen one-function shards, plus
 * the METER registry factory. The members' bodies are
 * unchanged apart from spelling: the four members include/dMeter_c.h did not
 * declare are now real methods rather than hand-mangled extern "C" free
 * functions, the offset casts that reached this object's fields are now the
 * field names, and the destructor is inline in the header.
 *
 * dMeter_c derives from dBase_c, and the cartridge says so itself: the
 * __si_class_type_info record _ZTI8dMeter_c points its name
 * word at _ZTS8dMeter_c (the ten bytes "8dMeter_c" and a NUL) and
 * its base word, which is _ZTI7dBase_c. So the class name is
 * the ROM's own, not a coinage. _ZTV8dMeter_c is an eighteen-slot table, the
 * fBase_c shape dBase_c passes down unchanged, and six of those slots plus both
 * destructor variants resolve into this range.
 *
 * THIS TU OWNS THE CLASS VTABLE. The destructor is inline in the class body, so
 * the key function is InitResources -- the first virtual this class declares out
 * of line -- and that anchors _ZTV8dMeter_c (its ov002 storage, 8 bytes before
 * the public address point) here, together with the typeinfo and type-name
 * records it drags in for the whole ancestor chain (dMeter_c, dBase_c, fBase_c).
 * None of that data lies inside this entry's licensed .text range, and it could
 * not be licensed as one interval even if it were: the cartridge puts four
 * unnamed sprite tables between this class's typeinfo pair and the
 * vtable storage, and g_profile_METER immediately below the pair.
 * So dsd keeps supplying the cartridge's own bytes and production isolation
 * discards the emitted duplicates; the manifest's compiler_only_output block
 * licenses each one at its measured ROM home.
 *
 * Inlining the destructor is also what puts D1 and D0 in cartridge order.
 * Written out of line, mwcc emits the synthesized D0 ahead of the written D1 and
 * the licensed .text is no longer ROM-ascending; inlining additionally deletes
 * the homeless D2 that no module gives a symbol to.
 *
 * The registry factory dMeter_c_classInit closes the
 * unit, written as `return new dMeter_c();`. dMap_c's translation unit ends
 * immediately below; src/game/stages/LevelObjects.cpp starts
 * immediately above.
 *
 * FUNCTION ORDER IS THE REVERSE OF THE ROM'S -- mwccarm 2004/b56 emits one
 * .text section per function in reverse source order, so the highest-address ROM
 * function is written first. Do not reorder.
 *
 * leftovers:
 * - The HUD globals are data_ names: symbols.txt has no recovered name for them.
 * - InitResources keeps one launder: the `u16 *` pun on mVsTimer in the
 *   gCurrentSublevel == SUBLEVEL_VS_ISLAND branch (a plain member store emits different code).
 * - gGameMode is CURRENT_GAMEMODE (symbols/verified.tsv); mode 1 is the one
 *   dMap_c draws its VS icons for.
 */

/* Runtime asset handles resolved through the overlay 0 file table. */
enum dMeter_c_AssetId {
    ASSET_D_2D_BTM_ICON_NCG_BIN = 0x0229,
    ASSET_D_2D_BTM_ICON_NCL_BIN = 0x022a,
    ASSET_D_2D_CMN_ICON_E_NCG_BIN = 0x0269,
    ASSET_D_2D_CMN_ICON_F_NCG_BIN = 0x026a,
    ASSET_D_2D_CMN_ICON_G_NCG_BIN = 0x026c,
    ASSET_D_2D_CMN_ICON_I_NCG_BIN = 0x026e,
    ASSET_D_2D_CMN_ICON_S_NCG_BIN = 0x0270,
    ASSET_D_2D_UPR_ICON_P_NCL_BIN = 0x980f
};

/* mHealthMeterState, as UpdateHealthMeter dispatches it. */
#define HEALTH_METER_IDLE          0 /* off screen, waits for a loss or the water */
#define HEALTH_METER_SHOW          1 /* on screen, ticks the shown health toward the real one */
#define HEALTH_METER_WAIT_COUNTERS 2 /* full again: waits for the counters to slide in */
#define HEALTH_METER_SPEND_LIFE    3 /* holds, then takes a life and slides the counters out */
#define HEALTH_METER_HIDE          4 /* holds, then slides off to HEALTH_METER_IDLE */
#define HEALTH_METER_HIDE_FOR_STAR 5 /* slides off while a star is collected */
#define HEALTH_METER_STAR_HIDDEN   6 /* off screen until the star is collected */

/* The health the meter shows when full. */
#define METER_FULL_HEALTH 8

/* HUD layout, in pixels of the 256x192 screens (y grows downward). */
#define METER_DIGIT_WIDTH      9  /* the counters' digits are drawn this far apart */
#define METER_NUM_DIGITS       3  /* a counter prints up to three digits */
#define METER_TWO_DIGITS_MAX   99 /* above this a count needs all three, above 9 two */
#define METER_ONE_DIGIT_MAX    9
#define METER_DIGIT_Y          2  /* y of a counter's digits */
#define METER_ICON_Y           10 /* y of a counter's icon and its "x" */
#define METER_ICON_WIDTH       16 /* the icon is this wide: the "x" follows it */
#define METER_LIFE_DIGITS_X    0x18 /* the life count's digits, from its icon's x */
#define METER_ICON_ROW_X       0x10 /* where the red coin and silver star rows start */
#define METER_RED_COIN_STEP    0xb
#define METER_RED_COIN_Y_LOWERED 0x1c /* the red coins drop to this y while silver stars take the row */
#define METER_SILVER_STAR_STEP 0x11
/* The life and star counters slide in from the edges, METER_SLIDE_STEP pixels a frame. */
#define METER_LIFE_X           0x10  /* the life count's resting x */
#define METER_LIFE_HIDDEN_X    (-0x3A) /* off the left edge, where it starts sliding in */
#define METER_LIFE_OUT_X       (-0x38) /* off the left edge: the slide out is done */
#define METER_STAR_X           0xF0  /* the star count's resting x: its last digit's */
#define METER_STAR_OFFSCREEN_X 0x120 /* off the right edge (plus the digits' width) */
#define METER_SLIDE_STEP       4
#define METER_COUNTER_FLAG_LIFE 1 /* Behavior: the life count has arrived */
#define METER_COUNTER_FLAG_STAR 2 /* the star count has */
/* The health meter's y: resting, hidden above the screen, and raised from below on a hit. */
#define METER_HEALTH_X         0x80
#define METER_HEALTH_Y_RESTING 0x19
#define METER_HEALTH_Y_HIDDEN  (-0x18)
#define METER_HEALTH_Y_HIT     0x39
#define METER_HEALTH_TICK_FRAMES        30 /* frames between steps of the shown health when it falls */
#define METER_HEALTH_RECOVER_TICK_FRAMES 16 /* when it climbs back */
#define METER_HEALTH_HIT_HOLD_FRAMES    90 /* the meter stays shown this long after a hit */
#define METER_HEALTH_HOLD_FRAMES        60 /* the other holds: before hiding, before spending a life */
/* The VS timer (mVsTimer counts units of METER_VS_TICK_FRAMES frames). */
#define METER_VS_TIMER_START   30
#define METER_VS_TICK_FRAMES   180
#define METER_VS_TIME_UP_FRAMES 60 /* gVsTimerTickTimer once the time is up */
#define METER_VS_LAST_UNITS    3   /* the last units tick, and show as red numbers */
#define METER_VS_WARNING_UNITS 5   /* from here the digits take the warning palette */
#define METER_VS_WARNING_PALETTE 0xb
#define METER_VS_TIMER_Y_START 10
#define METER_VS_TIMER_Y_SLIDE_END 0x30 /* below this the timer keeps sliding down */
#define METER_VS_TIMER_Y_FINAL 0x38
#define METER_VS_CAPTION_X     0x84 /* "TIME" */
#define METER_VS_CAPTION_Y     9
#define METER_VS_TENS_X        0x74
#define METER_VS_ONES_X        0x84
#define METER_VS_SINGLE_DIGIT_X 0x7c /* a lone digit is centred */
#define METER_VS_TIME_UP_X     0x80
/* The icons' second bank in OBJ character memory: the upper screen's "upr" icons on
   the main screen, the "btm" icons on the sub screen. The palettes: the shared icons
   fill the first METER_CMN_PLTT_SIZE bytes, the screen's own the next METER_SCREEN_PLTT_SIZE. */
#define METER_ICON_BANK_OFFSET 0x2000
#define METER_CMN_PLTT_SIZE    0x120
#define METER_SCREEN_PLTT_SIZE 0xE0
#define METER_LEVEL_CLEAR_STEP_MENU 3 /* gLevelClearStep when the buttons show (LC_STEP_MENU in d_s_stage_methods.cpp) */
/* The race timer's ticks are the DS clock's. */
/* The camera buttons are drawn on the sub screen (RenderSub): in the standard controller
   mode the L button at both METER_CAM_L_*_X and the R button at both METER_CAM_R_*_X, in
   the row METER_CAM_ROW_Y; in the dual-hand mode one L and one R, in METER_CAM_S_ROW_Y.
   The zoom button sits at METER_CAM_R_RIGHT_X. */
#define METER_CAM_L_LEFT_X     0x19
#define METER_CAM_L_RIGHT_X    0xbf
#define METER_CAM_R_LEFT_X     0x41
#define METER_CAM_R_RIGHT_X    0xe7
#define METER_CAM_ROW_Y        0xa5
#define METER_CAM_S_ROW_Y      0xad
#define METER_CAM_ZOOM_ROW_Y_DUAL 0x85 /* the zoom button's y in the dual-hand mode */
#define METER_CLOCK_TICKS_PER_MS 33514
#define METER_CLOCK_TICKS_PER_SECOND 33514000

#include "dMeter_c.h"
#include "Sublevel.h"
#include "OAM.h"
#include "nitro/gx/gx_load.h"
#include "Timer.h"
#include "decl_common.h"
#include "dFdBrightness_c.h"
#include "types.h"
#include "decl_Player.h"
#include "daPly_c.h"
#include "dCamera_c.h"
#include "dScStage_c.h"
#include "PlayerInput.h"
#include "SaveData.h"
#include "private/controller_input.h"
#include "Sound.h"
#include "SpawnInfo.h"
#include "Event.h"
#include "nitro/gx/gx_bgcnt.h"
#include "Link.h"
#include "sound_data.h"
#include "owner_language_ids.h"
#include "meter_ids.h"
#include "nitro/pad/pad.h"
#include "nitro/hw/registers.h"

/* Files loaded by id: the ov000 file table and the archives name them. */
#define ASSET_D_2D_BATTLE_BTM_ICON_NCG_BIN   0x8000
#define ASSET_D_2D_BATTLE_BTM_ICON_NCL_BIN   0x8001
#define ASSET_D_2D_BATTLE_CMN_ICON_NCL_BIN   0x8002
#define ASSET_D_2D_BATTLE_UPR_ICON_NCL_BIN   0x8003
#define ASSET_D_2D_BATTLE_CMN_ICON_E_NCG_BIN 0xa003
#define ASSET_D_2D_BATTLE_UPR_ICON_E_NCG_BIN 0xa007
#define ASSET_D_2D_CMN_ICON_E_NCL_BIN        0xa00a
#define ASSET_D_2D_UPR_ICON_E_NCG_BIN        0xa00e
#define ASSET_D_2D_BATTLE_CMN_ICON_F_NCG_BIN 0xa403
#define ASSET_D_2D_BATTLE_UPR_ICON_F_NCG_BIN 0xa407
#define ASSET_D_2D_CMN_ICON_F_NCL_BIN        0xa40a
#define ASSET_D_2D_UPR_ICON_F_NCG_BIN        0xa40e
#define ASSET_D_2D_BATTLE_CMN_ICON_G_NCG_BIN 0xa803
#define ASSET_D_2D_BATTLE_UPR_ICON_G_NCG_BIN 0xa807
#define ASSET_D_2D_CMN_ICON_G_NCL_BIN        0xa80a
#define ASSET_D_2D_UPR_ICON_G_NCG_BIN        0xa80e
#define ASSET_D_2D_BATTLE_CMN_ICON_I_NCG_BIN 0xac03
#define ASSET_D_2D_BATTLE_UPR_ICON_I_NCG_BIN 0xac07
#define ASSET_D_2D_CMN_ICON_I_NCL_BIN        0xac0a
#define ASSET_D_2D_UPR_ICON_I_NCG_BIN        0xac0e
#define ASSET_D_2D_BATTLE_CMN_ICON_S_NCG_BIN 0xb003
#define ASSET_D_2D_BATTLE_UPR_ICON_S_NCG_BIN 0xb007
#define ASSET_D_2D_CMN_ICON_S_NCL_BIN        0xb00a
#define ASSET_D_2D_UPR_ICON_S_NCG_BIN        0xb00e


/* The declarations below are the union of what the nineteen shards declared
 * locally, minus everything a shared header already supplies. What is left is
 * the sprite layer and a handful of globals the tree has not named yet; each
 * entry says why it cannot come from a shared header. */

struct OamAttr;
struct Matrix2x2;

extern "C" {
/* RenderTimeTimer draws gRaceTimer only while this is set. The writers
   start that timer with it: daPly_c on surface type 15 and the Koopa the
   Quick race (daRNk_c). InitResources clears it. */
extern unsigned char gShowRaceTimer;
extern Timer gRaceTimer;
extern unsigned char gLocalPlayerId;
extern unsigned char gMeterCounterSlideState;
extern signed char gNumLives;
struct OamAttr;
extern daPly_c *gPlayers[];
extern u8 gZoomButtonActiveTimer;
extern dCamera_c *gCamera;
extern ControllerInput gControllerInputs[];
extern int gFrameStep;
extern u32 gNextActorUpdateMask;
extern u8 gMsgBoxOpen;
extern signed char gNumStageStars[];
extern unsigned char gGameMode;
extern unsigned char gPrevReturnState;
extern unsigned char gNewStarCollected;
extern unsigned char gLevelClearStep;
extern int gGlobalTimer;
extern signed char gNumRedCoins[];
extern signed char gCurrentSublevel;
extern int SublevelToLevel(int i);
extern unsigned char gGamePaused;
extern unsigned char gLevelClearScreenActive;
extern unsigned char gVsExitScreenActive;
extern unsigned char gGameOverScreenActive;
extern int GetOwnerLanguage(void);

extern unsigned char gVsCountdownNumber;
extern unsigned short gVsTimerTickTimer;
extern unsigned char gSubScreenLayers;
extern unsigned char gMeterShownHealth;
extern unsigned char gShowTouchScreenArrows;
extern dFdBrightness_c *gSceneFader;
void *LoadFile(int handle);
void DecompressLZ16(void *src, void *dst);
void Deallocate(void *handle);
}
extern unsigned char NumStars(void);

/* Mode 1 is versus mode. This int-returning predicate is what makes the ROM
   materialize 0/1 before testing it. */
static inline int IsVsMode(void) {
    return gGameMode == 1;
}

/* 0 on the off frames of the blink after a new star is collected
   (gGlobalTimer is FRAME_TIMER).
   Flattening the nested ifs into one && chain changes the ROM's code. */
static inline int StarCountVisible(void) {
    if (gNewStarCollected != 0) {
        if (gLevelClearStep == METER_LEVEL_CLEAR_STEP_MENU && (gGlobalTimer & 0x18) == 0) /* blinks: hidden while bits 3 and 4 of the frame counter are clear */
            return 0;
        return 1;
    }
    return 1;
}

/* ROM ordinal 19 -- dMeter_c_classInit, size 0x3c.
 * Reconstructed source-style name: SM64DS proves dMeter_c through RTTI,
 * allocation size, vtable identity, and the METER registry profile;
 * later EAD lineage supplies classInit. Exact original spelling is not
 * preserved. Historical alias: HUD_Spawn. It was once labelled
 * the dMeter_c constructor, but it takes no `this`: it is the registry factory. */
dMeter_c *dMeter_c_classInit() {
    return new dMeter_c();
}

extern "C" BaseSpawnInfo<dMeter_c> g_profile_METER = {
    dMeter_c_classInit, 0x014e, /* behavior priority */
    0x014e,                     /* render priority */
};

/* Place values CalculateDigits divides by. Volatile so each iteration reloads
   the divisor instead of folding it across the division call. */
extern "C" volatile unsigned short gMeterDecimalDivisors[4] = {100, 10, 1, 0};

OamAttr *OAM::HEALTH_METERS[9] = {
    &OAM::HEALTH_METER_0, &OAM::HEALTH_METER_1, &OAM::HEALTH_METER_2,
    &OAM::HEALTH_METER_3, &OAM::HEALTH_METER_4, &OAM::HEALTH_METER_5,
    &OAM::HEALTH_METER_6, &OAM::HEALTH_METER_7, &OAM::HEALTH_METER_8,
};

extern "C" {
extern OamAttr gHealthMeterEs0;
extern OamAttr gHealthMeterEs1;
extern OamAttr gHealthMeterEs2;
extern OamAttr gHealthMeterEs3;
extern OamAttr gHealthMeterEs4;
extern OamAttr gHealthMeterEs5;
extern OamAttr gHealthMeterEs6;
extern OamAttr gHealthMeterEs7;
extern OamAttr gHealthMeterEs8;
extern OamAttr gHealthMeterFrIt0;
extern OamAttr gHealthMeterFrIt1;
extern OamAttr gHealthMeterFrIt2;
extern OamAttr gHealthMeterFrIt3;
extern OamAttr gHealthMeterFrIt4;
extern OamAttr gHealthMeterFrIt5;
extern OamAttr gHealthMeterFrIt6;
extern OamAttr gHealthMeterFrIt7;
extern OamAttr gHealthMeterFrIt8;
}

OamAttr *OAM::HEALTH_METERS_ES[9] = {
    &gHealthMeterEs0, &gHealthMeterEs1, &gHealthMeterEs2,
    &gHealthMeterEs3, &gHealthMeterEs4, &gHealthMeterEs5,
    &gHealthMeterEs6, &gHealthMeterEs7, &gHealthMeterEs8,
};

OamAttr *OAM::HEALTH_METERS_FR_IT[9] = {
    &gHealthMeterFrIt0, &gHealthMeterFrIt1, &gHealthMeterFrIt2,
    &gHealthMeterFrIt3, &gHealthMeterFrIt4, &gHealthMeterFrIt5,
    &gHealthMeterFrIt6, &gHealthMeterFrIt7, &gHealthMeterFrIt8,
};

/* Palette-bank offsets indexed by the health shown. */
extern "C" int gHealthMeterPaletteOffsets[9] = {
    0x30, 0x30, 0x30, 0x20, 0x20, 0x10, 0x10, 0, 0,
};

extern "C" short gHealthMeterPalettes[64] = {
    0x2ebf, 0x29f1, 0x2884, 0x3cc3, 0x60c1, 0x6ce1, 0x5942, 0x7d01, 0x6d61, 0x7d61, 0x79a1,
    0x7e01, 0x7e61, 0x7ec1, 0x7fe5, 0x7fec, 0x2ebf, 0x29aa, 0x04e1, 0x0501, 0x0541, 0x09a2,
    0x0e23, 0x0681, 0x0aa4, 0x06e1, 0x0b22, 0x0761, 0x07a1, 0x07c1, 0x07e1, 0x1b87, 0x2ebf,
    0x1d6d, 0x0464, 0x0485, 0x04a6, 0x04c7, 0x04e9, 0x052a, 0x096d, 0x0dd1, 0x0eb6, 0x0b39,
    0x0b9c, 0x07bd, 0x07de, 0x07ff, 0x2ebf, 0x256c, 0x0423, 0x0425, 0x0426, 0x0826, 0x0428,
    0x082a, 0x042d, 0x084d, 0x0432, 0x1095, 0x043b, 0x149b, 0x14bf, 0x18df,
};

/* ROM ordinal 18 -- dMeter_c::InitResources(), size 0x750 */
int dMeter_c::InitResources() {
    if (IsVsMode()) {
        void *h;
        if (GetOwnerLanguage() == OWNER_LANGUAGE_SPANISH) {
            h = LoadFile(ASSET_D_2D_BATTLE_CMN_ICON_S_NCG_BIN);
            DecompressLZ16(h, G2_GetOBJCharPtr());
            DecompressLZ16(h, G2S_GetOBJCharPtr());
            Deallocate(h);
            h = LoadFile(ASSET_D_2D_BATTLE_UPR_ICON_S_NCG_BIN);
            DecompressLZ16(h, (u8 *)G2_GetOBJCharPtr() + METER_ICON_BANK_OFFSET);
            Deallocate(h);
        } else if (GetOwnerLanguage() == OWNER_LANGUAGE_ITALIAN) {
            h = LoadFile(ASSET_D_2D_BATTLE_CMN_ICON_I_NCG_BIN);
            DecompressLZ16(h, G2_GetOBJCharPtr());
            DecompressLZ16(h, G2S_GetOBJCharPtr());
            Deallocate(h);
            h = LoadFile(ASSET_D_2D_BATTLE_UPR_ICON_I_NCG_BIN);
            DecompressLZ16(h, (u8 *)G2_GetOBJCharPtr() + METER_ICON_BANK_OFFSET);
            Deallocate(h);
        } else if (GetOwnerLanguage() == OWNER_LANGUAGE_GERMAN) {
            h = LoadFile(ASSET_D_2D_BATTLE_CMN_ICON_G_NCG_BIN);
            DecompressLZ16(h, G2_GetOBJCharPtr());
            DecompressLZ16(h, G2S_GetOBJCharPtr());
            Deallocate(h);
            h = LoadFile(ASSET_D_2D_BATTLE_UPR_ICON_G_NCG_BIN);
            DecompressLZ16(h, (u8 *)G2_GetOBJCharPtr() + METER_ICON_BANK_OFFSET);
            Deallocate(h);
        } else if (GetOwnerLanguage() == OWNER_LANGUAGE_FRENCH) {
            h = LoadFile(ASSET_D_2D_BATTLE_CMN_ICON_F_NCG_BIN);
            DecompressLZ16(h, G2_GetOBJCharPtr());
            DecompressLZ16(h, G2S_GetOBJCharPtr());
            Deallocate(h);
            h = LoadFile(ASSET_D_2D_BATTLE_UPR_ICON_F_NCG_BIN);
            DecompressLZ16(h, (u8 *)G2_GetOBJCharPtr() + METER_ICON_BANK_OFFSET);
            Deallocate(h);
        } else {
            h = LoadFile(ASSET_D_2D_BATTLE_CMN_ICON_E_NCG_BIN);
            DecompressLZ16(h, G2_GetOBJCharPtr());
            DecompressLZ16(h, G2S_GetOBJCharPtr());
            Deallocate(h);
            h = LoadFile(ASSET_D_2D_BATTLE_UPR_ICON_E_NCG_BIN);
            DecompressLZ16(h, (u8 *)G2_GetOBJCharPtr() + METER_ICON_BANK_OFFSET);
            Deallocate(h);
        }
        h = LoadFile(ASSET_D_2D_BATTLE_BTM_ICON_NCG_BIN);
        DecompressLZ16(h, (u8 *)G2S_GetOBJCharPtr() + METER_ICON_BANK_OFFSET);
        Deallocate(h);
        h = LoadFile(ASSET_D_2D_BATTLE_CMN_ICON_NCL_BIN);
        GX_LoadOBJPltt(h, 0, METER_CMN_PLTT_SIZE);
        GXS_LoadOBJPltt(h, 0, METER_CMN_PLTT_SIZE);
        Deallocate(h);
        h = LoadFile(ASSET_D_2D_BATTLE_UPR_ICON_NCL_BIN);
        GX_LoadOBJPltt(h, METER_CMN_PLTT_SIZE, METER_SCREEN_PLTT_SIZE);
        Deallocate(h);
        h = LoadFile(ASSET_D_2D_BATTLE_BTM_ICON_NCL_BIN);
        GXS_LoadOBJPltt(h, METER_CMN_PLTT_SIZE, METER_SCREEN_PLTT_SIZE);
        Deallocate(h);
    } else {
        void *h;
        if (GetOwnerLanguage() == OWNER_LANGUAGE_SPANISH)
            h = LoadFile(ASSET_D_2D_CMN_ICON_S_NCG_BIN);
        else if (GetOwnerLanguage() == OWNER_LANGUAGE_ITALIAN)
            h = LoadFile(ASSET_D_2D_CMN_ICON_I_NCG_BIN);
        else if (GetOwnerLanguage() == OWNER_LANGUAGE_GERMAN)
            h = LoadFile(ASSET_D_2D_CMN_ICON_G_NCG_BIN);
        else if (GetOwnerLanguage() == OWNER_LANGUAGE_FRENCH)
            h = LoadFile(ASSET_D_2D_CMN_ICON_F_NCG_BIN);
        else
            h = LoadFile(ASSET_D_2D_CMN_ICON_E_NCG_BIN);
        DecompressLZ16(h, G2_GetOBJCharPtr());
        DecompressLZ16(h, G2S_GetOBJCharPtr());
        Deallocate(h);
        if (GetOwnerLanguage() == OWNER_LANGUAGE_SPANISH)
            h = LoadFile(ASSET_D_2D_UPR_ICON_S_NCG_BIN);
        else if (GetOwnerLanguage() == OWNER_LANGUAGE_ITALIAN)
            h = LoadFile(ASSET_D_2D_UPR_ICON_I_NCG_BIN);
        else if (GetOwnerLanguage() == OWNER_LANGUAGE_GERMAN)
            h = LoadFile(ASSET_D_2D_UPR_ICON_G_NCG_BIN);
        else if (GetOwnerLanguage() == OWNER_LANGUAGE_FRENCH)
            h = LoadFile(ASSET_D_2D_UPR_ICON_F_NCG_BIN);
        else
            h = LoadFile(ASSET_D_2D_UPR_ICON_E_NCG_BIN);
        DecompressLZ16(h, (u8 *)G2_GetOBJCharPtr() + METER_ICON_BANK_OFFSET);
        Deallocate(h);
        h = LoadFile(ASSET_D_2D_BTM_ICON_NCG_BIN);
        DecompressLZ16(h, (u8 *)G2S_GetOBJCharPtr() + METER_ICON_BANK_OFFSET);
        Deallocate(h);
        if (GetOwnerLanguage() == OWNER_LANGUAGE_SPANISH)
            h = LoadFile(ASSET_D_2D_CMN_ICON_S_NCL_BIN);
        else if (GetOwnerLanguage() == OWNER_LANGUAGE_ITALIAN)
            h = LoadFile(ASSET_D_2D_CMN_ICON_I_NCL_BIN);
        else if (GetOwnerLanguage() == OWNER_LANGUAGE_GERMAN)
            h = LoadFile(ASSET_D_2D_CMN_ICON_G_NCL_BIN);
        else if (GetOwnerLanguage() == OWNER_LANGUAGE_FRENCH)
            h = LoadFile(ASSET_D_2D_CMN_ICON_F_NCL_BIN);
        else
            h = LoadFile(ASSET_D_2D_CMN_ICON_E_NCL_BIN);
        GX_LoadOBJPltt(h, 0, METER_CMN_PLTT_SIZE);
        GXS_LoadOBJPltt(h, 0, METER_CMN_PLTT_SIZE);
        Deallocate(h);
        h = LoadFile(ASSET_D_2D_UPR_ICON_P_NCL_BIN);
        GX_LoadOBJPltt(h, METER_CMN_PLTT_SIZE, METER_SCREEN_PLTT_SIZE);
        Deallocate(h);
        h = LoadFile(ASSET_D_2D_BTM_ICON_NCL_BIN);
        GXS_LoadOBJPltt(h, METER_CMN_PLTT_SIZE, METER_SCREEN_PLTT_SIZE);
        Deallocate(h);
    }

    mUnusedVsCount = 0;
    mUnusedVsTickTimer = METER_VS_TICK_FRAMES;
    mVsTimerY = METER_VS_TIMER_Y_START;
    if (IsVsMode()) {
        if (gCurrentSublevel == SUBLEVEL_VS_MAIN)
            mVsTimer = METER_VS_TIMER_START;
        else if (gCurrentSublevel == SUBLEVEL_VS_ISLAND)
            /* Kept (#821, measured 2026-11-16 against ov002,
               0x750). The ROM keeps three separate 30-stores (strheq,
               strheq, strhne) after cmp #0x33 and cmp #0x2b.
                 plain `mVsTimer = 30` here: 0x740, -4 words (this arm
                   merges with the else).
                 30u here or in the else, `30 * 1`, `(u16)30`, braces,
                   `else if (true)`: 0x740.
                 one unconditional store: 0x6fc. switch: 0x75c.
                 u16 local holding 30: 0x738. `!IsVsMode()` first: 0x73c.
                 (#821 r20) `30L`, `(s16)30` or `(u8)30` here, or `30L` in
                   the else: 0x740. `mVsTimer = mVsTimer = 30` matches but
                   is the same trick spelled another way.
               The arms most likely stored different values in another
               build. Nothing in this ROM says what they were. The `u16 *` pun is
               what keeps the stores apart; a `volatile` qualifier on it
               changes nothing. */
            /* Kept (#821 r76): no block-copy or type lever (r72-r75) applies to this scalar pin;
               the measurements above stand.
               Kept (#821 r80): getter tried -> a setter on this arm, the else arm or all
               three lets the stores merge, 0x740 of 0x750. */
            *(u16 *)&mVsTimer = METER_VS_TIMER_START;
        else
            mVsTimer = METER_VS_TIMER_START;
    } else {
        mVsTimer = METER_VS_TIMER_START;
    }

    gVsTimerTickTimer = METER_VS_TICK_FRAMES;
    gShowRaceTimer = 0;
    gMeterShownHealth = gPlayers[gLocalPlayerId]->GetHealth();
    if (gMeterShownHealth == METER_FULL_HEALTH) {
        mHealthMeterY = METER_HEALTH_Y_HIDDEN;
        mUnusedHealthFlag = 0;
        mHealthMeterState = HEALTH_METER_IDLE;
    } else {
        mHealthMeterY = 0x18; /* a pixel above the resting y: the first Show frame snaps it there */
        mHealthMeterState = HEALTH_METER_SHOW;
    }

    /* Nine pixels per digit of NumStars(). */
    int starDigitsWidth = 0;
    if (!IsVsMode()) {
        int n = NumStars();
        if (n > METER_TWO_DIGITS_MAX)
            starDigitsWidth = METER_DIGIT_WIDTH * METER_NUM_DIGITS;
        else if (n > METER_ONE_DIGIT_MAX)
            starDigitsWidth = METER_DIGIT_WIDTH * 2;
        else
            starDigitsWidth = METER_DIGIT_WIDTH;
    }

    if (IsVsMode()) {
        gMeterCounterSlideState = COUNTER_SLIDE_IDLE;
        mLifeCountX = METER_LIFE_X;
        mStarCountX = METER_STAR_X;
        mStarCountSlideIn = 0;
    } else if (!(gSaveBlock.file.flags2 & FILE_FLAGS2_INTRO_DONE)) {
        gMeterCounterSlideState = COUNTER_SLIDE_RETURN;
        mLifeCountX = METER_LIFE_HIDDEN_X;
        mStarCountX = (s16)(starDigitsWidth + METER_STAR_OFFSCREEN_X);
        mStarCountSlideIn = 1;
    } else if (gPrevReturnState == LEVEL_RETURN_DEATH) {
        gMeterCounterSlideState = COUNTER_SLIDE_HIDDEN;
        mLifeCountX = METER_LIFE_HIDDEN_X;
        mStarCountX = METER_STAR_X;
        mStarCountSlideIn = 0;
    } else if (gPrevReturnState == LEVEL_RETURN_EXIT) {
        gMeterCounterSlideState = COUNTER_SLIDE_START_IN;
        mLifeCountX = METER_LIFE_HIDDEN_X;
        mStarCountX = (s16)(starDigitsWidth + METER_STAR_OFFSCREEN_X);
        mStarCountSlideIn = 0;
    } else {
        gMeterCounterSlideState = COUNTER_SLIDE_IDLE;
        mLifeCountX = METER_LIFE_X;
        mStarCountX = METER_STAR_X;
        mStarCountSlideIn = 0;
    }

    ClearLinkErrors();
    return 1;
}

/* ROM ordinal 17 -- dMeter_c::Behavior(), size 0x260 */
int dMeter_c::Behavior() {
    int vs;

    /* vs is computed only once the first test passes and is reused below. */
    if (gSceneFader->IsAtStart() == 0 ||
        ((vs = IsVsMode()) == 0 && (gSaveBlock.file.flags2 & FILE_FLAGS2_INTRO_DONE) == 0))
        return 1;
    if (vs != 0) {
        UpdateVsTimer();
    } else {
        int flags;
        int n;

        UpdateHealthMeter();
        n = NumStars();
        flags = 0;
        if (n > METER_TWO_DIGITS_MAX)
            n = METER_DIGIT_WIDTH * METER_NUM_DIGITS;
        else if (n > METER_ONE_DIGIT_MAX)
            n = METER_DIGIT_WIDTH * 2;
        else
            n = METER_DIGIT_WIDTH;

        switch (gMeterCounterSlideState) {
        case COUNTER_SLIDE_START_IN:
            gMeterCounterSlideState = COUNTER_SLIDE_IN;
            break;
        case COUNTER_SLIDE_IN:
            if (mLifeCountX >= METER_LIFE_X) {
                mLifeCountX = METER_LIFE_X;
                flags = METER_COUNTER_FLAG_LIFE;
            } else {
                mLifeCountX += METER_SLIDE_STEP;
            }
            if (gPrevReturnState == LEVEL_RETURN_EXIT) {
                if (mStarCountX <= METER_STAR_X) {
                    mStarCountX = METER_STAR_X;
                    flags |= METER_COUNTER_FLAG_STAR;
                } else {
                    mStarCountX -= METER_SLIDE_STEP;
                }
            } else {
                flags |= METER_COUNTER_FLAG_STAR;
            }
            if (flags == (METER_COUNTER_FLAG_LIFE | METER_COUNTER_FLAG_STAR))
                gMeterCounterSlideState = COUNTER_SLIDE_SHOWN;
            break;
        case COUNTER_SLIDE_OUT:
            if (mHealthMeterHoldTimer == 0) {
                if (mLifeCountX < METER_LIFE_OUT_X) {
                    flags = METER_COUNTER_FLAG_LIFE;
                } else {
                    mLifeCountX -= METER_SLIDE_STEP;
                }
                if (gPrevReturnState == LEVEL_RETURN_EXIT) {
                    if (mStarCountX <= n + METER_STAR_OFFSCREEN_X) {
                        mStarCountX += METER_SLIDE_STEP;
                    } else {
                        flags |= METER_COUNTER_FLAG_STAR;
                    }
                } else {
                    flags |= METER_COUNTER_FLAG_STAR;
                }
                if (flags == (METER_COUNTER_FLAG_LIFE | METER_COUNTER_FLAG_STAR))
                    gMeterCounterSlideState = COUNTER_SLIDE_RETURN;
            }
            break;
        case COUNTER_SLIDE_RETURN:
            if (mLifeCountX >= METER_LIFE_X) {
                mLifeCountX = METER_LIFE_X;
                flags = METER_COUNTER_FLAG_LIFE;
            } else {
                mLifeCountX += METER_SLIDE_STEP;
            }
            if (gPrevReturnState == LEVEL_RETURN_EXIT || mStarCountSlideIn != 0) {
                if (mStarCountX <= METER_STAR_X) {
                    mStarCountX = METER_STAR_X;
                    flags |= METER_COUNTER_FLAG_STAR;
                } else {
                    mStarCountX -= METER_SLIDE_STEP;
                }
            } else {
                flags |= METER_COUNTER_FLAG_STAR;
            }
            if (flags == (METER_COUNTER_FLAG_LIFE | METER_COUNTER_FLAG_STAR)) {
                gMeterCounterSlideState = COUNTER_SLIDE_IDLE;
                mStarCountSlideIn = 0;
            }
            break;
        }
    }
    return 1;
}

/* ROM ordinal 16 -- dMeter_c::Render(), size 0x1c4 */
int dMeter_c::Render() {
    if (IsVsMode()) {
        if (gVsMsgBoxOpen == 0) {
            if ((unsigned char)(gGamePaused | gLevelClearScreenActive | gVsExitScreenActive) == 0) {
                RenderVsTimer();
                RenderStarCount();
                RenderCoinCount();
                RenderCameraButtons();
            } else {
                if (gGameOverScreenActive != 0) {
                    RenderVsTimer();
                }
            }
        }
    } else if ((gSaveBlock.file.flags2 & FILE_FLAGS2_INTRO_DONE) != 0) {
        unsigned char v = gLevelClearScreenActive;
        if ((unsigned char)(gGamePaused | v | gVsExitScreenActive) == 0) {
            RenderHealthMeter();
            if (Event::GetBit(EVENT_COLLECTING_STAR) == 0) {
                RenderCoinCount();
                RenderRedCoins();
                RenderSilverStars();
                RenderTimeTimer();
            }
            if (gShowTouchScreenArrows != 0) {
                dScStage_c::RenderBouncingArrows();
            }
        } else {
            if (v != 0) {
                RenderLifeCount();
                RenderStarCount();
            }
        }
        unsigned char v2 = gLevelClearScreenActive;
        if ((unsigned char)(gGamePaused | v2 | gVsExitScreenActive) == 0 ||
            (v2 != 0 && gLevelClearStep < METER_LEVEL_CLEAR_STEP_MENU)) {
            RenderStarCount();
            RenderCameraButtons();
            RenderLifeCount();
        }
    }
    return 1;
}

/* ROM ordinal 15 -- dMeter_c::OnPendingDestroy(), size 0x4 */
/* dMeter_c::OnPendingDestroy() (ov002) -- vtable slot 12.
 * Empty override; the dMeter_c does nothing when marked for destruction.
 */
void dMeter_c::OnPendingDestroy() {}

/* ROM ordinal 14 -- dMeter_c::CleanupResources(), size 0x8 */
/* dMeter_c::CleanupResources() (ov002) -- vtable slot 3.
 * Returns VS_FAIL (1); the dMeter_c holds no SharedFilePtr/heap resources to
 * release on death. dMeter_c : dBase_c : fBase_c.
 */
s32 dMeter_c::CleanupResources() {
    return 1;
}

/* ROM ordinal 13 -- dMeter_c::UpdateHealthMeter(), size 0x3bc */
void dMeter_c::UpdateHealthMeter() {
    int chr = gLocalPlayerId;
    daPly_c *player = gPlayers[chr];
    unsigned int health = (u8)(gPlayerHealth[chr] >> 8); /* the health byte of the 8.8 value */
    if ((unsigned char)(gGamePaused | gLevelClearScreenActive | gVsExitScreenActive) != 0)
        return;
    if (mHealthMeterHoldTimer != 0)
        mHealthMeterHoldTimer -= gFrameStep;
    if (mHealthTickTimer != 0)
        mHealthTickTimer -= gFrameStep;
    if (Event::GetBit(EVENT_COLLECTING_STAR)) {
        unsigned char s = mHealthMeterState;
        if (s != 0) {
            if (s < HEALTH_METER_HIDE_FOR_STAR)
                mHealthMeterState = HEALTH_METER_HIDE_FOR_STAR;
        }
    }
    switch (mHealthMeterState) {
    case HEALTH_METER_IDLE:
        if (player->mIsUnderwater != 0) {
            mHealthMeterY = METER_HEALTH_Y_HIT;
            mHealthMeterState = HEALTH_METER_SHOW;
            return;
        }
        if (gMeterShownHealth <= health)
            return;
        mHealthMeterY = METER_HEALTH_Y_HIT;
        gMeterShownHealth--;
        mHealthTickTimer = METER_HEALTH_TICK_FRAMES;
        mHealthMeterHoldTimer = METER_HEALTH_HIT_HOLD_FRAMES;
        mHealthMeterState = HEALTH_METER_SHOW;
        return;
    case HEALTH_METER_SHOW:
        if (mHealthMeterHoldTimer == 0) {
            if (mHealthMeterY != METER_HEALTH_Y_RESTING) {
                mHealthMeterY -= METER_SLIDE_STEP;
                if (mHealthMeterY <= METER_HEALTH_Y_RESTING)
                    mHealthMeterY = METER_HEALTH_Y_RESTING;
            }
        }
        if (mHealthTickTimer != 0)
            return;
        {
            unsigned char cur = gMeterShownHealth;
            if (cur < health) {
                if ((int)(health - cur) > 1) {
                    gMeterShownHealth = cur + 1;
                    Sound_PlayBank2_2D(NCS_SE_SYS_RECOVER);
                    mHealthTickTimer = METER_HEALTH_RECOVER_TICK_FRAMES;
                    return;
                }
                gMeterShownHealth = health;
                Sound_PlayBank2_2D(NCS_SE_SYS_RECOVER);
                if (player->mIsUnderwater != 0)
                    return;
                if (health != METER_FULL_HEALTH)
                    return;
                if (gMeterCounterSlideState == COUNTER_SLIDE_HIDDEN) {
                    gMeterCounterSlideState = COUNTER_SLIDE_IN;
                    mHealthMeterState = HEALTH_METER_WAIT_COUNTERS;
                } else {
                    mHealthMeterHoldTimer = METER_HEALTH_HOLD_FRAMES;
                    mHealthMeterState = HEALTH_METER_HIDE;
                }
                return;
            }
            if (cur > health) {
                gMeterShownHealth = cur - 1;
                mHealthTickTimer = METER_HEALTH_TICK_FRAMES;
                return;
            }
            if (cur != METER_FULL_HEALTH)
                return;
            if (player->mIsUnderwater != 0)
                return;
            if (player->IsInAir())
                return;
            if (gMeterCounterSlideState == COUNTER_SLIDE_HIDDEN) {
                gMeterCounterSlideState = COUNTER_SLIDE_IN;
                mHealthMeterState = HEALTH_METER_WAIT_COUNTERS;
            } else {
                mHealthMeterHoldTimer = METER_HEALTH_HOLD_FRAMES;
                mHealthMeterState = HEALTH_METER_HIDE;
            }
        }
        return;
    case HEALTH_METER_WAIT_COUNTERS:
        if (gMeterCounterSlideState == COUNTER_SLIDE_SHOWN) {
            mHealthMeterHoldTimer = METER_HEALTH_HOLD_FRAMES;
            mHealthMeterState = HEALTH_METER_SPEND_LIFE;
        }
        return;
    case HEALTH_METER_SPEND_LIFE:
        if (mHealthMeterHoldTimer != 0)
            return;
        GiveLives(-1);
        Sound_PlayBank2_2D(NCS_SE_SYS_REST_DECLIMENT);
        gMeterCounterSlideState = COUNTER_SLIDE_OUT;
        mHealthMeterHoldTimer = METER_HEALTH_HOLD_FRAMES;
        mHealthMeterState = HEALTH_METER_HIDE;
        return;
    case HEALTH_METER_HIDE:
    case HEALTH_METER_HIDE_FOR_STAR:
        if (mHealthMeterHoldTimer != 0)
            return;
        mHealthMeterY -= METER_SLIDE_STEP;
        if (mHealthMeterY >= METER_HEALTH_Y_HIDDEN)
            return;
        mHealthMeterY = METER_HEALTH_Y_HIDDEN;
        if (mHealthMeterState == HEALTH_METER_HIDE)
            mHealthMeterState = HEALTH_METER_IDLE;
        else
            mHealthMeterState = HEALTH_METER_STAR_HIDDEN;
        return;
    case HEALTH_METER_STAR_HIDDEN:
        if (Event::GetBit(EVENT_COLLECTING_STAR) == 0)
            mHealthMeterState = HEALTH_METER_SHOW;
        return;
    }
}

/* ROM ordinal 12 -- dMeter_c::RenderHealthMeter(), size 0x22c */
void dMeter_c::RenderHealthMeter() {
    if (gPlayers[gLocalPlayerId]->IsInsideOfCannon())
        return;

    if (GetOwnerLanguage() == OWNER_LANGUAGE_SPANISH) {
        OAM::Render(0, OAM::HEALTH_METERS_ES[gMeterShownHealth], METER_HEALTH_X, mHealthMeterY, -1, 1, FX32_ONE,
                    FX32_ONE, 0, -1);
        OAM::Render(0, &OAM::HEALTH_METER_BG_ES, METER_HEALTH_X, mHealthMeterY, -1, 1, FX32_ONE, FX32_ONE, 0, -1);
    } else if (GetOwnerLanguage() == OWNER_LANGUAGE_ITALIAN || GetOwnerLanguage() == OWNER_LANGUAGE_FRENCH) {
        OAM::Render(0, OAM::HEALTH_METERS_FR_IT[gMeterShownHealth], METER_HEALTH_X, mHealthMeterY, -1, 1,
                    FX32_ONE, FX32_ONE, 0, -1);
        OAM::Render(0, &OAM::HEALTH_METER_BG_FR_IT, METER_HEALTH_X, mHealthMeterY, -1, 1, FX32_ONE, FX32_ONE, 0,
                    -1);
    } else {
        OAM::Render(0, OAM::HEALTH_METERS[gMeterShownHealth], METER_HEALTH_X, mHealthMeterY, -1, 1, FX32_ONE,
                    FX32_ONE, 0, -1);
        OAM::Render(0, &OAM::HEALTH_METER_BG, METER_HEALTH_X, mHealthMeterY, -1, 1, FX32_ONE, FX32_ONE, 0, -1);
    }

    GX_LoadOBJPltt(&gHealthMeterPalettes[gHealthMeterPaletteOffsets[gMeterShownHealth]], 0x60, 0x20); /* the meter's own palette slot: offset 0x60, 0x20 bytes */
}

/* ROM ordinal 11 -- dMeter_c::UpdateVsTimer(), size 0x150 */
void dMeter_c::UpdateVsTimer() {
    unsigned int v;

    if (gVsCountdownNumber != 0)
        return;
    if ((unsigned char)(gGamePaused | gLevelClearScreenActive | gVsExitScreenActive) != 0)
        return;

    if (gVsTimerTickTimer != 0)
        gVsTimerTickTimer = gVsTimerTickTimer - gFrameStep;

    if (gGameOverScreenActive != 0)
        return;

    if (gVsTimerTickTimer == 0) {
        gVsTimerTickTimer = METER_VS_TICK_FRAMES;
        mVsTimer -= 1;
        v = mVsTimer;
        if (v <= METER_VS_LAST_UNITS && v != 0)
            Sound_PlayBank2_2D(NCS_SE_SYS_TIMER_T);
        if (mVsTimer == 0) {
            gGameOverScreenActive = 1;
            gVsTimerTickTimer = METER_VS_TIME_UP_FRAMES;
            Sound_PlayBank2_2D(NCS_SE_SYS_FINISH);
            gSubScreenLayers &= ~DISPLAY_LAYER_BG2;
        }
    }

    if (mVsTimer > METER_VS_LAST_UNITS)
        return;
    if (mVsTimerY < METER_VS_TIMER_Y_SLIDE_END) {
        mVsTimerY += METER_SLIDE_STEP;
    } else {
        mVsTimerY = METER_VS_TIMER_Y_FINAL;
    }
}

/* ROM ordinal 10 -- dMeter_c::RenderVsTimer(), size 0x484 */
/* The VS-mode countdown: a localised "TIME" caption, and below it either the
 * remaining seconds or a localised "TIME UP".
 *
 * Both captions are chosen by a GetOwnerLanguage() ladder testing 5, 4, 3, 2
 * and falling through to OAM::VS_TIME / OAM::VS_TIME_UP -- so the OAM symbols
 * are the DEFAULT artwork and the _FR/_DE/_IT/_ES blocks are translations.
 * The ladder re-calls GetOwnerLanguage() at every rung rather than caching it;
 * that is the ROM's own shape and is preserved rather than tidied.
 *
 * Digit layout is not uniform, which is the interesting part:
 *   >= 10   two glyphs at x=0x74 and x=0x84, recoloured to palette 0xb once
 *           mVsTimer <= 5 -- the last-five-seconds warning
 *   4..9    ONE glyph at x=0x7c, centred, there being no tens digit
 *   0..3    not a digit at all: OAM::VS_RED_NUMBERS[3 - ones], a separate
 *           countdown artwork set, indexed backwards
 *
 * Only the caption is drawn when any of gGamePaused / f20c / f294 is set;
 * they are OR-ed and tested as a single byte.
 */
void dMeter_c::RenderVsTimer() {
    int t = mVsTimer;

    if ((unsigned char)(gGamePaused | gLevelClearScreenActive | gVsExitScreenActive) == 0) {
        if (GetOwnerLanguage() == OWNER_LANGUAGE_SPANISH) {
            OAM::Render(0, &OAM::VS_TIME_ES, METER_VS_CAPTION_X, METER_VS_CAPTION_Y, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
        } else if (GetOwnerLanguage() == OWNER_LANGUAGE_ITALIAN) {
            OAM::Render(0, &OAM::VS_TIME_IT, METER_VS_CAPTION_X, METER_VS_CAPTION_Y, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
        } else if (GetOwnerLanguage() == OWNER_LANGUAGE_GERMAN) {
            OAM::Render(0, &OAM::VS_TIME_DE, METER_VS_CAPTION_X, METER_VS_CAPTION_Y, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
        } else if (GetOwnerLanguage() == OWNER_LANGUAGE_FRENCH) {
            OAM::Render(0, &OAM::VS_TIME_FR, METER_VS_CAPTION_X, METER_VS_CAPTION_Y, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
        } else {
            OAM::Render(0, &OAM::VS_TIME, METER_VS_CAPTION_X, METER_VS_CAPTION_Y, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
        }
    }

    if (gGameOverScreenActive == 0) {
        int pal = (mVsTimer <= METER_VS_WARNING_UNITS) ? METER_VS_WARNING_PALETTE : -1;
        unsigned short tens = t / 10; /* the timer's tens digit */
        if (tens != 0) {
            OAM::Render(false, OAM::VS_YELLOW_NUMBERS[tens], METER_VS_TENS_X, mVsTimerY, pal, -1, 0);
            OAM::Render(false, OAM::VS_YELLOW_NUMBERS[t % 10], METER_VS_ONES_X, mVsTimerY, pal, -1, 0); /* units digit */
        } else {
            int ones = t % 10; /* units digit */
            if (ones > METER_VS_LAST_UNITS) {
                OAM::Render(0, OAM::VS_YELLOW_NUMBERS[ones], METER_VS_SINGLE_DIGIT_X, mVsTimerY, -1, -1, FX32_ONE, 0);
            } else {
                OAM::Render(false, OAM::VS_RED_NUMBERS[METER_VS_LAST_UNITS - ones], METER_VS_ONES_X, mVsTimerY, -1, -1, 0);
            }
        }
    } else {
        if (GetOwnerLanguage() == OWNER_LANGUAGE_SPANISH) {
            OAM::Render(0, &OAM::VS_TIME_UP_ES, METER_VS_TIME_UP_X, mVsTimerY, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
        } else if (GetOwnerLanguage() == OWNER_LANGUAGE_ITALIAN) {
            OAM::Render(0, &OAM::VS_TIME_UP_IT, METER_VS_TIME_UP_X, mVsTimerY, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
        } else if (GetOwnerLanguage() == OWNER_LANGUAGE_GERMAN) {
            OAM::Render(0, &OAM::VS_TIME_UP_DE, METER_VS_TIME_UP_X, mVsTimerY, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
        } else if (GetOwnerLanguage() == OWNER_LANGUAGE_FRENCH) {
            OAM::Render(0, &OAM::VS_TIME_UP_FR, METER_VS_TIME_UP_X, mVsTimerY, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
        } else {
            OAM::Render(0, &OAM::VS_TIME_UP, METER_VS_TIME_UP_X, mVsTimerY, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
        }
    }
}

/* ROM ordinal 9 -- dMeter_c::RenderCoinCount(), size 0x1fc */
void dMeter_c::RenderCoinCount() {
    if (IsVsMode()) {
        int sb = METER_STAR_X; /* the coin count's last digit sits at the star count's x */
        CalculateDigits(gNumCoins[gLocalPlayerId]);
        for (int i = METER_NUM_DIGITS - 1; i >= 0; i--) {
            signed char d = mDigits[i];
            if (d >= 0) {
                OAM::Render(true, OAM::NUMBERS[d], sb, METER_DIGIT_Y, -1, 1, 0);
                sb -= METER_DIGIT_WIDTH;
            }
        }
        OAM::Render(true, &OAM::TIMES, sb, METER_ICON_Y, -1, 1, 0);
        OAM::Render(true, &OAM::COIN, sb - METER_ICON_WIDTH, METER_DIGIT_Y, -1, 1, 0);
    } else {
        if (SublevelToLevel(gCurrentSublevel) == COURSE_CASTLE)
            return;
        int i;
        int sb = METER_STAR_X; /* the coin count's last digit sits at the star count's x */
        CalculateDigits(gNumCoins[gLocalPlayerId]);
        for (i = METER_NUM_DIGITS - 1; i >= 0; i--) {
            signed char d = mDigits[i];
            if (d >= 0) {
                OAM::Render(false, OAM::NUMBERS[d], sb, METER_DIGIT_Y, -1, 1, 0);
                sb -= METER_DIGIT_WIDTH;
            }
        }
        OAM::Render(false, &OAM::TIMES, sb, METER_ICON_Y, -1, 1, 0);
        OAM::Render(false, &OAM::COIN, sb - METER_ICON_WIDTH, METER_DIGIT_Y, -1, 1, 0);
    }
}

/* ROM ordinal 8 -- dMeter_c::RenderRedCoins(), size 0xa0 */
/* Draws one sprite per red coin collected so far, stepping 0xb across from
 * x=0x10. Both the count (gNumRedCoins) and the row selector (gNumStageStars)
 * are indexed by the same gLocalPlayerId.
 *
 * That row selector is the interesting bit: it is the SAME byte
 * dMeter_c::RenderSilverStars reads as its star COUNT. Non-zero there means silver
 * stars are being drawn at y=0xa, so the red coins drop to y=0x1c to make room.
 * One byte serving as both a count and an occupancy flag for a shared row.
 *
 * The count is read through an explicit unsigned char cast off a signed char
 * array -- kept as the ROM spells it. RenderSilverStars does not read this
 * array; it reads gNumStageStars.
 *
 * TOUCHES NO FIELD; the ROM body takes no `this` and now ignores the one it is
 * passed. Byte-free.
 */
void dMeter_c::RenderRedCoins() {
    int idx = gLocalPlayerId;
    int flag = gNumStageStars[idx];
    int count = (unsigned char)gNumRedCoins[idx];
    int sl = flag ? METER_RED_COIN_Y_LOWERED : METER_ICON_Y;
    for (int i = 0; i < count; i++) {
        OAM::Render(false, &OAM::RED_COIN, METER_ICON_ROW_X + i * METER_RED_COIN_STEP, sl, -1, 1, 0);
    }
}

/* ROM ordinal 7 -- dMeter_c::RenderStarCount(), size 0x324 */
/* Draws the star counter: the star icon, an "x", and up to three digits laid
 * out RIGHT to LEFT from mStarCountX, skipping the -1 slots CalculateDigits
 * blanked.
 *
 * Three paths, and what differs between them is only WHICH count is shown and
 * on WHICH screen:
 *
 *   gGameMode == 1       a per-slot count out of gNumStageStars, main screen
 *   the middle path      NumStars(), main screen, but only while
 *                        gMeterCounterSlideState has the counter sliding onto,
 *                        resting on or sliding off the main screen, and suppressed
 *                        entirely by the gNewStarCollected / gLevelClearStep test
 *   otherwise            NumStars(), SUB screen -- the leading argument to
 *                        OAM::Render flips 0 -> 1
 *
 * The three render blocks are deliberately left duplicated rather than folded
 * into a helper: they are three separate tails in the ROM, and hoisting them
 * would be a rewrite, not a substitution.
 *
 * The digit loop runs i = 2 down to 0 -- least significant first -- which is
 * why the cursor moves left.
 */
void dMeter_c::RenderStarCount() {
    int x = mStarCountX;
    int i;

    if (IsVsMode()) {
        CalculateDigits(gNumStageStars[gLocalPlayerId]);
        for (i = METER_NUM_DIGITS - 1; i >= 0; i--) {
            if (mDigits[i] >= 0) {
                OAM::Render(false, OAM::NUMBERS[mDigits[i]], x, METER_DIGIT_Y, -1, 1, 0);
                x -= METER_DIGIT_WIDTH;
            }
        }
        OAM::Render(false, &OAM::TIMES, x, METER_ICON_Y, -1, 1, 0);
        OAM::Render(false, &OAM::POWER_STAR, x - METER_ICON_WIDTH, METER_ICON_Y, -1, 1, 0);
        return;
    }

    CalculateDigits(NumStars());

    {
        unsigned char mode = gPrevReturnState;
        if ((mode != LEVEL_RETURN_DEATH && gMeterCounterSlideState == COUNTER_SLIDE_SHOWN) ||
            (mode == LEVEL_RETURN_EXIT && gMeterCounterSlideState >= COUNTER_SLIDE_IN &&
             gMeterCounterSlideState < COUNTER_SLIDE_RETURN)) {
            if (!StarCountVisible()) {
                return;
            }
            for (i = METER_NUM_DIGITS - 1; i >= 0; i--) {
                if (mDigits[i] >= 0) {
                    OAM::Render(false, OAM::NUMBERS[mDigits[i]], x, METER_DIGIT_Y, -1, 1, 0);
                    x -= METER_DIGIT_WIDTH;
                }
            }
            OAM::Render(false, &OAM::TIMES, x, METER_ICON_Y, -1, 1, 0);
            OAM::Render(false, &OAM::POWER_STAR, x - METER_ICON_WIDTH, METER_ICON_Y, -1, 1, 0);
            return;
        }
    }

    for (i = METER_NUM_DIGITS - 1; i >= 0; i--) {
        if (mDigits[i] >= 0) {
            OAM::Render(true, OAM::NUMBERS[mDigits[i]], x, METER_DIGIT_Y, -1, 1, 0);
            x -= METER_DIGIT_WIDTH;
        }
    }
    OAM::Render(true, &OAM::TIMES, x, METER_ICON_Y, -1, 1, 0);
    OAM::Render(true, &OAM::POWER_STAR, x - METER_ICON_WIDTH, METER_ICON_Y, -1, 1, 0);
}

/* ROM ordinal 6 -- dMeter_c::RenderSilverStars(), size 0x94 */
/* Draws one sprite per silver star collected, in a row starting at x=0x10 and
 * stepping 0x11 across at y=0xa. The count comes from gNumStageStars indexed by
 * gLocalPlayerId -- the same byte dMeter_c::RenderRedCoins reads, where a non-zero
 * value instead pushes the red-coin row from y=0xa down to y=0x1c. So this row
 * and that one share a slot, and the red coins move when silver stars occupy it.
 *
 * TOUCHES NO FIELD. The ROM body takes no `this` at all; as a method it now
 * receives one in r0 and ignores it, which is byte-free here. Nothing about the
 * ROM says this was a static -- unlike OAM's methods, whose call sites pass no
 * `this` -- so it is left a normal member.
 */
void dMeter_c::RenderSilverStars() {
    int sl = 0;
    unsigned short n = (short)gNumStageStars[gLocalPlayerId];
    int sb;
    if (sl < n) {
        sb = METER_ICON_ROW_X;
        do {
            OAM::Render(0, &OAM::SILVER_STAR, sb, METER_ICON_Y, -1, 1, 0);
            sl++;
            sb += METER_SILVER_STAR_STEP;
        } while (sl < n);
    }
}

/* ROM ordinal 5 -- dMeter_c::RenderCameraButtons(), size 0x378 */
/* Takes the object only because its caller in this TU passes it; the body
 * never reads it, which is why the legacy source could spell it static. */
void dMeter_c::RenderCameraButtons() {
    int idx = gActivePlayerSlot;
    u8 mode = gControllerInputs[idx].mode;
    dCamera_c *cam = gCamera;
    u8 t = gZoomButtonActiveTimer;

    if (t != 0)
        gZoomButtonActiveTimer = t - gFrameStep;

    if (gNextActorUpdateMask & ACTOR_UPDATE_MASK_STAGE_ENDING)
        return;

    if (cam->mFlags & CAMERA_FLAG_USER_TURN) {
        if (mode == 0) {
            if (gControllerInputs[idx].held & PAD_BUTTON_L) {
                OAM::RenderSub(&OAM::CAM_BUTTON_L_PRESSED, METER_CAM_L_LEFT_X, METER_CAM_ROW_Y, -1, 1);
                OAM::RenderSub(&OAM::CAM_BUTTON_L_PRESSED, METER_CAM_L_RIGHT_X, METER_CAM_ROW_Y, -1, 1);
            } else {
                OAM::RenderSub(&OAM::CAM_BUTTON_L, METER_CAM_L_LEFT_X, METER_CAM_ROW_Y, -1, 1);
                OAM::RenderSub(&OAM::CAM_BUTTON_L, METER_CAM_L_RIGHT_X, METER_CAM_ROW_Y, -1, 1);
            }
            if (gControllerInputs[gActivePlayerSlot].held & PAD_BUTTON_R) {
                OAM::RenderSub(&OAM::CAM_BUTTON_R_PRESSED, METER_CAM_R_LEFT_X, METER_CAM_ROW_Y, -1, 1);
                OAM::RenderSub(&OAM::CAM_BUTTON_R_PRESSED, METER_CAM_R_RIGHT_X, METER_CAM_ROW_Y, -1, 1);
            } else {
                OAM::RenderSub(&OAM::CAM_BUTTON_R, METER_CAM_R_LEFT_X, METER_CAM_ROW_Y, -1, 1);
                OAM::RenderSub(&OAM::CAM_BUTTON_R, METER_CAM_R_RIGHT_X, METER_CAM_ROW_Y, -1, 1);
            }
        } else if (mode == CONTROLLER_MODE_DUAL_HAND) {
            if (gControllerInputs[idx].held & PAD_BUTTON_L) {
                OAM::RenderSub(&OAM::S_CAM_BUTTON_L_PRESSED, METER_CAM_L_RIGHT_X, METER_CAM_S_ROW_Y, -1, 1);
            } else {
                OAM::RenderSub(&OAM::S_CAM_BUTTON_L, METER_CAM_L_RIGHT_X, METER_CAM_S_ROW_Y, -1, 1);
            }
            if (gControllerInputs[gActivePlayerSlot].held & PAD_BUTTON_R) {
                OAM::RenderSub(&OAM::S_CAM_BUTTON_R_PRESSED, METER_CAM_R_RIGHT_X, METER_CAM_S_ROW_Y, -1, 1);
            } else {
                OAM::RenderSub(&OAM::S_CAM_BUTTON_R, METER_CAM_R_RIGHT_X, METER_CAM_S_ROW_Y, -1, 1);
            }
        }
    }

    if (mode == 0)
        return;
    if (gMsgBoxOpen != 0)
        return;

    int y = (mode == CONTROLLER_MODE_TOUCH) ? METER_CAM_ROW_Y : METER_CAM_ZOOM_ROW_Y_DUAL;
    if (mode == 1) {
        if (gZoomButtonActiveTimer != 0) {
            OAM::RenderSub(&OAM::CAM_ZOOM_BUTTON_PRESSED, METER_CAM_R_RIGHT_X, y, -1, 1);
            return;
        }
        OAM::RenderSub(&OAM::CAM_ZOOM_BUTTON, METER_CAM_R_RIGHT_X, y, -1, 1);
        return;
    }
    if (gZoomButtonActiveTimer != 0) {
        OAM::RenderSub(&OAM::S_CAM_ZOOM_BUTTON_PRESSED, METER_CAM_R_RIGHT_X, y, -1, 1);
        return;
    }
    OAM::RenderSub(&OAM::S_CAM_ZOOM_BUTTON, METER_CAM_R_RIGHT_X, y, -1, 1);
}

/* ROM ordinal 4 -- dMeter_c::RenderLifeCount(), size 0x214 */
void dMeter_c::RenderLifeCount() {
    unsigned char idx = gLocalPlayerId;
    daPly_c *player = gPlayers[idx];
    unsigned char state = gMeterCounterSlideState;

    if (state >= COUNTER_SLIDE_IN && state < COUNTER_SLIDE_RETURN) {
        OAM::Render(0, OAM::LIFE_ICONS[player->mCharacter], mLifeCountX, METER_ICON_Y, -1, 1, FX32_ONE, FX32_ONE,
                    0, -1);
        OAM::Render(false, &OAM::TIMES, mLifeCountX + METER_ICON_WIDTH, METER_ICON_Y, -1, 1, 0);
        CalculateDigits(gNumLives);
        int x = mLifeCountX + METER_LIFE_DIGITS_X;
        for (int i = 0; i < METER_NUM_DIGITS; i++) {
            signed char d = mDigits[i];
            if (d >= 0) {
                OAM::Render(false, OAM::NUMBERS[d], x, METER_DIGIT_Y, -1, 1, 0);
                x += METER_DIGIT_WIDTH;
            }
        }
    } else {
        OAM::RenderSub(OAM::LIFE_ICONS[player->mCharacter], mLifeCountX, METER_ICON_Y, -1, 1);
        OAM::Render(true, &OAM::TIMES, mLifeCountX + METER_ICON_WIDTH, METER_ICON_Y, -1, 1, 0);
        CalculateDigits(gNumLives);
        int i;
        int x = mLifeCountX + METER_LIFE_DIGITS_X;
        for (i = 0; i < METER_NUM_DIGITS; i++) {
            signed char d = mDigits[i];
            if (d >= 0) {
                OAM::Render(true, OAM::NUMBERS[d], x, METER_DIGIT_Y, -1, 1, 0);
                x += METER_DIGIT_WIDTH;
            }
        }
    }
}

/* ROM ordinal 3 -- dMeter_c::CalculateDigits(unsigned short), size 0x8c */
/* Splits a count into the three decimal digits the dMeter_c draws, most significant
 * first, and blanks leading zeros by writing -1 rather than a digit.
 *
 * The suppression stops at i != 2, so the units digit is always drawn: a value
 * of 0 renders "0", not blank. `flag` latches on the first non-zero digit, so
 * an interior zero (as in 101) is drawn normally.
 *
 * The divisor table is volatile in the ROM's own spelling and stays that way --
 * it forces the 100/10/1 loads to be re-read per iteration instead of folded
 * into immediates, which is what makes this a loop at all.
 * r63: a plain or const table keeps the divisor in a register across the
 * division call, so the modulo's reload of gMeterDecimalDivisors[i] is lost
 * (0x94 against 0x8c).
 */
void dMeter_c::CalculateDigits(unsigned short value) {
    int flag = 0;
    int i;
    for (i = 0; i < METER_NUM_DIGITS; i++) {
        int digit = value / gMeterDecimalDivisors[i];
        if (digit == 0 && flag == 0 && i != METER_NUM_DIGITS - 1) {
            mDigits[i] = -1;
        } else {
            mDigits[i] = digit;
            flag = 1;
        }
        value = value % gMeterDecimalDivisors[i];
    }
}

/* ROM ordinal 2 -- dMeter_c::RenderTimeTimer(), size 0x440 */
void dMeter_c::RenderTimeTimer() {
    unsigned long long t;
    unsigned long long min;
    unsigned long long sec;
    unsigned long long centi;

    if (gShowRaceTimer == 0)
        return;

    t = gRaceTimer.GetTime() << 6;
    sec = t / METER_CLOCK_TICKS_PER_SECOND;
    centi = t / METER_CLOCK_TICKS_PER_MS % 1000 / 10; /* hundredths of a second */
    min = sec / 60; /* 60 seconds a minute */
    sec = sec % 60; /* seconds past the minute */

    if (min >= 100) { /* the display tops out at 99:59.99 */
        min = 99; /* the maximum minutes shown */
        sec = 59; /* the maximum seconds shown */
        centi = 99; /* the maximum hundredths shown */
    }

    if (min / 10 != 0) { /* the minutes' tens digit: shown from 10 minutes */
        if (GetOwnerLanguage() == OWNER_LANGUAGE_SPANISH || GetOwnerLanguage() == OWNER_LANGUAGE_ITALIAN || GetOwnerLanguage() == OWNER_LANGUAGE_FRENCH) {
            OAM::Render(0, &OAM::TIME_FR_IT_ES, 0xa4, 0x1e, -1, 1, FX32_ONE, FX32_ONE, 0, -1); /* the caption, when the tens digit shows */
        } else {
            OAM::Render(0, &OAM::TIME, 0xa4, 0x1e, -1, 1, FX32_ONE, FX32_ONE, 0, -1); /* the caption, when the tens digit shows */
        }
        OAM::Render(false, OAM::NUMBERS[min / 10], 0xb8, 0x16, -1, 1, 0); /* minutes, tens */
    } else {
        if (GetOwnerLanguage() == OWNER_LANGUAGE_SPANISH || GetOwnerLanguage() == OWNER_LANGUAGE_ITALIAN || GetOwnerLanguage() == OWNER_LANGUAGE_FRENCH) {
            OAM::Render(0, &OAM::TIME_FR_IT_ES, 0xac, 0x1e, -1, 1, FX32_ONE, FX32_ONE, 0, -1); /* the caption, moved right when it does not */
        } else {
            OAM::Render(0, &OAM::TIME, 0xac, 0x1e, -1, 1, FX32_ONE, FX32_ONE, 0, -1); /* the caption, moved right when it does not */
        }
    }

    OAM::Render(false, OAM::NUMBERS[min % 10], 0xc0, 0x16, -1, 1, 0); /* minutes, units */
    OAM::Render(false, &OAM::MINUTES, 0xc4, 0x1e, -1, 1, 0); /* the minutes mark */
    OAM::Render(false, OAM::NUMBERS[sec / 10], 0xcf, 0x16, -1, 1, 0); /* seconds, tens */
    OAM::Render(false, OAM::NUMBERS[sec % 10], 0xd7, 0x16, -1, 1, 0); /* seconds, units */
    OAM::Render(false, &OAM::SECONDS, 0xdb, 0x1e, -1, 1, 0); /* the seconds mark */
    OAM::Render(false, OAM::NUMBERS[centi / 10], 0xe8, 0x16, -1, 1, 0); /* hundredths, tens */
    OAM::Render(false, OAM::NUMBERS[centi % 10], 0xf0, 0x16, -1, 1, 0); /* hundredths, units */
}

/* ROM ordinal 1 -- dMeter_c::~dMeter_c() (deleting, D0), size 0x44 */
/* No body here, and none is possible: D0 is the deleting destructor and the
 * compiler writes all of it. The inline `~dMeter_c() {}` in include/dMeter_c.h
 * is the whole source, and mwccarm emits D1 and D0 from it in that order, which
 * is cartridge order, and emits no D2 at all.
 *
 * What the cartridge's 0x44 bytes do: the same two vptr stores and the same
 * fBase_c chain call as D1 below, then `ldr r1, =GAME_HEAP_PTR; ldr r1, [r1]`
 * and `bl Memory::Deallocate(void*, mHeap::Heap_t*)` (arm9) before returning
 * the object in r0. So the deallocation is fBase_c's operator delete inlined
 * here, and it does name a heap -- the global game heap, loaded from
 * arm9.
 */

/* ROM ordinal 0 -- dMeter_c::~dMeter_c() (complete, D1), size 0x30 */
/* No body here either, for the same reason. The cartridge's 0x30 bytes are two
 * vtable stores and one call, and every one of the three follows from
 * `struct dMeter_c : dBase_c`:
 *
 *     str r2, [r4]     ; _ZTV8dMeter_c
 *     str r1, [r4]     ; _ZTV7dBase_c   -- dBase_c's dtor, INLINED
 *     bl  _ZN7fBase_cD2Ev   ; fBase_c::~fBase_c() (base, D2)
 *
 * The second store is there because include/dBase_c.h defines that class's
 * destructor in its class body, so it inlines into every derived destructor.
 * There is no third store and no second call: dMeter_c adds no member with a
 * destructor of its own.
 */
