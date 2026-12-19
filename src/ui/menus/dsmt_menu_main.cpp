//cpp
/* dsmt_menu_main -- ov007 unit: 5 functions, .text only.
 *
 * The title menu's entry points. ov007 is the title and file-select menu
 * program that dScDSMT_c hosts; outside dScDSMT_c it has no ROM RTTI or
 * vtable, so no class name is claimed; the file is named after
 * its module.
 *
 * What the code does. These are the five functions dScDSMT_c calls into the
 * menu through. StartMenu brings the menu up: it installs the
 * caller's memory and file hooks, builds every module and seeds the work
 * block from the caller's boot flags. Menu_Update runs one frame of
 * input and menu logic and returns the choice once one is made;
 * Menu_Draw runs the frame's drawing; Menu_UpdateDisplay runs the
 * frame's display work (the screen fade, a queued display capture or
 * background mode) under a saved divider and square-root context; Menu_Shutdown fades
 * out, tears every module down and returns the flags to hand back.
 * sFrameReady is cleared as the bring-up, the frame's logic and the
 * teardown start, and set once the bring-up or the frame's drawing is done;
 * Menu_UpdateDisplay does nothing until it is set.
 *
 * Edges: the bss word is referenced by these five functions and
 * nothing else in the overlay, and the range is the one build/tu_map.json
 * cuts between its unattributed ov007 units (LayerSlot_Update up to
 * Menu_UpdateDisplay, and Display_Upload up to ~dScDSMT_c). The previous function, Work_CreateDisplay, is one
 * of the init dispatcher's builders; the next, Display_Upload, is the
 * display hook Menu_UpdateDisplay calls.
 *
 * Emission order: mwccarm 2004/b56 emits one .text section per function in
 * the reverse of source order, so the highest-address function is written
 * first here and the functions come out in ROM order.
 *
 * The five entry points' names (StartMenu, Menu_*) are coined from their
 * bodies; dScDSMT_c calls them. The callee names (Work_Create, MenuGfx_*, MenuSound_*, ScreenFade_*,
 * Display_*, Pad_Update) are coined from their bodies; ov007 records no
 * names.
 */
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

/* Ov007BootArgs::bootFlags: bit 0 is the figure, bits 1-2 and 3-4 the two stroke stages. */
#define MENU_BOOT_STROKE0_MASK  0x06
#define MENU_BOOT_STROKE0_SHIFT 1
#define MENU_BOOT_STROKE1_MASK  0x18
#define MENU_BOOT_STROKE1_SHIFT 3

/* G2_SetBlendBrightness: all five planes plus backdrop, and the full brightness step. */
#define MENU_BLEND_ALL_PLANES 0x3f
#define MENU_BLEND_FULL       16

/* set once the bring-up or a frame's drawing is done; cleared as the
 * bring-up, the frame's logic and the teardown start */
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

/* Brings the menu up: installs the caller's hooks, builds every module, seeds the work block from the boot flags. */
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

/* One frame of input and menu logic; returns the choice once one is made, else 0. */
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

/* The frame's drawing: the menu's 3D and OAM; then the frame counts as ready. */
extern "C" int Menu_Draw(void) {
    Menu_Draw3D();
    Display_DrawOam(gMenuWork->display);
    gMenuWork->frameCount++;
    sFrameReady = 1;
    return 1;
}

/* Sets the closing brightness, tears every module down and returns the boot flags (figure, stroke stages) to hand back. */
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

/* The frame's display work once it is ready: screen fade, queued capture or BG mode, upload. */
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
