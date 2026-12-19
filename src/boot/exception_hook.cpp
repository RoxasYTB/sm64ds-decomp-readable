#include "base_types.h"
#include "boot/fatal_halt.h"

extern "C" int* g_saved_register_values;

extern "C" void GameExceptionHandler(u32 context, void* arg)
{
    g_saved_register_values = (int*)context;
    FatalHaltLoop::spin_on_crash_screen();
}
