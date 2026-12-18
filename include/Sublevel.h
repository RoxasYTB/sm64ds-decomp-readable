#ifndef SUBLEVEL_H
#define SUBLEVEL_H

/* The game's sublevels: what gCurrentSublevel, gNextSublevel and LoadLevel's
 * first argument hold, and the destination byte of an exit. Sublevel N is
 * stage overlay N + 8 (sLevelOverlayIds). The names are the ROM's stage
 * directories (data/stage/...); the comments give the name in the debug
 * stage select (sTitleLevelEntries) and the level the player knows. */
enum Sublevel {
    SUBLEVEL_TEST_MAP =         0, /* "Test Map", an unused test stage */
    SUBLEVEL_MAIN_CASTLE =      1, /* "Main Castle Map", the castle grounds */
    SUBLEVEL_CASTLE_1F =        2, /* "Castle 1F", the castle, ground floor */
    SUBLEVEL_MAIN_GARDEN =      3, /* "Main Garden Map", the castle courtyard */
    SUBLEVEL_CASTLE_B1 =        4, /* "Castle B1", the castle basement */
    SUBLEVEL_CASTLE_2F =        5, /* "Castle 2F", the castle upper floors */
    SUBLEVEL_BOMBHEI_MAP =      6, /* "BombHei Map", Bob-omb Battlefield */
    SUBLEVEL_BATTAN_KING_MAP =  7, /* "Battan King Map", Whomp's Fortress */
    SUBLEVEL_KAIZOKU_IRIE =     8, /* "Kaizoku Irie", Jolly Roger Bay */
    SUBLEVEL_KAIZOKU_SHIP =     9, /* "Kaizoku Ship", the Jolly Roger Bay ship */
    SUBLEVEL_SNOW_MT =         10, /* "Snow Mt", Cool, Cool Mountain */
    SUBLEVEL_SNOW_SLIDER =     11, /* "Snow Slider", the Cool, Cool Mountain slide */
    SUBLEVEL_TERESA_HOUSE =    12, /* "Teresa House", Big Boo's Haunt */
    SUBLEVEL_CAVE =            13, /* "Cave", Hazy Maze Cave */
    SUBLEVEL_FIRE_LAND =       14, /* "Fire Land", Lethal Lava Land */
    SUBLEVEL_FIRE_MT =         15, /* "Fire Mt", the Lethal Lava Land volcano */
    SUBLEVEL_DESERT_LAND =     16, /* "Desert Land", Shifting Sand Land */
    SUBLEVEL_DESERT_PY =       17, /* "Desert Py", the Shifting Sand Land pyramid */
    SUBLEVEL_WATER_LAND =      18, /* "Water Land", Dire, Dire Docks */
    SUBLEVEL_SNOW_LAND =       19, /* "Snow Land", Snowman's Land */
    SUBLEVEL_SNOW_KAMA =       20, /* "Snow Kama", the Snowman's Land igloo */
    SUBLEVEL_WATER_CITY =      21, /* "Water City", Wet-Dry World */
    SUBLEVEL_HIGH_MT =         22, /* "Hight Mt", Tall, Tall Mountain */
    SUBLEVEL_HIGH_SLIDER =     23, /* "High Slider", the Tall, Tall Mountain slide */
    SUBLEVEL_TIBI_DEKA_D =     24, /* "Tibi Deka D", Tiny-Huge Island, huge side */
    SUBLEVEL_TIBI_DEKA_T =     25, /* "Tibi Deka T", Tiny-Huge Island, tiny side */
    SUBLEVEL_TIBI_DEKA_IN =    26, /* "Tibi Deka In", inside Tiny-Huge Island */
    SUBLEVEL_CLOCK_TOWER =     27, /* "Clock Tower", Tick Tock Clock */
    SUBLEVEL_RAINBOW_CRUISE =  28, /* "Rainbow Cruise", Rainbow Ride */
    SUBLEVEL_PEACH_SLIDER =    29, /* "Peach Slider Map", the Princess's Secret Slide */
    SUBLEVEL_SUISOU =          30, /* "Suisou", the Secret Aquarium */
    SUBLEVEL_HABATAKE =        31, /* "Habatake", the Tower of the Wing Cap */
    SUBLEVEL_HORISOKO =        32, /* "Horisoko", Vanish Cap Under the Moat */
    SUBLEVEL_METAL_SWITCH =    33, /* "Metal Switch", Cavern of the Metal Cap */
    SUBLEVEL_RAINBOW_MARIO =   34, /* "Rainbow Mario", Wing Mario Over the Rainbow */
    SUBLEVEL_KOOPA1_MAP =      35, /* "Koopa1 Map", Bowser in the Dark World */
    SUBLEVEL_KOOPA1_BOSS =     36, /* "Koopa1 Boss", the Bowser in the Dark World fight */
    SUBLEVEL_KOOPA2_MAP =      37, /* "Koopa2 Map", Bowser in the Fire Sea */
    SUBLEVEL_KOOPA2_BOSS =     38, /* "Koopa2 Boss", the Bowser in the Fire Sea fight */
    SUBLEVEL_KOOPA3_MAP =      39, /* "Koopa3 Map", Bowser in the Sky */
    SUBLEVEL_KOOPA3_BOSS =     40, /* "Koopa3 Boss", the Bowser in the Sky fight */
    SUBLEVEL_TEST_MAP_B =      41, /* "Onimasu Test Map", a second unused test stage */
    SUBLEVEL_VS_CROSS =        42, /* "Vs Cross", a VS course */
    SUBLEVEL_VS_ISLAND =       43, /* "Vs Island", a VS course */
    SUBLEVEL_EX_M_MAP =        44, /* "Ex Mario Map" */
    SUBLEVEL_EX_MARIO =        45, /* "Ex Mario Boss" */
    SUBLEVEL_EX_L_MAP =        46, /* "Ex Luigi Map" */
    SUBLEVEL_EX_LUIGI =        47, /* "Ex Luigi Boss" */
    SUBLEVEL_EX_W_MAP =        48, /* "Ex Wario Map" */
    SUBLEVEL_EX_WARIO =        49, /* "Ex Wario Boss" */
    SUBLEVEL_PLAYROOM =        50, /* "Play Room", the rec room */
    SUBLEVEL_VS_MAIN =         51, /* "Vs Main", a VS course */
    SUBLEVEL_COUNT
};

