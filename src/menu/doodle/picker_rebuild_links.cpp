#include "menu/doodle/picker.h"
#include "menu/doodle/doodle.h"

void picker_rebuild_links(Ov007Picker *picker) {
    int i, j;
    picker_snapshot_rest(picker);
    picker_tie_group_ends(picker);
    picker_measure_all_rest_links(picker, 0);
    picker_measure_all_links(picker, 1);
    for (i = 0; i < picker->group_count; i++) {
        Ov007PointList *in = picker->point_lists[i];
        for (j = 0; j < in->count; j++) {
            Ov007Follower *follower = in->items[j];
            follower->force.z = 0;
            follower->force.y = follower->force.z;
            follower->force.x = follower->force.y;
            follower->velocity.z = follower->force.x;
            follower->velocity.y = follower->velocity.z;
            follower->velocity.x = follower->velocity.y;
        }
    }
    picker->pos_offset.z = 0;
    picker->pos_offset.y = picker->pos_offset.z;
    picker->pos_offset.x = picker->pos_offset.y;
}
