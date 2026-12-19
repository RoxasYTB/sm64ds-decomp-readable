//cpp
#include "Ov007Work.h"
#include "Ov007Settings.h"
#include "Ov007Display.h"
#include "nitro/gx/gx_bgcnt.h"
#include "nitro/gx/gx_load.h"
#include "file_cache_ids.h"

#define SCREEN_SET_FONT_SHEET FILE_CACHE_D_2D_MARIO_3DFONT_PAL_NCG_BIN
#define SCREEN_SET_BG_PLTT FILE_CACHE_D_2D_TOUCH_SELECT_4BIT_NCL_BIN
#define SCREEN_SET_OBJ_CHAR FILE_CACHE_D_2D_BTM_ICON_NCG_BIN
#define SCREEN_SET_OBJ_PLTT FILE_CACHE_D_2D_BTM_ICON_NCL_BIN
#define SCREEN_SET_OBJ_HALF_SIZE OBJ_CHAR_HALF_BYTES
#define SCREEN_SET_BG3_CHAR_SIZE 0x4000 /* 16 KiB */
#define SCREEN_SET_BG_PLTT_SIZE 0x200 /* 256 colours */
#define SCREEN_SET_OBJ_PLTT_ROW 6 /* row 6 of the file's 16-colour rows */
#define SCREEN_SET_OBJ_PLTT_DST 0x1e0 /* OBJ palette 15 */
#define SCREEN_SET_PLTT_ROW_SIZE 0x20 /* 16 colours */
#define SCREEN_SET_PLTT_ROW_COLORS 16

extern "C" void *FileCache_Get(int n);
extern void MenuText_Init(void *unused, void *sheet, int baseTile, void *plane0, void *plane1,
                          int plane2, void *bank);
extern void Palette_Load(Ov007Palette *pal, int target, unsigned int row, int skip);
extern "C" void FileCache_Release(int r0);
extern void Menu_LoadSubObjChars(int idx);
extern void CharRecord_Load(Ov007CharRecord *rec, int target, unsigned int offset);
extern void MenuText_LoadFontPalette(void);

/* Loads screen set `idx`'s graphics: the message planes over the main and
 * sub BG1 (set 3 adds main BG3), its characters and palettes, and for set
 * 1 the OBJ sheet (files 0x2c/0x2d), the language's BG3 characters (file
 * 0x25 + language) and the BG palette (file 0x2b). */
extern "C" void Menu_LoadScreenSet(int idx) {
    Ov007Display *display;
    Ov007Work *work = gMenuWork;
    display = work->display;

    switch (idx) {
    case 0:
        return;
    case MENU_SET_TITLE: {
        void *sheet = FileCache_Get(SCREEN_SET_FONT_SHEET);
        void *mainBg1 = G2_GetBG1CharPtr();
        void *subBg1 = G2S_GetBG1CharPtr();
        void *messages = work->settings->bootArgs->messages;
        int langFile;
        MenuText_Init(0, sheet, 0, mainBg1, subBg1, 0, messages);

        GX_LoadOBJ(display->characters[1]->tiles, 0, SCREEN_SET_OBJ_HALF_SIZE);
        Palette_Load(display->palettes[1], 0, 0, 0);
        GX_LoadOBJ(FileCache_Get(SCREEN_SET_OBJ_CHAR), SCREEN_SET_OBJ_HALF_SIZE, SCREEN_SET_OBJ_HALF_SIZE);
        /* file 0x2d is 16-colour rows; its row 6 becomes OBJ palette 15 */
        GX_LoadOBJPltt(((const u16(*)[SCREEN_SET_PLTT_ROW_COLORS])FileCache_Get(SCREEN_SET_OBJ_PLTT))[SCREEN_SET_OBJ_PLTT_ROW], SCREEN_SET_OBJ_PLTT_DST, SCREEN_SET_PLTT_ROW_SIZE);
        FileCache_Release(SCREEN_SET_OBJ_CHAR);
        FileCache_Release(SCREEN_SET_OBJ_PLTT);

        langFile = gMenuWork->settings->language + SCREEN_SET_FONT_SHEET;
        GX_LoadBG3Char(FileCache_Get(langFile), 0, SCREEN_SET_BG3_CHAR_SIZE);
        GX_LoadBGPltt(FileCache_Get(SCREEN_SET_BG_PLTT), 0, SCREEN_SET_BG_PLTT_SIZE);
        FileCache_Release(langFile);
        FileCache_Release(SCREEN_SET_BG_PLTT);

        Menu_LoadSubObjChars(MENU_OBJ_CHARS_TITLE);
        CharRecord_Load(display->characters[0], CHAR_TARGET_SUB_BG2, 0);
        Palette_Load(display->palettes[0], PALETTE_TARGET_SUB_BG, 0, 0);
        MenuText_LoadFontPalette();
    } break;
    case MENU_SET_FILE_SELECT: {
        void *sheet = FileCache_Get(SCREEN_SET_FONT_SHEET);
        void *mainBg1 = G2_GetBG1CharPtr();
        void *subBg1 = G2S_GetBG1CharPtr();
        int mainBg3 = (int)G2_GetBG3CharPtr();
        void *messages = work->settings->bootArgs->messages;
        MenuText_Init(0, sheet, 0, mainBg1, subBg1, mainBg3, messages);

        Menu_LoadSubObjChars(MENU_OBJ_CHARS_FILE_SELECT);
        CharRecord_Load(display->characters[3], CHAR_TARGET_SUB_BG3, 0);
        Palette_Load(display->palettes[2], PALETTE_TARGET_SUB_BG, 0, 0);
        MenuText_LoadFontPalette();
    } break;
    case MENU_SET_PICKER:
        break;
    }
}
