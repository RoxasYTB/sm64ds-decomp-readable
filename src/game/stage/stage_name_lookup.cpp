#include "engine/debug/debug_output.h"
#include "game/stage/area_ids.h"

char s_stage_debug_name_not_stage[12] = "*NOT STAGE*";

char* get_stage_debug_name(void)
{
    unsigned int i = g_current_sublevel;
    return i < STAGE_DEBUG_NAME_COUNT ? g_stage_debug_names[i] : s_stage_debug_name_not_stage;
}
