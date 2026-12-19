#define DEBUG_FONT_LOADED_OFFSET 0x345

extern char gDebugSettings[];

void SetDebugFontLoaded(void) {
    gDebugSettings[DEBUG_FONT_LOADED_OFFSET] = 1;
}

void ClearDebugFontLoaded(void) {
    gDebugSettings[DEBUG_FONT_LOADED_OFFSET] = 0;
}

void DebugFontBootStub(void) {}
