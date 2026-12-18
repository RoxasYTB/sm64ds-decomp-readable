extern char data_0209ee90[];

/* Byte 0x345 of data_0209ee90: LoadDebugFont sets it through SetDebugFontLoaded
   once the font is in BG1; ClearDebugFontLoaded clears it (dScBoot_c, dScTitle_c and
   the minigame scene call it while setting up their screens). No reader of
   the byte is in src/ yet. DebugFontBootStub is empty; InitGame calls it. */
void SetDebugFontLoaded(void) {
    data_0209ee90[0x345] = 1;
}

void ClearDebugFontLoaded(void) {
    data_0209ee90[0x345] = 0;
}

void DebugFontBootStub(void) {}