/* The course a sublevel belongs to: SublevelToLevel(sublevel). Save data,
 * star counts and the pause menu count by course. */
enum Course {
    COURSE_NONE = -1,         /* the two test maps */
    COURSE_BOMBHEI = 0,       /* Bob-omb Battlefield */
    COURSE_BATTAN_KING,       /* Whomp's Fortress */
    COURSE_KAIZOKU,           /* Jolly Roger Bay, with its ship */
    COURSE_SNOW_MT,           /* Cool, Cool Mountain, with its slide */
    COURSE_TERESA_HOUSE,      /* Big Boo's Haunt */
    COURSE_CAVE,              /* Hazy Maze Cave */
    COURSE_FIRE_LAND,         /* Lethal Lava Land, with its volcano */
    COURSE_DESERT_LAND,       /* Shifting Sand Land, with its pyramid */
    COURSE_WATER_LAND,        /* Dire, Dire Docks */
    COURSE_SNOW_LAND,         /* Snowman's Land, with its igloo */
    COURSE_WATER_CITY,        /* Wet-Dry World */
    COURSE_HIGH_MT,           /* Tall, Tall Mountain, with its slide */
    COURSE_TIBI_DEKA,         /* Tiny-Huge Island, both sides and inside */
    COURSE_CLOCK_TOWER,       /* Tick Tock Clock */
    COURSE_RAINBOW_CRUISE,    /* Rainbow Ride, the last of the fifteen main courses */
    COURSE_KOOPA1,            /* Bowser in the Dark World and its fight */
    COURSE_KOOPA2,            /* Bowser in the Fire Sea and its fight */
    COURSE_KOOPA3,            /* Bowser in the Sky and its fight */
    COURSE_EX_MARIO,          /* "Ex Mario" map and boss */
    COURSE_EX_LUIGI,          /* "Ex Luigi" map and boss */
    COURSE_EX_WARIO,          /* "Ex Wario" map and boss */
    COURSE_PEACH_SLIDER,      /* the Princess's Secret Slide, the first secret course */
    COURSE_SUISOU,            /* the Secret Aquarium */
    COURSE_HABATAKE,          /* the Tower of the Wing Cap */
    COURSE_HORISOKO,          /* Vanish Cap Under the Moat */
    COURSE_METAL_SWITCH,      /* Cavern of the Metal Cap */
    COURSE_RAINBOW_MARIO,     /* Wing Mario Over the Rainbow */
    COURSE_VS_ISLAND,
    COURSE_VS_CROSS,
    COURSE_CASTLE             /* the castle, its grounds, courtyard, rec room, and Vs Main */
};

#endif
