#include "menu/util/tween.h"
#include "menu/core/menu_memory.h"
#include "menu/util/menu_math.h"

MenuTween* tween_create(s32* out)
{
    MenuTween* tween = (MenuTween*)menu_mem_alloc_clear(0, sizeof(MenuTween));
    tween->out = out;
    tween_reset(tween);
    return tween;
}
