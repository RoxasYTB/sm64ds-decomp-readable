//cpp
#include "types.h"
#include "Heap.h"
#include "Memory.h"
#include "PlayerInput.h"
#include "nitro/gx/g2.h"
#include "nitro/os/init.h"
#include "nitro/os/interrupt.h"
#include "nitro/os/system.h"
#include "nitro/pad/pad.h"
#include "nitro/spi/pm.h"
#include "nitro/card/card_pullOut.h"
#include "dScene_c.h"
#include "nitro/hw/registers.h"
#include "private/controller_input.h"
#include "Link.h"
#include "private/watchdog_alarm.h"
#include "fManager_c.h"

extern int gMainLoopStep;
extern unsigned char gHeldKeysHistoryIndex;
extern PadData gPadData[];
extern unsigned short gHeldKeysHistory[];
extern int gLastHeldKeys;
extern int gGlobalTimer;
extern unsigned char gWaitingForFrame;
extern char gDebugSettings[];
extern int gVBlanksThisFrame;
extern unsigned char gSoundInitialized;
extern unsigned char gLinkStarted;
extern unsigned char gSoftResetDisabled;
extern int gSessionState;
extern int gFrameStep;
/* Cleared when gSessionState is 6. The three zero bytes after it are ALIGNALL(4). */
unsigned char gLidSoundsEnabled = 1;
extern unsigned char gLidState;
extern unsigned char gSoundMuted;
extern short gLidTimer;
extern unsigned char gSoundAsleepForLid;
extern u8 gGameMode;
extern u8 gIsSleeping;
extern unsigned char gBacklightsOffForLid[];
extern PMBackLightSwitch gSavedTopBacklight;
extern PMBackLightSwitch gSavedBottomBacklight;

void BeginFrame(void);
void UpdateSoftReset(void);
void RunGraphCallback1(void);
extern "C" {
void UpdateLidState(void);
void UpdateTouchInfo(void);
void UpdatePadData(void);
void SwapBuffers3d(void);
void Link_RunFrame(void);
int Session_Update(void);
void Sound_Update(void);
int Link_GetMode(void);
}
extern "C" void TurnBacklightsOffForLid(void);
extern "C" int Link_IsNotHost(void);
extern "C" unsigned int Sound_PlayBank2_2D(unsigned int n);
extern "C" void RestoreBacklights(void);
extern "C" void Sound_EnterSleep(void);
extern "C" void SleepUntilLidOpens(void);
extern "C" void Sound_LeaveSleep(void);
extern "C" void WaitForVBlank(void);
extern "C" void Session_DrawStub(void);
extern "C" void WaitForNextFrame(void);
extern "C" int OnCardPulledOut(void);

