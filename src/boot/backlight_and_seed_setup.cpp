#include "nitro/spi/spi_power.h"

#define MINIGAME_RNG_SEED 1234

void LevelRng_Destroy(void) {}

extern "C" {
struct LevelRng;

extern void RandomState_Seed(int *p, int v);
extern void SetSoundMode(int mode);
extern unsigned char gBacklightEnabled;
extern struct LevelRng gMinigameRng;
extern unsigned char gSoundMode;

void InitBacklightAndRandom(void) {
    PMBackLightSwitch top, bottom;
    if (PM_GetBackLight(&top, &bottom) == PM_SUCCESS && top == PM_BACKLIGHT_OFF) {
        if (bottom == PM_BACKLIGHT_OFF)
            gBacklightEnabled = 0;
    }
    RandomState_Seed((int *)&gMinigameRng, MINIGAME_RNG_SEED);
    SetSoundMode(gSoundMode);
}
}
