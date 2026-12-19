#include "menu/core/menu_state.h"
#include "menu/core/menu_work.h"
#include "menu/core/transition_state.h"
#include "menu/core/menu_sound_ids.h"
#include "menu/core/figure_stage.h"
#include "menu/gfx3d/gfx3d.h"
#include "menu/core/menu_sounds.h"
#include "menu/core/menu_screen_fade.h"
#include "menu/title/title_screen.h"

#define SHORT_OPENING_FIRST_VOICE_TICK 30
#define SHORT_OPENING_MARIO_NAME_TICK 128
#define SHORT_OPENING_YOSHI_NAME_TICK 122
#define SHORT_OPENING_FADE_TICK 60

void title_update_short_opening(void)
{
    Ov007Work* work = g_menu_work;
    int ticks = work->states[STATES_STEP]->state_ticks;
    if (ticks == 0) {
        work->callback(MENU_CMD_PLAY_TITLE_MUSIC);
    }
    switch (g_menu_work->figure_index) {
        case 0:
            if (ticks == SHORT_OPENING_FIRST_VOICE_TICK)
                menu_sound_play(MENU_SOUND_ITSME);
            else if (ticks == SHORT_OPENING_MARIO_NAME_TICK)
                menu_sound_play(MENU_SOUND_MARIO);
            break;
        case 1:
            if (ticks == SHORT_OPENING_FIRST_VOICE_TICK)
                menu_sound_play(MENU_SOUND_ITSME_Y);
            else if (ticks == SHORT_OPENING_YOSHI_NAME_TICK)
                menu_sound_play(MENU_SOUND_YOSSY);
            break;
    }
    if (ticks == SHORT_OPENING_FADE_TICK) {
        request_screen_fade(SCREEN_FADE_CLEAR, SCREEN_FADE_MODEL | SCREEN_FADE_FORWARD, title_on_faded_in);
        camera_apply_preset(CAMERA_PRESET_FIGURE);
        return;
    }
    if (ticks == SHORT_OPENING_FADE_TICK + 1) {
        figure_scene_set_screen_blend(FX32_CONST(1.0));
    }
}
