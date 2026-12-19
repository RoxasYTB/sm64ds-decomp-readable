#include "game/player/player_controls.h"

TouchSample g_touch_info[4];

void touch_boot_stub(void)
{ }

struct EmptyInit {
    EmptyInit()
    { }
};

static EmptyInit s_empty_init;