extern "C" {

/* Sleep with the lid closed. gIsSleeping is up while it sleeps (the
   pull-out thread CardPulledOutThread reads it). It wakes on the lid opening or
   the card being pulled. The lid check UpdateLidState calls it. */
void SleepUntilLidOpens(void) {
    gIsSleeping = 1;
    PM_GoSleepMode(PM_TRIGGER_COVER_OPEN | PM_TRIGGER_CARD, 0, 0);
    gIsSleeping = 0;
}

/* Register OnCardPulledOut as the card pull-out callback, during boot
   (NitroStartUp). OnCardPulledOut starts the thread that shuts the game
   down and returns 0, so the SDK leaves the shutdown to it. */
void RegisterCardPulledOutCallback(void) {
    CARD_SetPulledOutCallback(OnCardPulledOut);
}

/* Turn both backlights off for a closed lid, once: keep their states
   (PM_GetBackLight into gSavedTopBacklight and gSavedBottomBacklight), then
   PM_SetBackLight(PM_LCD_ALL, PM_BACKLIGHT_OFF), as
   TurnBacklightOff does. gBacklightsOffForLid records it. The lid check
   UpdateLidState calls it when the lid closes. */
void TurnBacklightsOffForLid(void) {
    if (gBacklightsOffForLid[0])
        return;
    PM_GetBackLight(&gSavedTopBacklight, &gSavedBottomBacklight);
    PM_SetBackLight(PM_LCD_ALL, PM_BACKLIGHT_OFF);
    gBacklightsOffForLid[0] = 1;
}

/* Put the backlights back as TurnBacklightsOffForLid kept them: the top from
   gSavedTopBacklight, the bottom from gSavedBottomBacklight. The lid check
   UpdateLidState calls it when the lid opens again. */
void RestoreBacklights(void) {
    if (gBacklightsOffForLid[0] == 0)
        return;
    PM_SetBackLight(PM_LCD_TOP, gSavedTopBacklight);
    PM_SetBackLight(PM_LCD_BOTTOM, gSavedBottomBacklight);
    gBacklightsOffForLid[0] = 0;
}

static inline int IsSkipRequested(void) {
    return (Link_GetMode() != LINK_MODE_LOCAL || gSoftResetDisabled != 0) ? 1 : 0;
}

void UpdateLidState(void) {
    int skip;
    int delta;
    int closed;
    unsigned int t;

    skip = IsSkipRequested();
    closed = PAD_DetectFold();
    t = gSessionState;
    delta = gFrameStep;
    /* materialized compare kept: if (t == 6) or an inline predicate drops 3 insns */
    t = t == 6;
    if (t != false)
        gLidSoundsEnabled = 0;
    if (gLidState == 0) {
        if (closed != 0) {
            if (gSoundInitialized != 0) {
                gSoundMuted = 1;
                TurnBacklightsOffForLid();
                gLidState = 1;
            }
        }
    }
    if (gLidState == 1) {
        short tv = gLidTimer;
        if (tv <= 0) {
            if (gLidSoundsEnabled != 0) {
                int arg;
                if (Link_IsNotHost() != 0) {
                    gLidTimer = 60;
                    arg = 0x44;
                } else {
                    gLidTimer = 120;
                    arg = 0x10;
                }
                Sound_PlayBank2_2D(arg);
            } else {
                gLidTimer = 0;
            }
            gLidState = 2;
        } else {
            gLidTimer = tv - delta;
        }
    }
    if (gLidState == 2) {
        if (closed == 0) {
            RestoreBacklights();
            gLidState = 6;
        } else {
            short tv = gLidTimer;
            if (tv <= 0) {
                if (gSoundAsleepForLid == 0) {
                    Sound_EnterSleep();
                    gSoundAsleepForLid = 1;
                }
                if (skip != 0)
                    PM_SetLCDPower(PM_LCD_POWER_OFF);
                gLidState = 3;
            } else {
                gLidTimer = tv - delta;
            }
        }
    }
    if (gLidState == 3) {
        if (skip == 0) {
            SleepUntilLidOpens();
            gLidState = 4;
        } else {
            if (closed == 0)
                gLidState = 4;
        }
    }
    if (gLidState == 4) {
        if (PM_GetLCDPower() == PM_LCD_POWER_ON || PM_SetLCDPower(PM_LCD_POWER_ON) == true) {
            if (gSoundAsleepForLid != 0) {
                Sound_LeaveSleep();
                gSoundAsleepForLid = 0;
            }
            RestoreBacklights();
            gLidState = 5;
            gLidTimer = 1;
        }
    }
    if (gLidState == 5) {
        short tv = gLidTimer;
        if (tv <= 0) {
            if (gLidSoundsEnabled != 0) {
                int arg;
                if (Link_IsNotHost() != 0) {
                    gLidTimer = 60;
                    arg = 0x45;
                } else {
                    gLidTimer = 180;
                    arg = 0x11;
                }
                Sound_PlayBank2_2D(arg);
            } else {
                gLidTimer = 0;
            }
            gLidState = 6;
        } else {
            gLidTimer = tv - delta;
        }
    }
    if (gLidState == 6) {
        short tv = gLidTimer;
        if (tv <= 0) {
            gLidState = 0;
            gSoundMuted = 0;
        } else {
            gLidTimer = tv - delta;
        }
    }
}

void TurnScreensBackOn(void) {
    while (PM_GetLCDPower() != PM_LCD_POWER_ON && PM_SetLCDPower(PM_LCD_POWER_ON) != true) {
        WaitForVBlank();
    }

    if (gSoundAsleepForLid != 0) {
        Sound_LeaveSleep();
        gSoundAsleepForLid = 0;
        WaitForVBlank();
    }
    gLidState = 7;
}

void RunLinkErrorLoop(void) {
    int sl = 0xb4;
    if (gLidState == 7)
        gLidState = 0;
    Watchdog_Suspend(&gWatchdog);
    for (;;) {
        int b = !(gGameMode == 1);
        if (b == 0)
            Session_DrawStub();
        {
            int dt = gFrameStep;
            if (sl > 0)
                sl -= dt;
            else
                UpdateLidState();
        }
        gWaitingForFrame = 1;
        WaitForNextFrame();
        gWaitingForFrame = 0;
        gVBlanksThisFrame = 0;
        if (gSoundInitialized != 0)
            Sound_Update();
    }
}
}

/* The main loop (main.cpp), never returning. gMainLoopStep records the
   step it is in. */
void RunMainLoop(void) {
    G2_SetBlendBrightness(0x3f, 0x1f);
    G2S_SetBlendBrightness(0x3f, 0x1f);
    do {
        unsigned short v;
        gMainLoopStep = 0xb;
        UpdateLidState();
        gMainLoopStep = 2;
        BeginFrame();
        gMainLoopStep = 0x16;
        UpdateTouchInfo();
        gMainLoopStep = 0x17;
        UpdatePadData();
        v = gPadData[gActivePlayerSlot].held;
        gHeldKeysHistory[gHeldKeysHistoryIndex] = v;
        gLastHeldKeys = v;
        gHeldKeysHistoryIndex = (gHeldKeysHistoryIndex + 1) & 0x1f;
        UpdateSoftReset();
        gMainLoopStep = 3;
        dScene_c::SpawnIfNecessary();
        gMainLoopStep = 4;
        fManager_c::mainLoop();
        gMainLoopStep = 5;
        RunGraphCallback1();
        gMainLoopStep = 6;
        gGlobalTimer = gGlobalTimer + 1;
        OS_DisableIrqMask(OS_IE_V_BLANK);
        SwapBuffers3d();
        gWaitingForFrame = 1;
        OS_EnableIrqMask(OS_IE_V_BLANK);
        gMainLoopStep = 7;
        WaitForNextFrame();
        gWaitingForFrame = 0;
        gMainLoopStep = 0x15;
        Link_RunFrame();
        if ((*(int *)(gDebugSettings + 0x108) & 0x10) == 0)
            gVBlanksThisFrame = 0;
        gMainLoopStep = 9;
        if (gSoundInitialized != 0)
            Sound_Update();
        if (gLinkStarted != 0 || GetLinkStatus(LINK_STATUS_ERRORS) != 0)
            Session_Update();
    } while (1);
}

/* Boot, lid, IRQ and main-loop state. Interior labels keep their configured
   addresses inside this one .bss run. */
unsigned char gBacklightsOffForLid[0x54];
