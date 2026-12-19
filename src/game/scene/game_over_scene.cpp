enum DScGameOverCAssetId {
    ASSET_D_2D_BTM_GAME_OVER_BG_NSC_BIN = 0x0228,
    ASSET_D_2D_GAME_OVER_BG_NCL_BIN = 0x0231,
    ASSET_D_2D_GAME_OVER_BG_NSC_BIN = 0x0232,
    ASSET_D_2D_GAME_OVER_NCG_BIN = 0x0233,
    ASSET_D_2D_GAME_OVER_NCL_BIN = 0x0234,
    ASSET_D_2D_UPR_TOUCH_TO_SELECT_NSC_BIN = 0x025c
};

#include "game/scene/game_over_scene.h"
#include "game/actor/profile_ids.h"
#include "nitro/os/os_user_info.h"
#include "nitro/hw/io_registers.h"
#include "nitro/gx/gx_background_control.h"
#include "nitro/gx/gx_display.h"
#include "nitro/gx/gx_vram_banks.h"
#include "nitro/gx/gx_vram_load.h"
#include "engine/render/graphics_state.h"
#include "game/stage/stage_scene.h"
#include "engine/render/sprite_attributes.h"
#include "engine/render/sprite_oam.h"
#include "game/actor/spawn_params.h"
#include "game/game_decls.h"
#include "menu/message/message_screen.h"
#include "game/player/player_controls.h"
#include "engine/display/fader_brightness.h"
#include "audio/sound_player.h"
#include "audio/sound_ids.h"

#define GAME_OVER_NUM_GLYPHS    8
#define GAME_OVER_BG_PLTT_BYTES  0x1a0
#define GAME_OVER_PLTT_BYTES     0x200
#define GAME_OVER_SOUND_GROUP    2
#define GAME_OVER_BUTTON_X       8
#define GAME_OVER_BUTTON_WIDTH   240
#define GAME_OVER_BUTTON_HEIGHT  32
#define GAME_OVER_CONTINUE_Y     56
#define GAME_OVER_QUIT_Y         104
#define GAME_OVER_NUM_BUTTONS   2
#define GAME_OVER_RETRY         0
#define GAME_OVER_QUIT          1
#define GAME_OVER_CURSOR_CHOOSE 0
#define GAME_OVER_CURSOR_COMMIT 1
#define GAME_OVER_INTRO_SLIDE   0
#define GAME_OVER_INTRO_WAIT    1
#define GAME_OVER_INTRO_DONE    2
#define GAME_OVER_GLYPH_Y            96
#define GAME_OVER_GLYPH_START_DELAY  48
#define GAME_OVER_GLYPH_SPEED        12
#define GAME_OVER_GLYPH_PAUSE        10
#define GAME_OVER_GLYPH_PAUSE_STEP   4

enum GameOverFileId {
    FILE_D_2D_FRAMEWORK_GAMEOVER_NSC_BIN = 0x9801,
    FILE_D_2D_TOUCH_SELECT_4BIT_NCL_BIN = 0x9807,
    FILE_D_2D_GAME_OVER_BG_E_NCG_BIN = 0xa00c,
    FILE_D_2D_TOUCH_SELECT_4BIT_E_NCG_BIN = 0xa00d,
    FILE_D_2D_GAME_OVER_BG_F_NCG_BIN = 0xa40c,
    FILE_D_2D_TOUCH_SELECT_4BIT_F_NCG_BIN = 0xa40d,
    FILE_D_2D_GAME_OVER_BG_G_NCG_BIN = 0xa80c,
    FILE_D_2D_TOUCH_SELECT_4BIT_G_NCG_BIN = 0xa80d,
    FILE_D_2D_GAME_OVER_BG_I_NCG_BIN = 0xac0c,
    FILE_D_2D_TOUCH_SELECT_4BIT_I_NCG_BIN = 0xac0d,
    FILE_D_2D_GAME_OVER_BG_S_NCG_BIN = 0xb00c,
    FILE_D_2D_TOUCH_SELECT_4BIT_S_NCG_BIN = 0xb00d,
};

