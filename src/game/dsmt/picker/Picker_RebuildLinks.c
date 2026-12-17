#include "Ov007Picker.h"

extern void Picker_SnapshotRest(Ov007Picker *c);
extern void Picker_TieGroupEnds(Ov007Picker *c);

/* Rebuilds the picker's links from its rest points (Picker_SnapshotRest,
 * Picker_TieGroupEnds, Picker_MeasureAllRestLinks, Picker_MeasureAllLinks), then
 * stops every point and clears posOffset. */
void Picker_RebuildLinks(Ov007Picker *c) {
    int i, j;
    Picker_SnapshotRest(c);
    Picker_TieGroupEnds(c);
    Picker_MeasureAllRestLinks(c, 0);
    Picker_MeasureAllLinks(c, 1);
    for (i = 0; i < c->groupCount; i++) {
        Ov007PointList *in = c->pointLists[i];
        for (j = 0; j < in->count; j++) {
            Ov007Follower *o = in->items[j];
            o->force.z = 0;
            o->force.y = o->force.z;
            o->force.x = o->force.y;
            o->velocity.z = o->force.x;
            o->velocity.y = o->velocity.z;
            o->velocity.x = o->velocity.y;
        }
    }
    c->posOffset.z = 0;
    c->posOffset.y = c->posOffset.z;
    c->posOffset.x = c->posOffset.y;
}
