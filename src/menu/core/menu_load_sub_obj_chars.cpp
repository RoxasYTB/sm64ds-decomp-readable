#include "nitro/gx/gx_vram_load.h"
#include "menu/core/menu_work.h"
#include "menu/core/settings_screen.h"
#include "menu/core/menu_display.h"
#include "menu/core/menu_file_cache.h"
#include "menu/gfx2d/gfx2d.h"
#include "menu/core/menu.h"

typedef char Ov007WorkDisplayMustBeAt0x74[(int)&((Ov007Work *)0)->display == 0x74 ? 1 : -1];

void menu_load_sub_obj_chars(int idx) {
    Ov007Display *display = g_menu_work->display;
    display->characters[idx]->Load(CHAR_TARGET_SUB_OBJ, 0);
    display->palettes[1]->Load(PALETTE_TARGET_SUB_OBJ, 0, 0);

    int k = g_menu_work->settings->language - MENU_LANGUAGE_FRENCH;
    if (k < 0)
        return;

    int slot = idx + FILE_SLOT_LANGUAGE_OBJ_CHARS + (k << 1);
    Ov007CharRecord *rec = Ov007CharRecord::create_from_file((int)file_cache_get(slot));
    rec->Load(CHAR_TARGET_SUB_OBJ, 0);
    GX_LoadOBJ(rec->tiles, 0, OBJ_CHAR_HALF_BYTES);
    char_record_free(rec);
    file_cache_release(slot);
}