extern "C" {
u16 s_game_over_prompt_tile_offsets[2] = { 224, 416 };
s16 s_game_over_glyph_start_x[8] = { -96, -69, -42, -16, 274, 297, 325, 352 };
s16 s_game_over_glyph_target_x[8] = { 32, 59, 86, 112, 146, 169, 197, 224 };

OamEntry s_game_over_glyph0 = { 0x00f0, 0x81f0, 0x0000, 0xffff };
OamEntry s_game_over_glyph7 = { 0x00f0, 0x81f0, 0x0018, 0xffff };
OamEntry s_game_over_glyph6 = { 0x00f0, 0x81f0, 0x000c, 0xffff };
OamEntry s_game_over_glyph5 = { 0x00f0, 0x81f0, 0x0014, 0xffff };
OamEntry s_game_over_glyph4 = { 0x00f0, 0x81f0, 0x0010, 0xffff };
OamEntry s_game_over_glyph3 = { 0x00f0, 0x81f0, 0x000c, 0xffff };
OamEntry s_game_over_glyph2 = { 0x00f0, 0x81f0, 0x0008, 0xffff };
OamEntry s_game_over_glyph1 = { 0x00f0, 0x81f0, 0x0004, 0xffff };

OamEntry s_game_over_composite_template[8] = {
    { 0x00e8, 0x8190, 0x0000, 0 }, { 0x00e8, 0x81ab, 0x0004, 0 },      { 0x00e8, 0x81c6, 0x0008, 0 },
    { 0x00e8, 0x81e0, 0x000c, 0 }, { 0x00e8, 0x8002, 0x0010, 0 },      { 0x00e8, 0x8019, 0x0014, 0 },
    { 0x00e8, 0x8035, 0x000c, 0 }, { 0x00e8, 0x8050, 0x0018, 0xffff },
};
OamEntry* s_game_over_glyph_templates[9] = {
    &s_game_over_glyph0, &s_game_over_glyph1, &s_game_over_glyph2,
    &s_game_over_glyph3, &s_game_over_glyph4, &s_game_over_glyph5,
    &s_game_over_glyph6, &s_game_over_glyph7, s_game_over_composite_template,
};
}

extern "C" {
extern dFdBrightness_c* g_scene_fader;
extern int g_frame_step;

extern u8 g_main_screen_layers;
extern u8 g_sub_screen_layers;
extern u8 g_game_over_screen_active;

void* load_file(int handle);
void decompress_lz16(void* src, void* dst);
}

static inline int is_touch_started()
{
    int started = 0;
    unsigned char slot = g_active_player_slot;
    if (g_touch_info[slot].held != 0)
        started = g_touch_info[slot].edge != 0;
    return started;
}

dScGameOver_c* d_sc_game_over_c_class_init(void)
{
    return new dScGameOver_c();
}

