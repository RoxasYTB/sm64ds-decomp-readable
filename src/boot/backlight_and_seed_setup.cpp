#include "nitro/spi/spi_power.h"

#define MINIGAME_RNG_SEED 1234

void level_rng_destroy(void)
{ }

extern "C" {
struct CourseRandom;

extern void random_state_seed(int* p, int v);
extern void set_sound_mode(int mode);
extern unsigned char g_backlight_enabled;
extern struct CourseRandom g_minigame_rng;
extern unsigned char g_sound_mode;

void init_backlight_and_random(void)
{
    PMBackLightSwitch top, bottom;
    if (PM_GetBackLight(&top, &bottom) == PM_SUCCESS && top == PM_BACKLIGHT_OFF) {
        if (bottom == PM_BACKLIGHT_OFF)
            g_backlight_enabled = 0;
    }
    random_state_seed((int*)&g_minigame_rng, MINIGAME_RNG_SEED);
    set_sound_mode(g_sound_mode);
}
}
