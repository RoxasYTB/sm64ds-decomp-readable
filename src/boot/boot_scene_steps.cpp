enum DScBootCAssetId {
    ASSET_D_2D_FRAMEWORK_INITIALIZE_NSC_BIN = 0x022d
};

#include "boot/boot_scene.h"
#include "game/actor/profile_ids.h"
#include "nitro/os/os_user_info.h"
#include "nitro/hw/io_registers.h"
#include "nitro/gx/gx_background_control.h"
#include "nitro/gx/gx_display.h"
#include "nitro/gx/gx_vram_banks.h"
#include "nitro/gx/gx_vram_load.h"
#include "engine/render/graphics_state.h"
#include "engine/task/background_job.h"

#include "game/camera/camera.h"
#include "audio/sound_player.h"
#include "menu/message/message_screen.h"
#include "engine/save/save_file.h"
#include "engine/display/fader_color.h"
#include "game/game_decls.h"
#include "engine/debug/debug_output.h"
#include "menu/message/message_text_bank.h"
#include "game/player/player_controls.h"
#include "engine/input/controller_state.h"
#include "nitro/pad/pad_input.h"
#include "audio/sound_ids.h"
#include "engine/link/wireless_session.h"

#define BOOT_NUM_BUTTONS        2
#define BOOT_BUTTONS_ROW        19
#define BOOT_BUTTON_WIDTH_TILES 16
#define BOOT_SCR_ROW_ENTRIES    32
#define BOOT_SCR_TILE_MASK      0x3ff
#define BOOT_PLTT_NORMAL        0x1000
#define BOOT_PLTT_HIGHLIGHT     0x2000

#define BOOT_LEFT_BUTTON_X       40
#define BOOT_RIGHT_BUTTON_X      136
#define BOOT_BUTTON_WIDTH        80
#define BOOT_BUTTON_Y            152
#define BOOT_BUTTON_HEIGHT       32
#define BOOT_BUTTON_FLASH_FRAMES 16
#define BOOT_INPUT_LOCK_FRAMES   32
#define BOOT_ERASE_FRAMES        120
#define BOOT_FADE_FRAMES         60

enum BootFileId {
    FILE_D_2D_FRAMEWORK_SAVE_NSC_BIN = 0x9803,
    FILE_D_2D_TOUCH_SELECT_4BIT_NCL_BIN = 0x9807,
    FILE_D_2D_TOUCH_SELECT_4BIT_E_NCG_BIN = 0xa00d,
    FILE_D_2D_TOUCH_SELECT_4BIT_F_NCG_BIN = 0xa40d,
    FILE_D_2D_TOUCH_SELECT_4BIT_G_NCG_BIN = 0xa80d,
    FILE_D_2D_TOUCH_SELECT_4BIT_I_NCG_BIN = 0xac0d,
    FILE_D_2D_TOUCH_SELECT_4BIT_S_NCG_BIN = 0xb00d,
};

extern "C" {
extern dFdBrightness_c* g_scene_fader;

extern u8 s_boot_job_done;
extern PadSample g_pad_data[];
extern int g_frame_step;
extern u8 g_sub_screen_layers;
extern u8 g_main_screen_layers;
extern dFdColor_c g_scene_color_fader;

u32 load_compressed_file_at(int fileID, void* target);
void* load_file(int handle);

void decompress_lz16(const void* src, void* dst);
}

enum BootMenuState {
    STATE_BOOT_WAIT = 0,
    STATE_CONFIRM_ERASE = 1,
    STATE_OPEN_FINAL_CONFIRM = 2,
    STATE_FINAL_CONFIRM = 3,
    STATE_BEGIN_ERASE = 4,
    STATE_ERASING = 5,
    STATE_CANCEL_ERASE = 6,
    STATE_POST_ERASE_WAIT = 7
};

