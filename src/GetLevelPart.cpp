extern const signed char sLevelPartTable[52] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 1, 0, 0, 0, 1, 0, 1, 0, 0, 1, 0, 0, 1, 0, 1,
    2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 1, 0, 1, 0, 0, 0, 0, 1, 0, 1, 0, 1, 0, 0,
};

signed char GetLevelPart(int idx) {
    return sLevelPartTable[idx];
}

struct LevelPartInit {
    LevelPartInit() {}
};
static LevelPartInit sLevelPartInit;
