//cpp
#include "nitro/gx/gx_load.h"
#include "Ov007Work.h"
#include "Ov007Settings.h"
#include "Ov007Display.h"

extern void CharRecord_Load(Ov007CharRecord *rec, int target, unsigned int offset);
extern void Palette_Load(Ov007Palette *pal, int target, unsigned int row, int skip);
extern "C" void *FileCache_Get(int idx);
extern "C" Ov007CharRecord *CharRecord_CreateFromFile(int charFile);
extern "C" void CharRecord_Free(void *block);
extern "C" void FileCache_Release(int idx);

typedef char Ov007Work_display_must_be_at_0x74[(int)&((Ov007Work *)0)->display == 0x74 ? 1 : -1];

/* Loads character record idx into the sub engine's OBJ characters and
 * palette 1 into its OBJ palette. For language 2 and up it also builds a
 * character record from file slot idx + 0x17 + 2 * (language - 2)
 * (FileCache_Get), loads it to the sub OBJ as well, copies its first
 * 0x2000 bytes to the main OBJ characters, then frees the record and
 * releases the slot. */
void Menu_LoadSubObjChars(int idx) {
    Ov007Display *display = gMenuWork->display;
    CharRecord_Load(display->characters[idx], CHAR_TARGET_SUB_OBJ, 0);
    Palette_Load(display->palettes[1], PALETTE_TARGET_SUB_OBJ, 0, 0);

    int k = gMenuWork->settings->language - MENU_LANGUAGE_FRENCH;
    if (k < 0)
        return;

    int slot = idx + FILE_SLOT_LANGUAGE_OBJ_CHARS + (k << 1);
    Ov007CharRecord *rec = CharRecord_CreateFromFile((int)FileCache_Get(slot));
    CharRecord_Load(rec, CHAR_TARGET_SUB_OBJ, 0);
    GX_LoadOBJ(rec->tiles, 0, OBJ_CHAR_HALF_BYTES);
    CharRecord_Free(rec);
    FileCache_Release(slot);
}
