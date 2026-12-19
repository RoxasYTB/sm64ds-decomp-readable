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
#include "sound_data.h"

#define LINK_ERROR_LOOP_DELAY   0xb4 /* frame-step units counted down before the lid state is run */
#define BLEND_ALL_PLANES (GX_WND_PLANEMASK_BG0 | GX_WND_PLANEMASK_BG1 | GX_WND_PLANEMASK_BG2 | GX_WND_PLANEMASK_BG3 | GX_WND_PLANEMASK_OBJ | GX_BLEND_PLANEMASK_BD)
#define BRIGHTNESS_FULL_WHITE 0x1f /* positive: fade to white; the hardware clamps values above 16 to 16 */
#define HELD_KEYS_HISTORY_COUNT 0x20 /* entries in gHeldKeysHistory */
#define DEBUG_SETTINGS_FLAGS_OFFSET 0x108 /* offset in gDebugSettings of a flag word */
#define DEBUG_KEEP_VBLANK_COUNT 0x10 /* when set, gVBlanksThisFrame is not cleared after the link step */

/* gLidState: closing the lid mutes, dims, plays the sleep sound, then sleeps;
   opening wakes, plays the wake sound and unmutes after a settle time. */
#define LID_OPEN          0
#define LID_CLOSING       1 /* backlights off; the sleep sound after gLidTimer */
#define LID_CLOSED        2 /* the sound plays out, then sleep */
#define LID_ASLEEP        3
#define LID_WAKING        4 /* until the LCDs are back on */
#define LID_OPENED        5 /* the wake sound after gLidTimer */
#define LID_SETTLING      6 /* then sound comes back */
#define LID_SCREENS_FORCED_ON 7 /* TurnScreensBackOn, for the link error loop */
/* gLidTimer loads, in frames. */
#define LID_SOUND_FRAMES_CHILD  60  /* a download-play child's shorter sounds */
#define LID_SLEEP_SOUND_FRAMES  120
#define LID_WAKE_SOUND_FRAMES   180

