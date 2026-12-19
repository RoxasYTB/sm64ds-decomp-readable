#include "menu/core/menu_work.h"
#include "menu/core/settings_screen.h"
#include "menu/core/menu_display.h"
#include "nitro/gx/gx_background_control.h"
#include "nitro/gx/gx_vram_load.h"
#include "menu/core/menu_file_ids.h"
#include "menu/core/menu_file_cache.h"
#include "menu/gfx2d/gfx2d.h"
#include "menu/core/menu.h"
#include "menu/core/menu_message_window.h"

#define SCREEN_SET_FONT_SHEET FILE_CACHE_D_2D_MARIO_3DFONT_PAL_NCG_BIN
#define SCREEN_SET_BG_PLTT FILE_CACHE_D_2D_TOUCH_SELECT_4BIT_NCL_BIN
#define SCREEN_SET_OBJ_CHAR FILE_CACHE_D_2D_BTM_ICON_NCG_BIN
#define SCREEN_SET_OBJ_PLTT FILE_CACHE_D_2D_BTM_ICON_NCL_BIN
#define SCREEN_SET_OBJ_HALF_SIZE OBJ_CHAR_HALF_BYTES
#define SCREEN_SET_BG3_CHAR_SIZE 0x4000
#define SCREEN_SET_BG_PLTT_SIZE 0x200
#define SCREEN_SET_OBJ_PLTT_ROW 6
#define SCREEN_SET_OBJ_PLTT_DST 0x1e0
#define SCREEN_SET_PLTT_ROW_SIZE 0x20
#define SCREEN_SET_PLTT_ROW_COLORS 16

void menu_load_screen_set(int idx)
{
    Ov007Display* display;
    Ov007Work* work = g_menu_work;
    display = work->display;

    switch (idx) {
        case 0:
            return;
        case MENU_SET_TITLE: {
            void* sheet = file_cache_get(SCREEN_SET_FONT_SHEET);
            void* main_bg1 = G2_GetBG1CharPtr();
            void* sub_bg1 = G2S_GetBG1CharPtr();
            void* messages = work->settings->boot_args->messages;
            int lang_file;
            menu_text_init(0, sheet, 0, main_bg1, sub_bg1, 0, messages);

            GX_LoadOBJ(display->characters[1]->tiles, 0, SCREEN_SET_OBJ_HALF_SIZE);
            display->palettes[1]->load(0, 0, 0);
            GX_LoadOBJ(
                    file_cache_get(SCREEN_SET_OBJ_CHAR), SCREEN_SET_OBJ_HALF_SIZE, SCREEN_SET_OBJ_HALF_SIZE
            );
            GX_LoadOBJPltt(
                    ((const u16(*)[SCREEN_SET_PLTT_ROW_COLORS])file_cache_get(SCREEN_SET_OBJ_PLTT)
                    )[SCREEN_SET_OBJ_PLTT_ROW],
                    SCREEN_SET_OBJ_PLTT_DST,
                    SCREEN_SET_PLTT_ROW_SIZE
            );
            file_cache_release(SCREEN_SET_OBJ_CHAR);
            file_cache_release(SCREEN_SET_OBJ_PLTT);

            lang_file = g_menu_work->settings->language + SCREEN_SET_FONT_SHEET;
            GX_LoadBG3Char(file_cache_get(lang_file), 0, SCREEN_SET_BG3_CHAR_SIZE);
            GX_LoadBGPltt(file_cache_get(SCREEN_SET_BG_PLTT), 0, SCREEN_SET_BG_PLTT_SIZE);
            file_cache_release(lang_file);
            file_cache_release(SCREEN_SET_BG_PLTT);

            menu_load_sub_obj_chars(MENU_OBJ_CHARS_TITLE);
            display->characters[0]->load(CHAR_TARGET_SUB_BG2, 0);
            display->palettes[0]->load(PALETTE_TARGET_SUB_BG, 0, 0);
            menu_text_load_font_palette();
        } break;
        case MENU_SET_FILE_SELECT: {
            void* sheet = file_cache_get(SCREEN_SET_FONT_SHEET);
            void* main_bg1 = G2_GetBG1CharPtr();
            void* sub_bg1 = G2S_GetBG1CharPtr();
            int main_bg3 = (int)G2_GetBG3CharPtr();
            void* messages = work->settings->boot_args->messages;
            menu_text_init(0, sheet, 0, main_bg1, sub_bg1, main_bg3, messages);

            menu_load_sub_obj_chars(MENU_OBJ_CHARS_FILE_SELECT);
            display->characters[3]->load(CHAR_TARGET_SUB_BG3, 0);
            display->palettes[2]->load(PALETTE_TARGET_SUB_BG, 0, 0);
            menu_text_load_font_palette();
        } break;
        case MENU_SET_PICKER:
            break;
    }
}
