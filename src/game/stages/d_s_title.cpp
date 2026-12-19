//cpp
/* dScTitle_c -- the title / level-select screen, ov003.
 *
 * A 0x36-entry level list (sTitleLevelEntries) with a cursor, gTitleCursor,
 * that D-pad up and down move one entry at a time, wrapping (up adds 0x35,
 * which is -1 modulo 0x36), a confirm that either fades to the picked level
 * or hands off to one of the two special entries, and a scrolling window,
 * gTitleListTop, that keeps the cursor on screen. Its startup use is not
 * established by these consumers. 11 functions:
 * the seven dScene_c slots every direct child
 * overrides (0, 3, 6, 9, 12, 16, 17 -- the class adds no new virtual), the
 * scroll helper TitleScrollLevelList, the factory dScTitle_c_classInit,
 * which abuts InitResources, and above it the two BG0 text
 * writers only the scroll helper calls. D1/D0 are not written here: the
 * header's inline destructor plus the key function (InitResources) emits
 * them, D1 first, the ROM's order.
 *
 * Source order is the reverse of the ROM's -- mwccarm emits .text in
 * reverse source order. Do not reorder.
 *
 * deslop leftovers:
 * - TitleScrollLevelList's name is coined, like TitlePrintLevelRow and
 *   TitlePrintString. Both call sites pass this, and the method form matches.
 *   The body does not read the receiver.
 */

#include "dScTitle_c.h"
#include "GameMode.h"
#include "Sublevel.h"
#include "ProfileId.h"
#include "SpawnInfo.h"
#include "decl_common.h"
#include "Sound.h"
#include "PlayerInput.h"
#include "private/controller_input.h"
#include "dFdBrightness_c.h"
#include "nitro/gx/gx_bgcnt.h"
#include "nitro/gx/gx.h"
#include "nitro/gx/gx_vramcnt.h"
#include "nitro/gx/gx_load.h"
#include "GX.h"
#include "OAM.h"
#include "nitro/hw/registers.h"
#include "nitro/mi/memory.h"
#include "nitro/gx/g2.h"
#include "nitro/gx/gxcommon.h"
#include "math/CalcLib.h"
#include "dFdColor_c.h"
#include "sound_data.h"
#include "nitro/pad/pad_keys.h"

/* The cursor's key repeat: the first step waits longer. */
#define TITLE_REPEAT_FIRST_FRAMES 8
#define TITLE_DECIMAL_BASE        10
#define TITLE_NUMBER_COLUMNS      3 /* the two digits and a blank column before the name */
#define TITLE_FONT_CHAR_BYTES     0x2000
#define TITLE_FONT_PLTT_BYTES     0x200
#define TITLE_BG0_MAP_ENTRIES     0x1800 /* 6 screen maps of 1024 entries, all cleared to blanks */
#define TITLE_FRAME_STEP          2
#define TITLE_SOUND_GROUP         2
#define DEBUG_SETTING_TITLE_CLEARED_A 0x340 /* two gDebugSettings bytes the title clears on entry */
#define DEBUG_SETTING_TITLE_CLEARED_B 0x341
#define TITLE_CURSOR_FIRST_ROW    2 /* the cursor's y is its row from the list top + 2, times 8 */
#define TITLE_CURSOR_X            8 /* the cursor sprite's x, in attr1 (the upper half of attr01) */
#define TITLE_REPEAT_FRAMES       2

/* SetFaders stores the fade controller here; slot 5 waits for the entrance fade. */

/* Stack slot whose address Render passes to OAM::EnableSubOAM. The callee
 * does not read it; the call still has to materialize the pointer in r0. */
struct OamTmp {
    int x;
};

/* ROM symbols this TU references that no header in the tree declares yet,
 * spelt by their exact final names under C linkage the way decl_common.h
 * spells its own. Everything else these
 * functions call comes from decl_common.h or Sound.h and is deliberately
 * NOT repeated here. */
