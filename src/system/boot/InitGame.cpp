//cpp
#include "types.h"
#include "Heap.h"
#include "nitro/os/system.h"
#include "nitro/os/interrupt.h"
#include "nitro/fx/fx.h"
#include "nitro/gx/gx.h"
#include "dScene_c.h"
#include "private/watchdog_alarm.h"
#include "nitro/gx/g3imm_light.h"
#include "nitro/hw/registers.h"
#include "nitro/mb/mb.h"
#include "nitro/pxi/init.h"

#define GAME_HEAP_SIZE 0x3b000 /* the size passed to InitializeGameHeap */

/* NitroSDK's inline IME helper (os/common/interrupt.h); returns the previous
 * master enable. */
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
/* save magic, zero padded */
extern char ACTOR_SPAWN_TABLE[];
extern void *gActorInfoTable;
struct S0209ee90 {
    char pad[0x44];
    u32 f44;
};
extern struct S0209ee90 gDebugSettings;

/* The game's start-up, run once from main before the frame loop
   (RunMainLoop). On a download-play child (MB_IsMultiBootChild) it
   leaves out StartLink (which reads the owner's language and starts the
   link through Link_Init), the file system (InitFileSystem) and
   InitSound; the boot job RunBootJob runs those three later for a
   child. The /BUILDTIME read (LoadBuildTimeString) is the one step a child never
   makes, and it masks the card IREQ interrupt (bit 20). Every console
   calls the save setup (InitSaveCard) and sets up the game heap, the
   display (InitDisplayEngines), the actor spawn table and the boot scene. */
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
    InitSaveCard(0xd01, (unsigned char *)sSaveMagic); /* 0xd01: a 64-Kbit EEPROM */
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
    gDebugSettings.f44 = 0x100; // 0x100 is the initial value of this debug setting word
    G3_LightVector(GX_LIGHTID_0, 0, -FX16_CONST(0.707), -FX16_CONST(0.707)); /* (0, -1/sqrt2, -1/sqrt2) */
    G3_LightColor(GX_LIGHTID_0, GX_RGB(31, 31, 31));
    REG_DIF_AMB = GX_RGB(31, 31, 31);
    REG_SPE_EMI = 0;
    InstallSceneOverlayHooks();
}
