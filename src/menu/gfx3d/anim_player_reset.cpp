#include "menu/gfx3d/menu_model.h"
#include "menu/core/menu_memory.h"
#include "menu/gfx3d/gfx3d.h"

MenuAnimPlayer* MenuAnimPlayer::create(void)
{
    MenuAnimPlayer* c = (MenuAnimPlayer*)menu_mem_alloc(0, sizeof(MenuAnimPlayer));
    c->reset();
    return c;
}

#pragma long_calls on
void anim_player_free(void* anim_player)
{
    menu_mem_free(anim_player);
}
#pragma long_calls off

void MenuAnimPlayer::reset()
{
    state = ANIM_STATE_STOPPED;
    loop_mode = 0;
    flags = 1;
    anim = -1;
    prev_anim = -1;
    frame = 0;
    frameCount = 0;
    frame_pos = 0;
    speed = 0;
}
