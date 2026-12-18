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

/* NitroSDK's inline IME helper (os/common/interrupt.h); returns the previous
 * master enable. */
static inline int OS_EnableIrq(void) {
    u16 prep = REG_IME;
    REG_IME = 1;
    return prep;
}

extern "C" void func_020427f8(void);
extern "C" u64 func_02042784(void);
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
extern void func_02042f68(int backupType, unsigned char *magic);
extern "C" {

extern void InitFileSystem(void);
}

extern void func_0203ad84(void);
extern void InitDisplayEngines(void);
extern void func_020134c8(void);
extern "C" {

extern void ResetGlobalTimers(void);
extern void DebugFontBootStub(void);
extern void InitBacklightAndRandom(void);
extern void InstallSceneOverlayHooks(void);
}

char sSaveMagic[12] = "ds mario";
/* save magic, zero padded */
extern char ACTOR_SPAWN_TABLE[];
extern void *data_020a4bb8;
struct S0209ee90 {
    char pad[0x44];
    u32 f44;
};
extern struct S0209ee90 data_0209ee90;

/* The game's start-up, run once from main before the frame loop
   (RunMainLoop). On a download-play child (MB_IsMultiBootChild) it
   leaves out StartLink (which reads the owner's language and starts the
   link through func_0203db64), the file system (InitFileSystem) and
   func_020134c8; the boot job RunBootJob runs those three later for a
   child. The /BUILDTIME read (func_0203ad84) is the one step a child never
   makes, and it masks the card IREQ interrupt (bit 20). Every console
   calls the save setup (func_02042f68) and sets up the game heap, the
   display (InitDisplayEngines), the actor spawn table and the boot scene. */
void InitGame(void) {
    int isChild = MB_IsMultiBootChild();
    func_020427f8();
    func_02042784();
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
    func_02042f68(0xd01, (unsigned char *)sSaveMagic); /* 0xd01: a 64-Kbit EEPROM */
    if (!isChild)
        InitFileSystem();
    if (isChild)
        OS_DisableIrqMask(OS_IE_CARD_IREQ);
    if (!isChild)
        func_0203ad84();
    Watchdog_ResetBase(&gWatchdog);
    mHeap::Heap_t::InitializeGameHeap(0x3b000, 0);
    Watchdog_ResetBase(&gWatchdog);
    InitDisplayEngines();
    if (!isChild)
        func_020134c8();
    ResetGlobalTimers();
    data_020a4bb8 = ACTOR_SPAWN_TABLE;
    DebugFontBootStub();
    dScene_c::PrepareToSpawnBoot();
    InitBacklightAndRandom();
    data_0209ee90.f44 = 0x100;
    G3_LightVector(GX_LIGHTID_0, 0, -0xb50, -0xb50); /* (0, -1/sqrt2, -1/sqrt2) */
    G3_LightColor(GX_LIGHTID_0, GX_RGB(31, 31, 31));
    REG_DIF_AMB = GX_RGB(31, 31, 31);
    REG_SPE_EMI = 0;
    InstallSceneOverlayHooks();
}
