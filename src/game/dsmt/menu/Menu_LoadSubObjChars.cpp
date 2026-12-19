#include "nitro/gx/gx_load.h"
#include "Ov007Work.h"
#include "Ov007Settings.h"
#include "Ov007Display.h"
#include "dsmt/file_cache.h"
#include "dsmt/g2d.h"
#include "dsmt/menu.h"

typedef char Ov007Work_display_must_be_at_0x74[(int)&((Ov007Work *)0)->display == 0x74 ? 1 : -1];

void Menu_LoadSubObjChars(int idx) {
    Ov007Display *display = gMenuWork->display;
    display->characters[idx]->Load(CHAR_TARGET_SUB_OBJ, 0);
    display->palettes[1]->Load(PALETTE_TARGET_SUB_OBJ, 0, 0);

    int k = gMenuWork->settings->language - MENU_LANGUAGE_FRENCH;
    if (k < 0)
        return;

    int slot = idx + FILE_SLOT_LANGUAGE_OBJ_CHARS + (k << 1);
    Ov007CharRecord *rec = Ov007CharRecord::CreateFromFile((int)FileCache_Get(slot));
    rec->Load(CHAR_TARGET_SUB_OBJ, 0);
    GX_LoadOBJ(rec->tiles, 0, OBJ_CHAR_HALF_BYTES);
    CharRecord_Free(rec);
    FileCache_Release(slot);
}
