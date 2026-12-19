#include "menu/doodle/spring.h"
#include "menu/core/menu_memory.h"
#include "menu/doodle/doodle.h"

void point_list_destroy(Ov007PointList* point_list)
{
    int i;
    if (point_list->flags & POINTLIST_OWNS_POINTS) {
        for (i = 0; i < point_list->count; i++)
            follower_free(point_list->items[i]);
    }
    menu_mem_free(point_list->items);
    if (point_list->count > 1) {
        int link_count;
        if (point_list->count <= 1)
            link_count = 0;
        else
            link_count = point_list->count - ((point_list->flags & POINTLIST_CLOSED) ? 0 : 1);
        for (i = 0; i < link_count; i++)
            link_free(point_list->links[i]);
        menu_mem_free(point_list->links);
    }
    menu_mem_free(point_list);
}
