//cpp

extern "C" void InitialiseVramGlobals(void);
extern "C" int func_02045d10(void);
extern "C" int func_02045cf0(void);
extern void Texture_InitRegions(int, int);
/* Phase 0 resets the global VRAM allocators (InitialiseVramGlobals) before a
 * scene loads its models; phase 1 starts the menu's texture and palette
 * regions where those allocators stopped (func_02045d10, func_02045cf0). */
extern "C" void Menu_InitVramAllocators(int r0) {
    switch (r0) {
    case 0:
        InitialiseVramGlobals();
        break;
    case 1:
        Texture_InitRegions(func_02045d10(), func_02045cf0());
        break;
    }
}
