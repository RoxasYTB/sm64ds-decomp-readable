extern const signed char s_level_part_table[52] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 1, 0, 0, 0, 1, 0, 1, 0, 0, 1, 0, 0, 1, 0, 1,
    2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 1, 0, 1, 0, 0, 0, 0, 1, 0, 1, 0, 1, 0, 0,
};

signed char get_level_part(int idx)
{
    return s_level_part_table[idx];
}

struct LevelPartInit {
    LevelPartInit()
    { }
};
static LevelPartInit s_level_part_init;
