#include "menu/util/tween.h"
#include "menu/core/menu_memory.h"
#include "menu/util/menu_math.h"

MenuVecTween* vec_tween_create(VecFx32* out)
{
    MenuVecTween* vec_tween = (MenuVecTween*)menu_mem_alloc_clear(0, sizeof(MenuVecTween));
    vec_tween->out = out;
    tween_reset((MenuTween*)vec_tween);
    return vec_tween;
}
