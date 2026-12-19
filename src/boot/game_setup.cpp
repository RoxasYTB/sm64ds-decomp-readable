#include "base_types.h"
#include "engine/heap/heap_core.h"
#include "nitro/os/os_cpu_mode.h"
#include "nitro/os/os_interrupts.h"
#include "nitro/fx/fx_types.h"
#include "nitro/gx/gx_display.h"
#include "game/scene/scene_base.h"
#include "engine/watchdog/hang_detector.h"
#include "nitro/gx/gx_3d_immediate_light.h"
#include "nitro/hw/io_registers.h"
#include "nitro/mb/mb_api.h"
#include "nitro/pxi/pxi_setup.h"

#define GAME_HEAP_SIZE 0x3b000

static inline int OS_EnableIrq(void) {
    u16 prep = REG_IME;
    REG_IME = 1;
    return prep;
}

extern "C" void OS_InitTick_Veneer(void);
extern "C" u64 Tick_GetMicroseconds(void);
extern "C" {
extern void PxiBootStub(void);
}

extern void ClearSaveBlock(void);
extern void InstallVBlankHandler(void);
extern "C" {
extern void InitTouchPanel(void);
}

extern void TouchBootStub(void);
extern void StartLink(void);
extern void InitSaveCard(int backupType, unsigned char *magic);
extern "C" {
extern void InitFileSystem(void);
}

extern void LoadBuildTimeString(void);
extern void InitDisplayEngines(void);
extern void InitSound(void);
extern "C" {
extern void ResetGlobalTimers(void);
extern void DebugFontBootStub(void);
extern void InitBacklightAndRandom(void);
extern void InstallSceneOverlayHooks(void);
}

char sSaveMagic[12] = "ds mario";
extern char ACTOR_SPAWN_TABLE[];
extern void *gActorInfoTable;
struct S0209ee90 {
    char pad[0x44];
    u32 f44;
};
extern struct S0209ee90 gDebugSettings;

void InitGame(void) {
    int isChild = MB_IsMultiBootChild();
    OS_InitTick_Veneer();
    Tick_GetMicroseconds();
    FX_Init();
    GX_Init();
    PXI_Init();
    PxiBootStub();
    ClearSaveBlock();
    InstallVBlankHandler();
    OS_EnableIrqMask(OS_IE_V_BLANK);
    OS_EnableIrq();
    OS_EnableInterrupts();
    GX_VBlankIntr(1);
    InitTouchPanel();
    TouchBootStub();
    if (!isChild)
        StartLink();
    InitSaveCard(0xd01, (unsigned char *)sSaveMagic);
    if (!isChild)
        InitFileSystem();
    if (isChild)
        OS_DisableIrqMask(OS_IE_CARD_IREQ);
    if (!isChild)
        LoadBuildTimeString();
    Watchdog_ResetBase(&gWatchdog);
    mHeap::Heap_t::InitializeGameHeap(GAME_HEAP_SIZE, 0);
    Watchdog_ResetBase(&gWatchdog);
    InitDisplayEngines();
    if (!isChild)
        InitSound();
    ResetGlobalTimers();
    gActorInfoTable = ACTOR_SPAWN_TABLE;
    DebugFontBootStub();
    dScene_c::PrepareToSpawnBoot();
    InitBacklightAndRandom();
    gDebugSettings.f44 = 0x100;
    G3_LightVector(GX_LIGHTID_0, 0, -FX16_CONST(0.707), -FX16_CONST(0.707));
    G3_LightColor(GX_LIGHTID_0, GX_RGB(31, 31, 31));
    REG_DIF_AMB = GX_RGB(31, 31, 31);
    REG_SPE_EMI = 0;
    InstallSceneOverlayHooks();
}
