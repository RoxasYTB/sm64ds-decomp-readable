#include "menu/doodle/picker.h"
#include "menu/util/menu_math.h"
#include "menu/doodle/doodle.h"

void picker_tie_group_ends(Ov007Picker* picker)
{
    int i;
    Ov007StrokePath* stroke;
    int j;
    int head_point;
    int tail_point;
    Ov007StrokePath* other;
    int head_group;
    int tail_group;
    int head_distance;
    int tail_distance;
    int nearest;

    for (i = 0; i < picker->group_count; i++) {
        stroke = picker->groups[i];
        head_point = -1;
        head_distance = -1;
        tail_distance = -1;
        tail_point = -1;
        for (j = 0; j < picker->group_count; j++) {
            other = picker->groups[j];
            if (i != j) {
                nearest = math_find_nearest_point_xy(
                        other->x_coords,
                        other->y_coords,
                        other->point_count,
                        stroke->x_coords[0],
                        stroke->y_coords[0],
                        head_distance,
                        &head_distance
                );
                if (nearest != -1) {
                    head_point = nearest;
                    head_group = j;
                }
                nearest = math_find_nearest_point_xy(
                        other->x_coords,
                        other->y_coords,
                        other->point_count,
                        stroke->x_coords[stroke->point_count - 1],
                        stroke->y_coords[stroke->point_count - 1],
                        tail_distance,
                        &tail_distance
                );
                if (nearest != -1) {
                    tail_point = nearest;
                    tail_group = j;
                }
            }
        }
        if (head_point != -1) {
            picker->head_link_groups[i] = head_group;
            picker->head_link_points[i] = head_point;
            link_connect(
                    picker->head_links[i],
                    picker->point_lists[i]->items[0],
                    picker->point_lists[head_group]->items[head_point]
            );
        }
        if (tail_point != -1) {
            picker->tail_link_groups[i] = tail_group;
            picker->tail_link_points[i] = tail_point;
            link_connect(
                    picker->tail_links[i],
                    picker->point_lists[i]->items[stroke->point_count - 1],
                    picker->point_lists[tail_group]->items[tail_point]
            );
        }
    }
}
