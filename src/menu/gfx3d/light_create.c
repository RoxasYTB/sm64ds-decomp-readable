#include "base_types.h"
#include "menu/gfx3d/menu_light.h"
#include "menu/core/menu_memory.h"
#include "menu/gfx3d/gfx3d.h"

MenuLight* light_create(GXLightId id)
{
    MenuLight* light = (MenuLight*)menu_mem_alloc(0, sizeof(MenuLight));
    light->id = id;
    light->source = g_light_default_source;
    {
        VecFx32 zero = { 0, 0, 0 };
        light->target = zero;
    }
    light->color = GX_RGB(31, 31, 31);
    light->enabled = 1;
    light_update_direction(light);
    return light;
}
