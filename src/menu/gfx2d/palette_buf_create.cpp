#include "base_types.h"
#include "menu/gfx2d/palette_buffer.h"
#include "menu/core/menu_memory.h"
#include "menu/gfx2d/gfx2d.h"

MenuPaletteBuf* MenuPaletteBuf::create(const void* source)
{
    MenuPaletteBuf* buf = (MenuPaletteBuf*)menu_mem_alloc(0, sizeof(MenuPaletteBuf));
    buf->source = source;
    buf->reload();
    return buf;
}
