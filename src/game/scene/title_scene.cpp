#include "game/scene/title_scene.h"
#include "game/game_mode.h"
#include "game/stage/area_ids.h"
#include "game/actor/profile_ids.h"
#include "game/actor/spawn_params.h"
#include "game/game_decls.h"
#include "engine/debug/debug_output.h"
#include "audio/sound_player.h"
#include "game/player/player_controls.h"
#include "engine/input/controller_state.h"
#include "engine/display/fader_brightness.h"
#include "nitro/gx/gx_background_control.h"
#include "nitro/gx/gx_display.h"
#include "nitro/gx/gx_vram_banks.h"
#include "nitro/gx/gx_vram_load.h"
#include "engine/render/graphics_state.h"
#include "engine/render/sprite_oam.h"
#include "nitro/hw/io_registers.h"
#include "nitro/mi/mi_memory_ops.h"
#include "nitro/gx/gx_2d.h"
#include "nitro/gx/gx_shared.h"
#include "engine/math/calc.h"
#include "engine/display/fader_color.h"
#include "audio/sound_ids.h"
#include "nitro/pad/pad_key_masks.h"

#define TITLE_REPEAT_FIRST_FRAMES 8
#define TITLE_DECIMAL_BASE        10
#define TITLE_NUMBER_COLUMNS      3
#define TITLE_FONT_CHAR_BYTES     0x2000
#define TITLE_FONT_PLTT_BYTES     0x200
#define TITLE_BG0_MAP_ENTRIES     0x1800
#define TITLE_FRAME_STEP          2
#define TITLE_SOUND_GROUP         2
#define DEBUG_SETTING_TITLE_CLEARED_A 0x340
#define DEBUG_SETTING_TITLE_CLEARED_B 0x341
#define TITLE_CURSOR_FIRST_ROW    2
#define TITLE_CURSOR_X            8
#define TITLE_REPEAT_FRAMES       2

struct OamTmp {
    int x;
};

extern "C" {
extern u32 gTitleCursor;
extern dFdBrightness_c *gSceneFader;
extern PadData gPadData[];
extern u8 gGameMode;

extern dFdColor_c gSceneColorFader;
extern char gBuildTimeString[];
extern u8 gMainScreenLayers;
extern int gFrameStep;
extern void Enable3dEngines(void);

struct TitleLevelEntry {
    const char *name;
    s8 levelID;
    u8 entranceID;
};
typedef char TitleLevelEntry_size_must_be_0x08[sizeof(TitleLevelEntry) == 0x08 ? 1 : -1];

#define TITLE_ENTRY_MINIGAME (-1)
#define TITLE_ENTRY_VS       (-2)
#define TITLE_LEVEL_COUNT 54
#define TITLE_BLANK_TILE        0xff
#define TITLE_DIGIT_TILE_0      0x30
#define TITLE_LIST_FIRST_ROW    2
#define TITLE_LIST_END_ROW      23
#define TITLE_LIST_COL          3
#define TITLE_ROW_END_COL       0x1d
#define TITLE_CURSOR_ROWS_ABOVE 10
#define TITLE_CURSOR_ROWS_TO_END 11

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

static inline int IsTouchStarted() {
    int started = 0;
    u8 slot = gActivePlayerSlot;
    if (gTouchInfo[slot].held != 0)
        started = gTouchInfo[slot].edge != 0;
    return started;
}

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
    short *d2 = d + 2;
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

void TitlePrintString(signed char *s, int row, int col) {
    short *p = (short *)G2_GetBG0ScrPtr() + (col + (row << 5));
    if (*s == 0)
        return;
    do {
        *p++ = *s++;
    } while (*s != 0);
}

dScTitle_c *dScTitle_c_classInit(void) {
    return new dScTitle_c();
}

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

s32 dScTitle_c::CleanupResources() {
    Sound::UnsetPlayerVoiceGroup();
    return 1;
}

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

s32 dScTitle_c::Render() {
    OamTmp tmp;
    OAM::EnableSubOAM(&tmp);
    {
        int idx = OAM::objCountMain;
        unsigned int v = ((gTitleCursor - gTitleListTop + TITLE_CURSOR_FIRST_ROW) << 3) & 0xff;
        GXOamAttr *p = &OAM::bufferMain[idx];
        p->attr01 = v | (TITLE_CURSOR_X << 16);
        p->attr2 = 0;
    }
    return 1;
}

void dScTitle_c::OnPendingDestroy() {}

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

extern "C" BaseSpawnInfo<dScTitle_c> g_profile_TITLE = {dScTitle_c_classInit, 2, 4};
