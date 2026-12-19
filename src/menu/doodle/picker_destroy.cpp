#include "base_types.h"
#include "menu/doodle/stroke_path.h"
#include "menu/doodle/picker.h"
#include "menu/core/menu_memory.h"
#include "menu/doodle/doodle.h"

void picker_destroy(Ov007Picker* picker)
{
    picker_clear(picker, 1);
    menu_mem_free(picker->group_points);
    menu_mem_free(picker->group_point_copies);
    menu_mem_free(picker->groups);
    menu_mem_free(picker->point_lists);
    menu_mem_free(picker->head_link_groups);
    menu_mem_free(picker->tail_link_groups);
    menu_mem_free(picker->head_link_points);
    menu_mem_free(picker->tail_link_points);
    menu_mem_free(picker->group_links);
    menu_mem_free(picker->head_links);
    menu_mem_free(picker->tail_links);
    follower_free(picker->pos_point);
    follower_free(picker->anchor_point);
    link_free(picker->link);
    stroke_path_destroy(picker->path);
    menu_mem_free(picker->path_points);
    menu_mem_free(picker);
}
