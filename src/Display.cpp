//cpp
/* Frame-start/display-commit helpers, BG scroll shadows, 3D engine power
 * switches, and the sound-mode byte. mwccarm emits the bodies in reverse,
 * so the high sound-mode and display-bringup functions come first. */
#include "types.h"
#include "OAM.h"
#include "dGraph_c.h"
#include "nitro/gx/gx.h"
#include "nitro/gx/gx_vramcnt.h"
#include "nitro/gx/gx_load.h"
#include "nitro/gx/gx_bgcnt.h"
#include "nitro/gx/g2.h"
#include "nitro/gx/g3x.h"
#include "nitro/gx/g3imm_cmd.h"
#include "nitro/hw/registers.h"
#include "nitro/hw/mmap_global.h"
#include "nitro/mi/memory.h"

#define DISPCNT_BG0_3D 8 /* REG_DISPCNT bit 3: BG0 shows the 3D engine */
#define OAM_HIDDEN_ENTRY 0xc0 /* the fill word: attr0 0x00c0, entries hidden */

extern "C" void Sound_SetOutputEffect(int mode);
extern "C" void DisplayPowerOnStub(void);
extern "C" void FrameStartHookStub(void);
extern "C" void DisplayInitHookStub(void);
extern void ResetMatrixStacks(void);
extern void Initialise3dGraphicsAndView(void);
extern void AdvanceTransitionFader(void);
extern void AdvanceActiveSceneFader(void);
extern void AdvanceSoftResetFader(void);
extern "C" int Are3dEnginesPowered(void);

class dFdBrightness_c;

/* 3D engines are powered at boot. The three zero bytes after this are
   ALIGNALL(4) before the next .data input. */
u8 g3dEnginesPowered = 1;

u8 gSubScreenLayers;
u8 gSubScreenWindows;
u8 gMainScreenLayers;
u8 gMainScreenWindows;
u8 g3dSwapPending;
short gBg0HOffset;
short gBg0VOffset;
short gSubBg2VOffset;
short gSubBg3HOffset;
short gBg2VOffset;
short gSubBg2HOffset;
short gSubBg1VOffset;
short gSubBg1HOffset;
short gSubBg3VOffset;
short gBg3HOffset;
short gBg3VOffset;
short gSubBg0HOffset;
short gSubBg0VOffset;
short gBg2HOffset;
short gBg1VOffset;
short gBg1HOffset;
dGraph_c::callback_c *gGraphCallback;
dFdBrightness_c *gActiveSceneFader;
dFdBrightness_c *gTransitionFader;
union SoundModeStorage {
    u8 byte;
    u32 word;
};
union SoundModeStorage gSoundMode;

extern "C" int GetSoundMode(void) {
    return gSoundMode.byte;
}

extern "C" void SetSoundMode(int mode) {
    gSoundMode.byte = mode;
    switch (mode) {
    case 0:
        Sound_SetOutputEffect(1);
        break;
    case 1:
        Sound_SetOutputEffect(2); // effect 2 for sound mode 1
        break;
    default:
        Sound_SetOutputEffect(0);
        break;
    }
}

void InitDisplayEngines(void) {
    volatile int b;
    volatile int a;
    volatile int c;
    DisplayPowerOnStub();
    GX_SetPower(GX_POWER_ALL);
    GX_VBlankIntr(1);
    GX_SetBankForLCDC(GX_VRAM_LCDC_ALL);
    a = 0;
    MI_CpuFillFast((void *)HW_LCDC_VRAM, a, HW_LCDC_VRAM_SIZE);
    GX_DisableBankForLCDC();
    b = OAM_HIDDEN_ENTRY;
    MI_CpuFillFast((void *)HW_OAM, b, HW_OAM_SIZE);
    c = 0;
    MI_CpuFillFast((void *)HW_PLTT, c, HW_PLTT_SIZE);
    gGraphCallback = 0;
    gActiveSceneFader = 0;
    gTransitionFader = 0;
    Initialise3dGraphicsAndView();
    DisplayInitHookStub();
}

