#include "types.h"
#include "nitro/gx/g2.h"
#include "Ov007Work.h"
#include "Ov007Display.h"
#include "Ov007Settings.h"
#include "Ov007Touch.h"
#include "nitro/cp/context.h"
#include "nitro/hw/registers.h"
#include "nitro/gx/gx.h"
#include "Ov007MenuMem.h"

#define MENU_BOOT_STROKE0_MASK  0x06
#define MENU_BOOT_STROKE0_SHIFT 1
#define MENU_BOOT_STROKE1_MASK  0x18
#define MENU_BOOT_STROKE1_SHIFT 3

#define MENU_BLEND_ALL_PLANES 0x3f
#define MENU_BLEND_FULL       16

int sFrameReady;

void InitialiseRenderState(void);
extern void Menu_UpdateScreens(void);
extern void Cursor_Update(TPData *sample);
extern void Cursor_Destroy(void);
extern void Cursor_Create(void);
extern void FileCache_ReleaseAll(void);
extern void FileCache_Init(int a, int b);
extern "C" void Menu_ResetVisit(void);
extern "C" void Work_Destroy(void);
extern "C" void Work_Create(void);
extern void Menu_Init3DEngine(void);
extern "C" void Display_Upload(void);
extern void MenuEffect_Destroy(void);
extern void MenuEffect_Create(void);
extern void MessageWindow_Destroy(void);
extern void MessageWindow_Create(int a0, int a1, int a2);
extern void Display_DrawOam(Ov007Display *d);
extern void Menu_Draw3D(void);
extern void MenuGfx_StartCapture(void);
extern void MenuGfx_InitSubEngine(void);
extern void MenuGfx_InitMainEngine(void);
extern void MenuGfx_SetBgMode(int mode);
extern void MenuGfx_ResetVram(void);
extern int *MenuSound_UpdateLoops(void);
extern void MenuSound_Destroy(void);
extern void MenuSound_Create(void);
extern void ParticleSprites_Destroy(void);
extern void ParticleSprites_Create(void);
extern void ScreenFade_Update(void);
extern void ScreenFade_Destroy(void);
extern void ScreenFade_Create(void);
extern "C" void Touch_Update(Ov007Touch *touch, TPData *sample);
extern "C" void Pad_Update(struct Ov007Pad *pad, void *src);
extern void Menu_StampDataMagic(void);

int Ov007MenuHooks::StartMenu(Ov007BootArgs *bootArgs) {
    int flags;

    sFrameReady = 0;
    Menu_Init3DEngine();
    MenuMem_SetAllocHook(this->alloc);
    MenuMem_SetFreeHook(this->free);
    MenuMem_SetMaxAllocSizeHook(this->query);
    Menu_StampDataMagic();
    FileCache_Init(this->fileLoad, this->fileRelease);
    MenuGfx_ResetVram();
    MenuGfx_InitMainEngine();
    MenuGfx_InitSubEngine();
    MenuGfx_SetBgMode(MENU_BGMODE_TITLE);
    InitialiseRenderState();
    G2_SetBlendBrightness(MENU_BLEND_ALL_PLANES, -MENU_BLEND_FULL);
    G2S_SetBlendBrightness(MENU_BLEND_ALL_PLANES, -MENU_BLEND_FULL);
    GX_SetVisiblePlane(0);
    GXS_SetVisiblePlane(0);
    GX_SetDispSelect(GX_DISP_SELECT_SUB_MAIN);
    Work_Create();
    gMenuWork->settings->bootArgs = bootArgs;
    gMenuWork->callback = this->callback;
    Cursor_Create();
    MenuSound_Create();
    MessageWindow_Create((int)gMenuWork->cameras[1], (int)gMenuWork->textures[MENU_TEXTURE_COUNT - 1],
                        gMenuWork->settings->language);
    MenuEffect_Create();
    ScreenFade_Create();
    ParticleSprites_Create();
    Menu_ResetVisit();
    flags = bootArgs->bootFlags;
    gMenuWork->nextFigureIndex = flags & 1;
    gMenuWork->strokeStage[0] = (flags & MENU_BOOT_STROKE0_MASK) >> MENU_BOOT_STROKE0_SHIFT;
    gMenuWork->strokeStage[1] = (flags & MENU_BOOT_STROKE1_MASK) >> MENU_BOOT_STROKE1_SHIFT;
    sFrameReady = 1;
    return 1;
}

int Menu_Update(u16 x, u16 y, u16 touch, u16 validity, int keys) {
    TPData sample;
    int choice = 0;

    sFrameReady = 0;
    Pad_Update(gMenuWork->pad, &keys);
    sample.x = x;
    sample.y = y;
    sample.touch = touch;
    sample.validity = validity;
    Cursor_Update(&sample);
    Touch_Update(gMenuWork->touch, &sample);
    MenuSound_UpdateLoops();
    Menu_UpdateScreens();
    if (gMenuWork->choiceReady != 0 || gMenuWork->pendingChoice == 1)
        choice = gMenuWork->pendingChoice;
    return choice;
}

extern "C" int Menu_Draw(void) {
    Menu_Draw3D();
    Display_DrawOam(gMenuWork->display);
    gMenuWork->frameCount++;
    sFrameReady = 1;
    return 1;
}

int Menu_Shutdown(void) {
    Ov007Work *work = gMenuWork;
    int flags = work->nextFigureIndex;
    unsigned int strokeBits = (work->strokeStage[0] << MENU_BOOT_STROKE0_SHIFT) | (work->strokeStage[1] << MENU_BOOT_STROKE1_SHIFT);

    sFrameReady = 0;
    flags |= strokeBits;
    if (work->pendingChoice != MENU_CHOICE_UNUSED_A && work->pendingChoice != MENU_CHOICE_UNUSED_B && work->choiceReady != 0) {
        G2_SetBlendBrightness(MENU_BLEND_ALL_PLANES, MENU_BLEND_FULL);
        G2S_SetBlendBrightness(MENU_BLEND_ALL_PLANES, MENU_BLEND_FULL);
        GX_SetVisiblePlane(0);
        GXS_SetVisiblePlane(0);
    } else {
        G2_SetBlendBrightness(GX_BLEND_PLANEMASK_BD, -MENU_BLEND_FULL);
        G2S_SetBlendBrightness(GX_BLEND_PLANEMASK_BD, -MENU_BLEND_FULL);
    }
    Work_Destroy();
    Cursor_Destroy();
    MenuEffect_Destroy();
    MenuSound_Destroy();
    MessageWindow_Destroy();
    ScreenFade_Destroy();
    ParticleSprites_Destroy();
    FileCache_ReleaseAll();
    return flags;
}

int Menu_UpdateDisplay(void) {
    CPContext cpContext;
    if (sFrameReady != 0) {
        CP_SaveContext(&cpContext);
        ScreenFade_Update();
        if (gMenuWork->pendingCapture != 0) {
            MenuGfx_StartCapture();
            gMenuWork->pendingCapture = 0;
        }
        if (gMenuWork->pendingBgMode != 0) {
            MenuGfx_SetBgMode(gMenuWork->pendingBgMode);
            gMenuWork->pendingBgMode = 0;
        }
        Display_Upload();
        CPi_RestoreContext(&cpContext);
    }
    return 1;
}
