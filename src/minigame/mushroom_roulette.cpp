#include "minigame/mushroom_roulette.h"

RouletteRunner::RouletteRunner()
{ }

void* d_sc_mg_roulette_c_class_init(void)
{
    return new dScMgRoulette_c;
}
