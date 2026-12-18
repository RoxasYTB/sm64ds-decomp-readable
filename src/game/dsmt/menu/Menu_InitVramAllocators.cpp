//cpp

extern "C" void InitialiseVramGlobals(void);
extern "C" int Vram_GetTex4x4TexelDataStart(void);
extern "C" int Vram_GetPaletteStart(void);
extern void Texture_InitRegions(int, int);
/* Phase 0 resets the global VRAM allocators (InitialiseVramGlobals) before a
 * scene loads its models; phase 1 starts the menu's texture and palette
 * regions where those allocators stopped. */
extern "C" void Menu_InitVramAllocators(int phase) {
    switch (phase) {
    case 0:
        InitialiseVramGlobals();
        break;
    case 1:
        Texture_InitRegions(Vram_GetTex4x4TexelDataStart(), Vram_GetPaletteStart());
        break;
    }
}
