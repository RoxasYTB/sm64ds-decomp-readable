#include "nitro/spi/pm.h"

#define MINIGAME_RNG_SEED 1234 /* the seed gMinigameRng starts from */

/* leftover: LevelRng::~LevelRng() is these four bytes and also emits D2,
   which has no address before OS_Terminate. */
void LevelRng_Destroy(void) {}

extern "C" {

struct LevelRng;

extern void RandomState_Seed(int *p, int v);
extern void SetSoundMode(int mode);
extern unsigned char gBacklightEnabled;
extern struct LevelRng gMinigameRng;
extern unsigned char gSoundMode;

/* Boot setup (InitGame). If both screens' backlights read off
   (PM_GetBackLight), the backlight setting gBacklightEnabled, which
   TurnBacklightOff clears and the pause menu's option screen shows,
   starts off. Then seed the random state gMinigameRng with 1234 and
   apply the sound mode again (SetSoundMode(GetSoundMode's byte)). */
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
