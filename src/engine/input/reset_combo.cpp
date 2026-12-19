#include "base_types.h"
#include "engine/display/screen_fader.h"

extern unsigned char gMiniGmLaunchedGame;
extern unsigned char gMgSaveDirty;
extern void ClearKuppaScripts(void);
extern void Wipe_Reset(void);
extern void RestoreSoundPlayerLimits(void);
extern "C" {
extern int GetSoundMode(void);
extern void SetSoundMode(int mode);
extern void ClearPadData(void);
extern void ClearTouchInfo(void);
}

extern void ResetInput(void);
extern unsigned char gSoftResetComboPressed;

u8 gSoftResetPending;

static u8 sSoftResetComboHeld;

u8 gSoftResetDisabled;

dFader_c *gSoftResetFader;

extern "C" void ClearSoftReset(void) {
    gSoftResetPending = 0;
    ClearKuppaScripts();
    gMiniGmLaunchedGame = 0;
    gMgSaveDirty = 0;
    Wipe_Reset();
    RestoreSoundPlayerLimits();
    SetSoundMode(GetSoundMode());
}

void UpdateSoftReset(void) {
    if (gSoftResetPending != 0) {
        ClearPadData();
        ClearTouchInfo();
        ResetInput();
        return;
    }
    if (sSoftResetComboHeld != 0) {
        if (gSoftResetComboPressed == 0)
            sSoftResetComboHeld = 0;
        return;
    }
    if (gSoftResetDisabled != 0)
        return;
    if (gSoftResetComboPressed != 0) {
        gSoftResetPending = 1;
        sSoftResetComboHeld = 1;
    }
}

void AdvanceSoftResetFader(void) {
    dFader_c *fader = gSoftResetFader;
    if (!fader)
        return;
    fader->AdvanceFade();
}
