#include "menu/doodle/picker.h"
#include "menu/core/menu_memory.h"
#include "menu/doodle/doodle.h"

void picker_free_group(Ov007Picker* self, int group_index)
{
    if (self->groups[group_index] == 0)
        return;
    point_list_destroy(self->point_lists[group_index]);
    menu_mem_free(self->group_points[group_index]);
    menu_mem_free(self->group_point_copies[group_index]);
    {
        int i;
        for (i = 0; i < self->groups[group_index]->point_count; i++)
            link_free(self->group_links[group_index][i]);
    }
    stroke_path_destroy(self->groups[group_index]);
    menu_mem_free(self->group_links[group_index]);
    link_free(self->head_links[group_index]);
    link_free(self->tail_links[group_index]);
    self->groups[group_index] = 0;
}
