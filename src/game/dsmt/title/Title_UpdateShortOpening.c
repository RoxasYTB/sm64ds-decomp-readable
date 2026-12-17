#include "Ov007MenuState.h"
#include "Ov007Work.h"

extern int MenuSound_Play(int x);
extern void RequestScreenFade(int kind, int flags, void (*onEnd)(void));
extern void Camera_ApplyPreset(int preset);
extern void FigureScene_SetScreenBlend(int x);
extern void Title_OnFadedIn(void);

/* TITLE_SHORT_OPENING, the title call: starts the title music and plays the
 * figure's two voice clips (Mario's or Yoshi's); after one second it fades
 * in to Title_OnFadedIn with the title camera and sets the screen quads to
 * their end colours. */
void Title_UpdateShortOpening(void) {
    Ov007Work *work = gMenuWork;
    int ticks = work->states[STATES_STEP]->stateTicks;
    if (ticks == 0) {
        work->callback(MENU_CMD_PLAY_TITLE_MUSIC);
    }
    switch (gMenuWork->figureIndex) {
    case 0:
        if (ticks == 30)
            MenuSound_Play(0x2b);
        else if (ticks == 128)
            MenuSound_Play(0x2d);
        break;
    case 1:
        if (ticks == 30)
            MenuSound_Play(0x2c);
        else if (ticks == 122)
            MenuSound_Play(0x2e);
        break;
    }
    if (ticks == 60) {
        RequestScreenFade(5, 3, Title_OnFadedIn);
        Camera_ApplyPreset(1);
        return;
    }
    if (ticks == 61) {
        FigureScene_SetScreenBlend(0x1000);
    }
}