extern "C" {
/* The level-list cursor index. RECONCILED: the three legacy sources spelt
 * it `int[]`, `int` and `u32`. `u32` is the one the bytes need, because
 * Behavior's `% 0x36` is an unsigned reduction; the array spelling was only
 * ever read at [0]. */
extern u32 gTitleCursor;
extern dFdBrightness_c *gSceneFader;
extern PadData gPadData[];
extern u8 gGameMode;
/* The scene-wide colour fader, dScene_c's dFdColor_c in
   src/game/stages/d_scene.cpp. */
extern dFdColor_c gSceneColorFader;
extern char gBuildTimeString[];
extern u8 gMainScreenLayers;
extern int gFrameStep;
extern char gDebugSettings[];
extern void Enable3dEngines(void);
/* The print helper reads name; Behavior reads the signed level ID and entrance.
 * IDs -2 and -1 select the versus and minigame scenes. The two trailing bytes
 * are natural alignment padding; no observed consumer reads them. These type
 * and field names describe the consumers, not recovered original spellings. */
struct TitleLevelEntry {
    const char *name;
    s8 levelID;
    u8 entranceID;
};
typedef char TitleLevelEntry_size_must_be_0x08[sizeof(TitleLevelEntry) == 0x08 ? 1 : -1];

/* The two entries of the list that are not levels. */
#define TITLE_ENTRY_MINIGAME (-1)
#define TITLE_ENTRY_VS       (-2)
/* sTitleLevelEntries' length: the 52 sublevels and the two entries above. */
#define TITLE_LEVEL_COUNT 54
/* The level list on BG0 (debug font tiles). */
#define TITLE_BLANK_TILE        0xff
#define TITLE_DIGIT_TILE_0      0x30
#define TITLE_LIST_FIRST_ROW    2
#define TITLE_LIST_END_ROW      23
#define TITLE_LIST_COL          3
#define TITLE_ROW_END_COL       0x1d
#define TITLE_CURSOR_ROWS_ABOVE 10 /* the cursor's row in a scrolled list */
#define TITLE_CURSOR_ROWS_TO_END 11 /* ...and the rows from it to the end */

/* Displayed strings retain their exact cartridge spelling. The compiler owns
 * the literal pool; the manifest binds its generated names to address labels. */
extern const TitleLevelEntry sTitleLevelEntries[] = {
    {"Test Map", SUBLEVEL_TEST_MAP, 0},
    {"Main Castle Map", SUBLEVEL_MAIN_CASTLE, 0},
    {"Castle 1F", SUBLEVEL_CASTLE_1F, 0},
    {"Main Garden Map", SUBLEVEL_MAIN_GARDEN, 0},
    {"Castle B1", SUBLEVEL_CASTLE_B1, 0},
    {"Castle 2F", SUBLEVEL_CASTLE_2F, 0},
    {"BombHei Map", SUBLEVEL_BOMBHEI_MAP, 0},
    {"Battan King Map", SUBLEVEL_BATTAN_KING_MAP, 0},
    {"Kaizoku Irie", SUBLEVEL_KAIZOKU_IRIE, 0},
    {"Kaizoku Ship", SUBLEVEL_KAIZOKU_SHIP, 0},
    {"Snow Mt", SUBLEVEL_SNOW_MT, 0},
    {"Snow Slider", SUBLEVEL_SNOW_SLIDER, 0},
    {"Teresa House", SUBLEVEL_TERESA_HOUSE, 0},
    {"Cave", SUBLEVEL_CAVE, 0},
    {"Fire Land", SUBLEVEL_FIRE_LAND, 0},
    {"Fire Mt", SUBLEVEL_FIRE_MT, 0},
    {"Desert Land", SUBLEVEL_DESERT_LAND, 0},
    {"Desert Py", SUBLEVEL_DESERT_PY, 0},
    {"Water Land", SUBLEVEL_WATER_LAND, 0},
    {"Snow Land", SUBLEVEL_SNOW_LAND, 0},
    {"Snow Kama", SUBLEVEL_SNOW_KAMA, 0},
    {"Water City", SUBLEVEL_WATER_CITY, 0},
    {"Hight Mt", SUBLEVEL_HIGH_MT, 0},
    {"High Slider", SUBLEVEL_HIGH_SLIDER, 0},
    {"Tibi Deka D", SUBLEVEL_TIBI_DEKA_D, 0},
    {"Tibi Deka T", SUBLEVEL_TIBI_DEKA_T, 0},
    {"Tibi Deka In", SUBLEVEL_TIBI_DEKA_IN, 0},
    {"Clock Tower", SUBLEVEL_CLOCK_TOWER, 0},
    {"Rainbow Cruise", SUBLEVEL_RAINBOW_CRUISE, 0},
    {"Peach Slider Map", SUBLEVEL_PEACH_SLIDER, 0},
    {"Suisou", SUBLEVEL_SUISOU, 0},
    {"Habatake", SUBLEVEL_HABATAKE, 0},
    {"Horisoko", SUBLEVEL_HORISOKO, 0},
    {"Metal Switch", SUBLEVEL_METAL_SWITCH, 0},
    {"Rainbow Mario", SUBLEVEL_RAINBOW_MARIO, 0},
    {"Koopa1 Map", SUBLEVEL_KOOPA1_MAP, 0},
    {"Koopa1 Boss", SUBLEVEL_KOOPA1_BOSS, 0},
    {"Koopa2 Map", SUBLEVEL_KOOPA2_MAP, 0},
    {"Koopa2 Boss", SUBLEVEL_KOOPA2_BOSS, 0},
    {"Koopa3 Map", SUBLEVEL_KOOPA3_MAP, 0},
    {"Koopa3 Boss", SUBLEVEL_KOOPA3_BOSS, 0},
    {"Onimasu Test Map", SUBLEVEL_TEST_MAP_B, 0},
    {"Vs Cross", SUBLEVEL_VS_CROSS, 0},
    {"Vs Island", SUBLEVEL_VS_ISLAND, 0},
    {"Ex Mario Map", SUBLEVEL_EX_M_MAP, 0},
    {"Ex Mario Boss", SUBLEVEL_EX_MARIO, 0},
    {"Ex Luigi Map", SUBLEVEL_EX_L_MAP, 0},
    {"Ex Luigi Boss", SUBLEVEL_EX_LUIGI, 0},
    {"Ex Wario Map", SUBLEVEL_EX_W_MAP, 0},
    {"Ex Wario Boss", SUBLEVEL_EX_WARIO, 0},
    {"Play Room", SUBLEVEL_PLAYROOM, 0},
    {"Vs Main", SUBLEVEL_VS_MAIN, 0},
    {"VS Entry", TITLE_ENTRY_VS, 0},
    {"Mini Game", TITLE_ENTRY_MINIGAME, 0},
};
}

