#ifndef SM64DS_LEVEL_RNG_H
#define SM64DS_LEVEL_RNG_H

struct CourseRandom {
    int value;
    CourseRandom();
    CourseRandom(int);
    ~CourseRandom();
};

extern CourseRandom g_actor_rng;
extern CourseRandom g_minigame_rng;

#define MG_RAND(n) ((((unsigned int)random_int_internal(&g_minigame_rng.value) >> 16) & 0x7fff) * (n) >> 15)

#define RAND_FX() ((fx32)(((unsigned int)random_int_internal(&g_actor_rng.value) & 0x7fffffff) >> 19))
#define RAND_FX_SCALE(n) (RAND_FX() * (n) >> 12)

#endif