s32 dScBoot_c::init_resources()
{
    GX::disable_all_banks();
    GX_SetBankForBG(GX_VRAM_BG_128_A);
    GX_SetBankForOBJ(GX_VRAM_OBJ_128_B);
    GX_SetBankForSubBG(GX_VRAM_SUB_BG_128_C);
    GX_SetBankForSubOBJ(GX_VRAM_SUB_OBJ_128_D);

    GX_SetOBJVRamModeChar(GX_OBJVRAMMODE_CHAR_2D);
    GXS_SetOBJVRamModeChar(GX_OBJVRAMMODE_CHAR_2D);
    GX_SetGraphicsMode(GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BG0_AS_2D);
    GXS_SetGraphicsMode(GX_BGMODE_0);

    GX_SetBGScrOffset(1);
    GX_SetPower(GX_POWER_ALL);
    GX_DispOn();

    GXS_DispOn();
    G2_SetBG0Priority(1);
    G2_SetBG0Control(
            GX_BG_SCRSIZE_TEXT_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE_0xb800,
            GX_BG_CHARBASE_0x10000,
            GX_BG_EXTPLTT_01
    );
    G2_BG0Mosaic(0);
    set_bg0_offset(0, 0);

    decompress_lz16(&s_boot_bg_chars, G2_GetBG0CharPtr());
    GX_LoadBGPltt(&s_boot_bg_palette, 0x1c0, 0x40);
    decompress_lz16(&s_boot_main_bg_screen, G2_GetBG0ScrPtr());

    G2_SetBG3Priority(0);
    G2_SetBG3ControlText(
            GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x8800, GX_BG_CHARBASE_0x00000
    );
    G2_BG3Mosaic(0);
    G2S_SetBG0Priority(0);
    G2S_BG0Mosaic(0);
    G2S_SetBG0Control(
            GX_BG_SCRSIZE_TEXT_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE_0x0000,
            GX_BG_CHARBASE_0x18000,
            GX_BG_EXTPLTT_01
    );
    set_sub_bg0_offset(0, 0);

    G2S_SetBG1Priority(0);
    G2S_BG1Mosaic(0);
    G2S_SetBG1Control(
            GX_BG_SCRSIZE_TEXT_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE_0x0800,
            GX_BG_CHARBASE_0x18000,
            GX_BG_EXTPLTT_01
    );
    set_sub_bg1_offset(0, 0);

    G2S_SetBG2Priority(0);
    G2S_BG2Mosaic(0);
    G2S_SetBG2ControlText(
            GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x1800, GX_BG_CHARBASE_0x10000
    );
    set_sub_bg2_offset(0, 0);

    decompress_lz16(&s_boot_bg_chars, G2S_GetBG2CharPtr());
    GXS_LoadBGPltt(&s_boot_bg_palette, 0, 2);
    GXS_LoadBGPltt(&s_boot_bg_palette, 0x1c0, 0x40);
    decompress_lz16(&s_boot_sub_bg_screen, G2S_GetBG2ScrPtr());

    g_main_screen_layers = DISPLAY_LAYER_BG0;
    g_sub_screen_layers = DISPLAY_LAYER_BG2;
    GX_SetVisiblePlane(DISPLAY_LAYER_BG0);
    GXS_SetVisiblePlane(DISPLAY_LAYER_BG2);

    m_fade_timer = BOOT_FADE_FRAMES;
    m_state = STATE_BOOT_WAIT;
    m_button_flash_timer = 0;
    m_input_lock_timer = 0;
    g_frame_step = 1;
    clear_debug_font_loaded();

    g_scene_color_fader.color = FADE_COLOR_WHITE;
    Audio::play2_d(NCS_SEQARC_NINTENDO, NCS_SE_SYS_NINTENDO);
    s_boot_job_done
            = async_job_start(run_boot_job, 0, ASYNC_JOB_SCENE_PRIORITY, 0, ASYNC_JOB_SCENE_STACK_SIZE);
    return 1;
}

