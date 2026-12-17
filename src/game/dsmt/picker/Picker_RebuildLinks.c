#include "Ov007Picker.h"

extern void Picker_SnapshotRest(Ov007Picker *picker);
extern void Picker_TieGroupEnds(Ov007Picker *picker);

/* Rebuilds the picker's links from its rest points (Picker_SnapshotRest,
 * Picker_TieGroupEnds, Picker_MeasureAllRestLinks, Picker_MeasureAllLinks), then
 * stops every point and clears posOffset. */
void Picker_RebuildLinks(Ov007Picker *picker) {
    int i, j;
    Picker_SnapshotRest(picker);
    Picker_TieGroupEnds(picker);
    Picker_MeasureAllRestLinks(picker, 0);
    Picker_MeasureAllLinks(picker, 1);
    for (i = 0; i < picker->groupCount; i++) {
        Ov007PointList *in = picker->pointLists[i];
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
    picker->posOffset.z = 0;
    picker->posOffset.y = picker->posOffset.z;
    picker->posOffset.x = picker->posOffset.y;
}