s32 dScGameOver_c::init_resources()
{
    void* f;
    int i;

    disable3_d_engines();
    Gfx::disable_all_banks();
    GX_SetBankForBG(GX_VRAM_BG_128_A);
    GX_SetBankForOBJ(GX_VRAM_OBJ_16_G);
    GX_SetBankForSubBG(GX_VRAM_SUB_BG_128_C);
    GX_SetBankForSubOBJ(GX_VRAM_SUB_OBJ_128_D);

    GX_SetOBJVRamModeChar(GX_OBJVRAMMODE_CHAR_2D);
    GXS_SetOBJVRamModeChar(GX_OBJVRAMMODE_CHAR_2D);
    GX_SetGraphicsMode(GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BG0_AS_2D);
    GXS_SetGraphicsMode(GX_BGMODE_3);

    GX_SetBGScrOffset(1);
    GX_SetPower(GX_POWER_ALL);
    GX_DispOn();

    GXS_DispOn();

    G2_SetBG0Priority(0);
    G2_BG0Mosaic(0);
    G2_SetBG0Control(
            GX_BG_SCRSIZE_TEXT_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE_0x7000,
            GX_BG_CHARBASE_0x10000,
            GX_BG_EXTPLTT_01
    );
    set_bg0_offset(0, 0);

    G2_SetBG1Priority(0);
    G2_SetBG1Control(
            GX_BG_SCRSIZE_TEXT_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE_0xf800,
            GX_BG_CHARBASE_0x1c000,
            GX_BG_EXTPLTT_01
    );
    G2_BG1Mosaic(0);
    set_bg1_offset(0, 0);

    load_debug_font();

    G2_SetBG2Priority(0);
    G2_BG2Mosaic(0);
    G2_SetBG2ControlText(
            GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x6800, GX_BG_CHARBASE_0x10000
    );
    set_bg2_offset(0, 0);

    if (get_owner_language() == OS_LANGUAGE_SPANISH) {
        f = load_file(FILE_D_2D_GAME_OVER_BG_S_NCG_BIN);
    } else if (get_owner_language() == OS_LANGUAGE_ITALIAN) {
        f = load_file(FILE_D_2D_GAME_OVER_BG_I_NCG_BIN);
    } else if (get_owner_language() == OS_LANGUAGE_GERMAN) {
        f = load_file(FILE_D_2D_GAME_OVER_BG_G_NCG_BIN);
    } else if (get_owner_language() == OS_LANGUAGE_FRENCH) {
        f = load_file(FILE_D_2D_GAME_OVER_BG_F_NCG_BIN);
    } else {
        f = load_file(FILE_D_2D_GAME_OVER_BG_E_NCG_BIN);
    }
    decompress_lz16(f, G2_GetBG2CharPtr());
    deallocate(f);

    f = load_file(ASSET_D_2D_GAME_OVER_BG_NCL_BIN);
    GX_LoadBGPltt(f, 0, GAME_OVER_BG_PLTT_BYTES);
    deallocate(f);

    f = load_file(ASSET_D_2D_GAME_OVER_BG_NSC_BIN);
    decompress_lz16(f, G2_GetBG2ScrPtr());
    deallocate(f);

    f = load_file(ASSET_D_2D_UPR_TOUCH_TO_SELECT_NSC_BIN);
    decompress_lz16(f, G2_GetBG0ScrPtr());
    deallocate(f);

    G2_SetBG3Priority(0);
    G2_SetBG3ControlText(
            GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x8800, GX_BG_CHARBASE_0x00000
    );
    G2_BG3Mosaic(0);
    load_font(0);

    f = load_file(ASSET_D_2D_GAME_OVER_NCG_BIN);
    decompress_lz16(f, G2_GetOBJCharPtr());
    deallocate(f);

    f = load_file(ASSET_D_2D_GAME_OVER_NCL_BIN);
    GX_LoadOBJPltt(f, 0, GAME_OVER_PLTT_BYTES);
    deallocate(f);

    g_main_screen_layers = DISPLAY_LAYER_BG2 | DISPLAY_LAYER_OBJ;

    G2S_SetBG0Priority(0);
    G2S_BG0Mosaic(0);
    G2S_SetBG0Control(
            GX_BG_SCRSIZE_TEXT_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE_0x8800,
            GX_BG_CHARBASE_0x00000,
            GX_BG_EXTPLTT_01
    );
    set_sub_bg0_offset(0, 0);

    G2S_SetBG1Priority(0);
    G2S_BG1Mosaic(0);
    G2S_SetBG1Control(
            GX_BG_SCRSIZE_TEXT_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE_0x6000,
            GX_BG_CHARBASE_0x00000,
            GX_BG_EXTPLTT_01
    );
    set_sub_bg1_offset(0, 0);

    if (get_owner_language() == OS_LANGUAGE_SPANISH) {
        f = load_file(FILE_D_2D_TOUCH_SELECT_4BIT_S_NCG_BIN);
    } else if (get_owner_language() == OS_LANGUAGE_ITALIAN) {
        f = load_file(FILE_D_2D_TOUCH_SELECT_4BIT_I_NCG_BIN);
    } else if (get_owner_language() == OS_LANGUAGE_GERMAN) {
        f = load_file(FILE_D_2D_TOUCH_SELECT_4BIT_G_NCG_BIN);
    } else if (get_owner_language() == OS_LANGUAGE_FRENCH) {
        f = load_file(FILE_D_2D_TOUCH_SELECT_4BIT_F_NCG_BIN);
    } else {
        f = load_file(FILE_D_2D_TOUCH_SELECT_4BIT_E_NCG_BIN);
    }
    decompress_lz16(f, G2S_GetBG1CharPtr());
    deallocate(f);

    f = load_file(FILE_D_2D_TOUCH_SELECT_4BIT_NCL_BIN);
    GXS_LoadBGPltt(f, 0, GAME_OVER_PLTT_BYTES);
    deallocate(f);

    f = load_file(FILE_D_2D_FRAMEWORK_GAMEOVER_NSC_BIN);
    decompress_lz16(f, G2S_GetBG1ScrPtr());
    deallocate(f);

    G2S_SetBG2Priority(0);
    G2S_BG2Mosaic(0);
    G2S_SetBG2ControlText(
            GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x6800, GX_BG_CHARBASE_0x00000
    );
    set_sub_bg2_offset(0, 0);

    f = load_file(ASSET_D_2D_BTM_GAME_OVER_BG_NSC_BIN);
    decompress_lz16(f, G2S_GetBG2ScrPtr());
    deallocate(f);

    DialogMessage::display_game_over_text(MSG_GAME_OVER);
    update_button_palettes(1);

    m_cursor_state = GAME_OVER_CURSOR_CHOOSE;
    m_selection = GAME_OVER_RETRY;
    m_commit_timer = 0;
    m_flash_timer = 0;
    m_intro_phase = GAME_OVER_INTRO_SLIDE;
    for (i = 0; i < GAME_OVER_NUM_GLYPHS; i++) {
        m_glyph_x[i] = s_game_over_glyph_start_x[i];
        m_glyph_y[i] = GAME_OVER_GLYPH_Y;
        m_glyph_delay[i] = GAME_OVER_GLYPH_START_DELAY;
        m_glyph_unused[i] = 0;
    }

    g_sub_screen_layers = DISPLAY_LAYER_BG2 | DISPLAY_LAYER_OBJ;
    GX_SetVisiblePlane(g_main_screen_layers);
    GXS_SetVisiblePlane(DISPLAY_LAYER_BG2 | DISPLAY_LAYER_OBJ);
    g_game_over_screen_active = 1;
    Audio::load_initial_group(GAME_OVER_SOUND_GROUP);
    Audio::load_and_set_music_layer1(NCS_BGM_GAMEOVER);
    g_frame_step = 1;
    return 1;
}

