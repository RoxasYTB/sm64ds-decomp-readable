#include "engine/debug/debug_output.h"

void set_debug_font_loaded(void)
{
    g_debug_settings[DEBUG_FONT_LOADED_OFFSET] = 1;
}

void clear_debug_font_loaded(void)
{
    g_debug_settings[DEBUG_FONT_LOADED_OFFSET] = 0;
}

void debug_font_boot_stub(void)
{ }
