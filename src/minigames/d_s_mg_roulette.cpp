//cpp
/* Mushroom Roulette scene factory (MG_ROULETTE), plus the racer's empty
 * constructor. The scene's methods live in d_s_mg_roulette_methods.cpp.
 */

#include "dScMgRoulette_c.h"

/* The racers need no setup; the constructor is out of line only because
   __cxa_vec_ctor takes its address. */
RouletteRacer::RouletteRacer() {}

void *dScMgRoulette_c_classInit(void) {
    return new dScMgRoulette_c;
}
