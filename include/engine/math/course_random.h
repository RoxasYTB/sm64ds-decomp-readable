#ifndef SM64DS_LEVEL_RNG_H
#define SM64DS_LEVEL_RNG_H

struct LevelRng {
    int value;
    LevelRng();
    LevelRng(int);
    ~LevelRng();
};

extern LevelRng gActorRng;
extern LevelRng gMinigameRng;

#define MG_RAND(n) ((((unsigned int)RandomIntInternal(&gMinigameRng.value) >> 16) & 0x7fff) * (n) >> 15)

#define RAND_FX() ((fx32)(((unsigned int)RandomIntInternal(&gActorRng.value) & 0x7fffffff) >> 19))
#define RAND_FX_SCALE(n) (RAND_FX() * (n) >> 12)

#endif