s32 dScBoot_c::behavior()
{
    u16 keys_held, keys_pressed;
    int frame_step;

    frame_step = g_frame_step;
    keys_held = g_pad_data[g_active_player_slot].held;
    keys_pressed = g_pad_data[g_active_player_slot].pressed;

    if (s_boot_job_done == 0) {
        s_boot_job_done = async_job_is_done();
        if (s_boot_job_done == 0) {
            if (m_fade_timer > frame_step * 2) {
                m_fade_timer -= frame_step;
            }
            return 1;
        }
        DialogMessage::load_text();
    }

    if (g_scene_fader->is_at_start() != 0) {
        if (m_button_flash_timer != 0) {
            m_button_flash_timer -= frame_step;
            if (m_button_flash_timer == 0) {
                update_button_palettes();
            }
        }
        if (m_input_lock_timer != 0) {
            m_input_lock_timer -= frame_step;
            return 1;
        }

        switch (m_state) {
            case STATE_BOOT_WAIT:
            case STATE_POST_ERASE_WAIT:
                if (m_fade_timer != 0) {
                    m_fade_timer -= frame_step;
                    if (m_fade_timer == 0) {
                        start_scene_fade(
                                link_get_mode() != LINK_MODE_LOCAL ? PROFILE_ENTRY : PROFILE_DSMT,
                                0,
                                FADE_COLOR_BLACK
                        );
                    } else if (m_state == STATE_BOOT_WAIT
                               && keys_held
                                       == (PAD_BUTTON_A | PAD_BUTTON_B | PAD_BUTTON_X | PAD_BUTTON_Y
                                           | PAD_BUTTON_L | PAD_BUTTON_R)) {
                        u16 lang_file_id;
                        void* palette;

                        if (get_owner_language() == OS_LANGUAGE_SPANISH) {
                            lang_file_id = FILE_D_2D_TOUCH_SELECT_4BIT_S_NCG_BIN;
                        } else if (get_owner_language() == OS_LANGUAGE_ITALIAN) {
                            lang_file_id = FILE_D_2D_TOUCH_SELECT_4BIT_I_NCG_BIN;
                        } else if (get_owner_language() == OS_LANGUAGE_GERMAN) {
                            lang_file_id = FILE_D_2D_TOUCH_SELECT_4BIT_G_NCG_BIN;
                        } else if (get_owner_language() == OS_LANGUAGE_FRENCH) {
                            lang_file_id = FILE_D_2D_TOUCH_SELECT_4BIT_F_NCG_BIN;
                        } else {
                            lang_file_id = FILE_D_2D_TOUCH_SELECT_4BIT_E_NCG_BIN;
                        }
                        load_compressed_file_at(lang_file_id, G2S_GetBG1CharPtr());
                        palette = load_file(FILE_D_2D_TOUCH_SELECT_4BIT_NCL_BIN);
                        GXS_LoadBGPltt(palette, 0, 0x1c0);
                        deallocate(palette);
                        load_compressed_file_at(ASSET_D_2D_FRAMEWORK_INITIALIZE_NSC_BIN, G2S_GetBG1ScrPtr());
                        load_compressed_file_at(
                                FILE_D_2D_FRAMEWORK_SAVE_NSC_BIN, (char*)G2S_GetBG1ScrPtr() + 0x800
                        );
                        DialogMessage::display_boot_confirm_text(MSG_ERASE_ALL_CONFIRM);
                        m_selected_button = 1;
                        update_button_palettes();
                        set_sub_bg0_offset(0, 0);
                        set_sub_bg1_offset(0, 0);
                        g_sub_screen_layers |= DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG1;
                        g_sub_screen_layers &= ~DISPLAY_LAYER_BG2;
                        m_state = STATE_CONFIRM_ERASE;
                    }
                }
                break;

            case STATE_CONFIRM_ERASE:
            case STATE_FINAL_CONFIRM: {
                int player_slot = g_active_player_slot;
                int touch_started = 0;
                if (g_touch_info[player_slot].held != 0 && g_touch_info[player_slot].edge != 0) {
                    touch_started = 1;
                }
                if (touch_started != 0
                    || (keys_pressed & (PAD_BUTTON_A | PAD_BUTTON_START | PAD_KEY_LEFT | PAD_KEY_RIGHT))) {
                    int left_touch_started;

                    if (g_touch_info[player_slot].held != 0 && g_touch_info[player_slot].edge != 0) {
                        left_touch_started = 1;
                    } else {
                        left_touch_started = 0;
                    }
                    if ((left_touch_started != 0
                         && (u8)(g_touch_info[player_slot].x - BOOT_LEFT_BUTTON_X) < BOOT_BUTTON_WIDTH
                         && (u8)(g_touch_info[player_slot].y - BOOT_BUTTON_Y) < BOOT_BUTTON_HEIGHT)
                        || (keys_pressed & PAD_KEY_LEFT)) {
                        if (m_selected_button == 0) {
                            m_button_flash_timer = BOOT_BUTTON_FLASH_FRAMES;
                        }
                        m_selected_button = 0;
                        update_button_palettes();
                        sound_play_bank2_2_d(NCS_SE_SYS_CURSOR);
                        if ((u8)(g_touch_info[g_active_player_slot].x - BOOT_LEFT_BUTTON_X)
                                    < BOOT_BUTTON_WIDTH
                            && (u8)(g_touch_info[g_active_player_slot].y - BOOT_BUTTON_Y)
                                    < BOOT_BUTTON_HEIGHT) {
                            m_input_lock_timer = BOOT_INPUT_LOCK_FRAMES;
                            if (m_state == STATE_CONFIRM_ERASE) {
                                m_state = STATE_OPEN_FINAL_CONFIRM;
                            } else {
                                m_state = STATE_BEGIN_ERASE;
                            }
                        }
                    } else {
                        int right_touch_started;

                        if (g_touch_info[player_slot].held != 0 && g_touch_info[player_slot].edge != 0) {
                            right_touch_started = 1;
                        } else {
                            right_touch_started = 0;
                        }
                        if ((right_touch_started != 0
                             && (u8)(g_touch_info[player_slot].x - BOOT_RIGHT_BUTTON_X) < BOOT_BUTTON_WIDTH
                             && (u8)(g_touch_info[player_slot].y - BOOT_BUTTON_Y) < BOOT_BUTTON_HEIGHT)
                            || (keys_pressed & PAD_KEY_RIGHT)) {
                            if (m_selected_button == 1) {
                                m_button_flash_timer = BOOT_BUTTON_FLASH_FRAMES;
                            }
                            m_selected_button = 1;
                            update_button_palettes();
                            sound_play_bank2_2_d(NCS_SE_SYS_CURSOR);
                            if ((u8)(g_touch_info[g_active_player_slot].x - BOOT_RIGHT_BUTTON_X)
                                < BOOT_BUTTON_WIDTH) {
                                if ((u8)(g_touch_info[g_active_player_slot].y - BOOT_BUTTON_Y)
                                    < BOOT_BUTTON_HEIGHT) {
                                    m_input_lock_timer = BOOT_INPUT_LOCK_FRAMES;
                                    m_state = STATE_CANCEL_ERASE;
                                }
                            }
                        } else if (keys_pressed & (PAD_BUTTON_A | PAD_BUTTON_START)) {
                            m_button_flash_timer = BOOT_BUTTON_FLASH_FRAMES;
                            m_input_lock_timer = BOOT_INPUT_LOCK_FRAMES;
                            update_button_palettes();
                            sound_play_bank2_2_d(NCS_SE_SYS_CURSOR);
                            if (m_selected_button == 0) {
                                if (m_state == STATE_CONFIRM_ERASE) {
                                    m_state = STATE_OPEN_FINAL_CONFIRM;
                                } else {
                                    m_state = STATE_BEGIN_ERASE;
                                }
                            } else {
                                m_state = STATE_CANCEL_ERASE;
                            }
                        }
                    }
                }
                break;
            }

            case STATE_OPEN_FINAL_CONFIRM:
                DialogMessage::display_boot_confirm_text(MSG_ERASE_ALL_FINAL_CONFIRM);
                m_selected_button = 1;
                update_button_palettes();
                m_state = STATE_FINAL_CONFIRM;
                break;

            case STATE_BEGIN_ERASE:
                G2S_SetBG1Control(
                        GX_BG_SCRSIZE_TEXT_256x256,
                        GX_BG_COLORMODE_16,
                        GX_BG_SCRBASE_0x1000,
                        GX_BG_CHARBASE_0x18000,
                        GX_BG_EXTPLTT_01
                );
                DialogMessage::display_save_status_text(MSG_ERASING_ALL);
                m_erase_effect_timer = BOOT_ERASE_FRAMES;
                m_state = STATE_ERASING;
                break;

            case STATE_ERASING:
                if (m_erase_effect_timer == BOOT_ERASE_FRAMES / 2) {
                    SaveImage::erase_all_save_data();
                }
                if (m_erase_effect_timer != 0) {
                    u8 erase_frames_left;

                    m_erase_effect_timer -= frame_step;
                    erase_frames_left = m_erase_effect_timer;
                    if (erase_frames_left == BOOT_ERASE_FRAMES / 2) {
                        DialogMessage::display_save_status_text(MSG_ERASED_ALL);
                    } else if (erase_frames_left == 0) {
                        g_sub_screen_layers &= ~(DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG1);
                        g_sub_screen_layers |= DISPLAY_LAYER_BG2;
                        m_fade_timer = BOOT_FADE_FRAMES;
                        m_state = STATE_POST_ERASE_WAIT;
                    }
                }
                break;

            case STATE_CANCEL_ERASE:
                g_sub_screen_layers &= ~(DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG1);
                g_sub_screen_layers |= DISPLAY_LAYER_BG2;
                m_fade_timer = BOOT_FADE_FRAMES;
                m_state = STATE_BOOT_WAIT;
                break;
        }
    }
    return 1;
}

