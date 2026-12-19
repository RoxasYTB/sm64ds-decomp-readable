#define DEBUG_FONT_LOADED_OFFSET 0x345 /* the byte of gDebugSettings holding the flag */

extern char gDebugSettings[];

/* Byte 0x345 of gDebugSettings: LoadDebugFont sets it through SetDebugFontLoaded
   once the font is in BG1; ClearDebugFontLoaded clears it (dScBoot_c, dScTitle_c and
   the minigame scene call it while setting up their screens). No reader of
   the byte is in src/ yet. DebugFontBootStub is empty; InitGame calls it. */
void SetDebugFontLoaded(void) {
    gDebugSettings[DEBUG_FONT_LOADED_OFFSET] = 1;
}

void ClearDebugFontLoaded(void) {
    gDebugSettings[DEBUG_FONT_LOADED_OFFSET] = 0;
}

void DebugFontBootStub(void) {}