s32 dScGameOver_c::cleanup_resources()
{
    return 1;
}

s32 dScGameOver_c::behavior()
{
    if (g_scene_fader->is_at_start() != 0) {
        update_intro();

        if (m_intro_phase < GAME_OVER_INTRO_DONE)
            return 1;

        switch (m_cursor_state) {
            case GAME_OVER_CURSOR_CHOOSE: {
                unsigned char idx;
                if (!is_touch_started() && !is_button_input_valid())
                    break;
                idx = g_active_player_slot;
                if (((unsigned char)(g_touch_info[idx].x - GAME_OVER_BUTTON_X) < GAME_OVER_BUTTON_WIDTH
                     && (unsigned char)(g_touch_info[idx].y - GAME_OVER_CONTINUE_Y) < GAME_OVER_BUTTON_HEIGHT)
                    || (m_selection == GAME_OVER_RETRY && is_button_input_valid())) {
                    if (m_selection == GAME_OVER_RETRY)
                        m_flash_timer = (g_frame_step << 3);
                    m_selection = GAME_OVER_RETRY;
                    update_button_palettes(0);
                    m_commit_timer = (g_frame_step << 4);
                    sound_play_bank2_2_d(NCS_SE_SYS_GAMEOVER_RETRY);
                    m_cursor_state = GAME_OVER_CURSOR_COMMIT;
                    break;
                }
                idx = g_active_player_slot;
                if (((unsigned char)(g_touch_info[idx].x - GAME_OVER_BUTTON_X) < GAME_OVER_BUTTON_WIDTH
                     && (unsigned char)(g_touch_info[idx].y - GAME_OVER_QUIT_Y) < GAME_OVER_BUTTON_HEIGHT)
                    || (m_selection == GAME_OVER_QUIT && is_button_input_valid())) {
                    if (m_selection == GAME_OVER_QUIT)
                        m_flash_timer = (g_frame_step << 3);
                    m_selection = GAME_OVER_QUIT;
                    update_button_palettes(0);
                    m_commit_timer = (g_frame_step << 4);
                    sound_play_bank2_2_d(NCS_SE_SYS_GAMEOVER_QUIT);
                    m_cursor_state = GAME_OVER_CURSOR_COMMIT;
                }
                break;
            }
            case GAME_OVER_CURSOR_COMMIT:
                if (m_flash_timer != 0) {
                    m_flash_timer -= g_frame_step;
                    if (m_flash_timer == 0)
                        update_button_palettes(0);
                }
                if (m_commit_timer != 0) {
                    m_commit_timer -= g_frame_step;
                    if (m_commit_timer == 0) {
                        if (m_selection == GAME_OVER_RETRY)
                            continue_after_game_over();
                        else
                            dScene_c::start_scene_fade(PROFILE_DSMT, 0, FADE_COLOR_BLACK);
                        Audio::stop_loaded_music_layer1(MUSIC_FADE_FRAMES);
                    }
                }
                break;
        }
    }
    return 1;
}

