extern const signed char g_sublevel_level_table[];

extern "C" int sublevel_to_level(int i)
{
    return g_sublevel_level_table[i];
}

struct SublevelInit {
    SublevelInit()
    { }
};
static SublevelInit s_sublevel_init;

extern const signed char g_sublevel_level_table[52] = {
    -1, 29, 29, 29, 29, 29, 0,  1,  2,  2,  3,  3,  4,  5,  6,  6,  7,  7,  8,  9,  9,  10, 11, 11, 12, 12,
    12, 13, 14, 21, 22, 23, 24, 25, 26, 15, 15, 16, 16, 17, 17, -1, 28, 27, 18, 18, 19, 19, 20, 20, 29, 29,
};