/* The stylus went down this frame: held, with the held state just changed
 * (see PlayerInput.h). Int-returning, so the ROM materializes the 0/1 it
 * ORs into the confirm test. */
static inline int IsTouchStarted() {
    int started = 0;
    u8 slot = gActivePlayerSlot;
    if (gTouchInfo[slot].held != 0)
        started = gTouchInfo[slot].edge != 0;
    return started;
}

/* prints one row of the level list into the BG0 screen
 * map at (row, col): the level number in two digits (a blank for a leading
 * zero), a blank, the level's name from sTitleLevelEntries, then blanks out
 * to column 0x1d. Coined name. Called only from TitleScrollLevelList. Each
 * tile goes through MIi_CpuClear16 from a volatile temporary, five of them;
 * that is the spelling the bytes need. */
void TitlePrintLevelRow(int level, int row, int col) {
    volatile u16 t0, t1, t2, t3, t4;
    int tens = level / TITLE_DECIMAL_BASE;
    int ones = level % TITLE_DECIMAL_BASE;
    short *scr = (short *)G2_GetBG0ScrPtr();
    short *d = scr + (col + (row << 5));
    t0 = tens == 0 ? TITLE_BLANK_TILE : tens + TITLE_DIGIT_TILE_0;
    MI_CpuFill16(d, t0, sizeof(u16));
    t1 = ones + TITLE_DIGIT_TILE_0;
    MI_CpuFill16(d + 1, t1, sizeof(u16));
    t2 = TITLE_BLANK_TILE;
    short *d2 = d + 2; // third entry of the row
    d += TITLE_NUMBER_COLUMNS;
    MI_CpuFill16(d2, t2, sizeof(u16));
    int cnt = TITLE_ROW_END_COL - col;
    const signed char *s = reinterpret_cast<const signed char *>(sTitleLevelEntries[level].name);
    while (*s != 0) {
        t3 = *s++;
        MI_CpuFill16(d, t3, sizeof(u16));
        d++;
        cnt--;
    }
    for (int i = 0; i < cnt; i++) {
        t4 = TITLE_BLANK_TILE;
        MI_CpuFill16(d, t4, sizeof(u16));
        d++;
    }
}

/* copies a NUL-terminated string into the BG0 screen map
 * at (row, col), one tile per character. Called only from
 * TitleScrollLevelList, for the caption. Coined name. */
void TitlePrintString(signed char *s, int row, int col) {
    short *p = (short *)G2_GetBG0ScrPtr() + (col + (row << 5));
    if (*s == 0)
        return;
    do {
        *p++ = *s++;
    } while (*s != 0);
}

/* Reconstructed source-style name: SM64DS proves dScTitle_c through RTTI,
 * allocation size, vtable identity, and the TITLE registry profile; later
 * EAD lineage supplies classInit. Exact original spelling is not preserved.
 * Historical alias: dScTitle_c_classInit.
 *
 * Every instruction the cartridge has here falls out of the one `new`.
 * loads 0x54 -- the class's own size -- into fBase_c::operator
 * new; the inlined ctor runs fBase_c's C2, stores dBase_c then dScene_c's
 * vptrs, ORs pauseFlags 1 and 4 (dScene_c::dScene_c), then stores this
 * class's vptr. The null check is the one `new` itself emits. */
