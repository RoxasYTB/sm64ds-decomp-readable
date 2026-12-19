#include "Ov007MenuState.h"
#include "Ov007Work.h"
#include "Ov007Transition.h"
#include "menu_sound_ids.h"
#include "dsmt/figure_scene.h"
#include "dsmt/g3d.h"
#include "dsmt/menu_sound.h"
#include "dsmt/screen_fade.h"
#include "dsmt/title.h"

#define SHORT_OPENING_FIRST_VOICE_TICK 30
#define SHORT_OPENING_MARIO_NAME_TICK 128
#define SHORT_OPENING_YOSHI_NAME_TICK 122
#define SHORT_OPENING_FADE_TICK 60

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
