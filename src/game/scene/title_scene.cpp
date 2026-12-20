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

struct OamUnusedArg {
    int x;
};

extern "C" {
extern u32 g_title_cursor;
extern dFdBrightness_c* g_scene_fader;
extern PadSample g_pad_data[];
extern u8 g_game_mode;

extern dFdColor_c g_scene_color_fader;
extern char g_build_time_string[];
extern u8 g_main_screen_layers;
extern int g_frame_step;
extern void enable3_d_engines(void);

struct TitleLevelEntry {
    const char* name;
    s8 level_id;
    u8 entrance_id;
};
typedef char TitleLevelEntrySizeMustBe0x08[sizeof(TitleLevelEntry) == 0x08 ? 1 : -1];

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

extern const TitleLevelEntry s_title_level_entries[] = {
    { "Test Map", SUBLEVEL_TEST_MAP, 0 },
    { "Main Castle Map", SUBLEVEL_MAIN_CASTLE, 0 },
    { "Castle 1F", SUBLEVEL_CASTLE_1F, 0 },
    { "Main Garden Map", SUBLEVEL_MAIN_GARDEN, 0 },
    { "Castle B1", SUBLEVEL_CASTLE_B1, 0 },
    { "Castle 2F", SUBLEVEL_CASTLE_2F, 0 },
    { "BombHei Map", SUBLEVEL_BOMBHEI_MAP, 0 },
    { "Battan King Map", SUBLEVEL_BATTAN_KING_MAP, 0 },
    { "Kaizoku Irie", SUBLEVEL_KAIZOKU_IRIE, 0 },
    { "Kaizoku Ship", SUBLEVEL_KAIZOKU_SHIP, 0 },
    { "Snow Mt", SUBLEVEL_SNOW_MT, 0 },
    { "Snow Slider", SUBLEVEL_SNOW_SLIDER, 0 },
    { "Teresa House", SUBLEVEL_TERESA_HOUSE, 0 },
    { "Cave", SUBLEVEL_CAVE, 0 },
    { "Fire Land", SUBLEVEL_FIRE_LAND, 0 },
    { "Fire Mt", SUBLEVEL_FIRE_MT, 0 },
    { "Desert Land", SUBLEVEL_DESERT_LAND, 0 },
    { "Desert Py", SUBLEVEL_DESERT_PY, 0 },
    { "Water Land", SUBLEVEL_WATER_LAND, 0 },
    { "Snow Land", SUBLEVEL_SNOW_LAND, 0 },
    { "Snow Kama", SUBLEVEL_SNOW_KAMA, 0 },
    { "Water City", SUBLEVEL_WATER_CITY, 0 },
    { "Hight Mt", SUBLEVEL_HIGH_MT, 0 },
    { "High Slider", SUBLEVEL_HIGH_SLIDER, 0 },
    { "Tibi Deka D", SUBLEVEL_TIBI_DEKA_D, 0 },
    { "Tibi Deka T", SUBLEVEL_TIBI_DEKA_T, 0 },
    { "Tibi Deka In", SUBLEVEL_TIBI_DEKA_IN, 0 },
    { "Clock Tower", SUBLEVEL_CLOCK_TOWER, 0 },
    { "Rainbow Cruise", SUBLEVEL_RAINBOW_CRUISE, 0 },
    { "Peach Slider Map", SUBLEVEL_PEACH_SLIDER, 0 },
    { "Suisou", SUBLEVEL_SUISOU, 0 },
    { "Habatake", SUBLEVEL_HABATAKE, 0 },
    { "Horisoko", SUBLEVEL_HORISOKO, 0 },
    { "Metal Switch", SUBLEVEL_METAL_SWITCH, 0 },
    { "Rainbow Mario", SUBLEVEL_RAINBOW_MARIO, 0 },
    { "Koopa1 Map", SUBLEVEL_KOOPA1_MAP, 0 },
    { "Koopa1 Boss", SUBLEVEL_KOOPA1_BOSS, 0 },
    { "Koopa2 Map", SUBLEVEL_KOOPA2_MAP, 0 },
    { "Koopa2 Boss", SUBLEVEL_KOOPA2_BOSS, 0 },
    { "Koopa3 Map", SUBLEVEL_KOOPA3_MAP, 0 },
    { "Koopa3 Boss", SUBLEVEL_KOOPA3_BOSS, 0 },
    { "Onimasu Test Map", SUBLEVEL_TEST_MAP_B, 0 },
    { "Vs Cross", SUBLEVEL_VS_CROSS, 0 },
    { "Vs Island", SUBLEVEL_VS_ISLAND, 0 },
    { "Ex Mario Map", SUBLEVEL_EX_M_MAP, 0 },
    { "Ex Mario Boss", SUBLEVEL_EX_MARIO, 0 },
    { "Ex Luigi Map", SUBLEVEL_EX_L_MAP, 0 },
    { "Ex Luigi Boss", SUBLEVEL_EX_LUIGI, 0 },
    { "Ex Wario Map", SUBLEVEL_EX_W_MAP, 0 },
    { "Ex Wario Boss", SUBLEVEL_EX_WARIO, 0 },
    { "Play Room", SUBLEVEL_PLAYROOM, 0 },
    { "Vs Main", SUBLEVEL_VS_MAIN, 0 },
    { "VS Entry", TITLE_ENTRY_VS, 0 },
    { "Mini Game", TITLE_ENTRY_MINIGAME, 0 },
};
}