dScTitle_c *dScTitle_c_classInit(void) {
    return new dScTitle_c();
}

/* vtable slot 0, KEY FUNCTION. Brings the 2D engines up
 * for the title screen: banks, graphics mode, BG0 char/palette and the OBJ
 * set, blanks the BG0 screen map, then seeds the scroll window from the
 * cursor and starts the title music. */
s32 dScTitle_c::InitResources() {
    UnloadArchives();
    Enable3dEngines();
    GX::DisableAllBanks();
    GX_SetBankForBG(GX_VRAM_BG_128_D);
    GX_SetBankForOBJ(GX_VRAM_OBJ_128_A);
    GX_SetOBJVRamModeChar(GX_OBJVRAMMODE_CHAR_2D);
    GX_SetGraphicsMode(GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BG0_AS_2D);
    GXS_DispOn();
    ClearDebugFontLoaded();
    G2_SetBG0Priority(0);
    G2_SetBG0Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0xf800,
                     GX_BG_CHARBASE_0x00000, GX_BG_EXTPLTT_01);
    G2_BG0Mosaic(0);
    GX_LoadBG0Char(gDebugFontChars, 0, TITLE_FONT_CHAR_BYTES);
    GX_LoadBGPltt(gFont2DNcl, 0, TITLE_FONT_PLTT_BYTES);
    {
        u16 *scr = (u16 *)G2_GetBG0ScrPtr();
        int i = 0;
        do {
            *scr++ = TITLE_BLANK_TILE;
            i++;
        } while (i < TITLE_BG0_MAP_ENTRIES);
    }
    GX_LoadOBJ(gDebugLevelSelectArrowNcg, 0, TITLE_FONT_CHAR_BYTES);
    GX_LoadOBJPltt(gFont2DNcl, 0, TITLE_FONT_PLTT_BYTES);
    gMainScreenLayers = DISPLAY_LAYER_BG0 | DISPLAY_LAYER_OBJ;
    GX_SetVisiblePlane(DISPLAY_LAYER_BG0 | DISPLAY_LAYER_OBJ);
    gFrameStep = TITLE_FRAME_STEP;
    this->TitleScrollLevelList();
    G2_SetBG0Offset(0, 0);
    gDebugSettings[DEBUG_SETTING_TITLE_CLEARED_A] = 0;
    gDebugSettings[DEBUG_SETTING_TITLE_CLEARED_B] = 0;
    Sound::LoadInitialGroup(TITLE_SOUND_GROUP);
    Sound::LoadAndSetMusic_Layer1(NCS_BGM_SELECT);
    return 1;
}

/* vtable slot 3. The title scene owns only its voice
 * group; releasing that is the whole teardown. */
s32 dScTitle_c::CleanupResources() {
    Sound::UnsetPlayerVoiceGroup();
    return 1;
}

/* vtable slot 6. Level-select cursor update: on confirm
 * (A or START, or a new stylus touch) starts the scene fade / loads the
 * picked level from sTitleLevelEntries; otherwise D-pad up or down moves the
 * cursor one entry (up adds 0x35) with the repeat delay at mRepeatDelay,
 * wrapping the index modulo 0x36. */