void RunGraphCallback1(void) {
    dGraph_c::callback_c *callback = gGraphCallback;
    if (!callback)
        return;
    callback->GraphCallback1();
}

void BeginFrame(void) {
    dGraph_c::callback_c *callback = gGraphCallback;
    if (callback != 0) {
        if (callback->GraphCallback0() == 0) {
            AdvanceSoftResetFader();
            AdvanceActiveSceneFader();
            return;
        }
    }
    OAM::Reset();
    if (Are3dEnginesPowered() != 0) {
        ResetMatrixStacks();
    }
    FrameStartHookStub();
    AdvanceSoftResetFader();
    AdvanceActiveSceneFader();
    AdvanceTransitionFader();
}

void CommitDisplayState(void) {
    dGraph_c::callback_c *callback = gGraphCallback;
    if (callback != 0) {
        if (callback->GraphCallback2() == 0)
            return;
    }
    OAM::Flush();
    OAM::Load();
    GX_SetVisiblePlane(gMainScreenLayers);
    GXS_SetVisiblePlane(gSubScreenLayers);
    if (!(REG_DISPCNT & DISPCNT_BG0_3D)) {
        G2_SetBG0Offset(gBg0HOffset, gBg0VOffset);
    } else {
        G3X_SetHOffset(gBg0HOffset);
    }
    G2_SetBG1Offset(gBg1HOffset, gBg1VOffset);
    G2_SetBG2Offset(gBg2HOffset, gBg2VOffset);
    G2_SetBG3Offset(gBg3HOffset, gBg3VOffset);
    REG_DISPCNT_SUB;
    G2S_SetBG0Offset(gSubBg0HOffset, gSubBg0VOffset);
    G2S_SetBG1Offset(gSubBg1HOffset, gSubBg1VOffset);
    G2S_SetBG2Offset(gSubBg2HOffset, gSubBg2VOffset);
    G2S_SetBG3Offset(gSubBg3HOffset, gSubBg3VOffset);
}

extern "C" void RunGraphCallback3(void) {
    dGraph_c::callback_c *o = gGraphCallback;
    if (o)
        o->GraphCallback3();
    g3dSwapPending = 0;
}

extern "C" void SwapBuffers3d(void) {
    if (Are3dEnginesPowered() == 0)
        return;
    G3_SwapBuffers(GX_SORTMODE_MANUAL, GX_BUFFERMODE_W);
    g3dSwapPending = 1;
}

extern "C" void Enable3dEngines(void) {
    SwapBuffers3d();
    REG_POWCNT1 |= 8;
    REG_POWCNT1 |= 4;
    g3dEnginesPowered = 1;
}

extern "C" void Disable3dEngines(void) {
    SwapBuffers3d();
    REG_POWCNT1 &= ~8;
    REG_POWCNT1 &= ~4;
    g3dEnginesPowered = 0;
}

extern "C" int Are3dEnginesPowered(void) {
    return g3dEnginesPowered;
}

extern "C" void SetBg0Offset(int a, int b) {
    gBg0HOffset = a;
    gBg0VOffset = b;
}

extern "C" void SetBg1Offset(int a, int b) {
    gBg1HOffset = a;
    gBg1VOffset = b;
}

extern "C" void SetBg2Offset(int a, int b) {
    gBg2HOffset = a;
    gBg2VOffset = b;
}

extern "C" void SetBg3Offset(int a, int b) {
    gBg3HOffset = a;
    gBg3VOffset = b;
}

extern "C" void SetSubBg0Offset(int a, int b) {
    gSubBg0HOffset = a;
    gSubBg0VOffset = b;
}

extern "C" void SetSubBg1Offset(int a, int b) {
    gSubBg1HOffset = a;
    gSubBg1VOffset = b;
}

extern "C" void SetSubBg2Offset(int a, int b) {
    gSubBg2HOffset = a;
    gSubBg2VOffset = b;
}

extern "C" void SetSubBg3Offset(int a, int b) {
    gSubBg3HOffset = a;
    gSubBg3VOffset = b;
}