static inline int is_touch_started()
{
    int started = 0;
    u8 slot = g_active_player_slot;
    if (g_touch_info[slot].held != 0)
        started = g_touch_info[slot].edge != 0;
    return started;
}

void title_print_level_row(int level, int row, int col)
{
    volatile u16 t0, t1, t2, t3, t4;
    int tens = level / TITLE_DECIMAL_BASE;
    int ones = level % TITLE_DECIMAL_BASE;
    short* scr = (short*)G2_GetBG0ScrPtr();
    short* d = scr + (col + (row << 5));
    t0 = tens == 0 ? TITLE_BLANK_TILE : tens + TITLE_DIGIT_TILE_0;
    MI_CpuFill16(d, t0, sizeof(u16));
    t1 = ones + TITLE_DIGIT_TILE_0;
    MI_CpuFill16(d + 1, t1, sizeof(u16));
    t2 = TITLE_BLANK_TILE;
    short* d2 = d + 2;
    d += TITLE_NUMBER_COLUMNS;
    MI_CpuFill16(d2, t2, sizeof(u16));
    int cnt = TITLE_ROW_END_COL - col;
    const signed char* s = reinterpret_cast<const signed char*>(s_title_level_entries[level].name);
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

void title_print_string(signed char* s, int row, int col)
{
    short* p = (short*)G2_GetBG0ScrPtr() + (col + (row << 5));
    if (*s == 0)
        return;
    do {
        *p++ = *s++;
    } while (*s != 0);
}

dScTitle_c* d_sc_title_c_class_init(void)
{
    return new dScTitle_c();
}

s32 dScTitle_c::init_resources()
{
    unload_archives();
    enable3_d_engines();
    Gfx::disable_all_banks();
    GX_SetBankForBG(GX_VRAM_BG_128_D);
    GX_SetBankForOBJ(GX_VRAM_OBJ_128_A);
    GX_SetOBJVRamModeChar(GX_OBJVRAMMODE_CHAR_2D);
    GX_SetGraphicsMode(GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BG0_AS_2D);
    GXS_DispOn();
    clear_debug_font_loaded();
    G2_SetBG0Priority(0);
    G2_SetBG0Control(
            GX_BG_SCRSIZE_TEXT_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE_0xf800,
            GX_BG_CHARBASE_0x00000,
            GX_BG_EXTPLTT_01
    );
    G2_BG0Mosaic(0);
    GX_LoadBG0Char(g_debug_font_chars, 0, TITLE_FONT_CHAR_BYTES);
    GX_LoadBGPltt(g_font2_d_ncl, 0, TITLE_FONT_PLTT_BYTES);
    {
        u16* scr = (u16*)G2_GetBG0ScrPtr();
        int i = 0;
        do {
            *scr++ = TITLE_BLANK_TILE;
            i++;
        } while (i < TITLE_BG0_MAP_ENTRIES);
    }
    GX_LoadOBJ(g_debug_level_select_arrow_ncg, 0, TITLE_FONT_CHAR_BYTES);
    GX_LoadOBJPltt(g_font2_d_ncl, 0, TITLE_FONT_PLTT_BYTES);
    g_main_screen_layers = DISPLAY_LAYER_BG0 | DISPLAY_LAYER_OBJ;
    GX_SetVisiblePlane(DISPLAY_LAYER_BG0 | DISPLAY_LAYER_OBJ);
    g_frame_step = TITLE_FRAME_STEP;
    this->title_scroll_level_list();
    G2_SetBG0Offset(0, 0);
    g_debug_settings[DEBUG_SETTING_TITLE_CLEARED_A] = 0;
    g_debug_settings[DEBUG_SETTING_TITLE_CLEARED_B] = 0;
    Audio::load_initial_group(TITLE_SOUND_GROUP);
    Audio::load_and_set_music_layer1(NCS_BGM_SELECT);
    return 1;
}

s32 dScTitle_c::cleanup_resources()
{
    Audio::unset_player_voice_group();
    return 1;
}

s32 dScTitle_c::behavior()
{
    if (g_scene_fader->is_at_start()
        && ((g_pad_data[0].pressed & (PAD_BUTTON_A | PAD_BUTTON_START)) | is_touch_started()) != 0) {
        u32 i;
        s8 t;
        sound_play_bank2_2_d(NCS_SE_SYS_ENTER);
        i = g_title_cursor;
        t = s_title_level_entries[i].level_id;
        if (t == TITLE_ENTRY_MINIGAME || is_touch_started()) {
            dScene_c::start_scene_fade(PROFILE_MINIGAME, 0, FADE_COLOR_BLACK);
            Audio::stop_loaded_music_layer1(MUSIC_FADE_FRAMES);
        } else if (t == TITLE_ENTRY_VS) {
            dScene_c::start_scene_fade(PROFILE_ENTRY, ENTRY_START_NEW, FADE_COLOR_BLACK);
            Audio::stop_loaded_music_layer1(MUSIC_FADE_FRAMES);
        } else {
            g_game_mode = GAME_MODE_ADVENTURE;
            load_level_no_return(t, s_title_level_entries[i].entrance_id, 1, 0);
            set_player_globals();
            set_num_players(1);
            dScene_c::start_scene_fade(PROFILE_STAR_SELECT, 0, FADE_COLOR_BLACK);
            g_scene_color_fader.color = FADE_COLOR_WHITE;
        }
    } else {
        u16 v = g_pad_data[0].held;
        if (v & PAD_KEY_UP) {
            int h = g_pad_data[0].pressed & PAD_KEY_UP;
            if (h != 0 || m_repeat_delay == 0) {
                m_repeat_delay = h ? TITLE_REPEAT_FIRST_FRAMES : TITLE_REPEAT_FRAMES;
                g_title_cursor += TITLE_LEVEL_COUNT - 1;
                sound_play_bank2_2_d(NCS_SE_SYS_CURSOR);
            }
        } else if (v & PAD_KEY_DOWN) {
            int h = g_pad_data[0].pressed & PAD_KEY_DOWN;
            if (h != 0 || m_repeat_delay == 0) {
                m_repeat_delay = h ? TITLE_REPEAT_FIRST_FRAMES : TITLE_REPEAT_FRAMES;
                g_title_cursor += 1;
                sound_play_bank2_2_d(NCS_SE_SYS_CURSOR);
            }
        }
    }

    g_title_cursor = g_title_cursor % TITLE_LEVEL_COUNT;
    dec_if_above0_short(&m_repeat_delay);
    this->title_scroll_level_list();
    return 1;
}

s32 dScTitle_c::render()
{
    OamUnusedArg unused_arg;
    g_oam::enable_sub_oam(&unused_arg);
    {
        int idx = g_oam::obj_count_main;
        unsigned int v = ((g_title_cursor - g_title_list_top + TITLE_CURSOR_FIRST_ROW) << 3) & 0xff;
        GXOamAttr* p = &g_oam::buffer_main[idx];
        p->attr01 = v | (TITLE_CURSOR_X << 16);
        p->attr2 = 0;
    }
    return 1;
}

void dScTitle_c::on_pending_destroy()
{ }

void dScTitle_c::title_scroll_level_list()
{
    int v = g_title_cursor;
    int nv = v - TITLE_CURSOR_ROWS_ABOVE;
    g_title_list_top = nv;
    unsigned int t = (v + TITLE_CURSOR_ROWS_TO_END);
    if (t > TITLE_LEVEL_COUNT) {
        g_title_list_top = nv - (t - TITLE_LEVEL_COUNT);
    }
    if (g_title_list_top < 0)
        g_title_list_top = 0;
    int s = g_title_list_top;
    int cnt = TITLE_LEVEL_COUNT - s;
    int end = cnt + TITLE_LIST_FIRST_ROW;
    if (end > TITLE_LIST_END_ROW)
        end = TITLE_LIST_END_ROW;
    int i;
    int j = s;
    for (i = TITLE_LIST_FIRST_ROW; i < end; i++) {
        title_print_level_row(j, i, TITLE_LIST_COL);
        j++;
    }
    title_print_string((signed char*)g_build_time_string, 0, 0);
}

extern "C" BaseSpawnInfo<dScTitle_c> g_profile_title = { d_sc_title_c_class_init, 2, 4 };