s32 dScTitle_c::Behavior() {
    if (gSceneFader->IsAtStart() && ((gPadData[0].pressed & (PAD_BUTTON_A | PAD_BUTTON_START)) | IsTouchStarted()) != 0) {
        u32 i;
        s8 t;
        Sound_PlayBank2_2D(NCS_SE_SYS_ENTER);
        i = gTitleCursor;
        t = sTitleLevelEntries[i].levelID;
        if (t == TITLE_ENTRY_MINIGAME || IsTouchStarted()) {
            dScene_c::StartSceneFade(PROFILE_MINIGAME, 0, FADE_COLOR_BLACK);
            Sound::StopLoadedMusic_Layer1(MUSIC_FADE_FRAMES);
        } else if (t == TITLE_ENTRY_VS) {
            dScene_c::StartSceneFade(PROFILE_ENTRY, ENTRY_START_NEW, FADE_COLOR_BLACK);
            Sound::StopLoadedMusic_Layer1(MUSIC_FADE_FRAMES);
        } else {
            gGameMode = GAME_MODE_ADVENTURE;
            LoadLevelNoReturn(t, sTitleLevelEntries[i].entranceID, 1, 0);
            SetPlayerGlobals();
            SetNumPlayers(1);
            dScene_c::StartSceneFade(PROFILE_STAR_SELECT, 0, FADE_COLOR_BLACK);
            gSceneColorFader.color = FADE_COLOR_WHITE;
        }
    } else {
        u16 v = gPadData[0].held;
        if (v & PAD_KEY_UP) {
            int h = gPadData[0].pressed & PAD_KEY_UP;
            if (h != 0 || mRepeatDelay == 0) {
                mRepeatDelay = h ? TITLE_REPEAT_FIRST_FRAMES : TITLE_REPEAT_FRAMES;
                gTitleCursor += TITLE_LEVEL_COUNT - 1;
                Sound_PlayBank2_2D(NCS_SE_SYS_CURSOR);
            }
        } else if (v & PAD_KEY_DOWN) {
            int h = gPadData[0].pressed & PAD_KEY_DOWN;
            if (h != 0 || mRepeatDelay == 0) {
                mRepeatDelay = h ? TITLE_REPEAT_FIRST_FRAMES : TITLE_REPEAT_FRAMES;
                gTitleCursor += 1;
                Sound_PlayBank2_2D(NCS_SE_SYS_CURSOR);
            }
        }
    }

    gTitleCursor = gTitleCursor % TITLE_LEVEL_COUNT;
    DecIfAbove0_Short(&mRepeatDelay);
    this->TitleScrollLevelList();
    return 1;
}

/* vtable slot 9. Real C++ method over the shared header;
 * this body never touches its own fields. */
s32 dScTitle_c::Render() {
    OamTmp tmp;
    OAM::EnableSubOAM(&tmp);
    {
        int idx = OAM::objCountMain;
        unsigned int v = ((gTitleCursor - gTitleListTop + TITLE_CURSOR_FIRST_ROW) << 3) & 0xff; // row in 8-px units, as the OAM y byte
        GXOamAttr *p = &OAM::bufferMain[idx];
        p->attr01 = v | (TITLE_CURSOR_X << 16);
        p->attr2 = 0;
    }
    return 1;
}

/* vtable slot 12. Nothing to unwind; the slot exists only
 * so dScene_c's teardown has something to call. */
void dScTitle_c::OnPendingDestroy() {}

/* scrolls the level-list window so the cursor stays on
 * screen: clamps the first shown entry, gTitleListTop, redraws the visible rows
 * through TitlePrintLevelRow, then repaints the caption. Coined name.
 * The body does not read this; both call sites still pass the receiver.
 *
 * RECONCILED: decl_common.h already declares gTitleListTop `extern int`, so
 * the legacy `int[]` spelling is dropped in favour of the header's scalar
 * and the `[0]` subscripts became scalar accesses. */
void dScTitle_c::TitleScrollLevelList() {
    int v = gTitleCursor;
    int nv = v - TITLE_CURSOR_ROWS_ABOVE;
    gTitleListTop = nv;
    unsigned int t = (v + TITLE_CURSOR_ROWS_TO_END);
    if (t > TITLE_LEVEL_COUNT) {
        gTitleListTop = nv - (t - TITLE_LEVEL_COUNT);
    }
    if (gTitleListTop < 0)
        gTitleListTop = 0;
    int s = gTitleListTop;
    int cnt = TITLE_LEVEL_COUNT - s;
    int end = cnt + TITLE_LIST_FIRST_ROW;
    if (end > TITLE_LIST_END_ROW)
        end = TITLE_LIST_END_ROW;
    int i;
    int j = s;
    for (i = TITLE_LIST_FIRST_ROW; i < end; i++) {
        TitlePrintLevelRow(j, i, TITLE_LIST_COL);
        j++;
    }
    TitlePrintString((signed char *)gBuildTimeString, 0, 0);
}

/* D0 and D1: neither is written here.
 * The header's inline destructor is what emits the pair, D1 first, the
 * ROM's order (out of line mwccarm emits D2, D0, D1 plus a D2 the ROM never
 * carried). The key function is InitResources -- the first DECLARED
 * non-inline virtual -- and defining it here emits the vtable whose slots
 * 16/17 odr-use both halves. The empty bodies still reproduce all 0x8c
 * bytes: three inlined vptr stores plus fBase_c::~fBase_c, and D0's
 * inherited operator delete. See include/dScTitle_c.h. */

/* Non-actor registry profile: allocating factory, behavior and render priorities. */
extern "C" BaseSpawnInfo<dScTitle_c> g_profile_TITLE = {dScTitle_c_classInit, 2, 4};
