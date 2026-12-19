#include "Ov007MenuState.h"
#include "Ov007Work.h"
#include "Ov007Transition.h"
#include "menu_sound_ids.h"

#define SHORT_OPENING_FIRST_VOICE_TICK 30  /* the figure's first voice clip */
#define SHORT_OPENING_MARIO_NAME_TICK 128  /* Mario's second clip (his name) */
#define SHORT_OPENING_YOSHI_NAME_TICK 122  /* Yoshi's second clip */
#define SHORT_OPENING_FADE_TICK 60         /* one second in: the fade-in starts */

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
        if (ticks == SHORT_OPENING_FIRST_VOICE_TICK)
            MenuSound_Play(MENU_SOUND_ITSME);
        else if (ticks == SHORT_OPENING_MARIO_NAME_TICK)
            MenuSound_Play(MENU_SOUND_MARIO);
        break;
    case 1:
        if (ticks == SHORT_OPENING_FIRST_VOICE_TICK)
            MenuSound_Play(MENU_SOUND_ITSME_Y);
        else if (ticks == SHORT_OPENING_YOSHI_NAME_TICK)
            MenuSound_Play(MENU_SOUND_YOSSY);
        break;
    }
    if (ticks == SHORT_OPENING_FADE_TICK) {
        RequestScreenFade(SCREEN_FADE_CLEAR, SCREEN_FADE_MODEL | SCREEN_FADE_FORWARD, Title_OnFadedIn);
        Camera_ApplyPreset(CAMERA_PRESET_FIGURE);
        return;
    }
    if (ticks == SHORT_OPENING_FADE_TICK + 1) {
        FigureScene_SetScreenBlend(FX32_CONST(1.0));
    }
}