void dScBoot_c::update_button_palettes()
{
    int button;
    for (button = 0; button < BOOT_NUM_BUTTONS; button++) {
        u16(*rows)[BOOT_SCR_ROW_ENTRIES];
        int column;
        u16 palette_bits = (button == m_selected_button && m_button_flash_timer == 0) ? BOOT_PLTT_HIGHLIGHT
                                                                                      : BOOT_PLTT_NORMAL;
        rows = (u16(*)[BOOT_SCR_ROW_ENTRIES])(
                (u16*)G2S_GetBG1ScrPtr() + BOOT_BUTTONS_ROW * BOOT_SCR_ROW_ENTRIES
                + button * BOOT_BUTTON_WIDTH_TILES
        );
        for (column = 0; column < BOOT_BUTTON_WIDTH_TILES; column++) {
            rows[0][column] = palette_bits + (rows[0][column] & BOOT_SCR_TILE_MASK);
            rows[1][column] = palette_bits + (rows[1][column] & BOOT_SCR_TILE_MASK);
            rows[2][column] = palette_bits + (rows[2][column] & BOOT_SCR_TILE_MASK);
            rows[3][column] = palette_bits + (rows[3][column] & BOOT_SCR_TILE_MASK);
        }
    }
}

int prepare_camera_for_talk(void* p)
{
    ((dCamera_c*)p)->save_camera_state_before_talk();
    ((dCamera_c*)p)->set_mode(0x19);
    return 1;
}
