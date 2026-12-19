#include "minigame/mushroom_roulette.h"

RouletteRacer::RouletteRacer() {}

void *dScMgRoulette_c_classInit(void) {
    return new dScMgRoulette_c;
}