s32 dScGameOver_c::render()
{
    int i;
    for (i = 0; i < GAME_OVER_NUM_GLYPHS; i++) {
        g_oam::render(
                0,
                s_game_over_glyph_templates[i],
                m_glyph_x[i],
                m_glyph_y[i],
                -1,
                -1,
                FX32_ONE,
                FX32_ONE,
                0,
                -1
        );
    }
    if (m_intro_phase >= GAME_OVER_INTRO_DONE)
        dScStage_c::render_bouncing_arrows();
    return 1;
}

void dScGameOver_c::on_pending_destroy()
{ }

void dScGameOver_c::update_button_palettes(int unselect_all)
{
    int i;
    for (i = 0; i < GAME_OVER_NUM_BUTTONS; i++) {
        unsigned int v;
        int j;
        unsigned short* p = (unsigned short*)G2S_GetBG1ScrPtr();
        p += s_game_over_prompt_tile_offsets[i];
        if (unselect_all) {
            v = MENU_PLTT_NORMAL;
        } else {
            unsigned int w;
            if ((m_selection == i) && (m_flash_timer == 0))
                w = MENU_PLTT_HIGHLIGHT;
            else
                w = MENU_PLTT_NORMAL;
            v = (unsigned short)w;
        }
        for (j = 0; j < BG_SCR_WIDTH_TILES; j++) {
            p[0] = (p[0] & BG_SCR_TILE_MASK) | v;
            p[BG_SCR_WIDTH_TILES] = (p[BG_SCR_WIDTH_TILES] & BG_SCR_TILE_MASK) | v;
            p[BG_SCR_WIDTH_TILES * 2] = (p[BG_SCR_WIDTH_TILES * 2] & BG_SCR_TILE_MASK) | v;
            p[BG_SCR_WIDTH_TILES * 3] = (p[BG_SCR_WIDTH_TILES * 3] & BG_SCR_TILE_MASK) | v;
            p += 1;
        }
    }
}

void dScGameOver_c::update_intro()
{
    unsigned char s = this->m_intro_phase;
    int i;
    int ip;
    switch (s) {
        case GAME_OVER_INTRO_SLIDE:
            i = 0;
            ip = GAME_OVER_GLYPH_PAUSE;
            do {
                if (m_glyph_delay[i] != 0) {
                    m_glyph_delay[i]--;
                } else {
                    short tgt = s_game_over_glyph_target_x[i];
                    short x = m_glyph_x[i];
                    if (x != tgt) {
                        if (i < GAME_OVER_NUM_GLYPHS / 2) {
                            m_glyph_x[i] += GAME_OVER_GLYPH_SPEED;
                            if (m_glyph_x[i] >= tgt) {
                                m_glyph_x[i] = tgt;
                                m_glyph_delay[i] = ip;
                            }
                        } else {
                            m_glyph_x[i] -= GAME_OVER_GLYPH_SPEED;
                            if (m_glyph_x[i] <= tgt) {
                                m_glyph_x[i] = tgt;
                                m_glyph_delay[i] = ip;
                                m_intro_phase = GAME_OVER_INTRO_WAIT;
                            }
                        }
                    }
                }
                i++;
                ip += GAME_OVER_GLYPH_PAUSE_STEP;
            } while (i < GAME_OVER_NUM_GLYPHS);
            break;

        case GAME_OVER_INTRO_WAIT:
            if (m_glyph_delay[0] != 0) {
                m_glyph_delay[0]--;
                return;
            }
            this->m_intro_phase = GAME_OVER_INTRO_DONE;
            g_main_screen_layers |= DISPLAY_LAYER_BG0;
            g_sub_screen_layers |= DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG1;
            break;
    }
}

extern "C" {
BaseSpawnInfo<dScGameOver_c> g_profile_game_over = { d_sc_game_over_c_class_init, 8, 11 };
}
