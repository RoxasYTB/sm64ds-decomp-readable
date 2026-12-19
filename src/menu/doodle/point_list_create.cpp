#include "menu/doodle/spring.h"
#include "menu/core/menu_memory.h"
#include "menu/doodle/doodle.h"

Ov007PointList *point_list_create(int spring_mode, int count, int point_mass, int flags) {
    int i;
    Ov007PointList *list;

    list = (Ov007PointList *)menu_mem_alloc(0, sizeof(Ov007PointList));
    point_list_clear(list);
    list->spring_mode = spring_mode;
    list->count = count;
    list->flags = flags;
    list->items = (Ov007Follower **)menu_mem_alloc(0, list->count * 4);
    if (list->flags & POINTLIST_OWNS_POINTS) {
        for (i = 0; i < list->count; i++)
            list->items[i] = follower_create(0, point_mass);
    }
    if (count > 1) {
        int link_count;
        if (list->count <= 1)
            link_count = 0;
        else
            link_count = list->count - ((list->flags & POINTLIST_CLOSED) ? 0 : 1);
        list->links = (Ov007Link **)menu_mem_alloc(0, link_count * 4);
        for (i = 0; i < link_count; i++)
            list->links[i] = link_create();
    }
    return list;
}