/* gMainLoopStep: the step of RunMainLoop under way. */
#define MAIN_LOOP_STEP_BEGIN_FRAME   2
#define MAIN_LOOP_STEP_SPAWN_SCENE   3
#define MAIN_LOOP_STEP_MANAGERS      4
#define MAIN_LOOP_STEP_GRAPH         5
#define MAIN_LOOP_STEP_SWAP          6
#define MAIN_LOOP_STEP_WAIT_FRAME    7
#define MAIN_LOOP_STEP_SOUND         9
#define MAIN_LOOP_STEP_LID           0xb
#define MAIN_LOOP_STEP_LINK          0x15
#define MAIN_LOOP_STEP_TOUCH         0x16
#define MAIN_LOOP_STEP_PAD           0x17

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
    /* materialized compare kept: if (t == SESSION_CONNECTION_ERROR) or an inline predicate drops 3 insns */
    t = t == SESSION_CONNECTION_ERROR;
    if (t != false)
        gLidSoundsEnabled = 0;
    if (gLidState == LID_OPEN) {
        if (closed != 0) {
            if (gSoundInitialized != 0) {
                gSoundMuted = 1;
                TurnBacklightsOffForLid();
                gLidState = LID_CLOSING;
            }
        }
    }
    if (gLidState == LID_CLOSING) {
        short tv = gLidTimer;
        if (tv <= 0) {
            if (gLidSoundsEnabled != 0) {
                int arg;
                if (Link_IsNotHost() != 0) {
                    gLidTimer = LID_SOUND_FRAMES_CHILD;
                    arg = NCS_SE_SYS_SLEEP_IN_CHILD;
                } else {
                    gLidTimer = LID_SLEEP_SOUND_FRAMES;
                    arg = NCS_SE_SYS_SLEEP_IN;
                }
                Sound_PlayBank2_2D(arg);
            } else {
                gLidTimer = 0;
            }
            gLidState = LID_CLOSED;
        } else {
            gLidTimer = tv - delta;
        }
    }
    if (gLidState == LID_CLOSED) {
        if (closed == 0) {
            RestoreBacklights();
            gLidState = LID_SETTLING;
        } else {
            short tv = gLidTimer;
            if (tv <= 0) {
                if (gSoundAsleepForLid == 0) {
                    Sound_EnterSleep();
                    gSoundAsleepForLid = 1;
                }
                if (skip != 0)
                    PM_SetLCDPower(PM_LCD_POWER_OFF);
                gLidState = LID_ASLEEP;
            } else {
                gLidTimer = tv - delta;
            }
        }
    }
    if (gLidState == LID_ASLEEP) {
        if (skip == 0) {
            SleepUntilLidOpens();
            gLidState = LID_WAKING;
        } else {
            if (closed == 0)
                gLidState = LID_WAKING;
        }
    }
    if (gLidState == LID_WAKING) {
        if (PM_GetLCDPower() == PM_LCD_POWER_ON || PM_SetLCDPower(PM_LCD_POWER_ON) == true) {
            if (gSoundAsleepForLid != 0) {
                Sound_LeaveSleep();
                gSoundAsleepForLid = 0;
            }
            RestoreBacklights();
            gLidState = LID_OPENED;
            gLidTimer = 1;
        }
    }
    if (gLidState == LID_OPENED) {
        short tv = gLidTimer;
        if (tv <= 0) {
            if (gLidSoundsEnabled != 0) {
                int arg;
                if (Link_IsNotHost() != 0) {
                    gLidTimer = LID_SOUND_FRAMES_CHILD;
                    arg = NCS_SE_SYS_SLEEP_OUT_CHILD;
                } else {
                    gLidTimer = LID_WAKE_SOUND_FRAMES;
                    arg = NCS_SE_SYS_SLEEP_OUT;
                }
                Sound_PlayBank2_2D(arg);
            } else {
                gLidTimer = 0;
            }
            gLidState = LID_SETTLING;
        } else {
            gLidTimer = tv - delta;
        }
    }
    if (gLidState == LID_SETTLING) {
        short tv = gLidTimer;
        if (tv <= 0) {
            gLidState = LID_OPEN;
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
    gLidState = LID_SCREENS_FORCED_ON;
}

void RunLinkErrorLoop(void) {
    int sl = LINK_ERROR_LOOP_DELAY;
    if (gLidState == LID_SCREENS_FORCED_ON)
        gLidState = LID_OPEN;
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
    G2_SetBlendBrightness(BLEND_ALL_PLANES, BRIGHTNESS_FULL_WHITE);
    G2S_SetBlendBrightness(BLEND_ALL_PLANES, BRIGHTNESS_FULL_WHITE);
    do {
        unsigned short v;
        gMainLoopStep = MAIN_LOOP_STEP_LID;
        UpdateLidState();
        gMainLoopStep = MAIN_LOOP_STEP_BEGIN_FRAME;
        BeginFrame();
        gMainLoopStep = MAIN_LOOP_STEP_TOUCH;
        UpdateTouchInfo();
        gMainLoopStep = MAIN_LOOP_STEP_PAD;
        UpdatePadData();
        v = gPadData[gActivePlayerSlot].held;
        gHeldKeysHistory[gHeldKeysHistoryIndex] = v;
        gLastHeldKeys = v;
        gHeldKeysHistoryIndex = (gHeldKeysHistoryIndex + 1) & (HELD_KEYS_HISTORY_COUNT - 1);
        UpdateSoftReset();
        gMainLoopStep = MAIN_LOOP_STEP_SPAWN_SCENE;
        dScene_c::SpawnIfNecessary();
        gMainLoopStep = MAIN_LOOP_STEP_MANAGERS;
        fManager_c::mainLoop();
        gMainLoopStep = MAIN_LOOP_STEP_GRAPH;
        RunGraphCallback1();
        gMainLoopStep = MAIN_LOOP_STEP_SWAP;
        gGlobalTimer = gGlobalTimer + 1;
        OS_DisableIrqMask(OS_IE_V_BLANK);
        SwapBuffers3d();
        gWaitingForFrame = 1;
        OS_EnableIrqMask(OS_IE_V_BLANK);
        gMainLoopStep = MAIN_LOOP_STEP_WAIT_FRAME;
        WaitForNextFrame();
        gWaitingForFrame = 0;
        gMainLoopStep = MAIN_LOOP_STEP_LINK;
        Link_RunFrame();
        if ((*(int *)(gDebugSettings + DEBUG_SETTINGS_FLAGS_OFFSET) & DEBUG_KEEP_VBLANK_COUNT) == 0)
            gVBlanksThisFrame = 0;
        gMainLoopStep = MAIN_LOOP_STEP_SOUND;
        if (gSoundInitialized != 0)
            Sound_Update();
        if (gLinkStarted != 0 || GetLinkStatus(LINK_STATUS_ERRORS) != 0)
            Session_Update();
    } while (1);
}

/* Boot, lid, IRQ and main-loop state. Interior labels keep their configured
   addresses inside this one .bss run. */
unsigned char gBacklightsOffForLid[0x54];
