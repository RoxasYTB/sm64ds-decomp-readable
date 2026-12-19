#include "dExtSimpleModel_c.h"
#include "dsmt/menu.h"
#include "dsmt/texture.h"

void Menu_InitVramAllocators(int phase) {
    switch (phase) {
    case 0:
        InitialiseVramGlobals();
        break;
    case 1:
        Texture_InitRegions(Vram_GetTex4x4TexelDataStart(), Vram_GetPaletteStart());
        break;
    }
}
