#include "engine/debug/debug_output.h"

void SetDebugFontLoaded(void) {
    gDebugSettings[DEBUG_FONT_LOADED_OFFSET] = 1;
}

void ClearDebugFontLoaded(void) {
    gDebugSettings[DEBUG_FONT_LOADED_OFFSET] = 0;
}

void DebugFontBootStub(void) {}
