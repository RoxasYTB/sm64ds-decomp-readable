#include "engine/model/model_simple.h"
#include "menu/core/menu.h"
#include "menu/gfx2d/menu_texture_loader.h"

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
