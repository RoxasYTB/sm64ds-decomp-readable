#include "engine/debug/debug_output.h"

char s_actor_debug_name_error[8] = "*ERROR*";

char* get_actor_debug_name(unsigned int i)
{
    return (i < ACTOR_DEBUG_NAME_COUNT) ? g_actor_debug_names[i] : s_actor_debug_name_error;
}
